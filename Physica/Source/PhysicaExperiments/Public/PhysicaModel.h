#pragma once

#include "CoreMinimal.h"
#include "PhysicaUnits.h"

/** One named input or output of a model, in the unit the model computes in (SI). */
struct FPhysicaModelPort
{
	FName Id;
	EPhysicaUnit Unit = EPhysicaUnit::Dimensionless;
};

/** A string option a definition may set in "model_options", with its allowed values. */
struct FPhysicaModelOption
{
	FName Id;
	TArray<FString> AllowedValues;
	FString DefaultValue;
};

/**
 * What a model expects. The validator checks every experiment definition against
 * this, so data and code cannot drift apart silently.
 */
struct FPhysicaModelSignature
{
	TArray<FPhysicaModelPort> Inputs;
	/** Definitions may expose any subset of these outputs. */
	TArray<FPhysicaModelPort> Outputs;
	TArray<FPhysicaModelOption> Options;

	PHYSICAEXPERIMENTS_API const FPhysicaModelPort* FindInput(FName Id) const;
	PHYSICAEXPERIMENTS_API const FPhysicaModelPort* FindOutput(FName Id) const;
	PHYSICAEXPERIMENTS_API const FPhysicaModelOption* FindOption(FName Id) const;
};

struct FPhysicaModelEvaluation
{
	/** NAME_None on success; otherwise a lower_snake_case code such as "negative_mass". */
	FName Error;
	TMap<FName, double> Outputs;

	bool IsValid() const { return Error.IsNone(); }
};

/**
 * Adapter between data-driven experiments and a PhysicaPhysics calculation.
 * Models hold no state and contain no physics themselves: they map named inputs to a
 * tested calculation service and name its outputs.
 */
class IPhysicaModel
{
public:
	virtual ~IPhysicaModel() = default;

	virtual FName GetId() const = 0;
	virtual const FPhysicaModelSignature& GetSignature() const = 0;

	/**
	 * Inputs: exactly one value per signature input, in the port's unit.
	 * Options: every signature option, already checked against AllowedValues.
	 */
	virtual FPhysicaModelEvaluation Evaluate(const TMap<FName, double>& Inputs, const TMap<FName, FString>& Options) const = 0;
};

namespace Physica::Models
{
	/** Returns nullptr for an unknown model ID. */
	PHYSICAEXPERIMENTS_API const IPhysicaModel* Find(FName ModelId);
	PHYSICAEXPERIMENTS_API TArray<FName> GetRegisteredIds();
}
