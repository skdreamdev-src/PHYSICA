#pragma once

#include "CoreMinimal.h"
#include "PhysicaPhysicsError.h"

/**
 * Calculation services for each world's signature experiment (DECISIONS D-016).
 * SI units and double precision throughout. Each function states its model and limits;
 * the matching experiment JSON carries the learner-facing fidelity label and caveats.
 */

// ------------------------------------------------------------------ W01 Mechanics (MEC-002)
namespace Physica::Mechanics
{
	struct FCollisionResult
	{
		EPhysicsError Error = EPhysicsError::None;
		double V1AfterMps = 0.0;
		double V2AfterMps = 0.0;
		double MomentumBeforeKgMps = 0.0;
		double MomentumAfterKgMps = 0.0;
		double KineticEnergyBeforeJ = 0.0;
		double KineticEnergyAfterJ = 0.0;
		double KineticEnergyLostJ = 0.0;

		bool IsValid() const { return Error == EPhysicsError::None; }
	};

	/**
	 * Head-on collision of two carts on a straight, frictionless track (point masses, 1D).
	 * Restitution e in [0, 1]: 1 = elastic, 0 = perfectly inelastic. Cart 1 must be closing on
	 * cart 2 (v1 > v2), otherwise there is no collision. Momentum is conserved for every e.
	 */
	PHYSICAPHYSICS_API FCollisionResult ComputeCollision1D(double Mass1Kg, double Velocity1Mps, double Mass2Kg, double Velocity2Mps, double Restitution);
}

// ------------------------------------------------------------------ W02 Thermodynamics (THM-001)
namespace Physica::Thermodynamics
{
	struct FThermalExchangeResult
	{
		EPhysicsError Error = EPhysicsError::None;
		double EquilibriumTemperatureK = 0.0;
		/** Heat that flowed from body 1 to body 2 (negative if body 2 was hotter). */
		double HeatFrom1To2J = 0.0;
		/** Total entropy change of the two bodies; >= 0 (second law), 0 only for equal starting temperatures. */
		double EntropyChangeJPerK = 0.0;

		bool IsValid() const { return Error == EPhysicsError::None; }
	};

	/** Two bodies in perfect thermal contact, isolated from everything else, constant specific heats, no phase change. */
	PHYSICAPHYSICS_API FThermalExchangeResult ComputeThermalExchange(double Mass1Kg, double SpecificHeat1JPerKgK, double Temperature1K,
		double Mass2Kg, double SpecificHeat2JPerKgK, double Temperature2K);

	struct FThermalApproachResult
	{
		EPhysicsError Error = EPhysicsError::None;
		double Temperature1K = 0.0;
		double Temperature2K = 0.0;
		double EquilibriumTemperatureK = 0.0;
		/** Heat that has flowed from body 1 to body 2 so far (negative if body 2 started hotter). */
		double HeatSoFarJ = 0.0;
		/** The temperature difference shrinks by a factor e every time constant. */
		double TimeConstantS = 0.0;

		bool IsValid() const { return Error == EPhysicsError::None; }
	};

	/**
	 * Approach to equilibrium (lumped capacitance): heat flows through a constant thermal conductance G
	 * in proportion to the temperature difference, so the difference decays as exp(-t / tau) with
	 * tau = 1 / (G (1/C1 + 1/C2)), C = m c. Each body has one uniform temperature; the pair is isolated.
	 */
	PHYSICAPHYSICS_API FThermalApproachResult ComputeThermalApproach(double Mass1Kg, double SpecificHeat1JPerKgK, double Temperature1K,
		double Mass2Kg, double SpecificHeat2JPerKgK, double Temperature2K, double ConductanceWPerK, double ElapsedS);
}

// ------------------------------------------------------------------ W03 Electricity & Magnetism (EM-001)
namespace Physica::Electromagnetism
{
	enum class ECircuitTopology : uint8
	{
		Series,
		Parallel,
	};

	struct FTwoResistorCircuitResult
	{
		EPhysicsError Error = EPhysicsError::None;
		double EquivalentResistanceOhm = 0.0;
		double SourceCurrentA = 0.0;
		double SourcePowerW = 0.0;
		double Current1A = 0.0;
		double Current2A = 0.0;
		double Voltage1V = 0.0;
		double Voltage2V = 0.0;

		bool IsValid() const { return Error == EPhysicsError::None; }
	};

	/** Ideal voltage source, ideal wires, two ohmic resistors in series or in parallel (Ohm's and Kirchhoff's laws). */
	PHYSICAPHYSICS_API FTwoResistorCircuitResult SolveTwoResistorCircuit(double SourceVoltageV, double Resistance1Ohm, double Resistance2Ohm, ECircuitTopology Topology);
}

// ------------------------------------------------------------------ W04 Light & Waves (WAV-003) and W05 Quantum (QM-001)
namespace Physica::Waves
{
	struct FDoubleSlit
	{
		double WavelengthM = 0.0;
		double SlitSeparationM = 0.0;
		double SlitWidthM = 0.0;
		double ScreenDistanceM = 0.0;
	};

	/** All lengths finite and positive, and each slit narrower than the slit separation. */
	PHYSICAPHYSICS_API EPhysicsError ValidateDoubleSlit(const FDoubleSlit& Setup);

	/** Small-angle fringe spacing lambda * L / d. */
	PHYSICAPHYSICS_API double FringeSpacingM(const FDoubleSlit& Setup);

	/** Angle of the order-m bright fringe from sin(theta) = m lambda / d. OrderNotPossible when |m lambda / d| > 1. */
	PHYSICAPHYSICS_API EPhysicsError BrightFringeAngleRad(const FDoubleSlit& Setup, int32 Order, double& OutAngleRad);

	/**
	 * Fraunhofer (far-field) intensity relative to the centre, at position y on a flat screen:
	 * cos^2(pi d sin(theta) / lambda) * sinc^2(pi a sin(theta) / lambda), sin(theta) = y / sqrt(y^2 + L^2).
	 * Monochromatic, identical slits, uniform illumination.
	 */
	PHYSICAPHYSICS_API double RelativeIntensity(const FDoubleSlit& Setup, double ScreenPositionM);

	/** Integral of RelativeIntensity over [-Limit, Limit] in metres (Simpson's rule, at least 40 intervals per fringe). */
	PHYSICAPHYSICS_API double IntegrateRelativeIntensity(const FDoubleSlit& Setup, double LimitM, int32 MinIntervals = 4000);

	/** Fraction of the total intensity on [-HalfWidth, HalfWidth] that falls within [-Inner, Inner] (Simpson's rule). */
	PHYSICAPHYSICS_API double IntensityFraction(const FDoubleSlit& Setup, double InnerHalfWidthM, double ScreenHalfWidthM, int32 Intervals = 4000);
}

namespace Physica::Quantum
{
	/** Smallest mean relative intensity over the screen that SampleDetections accepts (bounds its run time). */
	inline constexpr double MinimumAcceptanceRate = 1.0e-3;

	struct FDetectionStatistics
	{
		EPhysicsError Error = EPhysicsError::None;
		int32 Detections = 0;
		/** Detections landing in the central bright fringe (|y| < half a fringe spacing). */
		int32 CentralFringeDetections = 0;
		double CentralFringeFraction = 0.0;
		/** The fraction the intensity model predicts for the same region; detections approach it as N grows. */
		double ExpectedCentralFringeFraction = 0.0;

		bool IsValid() const { return Error == EPhysicsError::None; }
	};

	/**
	 * Single-particle detections drawn one at a time from the double-slit probability density
	 * (proportional to Waves::RelativeIntensity) over [-ScreenHalfWidth, ScreenHalfWidth].
	 * Deterministic for a given seed. Positions are written to OutPositionsM when it is not null.
	 * OutOfRange when Detections is outside 1..1e6, or when the screen is so wide compared with the
	 * diffraction envelope that fewer than MinimumAcceptanceRate of the sampling attempts would land.
	 */
	PHYSICAPHYSICS_API FDetectionStatistics SampleDetections(const Waves::FDoubleSlit& Setup, double ScreenHalfWidthM, int32 Detections, int32 Seed,
		TArray<double>* OutPositionsM = nullptr);
}

// ------------------------------------------------------------------ W06 Relativity expansion (REL-002)
namespace Physica::Relativity
{
	struct FTwinJourneyResult
	{
		EPhysicsError Error = EPhysicsError::None;
		double LorentzFactor = 1.0;
		double HomeTimeS = 0.0;
		double TravellerTimeS = 0.0;
		double TimeDifferenceS = 0.0;

		bool IsValid() const { return Error == EPhysicsError::None; }
	};

	/** gamma = 1 / sqrt(1 - beta^2). Requires 0 <= beta < 1. */
	PHYSICAPHYSICS_API double LorentzFactor(double Beta);

	/**
	 * Out-and-back trip of one-way distance D at constant speed beta*c, measured in the home frame.
	 * Special relativity, inertial legs, turnaround treated as instantaneous. Requires 0 < beta < 1.
	 */
	PHYSICAPHYSICS_API FTwinJourneyResult ComputeTwinJourney(double OneWayDistanceM, double Beta);
}

// ------------------------------------------------------------------ W07 Cosmos (AST-001)
namespace Physica::Astrophysics
{
	struct FOrbitResult
	{
		EPhysicsError Error = EPhysicsError::None;
		double PeriodS = 0.0;
		/** Speed for a circular orbit of radius a (the mean speed scale for an ellipse). */
		double CircularSpeedMps = 0.0;

		bool IsValid() const { return Error == EPhysicsError::None; }
	};

	/** Kepler's third law for a Newtonian two-body orbit: T = 2 pi sqrt(a^3 / (G (M + m))). Point masses, no perturbations. */
	PHYSICAPHYSICS_API FOrbitResult ComputeKeplerOrbit(double SemiMajorAxisM, double CentralMassKg, double OrbitingMassKg = 0.0);

	/** Solves Kepler's equation E - e sin(E) = MeanAnomaly for the eccentric anomaly E (Newton's method, 0 <= e < 1). */
	PHYSICAPHYSICS_API double SolveKeplerEquation(double MeanAnomalyRad, double Eccentricity);

	struct FOrbitPositionResult
	{
		EPhysicsError Error = EPhysicsError::None;
		double PeriodS = 0.0;
		double EccentricAnomalyRad = 0.0;
		/** Angle from perihelion as seen from the central body, in [0, 2 pi). */
		double TrueAnomalyRad = 0.0;
		double RadiusM = 0.0;
		/** Vis-viva speed sqrt(G (M + m) (2/r - 1/a)). */
		double SpeedMps = 0.0;
		/** Position in the orbital plane: central body (focus) at the origin, perihelion on +x. */
		double XM = 0.0;
		double YM = 0.0;

		bool IsValid() const { return Error == EPhysicsError::None; }
	};

	/**
	 * Position on a bound Newtonian two-body orbit a time t after perihelion passage (0 <= e < 1, t >= 0).
	 * Point masses, no perturbations from other bodies.
	 */
	PHYSICAPHYSICS_API FOrbitPositionResult ComputeOrbitPosition(double SemiMajorAxisM, double Eccentricity, double CentralMassKg,
		double OrbitingMassKg, double ElapsedS);
}

// ------------------------------------------------------------------ W08 Nuclear & Particle (NUC-002)
namespace Physica::Nuclear
{
	struct FDecayResult
	{
		EPhysicsError Error = EPhysicsError::None;
		double RemainingFraction = 1.0;
		double RemainingNuclei = 0.0;
		double DecayConstantPerS = 0.0;
		double ActivityBq = 0.0;

		bool IsValid() const { return Error == EPhysicsError::None; }
	};

	/**
	 * Expected (mean) radioactive decay: N(t) = N0 * 2^(-t / T_half), activity A = lambda N with lambda = ln 2 / T_half.
	 * Individual decays are random; this is the large-sample expectation.
	 */
	PHYSICAPHYSICS_API FDecayResult ComputeDecay(double InitialNuclei, double HalfLifeS, double ElapsedS);

	struct FDecaySampleResult
	{
		EPhysicsError Error = EPhysicsError::None;
		int32 SampleSize = 0;
		/** Nuclei in this sample that have not decayed by the elapsed time. */
		int32 RemainingCount = 0;
		double RemainingFraction = 1.0;
		/** The exponential expectation N 2^(-t / T_half) for the same sample size. */
		double ExpectedRemaining = 0.0;
		/** Binomial standard deviation sqrt(N p (1 - p)): the typical size of the sample noise. */
		double ExpectedStandardDeviation = 0.0;

		bool IsValid() const { return Error == EPhysicsError::None; }
	};

	/**
	 * One random sample of N nuclei (1..1e6). Each nucleus gets an independent decay time drawn from the
	 * exponential distribution with the given half-life, so it survives to time t with probability 2^(-t / T_half).
	 * Deterministic for a given seed. The decay times are written, sorted, to OutDecayTimesS when it is not null,
	 * which is enough to draw the sample's decay curve against the expectation.
	 */
	PHYSICAPHYSICS_API FDecaySampleResult SampleDecay(int32 SampleSize, double HalfLifeS, double ElapsedS, int32 Seed,
		TArray<double>* OutDecayTimesS = nullptr);
}
