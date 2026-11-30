#include "PhysicaTestUtils.h"
#include "PhysicaConstants.h"
#include "Relativity/MassEnergy.h"
#include <cmath>

#if WITH_DEV_AUTOMATION_TESTS

using namespace Physica;
using namespace Physica::Relativity;

// EXP-REL-001 acceptance tests 1-6 and 12, and docs/08 "Formula test requirements".

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaRestEnergyReferenceTest, "Physica.Physics.MassEnergy.RestEnergyReference", PHYSICA_TEST_FLAGS)
bool FPhysicaRestEnergyReferenceTest::RunTest(const FString& Parameters)
{
	// Acceptance 1: m = 0 returns E0 = 0 (and +0, so the display never reads "-0 J").
	const FRestEnergyResult Zero = ComputeRestEnergy(0.0);
	TestTrue(TEXT("m = 0 is valid"), Zero.IsValid());
	PhysicaTest::TestExact(*this, TEXT("E0(0)"), Zero.RestEnergyJ, 0.0);
	const FRestEnergyResult NegativeZero = ComputeRestEnergy(-0.0);
	TestTrue(TEXT("m = -0 is valid"), NegativeZero.IsValid());
	TestFalse(TEXT("E0(-0) is +0"), std::signbit(NegativeZero.RestEnergyJ));

	// Acceptance 2 / A-007: 1 g. Exact value 0.001 * 299792458^2 = 89875517873681.764 J.
	const FRestEnergyResult OneGram = ComputeRestEnergy(0.001);
	TestTrue(TEXT("1 g is valid"), OneGram.IsValid());
	PhysicaTest::TestRelative(*this, TEXT("E0(1 g)"), OneGram.RestEnergyJ, 89875517873681.764, 1e-15);

	PhysicaTest::TestExact(*this, TEXT("E0(1 kg) == c^2"), ComputeRestEnergy(1.0).RestEnergyJ, Constants::SpeedOfLightSquaredM2PerS2);
	PhysicaTest::TestRelative(*this, TEXT("E0(1000 kg)"), ComputeRestEnergy(1000.0).RestEnergyJ, 8.9875517873681764e19, 1e-15);
	PhysicaTest::TestRelative(*this, TEXT("E0(1e-12 kg)"), ComputeRestEnergy(1e-12).RestEnergyJ, 89875.517873681764, 1e-15);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaRestEnergyLinearityTest, "Physica.Physics.MassEnergy.Linearity", PHYSICA_TEST_FLAGS)
bool FPhysicaRestEnergyLinearityTest::RunTest(const FString& Parameters)
{
	// Acceptance 3: doubling m doubles E0. Scaling by 2 is exact in binary floating point,
	// so this must hold exactly, not just within tolerance.
	for (const double Mass : { 1e-12, 1e-3, 0.1, 1.0, 7.5, 500.0 })
	{
		const double Single = ComputeRestEnergy(Mass).RestEnergyJ;
		const double Double = ComputeRestEnergy(2.0 * Mass).RestEnergyJ;
		PhysicaTest::TestExact(*this, FString::Printf(TEXT("E0(2 x %g kg)"), Mass), Double, 2.0 * Single);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaRestEnergyInvalidTest, "Physica.Physics.MassEnergy.RejectsInvalidMass", PHYSICA_TEST_FLAGS)
bool FPhysicaRestEnergyInvalidTest::RunTest(const FString& Parameters)
{
	// Acceptance 4: negative, NaN and infinite input rejected with a specific reason.
	struct FCase { double Mass; EMassEnergyError Expected; const TCHAR* Name; };
	const FCase Cases[] =
	{
		{ -1.0,                                    EMassEnergyError::NegativeMass,   TEXT("-1 kg") },
		{ -1e-300,                                 EMassEnergyError::NegativeMass,   TEXT("-1e-300 kg") },
		{ PhysicaTest::NaN,      EMassEnergyError::NonFiniteMass,  TEXT("NaN") },
		{ PhysicaTest::Infinity,      EMassEnergyError::NonFiniteMass,  TEXT("+infinity") },
		{ -PhysicaTest::Infinity,     EMassEnergyError::NonFiniteMass,  TEXT("-infinity") },
		{ 1e300,                                   EMassEnergyError::ResultOverflow, TEXT("1e300 kg (E0 overflows)") },
	};
	for (const FCase& Case : Cases)
	{
		const FRestEnergyResult Result = ComputeRestEnergy(Case.Mass);
		TestEqual(FString::Printf(TEXT("%s error"), Case.Name), FString(LexToString(Result.Error)), FString(LexToString(Case.Expected)));
		PhysicaTest::TestExact(*this, FString::Printf(TEXT("%s energy stays 0"), Case.Name), Result.RestEnergyJ, 0.0);
	}
	TestTrue(TEXT("1e291 kg is still finite"), ComputeRestEnergy(1e291).IsValid());

	// Data files refer to these codes; renaming one is a breaking change.
	TestEqual(TEXT("code negative_mass"), FString(LexToString(EMassEnergyError::NegativeMass)), FString(TEXT("negative_mass")));
	TestEqual(TEXT("code non_finite_mass"), FString(LexToString(EMassEnergyError::NonFiniteMass)), FString(TEXT("non_finite_mass")));
	TestEqual(TEXT("code final_mass_exceeds_initial"), FString(LexToString(EMassEnergyError::FinalMassExceedsInitial)), FString(TEXT("final_mass_exceeds_initial")));
	TestEqual(TEXT("code result_overflow"), FString(LexToString(EMassEnergyError::ResultOverflow)), FString(TEXT("result_overflow")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaReactionEnergyTest, "Physica.Physics.MassEnergy.ReactionMassDefect", PHYSICA_TEST_FLAGS)
bool FPhysicaReactionEnergyTest::RunTest(const FString& Parameters)
{
	// Illustrative example from the EXP-REL-001 spec: a 0.0001 kg defect releases ~8.987551787e12 J.
	const FReactionEnergyResult Release = ComputeReactionEnergy(0.001, 0.0009);
	TestTrue(TEXT("release is valid"), Release.IsValid());
	TestTrue(TEXT("release direction"), Release.Direction == EReactionEnergyDirection::Released);
	PhysicaTest::TestRelative(*this, TEXT("mass defect"), Release.MassDefectKg, 1e-4, 1e-15);
	PhysicaTest::TestRelative(*this, TEXT("energy released"), Release.EnergyReleasedJ, 8987551787368.1764, 1e-15);
	PhysicaTest::TestExact(*this, TEXT("energy = defect * c^2"), Release.EnergyReleasedJ, Release.MassDefectKg * Constants::SpeedOfLightSquaredM2PerS2);

	// Acceptance 5: equal masses release nothing.
	const FReactionEnergyResult NoChange = ComputeReactionEnergy(0.001, 0.001);
	TestTrue(TEXT("equal masses valid"), NoChange.IsValid());
	TestTrue(TEXT("equal masses direction"), NoChange.Direction == EReactionEnergyDirection::NoChange);
	PhysicaTest::TestExact(*this, TEXT("equal masses energy"), NoChange.EnergyReleasedJ, 0.0);
	TestFalse(TEXT("equal masses energy is +0"), std::signbit(NoChange.EnergyReleasedJ));

	// Acceptance 6: final > initial is rejected in positive-release mode...
	const FReactionEnergyResult Rejected = ComputeReactionEnergy(0.0009, 0.001);
	TestEqual(TEXT("final > initial rejected"), FString(LexToString(Rejected.Error)), FString(TEXT("final_mass_exceeds_initial")));

	// ...or reported as energy absorbed, with the sign convention made explicit.
	const FReactionEnergyResult Absorbed = ComputeReactionEnergy(0.0009, 0.001, EReactionSignConvention::AllowEnergyInput);
	TestTrue(TEXT("energy input valid"), Absorbed.IsValid());
	TestTrue(TEXT("energy input direction"), Absorbed.Direction == EReactionEnergyDirection::Absorbed);
	TestTrue(TEXT("energy input is negative"), Absorbed.EnergyReleasedJ < 0.0);
	PhysicaTest::TestExact(*this, TEXT("energy input mirrors release"), Absorbed.EnergyReleasedJ, -ComputeReactionEnergy(0.001, 0.0009).EnergyReleasedJ);

	// Invalid inputs on either side.
	TestEqual(TEXT("negative initial"), FString(LexToString(ComputeReactionEnergy(-1.0, 0.0).Error)), FString(TEXT("negative_mass")));
	TestEqual(TEXT("negative final"), FString(LexToString(ComputeReactionEnergy(1.0, -1.0).Error)), FString(TEXT("negative_mass")));
	TestEqual(TEXT("NaN final"), FString(LexToString(ComputeReactionEnergy(1.0, PhysicaTest::NaN).Error)), FString(TEXT("non_finite_mass")));

	// Numerical resolution: 1 - 1e-17 rounds to 1 in double precision, so the defect is unresolvable.
	const FReactionEnergyResult Tiny = ComputeReactionEnergy(1.0, 1.0 - 1e-17);
	TestTrue(TEXT("sub-resolution difference is valid"), Tiny.IsValid());
	TestTrue(TEXT("sub-resolution difference is flagged"), Tiny.IsBelowNumericalResolution());
	PhysicaTest::TestExact(*this, TEXT("resolution = eps * max mass"), Tiny.MassResolutionKg, DBL_EPSILON);
	TestFalse(TEXT("0.5 kg defect is resolvable"), ComputeReactionEnergy(1.0, 0.5).IsBelowNumericalResolution());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
