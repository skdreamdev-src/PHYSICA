#include "PhysicaWorldPhysics.h"
#include "PhysicaConstants.h"
#include "Math/RandomStream.h"
#include <cmath>
#include <initializer_list>

namespace Physica
{
	const TCHAR* LexToString(EPhysicsError Error)
	{
		switch (Error)
		{
		case EPhysicsError::None:               return TEXT("none");
		case EPhysicsError::NonFiniteInput:     return TEXT("non_finite_input");
		case EPhysicsError::NonPositiveMass:    return TEXT("non_positive_mass");
		case EPhysicsError::NonPositiveValue:   return TEXT("non_positive_value");
		case EPhysicsError::NegativeValue:      return TEXT("negative_value");
		case EPhysicsError::BelowAbsoluteZero:  return TEXT("below_absolute_zero");
		case EPhysicsError::OutOfRange:         return TEXT("out_of_range");
		case EPhysicsError::NoCollision:        return TEXT("no_collision");
		case EPhysicsError::SpeedNotBelowLight: return TEXT("speed_not_below_light");
		case EPhysicsError::OrderNotPossible:   return TEXT("order_not_possible");
		case EPhysicsError::ResultOverflow:     return TEXT("result_overflow");
		default:                                return TEXT("unknown");
		}
	}

	namespace
	{
		bool AllFinite(std::initializer_list<double> Values)
		{
			for (const double Value : Values)
			{
				if (!FMath::IsFinite(Value))
				{
					return false;
				}
			}
			return true;
		}

		/** Uniform double in [0, 1) with 53 random bits (FRandomStream's own fractions carry only 23). */
		double UniformDouble(FRandomStream& Stream)
		{
			const uint64 High = Stream.GetUnsignedInt() >> 5; // 27 bits
			const uint64 Low = Stream.GetUnsignedInt() >> 6;  // 26 bits
			return (static_cast<double>(High) * 67108864.0 + static_cast<double>(Low)) / 9007199254740992.0;
		}

		/** +0.0 for -0.0 so displays never read "-0". */
		double Clean(double Value)
		{
			return Value + 0.0;
		}
	}
}

// ------------------------------------------------------------------ Mechanics

namespace Physica::Mechanics
{
	FCollisionResult ComputeCollision1D(double M1, double V1, double M2, double V2, double E)
	{
		FCollisionResult R;
		if (!AllFinite({ M1, V1, M2, V2, E }))
		{
			R.Error = EPhysicsError::NonFiniteInput;
			return R;
		}
		if (M1 <= 0.0 || M2 <= 0.0)
		{
			R.Error = EPhysicsError::NonPositiveMass;
			return R;
		}
		if (E < 0.0 || E > 1.0)
		{
			R.Error = EPhysicsError::OutOfRange;
			return R;
		}
		if (V1 <= V2)
		{
			R.Error = EPhysicsError::NoCollision; // cart 1 is not closing on cart 2
			return R;
		}

		const double TotalMass = M1 + M2;
		const double Momentum = M1 * V1 + M2 * V2;
		const double Closing = V1 - V2;
		R.V1AfterMps = Clean((Momentum - M2 * E * Closing) / TotalMass);
		R.V2AfterMps = Clean((Momentum + M1 * E * Closing) / TotalMass);
		R.MomentumBeforeKgMps = Clean(Momentum);
		R.MomentumAfterKgMps = Clean(M1 * R.V1AfterMps + M2 * R.V2AfterMps);
		R.KineticEnergyBeforeJ = 0.5 * M1 * V1 * V1 + 0.5 * M2 * V2 * V2;
		R.KineticEnergyAfterJ = 0.5 * M1 * R.V1AfterMps * R.V1AfterMps + 0.5 * M2 * R.V2AfterMps * R.V2AfterMps;
		// Exact form of the loss avoids subtracting two nearly equal energies: (1 - e^2) * mu * closing^2 / 2.
		R.KineticEnergyLostJ = Clean(0.5 * (1.0 - E * E) * (M1 * M2 / TotalMass) * Closing * Closing);
		if (!AllFinite({ R.V1AfterMps, R.V2AfterMps, R.KineticEnergyBeforeJ, R.KineticEnergyAfterJ }))
		{
			R = FCollisionResult();
			R.Error = EPhysicsError::ResultOverflow;
		}
		return R;
	}
}

// ------------------------------------------------------------------ Thermodynamics

namespace Physica::Thermodynamics
{
	FThermalExchangeResult ComputeThermalExchange(double M1, double C1, double T1, double M2, double C2, double T2)
	{
		FThermalExchangeResult R;
		if (!AllFinite({ M1, C1, T1, M2, C2, T2 }))
		{
			R.Error = EPhysicsError::NonFiniteInput;
			return R;
		}
		if (M1 <= 0.0 || M2 <= 0.0)
		{
			R.Error = EPhysicsError::NonPositiveMass;
			return R;
		}
		if (C1 <= 0.0 || C2 <= 0.0)
		{
			R.Error = EPhysicsError::NonPositiveValue;
			return R;
		}
		if (T1 <= 0.0 || T2 <= 0.0)
		{
			R.Error = EPhysicsError::BelowAbsoluteZero;
			return R;
		}

		const double Cap1 = M1 * C1;
		const double Cap2 = M2 * C2;
		const double Teq = (Cap1 * T1 + Cap2 * T2) / (Cap1 + Cap2);
		R.EquilibriumTemperatureK = Teq;
		R.HeatFrom1To2J = Clean(Cap1 * (T1 - Teq));
		R.EntropyChangeJPerK = Clean(Cap1 * std::log(Teq / T1) + Cap2 * std::log(Teq / T2));
		if (!AllFinite({ R.EquilibriumTemperatureK, R.HeatFrom1To2J, R.EntropyChangeJPerK }))
		{
			R = FThermalExchangeResult();
			R.Error = EPhysicsError::ResultOverflow;
		}
		return R;
	}
}

namespace Physica::Thermodynamics
{
	FThermalApproachResult ComputeThermalApproach(double M1, double C1, double T1, double M2, double C2, double T2, double G, double Elapsed)
	{
		FThermalApproachResult R;
		const FThermalExchangeResult Final = ComputeThermalExchange(M1, C1, T1, M2, C2, T2);
		if (!Final.IsValid())
		{
			R.Error = Final.Error;
			return R;
		}
		if (!AllFinite({ G, Elapsed }))
		{
			R.Error = EPhysicsError::NonFiniteInput;
			return R;
		}
		if (G <= 0.0)
		{
			R.Error = EPhysicsError::NonPositiveValue;
			return R;
		}
		if (Elapsed < 0.0)
		{
			R.Error = EPhysicsError::NegativeValue;
			return R;
		}

		const double Cap1 = M1 * C1;
		const double Cap2 = M2 * C2;
		R.TimeConstantS = 1.0 / (G * (1.0 / Cap1 + 1.0 / Cap2));
		const double Decay = std::exp(-Elapsed / R.TimeConstantS);
		const double Difference = (T1 - T2) * Decay;
		R.EquilibriumTemperatureK = Final.EquilibriumTemperatureK;
		R.Temperature1K = R.EquilibriumTemperatureK + Difference * Cap2 / (Cap1 + Cap2);
		R.Temperature2K = R.EquilibriumTemperatureK - Difference * Cap1 / (Cap1 + Cap2);
		// -expm1 keeps precision for small t, where 1 - exp(-t/tau) would cancel.
		R.HeatSoFarJ = Clean((Cap1 * Cap2 / (Cap1 + Cap2)) * (T1 - T2) * -std::expm1(-Elapsed / R.TimeConstantS));
		if (!AllFinite({ R.TimeConstantS, R.Temperature1K, R.Temperature2K, R.HeatSoFarJ }))
		{
			R = FThermalApproachResult();
			R.Error = EPhysicsError::ResultOverflow;
		}
		return R;
	}
}

// ------------------------------------------------------------------ Electromagnetism

namespace Physica::Electromagnetism
{
	FTwoResistorCircuitResult SolveTwoResistorCircuit(double V, double R1, double R2, ECircuitTopology Topology)
	{
		FTwoResistorCircuitResult R;
		if (!AllFinite({ V, R1, R2 }))
		{
			R.Error = EPhysicsError::NonFiniteInput;
			return R;
		}
		if (R1 <= 0.0 || R2 <= 0.0)
		{
			R.Error = EPhysicsError::NonPositiveValue;
			return R;
		}

		if (Topology == ECircuitTopology::Series)
		{
			R.EquivalentResistanceOhm = R1 + R2;
			R.SourceCurrentA = V / R.EquivalentResistanceOhm;
			R.Current1A = R.SourceCurrentA;
			R.Current2A = R.SourceCurrentA;
			R.Voltage1V = R.SourceCurrentA * R1;
			R.Voltage2V = R.SourceCurrentA * R2;
		}
		else
		{
			R.EquivalentResistanceOhm = (R1 * R2) / (R1 + R2);
			R.Voltage1V = V;
			R.Voltage2V = V;
			R.Current1A = V / R1;
			R.Current2A = V / R2;
			R.SourceCurrentA = R.Current1A + R.Current2A;
		}
		R.SourcePowerW = V * R.SourceCurrentA;
		R.SourceCurrentA = Clean(R.SourceCurrentA);
		R.SourcePowerW = Clean(R.SourcePowerW);
		if (!AllFinite({ R.EquivalentResistanceOhm, R.SourceCurrentA, R.SourcePowerW }))
		{
			R = FTwoResistorCircuitResult();
			R.Error = EPhysicsError::ResultOverflow;
		}
		return R;
	}
}

// ------------------------------------------------------------------ Waves

namespace Physica::Waves
{
	EPhysicsError ValidateDoubleSlit(const FDoubleSlit& S)
	{
		if (!AllFinite({ S.WavelengthM, S.SlitSeparationM, S.SlitWidthM, S.ScreenDistanceM }))
		{
			return EPhysicsError::NonFiniteInput;
		}
		if (S.WavelengthM <= 0.0 || S.SlitSeparationM <= 0.0 || S.SlitWidthM <= 0.0 || S.ScreenDistanceM <= 0.0)
		{
			return EPhysicsError::NonPositiveValue;
		}
		if (S.SlitWidthM >= S.SlitSeparationM)
		{
			return EPhysicsError::OutOfRange; // slits would overlap
		}
		return EPhysicsError::None;
	}

	double FringeSpacingM(const FDoubleSlit& S)
	{
		return S.WavelengthM * S.ScreenDistanceM / S.SlitSeparationM;
	}

	EPhysicsError BrightFringeAngleRad(const FDoubleSlit& S, int32 Order, double& OutAngleRad)
	{
		const double Sine = Order * S.WavelengthM / S.SlitSeparationM;
		if (FMath::Abs(Sine) > 1.0)
		{
			return EPhysicsError::OrderNotPossible;
		}
		OutAngleRad = Clean(std::asin(Sine));
		return EPhysicsError::None;
	}

	double RelativeIntensity(const FDoubleSlit& S, double Y)
	{
		const double SinTheta = Y / std::sqrt(Y * Y + S.ScreenDistanceM * S.ScreenDistanceM);
		const double Alpha = UE_DOUBLE_PI * S.SlitSeparationM * SinTheta / S.WavelengthM;
		const double Beta = UE_DOUBLE_PI * S.SlitWidthM * SinTheta / S.WavelengthM;
		const double Interference = std::cos(Alpha);
		const double Diffraction = FMath::Abs(Beta) < 1e-12 ? 1.0 : std::sin(Beta) / Beta;
		return Interference * Interference * Diffraction * Diffraction;
	}

	double IntegrateRelativeIntensity(const FDoubleSlit& S, double LimitM, int32 MinIntervals)
	{
		// Simpson's rule over [-Limit, Limit]. Resolve every fringe (at least 40 intervals per fringe
		// spacing) so a screen spanning many fringes cannot alias the cos^2 term; capped to bound cost.
		const double Spacing = FringeSpacingM(S);
		const double PerFringe = Spacing > 0.0 ? 80.0 * LimitM / Spacing : 0.0;
		int32 N = FMath::Max3(2, MinIntervals, static_cast<int32>(FMath::Min(PerFringe, 4.0e6)));
		N += N % 2;
		const double H = 2.0 * LimitM / N;
		double Sum = RelativeIntensity(S, -LimitM) + RelativeIntensity(S, LimitM);
		for (int32 I = 1; I < N; ++I)
		{
			Sum += (I % 2 ? 4.0 : 2.0) * RelativeIntensity(S, -LimitM + I * H);
		}
		return Sum * H / 3.0;
	}

	double IntensityFraction(const FDoubleSlit& S, double Inner, double HalfWidth, int32 Intervals)
	{
		const double Total = IntegrateRelativeIntensity(S, HalfWidth, Intervals);
		return Total > 0.0 ? IntegrateRelativeIntensity(S, FMath::Min(Inner, HalfWidth), Intervals) / Total : 0.0;
	}
}

namespace Physica::Quantum
{
	FDetectionStatistics SampleDetections(const Waves::FDoubleSlit& S, double HalfWidth, int32 Detections, int32 Seed, TArray<double>* OutPositions)
	{
		FDetectionStatistics R;
		R.Error = Waves::ValidateDoubleSlit(S);
		if (R.Error == EPhysicsError::None && (!FMath::IsFinite(HalfWidth) || HalfWidth <= 0.0))
		{
			R.Error = EPhysicsError::NonPositiveValue;
		}
		if (R.Error == EPhysicsError::None && (Detections < 1 || Detections > 1000000))
		{
			R.Error = EPhysicsError::OutOfRange;
		}
		if (!R.IsValid())
		{
			return R;
		}

		// Rejection sampling: the density is at most 1 (the centre), so accept with probability I(y).
		// The acceptance rate is the mean relative intensity over the screen. A screen far wider than
		// the diffraction envelope would need an unbounded number of attempts, so it is rejected up front.
		const double MeanIntensity = Waves::IntegrateRelativeIntensity(S, HalfWidth, 4000) / (2.0 * HalfWidth);
		if (!(MeanIntensity >= MinimumAcceptanceRate))
		{
			R.Error = EPhysicsError::OutOfRange;
			return R;
		}
		const int64 MaxAttempts = static_cast<int64>(100.0 * Detections / MeanIntensity) + 10000;

		FRandomStream Stream(Seed);
		const double CentralHalfWidth = 0.5 * Waves::FringeSpacingM(S);
		if (OutPositions)
		{
			OutPositions->Reset(Detections);
		}
		int32 Accepted = 0;
		int64 Attempts = 0;
		while (Accepted < Detections)
		{
			if (++Attempts > MaxAttempts)
			{
				// Unreachable for a correct density (expected attempts are Detections / MeanIntensity);
				// a guard against an infinite loop, not a statistical outcome.
				R = FDetectionStatistics();
				R.Error = EPhysicsError::OutOfRange;
				if (OutPositions)
				{
					OutPositions->Reset();
				}
				return R;
			}
			const double Y = (2.0 * Stream.GetFraction() - 1.0) * HalfWidth;
			if (Stream.GetFraction() < Waves::RelativeIntensity(S, Y))
			{
				++Accepted;
				R.CentralFringeDetections += FMath::Abs(Y) < CentralHalfWidth ? 1 : 0;
				if (OutPositions)
				{
					OutPositions->Add(Y);
				}
			}
		}
		R.Detections = Detections;
		R.CentralFringeFraction = static_cast<double>(R.CentralFringeDetections) / Detections;
		R.ExpectedCentralFringeFraction = Waves::IntensityFraction(S, CentralHalfWidth, HalfWidth);
		return R;
	}
}

// ------------------------------------------------------------------ Relativity

namespace Physica::Relativity
{
	double LorentzFactor(double Beta)
	{
		// (1 - b)(1 + b) keeps precision as beta approaches 1.
		return 1.0 / std::sqrt((1.0 - Beta) * (1.0 + Beta));
	}

	FTwinJourneyResult ComputeTwinJourney(double OneWayDistanceM, double Beta)
	{
		FTwinJourneyResult R;
		if (!AllFinite({ OneWayDistanceM, Beta }))
		{
			R.Error = EPhysicsError::NonFiniteInput;
			return R;
		}
		if (OneWayDistanceM < 0.0)
		{
			R.Error = EPhysicsError::NegativeValue;
			return R;
		}
		if (Beta <= 0.0)
		{
			R.Error = EPhysicsError::NonPositiveValue;
			return R;
		}
		if (Beta >= 1.0)
		{
			R.Error = EPhysicsError::SpeedNotBelowLight; // material objects cannot reach c (docs/worlds/WORLD_06 REL-004)
			return R;
		}
		R.LorentzFactor = LorentzFactor(Beta);
		R.HomeTimeS = 2.0 * OneWayDistanceM / (Beta * Constants::SpeedOfLightMps);
		R.TravellerTimeS = R.HomeTimeS / R.LorentzFactor;
		R.TimeDifferenceS = Clean(R.HomeTimeS - R.TravellerTimeS);
		if (!AllFinite({ R.LorentzFactor, R.HomeTimeS, R.TravellerTimeS }))
		{
			R = FTwinJourneyResult();
			R.Error = EPhysicsError::ResultOverflow;
		}
		return R;
	}
}

// ------------------------------------------------------------------ Astrophysics

namespace Physica::Astrophysics
{
	FOrbitResult ComputeKeplerOrbit(double A, double M, double MOrbiting)
	{
		FOrbitResult R;
		if (!AllFinite({ A, M, MOrbiting }))
		{
			R.Error = EPhysicsError::NonFiniteInput;
			return R;
		}
		if (A <= 0.0)
		{
			R.Error = EPhysicsError::NonPositiveValue;
			return R;
		}
		if (M <= 0.0 || MOrbiting < 0.0)
		{
			R.Error = EPhysicsError::NonPositiveMass;
			return R;
		}
		const double Mu = Constants::GravitationalConstant * (M + MOrbiting);
		R.PeriodS = 2.0 * UE_DOUBLE_PI * std::sqrt(A * A * A / Mu);
		R.CircularSpeedMps = std::sqrt(Mu / A);
		if (!AllFinite({ R.PeriodS, R.CircularSpeedMps }))
		{
			R = FOrbitResult();
			R.Error = EPhysicsError::ResultOverflow;
		}
		return R;
	}
}

namespace Physica::Astrophysics
{
	double SolveKeplerEquation(double Mean, double Eccentricity)
	{
		// Start at M for moderate e and at pi for high e. From pi, Newton converges monotonically because
		// E - e sin E is convex on [0, pi] and concave on [pi, 2 pi].
		double E = Eccentricity < 0.8 ? Mean : UE_DOUBLE_PI;
		for (int32 Iteration = 0; Iteration < 50; ++Iteration)
		{
			const double Step = (E - Eccentricity * std::sin(E) - Mean) / (1.0 - Eccentricity * std::cos(E));
			E -= Step;
			if (FMath::Abs(Step) <= 1e-15 * FMath::Max(1.0, FMath::Abs(E)))
			{
				break;
			}
		}
		return E;
	}

	FOrbitPositionResult ComputeOrbitPosition(double A, double Eccentricity, double M, double MOrbiting, double Elapsed)
	{
		FOrbitPositionResult R;
		const FOrbitResult Orbit = ComputeKeplerOrbit(A, M, MOrbiting);
		if (!Orbit.IsValid())
		{
			R.Error = Orbit.Error;
			return R;
		}
		if (!AllFinite({ Eccentricity, Elapsed }))
		{
			R.Error = EPhysicsError::NonFiniteInput;
			return R;
		}
		if (Eccentricity < 0.0 || Eccentricity >= 1.0)
		{
			R.Error = EPhysicsError::OutOfRange; // e >= 1 is an unbound (parabolic or hyperbolic) path
			return R;
		}
		if (Elapsed < 0.0)
		{
			R.Error = EPhysicsError::NegativeValue;
			return R;
		}

		R.PeriodS = Orbit.PeriodS;
		// Reduce the time to one period first so the mean anomaly keeps full precision for long times.
		const double Mean = 2.0 * UE_DOUBLE_PI * (std::fmod(Elapsed, R.PeriodS) / R.PeriodS);
		R.EccentricAnomalyRad = SolveKeplerEquation(Mean, Eccentricity);
		const double CosE = std::cos(R.EccentricAnomalyRad);
		const double SinE = std::sin(R.EccentricAnomalyRad);
		R.RadiusM = A * (1.0 - Eccentricity * CosE);
		R.XM = Clean(A * (CosE - Eccentricity));
		R.YM = Clean(A * std::sqrt((1.0 - Eccentricity) * (1.0 + Eccentricity)) * SinE);
		R.TrueAnomalyRad = std::atan2(R.YM, R.XM);
		if (R.TrueAnomalyRad < 0.0)
		{
			R.TrueAnomalyRad += 2.0 * UE_DOUBLE_PI;
		}
		const double Mu = Constants::GravitationalConstant * (M + MOrbiting);
		R.SpeedMps = std::sqrt(Mu * (2.0 / R.RadiusM - 1.0 / A));
		if (!AllFinite({ R.RadiusM, R.SpeedMps, R.XM, R.YM }))
		{
			R = FOrbitPositionResult();
			R.Error = EPhysicsError::ResultOverflow;
		}
		return R;
	}
}

// ------------------------------------------------------------------ Nuclear

namespace Physica::Nuclear
{
	FDecayResult ComputeDecay(double N0, double HalfLife, double Elapsed)
	{
		FDecayResult R;
		if (!AllFinite({ N0, HalfLife, Elapsed }))
		{
			R.Error = EPhysicsError::NonFiniteInput;
			return R;
		}
		if (N0 < 0.0 || Elapsed < 0.0)
		{
			R.Error = EPhysicsError::NegativeValue;
			return R;
		}
		if (HalfLife <= 0.0)
		{
			R.Error = EPhysicsError::NonPositiveValue;
			return R;
		}
		constexpr double Ln2 = 0.693147180559945309417;
		R.DecayConstantPerS = Ln2 / HalfLife;
		R.RemainingFraction = std::exp2(-Elapsed / HalfLife);
		R.RemainingNuclei = N0 * R.RemainingFraction;
		R.ActivityBq = R.DecayConstantPerS * R.RemainingNuclei;
		return R;
	}

	FDecaySampleResult SampleDecay(int32 SampleSize, double HalfLife, double Elapsed, int32 Seed, TArray<double>* OutDecayTimes)
	{
		FDecaySampleResult R;
		const FDecayResult Expected = ComputeDecay(1.0, HalfLife, Elapsed);
		if (!Expected.IsValid())
		{
			R.Error = Expected.Error;
			return R;
		}
		if (SampleSize < 1 || SampleSize > 1000000)
		{
			R.Error = EPhysicsError::OutOfRange;
			return R;
		}

		// Inverse-CDF sampling: t = -T_half log2(1 - U) is exponentially distributed, P(t > x) = 2^(-x / T_half).
		FRandomStream Stream(Seed);
		if (OutDecayTimes)
		{
			OutDecayTimes->Reset(SampleSize);
		}
		for (int32 Index = 0; Index < SampleSize; ++Index)
		{
			const double DecayTime = -HalfLife * std::log2(1.0 - UniformDouble(Stream));
			R.RemainingCount += DecayTime > Elapsed ? 1 : 0;
			if (OutDecayTimes)
			{
				OutDecayTimes->Add(DecayTime);
			}
		}
		if (OutDecayTimes)
		{
			OutDecayTimes->Sort();
		}
		const double P = Expected.RemainingFraction;
		R.SampleSize = SampleSize;
		R.RemainingFraction = static_cast<double>(R.RemainingCount) / SampleSize;
		R.ExpectedRemaining = SampleSize * P;
		R.ExpectedStandardDeviation = std::sqrt(SampleSize * P * (1.0 - P));
		return R;
	}
}
