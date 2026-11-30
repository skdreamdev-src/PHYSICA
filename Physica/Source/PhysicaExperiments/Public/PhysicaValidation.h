#pragma once

#include "CoreMinimal.h"

enum class EPhysicaIssueSeverity : uint8
{
	Warning,
	Error,
};

/** One problem found in a data file, located by a JSON path such as "modes[1].inputs[0].min". */
struct FPhysicaValidationIssue
{
	EPhysicaIssueSeverity Severity = EPhysicaIssueSeverity::Error;
	FString File;
	FString Path;
	FString Message;

	PHYSICAEXPERIMENTS_API FString ToString() const;
};

/** Developer-facing report. Messages are English and are never shown to learners. */
struct PHYSICAEXPERIMENTS_API FPhysicaValidationReport
{
	TArray<FPhysicaValidationIssue> Issues;

	void AddError(const FString& File, const FString& Path, const FString& Message);
	void AddWarning(const FString& File, const FString& Path, const FString& Message);

	int32 NumErrors() const;
	int32 NumWarnings() const;
	bool HasErrors() const { return NumErrors() > 0; }

	/** True if any error's path equals Path and its message contains MessageFragment (case-insensitive). For tests. */
	bool HasErrorAt(const FString& Path, const FString& MessageFragment = FString()) const;

	/** One issue per line. */
	FString ToString() const;

	/** Writes every issue to LogPhysica at matching verbosity. */
	void Log() const;
};
