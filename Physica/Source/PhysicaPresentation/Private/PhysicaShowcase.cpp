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
// The "play" set instead keeps the player's own view, HUD and panel, and presses a console
// button through the visitor's own interaction ray: the game as a desktop visitor sees it.
//
// Usage (dev builds only):  Physica.Showcase [desktop|vr|play] [quit]
// Output: <Project>/Saved/Showcase/<set>/<shot>.png and manifest.json

#if !UE_BUILD_SHIPPING

#include "PhysicaMassEnergyExhibit.h"
#include "PhysicaExhibitPanel.h"
#include "PhysicaRayInteractorComponent.h"
#include "PhysicaUITokens.h"
#include "SPhysicaExhibitPanel.h"
#include "Components/WidgetComponent.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "Materials/MaterialInterface.h"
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
		/** None: leave the exhibit as it is (the play set starts from the exhibit's own state). */
		FName Mode;
		/** Display-unit values (grams) keyed by input ID. */
		TArray<TPair<FName, double>> Inputs;
		bool bRun = true;
		/** Console use before Run, through the real control components: presses, then turns. */
		TArray<EPhysicaConsoleControl> Presses;
		TArray<TPair<EPhysicaConsoleControl, int32>> Turns;
		/** A control shown with its focus accent (as when a pointer or controller ray rests on it). */
		TOptional<EPhysicaConsoleControl> Focus;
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
		/** Play set: the player's own camera, HUD and pawn instead of the review camera. */
		bool bPlayerView = false;
		/** Play set: turn the player to look at this control, with the mouse cursor at the view centre. */
		TOptional<EPhysicaConsoleControl> AimAt;
		/** Play set: press and release through the visitor's interaction ray once it points at AimAt. */
		bool bPress = false;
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

	/** Reaction 1 g -> 0.5 g, then the visitor uses the console: the mass dial moves to the final mass and turns it down. */
	FExhibitState ConsoleUse()
	{
		FExhibitState State = Reaction(1.0, 0.5);
		State.Presses = { EPhysicaConsoleControl::MassDial };
		State.Turns = { { EPhysicaConsoleControl::MassDial, -3 } };
		State.Focus = EPhysicaConsoleControl::MassDial;
		return State;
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
			{ TEXT("D07_capsule"), TEXT("Capsule chamber close-up: the sample through the protective glass"),
				FVector(70, 135, 170), FVector(0, 0, 155), 45.f, RestEnergy() },
			{ TEXT("D08_console_controls"), TEXT("Dials and buttons in use: mass dial pressed (marks the final mass), turned down 3 detents, Run"),
				FVector(30, 345, 140), FVector(25, 270, 93), 50.f, ConsoleUse() },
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
		AddPair(TEXT("V03_standing_console"), TEXT("Standing visitor reading the console screen"),
			FVector(0, 345, 165), FVector(-30, 265, 95), Reaction(1.0, 0.5));
		AddPair(TEXT("V04_seated_console"), TEXT("Seated visitor reading the console screen, eye 120 cm high, about 70 cm away"),
			FVector(0, 335, 120), FVector(-30, 265, 95), Reaction(1.0, 0.5));
		return Eyes;
	}

	TArray<FShot> PlayShots()
	{
		auto Play = [](const TCHAR* Name, const TCHAR* Description, TOptional<EPhysicaConsoleControl> AimAt, bool bPress)
		{
			FShot Shot;
			Shot.Name = Name;
			Shot.Description = Description;
			Shot.bShowUI = true;
			Shot.bPlayerView = true;
			Shot.AimAt = AimAt;
			Shot.bPress = bPress;
			Shot.State.bRun = false;
			return Shot;
		};
		return {
			Play(TEXT("P01_start"), TEXT("The game at the player start: visitor view, desktop panel and control hints"), {}, false),
			Play(TEXT("P02_aim_run"), TEXT("Pointing at the console's Run button: the hint names what it does"), EPhysicaConsoleControl::RunButton, false),
			Play(TEXT("P03_pressed_run"), TEXT("After pressing Run through the visitor's interaction ray: results on the panel and console, arc lit"), EPhysicaConsoleControl::RunButton, true),
		};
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

	/**
	 * Apparent height, in degrees, of the console's smallest text (its em height) seen from Eye:
	 * the em along the screen's up axis, foreshortened by the viewing angle. Comfortable VR
	 * reading needs about 1 degree (VIS-005). Negative when the screen faces away.
	 */
	double ConsoleTextDegrees(const APhysicaMassEnergyExhibit& Exhibit, const FVector& Eye)
	{
		const UWidgetComponent* Screen = Exhibit.GetConsoleScreen();
		if (!Screen)
		{
			return -1.0;
		}
		const FTransform Transform = Screen->GetComponentTransform();
		const FVector Centre = Transform.GetLocation();
		const FVector Normal = Transform.GetUnitAxis(EAxis::X);
		const FVector Up = Transform.GetUnitAxis(EAxis::Z);
		const FVector ToScreen = Centre - Eye;
		if (FVector::DotProduct(Normal, -ToScreen) <= 0.0)
		{
			return -1.0;
		}
		const double Distance = ToScreen.Size();
		const FVector View = ToScreen / Distance;
		// Widget pixels to cm: the component's world scale.
		const double EmCm = Physica::Tokens::GetFontSizePx(EPhysicaTextStyle::Title, 1.f) * SPhysicaExhibitPanel::ConsoleTextFactor * Transform.GetScale3D().Z;
		const double Projected = EmCm * (Up - View * FVector::DotProduct(Up, View)).Size();
		return FMath::RadiansToDegrees(2.0 * FMath::Atan(Projected / (2.0 * Distance)));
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
			// Use the level's exhibit when it has one (the slice map), else place one.
			for (TActorIterator<APhysicaMassEnergyExhibit> It(W); It; ++It)
			{
				Exhibit = *It;
				break;
			}
			if (!Exhibit.IsValid())
			{
				Exhibit = W->SpawnActor<APhysicaMassEnergyExhibit>(Origin, FRotator::ZeroRotator, Params);
			}
			Camera = W->SpawnActor<ACameraActor>(Origin, FRotator::ZeroRotator, Params);
			if (!Exhibit.IsValid() || !Camera.IsValid() || !Exhibit->HasSession())
			{
				UE_LOG(LogPhysica, Error, TEXT("Physica.Showcase: could not set up the exhibit (spawned: %d, session: %d)."),
					Exhibit.IsValid(), Exhibit.IsValid() && Exhibit->HasSession());
				return false;
			}
			Camera->GetCameraComponent()->bConstrainAspectRatio = false;
			if (Set != TEXT("play"))
			{
				// Review camera: settled states (animations are checked in tests), no pawn, no game HUD.
				Exhibit->bReducedMotion = true;
				if (APawn* Pawn = PC->GetPawn())
				{
					Pawn->SetActorHiddenInGame(true);
				}
				PC->SetViewTarget(Camera.Get());
				if (IConsoleVariable* Hud = IConsoleManager::Get().FindConsoleVariable(TEXT("Physica.Hud.DesktopPanel")))
				{
					Hud->Set(0, ECVF_SetByCode);
				}
			}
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
			if (Shot.bPlayerView)
			{
				AimPlayer(Shot);
				return;
			}
			FPhysicaInteractionContext Context;
			if (UPhysicaConsoleControlComponent* Previous = FocusedControl.Get())
			{
				IPhysicaInteractable::Execute_EndFocus(Previous, Context);
				FocusedControl.Reset();
			}

			Exhibit->SelectMode(Shot.State.Mode);
			for (const TPair<FName, double>& Input : Shot.State.Inputs)
			{
				Exhibit->SetInputFromDisplay(Input.Key, Input.Value);
			}
			for (const EPhysicaConsoleControl Press : Shot.State.Presses)
			{
				// A full press and release through the interaction contract, as the pointer would do it.
				UPhysicaConsoleControlComponent* Control = Exhibit->GetConsoleControl(Press);
				if (Control && IPhysicaInteractable::Execute_CanInteract(Control, Context))
				{
					IPhysicaInteractable::Execute_BeginInteraction(Control, Context);
					IPhysicaInteractable::Execute_EndInteraction(Control, Context, false);
				}
			}
			for (const TPair<EPhysicaConsoleControl, int32>& Turn : Shot.State.Turns)
			{
				if (UPhysicaConsoleControlComponent* Control = Exhibit->GetConsoleControl(Turn.Key))
				{
					Control->Turn(Turn.Value);
				}
			}
			if (Shot.State.bRun)
			{
				Exhibit->Run();
			}
			if (Shot.State.Focus.IsSet())
			{
				if (UPhysicaConsoleControlComponent* Control = Exhibit->GetConsoleControl(Shot.State.Focus.GetValue()))
				{
					IPhysicaInteractable::Execute_BeginFocus(Control, Context);
					FocusedControl = Control;
				}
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
			if (Shot.bPress && Frames == SettleFrames / 2)
			{
				// By now the visitor's pointer has traced through the cursor onto the control.
				PressThroughVisitor();
			}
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

		/** Turns the player towards Shot.AimAt and puts the cursor at the view centre. */
		void AimPlayer(const FShot& Shot)
		{
			APlayerController* PC = World.IsValid() ? World->GetFirstPlayerController() : nullptr;
			const UPhysicaConsoleControlComponent* Control = Shot.AimAt.IsSet() ? Exhibit->GetConsoleControl(Shot.AimAt.GetValue()) : nullptr;
			if (!PC || !Control)
			{
				return;
			}
			FVector Eye;
			FRotator Ignored;
			PC->GetPlayerViewPoint(Eye, Ignored);
			PC->SetControlRotation((Control->GetComponentLocation() - Eye).Rotation());
			int32 Width = 0;
			int32 Height = 0;
			PC->GetViewportSize(Width, Height);
			PC->SetMouseLocation(Width / 2, Height / 2);
		}

		/** A press and release through the visitor pawn's own interaction ray (the desktop input path). */
		void PressThroughVisitor()
		{
			APlayerController* PC = World.IsValid() ? World->GetFirstPlayerController() : nullptr;
			APawn* Pawn = PC ? PC->GetPawn() : nullptr;
			UPhysicaRayInteractorComponent* Ray = Pawn ? Pawn->FindComponentByClass<UPhysicaRayInteractorComponent>() : nullptr;
			const bool bPressed = Ray && Ray->PressInteract();
			if (Ray)
			{
				Ray->ReleaseInteract();
			}
			UE_LOG(LogPhysica, Display, TEXT("Physica.Showcase: pressed through the visitor's ray on %s: %s"),
				Ray && Ray->GetFocusTarget() ? *Ray->GetFocusTarget()->GetName() : TEXT("nothing"), bPressed ? TEXT("accepted") : TEXT("refused"));
			PressedTarget = bPressed && Ray->GetFocusTarget() ? Ray->GetFocusTarget()->GetName() : FString();
		}

		FVector ViewLocation() const
		{
			APlayerController* PC = World.IsValid() ? World->GetFirstPlayerController() : nullptr;
			if (Shots[Index].bPlayerView && PC)
			{
				FVector Eye;
				FRotator Rotation;
				PC->GetPlayerViewPoint(Eye, Rotation);
				return Eye;
			}
			return Camera->GetActorLocation();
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
			Entry->SetNumberField(TEXT("arc_lit_segments"), Exhibit->GetArcLitSegments());
			Entry->SetStringField(TEXT("arc_scale"), Panel.ArcScaleText.ToString());
			Entry->SetStringField(TEXT("mass_dial_input"), Panel.DialInputId.ToString());
			Entry->SetNumberField(TEXT("carousel_yaw_deg"), Exhibit->GetCarouselTargetYaw());
			Entry->SetNumberField(TEXT("console_min_text_deg"), ConsoleTextDegrees(*Exhibit, ViewLocation()));
			if (Shot.bPlayerView)
			{
				Entry->SetStringField(TEXT("pressed"), Shot.bPress ? PressedTarget : FString());
				APlayerController* PC = World->GetFirstPlayerController();
				const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
				const UPhysicaRayInteractorComponent* Ray = Pawn ? Pawn->FindComponentByClass<UPhysicaRayInteractorComponent>() : nullptr;
				Entry->SetStringField(TEXT("pointer_focus"), Ray && Ray->GetFocusTarget() ? Ray->GetFocusTarget()->GetName() : FString());
				Entry->SetStringField(TEXT("pawn"), Pawn ? Pawn->GetClass()->GetName() : FString());
				Entry->SetStringField(TEXT("map"), World->GetMapName());
			}
			// How many material slots show a built instance (MI_*) rather than the importer's flat colour.
			int32 Built = 0;
			int32 Slots = 0;
			TInlineComponentArray<UPrimitiveComponent*> Primitives(Exhibit.Get());
			for (const UPrimitiveComponent* Primitive : Primitives)
			{
				if (!Primitive->IsA<UStaticMeshComponent>())
				{
					continue;
				}
				for (int32 Slot = 0; Slot < Primitive->GetNumMaterials(); ++Slot)
				{
					const UMaterialInterface* Material = Primitive->GetMaterial(Slot);
					++Slots;
					Built += Material && Material->GetName().StartsWith(TEXT("MI_")) ? 1 : 0;
				}
			}
			Entry->SetNumberField(TEXT("material_slots"), Slots);
			Entry->SetNumberField(TEXT("material_slots_built"), Built);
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
			if (Set != TEXT("play"))
			{
				if (IConsoleVariable* Hud = IConsoleManager::Get().FindConsoleVariable(TEXT("Physica.Hud.DesktopPanel")))
				{
					Hud->Set(1, ECVF_SetByCode);
				}
			}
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
		TWeakObjectPtr<UPhysicaConsoleControlComponent> FocusedControl;
		FString PressedTarget;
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
		auto Has = [&Args](const TCHAR* Word) { return Args.ContainsByPredicate([Word](const FString& A) { return A.Equals(Word, ESearchCase::IgnoreCase); }); };
		const bool bQuit = Has(TEXT("quit"));
		const FString Set = Has(TEXT("vr")) ? TEXT("vr") : Has(TEXT("play")) ? TEXT("play") : TEXT("desktop");
		const TSharedRef<FShowcaseRun> Run = MakeShared<FShowcaseRun>(World, Set,
			Set == TEXT("vr") ? VrShots() : Set == TEXT("play") ? PlayShots() : DesktopShots(), bQuit);
		if (!Run->Begin() && bQuit)
		{
			FPlatformMisc::RequestExitWithStatus(false, 1);
		}
	}

	FAutoConsoleCommandWithWorldAndArgs GShowcaseCommand(
		TEXT("Physica.Showcase"),
		TEXT("Camera tour of the Mass-Energy Observatory with screenshots. Args: [desktop|vr|play] [quit]. Output: Saved/Showcase/<set>/."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunShowcase));
}

#endif // !UE_BUILD_SHIPPING
