#include "PhysicaExperimentData.h"
#include "PhysicaConstants.h"
#include "PhysicaFormat.h"
#include "PhysicaIds.h"
#include "PhysicaModel.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include <initializer_list>

namespace Physica::Experiments
{
	namespace
	{
		FString ChildPath(const FString& Path, const TCHAR* Key)
		{
			return Path.IsEmpty() ? FString(Key) : FString::Printf(TEXT("%s.%s"), *Path, Key);
		}

		FString ElementPath(const FString& Path, int32 Index)
		{
			return FString::Printf(TEXT("%s[%d]"), *Path, Index);
		}

		const TCHAR* JsonTypeName(EJson Type)
		{
			switch (Type)
			{
			case EJson::String:  return TEXT("string");
			case EJson::Number:  return TEXT("number");
			case EJson::Boolean: return TEXT("boolean");
			case EJson::Array:   return TEXT("array");
			case EJson::Object:  return TEXT("object");
			case EJson::Null:    return TEXT("null");
			default:             return TEXT("nothing");
			}
		}

		const TCHAR* QuantityName(EPhysicaQuantity Quantity)
		{
			switch (Quantity)
			{
			case EPhysicaQuantity::Mass:        return TEXT("mass");
			case EPhysicaQuantity::Energy:      return TEXT("energy");
			case EPhysicaQuantity::Velocity:    return TEXT("velocity");
			case EPhysicaQuantity::Time:        return TEXT("time");
			case EPhysicaQuantity::Temperature: return TEXT("temperature");
			default:                            return TEXT("a dimensionless quantity");
			}
		}

		FString JoinNames(const TArray<FName>& Names)
		{
			TArray<FString> Strings;
			for (const FName Name : Names)
			{
				Strings.Add(Name.ToString());
			}
			return FString::Join(Strings, TEXT(", "));
		}

		bool IsSemanticVersion(const FString& Version)
		{
			TArray<FString> Parts;
			Version.ParseIntoArray(Parts, TEXT("."), /*CullEmpty*/ false);
			if (Parts.Num() != 3)
			{
				return false;
			}
			for (const FString& Part : Parts)
			{
				if (Part.IsEmpty())
				{
					return false;
				}
				for (const TCHAR C : Part)
				{
					if (C < TEXT('0') || C > TEXT('9'))
					{
						return false;
					}
				}
			}
			return true;
		}

		/** Typed, path-aware JSON access that records every problem in the report. */
		class FReader
		{
		public:
			FReader(const FString& InSource, FPhysicaValidationReport& InReport)
				: Source(InSource), Report(InReport)
			{
			}

			void Error(const FString& Path, const FString& Message)
			{
				Report.AddError(Source, Path, Message);
				++ErrorCount;
			}

			void Warning(const FString& Path, const FString& Message)
			{
				Report.AddWarning(Source, Path, Message);
			}

			int32 GetErrorCount() const { return ErrorCount; }

			/** The field if present with the expected type. Missing (or null) fields are reported only when required. */
			TSharedPtr<FJsonValue> Field(const FJsonObject& Object, const FString& Path, const TCHAR* Key, EJson Expected, bool bRequired)
			{
				const TSharedPtr<FJsonValue> Value = Object.TryGetField(Key);
				if (!Value.IsValid() || Value->Type == EJson::Null)
				{
					if (bRequired)
					{
						Error(ChildPath(Path, Key), TEXT("is required"));
					}
					return nullptr;
				}
				if (Value->Type != Expected)
				{
					Error(ChildPath(Path, Key), FString::Printf(TEXT("must be a %s, found a %s"), JsonTypeName(Expected), JsonTypeName(Value->Type)));
					return nullptr;
				}
				return Value;
			}

			bool ReadString(const FJsonObject& Object, const FString& Path, const TCHAR* Key, FString& Out, bool bRequired)
			{
				const TSharedPtr<FJsonValue> Value = Field(Object, Path, Key, EJson::String, bRequired);
				if (!Value)
				{
					return false;
				}
				Out = Value->AsString();
				if (Out.TrimStartAndEnd().IsEmpty())
				{
					Error(ChildPath(Path, Key), TEXT("must not be empty"));
					return false;
				}
				return true;
			}

			bool ReadNumber(const FJsonObject& Object, const FString& Path, const TCHAR* Key, double& Out, bool bRequired)
			{
				const TSharedPtr<FJsonValue> Value = Field(Object, Path, Key, EJson::Number, bRequired);
				if (!Value)
				{
					return false;
				}
				const double Number = Value->AsNumber();
				if (!FMath::IsFinite(Number))
				{
					Error(ChildPath(Path, Key), TEXT("must be a finite number"));
					return false;
				}
				Out = Number;
				return true;
			}

			bool ReadInteger(const FJsonObject& Object, const FString& Path, const TCHAR* Key, int32& Out, bool bRequired)
			{
				double Number = 0.0;
				if (!ReadNumber(Object, Path, Key, Number, bRequired))
				{
					return false;
				}
				if (Number != FMath::FloorToDouble(Number) || FMath::Abs(Number) > MAX_int32)
				{
					Error(ChildPath(Path, Key), TEXT("must be a whole number"));
					return false;
				}
				Out = static_cast<int32>(Number);
				return true;
			}

			const TArray<TSharedPtr<FJsonValue>>* ReadArray(const FJsonObject& Object, const FString& Path, const TCHAR* Key, bool bRequired, int32 MinItems)
			{
				const TSharedPtr<FJsonValue> Value = Field(Object, Path, Key, EJson::Array, bRequired);
				if (!Value)
				{
					return nullptr;
				}
				// The array is owned by the parsed document, which outlives this reader.
				const TArray<TSharedPtr<FJsonValue>>& Items = Value->AsArray();
				if (Items.Num() < MinItems)
				{
					Error(ChildPath(Path, Key), FString::Printf(TEXT("needs at least %d item(s)"), MinItems));
				}
				return &Items;
			}

			TSharedPtr<FJsonObject> ReadObject(const FJsonObject& Object, const FString& Path, const TCHAR* Key, bool bRequired)
			{
				const TSharedPtr<FJsonValue> Value = Field(Object, Path, Key, EJson::Object, bRequired);
				return Value ? Value->AsObject() : nullptr;
			}

			void ReadStringArray(const FJsonObject& Object, const FString& Path, const TCHAR* Key, TArray<FString>& Out, bool bRequired, int32 MinItems)
			{
				const TArray<TSharedPtr<FJsonValue>>* Items = ReadArray(Object, Path, Key, bRequired, MinItems);
				if (!Items)
				{
					return;
				}
				const FString ArrayPath = ChildPath(Path, Key);
				for (int32 Index = 0; Index < Items->Num(); ++Index)
				{
					const TSharedPtr<FJsonValue>& Item = (*Items)[Index];
					if (!Item.IsValid() || Item->Type != EJson::String)
					{
						Error(ElementPath(ArrayPath, Index), TEXT("must be a string"));
						continue;
					}
					const FString Text = Item->AsString();
					if (Text.TrimStartAndEnd().IsEmpty())
					{
						Error(ElementPath(ArrayPath, Index), TEXT("must not be empty"));
						continue;
					}
					Out.Add(Text);
				}
			}

			bool ReadUnit(const FJsonObject& Object, const FString& Path, const TCHAR* Key, EPhysicaUnit& Out, bool bRequired)
			{
				FString Symbol;
				if (!ReadString(Object, Path, Key, Symbol, bRequired))
				{
					return false;
				}
				if (!Units::TryParseSymbol(Symbol, Out))
				{
					Error(ChildPath(Path, Key), FString::Printf(TEXT("unknown unit \"%s\" (symbols are case-sensitive, e.g. \"kg\", \"MJ\", \"1\" for dimensionless)"), *Symbol));
					return false;
				}
				return true;
			}

			bool ReadLocalId(const FJsonObject& Object, const FString& Path, const TCHAR* Key, FName& Out)
			{
				FString Id;
				if (!ReadString(Object, Path, Key, Id, /*bRequired*/ true))
				{
					return false;
				}
				if (!Ids::IsValidLocalId(Id))
				{
					Error(ChildPath(Path, Key), FString::Printf(TEXT("\"%s\" must start with a letter and contain only letters, digits and '_'"), *Id));
					return false;
				}
				Out = FName(*Id);
				return true;
			}

			void CheckKnownKeys(const FJsonObject& Object, const FString& Path, std::initializer_list<const TCHAR*> KnownKeys)
			{
				for (const auto& Pair : Object.Values)
				{
					const FString Key(*Pair.Key);
					bool bKnown = false;
					for (const TCHAR* Known : KnownKeys)
					{
						bKnown |= Key.Equals(Known, ESearchCase::CaseSensitive);
					}
					if (!bKnown)
					{
						Warning(ChildPath(Path, *Key), TEXT("unknown field, ignored (check the spelling)"));
					}
				}
			}

		private:
			const FString& Source;
			FPhysicaValidationReport& Report;
			int32 ErrorCount = 0;
		};

		void ParseInput(FReader& Reader, const FJsonObject& Object, const FString& Path, FPhysicaExperimentInput& Out)
		{
			Reader.CheckKnownKeys(Object, Path, { TEXT("id"), TEXT("label"), TEXT("type"), TEXT("unit"), TEXT("default"), TEXT("min"), TEXT("max"), TEXT("display_units"), TEXT("default_display_unit") });

			Reader.ReadLocalId(Object, Path, TEXT("id"), Out.Id);
			if (Object.HasField(TEXT("label")))
			{
				Reader.ReadString(Object, Path, TEXT("label"), Out.Label, false);
			}

			FString Type;
			if (Reader.ReadString(Object, Path, TEXT("type"), Type, true))
			{
				if (Type == TEXT("double"))       { Out.Type = EPhysicaValueType::Double; }
				else if (Type == TEXT("integer")) { Out.Type = EPhysicaValueType::Integer; }
				else if (Type == TEXT("boolean")) { Out.Type = EPhysicaValueType::Boolean; }
				else if (Type == TEXT("enum"))
				{
					Reader.Error(ChildPath(Path, TEXT("type")), TEXT("\"enum\" inputs are in the handoff schema but not supported by the runtime yet"));
				}
				else
				{
					Reader.Error(ChildPath(Path, TEXT("type")), FString::Printf(TEXT("\"%s\" must be one of: double, integer, boolean"), *Type));
				}
			}

			Reader.ReadUnit(Object, Path, TEXT("unit"), Out.Unit, true);

			bool bHasDefault = false;
			if (Out.Type == EPhysicaValueType::Boolean)
			{
				if (const TSharedPtr<FJsonValue> Default = Reader.Field(Object, Path, TEXT("default"), EJson::Boolean, true))
				{
					Out.DefaultValue = Default->AsBool() ? 1.0 : 0.0;
					bHasDefault = true;
				}
				if (Object.HasField(TEXT("min")) || Object.HasField(TEXT("max")))
				{
					Reader.Error(Path, TEXT("boolean inputs cannot have min or max"));
				}
				return;
			}

			bHasDefault = Reader.ReadNumber(Object, Path, TEXT("default"), Out.DefaultValue, true);
			Out.bHasMin = Reader.ReadNumber(Object, Path, TEXT("min"), Out.Min, false);
			Out.bHasMax = Reader.ReadNumber(Object, Path, TEXT("max"), Out.Max, false);

			if (Out.bHasMin && Out.bHasMax && Out.Min > Out.Max)
			{
				Reader.Error(ChildPath(Path, TEXT("max")), TEXT("must be greater than or equal to min"));
			}
			if (bHasDefault && Out.bHasMin && Out.DefaultValue < Out.Min)
			{
				Reader.Error(ChildPath(Path, TEXT("default")), TEXT("is below min"));
			}
			if (bHasDefault && Out.bHasMax && Out.DefaultValue > Out.Max)
			{
				Reader.Error(ChildPath(Path, TEXT("default")), TEXT("is above max"));
			}
			if (bHasDefault && Out.Type == EPhysicaValueType::Integer && Out.DefaultValue != FMath::FloorToDouble(Out.DefaultValue))
			{
				Reader.Error(ChildPath(Path, TEXT("default")), TEXT("must be a whole number for an integer input"));
			}

			TArray<FString> DisplaySymbols;
			Reader.ReadStringArray(Object, Path, TEXT("display_units"), DisplaySymbols, false, 1);
			const FString DisplayPath = ChildPath(Path, TEXT("display_units"));
			for (int32 Index = 0; Index < DisplaySymbols.Num(); ++Index)
			{
				EPhysicaUnit DisplayUnit;
				if (!Units::TryParseSymbol(DisplaySymbols[Index], DisplayUnit))
				{
					Reader.Error(ElementPath(DisplayPath, Index), FString::Printf(TEXT("unknown unit \"%s\""), *DisplaySymbols[Index]));
				}
				else if (Units::GetQuantity(DisplayUnit) != Units::GetQuantity(Out.Unit))
				{
					Reader.Error(ElementPath(DisplayPath, Index), FString::Printf(TEXT("\"%s\" does not measure %s"), *DisplaySymbols[Index], QuantityName(Units::GetQuantity(Out.Unit))));
				}
				else
				{
					Out.DisplayUnits.AddUnique(DisplayUnit);
				}
			}
			if (Out.DisplayUnits.IsEmpty())
			{
				Out.DisplayUnits.Add(Out.Unit);
			}

			Out.DefaultDisplayUnit = Out.DisplayUnits.Contains(Out.Unit) ? Out.Unit : Out.DisplayUnits[0];
			if (Object.HasField(TEXT("default_display_unit")))
			{
				EPhysicaUnit DefaultDisplayUnit;
				if (Reader.ReadUnit(Object, Path, TEXT("default_display_unit"), DefaultDisplayUnit, false))
				{
					if (Out.DisplayUnits.Contains(DefaultDisplayUnit))
					{
						Out.DefaultDisplayUnit = DefaultDisplayUnit;
					}
					else
					{
						Reader.Error(ChildPath(Path, TEXT("default_display_unit")), TEXT("must be one of display_units"));
					}
				}
			}
		}

		void ParseOutput(FReader& Reader, const FJsonObject& Object, const FString& Path, FPhysicaExperimentOutput& Out)
		{
			Reader.CheckKnownKeys(Object, Path, { TEXT("id"), TEXT("label"), TEXT("unit") });
			Reader.ReadLocalId(Object, Path, TEXT("id"), Out.Id);
			if (Object.HasField(TEXT("label")))
			{
				Reader.ReadString(Object, Path, TEXT("label"), Out.Label, false);
			}
			Reader.ReadUnit(Object, Path, TEXT("unit"), Out.Unit, true);
		}

		void CheckModeAgainstModel(FReader& Reader, const FString& Path, const IPhysicaModel& Model, const FPhysicaExperimentMode& Mode)
		{
			const FPhysicaModelSignature& Signature = Model.GetSignature();
			const FString ModelName = Model.GetId().ToString();

			for (const FPhysicaModelPort& Port : Signature.Inputs)
			{
				if (!Mode.FindInput(Port.Id))
				{
					Reader.Error(ChildPath(Path, TEXT("inputs")), FString::Printf(TEXT("model %s requires an input \"%s\" (%s)"), *ModelName, *Port.Id.ToString(), QuantityName(Units::GetQuantity(Port.Unit))));
				}
			}
			for (int32 Index = 0; Index < Mode.Inputs.Num(); ++Index)
			{
				const FPhysicaExperimentInput& Input = Mode.Inputs[Index];
				const FString InputPath = ElementPath(ChildPath(Path, TEXT("inputs")), Index);
				const FPhysicaModelPort* Port = Signature.FindInput(Input.Id);
				if (!Port)
				{
					Reader.Error(ChildPath(InputPath, TEXT("id")), FString::Printf(TEXT("\"%s\" is not an input of model %s"), *Input.Id.ToString(), *ModelName));
				}
				else if (Units::GetQuantity(Port->Unit) != Units::GetQuantity(Input.Unit))
				{
					Reader.Error(ChildPath(InputPath, TEXT("unit")), FString::Printf(TEXT("must measure %s to match model %s"), QuantityName(Units::GetQuantity(Port->Unit)), *ModelName));
				}
			}
			for (int32 Index = 0; Index < Mode.Outputs.Num(); ++Index)
			{
				const FPhysicaExperimentOutput& Output = Mode.Outputs[Index];
				const FString OutputPath = ElementPath(ChildPath(Path, TEXT("outputs")), Index);
				const FPhysicaModelPort* Port = Signature.FindOutput(Output.Id);
				if (!Port)
				{
					Reader.Error(ChildPath(OutputPath, TEXT("id")), FString::Printf(TEXT("\"%s\" is not an output of model %s"), *Output.Id.ToString(), *ModelName));
				}
				else if (Units::GetQuantity(Port->Unit) != Units::GetQuantity(Output.Unit))
				{
					Reader.Error(ChildPath(OutputPath, TEXT("unit")), FString::Printf(TEXT("must measure %s to match model %s"), QuantityName(Units::GetQuantity(Port->Unit)), *ModelName));
				}
			}
		}

		void ParseMode(FReader& Reader, const FJsonObject& Object, const FString& Path, FPhysicaExperimentMode& Out)
		{
			Reader.CheckKnownKeys(Object, Path, { TEXT("id"), TEXT("title"), TEXT("fidelity"), TEXT("model_id"), TEXT("model_options"), TEXT("equation"), TEXT("equation_template"), TEXT("inputs"), TEXT("outputs") });

			Reader.ReadLocalId(Object, Path, TEXT("id"), Out.Id);
			Reader.ReadString(Object, Path, TEXT("title"), Out.Title, true);

			FString Fidelity;
			if (Reader.ReadString(Object, Path, TEXT("fidelity"), Fidelity, true) && !TryParseFidelityLabel(Fidelity, Out.Fidelity))
			{
				Reader.Error(ChildPath(Path, TEXT("fidelity")), FString::Printf(
					TEXT("\"%s\" must be exactly one of: \"%s\", \"%s\", \"%s\" (one label per mode; docs/08)"), *Fidelity,
					GetFidelityLabel(EPhysicaFidelity::ScientificallyAccurateModel),
					GetFidelityLabel(EPhysicaFidelity::SimplifiedEducationalModel),
					GetFidelityLabel(EPhysicaFidelity::IllustrativeVisualization)));
			}

			const bool bNeedsEquation = Out.Fidelity != EPhysicaFidelity::IllustrativeVisualization;
			Reader.ReadString(Object, Path, TEXT("equation"), Out.Equation, bNeedsEquation);
			if (Object.HasField(TEXT("equation_template")))
			{
				Reader.ReadString(Object, Path, TEXT("equation_template"), Out.EquationTemplate, false);
			}

			const IPhysicaModel* Model = nullptr;
			FString ModelId;
			if (Reader.ReadString(Object, Path, TEXT("model_id"), ModelId, true))
			{
				Out.ModelId = FName(*ModelId);
				Model = Models::Find(Out.ModelId);
				if (!Model)
				{
					Reader.Error(ChildPath(Path, TEXT("model_id")), FString::Printf(TEXT("unknown model \"%s\"; registered models: %s"), *ModelId, *JoinNames(Models::GetRegisteredIds())));
				}
			}

			if (const TSharedPtr<FJsonObject> Options = Reader.ReadObject(Object, Path, TEXT("model_options"), false))
			{
				const FString OptionsPath = ChildPath(Path, TEXT("model_options"));
				for (const auto& Pair : Options->Values)
				{
					const FString Key(*Pair.Key);
					FString Value;
					if (!Reader.ReadString(*Options, OptionsPath, *Key, Value, true))
					{
						continue;
					}
					if (Model)
					{
						const FPhysicaModelOption* Option = Model->GetSignature().FindOption(FName(*Key));
						if (!Option)
						{
							Reader.Error(ChildPath(OptionsPath, *Key), FString::Printf(TEXT("model %s has no option \"%s\""), *ModelId, *Key));
							continue;
						}
						if (!Option->AllowedValues.Contains(Value))
						{
							Reader.Error(ChildPath(OptionsPath, *Key), FString::Printf(TEXT("\"%s\" must be one of: %s"), *Value, *FString::Join(Option->AllowedValues, TEXT(", "))));
							continue;
						}
					}
					Out.ModelOptions.Add(FName(*Key), Value);
				}
			}

			TSet<FName> SeenIds;
			if (const TArray<TSharedPtr<FJsonValue>>* Inputs = Reader.ReadArray(Object, Path, TEXT("inputs"), true, 0))
			{
				const FString InputsPath = ChildPath(Path, TEXT("inputs"));
				for (int32 Index = 0; Index < Inputs->Num(); ++Index)
				{
					const FString ItemPath = ElementPath(InputsPath, Index);
					const TSharedPtr<FJsonValue>& Item = (*Inputs)[Index];
					if (!Item.IsValid() || Item->Type != EJson::Object)
					{
						Reader.Error(ItemPath, TEXT("must be an object"));
						continue;
					}
					FPhysicaExperimentInput Input;
					ParseInput(Reader, *Item->AsObject(), ItemPath, Input);
					if (!Input.Id.IsNone() && SeenIds.Contains(Input.Id))
					{
						Reader.Error(ChildPath(ItemPath, TEXT("id")), FString::Printf(TEXT("duplicate id \"%s\" in this mode"), *Input.Id.ToString()));
					}
					SeenIds.Add(Input.Id);
					Out.Inputs.Add(MoveTemp(Input));
				}
			}

			if (const TArray<TSharedPtr<FJsonValue>>* Outputs = Reader.ReadArray(Object, Path, TEXT("outputs"), true, 1))
			{
				const FString OutputsPath = ChildPath(Path, TEXT("outputs"));
				for (int32 Index = 0; Index < Outputs->Num(); ++Index)
				{
					const FString ItemPath = ElementPath(OutputsPath, Index);
					const TSharedPtr<FJsonValue>& Item = (*Outputs)[Index];
					if (!Item.IsValid() || Item->Type != EJson::Object)
					{
						Reader.Error(ItemPath, TEXT("must be an object"));
						continue;
					}
					FPhysicaExperimentOutput Output;
					ParseOutput(Reader, *Item->AsObject(), ItemPath, Output);
					if (!Output.Id.IsNone() && SeenIds.Contains(Output.Id))
					{
						Reader.Error(ChildPath(ItemPath, TEXT("id")), FString::Printf(TEXT("duplicate id \"%s\" in this mode"), *Output.Id.ToString()));
					}
					SeenIds.Add(Output.Id);
					Out.Outputs.Add(MoveTemp(Output));
				}
			}

			if (Model)
			{
				CheckModeAgainstModel(Reader, Path, *Model, Out);
			}
		}

		void ParseTest(FReader& Reader, const FJsonObject& Object, const FString& Path, const FPhysicaExperimentDefinition& Definition, FPhysicaExperimentTestCase& Out)
		{
			Reader.CheckKnownKeys(Object, Path, { TEXT("name"), TEXT("mode"), TEXT("input"), TEXT("expected"), TEXT("expected_error"), TEXT("relative_tolerance"), TEXT("absolute_tolerance") });

			if (Object.HasField(TEXT("tolerance")))
			{
				Reader.Error(ChildPath(Path, TEXT("tolerance")), TEXT("is ambiguous; use relative_tolerance or absolute_tolerance"));
			}

			Reader.ReadString(Object, Path, TEXT("name"), Out.Name, true);

			const FPhysicaExperimentMode* Mode = nullptr;
			FString ModeId;
			if (Reader.ReadString(Object, Path, TEXT("mode"), ModeId, true))
			{
				Out.ModeId = FName(*ModeId);
				Mode = Definition.FindMode(Out.ModeId);
				if (!Mode)
				{
					Reader.Error(ChildPath(Path, TEXT("mode")), FString::Printf(TEXT("no mode \"%s\" in this experiment"), *ModeId));
				}
			}

			const bool bHasExpected = Object.HasField(TEXT("expected"));
			const bool bHasExpectedError = Object.HasField(TEXT("expected_error"));
			if (bHasExpected == bHasExpectedError)
			{
				Reader.Error(Path, TEXT("must have exactly one of \"expected\" or \"expected_error\""));
			}

			if (const TSharedPtr<FJsonObject> Input = Reader.ReadObject(Object, Path, TEXT("input"), true))
			{
				const FString InputPath = ChildPath(Path, TEXT("input"));
				for (const auto& Pair : Input->Values)
				{
					const FString Key(*Pair.Key);
					const FPhysicaExperimentInput* ModeInput = Mode ? Mode->FindInput(FName(*Key)) : nullptr;
					if (Mode && !ModeInput)
					{
						Reader.Error(ChildPath(InputPath, *Key), FString::Printf(TEXT("mode \"%s\" has no input \"%s\""), *ModeId, *Key));
						continue;
					}
					if (ModeInput && ModeInput->Type == EPhysicaValueType::Boolean)
					{
						if (const TSharedPtr<FJsonValue> Value = Reader.Field(*Input, InputPath, *Key, EJson::Boolean, true))
						{
							Out.Inputs.Add(FName(*Key), Value->AsBool() ? 1.0 : 0.0);
						}
						continue;
					}
					double Number = 0.0;
					if (Reader.ReadNumber(*Input, InputPath, *Key, Number, true))
					{
						Out.Inputs.Add(FName(*Key), Number);
					}
				}
				if (Mode && !bHasExpectedError)
				{
					for (const FPhysicaExperimentInput& ModeInput : Mode->Inputs)
					{
						if (!Out.Inputs.Contains(ModeInput.Id))
						{
							Reader.Error(InputPath, FString::Printf(TEXT("is missing \"%s\""), *ModeInput.Id.ToString()));
						}
					}
				}
			}

			if (bHasExpectedError)
			{
				FString ExpectedError;
				if (Reader.ReadString(Object, Path, TEXT("expected_error"), ExpectedError, true))
				{
					Out.ExpectedError = FName(*ExpectedError);
				}
			}

			if (bHasExpected)
			{
				if (const TSharedPtr<FJsonObject> Expected = Reader.ReadObject(Object, Path, TEXT("expected"), true))
				{
					const FString ExpectedPath = ChildPath(Path, TEXT("expected"));
					if (Expected->Values.IsEmpty())
					{
						Reader.Error(ExpectedPath, TEXT("needs at least one output value"));
					}
					for (const auto& Pair : Expected->Values)
					{
						const FString Key(*Pair.Key);
						if (Mode && !Mode->FindOutput(FName(*Key)))
						{
							Reader.Error(ChildPath(ExpectedPath, *Key), FString::Printf(TEXT("mode \"%s\" has no output \"%s\""), *ModeId, *Key));
							continue;
						}
						double Number = 0.0;
						if (Reader.ReadNumber(*Expected, ExpectedPath, *Key, Number, true))
						{
							Out.Expected.Add(FName(*Key), Number);
						}
					}
				}

				const bool bHasRelative = Reader.ReadNumber(Object, Path, TEXT("relative_tolerance"), Out.RelativeTolerance, false);
				const bool bHasAbsolute = Reader.ReadNumber(Object, Path, TEXT("absolute_tolerance"), Out.AbsoluteTolerance, false);
				if (!bHasRelative && !bHasAbsolute)
				{
					Reader.Error(Path, TEXT("needs relative_tolerance or absolute_tolerance (use absolute_tolerance 0 for an exact match)"));
				}
				if (Out.RelativeTolerance < 0.0)
				{
					Reader.Error(ChildPath(Path, TEXT("relative_tolerance")), TEXT("must not be negative"));
				}
				if (Out.AbsoluteTolerance < 0.0)
				{
					Reader.Error(ChildPath(Path, TEXT("absolute_tolerance")), TEXT("must not be negative"));
				}
			}
		}
	}

	bool ParseDefinition(const FString& Json, const FString& SourceName, const TSet<FString>& KnownWorldIds, FPhysicaExperimentDefinition& OutDefinition, FPhysicaValidationReport& Report)
	{
		FReader Reader(SourceName, Report);
		OutDefinition = FPhysicaExperimentDefinition();
		OutDefinition.SourceFile = SourceName;

		TSharedPtr<FJsonObject> Root;
		const TSharedRef<TJsonReader<>> JsonReader = TJsonReaderFactory<>::Create(Json);
		if (!FJsonSerializer::Deserialize(JsonReader, Root) || !Root.IsValid())
		{
			Reader.Error(TEXT("$"), FString::Printf(TEXT("not valid JSON: %s"), *JsonReader->GetErrorMessage()));
			return false;
		}
		const FJsonObject& Object = *Root;
		const FString Path;

		FString Schema;
		if (!Reader.ReadString(Object, Path, TEXT("schema"), Schema, true))
		{
			if (Object.HasField(TEXT("reference_test")) || Object.HasField(TEXT("caveats")))
			{
				Reader.Error(TEXT("$"), TEXT("this looks like the handoff's original example format (config/experiments). Convert it to schema version 2; see Documentation/DECISIONS.md D-013"));
			}
			return false;
		}
		if (Schema != ExperimentSchemaName)
		{
			Reader.Error(TEXT("schema"), FString::Printf(TEXT("must be \"%s\""), ExperimentSchemaName));
			return false;
		}
		int32 SchemaVersion = 0;
		if (!Reader.ReadInteger(Object, Path, TEXT("schema_version"), SchemaVersion, true))
		{
			return false;
		}
		if (SchemaVersion != ExperimentSchemaVersion)
		{
			Reader.Error(TEXT("schema_version"), FString::Printf(TEXT("%d is not supported; this build reads version %d"), SchemaVersion, ExperimentSchemaVersion));
			return false;
		}

		Reader.CheckKnownKeys(Object, Path, {
			TEXT("schema"), TEXT("schema_version"), TEXT("id"), TEXT("version"), TEXT("world_id"), TEXT("title"), TEXT("review_status"),
			TEXT("learning_objectives"), TEXT("constants"), TEXT("display_significant_figures"), TEXT("modes"),
			TEXT("assumptions"), TEXT("limitations"), TEXT("tests"), TEXT("references"), TEXT("lesson_id"), TEXT("audio_ids") });

		if (Reader.ReadString(Object, Path, TEXT("id"), OutDefinition.Id, true) && !Ids::IsValidExperimentId(OutDefinition.Id))
		{
			Reader.Error(TEXT("id"), FString::Printf(TEXT("\"%s\" must look like \"REL-001\" (2-5 capital letters, '-', 3 digits)"), *OutDefinition.Id));
		}

		if (Reader.ReadString(Object, Path, TEXT("version"), OutDefinition.Version, true) && !IsSemanticVersion(OutDefinition.Version))
		{
			Reader.Error(TEXT("version"), FString::Printf(TEXT("\"%s\" must be MAJOR.MINOR.PATCH, e.g. \"1.0.0\""), *OutDefinition.Version));
		}

		if (Reader.ReadString(Object, Path, TEXT("world_id"), OutDefinition.WorldId, true))
		{
			if (!Ids::IsValidWorldId(OutDefinition.WorldId))
			{
				Reader.Error(TEXT("world_id"), FString::Printf(TEXT("\"%s\" must look like \"W06_RELATIVITY\""), *OutDefinition.WorldId));
			}
			else if (!KnownWorldIds.IsEmpty() && !KnownWorldIds.Contains(OutDefinition.WorldId))
			{
				Reader.Error(TEXT("world_id"), FString::Printf(TEXT("\"%s\" is not in the world registry"), *OutDefinition.WorldId));
			}
		}

		Reader.ReadString(Object, Path, TEXT("title"), OutDefinition.Title, true);

		FString ReviewStatus;
		if (Reader.ReadString(Object, Path, TEXT("review_status"), ReviewStatus, true))
		{
			if (ReviewStatus == TEXT("draft"))               { OutDefinition.ReviewStatus = EPhysicaReviewStatus::Draft; }
			else if (ReviewStatus == TEXT("pending_review")) { OutDefinition.ReviewStatus = EPhysicaReviewStatus::PendingReview; }
			else if (ReviewStatus == TEXT("approved"))       { OutDefinition.ReviewStatus = EPhysicaReviewStatus::Approved; }
			else
			{
				Reader.Error(TEXT("review_status"), FString::Printf(TEXT("\"%s\" must be one of: draft, pending_review, approved"), *ReviewStatus));
			}
		}

		Reader.ReadStringArray(Object, Path, TEXT("learning_objectives"), OutDefinition.LearningObjectives, true, 1);

		Reader.ReadStringArray(Object, Path, TEXT("constants"), OutDefinition.ConstantIds, false, 0);
		for (int32 Index = 0; Index < OutDefinition.ConstantIds.Num(); ++Index)
		{
			if (!Constants::FindById(OutDefinition.ConstantIds[Index]))
			{
				Reader.Error(ElementPath(TEXT("constants"), Index), FString::Printf(TEXT("unknown constant \"%s\"; constants live in PhysicaConstants.h"), *OutDefinition.ConstantIds[Index]));
			}
		}

		if (const TSharedPtr<FJsonObject> SigFigs = Reader.ReadObject(Object, Path, TEXT("display_significant_figures"), false))
		{
			const FString SigFigPath = TEXT("display_significant_figures");
			Reader.CheckKnownKeys(*SigFigs, SigFigPath, { TEXT("default"), TEXT("min"), TEXT("max") });
			FPhysicaSignificantFigures& Figures = OutDefinition.DisplaySignificantFigures;
			Reader.ReadInteger(*SigFigs, SigFigPath, TEXT("default"), Figures.Default, true);
			Reader.ReadInteger(*SigFigs, SigFigPath, TEXT("min"), Figures.Min, true);
			Reader.ReadInteger(*SigFigs, SigFigPath, TEXT("max"), Figures.Max, true);
			if (!(Format::MinSignificantFigures <= Figures.Min && Figures.Min <= Figures.Default && Figures.Default <= Figures.Max && Figures.Max <= Format::MaxSignificantFigures))
			{
				Reader.Error(SigFigPath, FString::Printf(TEXT("needs %d <= min <= default <= max <= %d"), Format::MinSignificantFigures, Format::MaxSignificantFigures));
			}
		}

		if (const TArray<TSharedPtr<FJsonValue>>* Modes = Reader.ReadArray(Object, Path, TEXT("modes"), true, 1))
		{
			TSet<FName> ModeIds;
			for (int32 Index = 0; Index < Modes->Num(); ++Index)
			{
				const FString ModePath = ElementPath(TEXT("modes"), Index);
				const TSharedPtr<FJsonValue>& Item = (*Modes)[Index];
				if (!Item.IsValid() || Item->Type != EJson::Object)
				{
					Reader.Error(ModePath, TEXT("must be an object"));
					continue;
				}
				FPhysicaExperimentMode Mode;
				ParseMode(Reader, *Item->AsObject(), ModePath, Mode);
				if (!Mode.Id.IsNone() && ModeIds.Contains(Mode.Id))
				{
					Reader.Error(ChildPath(ModePath, TEXT("id")), FString::Printf(TEXT("duplicate mode id \"%s\""), *Mode.Id.ToString()));
				}
				ModeIds.Add(Mode.Id);
				OutDefinition.Modes.Add(MoveTemp(Mode));
			}
		}

		// Equation templates may only name this mode's inputs and outputs and the declared constants.
		for (int32 ModeIndex = 0; ModeIndex < OutDefinition.Modes.Num(); ++ModeIndex)
		{
			const FPhysicaExperimentMode& Mode = OutDefinition.Modes[ModeIndex];
			if (Mode.EquationTemplate.IsEmpty())
			{
				continue;
			}
			const FString TemplatePath = ChildPath(ElementPath(TEXT("modes"), ModeIndex), TEXT("equation_template"));
			TArray<FString> Placeholders;
			if (!ExtractTemplatePlaceholders(Mode.EquationTemplate, Placeholders))
			{
				Reader.Error(TemplatePath, TEXT("has an unmatched '{' or '}'"));
				continue;
			}
			for (const FString& Placeholder : Placeholders)
			{
				const FName Name(*Placeholder);
				if (!Mode.FindInput(Name) && !Mode.FindOutput(Name) && !OutDefinition.ConstantIds.Contains(Placeholder))
				{
					Reader.Error(TemplatePath, FString::Printf(TEXT("placeholder {%s} is not an input, output or listed constant of this mode"), *Placeholder));
				}
			}
		}

		// CLAUDE.md 1.5: every experiment states assumptions, limitations and tests.
		Reader.ReadStringArray(Object, Path, TEXT("assumptions"), OutDefinition.Assumptions, true, 1);
		Reader.ReadStringArray(Object, Path, TEXT("limitations"), OutDefinition.Limitations, true, 1);

		if (const TArray<TSharedPtr<FJsonValue>>* Tests = Reader.ReadArray(Object, Path, TEXT("tests"), true, 1))
		{
			TSet<FString> TestNames;
			for (int32 Index = 0; Index < Tests->Num(); ++Index)
			{
				const FString TestPath = ElementPath(TEXT("tests"), Index);
				const TSharedPtr<FJsonValue>& Item = (*Tests)[Index];
				if (!Item.IsValid() || Item->Type != EJson::Object)
				{
					Reader.Error(TestPath, TEXT("must be an object"));
					continue;
				}
				FPhysicaExperimentTestCase Test;
				ParseTest(Reader, *Item->AsObject(), TestPath, OutDefinition, Test);
				if (!Test.Name.IsEmpty() && TestNames.Contains(Test.Name))
				{
					Reader.Error(ChildPath(TestPath, TEXT("name")), FString::Printf(TEXT("duplicate test name \"%s\""), *Test.Name));
				}
				TestNames.Add(Test.Name);
				OutDefinition.Tests.Add(MoveTemp(Test));
			}
		}

		Reader.ReadStringArray(Object, Path, TEXT("references"), OutDefinition.References, false, 0);
		for (int32 Index = 0; Index < OutDefinition.References.Num(); ++Index)
		{
			const FString& Reference = OutDefinition.References[Index];
			if (Reference.StartsWith(TEXT("http://")))
			{
				Reader.Warning(ElementPath(TEXT("references"), Index), TEXT("prefer an https:// link"));
			}
			else if (!Reference.StartsWith(TEXT("https://")))
			{
				Reader.Error(ElementPath(TEXT("references"), Index), TEXT("must be an http(s) URL"));
			}
		}

		if (Object.HasField(TEXT("lesson_id")))
		{
			Reader.ReadString(Object, Path, TEXT("lesson_id"), OutDefinition.LessonId, false);
		}
		Reader.ReadStringArray(Object, Path, TEXT("audio_ids"), OutDefinition.AudioIds, false, 0);

		return Reader.GetErrorCount() == 0;
	}

	bool ParseWorldRegistry(const FString& Json, const FString& SourceName, TArray<FPhysicaWorldInfo>& OutWorlds, FPhysicaValidationReport& Report)
	{
		FReader Reader(SourceName, Report);
		OutWorlds.Reset();

		TSharedPtr<FJsonObject> Root;
		const TSharedRef<TJsonReader<>> JsonReader = TJsonReaderFactory<>::Create(Json);
		if (!FJsonSerializer::Deserialize(JsonReader, Root) || !Root.IsValid())
		{
			Reader.Error(TEXT("$"), FString::Printf(TEXT("not valid JSON: %s"), *JsonReader->GetErrorMessage()));
			return false;
		}

		Reader.CheckKnownKeys(*Root, FString(), { TEXT("project_id"), TEXT("project_title"), TEXT("schema_version"), TEXT("platforms"), TEXT("worlds") });

		if (const TArray<TSharedPtr<FJsonValue>>* Worlds = Reader.ReadArray(*Root, FString(), TEXT("worlds"), true, 1))
		{
			TSet<FString> Seen;
			for (int32 Index = 0; Index < Worlds->Num(); ++Index)
			{
				const FString WorldPath = ElementPath(TEXT("worlds"), Index);
				const TSharedPtr<FJsonValue>& Item = (*Worlds)[Index];
				if (!Item.IsValid() || Item->Type != EJson::Object)
				{
					Reader.Error(WorldPath, TEXT("must be an object"));
					continue;
				}
				const FJsonObject& WorldObject = *Item->AsObject();
				Reader.CheckKnownKeys(WorldObject, WorldPath, { TEXT("id"), TEXT("title"), TEXT("document"), TEXT("status") });

				FPhysicaWorldInfo World;
				if (Reader.ReadString(WorldObject, WorldPath, TEXT("id"), World.Id, true))
				{
					if (!Ids::IsValidWorldId(World.Id))
					{
						Reader.Error(ChildPath(WorldPath, TEXT("id")), FString::Printf(TEXT("\"%s\" must look like \"W06_RELATIVITY\""), *World.Id));
					}
					else if (Seen.Contains(World.Id))
					{
						Reader.Error(ChildPath(WorldPath, TEXT("id")), FString::Printf(TEXT("duplicate world id \"%s\""), *World.Id));
					}
					Seen.Add(World.Id);
				}
				Reader.ReadString(WorldObject, WorldPath, TEXT("title"), World.Title, true);
				Reader.ReadString(WorldObject, WorldPath, TEXT("status"), World.Status, false);
				OutWorlds.Add(MoveTemp(World));
			}
		}

		return Reader.GetErrorCount() == 0;
	}
}
