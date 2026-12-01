#include "PhysicaTestUtils.h"
#include "PhysicaConstants.h"
#include "PhysicaWorldPhysics.h"
#include "Math/RandomStream.h"
#include "Algo/AllOf.h"
#include "Algo/Count.h"
#include "Algo/IsSorted.h"
#include <cmath>

#if WITH_DEV_AUTOMATION_TESTS

// Formula tests for the world signature experiments (DECISIONS D-016). The experiment JSON files
// pin reference values; these tests add what data cannot express: conservation laws checked over
// many generated inputs, symmetry, determinism and every rejection path.

using namespace Physica;

namespace
{
	bool ExpectNear(FAutomationTestBase& Test, const FString& What, double Actual, double Expected, double Tolerance)
	{
		if (FMath::Abs(Actual - Expected) <= Tolerance)
		{
			return true;
		}
		Test.AddError(FString::Printf(TEXT("%s: expected %.17g, got %.17g (difference %.3g > %.3g)"), *What, Expected, Actual, FMath::Abs(Actual - Expected), Tolerance));
		return false;
	}

	void ExpectError(FAutomationTestBase& Test, const FString& What, EPhysicsError Actual, EPhysicsError Expected)
	{
		Test.TestEqual(What, FString(LexToString(Actual)), FString(LexToString(Expected)));
	}

	/** Uniform double in [Lo, Hi) from the stream (the stream itself works in float). */
	double Uniform(FRandomStream& Stream, double Lo, double Hi)
	{
		return Lo + (Hi - Lo) * static_cast<double>(Stream.GetFraction());
	}

	constexpr double LightYearM = 9460730472580800.0;
	constexpr double JulianYearS = 31557600.0;
	constexpr double AstronomicalUnitM = 149597870700.0;

	Waves::FDoubleSlit GreenLaserSlits()
	{
		Waves::FDoubleSlit S;
		S.WavelengthM = 532e-9;
		S.SlitSeparationM = 0.25e-3;
		S.SlitWidthM = 0.05e-3;
		S.ScreenDistanceM = 2.0;
		return S;
	}
}

// ------------------------------------------------------------------ Shared

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaWorldErrorCodesTest, "Physica.Physics.World.ErrorCodes", PHYSICA_TEST_FLAGS)
bool FPhysicaWorldErrorCodesTest::RunTest(const FString& Parameters)
{
	// The codes are the strings experiment JSON uses in "expected_error"; they must never change silently.
	TestEqual(TEXT("none"), FString(LexToString(EPhysicsError::None)), FString(TEXT("none")));
	TestEqual(TEXT("no_collision"), FString(LexToString(EPhysicsError::NoCollision)), FString(TEXT("no_collision")));
	TestEqual(TEXT("below_absolute_zero"), FString(LexToString(EPhysicsError::BelowAbsoluteZero)), FString(TEXT("below_absolute_zero")));
	TestEqual(TEXT("speed_not_below_light"), FString(LexToString(EPhysicsError::SpeedNotBelowLight)), FString(TEXT("speed_not_below_light")));
	TestEqual(TEXT("out_of_range"), FString(LexToString(EPhysicsError::OutOfRange)), FString(TEXT("out_of_range")));
	TestEqual(TEXT("result_overflow"), FString(LexToString(EPhysicsError::ResultOverflow)), FString(TEXT("result_overflow")));

	// G is a measured constant: CODATA 2022 recommended value, not exact (NIST "bg").
	PhysicaTest::TestExact(*this, TEXT("G"), Constants::GravitationalConstant, 6.67430e-11);
	return true;
}

// ------------------------------------------------------------------ W01 Mechanics

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaCollisionReferenceTest, "Physica.Physics.World.Mechanics.CollisionReference", PHYSICA_TEST_FLAGS)
bool FPhysicaCollisionReferenceTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Mechanics;

	// Elastic, equal masses: the carts exchange velocities exactly.
	const FCollisionResult Swap = ComputeCollision1D(1.0, 2.0, 1.0, 0.0, 1.0);
	TestTrue(TEXT("swap valid"), Swap.IsValid());
	PhysicaTest::TestExact(*this, TEXT("swap v1'"), Swap.V1AfterMps, 0.0);
	PhysicaTest::TestExact(*this, TEXT("swap v2'"), Swap.V2AfterMps, 2.0);
	PhysicaTest::TestExact(*this, TEXT("swap KE lost"), Swap.KineticEnergyLostJ, 0.0);
	TestFalse(TEXT("swap v1' is +0, not -0"), std::signbit(Swap.V1AfterMps));

	// Perfectly inelastic: common velocity p / (m1 + m2); KE lost = mu dv^2 / 2.
	const FCollisionResult Stick = ComputeCollision1D(2.0, 3.0, 1.0, 0.0, 0.0);
	PhysicaTest::TestExact(*this, TEXT("stick v1'"), Stick.V1AfterMps, 2.0);
	PhysicaTest::TestExact(*this, TEXT("stick v2'"), Stick.V2AfterMps, 2.0);
	PhysicaTest::TestRelative(*this, TEXT("stick KE lost"), Stick.KineticEnergyLostJ, 3.0, 1e-15);

	// Head-on with opposite velocities.
	const FCollisionResult HeadOn = ComputeCollision1D(1.0, 3.0, 2.0, -3.0, 1.0);
	PhysicaTest::TestRelative(*this, TEXT("head-on v1'"), HeadOn.V1AfterMps, -5.0, 1e-15);
	PhysicaTest::TestRelative(*this, TEXT("head-on v2'"), HeadOn.V2AfterMps, 1.0, 1e-15);
	PhysicaTest::TestRelative(*this, TEXT("head-on momentum"), HeadOn.MomentumAfterKgMps, -3.0, 1e-15);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaCollisionInvariantsTest, "Physica.Physics.World.Mechanics.ConservationOverGeneratedInputs", PHYSICA_TEST_FLAGS)
bool FPhysicaCollisionInvariantsTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Mechanics;

	FRandomStream Stream(20261130);
	int32 Failures = 0;
	for (int32 Case = 0; Case < 2000 && Failures < 5; ++Case)
	{
		const double M1 = FMath::Pow(10.0, Uniform(Stream, -2.0, 2.0));
		const double M2 = FMath::Pow(10.0, Uniform(Stream, -2.0, 2.0));
		const double V2 = Uniform(Stream, -20.0, 20.0);
		const double V1 = V2 + Uniform(Stream, 1e-3, 40.0);
		const double E = Uniform(Stream, 0.0, 1.0);
		const FCollisionResult R = ComputeCollision1D(M1, V1, M2, V2, E);
		const FString What = FString::Printf(TEXT("case %d (m1=%g v1=%g m2=%g v2=%g e=%g)"), Case, M1, V1, M2, V2, E);

		const double MomentumScale = M1 * FMath::Abs(V1) + M2 * FMath::Abs(V2);
		const double EnergyScale = R.KineticEnergyBeforeJ;
		bool bOk = R.IsValid();
		// Momentum is conserved for every restitution.
		bOk &= FMath::Abs(R.MomentumAfterKgMps - R.MomentumBeforeKgMps) <= 1e-12 * MomentumScale;
		// Newton's experimental law: separation speed = e * approach speed.
		bOk &= FMath::Abs((R.V2AfterMps - R.V1AfterMps) - E * (V1 - V2)) <= 1e-12 * (FMath::Abs(V1) + FMath::Abs(V2) + 1.0);
		// Energy bookkeeping: before = after + transformed, and nothing is created.
		bOk &= FMath::Abs(R.KineticEnergyBeforeJ - R.KineticEnergyAfterJ - R.KineticEnergyLostJ) <= 1e-10 * EnergyScale;
		bOk &= R.KineticEnergyLostJ >= 0.0;
		if (!bOk)
		{
			++Failures;
			AddError(What + FString::Printf(TEXT(": p %.17g -> %.17g, KE %.17g -> %.17g lost %.17g"),
				R.MomentumBeforeKgMps, R.MomentumAfterKgMps, R.KineticEnergyBeforeJ, R.KineticEnergyAfterJ, R.KineticEnergyLostJ));
		}
	}
	TestEqual(TEXT("generated cases that broke a conservation law"), Failures, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaCollisionRejectionTest, "Physica.Physics.World.Mechanics.Rejections", PHYSICA_TEST_FLAGS)
bool FPhysicaCollisionRejectionTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Mechanics;
	ExpectError(*this, TEXT("NaN mass"), ComputeCollision1D(PhysicaTest::NaN, 1, 1, 0, 1).Error, EPhysicsError::NonFiniteInput);
	ExpectError(*this, TEXT("infinite velocity"), ComputeCollision1D(1, PhysicaTest::Infinity, 1, 0, 1).Error, EPhysicsError::NonFiniteInput);
	ExpectError(*this, TEXT("zero mass"), ComputeCollision1D(0, 1, 1, 0, 1).Error, EPhysicsError::NonPositiveMass);
	ExpectError(*this, TEXT("negative mass"), ComputeCollision1D(1, 1, -1, 0, 1).Error, EPhysicsError::NonPositiveMass);
	ExpectError(*this, TEXT("restitution below 0"), ComputeCollision1D(1, 1, 1, 0, -0.1).Error, EPhysicsError::OutOfRange);
	ExpectError(*this, TEXT("restitution above 1"), ComputeCollision1D(1, 1, 1, 0, 1.1).Error, EPhysicsError::OutOfRange);
	ExpectError(*this, TEXT("equal velocities"), ComputeCollision1D(1, 1, 1, 1, 1).Error, EPhysicsError::NoCollision);
	ExpectError(*this, TEXT("separating"), ComputeCollision1D(1, -1, 1, 1, 1).Error, EPhysicsError::NoCollision);
	ExpectError(*this, TEXT("overflowing energy"), ComputeCollision1D(1e300, 1e300, 1, 0, 1).Error, EPhysicsError::ResultOverflow);
	return true;
}

// ------------------------------------------------------------------ W02 Thermodynamics

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaThermalExchangeTest, "Physica.Physics.World.Thermodynamics.ExchangeAndSecondLaw", PHYSICA_TEST_FLAGS)
bool FPhysicaThermalExchangeTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Thermodynamics;

	const FThermalExchangeResult Equal = ComputeThermalExchange(1, 1000, 400, 1, 1000, 300);
	PhysicaTest::TestExact(*this, TEXT("equal capacities meet halfway"), Equal.EquilibriumTemperatureK, 350.0);
	PhysicaTest::TestExact(*this, TEXT("heat 1 -> 2"), Equal.HeatFrom1To2J, 50000.0);
	// 1000 ln(350/400) + 1000 ln(350/300) = 1000 ln(49/48).
	PhysicaTest::TestRelative(*this, TEXT("entropy change"), Equal.EntropyChangeJPerK, 1000.0 * std::log(49.0 / 48.0), 1e-12);

	// Swapping the bodies reverses the heat flow and changes nothing else.
	const FThermalExchangeResult A = ComputeThermalExchange(0.3, 4186, 353.15, 2.0, 900, 293.15);
	const FThermalExchangeResult B = ComputeThermalExchange(2.0, 900, 293.15, 0.3, 4186, 353.15);
	PhysicaTest::TestRelative(*this, TEXT("swap: same T_eq"), B.EquilibriumTemperatureK, A.EquilibriumTemperatureK, 1e-15);
	PhysicaTest::TestRelative(*this, TEXT("swap: heat reversed"), B.HeatFrom1To2J, -A.HeatFrom1To2J, 1e-12);
	PhysicaTest::TestRelative(*this, TEXT("swap: same entropy"), B.EntropyChangeJPerK, A.EntropyChangeJPerK, 1e-12);

	const FThermalExchangeResult Same = ComputeThermalExchange(2, 500, 300, 1, 900, 300);
	PhysicaTest::TestExact(*this, TEXT("equal temperatures: no heat"), Same.HeatFrom1To2J, 0.0);
	PhysicaTest::TestExact(*this, TEXT("equal temperatures: no entropy change"), Same.EntropyChangeJPerK, 0.0);

	FRandomStream Stream(42);
	int32 Failures = 0;
	for (int32 Case = 0; Case < 2000 && Failures < 5; ++Case)
	{
		const double M1 = Uniform(Stream, 0.001, 100.0), C1 = Uniform(Stream, 100.0, 20000.0), T1 = Uniform(Stream, 1.0, 2000.0);
		const double M2 = Uniform(Stream, 0.001, 100.0), C2 = Uniform(Stream, 100.0, 20000.0), T2 = Uniform(Stream, 1.0, 2000.0);
		const FThermalExchangeResult R = ComputeThermalExchange(M1, C1, T1, M2, C2, T2);
		bool bOk = R.IsValid();
		// T_eq lies between the starting temperatures.
		bOk &= R.EquilibriumTemperatureK >= FMath::Min(T1, T2) * (1.0 - 1e-15) && R.EquilibriumTemperatureK <= FMath::Max(T1, T2) * (1.0 + 1e-15);
		// First law: what body 1 loses, body 2 gains.
		const double Gained2 = M2 * C2 * (R.EquilibriumTemperatureK - T2);
		// T_eq carries rounding of order eps * T, so compare against the total thermal energy scale.
		bOk &= FMath::Abs(R.HeatFrom1To2J - Gained2) <= 1e-12 * (M1 * C1 * T1 + M2 * C2 * T2);
		// Second law: total entropy of the isolated pair never decreases.
		bOk &= R.EntropyChangeJPerK >= -1e-9 * (M1 * C1 + M2 * C2);
		// Heat flows from hot to cold.
		// Heat never flows from cold to hot (a tiny difference can round to zero flow).
		bOk &= (T1 > T2) ? R.HeatFrom1To2J >= 0.0 : (T1 < T2 ? R.HeatFrom1To2J <= 0.0 : true);
		if (!bOk)
		{
			++Failures;
			AddError(FString::Printf(TEXT("case %d: T1=%g T2=%g -> T_eq=%.17g Q=%.17g dS=%.17g"), Case, T1, T2, R.EquilibriumTemperatureK, R.HeatFrom1To2J, R.EntropyChangeJPerK));
		}
	}
	TestEqual(TEXT("generated cases that broke the first or second law"), Failures, 0);

	ExpectError(*this, TEXT("absolute zero"), ComputeThermalExchange(1, 1000, 0, 1, 1000, 300).Error, EPhysicsError::BelowAbsoluteZero);
	ExpectError(*this, TEXT("negative kelvin"), ComputeThermalExchange(1, 1000, 300, 1, 1000, -5).Error, EPhysicsError::BelowAbsoluteZero);
	ExpectError(*this, TEXT("zero mass"), ComputeThermalExchange(0, 1000, 300, 1, 1000, 300).Error, EPhysicsError::NonPositiveMass);
	ExpectError(*this, TEXT("zero specific heat"), ComputeThermalExchange(1, 0, 300, 1, 1000, 300).Error, EPhysicsError::NonPositiveValue);
	ExpectError(*this, TEXT("NaN temperature"), ComputeThermalExchange(1, 1000, PhysicaTest::NaN, 1, 1000, 300).Error, EPhysicsError::NonFiniteInput);
	return true;
}

// ------------------------------------------------------------------ W03 Electricity & Magnetism

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaCircuitTest, "Physica.Physics.World.Electromagnetism.SeriesAndParallel", PHYSICA_TEST_FLAGS)
bool FPhysicaCircuitTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Electromagnetism;

	const FTwoResistorCircuitResult Series = SolveTwoResistorCircuit(9, 100, 200, ECircuitTopology::Series);
	PhysicaTest::TestExact(*this, TEXT("series R"), Series.EquivalentResistanceOhm, 300.0);
	PhysicaTest::TestRelative(*this, TEXT("series I"), Series.SourceCurrentA, 0.03, 1e-15);
	PhysicaTest::TestRelative(*this, TEXT("series V1"), Series.Voltage1V, 3.0, 1e-15);
	PhysicaTest::TestRelative(*this, TEXT("series V2"), Series.Voltage2V, 6.0, 1e-15);

	const FTwoResistorCircuitResult Parallel = SolveTwoResistorCircuit(9, 100, 200, ECircuitTopology::Parallel);
	PhysicaTest::TestRelative(*this, TEXT("parallel R"), Parallel.EquivalentResistanceOhm, 200.0 / 3.0, 1e-15);
	PhysicaTest::TestRelative(*this, TEXT("parallel I"), Parallel.SourceCurrentA, 0.135, 1e-15);
	PhysicaTest::TestRelative(*this, TEXT("parallel I1"), Parallel.Current1A, 0.09, 1e-15);

	// Kirchhoff's laws and power balance over generated circuits.
	FRandomStream Stream(7);
	int32 Failures = 0;
	for (int32 Case = 0; Case < 1000 && Failures < 5; ++Case)
	{
		const double V = Uniform(Stream, 0.0, 24.0);
		const double R1 = FMath::Pow(10.0, Uniform(Stream, 0.0, 6.0));
		const double R2 = FMath::Pow(10.0, Uniform(Stream, 0.0, 6.0));
		const FTwoResistorCircuitResult S = SolveTwoResistorCircuit(V, R1, R2, ECircuitTopology::Series);
		const FTwoResistorCircuitResult P = SolveTwoResistorCircuit(V, R1, R2, ECircuitTopology::Parallel);
		const double Tol = 1e-12;
		bool bOk = S.IsValid() && P.IsValid();
		bOk &= FMath::Abs(S.Voltage1V + S.Voltage2V - V) <= Tol * (V + 1.0);                                  // KVL
		bOk &= FMath::Abs(P.Current1A + P.Current2A - P.SourceCurrentA) <= Tol * (P.SourceCurrentA + 1e-12);  // KCL
		bOk &= FMath::Abs(S.SourcePowerW - (S.Current1A * S.Voltage1V + S.Current2A * S.Voltage2V)) <= 1e-11 * (S.SourcePowerW + 1e-12);
		bOk &= FMath::Abs(P.SourcePowerW - (P.Current1A * P.Voltage1V + P.Current2A * P.Voltage2V)) <= 1e-11 * (P.SourcePowerW + 1e-12);
		// Series exceeds the larger resistor; parallel is below the smaller one.
		bOk &= S.EquivalentResistanceOhm > FMath::Max(R1, R2) && P.EquivalentResistanceOhm < FMath::Min(R1, R2);
		if (!bOk)
		{
			++Failures;
			AddError(FString::Printf(TEXT("case %d: V=%g R1=%g R2=%g"), Case, V, R1, R2));
		}
	}
	TestEqual(TEXT("generated circuits that broke Kirchhoff's laws"), Failures, 0);

	const FTwoResistorCircuitResult Off = SolveTwoResistorCircuit(0, 100, 200, ECircuitTopology::Parallel);
	TestTrue(TEXT("0 V is valid"), Off.IsValid());
	TestFalse(TEXT("0 V current is +0"), std::signbit(Off.SourceCurrentA));
	ExpectError(*this, TEXT("zero resistance"), SolveTwoResistorCircuit(9, 0, 200, ECircuitTopology::Series).Error, EPhysicsError::NonPositiveValue);
	ExpectError(*this, TEXT("negative resistance"), SolveTwoResistorCircuit(9, 100, -1, ECircuitTopology::Parallel).Error, EPhysicsError::NonPositiveValue);
	ExpectError(*this, TEXT("NaN voltage"), SolveTwoResistorCircuit(PhysicaTest::NaN, 100, 200, ECircuitTopology::Series).Error, EPhysicsError::NonFiniteInput);
	return true;
}

// ------------------------------------------------------------------ W04 Light & Waves

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaDoubleSlitTest, "Physica.Physics.World.Waves.DoubleSlitPattern", PHYSICA_TEST_FLAGS)
bool FPhysicaDoubleSlitTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Waves;
	const FDoubleSlit S = GreenLaserSlits();
	ExpectError(*this, TEXT("green laser setup valid"), ValidateDoubleSlit(S), EPhysicsError::None);

	PhysicaTest::TestRelative(*this, TEXT("fringe spacing lambda L / d"), FringeSpacingM(S), 4.256e-3, 1e-14);

	double Angle = -1.0;
	ExpectError(*this, TEXT("order 0"), BrightFringeAngleRad(S, 0, Angle), EPhysicsError::None);
	PhysicaTest::TestExact(*this, TEXT("order 0 angle"), Angle, 0.0);
	ExpectError(*this, TEXT("order 1"), BrightFringeAngleRad(S, 1, Angle), EPhysicsError::None);
	PhysicaTest::TestRelative(*this, TEXT("order 1 angle"), Angle, std::asin(532e-9 / 0.25e-3), 1e-15);
	ExpectError(*this, TEXT("order beyond 90 degrees"), BrightFringeAngleRad(S, 1000, Angle), EPhysicsError::OrderNotPossible);

	PhysicaTest::TestExact(*this, TEXT("centre is the brightest point"), RelativeIntensity(S, 0.0), 1.0);
	// First dark fringe: d sin(theta) = lambda / 2 exactly, i.e. y = L tan(theta).
	const double DarkY = S.ScreenDistanceM * std::tan(std::asin(0.5 * S.WavelengthM / S.SlitSeparationM));
	ExpectNear(*this, TEXT("first dark fringe"), RelativeIntensity(S, DarkY), 0.0, 1e-24);
	// First diffraction minimum (a sin(theta) = lambda) is dark whatever the interference term does.
	const double EnvelopeZeroY = S.ScreenDistanceM * std::tan(std::asin(S.WavelengthM / S.SlitWidthM));
	ExpectNear(*this, TEXT("first diffraction minimum"), RelativeIntensity(S, EnvelopeZeroY), 0.0, 1e-24);

	int32 Failures = 0;
	for (int32 I = 0; I <= 400; ++I)
	{
		const double Y = I * 1e-4;
		const double Plus = RelativeIntensity(S, Y);
		const double Minus = RelativeIntensity(S, -Y);
		if (FMath::Abs(Plus - Minus) > 1e-15 || Plus < 0.0 || Plus > 1.0 + 1e-15)
		{
			++Failures;
		}
	}
	TestEqual(TEXT("points where the pattern is asymmetric or outside [0, 1]"), Failures, 0);

	// Fractions: the whole screen is 1, and a wider window never holds less.
	PhysicaTest::TestRelative(*this, TEXT("whole screen fraction"), IntensityFraction(S, 0.02, 0.02), 1.0, 1e-15);
	TestTrue(TEXT("fraction grows with the window"), IntensityFraction(S, 0.002, 0.02) < IntensityFraction(S, 0.004, 0.02));

	FDoubleSlit Overlap = S;
	Overlap.SlitWidthM = S.SlitSeparationM;
	ExpectError(*this, TEXT("overlapping slits"), ValidateDoubleSlit(Overlap), EPhysicsError::OutOfRange);
	FDoubleSlit Zero = S;
	Zero.WavelengthM = 0.0;
	ExpectError(*this, TEXT("zero wavelength"), ValidateDoubleSlit(Zero), EPhysicsError::NonPositiveValue);
	FDoubleSlit NotFinite = S;
	NotFinite.ScreenDistanceM = PhysicaTest::Infinity;
	ExpectError(*this, TEXT("infinite distance"), ValidateDoubleSlit(NotFinite), EPhysicsError::NonFiniteInput);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaIntensityIntegralTest, "Physica.Physics.World.Waves.IntegralResolvesFringes", PHYSICA_TEST_FLAGS)
bool FPhysicaIntensityIntegralTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Waves;
	// A screen spanning ~1000 fringes (WAV-003 extreme: d = 2 mm, lambda = 380 nm, L = 0.5 m, +/- 5 cm).
	FDoubleSlit S;
	S.WavelengthM = 380e-9;
	S.SlitSeparationM = 2e-3;
	S.SlitWidthM = 5e-5;
	S.ScreenDistanceM = 0.5;
	const double Coarse = IntegrateRelativeIntensity(S, 0.05, 2);       // the per-fringe floor sets the resolution
	const double Fine = IntegrateRelativeIntensity(S, 0.05, 2000000);   // far finer than needed
	PhysicaTest::TestRelative(*this, TEXT("per-fringe resolution converges"), Coarse, Fine, 1e-6);
	return true;
}

// ------------------------------------------------------------------ W05 Quantum

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaDetectionStatisticsTest, "Physica.Physics.World.Quantum.DetectionStatistics", PHYSICA_TEST_FLAGS)
bool FPhysicaDetectionStatisticsTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Quantum;
	const Waves::FDoubleSlit S = GreenLaserSlits();

	TArray<double> First, Again, Other;
	const FDetectionStatistics A = SampleDetections(S, 0.02, 5000, 11, &First);
	const FDetectionStatistics B = SampleDetections(S, 0.02, 5000, 11, &Again);
	const FDetectionStatistics C = SampleDetections(S, 0.02, 5000, 12, &Other);
	TestTrue(TEXT("valid"), A.IsValid() && B.IsValid() && C.IsValid());
	TestEqual(TEXT("one position per detection"), First.Num(), 5000);
	TestTrue(TEXT("same seed, same detections"), First == Again);
	TestFalse(TEXT("different seed, different detections"), First == Other);
	TestTrue(TEXT("all detections on the screen"), Algo::AllOf(First, [](double Y) { return Y >= -0.02 && Y <= 0.02; }));

	// The central fringe count follows the binomial distribution around the predicted fraction.
	// For N = 100000 the standard deviation is ~0.0013; the seed is fixed, so this is deterministic.
	const FDetectionStatistics Many = SampleDetections(S, 0.02, 100000, 2026);
	ExpectNear(*this, TEXT("many detections approach the distribution"), Many.CentralFringeFraction, Many.ExpectedCentralFringeFraction, 0.006);
	TestEqual(TEXT("count and fraction agree"), Many.CentralFringeFraction, static_cast<double>(Many.CentralFringeDetections) / 100000.0);

	ExpectError(*this, TEXT("zero detections"), SampleDetections(S, 0.02, 0, 1).Error, EPhysicsError::OutOfRange);
	ExpectError(*this, TEXT("too many detections"), SampleDetections(S, 0.02, 1000001, 1).Error, EPhysicsError::OutOfRange);
	ExpectError(*this, TEXT("zero screen"), SampleDetections(S, 0.0, 10, 1).Error, EPhysicsError::NonPositiveValue);
	// A screen far wider than the diffraction envelope would almost never record a hit: rejected, not looped on.
	ExpectError(*this, TEXT("screen too wide for the pattern"), SampleDetections(S, 50.0, 10, 1).Error, EPhysicsError::OutOfRange);
	Waves::FDoubleSlit Bad = S;
	Bad.SlitWidthM = 1.0;
	ExpectError(*this, TEXT("invalid slits"), SampleDetections(Bad, 0.02, 10, 1).Error, EPhysicsError::OutOfRange);
	return true;
}

// ------------------------------------------------------------------ W06 Relativity expansion

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaTwinJourneyTest, "Physica.Physics.World.Relativity.TwinJourney", PHYSICA_TEST_FLAGS)
bool FPhysicaTwinJourneyTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Relativity;

	PhysicaTest::TestExact(*this, TEXT("gamma(0)"), LorentzFactor(0.0), 1.0);
	PhysicaTest::TestRelative(*this, TEXT("gamma(0.6)"), LorentzFactor(0.6), 1.25, 1e-15);
	PhysicaTest::TestRelative(*this, TEXT("gamma(0.8)"), LorentzFactor(0.8), 5.0 / 3.0, 1e-15);
	// Close to c the (1 - b)(1 + b) form keeps precision; 0.999999 is not exact in binary, hence 1e-9.
	PhysicaTest::TestRelative(*this, TEXT("gamma(0.999999)"), LorentzFactor(0.999999), 1.0 / std::sqrt(1e-6 * 1.999999), 1e-9);

	const FTwinJourneyResult Trip = ComputeTwinJourney(3.0 * LightYearM, 0.6);
	TestTrue(TEXT("trip valid"), Trip.IsValid());
	PhysicaTest::TestRelative(*this, TEXT("home time 10 yr"), Trip.HomeTimeS, 10.0 * JulianYearS, 1e-15);
	PhysicaTest::TestRelative(*this, TEXT("traveller time 8 yr"), Trip.TravellerTimeS, 8.0 * JulianYearS, 1e-15);
	PhysicaTest::TestRelative(*this, TEXT("difference 2 yr"), Trip.TimeDifferenceS, 2.0 * JulianYearS, 1e-14);

	// The traveller always ages less, by exactly the factor gamma.
	for (const double Beta : { 0.01, 0.1, 0.5, 0.9, 0.99, 0.999999 })
	{
		const FTwinJourneyResult R = ComputeTwinJourney(LightYearM, Beta);
		TestTrue(FString::Printf(TEXT("beta %g: traveller younger"), Beta), R.TravellerTimeS < R.HomeTimeS);
		PhysicaTest::TestRelative(*this, FString::Printf(TEXT("beta %g: ratio is gamma"), Beta), R.HomeTimeS / R.TravellerTimeS, R.LorentzFactor, 1e-15);
	}

	const FTwinJourneyResult Stay = ComputeTwinJourney(0.0, 0.5);
	TestTrue(TEXT("zero distance valid"), Stay.IsValid());
	PhysicaTest::TestExact(*this, TEXT("zero distance, zero time"), Stay.HomeTimeS, 0.0);

	ExpectError(*this, TEXT("beta = 1"), ComputeTwinJourney(LightYearM, 1.0).Error, EPhysicsError::SpeedNotBelowLight);
	ExpectError(*this, TEXT("beta > 1"), ComputeTwinJourney(LightYearM, 1.5).Error, EPhysicsError::SpeedNotBelowLight);
	ExpectError(*this, TEXT("beta = 0"), ComputeTwinJourney(LightYearM, 0.0).Error, EPhysicsError::NonPositiveValue);
	ExpectError(*this, TEXT("negative distance"), ComputeTwinJourney(-1.0, 0.5).Error, EPhysicsError::NegativeValue);
	ExpectError(*this, TEXT("NaN beta"), ComputeTwinJourney(LightYearM, PhysicaTest::NaN).Error, EPhysicsError::NonFiniteInput);
	return true;
}

// ------------------------------------------------------------------ W07 Cosmos

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaKeplerOrbitTest, "Physica.Physics.World.Astrophysics.KeplerThirdLaw", PHYSICA_TEST_FLAGS)
bool FPhysicaKeplerOrbitTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Astrophysics;
	const double M = 1.989e30;

	const FOrbitResult One = ComputeKeplerOrbit(AstronomicalUnitM, M);
	TestTrue(TEXT("1 au valid"), One.IsValid());
	const double Mu = Constants::GravitationalConstant * M;
	PhysicaTest::TestRelative(*this, TEXT("period"), One.PeriodS, 2.0 * UE_DOUBLE_PI * std::sqrt(std::pow(AstronomicalUnitM, 3) / Mu), 1e-14);
	// Close to (not exactly) a year: the default mass is illustrative, so allow 0.1 %.
	PhysicaTest::TestRelative(*this, TEXT("about one year"), One.PeriodS, 365.25 * 86400.0, 1e-3);
	// For a circular orbit the speed is circumference / period.
	PhysicaTest::TestRelative(*this, TEXT("v = 2 pi a / T"), One.CircularSpeedMps, 2.0 * UE_DOUBLE_PI * AstronomicalUnitM / One.PeriodS, 1e-14);

	// Kepler's third law: T^2 / a^3 is the same for every orbit around the same mass.
	for (const double Scale : { 0.387, 4.0, 9.58, 30.07 })
	{
		const FOrbitResult R = ComputeKeplerOrbit(Scale * AstronomicalUnitM, M);
		PhysicaTest::TestRelative(*this, FString::Printf(TEXT("T ratio at %g au"), Scale), R.PeriodS / One.PeriodS, std::pow(Scale, 1.5), 1e-13);
	}

	TestTrue(TEXT("a heavier orbiting body shortens the period"), ComputeKeplerOrbit(AstronomicalUnitM, M, 1e29).PeriodS < One.PeriodS);
	ExpectError(*this, TEXT("zero orbit size"), ComputeKeplerOrbit(0.0, M).Error, EPhysicsError::NonPositiveValue);
	ExpectError(*this, TEXT("zero central mass"), ComputeKeplerOrbit(AstronomicalUnitM, 0.0).Error, EPhysicsError::NonPositiveMass);
	ExpectError(*this, TEXT("negative orbiting mass"), ComputeKeplerOrbit(AstronomicalUnitM, M, -1.0).Error, EPhysicsError::NonPositiveMass);
	ExpectError(*this, TEXT("NaN size"), ComputeKeplerOrbit(PhysicaTest::NaN, M).Error, EPhysicsError::NonFiniteInput);
	return true;
}

// ------------------------------------------------------------------ W08 Nuclear & Particle

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaDecayTest, "Physica.Physics.World.Nuclear.HalfLife", PHYSICA_TEST_FLAGS)
bool FPhysicaDecayTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Nuclear;

	// Whole numbers of half-lives leave powers of two.
	for (int32 N = 0; N <= 10; ++N)
	{
		const FDecayResult R = ComputeDecay(1e6, 10.0, 10.0 * N);
		PhysicaTest::TestRelative(*this, FString::Printf(TEXT("%d half-lives"), N), R.RemainingFraction, std::ldexp(1.0, -N), 1e-15);
	}

	// After one mean lifetime (T_half / ln 2) a fraction 1/e remains.
	const double HalfLife = 5730.0 * JulianYearS;
	const FDecayResult Tau = ComputeDecay(1.0, HalfLife, HalfLife / std::log(2.0));
	PhysicaTest::TestRelative(*this, TEXT("1/e after one mean lifetime"), Tau.RemainingFraction, std::exp(-1.0), 1e-14);

	// Activity is lambda N, so it halves with every half-life.
	const FDecayResult Start = ComputeDecay(1e6, 10.0, 0.0);
	const FDecayResult Later = ComputeDecay(1e6, 10.0, 10.0);
	PhysicaTest::TestRelative(*this, TEXT("activity at t=0 is N0 ln2 / T"), Start.ActivityBq, 1e6 * std::log(2.0) / 10.0, 1e-15);
	PhysicaTest::TestRelative(*this, TEXT("activity halves"), Later.ActivityBq, 0.5 * Start.ActivityBq, 1e-15);

	double Previous = 2.0;
	bool bMonotonic = true;
	for (int32 Step = 0; Step < 100; ++Step)
	{
		const double Fraction = ComputeDecay(1.0, 3.0, Step * 0.37).RemainingFraction;
		bMonotonic &= Fraction < Previous && Fraction > 0.0;
		Previous = Fraction;
	}
	TestTrue(TEXT("remaining fraction falls steadily and stays positive"), bMonotonic);

	ExpectError(*this, TEXT("zero half-life"), ComputeDecay(1e6, 0.0, 1.0).Error, EPhysicsError::NonPositiveValue);
	ExpectError(*this, TEXT("negative nuclei"), ComputeDecay(-1.0, 10.0, 1.0).Error, EPhysicsError::NegativeValue);
	ExpectError(*this, TEXT("negative time"), ComputeDecay(1e6, 10.0, -1.0).Error, EPhysicsError::NegativeValue);
	ExpectError(*this, TEXT("infinite time"), ComputeDecay(1e6, 10.0, PhysicaTest::Infinity).Error, EPhysicsError::NonFiniteInput);
	return true;
}

// ------------------------------------------------------------------ W02 approach to equilibrium

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaThermalApproachTest, "Physica.Physics.World.Thermodynamics.ApproachToEquilibrium", PHYSICA_TEST_FLAGS)
bool FPhysicaThermalApproachTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Thermodynamics;

	// Equal capacities 1000 J/K, G = 10 W/K: tau = 1 / (10 * 2/1000) = 50 s.
	const FThermalApproachResult Start = ComputeThermalApproach(1, 1000, 400, 1, 1000, 300, 10, 0);
	TestTrue(TEXT("start valid"), Start.IsValid());
	PhysicaTest::TestRelative(*this, TEXT("tau"), Start.TimeConstantS, 50.0, 1e-15);
	PhysicaTest::TestRelative(*this, TEXT("T1(0)"), Start.Temperature1K, 400.0, 1e-15);
	PhysicaTest::TestRelative(*this, TEXT("T2(0)"), Start.Temperature2K, 300.0, 1e-15);
	PhysicaTest::TestExact(*this, TEXT("no heat at t = 0"), Start.HeatSoFarJ, 0.0);

	const FThermalApproachResult Half = ComputeThermalApproach(1, 1000, 400, 1, 1000, 300, 10, 50.0 * std::log(2.0));
	PhysicaTest::TestRelative(*this, TEXT("difference halves after tau ln 2"), Half.Temperature1K - Half.Temperature2K, 50.0, 1e-13);

	// Unequal bodies: energy bookkeeping at every time, no overshoot, and the limit is the exchange result.
	const double M1 = 0.4, C1 = 4186, T1 = 360, M2 = 2.5, C2 = 900, T2 = 290, G = 3.0;
	const FThermalExchangeResult Final = ComputeThermalExchange(M1, C1, T1, M2, C2, T2);
	double PreviousDifference = T1 - T2;
	int32 Failures = 0;
	for (int32 Step = 1; Step <= 60; ++Step)
	{
		const double Time = Step * 100.0;
		const FThermalApproachResult R = ComputeThermalApproach(M1, C1, T1, M2, C2, T2, G, Time);
		const double Lost1 = M1 * C1 * (T1 - R.Temperature1K);
		const double Gained2 = M2 * C2 * (R.Temperature2K - T2);
		const double Difference = R.Temperature1K - R.Temperature2K;
		bool bOk = R.IsValid();
		bOk &= FMath::Abs(Lost1 - R.HeatSoFarJ) <= 1e-9 * Final.HeatFrom1To2J;
		bOk &= FMath::Abs(Gained2 - R.HeatSoFarJ) <= 1e-9 * Final.HeatFrom1To2J;
		bOk &= Difference >= 0.0 && Difference <= PreviousDifference;   // approaches, never overshoots
		bOk &= R.HeatSoFarJ <= Final.HeatFrom1To2J * (1.0 + 1e-15);
		PreviousDifference = Difference;
		if (!bOk)
		{
			++Failures;
			AddError(FString::Printf(TEXT("t = %g s: T1 %.17g T2 %.17g Q %.17g"), Time, R.Temperature1K, R.Temperature2K, R.HeatSoFarJ));
		}
	}
	TestEqual(TEXT("times that broke energy bookkeeping or overshot"), Failures, 0);
	const FThermalApproachResult Late = ComputeThermalApproach(M1, C1, T1, M2, C2, T2, G, 1e9);
	PhysicaTest::TestRelative(*this, TEXT("long-time limit T1"), Late.Temperature1K, Final.EquilibriumTemperatureK, 1e-14);
	PhysicaTest::TestRelative(*this, TEXT("long-time limit Q"), Late.HeatSoFarJ, Final.HeatFrom1To2J, 1e-12);

	ExpectError(*this, TEXT("zero conductance"), ComputeThermalApproach(1, 1000, 400, 1, 1000, 300, 0, 1).Error, EPhysicsError::NonPositiveValue);
	ExpectError(*this, TEXT("negative time"), ComputeThermalApproach(1, 1000, 400, 1, 1000, 300, 10, -1).Error, EPhysicsError::NegativeValue);
	ExpectError(*this, TEXT("NaN conductance"), ComputeThermalApproach(1, 1000, 400, 1, 1000, 300, PhysicaTest::NaN, 1).Error, EPhysicsError::NonFiniteInput);
	ExpectError(*this, TEXT("absolute zero passes through"), ComputeThermalApproach(1, 1000, 0, 1, 1000, 300, 10, 1).Error, EPhysicsError::BelowAbsoluteZero);
	return true;
}

// ------------------------------------------------------------------ W07 orbit position

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaKeplerEquationTest, "Physica.Physics.World.Astrophysics.KeplerEquation", PHYSICA_TEST_FLAGS)
bool FPhysicaKeplerEquationTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Astrophysics;
	int32 Failures = 0;
	double Worst = 0.0;
	for (const double E : { 0.0, 0.0167, 0.1, 0.5, 0.79, 0.8, 0.9, 0.99, 0.999 })
	{
		for (int32 Step = 0; Step < 256; ++Step)
		{
			const double Mean = 2.0 * UE_DOUBLE_PI * Step / 256.0;
			const double Ecc = SolveKeplerEquation(Mean, E);
			const double Residual = FMath::Abs(Ecc - E * std::sin(Ecc) - Mean);
			Worst = FMath::Max(Worst, Residual);
			if (Residual > 1e-13)
			{
				++Failures;
			}
		}
	}
	TestEqual(TEXT("mean anomalies where Kepler's equation was not solved"), Failures, 0);
	AddInfo(FString::Printf(TEXT("largest residual %.3g rad"), Worst));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaOrbitPositionTest, "Physica.Physics.World.Astrophysics.OrbitPosition", PHYSICA_TEST_FLAGS)
bool FPhysicaOrbitPositionTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Astrophysics;
	const double M = 1.989e30;
	const double A = AstronomicalUnitM;
	const double Mu = Constants::GravitationalConstant * M;
	const double Period = ComputeKeplerOrbit(A, M).PeriodS;

	const FOrbitPositionResult Peri = ComputeOrbitPosition(A, 0.5, M, 0.0, 0.0);
	TestTrue(TEXT("perihelion valid"), Peri.IsValid());
	PhysicaTest::TestRelative(*this, TEXT("perihelion distance a (1 - e)"), Peri.RadiusM, 0.5 * A, 1e-15);
	PhysicaTest::TestExact(*this, TEXT("perihelion angle"), Peri.TrueAnomalyRad, 0.0);
	const FOrbitPositionResult Aph = ComputeOrbitPosition(A, 0.5, M, 0.0, 0.5 * Period);
	PhysicaTest::TestRelative(*this, TEXT("aphelion distance a (1 + e)"), Aph.RadiusM, 1.5 * A, 1e-12);
	PhysicaTest::TestRelative(*this, TEXT("aphelion angle"), Aph.TrueAnomalyRad, UE_DOUBLE_PI, 1e-9);
	TestTrue(TEXT("fastest at perihelion"), Peri.SpeedMps > Aph.SpeedMps);
	// Angular momentum is conserved: r v is the same at both apsides (velocity is perpendicular there).
	PhysicaTest::TestRelative(*this, TEXT("r v at the apsides"), Peri.RadiusM * Peri.SpeedMps, Aph.RadiusM * Aph.SpeedMps, 1e-12);

	// Identities at many times along an eccentric orbit.
	int32 Failures = 0;
	for (int32 Step = 0; Step < 200; ++Step)
	{
		const double E = 0.3;
		const double Time = Period * Step / 37.0;  // wraps over several periods
		const FOrbitPositionResult R = ComputeOrbitPosition(A, E, M, 0.0, Time);
		const double PolarR = A * (1.0 - E * E) / (1.0 + E * std::cos(R.TrueAnomalyRad));
		const double Energy = 0.5 * R.SpeedMps * R.SpeedMps - Mu / R.RadiusM;
		bool bOk = R.IsValid();
		bOk &= FMath::Abs(PolarR - R.RadiusM) <= 1e-12 * A;                                    // conic equation
		bOk &= FMath::Abs(FMath::Sqrt(R.XM * R.XM + R.YM * R.YM) - R.RadiusM) <= 1e-12 * A;    // geometry
		bOk &= FMath::Abs(Energy + Mu / (2.0 * A)) <= 1e-12 * Mu / A;                          // vis-viva energy
		bOk &= R.TrueAnomalyRad >= 0.0 && R.TrueAnomalyRad < 2.0 * UE_DOUBLE_PI;
		if (!bOk)
		{
			++Failures;
			AddError(FString::Printf(TEXT("step %d: r %.17g polar %.17g energy %.17g"), Step, R.RadiusM, PolarR, Energy));
		}
	}
	TestEqual(TEXT("times where the orbit broke an identity"), Failures, 0);

	// One period later the body is back where it was.
	const FOrbitPositionResult First = ComputeOrbitPosition(A, 0.6, M, 0.0, 0.123 * Period);
	const FOrbitPositionResult Later = ComputeOrbitPosition(A, 0.6, M, 0.0, 10.123 * Period);
	ExpectNear(*this, TEXT("periodic x"), Later.XM, First.XM, 1e-9 * A);
	ExpectNear(*this, TEXT("periodic y"), Later.YM, First.YM, 1e-9 * A);

	ExpectError(*this, TEXT("e = 1 (unbound)"), ComputeOrbitPosition(A, 1.0, M, 0.0, 0.0).Error, EPhysicsError::OutOfRange);
	ExpectError(*this, TEXT("negative e"), ComputeOrbitPosition(A, -0.1, M, 0.0, 0.0).Error, EPhysicsError::OutOfRange);
	ExpectError(*this, TEXT("negative time"), ComputeOrbitPosition(A, 0.1, M, 0.0, -1.0).Error, EPhysicsError::NegativeValue);
	ExpectError(*this, TEXT("NaN e"), ComputeOrbitPosition(A, PhysicaTest::NaN, M, 0.0, 0.0).Error, EPhysicsError::NonFiniteInput);
	ExpectError(*this, TEXT("zero orbit size passes through"), ComputeOrbitPosition(0.0, 0.1, M, 0.0, 0.0).Error, EPhysicsError::NonPositiveValue);
	return true;
}

// ------------------------------------------------------------------ W08 random decay sample

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaDecaySampleTest, "Physica.Physics.World.Nuclear.RandomSample", PHYSICA_TEST_FLAGS)
bool FPhysicaDecaySampleTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Nuclear;
	const double HalfLife = 10.0;

	TArray<double> First, Again, Other;
	const FDecaySampleResult A = SampleDecay(5000, HalfLife, 10.0, 21, &First);
	SampleDecay(5000, HalfLife, 10.0, 21, &Again);
	SampleDecay(5000, HalfLife, 10.0, 22, &Other);
	TestTrue(TEXT("valid"), A.IsValid());
	TestTrue(TEXT("same seed, same sample"), First == Again);
	TestFalse(TEXT("different seed, different sample"), First == Other);
	TestTrue(TEXT("decay times sorted and not negative"), First.Num() == 5000 && First[0] >= 0.0
		&& Algo::IsSorted(First));
	const int32 Survivors = Algo::CountIf(First, [](double Time) { return Time > 10.0; });
	TestEqual(TEXT("remaining count matches the decay times"), A.RemainingCount, Survivors);

	// Large sample: mean decay time is the mean lifetime T / ln 2, and survival follows 2^(-t / T).
	TArray<double> Big;
	SampleDecay(200000, HalfLife, 0.0, 77, &Big);
	double Sum = 0.0;
	for (const double Time : Big)
	{
		Sum += Time;
	}
	PhysicaTest::TestRelative(*this, TEXT("mean decay time"), Sum / Big.Num(), HalfLife / std::log(2.0), 0.01);
	for (int32 K = 1; K <= 4; ++K)
	{
		const double P = std::ldexp(1.0, -K);
		const double Observed = static_cast<double>(Algo::CountIf(Big, [K, HalfLife](double Time) { return Time > K * HalfLife; })) / Big.Num();
		const double Sigma = std::sqrt(P * (1.0 - P) / Big.Num());
		ExpectNear(*this, FString::Printf(TEXT("survival after %d half-lives (5 sigma)"), K), Observed, P, 5.0 * Sigma);
	}

	// Smaller samples fluctuate more: mean |fraction - 1/2| over 40 seeds.
	auto MeanDeviation = [HalfLife](int32 Size)
	{
		double Total = 0.0;
		for (int32 Seed = 0; Seed < 40; ++Seed)
		{
			Total += FMath::Abs(SampleDecay(Size, HalfLife, HalfLife, 1000 + Seed).RemainingFraction - 0.5);
		}
		return Total / 40.0;
	};
	TestTrue(TEXT("100 nuclei fluctuate more than 10000"), MeanDeviation(100) > 3.0 * MeanDeviation(10000));

	ExpectError(*this, TEXT("empty sample"), SampleDecay(0, HalfLife, 1.0, 1).Error, EPhysicsError::OutOfRange);
	ExpectError(*this, TEXT("too large a sample"), SampleDecay(1000001, HalfLife, 1.0, 1).Error, EPhysicsError::OutOfRange);
	ExpectError(*this, TEXT("zero half-life"), SampleDecay(10, 0.0, 1.0, 1).Error, EPhysicsError::NonPositiveValue);
	ExpectError(*this, TEXT("NaN time"), SampleDecay(10, HalfLife, PhysicaTest::NaN, 1).Error, EPhysicsError::NonFiniteInput);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
