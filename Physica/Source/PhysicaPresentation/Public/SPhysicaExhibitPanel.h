#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SCompoundWidget.h"
#include "PhysicaExhibitPanel.h"
#include "PhysicaUITokens.h"

class APhysicaMassEnergyExhibit;
class SVerticalBox;

/** Where the panel is shown; both draw the same FExhibitPanelModel. */
enum class EPhysicaPanelLayout : uint8
{
	/** Screen space on desktop: every control as a button or text field, one column. */
	Desktop,
	/**
	 * The exhibit's 60 x 35 cm console screen, read from 70-90 cm away in VR (VIS-005). Text is
	 * large enough to subtend about 1 degree or more; the console's dials and buttons are the
	 * controls, so the screen shows values, the input the mass dial changes, and the results.
	 */
	Console,
};

/**
 * The exhibit control panel (backlog P2-005): mode selector, value entry, unit selector, run and
 * reset, significant figures, status line and result summary, all drawn from FExhibitPanelModel.
 *
 * The same widget serves both platforms (PC/VR parity): on desktop it is added to the game
 * viewport; in VR the exhibit shows it on the console screen through a widget component.
 *
 * Colours and text sizes come from Physica::Tokens. Selection and problems are marked with text as
 * well as colour (docs/03: never colour alone). Powers of ten are drawn with raised exponents
 * (VIS-007). The panel never computes anything: every number and message is the panel model's,
 * and every button calls the exhibit.
 */
class PHYSICAPRESENTATION_API SPhysicaExhibitPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPhysicaExhibitPanel)
		: _TextScale(1.f)
		, _bHighContrast(false)
		, _Layout(EPhysicaPanelLayout::Desktop)
	{}
		SLATE_ARGUMENT(TWeakObjectPtr<APhysicaMassEnergyExhibit>, Exhibit)
		/** The learner's text scale, clamped to the token range. */
		SLATE_ARGUMENT(float, TextScale)
		SLATE_ARGUMENT(bool, bHighContrast)
		SLATE_ARGUMENT(EPhysicaPanelLayout, Layout)
	SLATE_END_ARGS()

	/** Console text is the token size times this, before the learner's own text scale (VIS-005). */
	static constexpr float ConsoleTextFactor = 1.2f;

	void Construct(const FArguments& InArgs);
	virtual ~SPhysicaExhibitPanel() override;

	/** Rebuilds every row from the exhibit's current panel model (runs on each exhibit change). */
	void Refresh();

	/** The model drawn by the last Refresh(), for tests and the capture manifest. */
	const Physica::Presentation::FExhibitPanelModel& GetDrawnModel() const { return Model; }
	EPhysicaPanelLayout GetLayout() const { return Layout; }

	/** Smallest font drawn in this layout, in pixels (for the legibility check in tests). */
	float GetSmallestFontPx() const;

private:
	TSharedRef<SWidget> MakeText(const FText& Text, EPhysicaTextStyle Style, EPhysicaColorRole Role, bool bBold = false) const;
	TSharedRef<SWidget> MakeButton(const FText& Label, bool bSelected, bool bEnabled, TFunction<void()> OnClick) const;
	TSharedRef<SWidget> MakeModeSection() const;
	TSharedRef<SWidget> MakeInputSection() const;
	TSharedRef<SWidget> MakeActionSection() const;
	TSharedRef<SWidget> MakeStatusSection() const;
	TSharedRef<SWidget> MakeResultSection() const;
	void BuildConsoleLayout();
	float FontPx(EPhysicaTextStyle Style) const;
	FSlateFontInfo Font(EPhysicaTextStyle Style, bool bBold, float Factor = 1.f) const;
	FSlateColor Color(EPhysicaColorRole Role) const;
	float Spacing(int32 Step) const;
	void CommitInput(FName InputId, const FText& Text) const;

	TWeakObjectPtr<APhysicaMassEnergyExhibit> Exhibit;
	float TextScale = 1.f;
	bool bHighContrast = false;
	EPhysicaPanelLayout Layout = EPhysicaPanelLayout::Desktop;
	FDelegateHandle StateChangedHandle;
	TSharedPtr<SVerticalBox> Root;
	/** Built from the tokens in Construct; the buttons point at these, so they live as long as the panel. */
	FButtonStyle NormalButtonStyle;
	FButtonStyle SelectedButtonStyle;
	Physica::Presentation::FExhibitPanelModel Model;
};
