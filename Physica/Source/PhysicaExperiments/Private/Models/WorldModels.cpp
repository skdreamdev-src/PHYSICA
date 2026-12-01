#include "Models/PhysicaBuiltInModels.h"
#include "PhysicaModel.h"
#include "PhysicaWorldPhysics.h"

namespace Physica::Models::Private
{
	namespace
	{
		using FInputs = TMap<FName, double>;
		using FOptions = TMap<FName, FString>;
		using FEvaluate = TFunction<FPhysicaModelEvaluation(const FInputs&, const FOptions&)>;

		/** A model defined by its signature and an evaluation function that calls one physics service. */
		class FWorldModel final : public IPhysicaModel
		{
		public:
			FWorldModel(const TCHAR* InId, std::initializer_list<FPhysicaModelPort> InInputs, std::initializer_list<FPhysicaModelPort> InOutputs,
				FEvaluate InEvaluate, TArray<FPhysicaModelOption> InOptions = {})
				: Id(InId), Evaluator(MoveTemp(InEvaluate))
			{
				Signature.Inputs = InInputs;
				Signature.Outputs = InOutputs;
				Signature.Options = MoveTemp(InOptions);
			}

			virtual FName GetId() const override { return Id; }
			virtual const FPhysicaModelSignature& GetSignature() const override { return Signature; }
			virtual FPhysicaModelEvaluation Evaluate(const FInputs& Inputs, const FOptions& Options) const override { return Evaluator(Inputs, Options); }

		private:
			FName Id;
			FPhysicaModelSignature Signature;
			FEvaluate Evaluator;
		};

		FPhysicaModelEvaluation Failed(EPhysicsError Error)
		{
			FPhysicaModelEvaluation Result;
			Result.Error = LexToString(Error);
			return Result;
		}

		Waves::FDoubleSlit SlitFrom(const FInputs& In)
		{
			Waves::FDoubleSlit Setup;
			Setup.WavelengthM = In.FindRef(TEXT("wavelength_m"));
			Setup.SlitSeparationM = In.FindRef(TEXT("separation_m"));
			Setup.SlitWidthM = In.FindRef(TEXT("slit_width_m"));
			Setup.ScreenDistanceM = In.FindRef(TEXT("screen_distance_m"));
			return Setup;
		}

		constexpr EPhysicaUnit Kg = EPhysicaUnit::Kilogram;
		constexpr EPhysicaUnit Mps = EPhysicaUnit::MetrePerSecond;
		constexpr EPhysicaUnit One = EPhysicaUnit::Dimensionless;
		constexpr EPhysicaUnit J = EPhysicaUnit::Joule;
		constexpr EPhysicaUnit M = EPhysicaUnit::Metre;
		constexpr EPhysicaUnit S = EPhysicaUnit::Second;
	}

	TConstArrayView<const IPhysicaModel*> GetWorldModels()
	{
		// W01 Mechanics: MEC-002 collision table.
		static const FWorldModel Collision(TEXT("mechanics.collision_1d"),
			{ { TEXT("m1_kg"), Kg }, { TEXT("v1_mps"), Mps }, { TEXT("m2_kg"), Kg }, { TEXT("v2_mps"), Mps }, { TEXT("restitution"), One } },
			{ { TEXT("v1_after_mps"), Mps }, { TEXT("v2_after_mps"), Mps }, { TEXT("momentum_before_kgmps"), EPhysicaUnit::KilogramMetrePerSecond },
			  { TEXT("momentum_after_kgmps"), EPhysicaUnit::KilogramMetrePerSecond }, { TEXT("ke_before_J"), J }, { TEXT("ke_after_J"), J }, { TEXT("ke_lost_J"), J } },
			[](const FInputs& In, const FOptions&)
			{
				const Mechanics::FCollisionResult R = Mechanics::ComputeCollision1D(In.FindRef(TEXT("m1_kg")), In.FindRef(TEXT("v1_mps")),
					In.FindRef(TEXT("m2_kg")), In.FindRef(TEXT("v2_mps")), In.FindRef(TEXT("restitution")));
				if (!R.IsValid()) { return Failed(R.Error); }
				FPhysicaModelEvaluation Out;
				Out.Outputs = { { TEXT("v1_after_mps"), R.V1AfterMps }, { TEXT("v2_after_mps"), R.V2AfterMps }, { TEXT("momentum_before_kgmps"), R.MomentumBeforeKgMps },
					{ TEXT("momentum_after_kgmps"), R.MomentumAfterKgMps }, { TEXT("ke_before_J"), R.KineticEnergyBeforeJ }, { TEXT("ke_after_J"), R.KineticEnergyAfterJ },
					{ TEXT("ke_lost_J"), R.KineticEnergyLostJ } };
				return Out;
			});

		// W02 Thermodynamics: THM-001 thermal exchange.
		static const FWorldModel Thermal(TEXT("thermo.thermal_exchange"),
			{ { TEXT("m1_kg"), Kg }, { TEXT("c1_JpkgK"), EPhysicaUnit::JoulePerKilogramKelvin }, { TEXT("T1_K"), EPhysicaUnit::Kelvin },
			  { TEXT("m2_kg"), Kg }, { TEXT("c2_JpkgK"), EPhysicaUnit::JoulePerKilogramKelvin }, { TEXT("T2_K"), EPhysicaUnit::Kelvin } },
			{ { TEXT("T_eq_K"), EPhysicaUnit::Kelvin }, { TEXT("Q_1to2_J"), J }, { TEXT("dS_JpK"), EPhysicaUnit::JoulePerKelvin } },
			[](const FInputs& In, const FOptions&)
			{
				const Thermodynamics::FThermalExchangeResult R = Thermodynamics::ComputeThermalExchange(In.FindRef(TEXT("m1_kg")), In.FindRef(TEXT("c1_JpkgK")),
					In.FindRef(TEXT("T1_K")), In.FindRef(TEXT("m2_kg")), In.FindRef(TEXT("c2_JpkgK")), In.FindRef(TEXT("T2_K")));
				if (!R.IsValid()) { return Failed(R.Error); }
				FPhysicaModelEvaluation Out;
				Out.Outputs = { { TEXT("T_eq_K"), R.EquilibriumTemperatureK }, { TEXT("Q_1to2_J"), R.HeatFrom1To2J }, { TEXT("dS_JpK"), R.EntropyChangeJPerK } };
				return Out;
			});

		// W02 Thermodynamics: THM-001 approach to equilibrium.
		static const FWorldModel ThermalApproach(TEXT("thermo.thermal_approach"),
			{ { TEXT("m1_kg"), Kg }, { TEXT("c1_JpkgK"), EPhysicaUnit::JoulePerKilogramKelvin }, { TEXT("T1_K"), EPhysicaUnit::Kelvin },
			  { TEXT("m2_kg"), Kg }, { TEXT("c2_JpkgK"), EPhysicaUnit::JoulePerKilogramKelvin }, { TEXT("T2_K"), EPhysicaUnit::Kelvin },
			  { TEXT("conductance_WpK"), EPhysicaUnit::WattPerKelvin }, { TEXT("elapsed_s"), S } },
			{ { TEXT("T1_t_K"), EPhysicaUnit::Kelvin }, { TEXT("T2_t_K"), EPhysicaUnit::Kelvin }, { TEXT("T_eq_K"), EPhysicaUnit::Kelvin },
			  { TEXT("Q_so_far_J"), J }, { TEXT("time_constant_s"), S } },
			[](const FInputs& In, const FOptions&)
			{
				const Thermodynamics::FThermalApproachResult R = Thermodynamics::ComputeThermalApproach(In.FindRef(TEXT("m1_kg")), In.FindRef(TEXT("c1_JpkgK")),
					In.FindRef(TEXT("T1_K")), In.FindRef(TEXT("m2_kg")), In.FindRef(TEXT("c2_JpkgK")), In.FindRef(TEXT("T2_K")),
					In.FindRef(TEXT("conductance_WpK")), In.FindRef(TEXT("elapsed_s")));
				if (!R.IsValid()) { return Failed(R.Error); }
				FPhysicaModelEvaluation Out;
				Out.Outputs = { { TEXT("T1_t_K"), R.Temperature1K }, { TEXT("T2_t_K"), R.Temperature2K }, { TEXT("T_eq_K"), R.EquilibriumTemperatureK },
					{ TEXT("Q_so_far_J"), R.HeatSoFarJ }, { TEXT("time_constant_s"), R.TimeConstantS } };
				return Out;
			});

		// W03 Electricity & Magnetism: EM-001 circuit table.
		static const FWorldModel Circuit(TEXT("em.two_resistor_circuit"),
			{ { TEXT("V_source_V"), EPhysicaUnit::Volt }, { TEXT("R1_ohm"), EPhysicaUnit::Ohm }, { TEXT("R2_ohm"), EPhysicaUnit::Ohm } },
			{ { TEXT("R_eq_ohm"), EPhysicaUnit::Ohm }, { TEXT("I_source_A"), EPhysicaUnit::Ampere }, { TEXT("P_source_W"), EPhysicaUnit::Watt },
			  { TEXT("I1_A"), EPhysicaUnit::Ampere }, { TEXT("I2_A"), EPhysicaUnit::Ampere }, { TEXT("V1_V"), EPhysicaUnit::Volt }, { TEXT("V2_V"), EPhysicaUnit::Volt } },
			[](const FInputs& In, const FOptions& Options)
			{
				const Electromagnetism::ECircuitTopology Topology = Options.FindRef(TEXT("topology")) == TEXT("parallel")
					? Electromagnetism::ECircuitTopology::Parallel : Electromagnetism::ECircuitTopology::Series;
				const Electromagnetism::FTwoResistorCircuitResult R = Electromagnetism::SolveTwoResistorCircuit(
					In.FindRef(TEXT("V_source_V")), In.FindRef(TEXT("R1_ohm")), In.FindRef(TEXT("R2_ohm")), Topology);
				if (!R.IsValid()) { return Failed(R.Error); }
				FPhysicaModelEvaluation Out;
				Out.Outputs = { { TEXT("R_eq_ohm"), R.EquivalentResistanceOhm }, { TEXT("I_source_A"), R.SourceCurrentA }, { TEXT("P_source_W"), R.SourcePowerW },
					{ TEXT("I1_A"), R.Current1A }, { TEXT("I2_A"), R.Current2A }, { TEXT("V1_V"), R.Voltage1V }, { TEXT("V2_V"), R.Voltage2V } };
				return Out;
			},
			{ { TEXT("topology"), { TEXT("series"), TEXT("parallel") }, TEXT("series") } });

		// W04 Light & Waves: WAV-003 double slit (wave intensity).
		static const FWorldModel DoubleSlit(TEXT("waves.double_slit"),
			{ { TEXT("wavelength_m"), M }, { TEXT("separation_m"), M }, { TEXT("slit_width_m"), M }, { TEXT("screen_distance_m"), M }, { TEXT("position_m"), M } },
			{ { TEXT("fringe_spacing_m"), M }, { TEXT("first_order_angle_rad"), EPhysicaUnit::Radian }, { TEXT("relative_intensity"), One } },
			[](const FInputs& In, const FOptions&)
			{
				const Waves::FDoubleSlit Setup = SlitFrom(In);
				if (const EPhysicsError Error = Waves::ValidateDoubleSlit(Setup); Error != EPhysicsError::None) { return Failed(Error); }
				double Angle = 0.0;
				if (const EPhysicsError Error = Waves::BrightFringeAngleRad(Setup, 1, Angle); Error != EPhysicsError::None) { return Failed(Error); }
				FPhysicaModelEvaluation Out;
				Out.Outputs = { { TEXT("fringe_spacing_m"), Waves::FringeSpacingM(Setup) }, { TEXT("first_order_angle_rad"), Angle },
					{ TEXT("relative_intensity"), Waves::RelativeIntensity(Setup, In.FindRef(TEXT("position_m"))) } };
				return Out;
			});

		// W05 Quantum: QM-001 double-slit detection statistics.
		static const FWorldModel Detections(TEXT("quantum.double_slit_detections"),
			{ { TEXT("wavelength_m"), M }, { TEXT("separation_m"), M }, { TEXT("slit_width_m"), M }, { TEXT("screen_distance_m"), M },
			  { TEXT("screen_half_width_m"), M }, { TEXT("detections"), One }, { TEXT("seed"), One } },
			{ { TEXT("central_fraction"), One }, { TEXT("expected_central_fraction"), One }, { TEXT("central_count"), One } },
			[](const FInputs& In, const FOptions&)
			{
				const Quantum::FDetectionStatistics R = Quantum::SampleDetections(SlitFrom(In), In.FindRef(TEXT("screen_half_width_m")),
					static_cast<int32>(In.FindRef(TEXT("detections"))), static_cast<int32>(In.FindRef(TEXT("seed"))));
				if (!R.IsValid()) { return Failed(R.Error); }
				FPhysicaModelEvaluation Out;
				Out.Outputs = { { TEXT("central_fraction"), R.CentralFringeFraction }, { TEXT("expected_central_fraction"), R.ExpectedCentralFringeFraction },
					{ TEXT("central_count"), static_cast<double>(R.CentralFringeDetections) } };
				return Out;
			});

		// W06 Relativity expansion: REL-002 time dilation (twin journey).
		static const FWorldModel Twin(TEXT("relativity.twin_journey"),
			{ { TEXT("distance_m"), M }, { TEXT("beta"), One } },
			{ { TEXT("gamma"), One }, { TEXT("home_time_s"), S }, { TEXT("traveller_time_s"), S }, { TEXT("time_difference_s"), S } },
			[](const FInputs& In, const FOptions&)
			{
				const Relativity::FTwinJourneyResult R = Relativity::ComputeTwinJourney(In.FindRef(TEXT("distance_m")), In.FindRef(TEXT("beta")));
				if (!R.IsValid()) { return Failed(R.Error); }
				FPhysicaModelEvaluation Out;
				Out.Outputs = { { TEXT("gamma"), R.LorentzFactor }, { TEXT("home_time_s"), R.HomeTimeS }, { TEXT("traveller_time_s"), R.TravellerTimeS },
					{ TEXT("time_difference_s"), R.TimeDifferenceS } };
				return Out;
			});

		// W07 Cosmos: AST-001 orbital period.
		static const FWorldModel Orbit(TEXT("astro.kepler_orbit"),
			{ { TEXT("semi_major_axis_m"), M }, { TEXT("central_mass_kg"), Kg }, { TEXT("orbiting_mass_kg"), Kg } },
			{ { TEXT("period_s"), S }, { TEXT("circular_speed_mps"), Mps } },
			[](const FInputs& In, const FOptions&)
			{
				const Astrophysics::FOrbitResult R = Astrophysics::ComputeKeplerOrbit(In.FindRef(TEXT("semi_major_axis_m")),
					In.FindRef(TEXT("central_mass_kg")), In.FindRef(TEXT("orbiting_mass_kg")));
				if (!R.IsValid()) { return Failed(R.Error); }
				FPhysicaModelEvaluation Out;
				Out.Outputs = { { TEXT("period_s"), R.PeriodS }, { TEXT("circular_speed_mps"), R.CircularSpeedMps } };
				return Out;
			});

		// W07 Cosmos: AST-001 position along an elliptical orbit.
		static const FWorldModel OrbitPosition(TEXT("astro.orbit_position"),
			{ { TEXT("semi_major_axis_m"), M }, { TEXT("eccentricity"), One }, { TEXT("central_mass_kg"), Kg }, { TEXT("orbiting_mass_kg"), Kg },
			  { TEXT("elapsed_s"), S } },
			{ { TEXT("period_s"), S }, { TEXT("radius_m"), M }, { TEXT("true_anomaly_rad"), EPhysicaUnit::Radian }, { TEXT("speed_mps"), Mps },
			  { TEXT("x_m"), M }, { TEXT("y_m"), M } },
			[](const FInputs& In, const FOptions&)
			{
				const Astrophysics::FOrbitPositionResult R = Astrophysics::ComputeOrbitPosition(In.FindRef(TEXT("semi_major_axis_m")),
					In.FindRef(TEXT("eccentricity")), In.FindRef(TEXT("central_mass_kg")), In.FindRef(TEXT("orbiting_mass_kg")), In.FindRef(TEXT("elapsed_s")));
				if (!R.IsValid()) { return Failed(R.Error); }
				FPhysicaModelEvaluation Out;
				Out.Outputs = { { TEXT("period_s"), R.PeriodS }, { TEXT("radius_m"), R.RadiusM }, { TEXT("true_anomaly_rad"), R.TrueAnomalyRad },
					{ TEXT("speed_mps"), R.SpeedMps }, { TEXT("x_m"), R.XM }, { TEXT("y_m"), R.YM } };
				return Out;
			});

		// W08 Nuclear & Particle: NUC-002 half-life.
		static const FWorldModel Decay(TEXT("nuclear.decay"),
			{ { TEXT("initial_nuclei"), One }, { TEXT("half_life_s"), S }, { TEXT("elapsed_s"), S } },
			{ { TEXT("remaining_fraction"), One }, { TEXT("remaining_nuclei"), One }, { TEXT("activity_Bq"), EPhysicaUnit::Becquerel } },
			[](const FInputs& In, const FOptions&)
			{
				const Nuclear::FDecayResult R = Nuclear::ComputeDecay(In.FindRef(TEXT("initial_nuclei")), In.FindRef(TEXT("half_life_s")), In.FindRef(TEXT("elapsed_s")));
				if (!R.IsValid()) { return Failed(R.Error); }
				FPhysicaModelEvaluation Out;
				Out.Outputs = { { TEXT("remaining_fraction"), R.RemainingFraction }, { TEXT("remaining_nuclei"), R.RemainingNuclei }, { TEXT("activity_Bq"), R.ActivityBq } };
				return Out;
			});

		// W08 Nuclear & Particle: NUC-002 one random sample against the expectation.
		static const FWorldModel DecaySample(TEXT("nuclear.decay_sample"),
			{ { TEXT("sample_size"), One }, { TEXT("half_life_s"), S }, { TEXT("elapsed_s"), S }, { TEXT("seed"), One } },
			{ { TEXT("sampled_remaining"), One }, { TEXT("sampled_fraction"), One }, { TEXT("expected_remaining"), One }, { TEXT("expected_std"), One } },
			[](const FInputs& In, const FOptions&)
			{
				const Nuclear::FDecaySampleResult R = Nuclear::SampleDecay(static_cast<int32>(In.FindRef(TEXT("sample_size"))),
					In.FindRef(TEXT("half_life_s")), In.FindRef(TEXT("elapsed_s")), static_cast<int32>(In.FindRef(TEXT("seed"))));
				if (!R.IsValid()) { return Failed(R.Error); }
				FPhysicaModelEvaluation Out;
				Out.Outputs = { { TEXT("sampled_remaining"), static_cast<double>(R.RemainingCount) }, { TEXT("sampled_fraction"), R.RemainingFraction },
					{ TEXT("expected_remaining"), R.ExpectedRemaining }, { TEXT("expected_std"), R.ExpectedStandardDeviation } };
				return Out;
			});

		static const IPhysicaModel* const Models[] = { &Collision, &Thermal, &ThermalApproach, &Circuit, &DoubleSlit, &Detections, &Twin, &Orbit,
			&OrbitPosition, &Decay, &DecaySample };
		return MakeArrayView(Models);
	}
}
