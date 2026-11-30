#include "PhysicaExperimentData.h"
#include "PhysicaFormat.h"
#include "PhysicaLog.h"
#include "PhysicaModel.h"
#include "PhysicaProjectSettings.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace Physica::Experiments
{
	bool ExtractTemplatePlaceholders(const FString& Template, TArray<FString>& OutNames)
	{
		OutNames.Reset();
		int32 Open = INDEX_NONE;
		for (int32 Index = 0; Index < Template.Len(); ++Index)
		{
			const TCHAR C = Template[Index];
			if (C == TEXT('{'))
			{
				if (Open != INDEX_NONE)
				{
					return false;
				}
				Open = Index;
			}
			else if (C == TEXT('}'))
			{
				if (Open == INDEX_NONE || Index == Open + 1)
				{
					return false;
				}
				OutNames.AddUnique(Template.Mid(Open + 1, Index - Open - 1));
				Open = INDEX_NONE;
			}
		}
		return Open == INDEX_NONE;
	}

	const TCHAR* CheckInputValue(const FPhysicaExperimentInput& Input, double Value)
	{
		if (!FMath::IsFinite(Value))
		{
			return EvalErrors::NonFiniteInput;
		}
		if (Input.Type == EPhysicaValueType::Integer && Value != FMath::FloorToDouble(Value))
		{
			return EvalErrors::NotAnInteger;
		}
		if (Input.Type == EPhysicaValueType::Boolean && Value != 0.0 && Value != 1.0)
		{
			return EvalErrors::NotABoolean;
		}
		if (Input.bHasMin && Value < Input.Min)
		{
			return EvalErrors::BelowMinimum;
		}
		if (Input.bHasMax && Value > Input.Max)
		{
			return EvalErrors::AboveMaximum;
		}
		return nullptr;
	}

	namespace
	{
		FModeEvaluation Fail(const TCHAR* Error, const FString& Detail)
		{
			FModeEvaluation Result;
			Result.Error = Error;
			Result.ErrorDetail = Detail;
			return Result;
		}
	}

	FModeEvaluation EvaluateMode(const FPhysicaExperimentMode& Mode, const TMap<FName, double>& Inputs)
	{
		const IPhysicaModel* Model = Models::Find(Mode.ModelId);
		if (!Model)
		{
			return Fail(EvalErrors::UnknownModel, Mode.ModelId.ToString());
		}
		const FPhysicaModelSignature& Signature = Model->GetSignature();

		for (const TPair<FName, double>& Pair : Inputs)
		{
			if (!Mode.FindInput(Pair.Key))
			{
				return Fail(EvalErrors::UnknownInput, Pair.Key.ToString());
			}
		}

		TMap<FName, double> ModelInputs;
		for (const FPhysicaExperimentInput& Input : Mode.Inputs)
		{
			const FString InputName = Input.Id.ToString();
			const double* Value = Inputs.Find(Input.Id);
			if (!Value)
			{
				return Fail(EvalErrors::MissingInput, InputName);
			}
			if (const TCHAR* InputError = CheckInputValue(Input, *Value))
			{
				return Fail(InputError, InputName);
			}

			const FPhysicaModelPort* Port = Signature.FindInput(Input.Id);
			if (!Port)
			{
				return Fail(EvalErrors::SignatureMismatch, InputName);
			}
			const TOptional<double> Converted = Units::Convert(*Value, Input.Unit, Port->Unit);
			if (!Converted.IsSet())
			{
				return Fail(EvalErrors::UnitConversionFailed, InputName);
			}
			ModelInputs.Add(Input.Id, Converted.GetValue());
		}
		for (const FPhysicaModelPort& Port : Signature.Inputs)
		{
			if (!ModelInputs.Contains(Port.Id))
			{
				return Fail(EvalErrors::SignatureMismatch, Port.Id.ToString());
			}
		}

		TMap<FName, FString> Options;
		for (const FPhysicaModelOption& Option : Signature.Options)
		{
			const FString* Configured = Mode.ModelOptions.Find(Option.Id);
			Options.Add(Option.Id, Configured ? *Configured : Option.DefaultValue);
		}

		const FPhysicaModelEvaluation Evaluation = Model->Evaluate(ModelInputs, Options);
		if (!Evaluation.IsValid())
		{
			FModeEvaluation Result;
			Result.Error = Evaluation.Error;
			return Result;
		}

		FModeEvaluation Result;
		for (const FPhysicaExperimentOutput& Output : Mode.Outputs)
		{
			const FString OutputName = Output.Id.ToString();
			const FPhysicaModelPort* Port = Signature.FindOutput(Output.Id);
			const double* Value = Evaluation.Outputs.Find(Output.Id);
			if (!Port || !Value)
			{
				return Fail(EvalErrors::SignatureMismatch, OutputName);
			}
			const TOptional<double> Converted = Units::Convert(*Value, Port->Unit, Output.Unit);
			if (!Converted.IsSet())
			{
				return Fail(EvalErrors::UnitConversionFailed, OutputName);
			}
			Result.Outputs.Add(Output.Id, Converted.GetValue());
		}
		return Result;
	}

	TArray<FDataTestResult> RunDataTests(const FPhysicaExperimentDefinition& Definition)
	{
		TArray<FDataTestResult> Results;
		for (const FPhysicaExperimentTestCase& Test : Definition.Tests)
		{
			FDataTestResult& Result = Results.AddDefaulted_GetRef();
			Result.TestName = Test.Name;

			const FPhysicaExperimentMode* Mode = Definition.FindMode(Test.ModeId);
			if (!Mode)
			{
				Result.Detail = FString::Printf(TEXT("no mode \"%s\""), *Test.ModeId.ToString());
				continue;
			}

			const FModeEvaluation Evaluation = EvaluateMode(*Mode, Test.Inputs);
			const FString ErrorText = Evaluation.ErrorDetail.IsEmpty()
				? Evaluation.Error.ToString()
				: FString::Printf(TEXT("%s (%s)"), *Evaluation.Error.ToString(), *Evaluation.ErrorDetail);

			if (!Test.ExpectedError.IsNone())
			{
				Result.bPassed = Evaluation.Error == Test.ExpectedError;
				Result.Detail = Result.bPassed
					? FString::Printf(TEXT("rejected as expected: %s"), *ErrorText)
					: FString::Printf(TEXT("expected error \"%s\", got %s"), *Test.ExpectedError.ToString(), Evaluation.IsValid() ? TEXT("success") : *ErrorText);
				continue;
			}

			if (!Evaluation.IsValid())
			{
				Result.Detail = FString::Printf(TEXT("unexpected error: %s"), *ErrorText);
				continue;
			}

			Result.bPassed = true;
			TArray<FString> Lines;
			for (const TPair<FName, double>& Expected : Test.Expected)
			{
				const double* Actual = Evaluation.Outputs.Find(Expected.Key);
				if (!Actual)
				{
					Result.bPassed = false;
					Lines.Add(FString::Printf(TEXT("%s: missing from outputs"), *Expected.Key.ToString()));
					continue;
				}
				const double Difference = FMath::Abs(*Actual - Expected.Value);
				const double Tolerance = FMath::Max(Test.AbsoluteTolerance, Test.RelativeTolerance * FMath::Abs(Expected.Value));
				const bool bWithin = Difference <= Tolerance;
				Result.bPassed &= bWithin;
				Lines.Add(FString::Printf(TEXT("%s: expected %s, got %s, |diff| %s %s tolerance %s"),
					*Expected.Key.ToString(),
					*Format::ToInvariantScientificString(Expected.Value, 15),
					*Format::ToInvariantScientificString(*Actual, 15),
					*Format::ToInvariantScientificString(Difference, 3),
					bWithin ? TEXT("<=") : TEXT(">"),
					*Format::ToInvariantScientificString(Tolerance, 3)));
			}
			Result.Detail = FString::Join(Lines, TEXT("; "));
		}
		return Results;
	}

	bool LoadDirectory(const FString& Directory, const TSet<FString>& KnownWorldIds, TArray<FPhysicaExperimentDefinition>& OutDefinitions, FPhysicaValidationReport& Report)
	{
		const int32 ErrorsBefore = Report.NumErrors();
		IFileManager& FileManager = IFileManager::Get();
		if (!FileManager.DirectoryExists(*Directory))
		{
			Report.AddError(Directory, FString(), TEXT("experiment directory not found"));
			return false;
		}

		TArray<FString> FileNames;
		FileManager.FindFiles(FileNames, *Directory, TEXT(".json"));
		FileNames.Sort();
		if (FileNames.IsEmpty())
		{
			Report.AddWarning(Directory, FString(), TEXT("no experiment files found"));
		}

		TMap<FString, FString> FileById;
		for (const FString& FileName : FileNames)
		{
			const FString FilePath = FPaths::Combine(Directory, FileName);
			FString Json;
			if (!FFileHelper::LoadFileToString(Json, *FilePath))
			{
				Report.AddError(FileName, FString(), TEXT("could not be read"));
				continue;
			}

			FPhysicaExperimentDefinition Definition;
			if (!ParseDefinition(Json, FileName, KnownWorldIds, Definition, Report))
			{
				continue;
			}
			if (const FString* Existing = FileById.Find(Definition.Id))
			{
				Report.AddError(FileName, TEXT("id"), FString::Printf(TEXT("experiment \"%s\" is already defined in %s"), *Definition.Id, **Existing));
				continue;
			}
			FileById.Add(Definition.Id, FileName);
			OutDefinitions.Add(MoveTemp(Definition));
		}

		return Report.NumErrors() == ErrorsBefore;
	}

	bool LoadProjectData(TArray<FPhysicaWorldInfo>& OutWorlds, TArray<FPhysicaExperimentDefinition>& OutDefinitions, FPhysicaValidationReport& Report)
	{
		const UPhysicaProjectSettings* Settings = GetDefault<UPhysicaProjectSettings>();
		const int32 ErrorsBefore = Report.NumErrors();

		const FString RegistryPath = Settings->GetWorldRegistryFilePath();
		FString RegistryJson;
		TSet<FString> KnownWorldIds;
		if (!FFileHelper::LoadFileToString(RegistryJson, *RegistryPath))
		{
			Report.AddError(Settings->WorldRegistryFile, FString(), TEXT("world registry could not be read"));
		}
		else if (ParseWorldRegistry(RegistryJson, Settings->WorldRegistryFile, OutWorlds, Report))
		{
			for (const FPhysicaWorldInfo& World : OutWorlds)
			{
				KnownWorldIds.Add(World.Id);
			}
		}

		LoadDirectory(Settings->GetExperimentDataDirectoryPath(), KnownWorldIds, OutDefinitions, Report);

		const bool bOk = Report.NumErrors() == ErrorsBefore;
		UE_LOG(LogPhysica, Log, TEXT("Experiment data: %d world(s), %d experiment(s), %d error(s), %d warning(s)."),
			OutWorlds.Num(), OutDefinitions.Num(), Report.NumErrors() - ErrorsBefore, Report.NumWarnings());
		return bOk;
	}
}
