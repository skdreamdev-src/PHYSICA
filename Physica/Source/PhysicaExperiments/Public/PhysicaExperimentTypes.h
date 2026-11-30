#pragma once

#include "CoreMinimal.h"
#include "PhysicaUnits.h"
#include "PhysicaExperimentTypes.generated.h"

/** docs/08 fidelity labels. Every mode carries exactly one. */
UENUM(BlueprintType)
enum class EPhysicaFidelity : uint8
{
	ScientificallyAccurateModel,
	SimplifiedEducationalModel,
	IllustrativeVisualization,
};

UENUM(BlueprintType)
enum class EPhysicaValueType : uint8
{
	Double,
	Integer,
	Boolean,
};

/** Scientific review state of a definition (Documentation/SCIENTIFIC_REVIEW_LOG.md). Release builds require Approved. */
UENUM(BlueprintType)
enum class EPhysicaReviewStatus : uint8
{
	Draft,
	PendingReview,
	Approved,
};

USTRUCT(BlueprintType)
struct PHYSICAEXPERIMENTS_API FPhysicaExperimentInput
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FName Id;

	/** Learner-facing name, e.g. "Rest mass". Falls back to Id when empty. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FString Label;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	EPhysicaValueType Type = EPhysicaValueType::Double;

	/** Unit the value is entered and stored in. Converted to the model's unit at evaluation. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	EPhysicaUnit Unit = EPhysicaUnit::Dimensionless;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	double DefaultValue = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	bool bHasMin = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	double Min = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	bool bHasMax = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	double Max = 0.0;

	/** Units offered in the UI unit selector; all share this input's quantity. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	TArray<EPhysicaUnit> DisplayUnits;

	/** Unit selected when the exhibit starts; one of DisplayUnits. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	EPhysicaUnit DefaultDisplayUnit = EPhysicaUnit::Dimensionless;
};

USTRUCT(BlueprintType)
struct PHYSICAEXPERIMENTS_API FPhysicaExperimentOutput
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FName Id;

	/** Learner-facing name, e.g. "Rest energy". Falls back to Id when empty. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FString Label;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	EPhysicaUnit Unit = EPhysicaUnit::Dimensionless;
};

USTRUCT(BlueprintType)
struct PHYSICAEXPERIMENTS_API FPhysicaExperimentMode
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FName Id;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FString Title;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	EPhysicaFidelity Fidelity = EPhysicaFidelity::IllustrativeVisualization;

	/** Registered model that performs the calculation (see PhysicaModel.h). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FName ModelId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	TMap<FName, FString> ModelOptions;

	/** Equation as shown to learners in the Investigate layer. Display only; never parsed. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FString Equation;

	/**
	 * Optional equation with substituted values, e.g. "E0 = {m_kg} x ({speed_of_light_vacuum})^2 = {E0_J}".
	 * Placeholders name an input, an output or a constant ID; FPhysicaExperimentSession fills them.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FString EquationTemplate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	TArray<FPhysicaExperimentInput> Inputs;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	TArray<FPhysicaExperimentOutput> Outputs;

	const FPhysicaExperimentInput* FindInput(FName InputId) const;
	const FPhysicaExperimentOutput* FindOutput(FName OutputId) const;
};

/** A data-driven acceptance test, run by RunDataTests and the automation suite. */
USTRUCT(BlueprintType)
struct PHYSICAEXPERIMENTS_API FPhysicaExperimentTestCase
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FString Name;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FName ModeId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	TMap<FName, double> Inputs;

	/** Expected outputs, in each output's declared unit. Empty when ExpectedError is set. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	TMap<FName, double> Expected;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FName ExpectedError;

	/** Pass when |actual - expected| <= max(AbsoluteTolerance, RelativeTolerance * |expected|). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	double RelativeTolerance = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	double AbsoluteTolerance = 0.0;
};

USTRUCT(BlueprintType)
struct PHYSICAEXPERIMENTS_API FPhysicaSignificantFigures
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	int32 Default = 4;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	int32 Min = 2;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	int32 Max = 8;
};

/**
 * One experiment, loaded from Content/PhysicaData/Experiments/<ID>.json (schema
 * "physica.experiment" version 2, Documentation/DECISIONS.md D-013).
 * Learner-facing text is English source text; localisation is tracked as backlog P4-004.
 */
USTRUCT(BlueprintType)
struct PHYSICAEXPERIMENTS_API FPhysicaExperimentDefinition
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FString Id;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FString Version;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FString WorldId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FString Title;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	EPhysicaReviewStatus ReviewStatus = EPhysicaReviewStatus::Draft;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	TArray<FString> LearningObjectives;

	/** IDs from PhysicaConstants.h that the experiment depends on. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	TArray<FString> ConstantIds;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FPhysicaSignificantFigures DisplaySignificantFigures;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	TArray<FPhysicaExperimentMode> Modes;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	TArray<FString> Assumptions;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	TArray<FString> Limitations;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	TArray<FPhysicaExperimentTestCase> Tests;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	TArray<FString> References;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FString LessonId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	TArray<FString> AudioIds;

	/** File the definition was loaded from, for error reports. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FString SourceFile;

	const FPhysicaExperimentMode* FindMode(FName ModeId) const;
};

USTRUCT(BlueprintType)
struct PHYSICAEXPERIMENTS_API FPhysicaWorldInfo
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FString Id;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FString Title;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Experiment")
	FString Status;
};

namespace Physica::Experiments
{
	/** Data-file spelling, e.g. "Scientifically Accurate Model" (docs/08). */
	PHYSICAEXPERIMENTS_API const TCHAR* GetFidelityLabel(EPhysicaFidelity Fidelity);
	PHYSICAEXPERIMENTS_API bool TryParseFidelityLabel(FStringView Label, EPhysicaFidelity& OutFidelity);
}
