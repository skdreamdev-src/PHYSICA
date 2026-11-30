#include "Models/PhysicaBuiltInModels.h"
#include "PhysicaModel.h"
#include "Relativity/MassEnergy.h"

namespace Physica::Models::Private
{
	namespace
	{
		/** relativity.rest_energy: E0 = m c^2 (EXP-REL-001 rest-energy mode). */
		class FRestEnergyModel final : public IPhysicaModel
		{
		public:
			FRestEnergyModel()
			{
				Signature.Inputs.Add({ TEXT("m_kg"), EPhysicaUnit::Kilogram });
				Signature.Outputs.Add({ TEXT("E0_J"), EPhysicaUnit::Joule });
			}

			virtual FName GetId() const override { return TEXT("relativity.rest_energy"); }
			virtual const FPhysicaModelSignature& GetSignature() const override { return Signature; }

			virtual FPhysicaModelEvaluation Evaluate(const TMap<FName, double>& Inputs, const TMap<FName, FString>& Options) const override
			{
				FPhysicaModelEvaluation Result;
				const Relativity::FRestEnergyResult Rest = Relativity::ComputeRestEnergy(Inputs.FindRef(TEXT("m_kg")));
				if (!Rest.IsValid())
				{
					Result.Error = Relativity::LexToString(Rest.Error);
					return Result;
				}
				Result.Outputs.Add(TEXT("E0_J"), Rest.RestEnergyJ);
				return Result;
			}

		private:
			FPhysicaModelSignature Signature;
		};

		/** relativity.reaction_mass_defect: E_release = (m_initial - m_final) c^2 (EXP-REL-001 reaction mode). */
		class FReactionMassDefectModel final : public IPhysicaModel
		{
		public:
			FReactionMassDefectModel()
			{
				Signature.Inputs.Add({ TEXT("m_initial_kg"), EPhysicaUnit::Kilogram });
				Signature.Inputs.Add({ TEXT("m_final_kg"), EPhysicaUnit::Kilogram });
				Signature.Outputs.Add({ TEXT("mass_defect_kg"), EPhysicaUnit::Kilogram });
				Signature.Outputs.Add({ TEXT("E_release_J"), EPhysicaUnit::Joule });
				Signature.Outputs.Add({ TEXT("mass_resolution_kg"), EPhysicaUnit::Kilogram });
				Signature.Options.Add({ TEXT("sign_convention"), { TEXT("positive_release_only"), TEXT("allow_energy_input") }, TEXT("positive_release_only") });
			}

			virtual FName GetId() const override { return TEXT("relativity.reaction_mass_defect"); }
			virtual const FPhysicaModelSignature& GetSignature() const override { return Signature; }

			virtual FPhysicaModelEvaluation Evaluate(const TMap<FName, double>& Inputs, const TMap<FName, FString>& Options) const override
			{
				const FString* ConventionName = Options.Find(TEXT("sign_convention"));
				const Relativity::EReactionSignConvention Convention = (ConventionName && *ConventionName == TEXT("allow_energy_input"))
					? Relativity::EReactionSignConvention::AllowEnergyInput
					: Relativity::EReactionSignConvention::PositiveReleaseOnly;

				FPhysicaModelEvaluation Result;
				const Relativity::FReactionEnergyResult Reaction = Relativity::ComputeReactionEnergy(
					Inputs.FindRef(TEXT("m_initial_kg")), Inputs.FindRef(TEXT("m_final_kg")), Convention);
				if (!Reaction.IsValid())
				{
					Result.Error = Relativity::LexToString(Reaction.Error);
					return Result;
				}
				Result.Outputs.Add(TEXT("mass_defect_kg"), Reaction.MassDefectKg);
				Result.Outputs.Add(TEXT("E_release_J"), Reaction.EnergyReleasedJ);
				Result.Outputs.Add(TEXT("mass_resolution_kg"), Reaction.MassResolutionKg);
				return Result;
			}

		private:
			FPhysicaModelSignature Signature;
		};
	}

	TConstArrayView<const IPhysicaModel*> GetBuiltInModels()
	{
		// Function-local statics: constructed on first use, after the engine's allocators are ready.
		static const FRestEnergyModel RestEnergy;
		static const FReactionMassDefectModel ReactionMassDefect;
		static const IPhysicaModel* const Models[] = { &RestEnergy, &ReactionMassDefect };
		return MakeArrayView(Models);
	}
}
