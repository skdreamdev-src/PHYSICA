#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "PhysicaIds.h"
#include "PhysicaUnits.h"
#include "PhysicaValidation.h"
#include <initializer_list>

/**
 * Typed, path-aware access to parsed JSON for all Physica data files (experiments,
 * lessons, glossary). Every problem is recorded in an FPhysicaValidationReport with a
 * JSON path such as "modes[0].inputs[1].unit".
 */
namespace Physica::Data
{
	inline FString ChildPath(const FString& Path, const TCHAR* Key)
	{
		return Path.IsEmpty() ? FString(Key) : FString::Printf(TEXT("%s.%s"), *Path, Key);
	}

	inline FString ElementPath(const FString& Path, int32 Index)
	{
		return FString::Printf(TEXT("%s[%d]"), *Path, Index);
	}

	inline const TCHAR* JsonTypeName(EJson Type)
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

	/** Typed, path-aware JSON access that records every problem in the report. */
	class FJsonFieldReader
	{
	public:
		FJsonFieldReader(const FString& InSource, FPhysicaValidationReport& InReport)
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
}
