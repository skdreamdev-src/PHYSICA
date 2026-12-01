#include "PhysicaBuildMaterialsCommandlet.h"
#include "PhysicaEditorAssets.h"
#include "PhysicaLog.h"
#include "PhysicaMaterialState.h"
#include "PhysicaUITokens.h"
#include "AssetCompilingManager.h"
#include "Dom/JsonObject.h"
#include "Factories/MaterialFactoryNew.h"
#include "Factories/MaterialInstanceConstantFactoryNew.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionFresnel.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	const FString MasterFolder = TEXT("/Game/Art/Materials");

	/** Builds one master material graph; expressions are laid out left to right for readability. */
	class FMasterBuilder
	{
	public:
		explicit FMasterBuilder(UMaterial* InMaterial) : Material(InMaterial) {}

		UMaterialEditorOnlyData& Outputs() { return *Material->GetEditorOnlyData(); }

		UMaterialExpressionVectorParameter* Vector(FName Name, const FLinearColor& Default)
		{
			UMaterialExpressionVectorParameter* Parameter = Add<UMaterialExpressionVectorParameter>();
			Parameter->ParameterName = Name;
			Parameter->DefaultValue = Default;
			return Parameter;
		}

		UMaterialExpressionScalarParameter* Scalar(FName Name, float Default)
		{
			UMaterialExpressionScalarParameter* Parameter = Add<UMaterialExpressionScalarParameter>();
			Parameter->ParameterName = Name;
			Parameter->DefaultValue = Default;
			return Parameter;
		}

		/** A scalar set per component through custom primitive data (PhysicaMaterialState.h). */
		UMaterialExpressionScalarParameter* State(FName Name)
		{
			UMaterialExpressionScalarParameter* Parameter = Scalar(Name, 0.0f);
			Parameter->bUseCustomPrimitiveData = true;
			Parameter->PrimitiveDataIndex = static_cast<uint8>(Physica::Materials::StateDataIndex);
			return Parameter;
		}

		UMaterialExpression* Multiply(UMaterialExpression* A, UMaterialExpression* B)
		{
			UMaterialExpressionMultiply* Node = Add<UMaterialExpressionMultiply>();
			Node->A.Connect(0, A);
			Node->B.Connect(0, B);
			return Node;
		}

		UMaterialExpression* AddNodes(UMaterialExpression* A, UMaterialExpression* B)
		{
			UMaterialExpressionAdd* Node = Add<UMaterialExpressionAdd>();
			Node->A.Connect(0, A);
			Node->B.Connect(0, B);
			return Node;
		}

		UMaterialExpression* Lerp(UMaterialExpression* A, UMaterialExpression* B, UMaterialExpression* Alpha)
		{
			UMaterialExpressionLinearInterpolate* Node = Add<UMaterialExpressionLinearInterpolate>();
			Node->A.Connect(0, A);
			Node->B.Connect(0, B);
			Node->Alpha.Connect(0, Alpha);
			return Node;
		}

		template <typename T>
		T* Add()
		{
			const int32 Index = NextIndex++;
			return CastChecked<T>(UMaterialEditingLibrary::CreateMaterialExpression(Material, T::StaticClass(), -600 + 220 * (Index / 6), -200 + 110 * (Index % 6)));
		}

	private:
		UMaterial* Material;
		int32 NextIndex = 0;
	};

	UMaterial* NewMaterial(const FString& Name)
	{
		UPackage* Package = Physica::EditorAssets::CreateCleanPackage(MasterFolder / Name);
		if (!Package)
		{
			return nullptr;
		}
		UMaterialFactoryNew* Factory = NewObject<UMaterialFactoryNew>();
		return Cast<UMaterial>(Factory->FactoryCreateNew(UMaterial::StaticClass(), Package, *Name, RF_Public | RF_Standalone, nullptr, GWarn));
	}

	/** Opaque, lit: metals, ceramics, polymer, screens. Optional glow, and the focus accent for controls. */
	UMaterial* BuildSurface()
	{
		UMaterial* Material = NewMaterial(TEXT("M_Physica_Surface"));
		if (!Material)
		{
			return nullptr;
		}
		FMasterBuilder B(Material);
		B.Outputs().BaseColor.Connect(0, B.Vector(TEXT("BaseColor"), FLinearColor(0.5f, 0.5f, 0.5f)));
		B.Outputs().Metallic.Connect(0, B.Scalar(TEXT("Metallic"), 0.0f));
		B.Outputs().Roughness.Connect(0, B.Scalar(TEXT("Roughness"), 0.5f));
		B.Outputs().Specular.Connect(0, B.Scalar(TEXT("Specular"), 0.5f));
		// The focus accent: the UI focus colour (docs/11), restrained (docs EXP-REL-001 "Focused").
		const FLinearColor FocusColor = FLinearColor::FromSRGBColor(Physica::Tokens::GetColor(EPhysicaColorRole::Focus, false));
		UMaterialExpression* Glow = B.Multiply(B.Vector(TEXT("EmissiveColor"), FLinearColor::Black), B.Scalar(TEXT("EmissiveStrength"), 0.0f));
		UMaterialExpression* Accent = B.Multiply(B.Vector(TEXT("AccentColor"), FocusColor),
			B.Multiply(B.State(TEXT("Accent")), B.Scalar(TEXT("AccentStrength"), 0.35f)));
		B.Outputs().EmissiveColor.Connect(0, B.AddNodes(Glow, Accent));
		return Material;
	}

	/** Thin protective glass: translucent, lit per pixel, more opaque at grazing angles (Fresnel). */
	UMaterial* BuildGlass()
	{
		UMaterial* Material = NewMaterial(TEXT("M_Physica_Glass"));
		if (!Material)
		{
			return nullptr;
		}
		Material->BlendMode = BLEND_Translucent;
		Material->TranslucencyLightingMode = TLM_SurfacePerPixelLighting;
		FMasterBuilder B(Material);
		B.Outputs().BaseColor.Connect(0, B.Vector(TEXT("BaseColor"), FLinearColor(0.9f, 0.95f, 1.0f)));
		B.Outputs().Roughness.Connect(0, B.Scalar(TEXT("Roughness"), 0.05f));
		B.Outputs().Specular.Connect(0, B.Scalar(TEXT("Specular"), 0.5f));
		UMaterialExpressionFresnel* Fresnel = B.Add<UMaterialExpressionFresnel>();
		Fresnel->Exponent = 4.0f;
		B.Outputs().Opacity.Connect(0, B.Lerp(B.Scalar(TEXT("Opacity"), 0.08f), B.Scalar(TEXT("EdgeOpacity"), 0.45f), Fresnel));
		return Material;
	}

	/** Data indicators (the energy arc): a dim idle glow, and full glow when the component is lit. */
	UMaterial* BuildIndicator()
	{
		UMaterial* Material = NewMaterial(TEXT("M_Physica_Indicator"));
		if (!Material)
		{
			return nullptr;
		}
		FMasterBuilder B(Material);
		B.Outputs().BaseColor.Connect(0, B.Vector(TEXT("BaseColor"), FLinearColor(0.05f, 0.25f, 0.55f)));
		B.Outputs().Metallic.Connect(0, B.Scalar(TEXT("Metallic"), 0.0f));
		B.Outputs().Roughness.Connect(0, B.Scalar(TEXT("Roughness"), 0.3f));
		UMaterialExpression* Strength = B.Lerp(B.Scalar(TEXT("IdleStrength"), 0.1f), B.Scalar(TEXT("LitStrength"), 2.5f), B.State(TEXT("Lit")));
		B.Outputs().EmissiveColor.Connect(0, B.Multiply(B.Vector(TEXT("EmissiveColor"), FLinearColor(0.25f, 0.55f, 1.0f)), Strength));
		return Material;
	}

	bool CompileAndSave(UMaterial* Material)
	{
		if (!Material)
		{
			return false;
		}
		Material->PreEditChange(nullptr);
		Material->PostEditChange();
		FAssetCompilingManager::Get().FinishAllCompilation();
		bool bOk = true;
		if (const FMaterialResource* Resource = Material->GetMaterialResource(GMaxRHIShaderPlatform))
		{
			for (const FString& Error : Resource->GetCompileErrors())
			{
				UE_LOG(LogPhysica, Error, TEXT("%s: %s"), *Material->GetName(), *Error);
				bOk = false;
			}
		}
		return Physica::EditorAssets::SavePackage(Material) && bOk;
	}

	bool ReadColor(const TSharedPtr<FJsonValue>& Value, FLinearColor& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (!Value.IsValid() || !Value->TryGetArray(Values) || (Values->Num() != 3 && Values->Num() != 4))
		{
			return false;
		}
		double Channels[4] = { 0.0, 0.0, 0.0, 1.0 };
		for (int32 Index = 0; Index < Values->Num(); ++Index)
		{
			if (!(*Values)[Index]->TryGetNumber(Channels[Index]) || !FMath::IsFinite(Channels[Index]) || Channels[Index] < 0.0)
			{
				return false;
			}
		}
		// Blender stores colours as linear values, the same space Unreal material parameters use.
		Out = FLinearColor(static_cast<float>(Channels[0]), static_cast<float>(Channels[1]), static_cast<float>(Channels[2]), static_cast<float>(Channels[3]));
		return true;
	}

	/** One material instance for a Blender material slot. */
	bool BuildInstance(const FJsonObject& Definition, const FString& Destination, const TMap<FString, UMaterial*>& Masters)
	{
		const FString Slot = Definition.GetStringField(TEXT("slot"));
		const FString MasterName = Definition.GetStringField(TEXT("master"));
		const FString Name = Physica::Materials::InstanceNameForSlot(Slot);
		UMaterial* const* Master = Masters.Find(MasterName);
		if (Name.IsEmpty() || !Master || !*Master)
		{
			UE_LOG(LogPhysica, Error, TEXT("Material slot '%s': needs an M_ name and a known master (got '%s')."), *Slot, *MasterName);
			return false;
		}
		UPackage* Package = Physica::EditorAssets::CreateCleanPackage(Destination / Name);
		if (!Package)
		{
			return false;
		}
		UMaterialInstanceConstantFactoryNew* Factory = NewObject<UMaterialInstanceConstantFactoryNew>();
		Factory->InitialParent = *Master;
		UMaterialInstanceConstant* Instance = Cast<UMaterialInstanceConstant>(
			Factory->FactoryCreateNew(UMaterialInstanceConstant::StaticClass(), Package, *Name, RF_Public | RF_Standalone, nullptr, GWarn));
		if (!Instance)
		{
			return false;
		}

		// The parent's own parameter names: the engine's setters accept any name (and report false
		// even on success), so a misspelt parameter would otherwise be silently ignored.
		auto ParameterNames = [Parent = *Master](EMaterialParameterType Type)
		{
			TArray<FMaterialParameterInfo> Infos;
			TArray<FGuid> Ids;
			Parent->GetAllParameterInfoOfType(Type, Infos, Ids);
			TSet<FName> Names;
			for (const FMaterialParameterInfo& Info : Infos)
			{
				Names.Add(Info.Name);
			}
			return Names;
		};
		const TSet<FName> VectorNames = ParameterNames(EMaterialParameterType::Vector);
		const TSet<FName> ScalarNames = ParameterNames(EMaterialParameterType::Scalar);

		bool bOk = true;
		const TSharedPtr<FJsonObject>* Vectors = nullptr;
		if (Definition.TryGetObjectField(TEXT("vectors"), Vectors))
		{
			for (const TPair<FString, TSharedPtr<FJsonValue>>& Entry : (*Vectors)->Values)
			{
				FLinearColor Color;
				if (!VectorNames.Contains(FName(*Entry.Key)) || !ReadColor(Entry.Value, Color))
				{
					UE_LOG(LogPhysica, Error, TEXT("%s: vector parameter '%s' is unknown to %s or not 3-4 non-negative numbers."), *Name, *Entry.Key, *MasterName);
					bOk = false;
					continue;
				}
				UMaterialEditingLibrary::SetMaterialInstanceVectorParameterValue(Instance, *Entry.Key, Color);
			}
		}
		const TSharedPtr<FJsonObject>* Scalars = nullptr;
		if (Definition.TryGetObjectField(TEXT("scalars"), Scalars))
		{
			for (const TPair<FString, TSharedPtr<FJsonValue>>& Entry : (*Scalars)->Values)
			{
				double Value = 0.0;
				if (ScalarNames.Contains(FName(*Entry.Key)) && Entry.Value->TryGetNumber(Value) && FMath::IsFinite(Value))
				{
					UMaterialEditingLibrary::SetMaterialInstanceScalarParameterValue(Instance, *Entry.Key, static_cast<float>(Value));
				}
				else
				{
					UE_LOG(LogPhysica, Error, TEXT("%s: scalar parameter '%s' is unknown to %s or not a number."), *Name, *Entry.Key, *MasterName);
					bOk = false;
				}
			}
		}
		UMaterialEditingLibrary::UpdateMaterialInstance(Instance);
		return Physica::EditorAssets::SavePackage(Instance) && bOk;
	}
}

UPhysicaBuildMaterialsCommandlet::UPhysicaBuildMaterialsCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

int32 UPhysicaBuildMaterialsCommandlet::Main(const FString& Params)
{
	FString DefinitionsPath;
	if (!FParse::Value(*Params, TEXT("definitions="), DefinitionsPath))
	{
		UE_LOG(LogPhysica, Error, TEXT("Usage: -run=PhysicaBuildMaterials -definitions=<path to unreal_materials.json>"));
		return 1;
	}
	FString Json;
	TSharedPtr<FJsonObject> Root;
	if (!FFileHelper::LoadFileToString(Json, *DefinitionsPath)
		|| !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root.IsValid())
	{
		UE_LOG(LogPhysica, Error, TEXT("Cannot read material definitions %s"), *DefinitionsPath);
		return 1;
	}
	FString Destination;
	const TArray<TSharedPtr<FJsonValue>>* Instances = nullptr;
	if (!Root->TryGetStringField(TEXT("destination"), Destination) || !Destination.StartsWith(TEXT("/Game/Art/"))
		|| !Root->TryGetArrayField(TEXT("instances"), Instances))
	{
		UE_LOG(LogPhysica, Error, TEXT("%s needs a destination under /Game/Art/ and an instances array."), *DefinitionsPath);
		return 1;
	}

	TMap<FString, UMaterial*> Masters;
	Masters.Add(TEXT("Surface"), BuildSurface());
	Masters.Add(TEXT("Glass"), BuildGlass());
	Masters.Add(TEXT("Indicator"), BuildIndicator());
	int32 Failures = 0;
	for (const TPair<FString, UMaterial*>& Master : Masters)
	{
		Failures += CompileAndSave(Master.Value) ? 0 : 1;
	}

	for (const TSharedPtr<FJsonValue>& Value : *Instances)
	{
		const TSharedPtr<FJsonObject>* Definition = nullptr;
		if (!Value->TryGetObject(Definition) || !BuildInstance(**Definition, Destination, Masters))
		{
			++Failures;
		}
	}
	FAssetCompilingManager::Get().FinishAllCompilation();
	UE_LOG(LogPhysica, Display, TEXT("PhysicaBuildMaterials: %d masters, %d instances, %d failure(s)."), Masters.Num(), Instances->Num(), Failures);
	return Failures == 0 ? 0 : 1;
}
