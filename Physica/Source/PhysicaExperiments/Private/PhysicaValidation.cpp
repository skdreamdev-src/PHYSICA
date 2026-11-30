#include "PhysicaValidation.h"
#include "PhysicaLog.h"
#include "Algo/Count.h"

FString FPhysicaValidationIssue::ToString() const
{
	const TCHAR* SeverityText = Severity == EPhysicaIssueSeverity::Error ? TEXT("error") : TEXT("warning");
	const FString Location = Path.IsEmpty() ? File : FString::Printf(TEXT("%s: %s"), *File, *Path);
	return FString::Printf(TEXT("%s: %s: %s"), SeverityText, *Location, *Message);
}

void FPhysicaValidationReport::AddError(const FString& File, const FString& Path, const FString& Message)
{
	Issues.Add({ EPhysicaIssueSeverity::Error, File, Path, Message });
}

void FPhysicaValidationReport::AddWarning(const FString& File, const FString& Path, const FString& Message)
{
	Issues.Add({ EPhysicaIssueSeverity::Warning, File, Path, Message });
}

int32 FPhysicaValidationReport::NumErrors() const
{
	return Algo::CountIf(Issues, [](const FPhysicaValidationIssue& Issue) { return Issue.Severity == EPhysicaIssueSeverity::Error; });
}

int32 FPhysicaValidationReport::NumWarnings() const
{
	return Issues.Num() - NumErrors();
}

bool FPhysicaValidationReport::HasErrorAt(const FString& Path, const FString& MessageFragment) const
{
	return Issues.ContainsByPredicate([&Path, &MessageFragment](const FPhysicaValidationIssue& Issue)
	{
		return Issue.Severity == EPhysicaIssueSeverity::Error
			&& Issue.Path == Path
			&& (MessageFragment.IsEmpty() || Issue.Message.Contains(MessageFragment, ESearchCase::IgnoreCase));
	});
}

FString FPhysicaValidationReport::ToString() const
{
	TArray<FString> Lines;
	for (const FPhysicaValidationIssue& Issue : Issues)
	{
		Lines.Add(Issue.ToString());
	}
	return FString::Join(Lines, TEXT("\n"));
}

void FPhysicaValidationReport::Log() const
{
	for (const FPhysicaValidationIssue& Issue : Issues)
	{
		if (Issue.Severity == EPhysicaIssueSeverity::Error)
		{
			UE_LOG(LogPhysica, Error, TEXT("%s"), *Issue.ToString());
		}
		else
		{
			UE_LOG(LogPhysica, Warning, TEXT("%s"), *Issue.ToString());
		}
	}
}
