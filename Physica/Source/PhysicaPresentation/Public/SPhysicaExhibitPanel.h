#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SCompoundWidget.h"
#include "PhysicaExhibitPanel.h"
#include "PhysicaUITokens.h"

class APhysicaMassEnergyExhibit;
class SVerticalBox;

/**
 * The exhibit control panel (backlog P2-005): mode selector, value entry, unit selector, run and
 * reset, significant figures, status line and result summary, all drawn from FExhibitPanelModel.
 *
 * The same widget serves both platforms (PC/VR parity): on desktop it is added to the game
 * viewport; in VR the exhibit shows it on the console screen through a widget component. Only
 * the layout differs: one column on desktop, two columns on the wide console screen.
 *
 * Colours and text sizes come from Physica::Tokens. Selection and problems are marked with text as
 * well as colour (docs/03: never colour alone). The panel never computes anything: every number
 * and message is the panel model's, and every button calls the exhibit.
 */
class PHYSICAPRESENTATION_API SPhysicaExhibitPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPhysicaExhibitPanel)
		: _TextScale(1.f)
		, _bHighContrast(false)
		, _bWide(false)
	{}
		SLATE_ARGUMENT(TWeakObjectPtr<APhysicaMassEnergyExhibit>, Exhibit)
		/** The learner's text scale, clamped to the token range. */
		SLATE_ARGUMENT(float, TextScale)
		SLATE_ARGUMENT(bool, bHighContrast)
		/** Two columns, for the wide console screen. */
		SLATE_ARGUMENT(bool, bWide)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SPhysicaExhibitPanel() override;

	/** Rebuilds every row from the exhibit's current panel model (runs on each exhibit change). */
	void Refresh();

	/** The model drawn by the last Refresh(), for tests and the capture manifest. */
	const Physica::Presentation::FExhibitPanelModel& GetDrawnModel() const { return Model; }

private:
	TSharedRef<SWidget> MakeText(const FText& Text, EPhysicaTextStyle Style, EPhysicaColorRole Role, bool bBold = false) const;
	TSharedRef<SWidget> MakeButton(const FText& Label, bool bSelected, bool bEnabled, TFunction<void()> OnClick) const;
	TSharedRef<SWidget> MakeModeSection() const;
	TSharedRef<SWidget> MakeInputSection() const;
	TSharedRef<SWidget> MakeActionSection() const;
	TSharedRef<SWidget> MakeStatusSection() const;
	TSharedRef<SWidget> MakeResultSection() const;
	FSlateColor Color(EPhysicaColorRole Role) const;
	float Spacing(int32 Step) const;
	void CommitInput(FName InputId, const FText& Text) const;

	TWeakObjectPtr<APhysicaMassEnergyExhibit> Exhibit;
	float TextScale = 1.f;
	bool bHighContrast = false;
	bool bWide = false;
	FDelegateHandle StateChangedHandle;
	TSharedPtr<SVerticalBox> Root;
	/** Built from the tokens in Construct; the buttons point at these, so they live as long as the panel. */
	FButtonStyle NormalButtonStyle;
	FButtonStyle SelectedButtonStyle;
	Physica::Presentation::FExhibitPanelModel Model;
};
