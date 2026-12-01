#include "PhysicaTestUtils.h"
#include "PhysicaUITokens.h"
#include "PhysicaVisualization.h"
#include "Relativity/MassEnergy.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace Physica;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaContrastTest, "Physica.Presentation.Tokens.Contrast", PHYSICA_TEST_FLAGS)
bool FPhysicaContrastTest::RunTest(const FString& Parameters)
{
	PhysicaTest::TestRelative(*this, TEXT("white on black is 21:1"), Tokens::ContrastRatio(FColor::White, FColor::Black), 21.0, 1e-9);
	PhysicaTest::TestExact(*this, TEXT("same colour is 1:1"), Tokens::ContrastRatio(FColor(0x33, 0x66, 0x99), FColor(0x33, 0x66, 0x99)), 1.0);

	const EPhysicaColorRole Surfaces[] = { EPhysicaColorRole::Background, EPhysicaColorRole::Surface, EPhysicaColorRole::SurfaceRaised };
	const EPhysicaColorRole TextRoles[] = { EPhysicaColorRole::TextPrimary, EPhysicaColorRole::TextSecondary, EPhysicaColorRole::TextDisabled,
		EPhysicaColorRole::Focus, EPhysicaColorRole::Error, EPhysicaColorRole::Success };

	for (const bool bHighContrast : { false, true })
	{
		const double Minimum = bHighContrast ? Tokens::MinTextContrastHighContrastMode : Tokens::MinTextContrast;
		const TCHAR* ModeName = bHighContrast ? TEXT("high contrast") : TEXT("standard");
		for (const EPhysicaColorRole SurfaceRole : Surfaces)
		{
			const FColor Surface = Tokens::GetColor(SurfaceRole, bHighContrast);
			for (const EPhysicaColorRole TextRole : TextRoles)
			{
				const double Ratio = Tokens::ContrastRatio(Tokens::GetColor(TextRole, bHighContrast), Surface);
				TestTrue(FString::Printf(TEXT("%s: role %d on surface %d = %.2f:1 >= %.1f"), ModeName, static_cast<int32>(TextRole), static_cast<int32>(SurfaceRole), Ratio, Minimum), Ratio >= Minimum);
			}
			// Accents are used for titles and labels, so they must also pass as text.
			for (int32 Index = 0; Index < static_cast<int32>(EPhysicaAccent::Count); ++Index)
			{
				const double Ratio = Tokens::ContrastRatio(Tokens::GetAccent(static_cast<EPhysicaAccent>(Index), bHighContrast), Surface);
				TestTrue(FString::Printf(TEXT("%s: accent %d on surface %d = %.2f:1 >= %.1f"), ModeName, Index, static_cast<int32>(SurfaceRole), Ratio, Minimum), Ratio >= Minimum);
			}
		}
	}

	// Exhibit panel buttons (SPhysicaExhibitPanel): a selected label is Background text on a Focus
	// fill; an unselected button is TextPrimary on SurfaceRaised with a TextSecondary outline that
	// must stand out from the panel's Surface (non-text contrast, 3:1).
	for (const bool bHighContrast : { false, true })
	{
		const double Minimum = bHighContrast ? Tokens::MinTextContrastHighContrastMode : Tokens::MinTextContrast;
		auto Ratio = [bHighContrast](EPhysicaColorRole A, EPhysicaColorRole B)
		{
			return Tokens::ContrastRatio(Tokens::GetColor(A, bHighContrast), Tokens::GetColor(B, bHighContrast));
		};
		TestTrue(TEXT("selected button label on the focus fill"), Ratio(EPhysicaColorRole::Background, EPhysicaColorRole::Focus) >= Minimum);
		TestTrue(TEXT("button label on its fill"), Ratio(EPhysicaColorRole::TextPrimary, EPhysicaColorRole::SurfaceRaised) >= Minimum);
		TestTrue(TEXT("button outline against the panel"), Ratio(EPhysicaColorRole::TextSecondary, EPhysicaColorRole::Surface) >= Tokens::MinComponentContrast);
	}

	TSet<uint32> Seen;
	for (int32 Index = 0; Index < static_cast<int32>(EPhysicaAccent::Count); ++Index)
	{
		const uint32 Packed = Tokens::GetAccent(static_cast<EPhysicaAccent>(Index), false).DWColor();
		TestFalse(FString::Printf(TEXT("accent %d is distinct"), Index), Seen.Contains(Packed));
		Seen.Add(Packed);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaTokenScaleTest, "Physica.Presentation.Tokens.ScaleAndMotion", PHYSICA_TEST_FLAGS)
bool FPhysicaTokenScaleTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("W06 -> Relativity"), Tokens::GetAccentForWorld(TEXT("W06_RELATIVITY")) == EPhysicaAccent::Relativity);
	TestTrue(TEXT("W01 -> Mechanics"), Tokens::GetAccentForWorld(TEXT("W01_MECHANICS")) == EPhysicaAccent::Mechanics);
	TestTrue(TEXT("W08 -> Nuclear"), Tokens::GetAccentForWorld(TEXT("W08_NUCLEAR_PARTICLE")) == EPhysicaAccent::NuclearParticle);
	TestTrue(TEXT("unknown -> Atrium"), Tokens::GetAccentForWorld(TEXT("W09_FUTURE")) == EPhysicaAccent::Atrium);
	TestTrue(TEXT("hub -> Atrium"), Tokens::GetAccentForWorld(TEXT("ATRIUM")) == EPhysicaAccent::Atrium);

	TestEqual(TEXT("body at 100%"), Tokens::GetFontSizePx(EPhysicaTextStyle::Body, 1.0f), 20.0f);
	TestEqual(TEXT("body at 150%"), Tokens::GetFontSizePx(EPhysicaTextStyle::Body, 1.5f), 30.0f);
	TestEqual(TEXT("scale clamps at 200%"), Tokens::GetFontSizePx(EPhysicaTextStyle::Body, 5.0f), 40.0f);
	TestEqual(TEXT("scale clamps at 75%"), Tokens::GetFontSizePx(EPhysicaTextStyle::Body, 0.1f), 15.0f);
	TestEqual(TEXT("NaN scale -> 100%"), Tokens::GetFontSizePx(EPhysicaTextStyle::Body, PhysicaTest::NaNf), 20.0f);
	TestTrue(TEXT("styles increase in size"), Tokens::GetFontSizePx(EPhysicaTextStyle::Caption, 1) < Tokens::GetFontSizePx(EPhysicaTextStyle::Body, 1)
		&& Tokens::GetFontSizePx(EPhysicaTextStyle::Body, 1) < Tokens::GetFontSizePx(EPhysicaTextStyle::Display, 1));

	TestEqual(TEXT("spacing step 3"), Tokens::GetSpacingPx(3), 16.0f);
	TestEqual(TEXT("spacing clamps"), Tokens::GetSpacingPx(99), 48.0f);
	TestTrue(TEXT("motion normally animates"), Tokens::GetMotionDurationSeconds(EPhysicaMotion::Standard, false) > 0.0f);
	TestEqual(TEXT("reduced motion removes animation"), Tokens::GetMotionDurationSeconds(EPhysicaMotion::Slow, true), 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaScaleTest, "Physica.Presentation.Visualization.ProportionalScale", PHYSICA_TEST_FLAGS)
bool FPhysicaScaleTest::RunTest(const FString& Parameters)
{
	// The arc for 1 g of rest energy must represent exactly the computed value.
	const double RestJ = Relativity::ComputeRestEnergy(0.001).RestEnergyJ;
	const Visualization::FProportionalScale Rest = Visualization::MakeProportionalScale(RestJ);
	TestTrue(TEXT("has value"), Rest.bHasValue);
	PhysicaTest::TestExact(*this, TEXT("full scale is 1e14 J"), Rest.FullScale, 1e14);
	PhysicaTest::TestRelative(*this, TEXT("arc x scale == computed energy"), Rest.Fraction * Rest.FullScale, RestJ, 1e-15);
	TestEqual(TEXT("six ticks"), Rest.Ticks.Num(), 6);
	if (Rest.Ticks.Num() == 6)
	{
		PhysicaTest::TestExact(*this, TEXT("first tick"), Rest.Ticks[0], 0.0);
		PhysicaTest::TestExact(*this, TEXT("last tick is full scale"), Rest.Ticks[5], 1e14);
	}

	const Visualization::FProportionalScale Exact = Visualization::MakeProportionalScale(2e13);
	PhysicaTest::TestExact(*this, TEXT("exact nice value keeps its scale"), Exact.FullScale, 2e13);
	PhysicaTest::TestExact(*this, TEXT("exact nice value fills the arc"), Exact.Fraction, 1.0);
	PhysicaTest::TestExact(*this, TEXT("power of ten"), Visualization::MakeProportionalScale(1000.0).FullScale, 1000.0);
	PhysicaTest::TestExact(*this, TEXT("just above 5 goes to 10"), Visualization::MakeProportionalScale(5.5).FullScale, 10.0);

	// Comparing reaction energy with rest energy on one scale shows how much smaller it is.
	const double ReleaseJ = Relativity::ComputeReactionEnergy(0.001, 0.0009).EnergyReleasedJ;
	const Visualization::FProportionalScale Compare = Visualization::MakeProportionalScale(ReleaseJ, RestJ);
	PhysicaTest::TestExact(*this, TEXT("shared scale"), Compare.FullScale, 1e14);
	PhysicaTest::TestRelative(*this, TEXT("release on shared scale"), Compare.Fraction * Compare.FullScale, ReleaseJ, 1e-15);
	PhysicaTest::TestRelative(*this, TEXT("rest on shared scale"), Compare.ComparisonFraction * Compare.FullScale, RestJ, 1e-15);

	TestFalse(TEXT("zero has no value"), Visualization::MakeProportionalScale(0.0).bHasValue);
	TestFalse(TEXT("NaN has no value"), Visualization::MakeProportionalScale(PhysicaTest::NaN).bHasValue);
	const Visualization::FProportionalScale Absorbed = Visualization::MakeProportionalScale(-3e12);
	TestTrue(TEXT("negative flagged"), Absorbed.bNegative);
	PhysicaTest::TestRelative(*this, TEXT("negative magnitude"), Absorbed.Fraction * Absorbed.FullScale, 3e12, 1e-15);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaMassAccountingTest, "Physica.Presentation.Visualization.MassAccounting", PHYSICA_TEST_FLAGS)
bool FPhysicaMassAccountingTest::RunTest(const FString& Parameters)
{
	const Visualization::FMassAccounting Example = Visualization::MakeMassAccounting(0.001, 0.0009, DBL_EPSILON * 0.001);
	TestTrue(TEXT("valid"), Example.bValid);
	PhysicaTest::TestRelative(*this, TEXT("final bar 90%"), Example.FinalFraction, 0.9, 1e-15);
	PhysicaTest::TestRelative(*this, TEXT("difference 10%"), Example.DifferenceFraction, 0.1, 1e-14);
	// The final mass is always drawn: the bars account for all of the initial mass.
	PhysicaTest::TestRelative(*this, TEXT("final + difference = initial"), Example.FinalFraction + Example.DifferenceFraction, 1.0, 1e-15);
	PhysicaTest::TestExact(*this, TEXT("no magnification needed"), Example.InsetMagnification, 1.0);

	// A nuclear-sized defect (0.07%) is magnified 1000x in a labelled inset.
	const Visualization::FMassAccounting Small = Visualization::MakeMassAccounting(1.0, 0.9993, DBL_EPSILON);
	PhysicaTest::TestExact(*this, TEXT("x1000 inset"), Small.InsetMagnification, 1000.0);
	PhysicaTest::TestRelative(*this, TEXT("inset bar 70%"), Small.InsetDifferenceFraction, 0.7, 1e-9);
	TestTrue(TEXT("inset bar readable"), Small.InsetDifferenceFraction >= 0.1 && Small.InsetDifferenceFraction <= 1.0);

	const Visualization::FMassAccounting Same = Visualization::MakeMassAccounting(1.0, 1.0, DBL_EPSILON);
	TestTrue(TEXT("equal masses: below resolution"), Same.bBelowResolution);
	PhysicaTest::TestExact(*this, TEXT("no inset bar"), Same.InsetDifferenceFraction, 0.0);

	TestTrue(TEXT("energy input: negative difference"), Visualization::MakeMassAccounting(0.0009, 0.001, DBL_EPSILON).DifferenceFraction < 0.0);
	TestFalse(TEXT("zero initial mass is invalid"), Visualization::MakeMassAccounting(0.0, 0.0, 0.0).bValid);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaGraphTest, "Physica.Presentation.Visualization.LinearGraph", PHYSICA_TEST_FLAGS)
bool FPhysicaGraphTest::RunTest(const FString& Parameters)
{
	const double C2 = Relativity::ComputeRestEnergy(1.0).RestEnergyJ;
	const TArray<Visualization::FGraphPoint> Points = Visualization::MakeLinearGraph(C2, 0.002, 5);
	if (TestEqual(TEXT("five points"), Points.Num(), 5))
	{
		PhysicaTest::TestExact(*this, TEXT("starts at origin"), Points[0].Y, 0.0);
		PhysicaTest::TestExact(*this, TEXT("ends at x max"), Points[4].X, 0.002);
		PhysicaTest::TestRelative(*this, TEXT("end matches the calculator"), Points[4].Y, Relativity::ComputeRestEnergy(0.002).RestEnergyJ, 1e-15);
		PhysicaTest::TestRelative(*this, TEXT("midpoint is half"), Points[2].Y, Points[4].Y / 2.0, 1e-15);
	}
	TestEqual(TEXT("point count clamps"), Visualization::MakeLinearGraph(1.0, 1.0, 1).Num(), 2);
	TestEqual(TEXT("empty range"), Visualization::MakeLinearGraph(1.0, 0.0, 5).Num(), 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
