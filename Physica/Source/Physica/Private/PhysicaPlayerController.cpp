#include "PhysicaPlayerController.h"
#include "PhysicaInteractable.h"
#include "PhysicaMassEnergyExhibit.h"
#include "PhysicaRayInteractorComponent.h"
#include "PhysicaUITokens.h"
#include "PhysicaVisitorCharacter.h"
#include "SPhysicaExhibitPanel.h"
#include "SPhysicaTourPanel.h"
#include "PhysicaContentSubsystem.h"
#include "Engine/GameInstance.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/WidgetComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PhysicaPlayerController"

namespace
{
	TAutoConsoleVariable<int32> CVarDesktopPanel(
		TEXT("Physica.Hud.DesktopPanel"), 1,
		TEXT("1: show the exhibit's desktop panel and control hints near an exhibit. 0: hide them (review captures)."));

	TAutoConsoleVariable<int32> CVarTour(
		TEXT("Physica.Hud.Tour"), 1,
		TEXT("1: show the guided tour beside the exhibit. 0: hide it (the controls video guide)."));

	const FSlateColorBrush& HintBackground()
	{
		static const FSlateColorBrush Brush(FLinearColor::White);
		return Brush;
	}
}

APhysicaPlayerController::APhysicaPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = false;
	DefaultMouseCursor = EMouseCursor::Default;
}

void APhysicaPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController())
	{
		return;
	}
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);

	Exhibit = FindExhibit();
	if (!GEngine || !GEngine->GameViewport)
	{
		return;
	}
	const float TextScale = 1.f;
	if (Exhibit.IsValid())
	{
		PanelOverlay = SNew(SBox)
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Top)
			.Padding(24.f)
			.Visibility(EVisibility::Collapsed)
			[
				SNew(SBox).WidthOverride(480.f * TextScale)
				[
					SNew(SPhysicaExhibitPanel).Exhibit(Exhibit.Get()).TextScale(TextScale).Layout(EPhysicaPanelLayout::Desktop)
				]
			];
		GEngine->GameViewport->AddViewportWidgetContent(PanelOverlay.ToSharedRef(), 10);

		// The guided tour on the left: the exhibit's lesson, if one is available (release gate in Shipping).
		const UGameInstance* GameInstance = GetGameInstance();
		const UPhysicaContentSubsystem* Content = GameInstance ? GameInstance->GetSubsystem<UPhysicaContentSubsystem>() : nullptr;
		const TArray<const FPhysicaLessonDefinition*> Lessons = Content ? Content->GetCatalog().GetLessonsForExperiment(Exhibit->ExperimentId) : TArray<const FPhysicaLessonDefinition*>();
		if (Lessons.Num() > 0 && Lessons[0]->Steps.Num() > 0)
		{
			TourOverlay = SNew(SBox)
				.HAlign(HAlign_Left)
				.VAlign(VAlign_Top)
				.Padding(24.f)
				.Visibility(EVisibility::Collapsed)
				[
					SNew(SBox).WidthOverride(540.f * TextScale)
					[
						SAssignNew(TourPanel, SPhysicaTourPanel).Exhibit(Exhibit.Get()).Lesson(Lessons[0]).Glossary(&Content->GetCatalog().GetGlossary()).TextScale(TextScale)
					]
				];
			GEngine->GameViewport->AddViewportWidgetContent(TourOverlay.ToSharedRef(), 10);
		}
	}
	HintOverlay = SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(24.f, 24.f, 24.f, 48.f))
		.Visibility(EVisibility::HitTestInvisible)
		[
			SNew(SBorder)
			.BorderImage(&HintBackground())
			.BorderBackgroundColor(FLinearColor(Physica::Tokens::GetColor(EPhysicaColorRole::Background, false)))
			.Padding(FMargin(16.f, 8.f))
			[
				SAssignNew(Hint, STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", FMath::RoundToInt(Physica::Tokens::GetFontSizePx(EPhysicaTextStyle::Body, TextScale) * 0.75f)))
				.ColorAndOpacity(FLinearColor(Physica::Tokens::GetColor(EPhysicaColorRole::TextPrimary, false)))
			]
		];
	GEngine->GameViewport->AddViewportWidgetContent(HintOverlay.ToSharedRef(), 11);
	UpdateHud();
}

void APhysicaPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GEngine && GEngine->GameViewport)
	{
		for (TSharedPtr<SWidget>* Overlay : { &PanelOverlay, &HintOverlay, &TourOverlay })
		{
			if (Overlay->IsValid())
			{
				GEngine->GameViewport->RemoveViewportWidgetContent(Overlay->ToSharedRef());
				Overlay->Reset();
			}
		}
	}
	Super::EndPlay(EndPlayReason);
}

void APhysicaPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	UpdateHud();
}

APhysicaMassEnergyExhibit* APhysicaPlayerController::FindExhibit() const
{
	for (TActorIterator<APhysicaMassEnergyExhibit> It(GetWorld()); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

void APhysicaPlayerController::UpdateHud()
{
	const bool bHudOn = CVarDesktopPanel.GetValueOnGameThread() != 0;
	const APawn* Visitor = GetPawn();
	const APhysicaMassEnergyExhibit* Target = Exhibit.Get();
	const UWidgetComponent* Screen = Target ? Target->GetConsoleScreen() : nullptr;
	bPanelShown = bHudOn && Visitor && Screen
		&& FVector::Dist2D(Visitor->GetActorLocation(), Screen->GetComponentLocation()) <= PanelRangeCm;
	if (PanelOverlay.IsValid())
	{
		PanelOverlay->SetVisibility(bPanelShown ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed);
	}
	if (TourOverlay.IsValid())
	{
		TourOverlay->SetVisibility(bPanelShown && CVarTour.GetValueOnGameThread() != 0 ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed);
	}

	// The hint: what the control under the pointer does, or how to use the controls.
	HintText = FText::GetEmpty();
	if (bHudOn)
	{
		const APhysicaVisitorCharacter* VisitorCharacter = Cast<APhysicaVisitorCharacter>(Visitor);
		UObject* Focus = VisitorCharacter ? VisitorCharacter->GetInteractor()->GetFocusTarget() : nullptr;
		if (Focus && Focus->Implements<UPhysicaInteractable>())
		{
			HintText = IPhysicaInteractable::Execute_GetContextText(Focus);
		}
		else if (bPanelShown)
		{
			HintText = LOCTEXT("Controls", "Right mouse: look   W A S D: walk   Click a dial or button on the console, or use the panel");
		}
	}
	if (Hint.IsValid())
	{
		Hint->SetText(HintText);
	}
	if (HintOverlay.IsValid())
	{
		HintOverlay->SetVisibility(HintText.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
	}
}

#undef LOCTEXT_NAMESPACE
