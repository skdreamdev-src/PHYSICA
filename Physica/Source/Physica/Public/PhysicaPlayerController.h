#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "PhysicaPlayerController.generated.h"

class APhysicaMassEnergyExhibit;
class SPhysicaExhibitPanel;
class SPhysicaTourPanel;
class STextBlock;
class SWidget;

/**
 * Desktop player controller: a visible cursor (the panel and the exhibit's controls are both
 * pointed at), the exhibit's desktop panel (right) and guided tour (left) while the visitor
 * stands near it, and a hint line naming what the control under the pointer does.
 *
 * The panel is the same SPhysicaExhibitPanel the console screen shows (PC/VR parity); the
 * console variable Physica.Hud.DesktopPanel 0 hides it (the review camera uses its own).
 */
UCLASS()
class PHYSICA_API APhysicaPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	APhysicaPlayerController();

	/** The panel appears within this distance of the exhibit's console screen, cm. */
	static constexpr double PanelRangeCm = 450.0;

	bool IsDesktopPanelShown() const { return bPanelShown; }
	/** The hint shown at the bottom of the view (empty when nothing is under the pointer). */
	FText GetHintText() const { return HintText; }

	/** The guided tour beside the exhibit (null without a lesson for the exhibit, e.g. in Shipping before review). */
	TSharedPtr<SPhysicaTourPanel> GetTourPanel() const { return TourPanel; }

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PlayerTick(float DeltaTime) override;

private:
	APhysicaMassEnergyExhibit* FindExhibit() const;
	void UpdateHud();

	TWeakObjectPtr<APhysicaMassEnergyExhibit> Exhibit;
	TSharedPtr<SWidget> PanelOverlay;
	TSharedPtr<SWidget> HintOverlay;
	TSharedPtr<SWidget> TourOverlay;
	TSharedPtr<SPhysicaTourPanel> TourPanel;
	TSharedPtr<STextBlock> Hint;
	bool bPanelShown = false;
	FText HintText;
};
