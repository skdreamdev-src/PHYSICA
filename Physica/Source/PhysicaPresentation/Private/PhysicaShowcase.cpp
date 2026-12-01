// Physica.Showcase: a scripted camera tour of the Mass-Energy Observatory for visual review on
// machines without VR hardware (DECISIONS.md D-017). It places the exhibit in the current level,
// drives the real experiment session through a few states, and saves a screenshot per shot plus
// a manifest of what the exhibit and its panel model showed at that moment.
//
// Desktop shots use a first-person eye height; "VR" shots simulate a headset by rendering each
// eye separately (square image, wide field of view, eyes 64 mm apart) at standing and seated eye
// heights. This is a stand-in for headset review, not a replacement: no lens distortion, no
// head motion, no frame timing.
//
// Usage (dev builds only):  Physica.Showcase [desktop|vr] [quit]
// Output: <Project>/Saved/Showcase/<set>/<shot>.png and manifest.json

#if !UE_BUILD_SHIPPING

#include "PhysicaMassEnergyExhibit.h"
#include "PhysicaExhibitPanel.h"
#include "SPhysicaExhibitPanel.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/Layout/SBox.h"
#include "PhysicaLog.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Containers/Ticker.h"
#include "DynamicRHI.h"
#include "RHI.h"
#include "Dom/JsonObject.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UnrealClient.h"

namespace
{
	/** Interpupillary distance used for the simulated headset (adult median is about 63-64 mm). */
	constexpr double IpdCm = 6.4;
	constexpr int32 SettleFrames = 40;
	constexpr double SettleSeconds = 4.0;
	constexpr int32 MaxWaitFrames = 2000;

	struct FExhibitState
	{
		FName Mode;
		/** Display-unit values (grams) keyed by input ID. */
		TArray<TPair<FName, double>> Inputs;
		bool bRun = true;
	};

	struct FShot
	{
		FString Name;
		FString Description;
		/** Eye and look-at point relative to the exhibit origin, in cm (visitors stand at +Y). */
		FVector Eye;
		FVector Target;
		float HorizontalFov = 90.f;
		FExhibitState State;
		/** Include the desktop panel overlay in the screenshot. */
		bool bShowUI = false;
	};

	FExhibitState RestEnergy()
	{
		return { TEXT("rest_energy"), { { TEXT("m_kg"), 1.0 } } };
	}

	FExhibitState Reaction(double InitialGrams, double FinalGrams)
	{
		return { APhysicaMassEnergyExhibit::ReactionModeId,
			{ { APhysicaMassEnergyExhibit::InitialMassInputId, InitialGrams }, { APhysicaMassEnergyExhibit::FinalMassInputId, FinalGrams } } };
	}

	TArray<FShot> DesktopShots()
	{
		return {
			{ TEXT("D01_overview_rest"), TEXT("Three-quarter overview, rest-energy mode (beam level)"),
				FVector(420, 640, 320), FVector(0, 0, 110), 80.f, RestEnergy() },
			{ TEXT("D02_visitor_rest"), TEXT("Visitor at the console, standing eye height 170 cm, rest-energy mode"),
				FVector(0, 400, 170), FVector(0, 0, 115), 90.f, RestEnergy(), true },
			{ TEXT("D03_visitor_reaction_50pct"), TEXT("Same view, reaction mode 1 g -> 0.5 g (beam tilts 6 degrees)"),
				FVector(0, 400, 170), FVector(0, 0, 115), 90.f, Reaction(1.0, 0.5), true },
			{ TEXT("D04_beam_reaction_50pct"), TEXT("Beam close-up, reaction mode 1 g -> 0.5 g"),
				FVector(0, 230, 128), FVector(0, 0, 118), 60.f, Reaction(1.0, 0.5) },
			{ TEXT("D05_beam_reaction_default"), TEXT("Beam close-up, lesson default 1 g -> 0.9 g (1.2 degrees)"),
				FVector(0, 230, 128), FVector(0, 0, 118), 60.f, Reaction(1.0, 0.9) },
			{ TEXT("D06_console"), TEXT("Console close-up from the visitor position"),
				FVector(0, 385, 155), FVector(0, 275, 90), 60.f, Reaction(1.0, 0.5) },
		};
	}

	TArray<FShot> VrShots()
	{
		TArray<FShot> Eyes;
		auto AddPair = [&Eyes](const TCHAR* Name, const TCHAR* Description, const FVector& Eye, const FVector& Target, const FExhibitState& State)
		{
			const FVector Right = FRotationMatrix((Target - Eye).Rotation()).GetUnitAxis(EAxis::Y);
			for (const double Side : { -1.0, 1.0 })
			{
				FShot Shot;
				Shot.Name = FString::Printf(TEXT("%s_%s"), Name, Side < 0 ? TEXT("L") : TEXT("R"));
				Shot.Description = FString::Printf(TEXT("%s (%s eye)"), Description, Side < 0 ? TEXT("left") : TEXT("right"));
				Shot.Eye = Eye + Right * (Side * IpdCm * 0.5);
				Shot.Target = Target + Right * (Side * IpdCm * 0.5);
				Shot.HorizontalFov = 100.f;
				Shot.State = State;
				Eyes.Add(Shot);
			}
		};
		AddPair(TEXT("V01_standing_reaction_50pct"), TEXT("Standing visitor, eye height 165 cm, looking at the beam"),
			FVector(0, 330, 165), FVector(0, 0, 115), Reaction(1.0, 0.5));
		AddPair(TEXT("V02_seated_reaction_50pct"), TEXT("Seated visitor or wheelchair user, eye height 120 cm"),
			FVector(0, 330, 120), FVector(0, 0, 105), Reaction(1.0, 0.5));
		AddPair(TEXT("V03_standing_console"), TEXT("Standing visitor looking down at the console"),
			FVector(0, 345, 165), FVector(0, 270, 88), Reaction(1.0, 0.5));
		return Eyes;
	}

	FString PanelStatusName(Physica::Presentation::EPanelStatus Status)
	{
		using Physica::Presentation::EPanelStatus;
		switch (Status)
		{
		case EPanelStatus::Ready: return TEXT("Ready");
		case EPanelStatus::InputProblem: return TEXT("InputProblem");
		case EPanelStatus::Succeeded: return TEXT("Succeeded");
		case EPanelStatus::Failed: return TEXT("Failed");
		default: return TEXT("Unavailable");
		}
	}

	TArray<TSharedPtr<FJsonValue>> VectorJson(const FVector& V)
	{
		return { MakeShared<FJsonValueNumber>(V.X), MakeShared<FJsonValueNumber>(V.Y), MakeShared<FJsonValueNumber>(V.Z) };
	}

	class FShowcaseRun : public TSharedFromThis<FShowcaseRun>
	{
	public:
		FShowcaseRun(UWorld* InWorld, FString InSet, TArray<FShot> InShots, bool bInQuit)
			: World(InWorld), Set(MoveTemp(InSet)), Shots(MoveTemp(InShots)), bQuit(bInQuit)
		{
			OutDir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Showcase") / Set);
		}

		bool Begin()
		{
			UWorld* W = World.Get();
			APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			if (!PC)
			{
				UE_LOG(LogPhysica, Error, TEXT("Physica.Showcase: needs a game world with a player (run with -game)."));
				return false;
			}
			IFileManager::Get().DeleteDirectory(*OutDir, false, true);
			IFileManager::Get().MakeDirectory(*OutDir, true);

			// Stand the exhibit on whatever floor the level has.
			FVector Origin = FVector::ZeroVector;
			FHitResult Hit;
			if (W->LineTraceSingleByChannel(Hit, FVector(0, 0, 1000), FVector(0, 0, -1000), ECC_Visibility))
			{
				Origin.Z = Hit.ImpactPoint.Z;
			}
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Exhibit = W->SpawnActor<APhysicaMassEnergyExhibit>(Origin, FRotator::ZeroRotator, Params);
			Camera = W->SpawnActor<ACameraActor>(Origin, FRotator::ZeroRotator, Params);
			if (!Exhibit.IsValid() || !Camera.IsValid() || !Exhibit->HasSession())
			{
				UE_LOG(LogPhysica, Error, TEXT("Physica.Showcase: could not set up the exhibit (spawned: %d, session: %d)."),
					Exhibit.IsValid(), Exhibit.IsValid() && Exhibit->HasSession());
				return false;
			}
			Camera->GetCameraComponent()->bConstrainAspectRatio = false;
			if (APawn* Pawn = PC->GetPawn())
			{
				Pawn->SetActorHiddenInGame(true);
			}
			PC->SetViewTarget(Camera.Get());
			if (GEngine)
			{
				GEngine->bEnableOnScreenDebugMessages = false;
			}
			// Desktop: the exhibit panel as a screen overlay (shots with bShowUI include it).
			if (Set == TEXT("desktop") && GEngine && GEngine->GameViewport)
			{
				Overlay = SNew(SBox)
					.HAlign(HAlign_Right)
					.VAlign(VAlign_Top)
					.Padding(24.f)
					[
						SNew(SBox).WidthOverride(480.f)
						[
							SNew(SPhysicaExhibitPanel).Exhibit(Exhibit.Get())
						]
					];
				GEngine->GameViewport->AddViewportWidgetContent(Overlay.ToSharedRef());
			}

			UE_LOG(LogPhysica, Display, TEXT("Physica.Showcase: %d shots (%s) into %s"), Shots.Num(), *Set, *OutDir);
			StartShot(0);
			// The ticker owns the run (strong reference) until Tick returns false.
			TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
				[Self = AsShared()](float DeltaSeconds) { return Self->Tick(DeltaSeconds); }));
			return true;
		}

	private:
		void StartShot(int32 InIndex)
		{
			Index = InIndex;
			Frames = 0;
			bRequested = false;
			ShotStartSeconds = FPlatformTime::Seconds();
			const FShot& Shot = Shots[Index];
			const FVector Origin = Exhibit->GetActorLocation();

			Exhibit->SelectMode(Shot.State.Mode);
			for (const TPair<FName, double>& Input : Shot.State.Inputs)
			{
				Exhibit->SetInputFromDisplay(Input.Key, Input.Value);
			}
			if (Shot.State.bRun)
			{
				Exhibit->Run();
			}
			const FVector Eye = Origin + Shot.Eye;
			Camera->SetActorLocationAndRotation(Eye, (Origin + Shot.Target - Eye).Rotation());
			Camera->GetCameraComponent()->SetFieldOfView(Shot.HorizontalFov);
		}

		bool Tick(float)
		{
			if (!World.IsValid() || !Exhibit.IsValid() || !Camera.IsValid())
			{
				UE_LOG(LogPhysica, Error, TEXT("Physica.Showcase: world or actors went away; stopping."));
				return Finish(false);
			}
			++Frames;
			const FShot& Shot = Shots[Index];
			const FString File = OutDir / (Shot.Name + TEXT(".png"));
			if (!bRequested)
			{
				// Let exposure, temporal AA and lighting settle, by frames and by time.
				if (Frames < SettleFrames || FPlatformTime::Seconds() - ShotStartSeconds < SettleSeconds)
				{
					return true;
				}
				FScreenshotRequest::RequestScreenshot(File, Shot.bShowUI, /*bAddFilenameSuffix*/ false);
				bRequested = true;
				return true;
			}
			if (IFileManager::Get().FileSize(*File) <= 0)
			{
				if (Frames > MaxWaitFrames)
				{
					UE_LOG(LogPhysica, Error, TEXT("Physica.Showcase: no screenshot for %s."), *Shot.Name);
					return Finish(false);
				}
				return true;
			}
			RecordShot(Shot, File);
			UE_LOG(LogPhysica, Display, TEXT("Physica.Showcase: saved %s (beam %.3f deg)"), *Shot.Name, Exhibit->GetBeamTiltDegrees());
			if (Index + 1 < Shots.Num())
			{
				StartShot(Index + 1);
				return true;
			}
			return Finish(true);
		}

		void RecordShot(const FShot& Shot, const FString& File)
		{
			const Physica::Presentation::FExhibitPanelModel Panel = Exhibit->GetPanelModel();
			TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
			Entry->SetStringField(TEXT("name"), Shot.Name);
			Entry->SetStringField(TEXT("file"), FPaths::GetCleanFilename(File));
			Entry->SetStringField(TEXT("description"), Shot.Description);
			Entry->SetArrayField(TEXT("eye_cm"), VectorJson(Shot.Eye));
			Entry->SetArrayField(TEXT("target_cm"), VectorJson(Shot.Target));
			Entry->SetNumberField(TEXT("horizontal_fov_deg"), Shot.HorizontalFov);
			Entry->SetBoolField(TEXT("desktop_panel_shown"), Shot.bShowUI);
			Entry->SetStringField(TEXT("mode"), Shot.State.Mode.ToString());
			Entry->SetNumberField(TEXT("beam_tilt_deg"), Exhibit->GetBeamTiltDegrees());
			Entry->SetStringField(TEXT("panel_status"), PanelStatusName(Panel.Status));
			Entry->SetStringField(TEXT("panel_message"), Panel.StatusMessage.ToString());
			Entry->SetStringField(TEXT("fidelity"), Panel.FidelityLabel.ToString());
			TArray<TSharedPtr<FJsonValue>> Rows;
			for (const Physica::Presentation::FPanelInputRow& Row : Panel.Inputs)
			{
				Rows.Add(MakeShared<FJsonValueString>(Row.Label.ToString() + TEXT(": ") + Row.ValueText.ToString()));
			}
			Entry->SetArrayField(TEXT("inputs"), Rows);
			Rows.Reset();
			for (const Physica::Presentation::FPanelOutputRow& Row : Panel.Outputs)
			{
				Rows.Add(MakeShared<FJsonValueString>(Row.Label.ToString() + TEXT(": ") + Row.ValueText.ToString()));
			}
			Entry->SetArrayField(TEXT("outputs"), Rows);
			Entry->SetStringField(TEXT("equation"), Panel.SubstitutedEquation.ToString());
			Manifest.Add(MakeShared<FJsonValueObject>(Entry));
		}

		bool Finish(bool bOk)
		{
			TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
			Root->SetStringField(TEXT("set"), Set);
			Root->SetBoolField(TEXT("complete"), bOk);
			Root->SetStringField(TEXT("rhi"), GDynamicRHI ? FString(GDynamicRHI->GetName()) : FString(TEXT("none")));
			Root->SetStringField(TEXT("adapter"), GRHIAdapterName);
			Root->SetNumberField(TEXT("ipd_cm"), IpdCm);
			Root->SetArrayField(TEXT("shots"), Manifest);
			FString Json;
			const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Json);
			FJsonSerializer::Serialize(Root, Writer);
			FFileHelper::SaveStringToFile(Json, *(OutDir / TEXT("manifest.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
			if (Overlay.IsValid() && GEngine && GEngine->GameViewport)
			{
				GEngine->GameViewport->RemoveViewportWidgetContent(Overlay.ToSharedRef());
				Overlay.Reset();
			}
			UE_LOG(LogPhysica, Display, TEXT("Physica.Showcase: %s (%d of %d shots)."), bOk ? TEXT("done") : TEXT("FAILED"), Manifest.Num(), Shots.Num());
			if (bQuit)
			{
				FPlatformMisc::RequestExitWithStatus(false, bOk ? 0 : 1);
			}
			return false;
		}

		TWeakObjectPtr<UWorld> World;
		FString Set;
		TArray<FShot> Shots;
		bool bQuit = false;
		FString OutDir;
		TWeakObjectPtr<APhysicaMassEnergyExhibit> Exhibit;
		TWeakObjectPtr<ACameraActor> Camera;
		TSharedPtr<SWidget> Overlay;
		int32 Index = 0;
		int32 Frames = 0;
		bool bRequested = false;
		double ShotStartSeconds = 0.0;
		TArray<TSharedPtr<FJsonValue>> Manifest;
		FTSTicker::FDelegateHandle TickHandle;
	};

	void RunShowcase(const TArray<FString>& Args, UWorld* World)
	{
		const bool bVr = Args.ContainsByPredicate([](const FString& A) { return A.Equals(TEXT("vr"), ESearchCase::IgnoreCase); });
		const bool bQuit = Args.ContainsByPredicate([](const FString& A) { return A.Equals(TEXT("quit"), ESearchCase::IgnoreCase); });
		const TSharedRef<FShowcaseRun> Run = MakeShared<FShowcaseRun>(World, bVr ? TEXT("vr") : TEXT("desktop"), bVr ? VrShots() : DesktopShots(), bQuit);
		if (!Run->Begin() && bQuit)
		{
			FPlatformMisc::RequestExitWithStatus(false, 1);
		}
	}

	FAutoConsoleCommandWithWorldAndArgs GShowcaseCommand(
		TEXT("Physica.Showcase"),
		TEXT("Camera tour of the Mass-Energy Observatory with screenshots. Args: [desktop|vr] [quit]. Output: Saved/Showcase/<set>/."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunShowcase));
}

#endif // !UE_BUILD_SHIPPING
