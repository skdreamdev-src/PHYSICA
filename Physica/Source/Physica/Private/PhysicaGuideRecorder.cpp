// Physica.RecordGuide: records the frames of the "how to use" video guide. It plays a scripted
// visit with the real game: the desktop visitor looks around, walks to the console, points at
// controls through its own interaction ray (a scripted mouse position) and presses and turns
// them, with large captions and a visible pointer. One screenshot per frame at a fixed frame
// rate (run with -UseFixedTimeStep -FPS=20), plus guide.json with every step's caption and time.
// scripts/Record-Guide.ps1 runs it; scripts/make_guide_video.py turns the frames into the video.
//
// Two videos: "controls" (how to use the program; the tour is hidden) and "explainer" (E = mc2
// in plain words, following the guided tour step by step).
//
// Usage (dev builds only):  Physica.RecordGuide [controls|explainer] [from=N] [quit]
// from=N keeps frames 0..N-1 of an earlier recording of the same build and content: the visit is
// replayed (fixed time step, scripted actions) and only frames from N on are saved again.
// Output: <Project>/Saved/Guide/<video>/frames/frame_NNNNN.png and guide.json

#if !UE_BUILD_SHIPPING

#include "PhysicaConsoleControl.h"
#include "PhysicaInteractable.h"
#include "PhysicaLog.h"
#include "PhysicaMassEnergyExhibit.h"
#include "PhysicaPlayerController.h"
#include "SPhysicaTourPanel.h"
#include "PhysicaRayInteractorComponent.h"
#include "PhysicaUITokens.h"
#include "PhysicaVisitorCharacter.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Camera/CameraComponent.h"
#include "Containers/Ticker.h"
#include "Dom/JsonObject.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/UserInterfaceSettings.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Styling/CoreStyle.h"
#include "UnrealClient.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PhysicaGuide"

namespace
{
	constexpr float FrameRate = 20.f;
	/** Frames before recording starts: shaders, the panel's first layout, the console screen. */
	constexpr int32 WarmupFrames = 100;
	/** After the last step, wait at most this many frames for the last screenshots to be written. */
	constexpr int32 MaxFlushFrames = 400;
	/** Where the visitor stops, in front of the console (visitors approach from +Y). */
	const FVector StandAt(0.0, 372.0, 92.0);
	const FVector ConsoleLookAt(-8.0, 262.0, 96.0);
	const FVector BalanceLookAt(0.0, 0.0, 118.0);

	float Smooth(float Alpha)
	{
		const float A = FMath::Clamp(Alpha, 0.f, 1.f);
		return A * A * (3.f - 2.f * A);
	}

	class FGuideRecorder : public TSharedFromThis<FGuideRecorder>
	{
	public:
		struct FStep
		{
			FText Caption;
			float Seconds = 5.f;
			/** Called every frame of the step with the time since the step began. */
			TFunction<void(FGuideRecorder&, float)> Update;
		};

		FGuideRecorder(UWorld* InWorld, FString InVideo, int32 InResumeFrom, bool bInQuit)
			: World(InWorld), Video(MoveTemp(InVideo)), ResumeFrom(FMath::Max(0, InResumeFrom)), bQuit(bInQuit)
		{
			OutDir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Guide") / Video);
		}

		bool IsExplainer() const { return Video == TEXT("explainer"); }

		SPhysicaTourPanel* Tour() const
		{
			const APhysicaPlayerController* PC = Cast<APhysicaPlayerController>(Controller());
			return PC && PC->GetTourPanel().IsValid() ? PC->GetTourPanel().Get() : nullptr;
		}

		bool Begin()
		{
			APlayerController* PC = World.IsValid() ? World->GetFirstPlayerController() : nullptr;
			Visitor = PC ? Cast<APhysicaVisitorCharacter>(PC->GetPawn()) : nullptr;
			for (TActorIterator<APhysicaMassEnergyExhibit> It(World.Get()); It; ++It)
			{
				Exhibit = *It;
				break;
			}
			if (!PC || !Visitor.IsValid() || !Exhibit.IsValid() || !GEngine || !GEngine->GameViewport)
			{
				UE_LOG(LogPhysica, Error, TEXT("Physica.RecordGuide: needs the slice map in game mode with the desktop visitor."));
				return false;
			}
			// The controls video hides the guided tour (its captions sit where the tour would be).
			if (IConsoleVariable* TourVar = IConsoleManager::Get().FindConsoleVariable(TEXT("Physica.Hud.Tour")))
			{
				TourVar->Set(IsExplainer() ? 1 : 0, ECVF_SetByCode);
			}
			if (IsExplainer() && !Tour())
			{
				UE_LOG(LogPhysica, Error, TEXT("Physica.RecordGuide: the explainer needs the guided tour (a lesson for the exhibit)."));
				return false;
			}
			if (!PrepareFrames())
			{
				return false;
			}
			GEngine->bEnableOnScreenDebugMessages = false;
			BuildSteps();
			BuildOverlay();
			Visitor->SetActorLocation(FVector(0.0, 420.0, StandAt.Z));
			LookTowards(FVector(0.0, 150.0, 115.0));
			StartRotation = PC->GetControlRotation();
			TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
				[Self = AsShared()](float) { return Self->Tick(); }));
			UE_LOG(LogPhysica, Display, TEXT("Physica.RecordGuide: %d steps into %s"), Steps.Num(), *OutDir);
			return true;
		}

		/** A fresh frames folder, or (resume) the kept frames 0..ResumeFrom-1 with everything after them removed. */
		bool PrepareFrames()
		{
			const FString FramesDir = OutDir / TEXT("frames");
			if (ResumeFrom == 0)
			{
				IFileManager::Get().DeleteDirectory(*OutDir, false, true);
				return IFileManager::Get().MakeDirectory(*FramesDir, true);
			}
			IFileManager::Get().Delete(*(OutDir / TEXT("guide.json")), false, true, true);
			TArray<FString> Files;
			IFileManager::Get().FindFiles(Files, *(FramesDir / TEXT("frame_*.png")), true, false);
			int32 Kept = 0;
			for (const FString& Name : Files)
			{
				const int32 Index = FCString::Atoi(*Name.Mid(6, 5));
				if (Index >= ResumeFrom)
				{
					IFileManager::Get().Delete(*(FramesDir / Name), false, true, true);
				}
				else if (IFileManager::Get().FileSize(*(FramesDir / Name)) > 0)
				{
					++Kept;
				}
			}
			if (Kept != ResumeFrom)
			{
				UE_LOG(LogPhysica, Error, TEXT("Physica.RecordGuide: from=%d needs frames 0 to %d in %s; found %d."), ResumeFrom, ResumeFrom - 1, *FramesDir, Kept);
				return false;
			}
			UE_LOG(LogPhysica, Display, TEXT("Physica.RecordGuide: keeping frames 0 to %d; replaying to there without saving."), ResumeFrom - 1);
			return true;
		}

		// ---- actions used by the steps

		APlayerController* Controller() const { return World.IsValid() ? World->GetFirstPlayerController() : nullptr; }

		FVector Eye() const { return Visitor->GetCamera()->GetComponentLocation(); }

		void LookTowards(const FVector& Target)
		{
			if (APlayerController* PC = Controller())
			{
				PC->SetControlRotation((Exhibit->GetActorLocation() + Target - Eye()).Rotation());
			}
		}

		void LookBetween(const FRotator& From, const FVector& Target, float Alpha)
		{
			if (APlayerController* PC = Controller())
			{
				const FRotator To = (Exhibit->GetActorLocation() + Target - Eye()).Rotation();
				PC->SetControlRotation(FMath::Lerp(From, To, Smooth(Alpha)));
			}
		}

		FRotator CurrentRotation() const
		{
			const APlayerController* PC = Controller();
			return PC ? PC->GetControlRotation() : FRotator::ZeroRotator;
		}

		FVector2D ScreenOf(EPhysicaConsoleControl Control) const
		{
			FVector2D Screen(0.0, 0.0);
			if (const APlayerController* PC = Controller())
			{
				PC->ProjectWorldLocationToScreen(Exhibit->GetConsoleControl(Control)->GetComponentLocation(), Screen);
			}
			return Screen;
		}

		/** Moves the pointer from where it is towards a control over Seconds, starting at Start. */
		void PointAt(EPhysicaConsoleControl Control, float Time, float Start, float Seconds)
		{
			if (Time < Start)
			{
				return;
			}
			if (FMath::IsNearlyEqual(Time, Start, 0.5f / FrameRate) || !PointerFrom.IsSet())
			{
				PointerFrom = Pointer.Get(ViewCentre());
			}
			SetPointer(FMath::Lerp(PointerFrom.GetValue(), ScreenOf(Control), Smooth((Time - Start) / Seconds)));
		}

		void SetPointer(const FVector2D& Pixels)
		{
			Pointer = Pixels;
			Visitor->SetPointerOverride(Pixels);
			Visitor->RefreshPointer();
		}

		FVector2D ViewCentre() const
		{
			int32 Width = 1600;
			int32 Height = 900;
			if (const APlayerController* PC = Controller())
			{
				PC->GetViewportSize(Width, Height);
			}
			return FVector2D(Width * 0.5, Height * 0.55);
		}

		/** True on the one frame at which a step's clock passes Seconds. */
		bool At(float Time, float Seconds) const
		{
			return FMath::RoundToInt(Time * FrameRate) == FMath::RoundToInt(Seconds * FrameRate);
		}

		void Press(const TCHAR* What)
		{
			Visitor->RefreshPointer();
			UPhysicaRayInteractorComponent* Ray = Visitor->GetInteractor();
			const UObject* Target = Ray->GetFocusTarget();
			const bool bAccepted = Ray->PressInteract();
			Presses.Add(FString::Printf(TEXT("%s: %s on %s"), What, bAccepted ? TEXT("accepted") : TEXT("REFUSED"),
				Target ? *Target->GetName() : TEXT("nothing")));
			bAllPressesAccepted &= bAccepted;
			PointerLabel = LOCTEXT("Click", "click");
			ClickFrames = FMath::RoundToInt(0.4f * FrameRate);
		}

		void Release()
		{
			Visitor->GetInteractor()->ReleaseInteract();
		}

		void Turn(int32 Detents)
		{
			Visitor->RefreshPointer();
			const bool bTurned = Visitor->TurnFocusedDial(Detents);
			bAllPressesAccepted &= bTurned;
			PointerLabel = LOCTEXT("Wheel", "scroll wheel");
			LabelFrames = FMath::RoundToInt(0.5f * FrameRate);
		}

		TOptional<FRotator> StepRotation;
		TOptional<FVector2D> PointerFrom;

	private:
		void BuildSteps()
		{
			if (IsExplainer())
			{
				BuildExplainerSteps();
				return;
			}
			using EControl = EPhysicaConsoleControl;
			Steps = {
				{ LOCTEXT("S1", "This is the Mass-Energy Observatory, the E = mc\u00B2 exhibit. You stand in front of its control console."), 5.f,
					[](FGuideRecorder& G, float T) {} },
				{ LOCTEXT("S2", "Look around: hold the RIGHT mouse button and move the mouse."), 7.f,
					[](FGuideRecorder& G, float T)
					{
						// Turn the head left and right and back, as dragging with the right button does.
						const FRotator Base = G.StepRotation.Get(G.CurrentRotation());
						G.StepRotation = Base;
						if (APlayerController* PC = G.Controller())
						{
							PC->SetControlRotation(FRotator(Base.Pitch, Base.Yaw + 28.f * FMath::Sin(2.f * PI * FMath::Min(T / 6.f, 1.f)), 0.f));
						}
					} },
				{ LOCTEXT("S3", "Walk with the W A S D keys (or the arrow keys). Walk up to the console."), 5.f,
					[](FGuideRecorder& G, float T)
					{
						const FVector From(0.0, 420.0, StandAt.Z);
						const float Alpha = Smooth(T / 3.5f);
						G.Visitor->SetActorLocation(G.Exhibit->GetActorLocation() + FMath::Lerp(From, StandAt, Alpha));
						const FRotator Base = G.StepRotation.Get(G.CurrentRotation());
						G.StepRotation = Base;
						G.LookBetween(Base, ConsoleLookAt, T / 3.5f);
					} },
				{ LOCTEXT("S4", "Near the exhibit, a control panel appears on the right of the screen. You can click its buttons and type numbers into it."), 6.f,
					[](FGuideRecorder& G, float T) {} },
				{ LOCTEXT("S5", "Point at a button or dial on the console with the mouse. The line at the bottom of the screen says what it does."), 6.f,
					[](FGuideRecorder& G, float T) { G.PointAt(EControl::RunButton, T, 0.5f, 2.f); } },
				{ LOCTEXT("S6", "Left-click the Run button to calculate. The result appears on the console screen and on the panel, and the energy arc lights up."), 6.f,
					[](FGuideRecorder& G, float T)
					{
						G.PointAt(EControl::RunButton, T, 0.f, 0.1f);
						if (G.At(T, 0.8f)) { G.Press(TEXT("Run")); }
						if (G.At(T, 1.1f)) { G.Release(); }
					} },
				{ LOCTEXT("S7", "Turn a dial with the mouse wheel. The Mass dial changes the value marked \"Mass dial\" on the screen: here from 1 g to 2 g."), 7.f,
					[](FGuideRecorder& G, float T)
					{
						G.PointAt(EControl::MassDial, T, 0.f, 1.5f);
						for (int32 Detent = 0; Detent < 10; ++Detent)
						{
							if (G.At(T, 2.f + 0.35f * Detent)) { G.Turn(1); }
						}
					} },
				{ LOCTEXT("S8", "Click Run again. Twice the mass gives twice the energy."), 5.f,
					[](FGuideRecorder& G, float T)
					{
						G.PointAt(EControl::RunButton, T, 0.f, 1.2f);
						if (G.At(T, 1.6f)) { G.Press(TEXT("Run")); }
						if (G.At(T, 1.9f)) { G.Release(); }
					} },
				{ LOCTEXT("S9", "Click the Mode dial to switch to Reaction mode. It compares the total mass before and after a reaction."), 6.f,
					[](FGuideRecorder& G, float T)
					{
						G.PointAt(EControl::ModeDial, T, 0.f, 1.2f);
						if (G.At(T, 1.6f)) { G.Press(TEXT("Mode")); }
						if (G.At(T, 1.9f)) { G.Release(); }
					} },
				{ LOCTEXT("S10", "Click the Mass dial to move its marker to the final mass, then turn the wheel to lower it: here from 0.9 g to 0.5 g."), 9.f,
					[](FGuideRecorder& G, float T)
					{
						G.PointAt(EControl::MassDial, T, 0.f, 1.2f);
						if (G.At(T, 1.5f)) { G.Press(TEXT("Mass (next value)")); }
						if (G.At(T, 1.8f)) { G.Release(); }
						for (int32 Detent = 0; Detent < 40; ++Detent)
						{
							if (G.At(T, 2.4f + 0.15f * Detent)) { G.Turn(-1); }
						}
					} },
				{ LOCTEXT("S11", "Click Run. The screen shows the mass difference and the energy released."), 5.f,
					[](FGuideRecorder& G, float T)
					{
						G.PointAt(EControl::RunButton, T, 0.f, 1.2f);
						if (G.At(T, 1.6f)) { G.Press(TEXT("Run")); }
						if (G.At(T, 1.9f)) { G.Release(); }
					} },
				{ LOCTEXT("S12", "The balance tips towards the heavier starting mass. The tilt only illustrates the difference; the numbers on the screen are the result."), 7.f,
					[](FGuideRecorder& G, float T)
					{
						G.HidePointer();
						const FRotator Base = G.StepRotation.Get(G.CurrentRotation());
						G.StepRotation = Base;
						G.LookBetween(Base, BalanceLookAt, T / 2.f);
					} },
				{ LOCTEXT("S13", "Click Reset to put back the starting values. Now try your own masses, units and modes."), 7.f,
					[](FGuideRecorder& G, float T)
					{
						const FRotator Base = G.StepRotation.Get(G.CurrentRotation());
						G.StepRotation = Base;
						G.LookBetween(Base, ConsoleLookAt, T / 1.5f);
						if (T >= 1.6f)
						{
							G.PointAt(EControl::ResetButton, T, 1.6f, 1.2f);
						}
						if (G.At(T, 3.3f)) { G.Press(TEXT("Reset")); }
						if (G.At(T, 3.6f)) { G.Release(); }
					} },
			};
		}

		/**
		 * The explainer: the guided tour from start to finish. The tour panel carries the explanation;
		 * captions only say what the visitor is doing. Pressing and turning use the console through the
		 * visitor's ray, as in the controls video; one step shows "Do it for me".
		 */
		void BuildExplainerSteps()
		{
			using EControl = EPhysicaConsoleControl;
			auto NextAt = [](FGuideRecorder& G, float T, float At) { if (G.At(T, At)) { G.Tour()->Next(); } };
			Steps = {
				{ LOCTEXT("X1", "PHYSICA has a guided tour. It explains the exhibit in plain words, one step at a time."), 6.f,
					[](FGuideRecorder& G, float T) {} },
				{ LOCTEXT("X2", "Click \"Start the guided tour\"."), 5.f,
					[](FGuideRecorder& G, float T) { if (G.At(T, 2.5f)) { G.Tour()->StartTour(); } } },
				{ FText::GetEmpty(), 9.f,
					[NextAt](FGuideRecorder& G, float T) { NextAt(G, T, 8.5f); } },
				{ LOCTEXT("X4", "The letters of E = mc\u00B2, as words to know."), 12.f,
					[NextAt](FGuideRecorder& G, float T) { NextAt(G, T, 11.5f); } },
				{ LOCTEXT("X5", "Try it: point at Run on the console and click. The panel on the right explains the result in everyday words."), 12.f,
					[NextAt](FGuideRecorder& G, float T)
					{
						G.PointAt(EControl::RunButton, T, 0.5f, 1.5f);
						if (G.At(T, 2.8f)) { G.Press(TEXT("Run")); }
						if (G.At(T, 3.1f)) { G.Release(); }
						NextAt(G, T, 11.5f);
					} },
				{ FText::GetEmpty(), 11.f,
					[NextAt](FGuideRecorder& G, float T) { G.HidePointer(); NextAt(G, T, 10.5f); } },
				{ LOCTEXT("X7", "Choose an answer. Every answer gets a friendly explanation."), 11.f,
					[NextAt](FGuideRecorder& G, float T)
					{
						if (G.At(T, 4.f)) { G.Tour()->Answer(TEXT("doubles")); }
						NextAt(G, T, 10.5f);
					} },
				{ LOCTEXT("X8", "Turn the Mass dial to 2 g with the mouse wheel, then click Run."), 13.f,
					[NextAt](FGuideRecorder& G, float T)
					{
						G.PointAt(EControl::MassDial, T, 0.f, 1.2f);
						for (int32 Detent = 0; Detent < 10; ++Detent)
						{
							if (G.At(T, 1.8f + 0.3f * Detent)) { G.Turn(1); }
						}
						if (T >= 5.2f) { G.PointAt(EControl::RunButton, T, 5.2f, 1.2f); }
						if (G.At(T, 6.9f)) { G.Press(TEXT("Run")); }
						if (G.At(T, 7.2f)) { G.Release(); }
						NextAt(G, T, 12.5f);
					} },
				{ LOCTEXT("X9", "Or let the tour do it for you: \"Do it for me\"."), 11.f,
					[NextAt](FGuideRecorder& G, float T)
					{
						G.HidePointer();
						if (G.At(T, 3.f)) { G.bAllPressesAccepted &= G.Tour()->DoForMe(); }
						NextAt(G, T, 10.5f);
					} },
				{ LOCTEXT("X10", "The balance tips towards the heavier starting mass."), 12.f,
					[NextAt](FGuideRecorder& G, float T)
					{
						const FRotator Base = G.StepRotation.Get(G.CurrentRotation());
						G.StepRotation = Base;
						G.LookBetween(Base, BalanceLookAt, T / 2.f);
						NextAt(G, T, 11.5f);
					} },
				{ LOCTEXT("X11", "Check yourself with one more question."), 12.f,
					[NextAt](FGuideRecorder& G, float T)
					{
						const FRotator Base = G.StepRotation.Get(G.CurrentRotation());
						G.StepRotation = Base;
						G.LookBetween(Base, FVector(0.0, 150.0, 115.0), T / 1.5f);
						if (G.At(T, 5.f)) { G.Tour()->Answer(TEXT("rest_energy")); }
						NextAt(G, T, 11.5f);
					} },
				{ FText::GetEmpty(), 10.f,
					[NextAt](FGuideRecorder& G, float T) { NextAt(G, T, 9.5f); } },
				{ LOCTEXT("X13", "Done. Start again whenever you like, or explore on your own."), 7.f,
					[](FGuideRecorder& G, float T) {} },
			};
		}

		void BuildOverlay()
		{
			const FLinearColor Focus(Physica::Tokens::GetColor(EPhysicaColorRole::Focus, false));
			const FLinearColor Background(Physica::Tokens::GetColor(EPhysicaColorRole::Background, false));
			const FLinearColor Text(Physica::Tokens::GetColor(EPhysicaColorRole::TextPrimary, false));
			RingBrush = MakeShared<FSlateRoundedBoxBrush>(FLinearColor::Transparent, 20.f, Focus, 4.f, FVector2f(40.f, 40.f));
			ClickBrush = MakeShared<FSlateRoundedBoxBrush>(FLinearColor(Focus.R, Focus.G, Focus.B, 0.55f), 20.f, Focus, 4.f, FVector2f(40.f, 40.f));
			CaptionBrush = MakeShared<FSlateColorBrush>(FLinearColor(Background.R, Background.G, Background.B, 0.9f));
			const TWeakPtr<FGuideRecorder> WeakSelf = AsShared();

			Overlay = SNew(SOverlay)
				// Explainer: between the tour (left) and the panel (right). Controls video: top left.
				+ SOverlay::Slot().HAlign(IsExplainer() ? HAlign_Center : HAlign_Left).VAlign(VAlign_Top)
					.Padding(IsExplainer() ? FMargin(580.f, 28.f, 520.f, 0.f) : FMargin(32.f, 28.f, 0.f, 0.f))
				[
					SNew(SBorder)
					.BorderImage(CaptionBrush.Get())
					.Padding(FMargin(24.f, 14.f))
					.Visibility_Lambda([WeakSelf]() { const TSharedPtr<FGuideRecorder> S = WeakSelf.Pin(); return S && !S->CaptionText.IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
							.ColorAndOpacity(Focus)
							.Text_Lambda([WeakSelf]() { const TSharedPtr<FGuideRecorder> S = WeakSelf.Pin(); return S ? S->StepText : FText::GetEmpty(); })
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
						[
							SNew(SBox).WidthOverride(760.f)
							[
								SNew(STextBlock)
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 24))
								.ColorAndOpacity(Text)
								.AutoWrapText(true)
								.Text_Lambda([WeakSelf]() { const TSharedPtr<FGuideRecorder> S = WeakSelf.Pin(); return S ? S->CaptionText : FText::GetEmpty(); })
							]
						]
					]
				]
				+ SOverlay::Slot()
				[
					SNew(SCanvas)
					+ SCanvas::Slot()
					.Position(TAttribute<FVector2D>::CreateLambda([WeakSelf]() { const TSharedPtr<FGuideRecorder> S = WeakSelf.Pin(); return S ? S->PointerSlate() - FVector2D(20.0, 20.0) : FVector2D::ZeroVector; }))
					.Size(FVector2D(220.0, 44.0))
					[
						SNew(SHorizontalBox)
						.Visibility_Lambda([WeakSelf]() { const TSharedPtr<FGuideRecorder> S = WeakSelf.Pin(); return S && S->Pointer.IsSet() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
						+ SHorizontalBox::Slot().AutoWidth()
						[
							SNew(SBox).WidthOverride(40.f).HeightOverride(40.f)
							[
								SNew(SBorder)
								.BorderImage_Lambda([WeakSelf]() -> const FSlateBrush* { const TSharedPtr<FGuideRecorder> S = WeakSelf.Pin(); return S && S->ClickFrames > 0 ? S->ClickBrush.Get() : (S ? S->RingBrush.Get() : nullptr); })
							]
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f, 0.f, 0.f)
						[
							SNew(SBorder)
							.BorderImage(CaptionBrush.Get())
							.Padding(FMargin(8.f, 2.f))
							.Visibility_Lambda([WeakSelf]() { const TSharedPtr<FGuideRecorder> S = WeakSelf.Pin(); return S && (S->ClickFrames > 0 || S->LabelFrames > 0) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
							[
								SNew(STextBlock)
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
								.ColorAndOpacity(Focus)
								.Text_Lambda([WeakSelf]() { const TSharedPtr<FGuideRecorder> S = WeakSelf.Pin(); return S ? S->PointerLabel : FText::GetEmpty(); })
							]
						]
					]
				];
			GEngine->GameViewport->AddViewportWidgetContent(Overlay.ToSharedRef(), 50);
		}

		/** The pointer in the viewport's Slate units (pixels divided by the DPI scale). */
		FVector2D PointerSlate() const
		{
			const FVector2D Pixels = Pointer.Get(FVector2D::ZeroVector);
			int32 Width = 1600;
			int32 Height = 900;
			if (const APlayerController* PC = Controller())
			{
				PC->GetViewportSize(Width, Height);
			}
			const float Scale = GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(FIntPoint(Width, Height));
			return Pixels / FMath::Max(Scale, 0.01f);
		}

	public:
		void HidePointer()
		{
			Pointer.Reset();
			PointerFrom.Reset();
			Visitor->SetPointerOverride({});
		}

	private:
		bool Tick()
		{
			if (!World.IsValid() || !Visitor.IsValid() || !Exhibit.IsValid())
			{
				UE_LOG(LogPhysica, Error, TEXT("Physica.RecordGuide: the world or the visitor went away."));
				return Finish(false);
			}
			++Frame;
			if (Frame <= WarmupFrames)
			{
				return true;
			}
			ClickFrames = FMath::Max(0, ClickFrames - 1);
			LabelFrames = FMath::Max(0, LabelFrames - 1);

			if (StepIndex < Steps.Num())
			{
				const FStep& Step = Steps[StepIndex];
				if (StepFrame == 0)
				{
					StepRotation.Reset();
					// The explainer's tour numbers its own steps; a second counter would confuse.
					StepText = IsExplainer() ? FText::GetEmpty() : FText::Format(LOCTEXT("StepOf", "Step {0} of {1}"), FText::AsNumber(StepIndex + 1), FText::AsNumber(Steps.Num()));
					CaptionText = Step.Caption;
					StepStarts.Add(RecordedFrames / FrameRate);
				}
				Step.Update(*this, StepFrame / FrameRate);
				++StepFrame;
				if (StepFrame >= FMath::RoundToInt(Step.Seconds * FrameRate))
				{
					++StepIndex;
					StepFrame = 0;
				}
				if (RecordedFrames >= ResumeFrom)
				{
					const FString File = OutDir / TEXT("frames") / FString::Printf(TEXT("frame_%05d.png"), RecordedFrames);
					FScreenshotRequest::RequestScreenshot(File, /*bShowUI*/ true, /*bAddFilenameSuffix*/ false);
				}
				++RecordedFrames;
				return true;
			}

			// Wait for the last frames to reach the disk, then stop.
			++FlushFrames;
			const FString Last = OutDir / TEXT("frames") / FString::Printf(TEXT("frame_%05d.png"), RecordedFrames - 1);
			if (IFileManager::Get().FileSize(*Last) > 0 || FlushFrames > MaxFlushFrames)
			{
				return Finish(IFileManager::Get().FileSize(*Last) > 0);
			}
			return true;
		}

		bool Finish(bool bOk)
		{
			TArray<FString> Files;
			IFileManager::Get().FindFiles(Files, *(OutDir / TEXT("frames") / TEXT("*.png")), true, false);
			TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
			Root->SetStringField(TEXT("video"), Video);
			Root->SetNumberField(TEXT("frame_rate"), FrameRate);
			Root->SetNumberField(TEXT("frames_requested"), RecordedFrames);
			Root->SetNumberField(TEXT("frames_written"), Files.Num());
			Root->SetBoolField(TEXT("all_presses_accepted"), bAllPressesAccepted);
			TArray<TSharedPtr<FJsonValue>> StepsJson;
			for (int32 Index = 0; Index < Steps.Num(); ++Index)
			{
				TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
				Entry->SetStringField(TEXT("caption"), Steps[Index].Caption.ToString());
				Entry->SetNumberField(TEXT("start_s"), StepStarts.IsValidIndex(Index) ? StepStarts[Index] : -1.0);
				Entry->SetNumberField(TEXT("seconds"), Steps[Index].Seconds);
				StepsJson.Add(MakeShared<FJsonValueObject>(Entry));
			}
			Root->SetArrayField(TEXT("steps"), StepsJson);
			TArray<TSharedPtr<FJsonValue>> PressJson;
			for (const FString& Press : Presses)
			{
				PressJson.Add(MakeShared<FJsonValueString>(Press));
			}
			Root->SetArrayField(TEXT("presses"), PressJson);
			Root->SetBoolField(TEXT("complete"), bOk && Files.Num() == RecordedFrames);
			FString Json;
			FJsonSerializer::Serialize(Root, TJsonWriterFactory<>::Create(&Json));
			FFileHelper::SaveStringToFile(Json, *(OutDir / TEXT("guide.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
			if (Overlay.IsValid() && GEngine && GEngine->GameViewport)
			{
				GEngine->GameViewport->RemoveViewportWidgetContent(Overlay.ToSharedRef());
			}
			UE_LOG(LogPhysica, Display, TEXT("Physica.RecordGuide: %s, %d of %d frames written, presses %s."),
				bOk ? TEXT("done") : TEXT("FAILED"), Files.Num(), RecordedFrames, bAllPressesAccepted ? TEXT("all accepted") : TEXT("NOT all accepted"));
			if (bQuit)
			{
				FPlatformMisc::RequestExitWithStatus(false, bOk ? 0 : 1);
			}
			return false;
		}

	public:
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<APhysicaVisitorCharacter> Visitor;
		TWeakObjectPtr<APhysicaMassEnergyExhibit> Exhibit;
		bool bAllPressesAccepted = true;

	private:
		FString Video;
		int32 ResumeFrom = 0;
		bool bQuit = false;
		FString OutDir;
		TArray<FStep> Steps;
		int32 Frame = 0;
		int32 StepIndex = 0;
		int32 StepFrame = 0;
		int32 RecordedFrames = 0;
		int32 FlushFrames = 0;
		TArray<float> StepStarts;
		TArray<FString> Presses;
		FRotator StartRotation;
		TOptional<FVector2D> Pointer;
		FText StepText;
		FText CaptionText;
		FText PointerLabel;
		int32 ClickFrames = 0;
		int32 LabelFrames = 0;
		TSharedPtr<FSlateBrush> RingBrush;
		TSharedPtr<FSlateBrush> ClickBrush;
		TSharedPtr<FSlateBrush> CaptionBrush;
		TSharedPtr<SWidget> Overlay;
		FTSTicker::FDelegateHandle TickHandle;
	};

	void RunRecordGuide(const TArray<FString>& Args, UWorld* World)
	{
		const bool bQuit = Args.ContainsByPredicate([](const FString& A) { return A.Equals(TEXT("quit"), ESearchCase::IgnoreCase); });
		const bool bExplainer = Args.ContainsByPredicate([](const FString& A) { return A.Equals(TEXT("explainer"), ESearchCase::IgnoreCase); });
		int32 ResumeFrom = 0;
		for (const FString& A : Args)
		{
			if (A.StartsWith(TEXT("from="), ESearchCase::IgnoreCase))
			{
				ResumeFrom = FCString::Atoi(*A.Mid(5));
			}
		}
		const TSharedRef<FGuideRecorder> Recorder = MakeShared<FGuideRecorder>(World, bExplainer ? TEXT("explainer") : TEXT("controls"), ResumeFrom, bQuit);
		if (!Recorder->Begin() && bQuit)
		{
			FPlatformMisc::RequestExitWithStatus(false, 1);
		}
	}

	/** Physica.QuitAfter <seconds>: logs what the game set up, then quits (launcher check). */
	void RunQuitAfter(const TArray<FString>& Args, UWorld* World)
	{
		const double Seconds = Args.Num() > 0 ? FCString::Atod(*Args[0]) : 20.0;
		const double Start = FPlatformTime::Seconds();
		const TWeakObjectPtr<UWorld> WeakWorld = World;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Seconds, Start, WeakWorld](float)
		{
			if (FPlatformTime::Seconds() - Start < Seconds)
			{
				return true;
			}
			UWorld* W = WeakWorld.Get();
			const APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
			const APhysicaMassEnergyExhibit* Exhibit = nullptr;
			if (W)
			{
				for (TActorIterator<APhysicaMassEnergyExhibit> It(W); It; ++It)
				{
					Exhibit = *It;
					break;
				}
			}
			UE_LOG(LogPhysica, Display, TEXT("Physica.QuitAfter: map %s, controller %s, pawn %s, exhibit %s with session %s."),
				W ? *W->GetMapName() : TEXT("none"), PC ? *PC->GetClass()->GetName() : TEXT("none"), Pawn ? *Pawn->GetClass()->GetName() : TEXT("none"),
				Exhibit ? *Exhibit->GetName() : TEXT("none"), Exhibit && Exhibit->HasSession() ? TEXT("yes") : TEXT("no"));
			FPlatformMisc::RequestExitWithStatus(false, Exhibit && Exhibit->HasSession() && Pawn ? 0 : 1);
			return false;
		}));
	}

	FAutoConsoleCommandWithWorldAndArgs GQuitAfterCommand(
		TEXT("Physica.QuitAfter"),
		TEXT("Logs the game's setup after N seconds, then quits (used to check the launcher). Args: <seconds>."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunQuitAfter));

	FAutoConsoleCommandWithWorldAndArgs GRecordGuideCommand(
		TEXT("Physica.RecordGuide"),
		TEXT("Records the frames of a video guide (scripted visit with captions). Args: [controls|explainer] [from=N] [quit]. Output: Saved/Guide/<video>/."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunRecordGuide));
}

#undef LOCTEXT_NAMESPACE

#endif // !UE_BUILD_SHIPPING
