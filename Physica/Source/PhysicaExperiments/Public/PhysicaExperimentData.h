#pragma once

#include "CoreMinimal.h"
#include "PhysicaExperimentTypes.h"
#include "PhysicaValidation.h"

/**
 * Loading, validation and evaluation of experiment data.
 * Validation is strict: a definition with any error is not returned to the game.
 */
namespace Physica::Experiments
{
	inline constexpr const TCHAR* ExperimentSchemaName = TEXT("physica.experiment");
	inline constexpr int32 ExperimentSchemaVersion = 2;

	/** Collects the {name} placeholders in an equation template. Returns false for unbalanced braces. */
	PHYSICAEXPERIMENTS_API bool ExtractTemplatePlaceholders(const FString& Template, TArray<FString>& OutNames);

	/** Error codes produced by EvaluateMode itself (models add their own, e.g. "negative_mass"). */
	namespace EvalErrors
	{
		inline constexpr const TCHAR* UnknownModel = TEXT("unknown_model");
		inline constexpr const TCHAR* MissingInput = TEXT("missing_input");
		inline constexpr const TCHAR* UnknownInput = TEXT("unknown_input");
		inline constexpr const TCHAR* NonFiniteInput = TEXT("non_finite_input");
		inline constexpr const TCHAR* NotAnInteger = TEXT("not_an_integer");
		inline constexpr const TCHAR* NotABoolean = TEXT("not_a_boolean");
		inline constexpr const TCHAR* BelowMinimum = TEXT("below_minimum");
		inline constexpr const TCHAR* AboveMaximum = TEXT("above_maximum");
		inline constexpr const TCHAR* SignatureMismatch = TEXT("signature_mismatch");
		inline constexpr const TCHAR* UnitConversionFailed = TEXT("unit_conversion_failed");
	}

	/**
	 * Parses and validates one definition. Returns true only when the report gained no
	 * errors. KnownWorldIds may be empty, in which case world_id is only format-checked.
	 */
	PHYSICAEXPERIMENTS_API bool ParseDefinition(
		const FString& Json,
		const FString& SourceName,
		const TSet<FString>& KnownWorldIds,
		FPhysicaExperimentDefinition& OutDefinition,
		FPhysicaValidationReport& Report);

	/** Parses Worlds.json (same shape as the handoff's config/world_registry.json). */
	PHYSICAEXPERIMENTS_API bool ParseWorldRegistry(
		const FString& Json,
		const FString& SourceName,
		TArray<FPhysicaWorldInfo>& OutWorlds,
		FPhysicaValidationReport& Report);

	/** Loads every *.json in Directory. Duplicate experiment IDs are errors. */
	PHYSICAEXPERIMENTS_API bool LoadDirectory(
		const FString& Directory,
		const TSet<FString>& KnownWorldIds,
		TArray<FPhysicaExperimentDefinition>& OutDefinitions,
		FPhysicaValidationReport& Report);

	/** Loads the world registry and experiment directory configured in UPhysicaProjectSettings. */
	PHYSICAEXPERIMENTS_API bool LoadProjectData(
		TArray<FPhysicaWorldInfo>& OutWorlds,
		TArray<FPhysicaExperimentDefinition>& OutDefinitions,
		FPhysicaValidationReport& Report);

	struct FModeEvaluation
	{
		/** NAME_None on success. */
		FName Error;
		/** Which input or output the error concerns, when applicable. */
		FString ErrorDetail;
		/** Values in each output's declared unit. */
		TMap<FName, double> Outputs;

		bool IsValid() const { return Error.IsNone(); }
	};

	/** Type and bounds check for one input value (in the input's declared unit). Returns nullptr when valid. */
	PHYSICAEXPERIMENTS_API const TCHAR* CheckInputValue(const FPhysicaExperimentInput& Input, double Value);

	/**
	 * Checks Inputs (in each input's declared unit) against the mode's types and bounds,
	 * converts them to the model's units, runs the model and converts outputs back.
	 */
	PHYSICAEXPERIMENTS_API FModeEvaluation EvaluateMode(const FPhysicaExperimentMode& Mode, const TMap<FName, double>& Inputs);

	struct FDataTestResult
	{
		FString TestName;
		bool bPassed = false;
		FString Detail;
	};

	/** Runs every test case in the definition. */
	PHYSICAEXPERIMENTS_API TArray<FDataTestResult> RunDataTests(const FPhysicaExperimentDefinition& Definition);
}
