#include "PhysicaBuildSliceMapCommandlet.h"
#include "PhysicaEditorAssets.h"
#include "PhysicaLog.h"
#include "PhysicaMassEnergyExhibit.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Components/LightComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Components/SkyLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Factories/MaterialInstanceConstantFactoryNew.h"
#include "FileHelpers.h"
#include "GameFramework/PlayerStart.h"
#include "MaterialEditingLibrary.h"
#include "Materials/MaterialInstanceConstant.h"

namespace
{
	const TCHAR* const TemplateMap = TEXT("/Engine/Maps/Templates/Template_Default");
	// Visitors approach from +Y; the console screen is at y = 265 cm. The start is 1.55 m in front of it.
	const FVector PlayerStartOffset(0.0, 420.0, 92.0);

	// Review lighting for World 06, "a deep blue observatory" (docs/worlds/WORLD_06_RELATIVITY.md):
	// the Blender preview's deep blue world colour as the backdrop, a dark blue floor, and the
	// template's sun as the key light from the preview's key direction (front right, above).
	// Not final lighting: the atrium and its lighting are P2-001 (needs D-006).
	const FLinearColor BackdropColor(0.012f, 0.018f, 0.04f);
	const FLinearColor FloorColor(0.018f, 0.024f, 0.045f);
	const FVector KeyLightFrom(450.0, 500.0, 600.0);
	// A known key-light illuminance, so the fixed exposure and the emissive strengths in
	// unreal_materials.json keep their meaning whatever the template's sun is set to.
	constexpr float KeyLightLux = 10.f;
	const TCHAR* const FloorMaterialPath = TEXT("/Game/Maps/Materials/MI_SliceGallery_Floor");

	UMaterialInterface* BuildFloorMaterial()
	{
		UMaterialInterface* Parent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_Physica_Surface.M_Physica_Surface"));
		UPackage* Package = Parent ? Physica::EditorAssets::CreateCleanPackage(FloorMaterialPath) : nullptr;
		if (!Package)
		{
			UE_LOG(LogPhysica, Error, TEXT("Cannot build the gallery floor material (run scripts/Build-ArtMaterials.ps1 first)."));
			return nullptr;
		}
		UMaterialInstanceConstantFactoryNew* Factory = NewObject<UMaterialInstanceConstantFactoryNew>();
		Factory->InitialParent = Parent;
		UMaterialInstanceConstant* Floor = Cast<UMaterialInstanceConstant>(Factory->FactoryCreateNew(
			UMaterialInstanceConstant::StaticClass(), Package, TEXT("MI_SliceGallery_Floor"), RF_Public | RF_Standalone, nullptr, GWarn));
		if (!Floor)
		{
			return nullptr;
		}
		UMaterialEditingLibrary::SetMaterialInstanceVectorParameterValue(Floor, TEXT("BaseColor"), FloorColor);
		UMaterialEditingLibrary::SetMaterialInstanceScalarParameterValue(Floor, TEXT("Roughness"), 0.45f);
		UMaterialEditingLibrary::UpdateMaterialInstance(Floor);
		return Physica::EditorAssets::SavePackage(Floor) ? Floor : nullptr;
	}

	/** Turns the template's outdoor daylight into the review gallery. Returns false if a piece is missing. */
	bool MakeGallery(UWorld* World, AStaticMeshActor* FloorActor)
	{
		bool bOk = true;
		// The outdoor sky: atmosphere, clouds, and any sky-dome mesh. Without the atmosphere a dome
		// no longer covers the view, and the renderer then writes a warning into the sky
		// ("YOUR SCENE CONTAINS A SKYDOME MESH..."), which showed in the review images (VIS-021).
		TArray<AActor*> Outdoor;
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			const FString ClassName = It->GetClass()->GetName();
			bool bSkyDome = false;
			if (const AStaticMeshActor* MeshActor = Cast<AStaticMeshActor>(*It))
			{
				const UStaticMesh* Mesh = MeshActor->GetStaticMeshComponent()->GetStaticMesh();
				bSkyDome = Mesh && Mesh->GetName().Contains(TEXT("Sky"));
			}
			if (ClassName == TEXT("SkyAtmosphere") || ClassName == TEXT("VolumetricCloud") || bSkyDome)
			{
				Outdoor.Add(*It);
			}
		}
		for (AActor* Actor : Outdoor)
		{
			UE_LOG(LogPhysica, Display, TEXT("Gallery: removing %s (%s)."), *Actor->GetActorLabel(), *Actor->GetClass()->GetName());
			World->EditorDestroyActor(Actor, true);
		}
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			UE_LOG(LogPhysica, Display, TEXT("Gallery: keeping %s (%s)."), *It->GetActorLabel(), *It->GetClass()->GetName());
		}

		// The key light first: set the property itself, because SetIntensity() is ignored for a
		// light that is not movable, and the exposure below must match the stored value.
		bool bKey = false;
		float TemplateLux = 0.f;
		float StoredLux = KeyLightLux;
		for (TActorIterator<ADirectionalLight> It(World); It; ++It)
		{
			It->SetActorRotation((-KeyLightFrom).Rotation());
			ULightComponent* Light = It->GetLightComponent();
			TemplateLux = Light->Intensity;
			Light->Modify();
			Light->Intensity = KeyLightLux;
			Light->MarkRenderStateDirty();
			StoredLux = Light->Intensity;
			bKey = true;
		}

		// Fixed exposure: auto exposure brightened the dark gallery until it read as a pale lavender
		// room (visual review, VIS-014). The sunlit ceramic deck (albedo 0.82) is set just below
		// white: scene value = luminance / (1.2 x 2^EV100), aimed at 1.5.
		const double Elevation = FMath::Asin(KeyLightFrom.Z / KeyLightFrom.Size());
		const double DeckLuminance = StoredLux * 0.82 * FMath::Sin(Elevation) / UE_DOUBLE_PI;
		const float Ev100 = static_cast<float>(FMath::Log2(DeckLuminance / (1.2 * 1.5)));
		const float LuminancePerSceneUnit = 1.2f * FMath::Pow(2.f, Ev100);
		UE_LOG(LogPhysica, Display, TEXT("Gallery: template key light %.1f lux, now %.1f lux."), TemplateLux, StoredLux);

		// The sky light captures the gallery once instead of in real time: real-time capture needs a
		// sky atmosphere or sky mesh, and without one the engine warns on screen (VIS-023).
		for (TActorIterator<ASkyLight> It(World); It; ++It)
		{
			USkyLightComponent* Sky = It->GetLightComponent();
			Sky->Modify();
			Sky->bRealTimeCapture = false;
			Sky->MarkRenderStateDirty();
		}

		bool bFog = false;
		for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
		{
			// The backdrop shows on screen at the Blender preview's world colour.
			UExponentialHeightFogComponent* Fog = It->GetComponent();
			Fog->SetFogInscatteringColor(BackdropColor * LuminancePerSceneUnit);
			Fog->SetDirectionalInscatteringColor(FLinearColor::Black);
			Fog->SetFogDensity(0.05f);
			Fog->SetStartDistance(1500.f);
			Fog->SetFogMaxOpacity(1.f);
			bFog = true;
		}
		APostProcessVolume* Exposure = World->SpawnActor<APostProcessVolume>();
		if (Exposure)
		{
			Exposure->bUnbound = true;
			FPostProcessSettings& Settings = Exposure->Settings;
			// The project keeps the engine default r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange=0,
			// in which min and max brightness are white-point luminances, not EV100 (a first try with
			// EV100 values rendered pure white).
			static const TConsoleVariableData<int32>* Extended =
				IConsoleManager::Get().FindTConsoleVariableDataInt(TEXT("r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange"));
			const float WhitePoint = Extended && Extended->GetValueOnGameThread() == 1 ? Ev100 : LuminancePerSceneUnit;
			Settings.bOverride_AutoExposureMinBrightness = true;
			Settings.AutoExposureMinBrightness = WhitePoint;
			Settings.bOverride_AutoExposureMaxBrightness = true;
			Settings.AutoExposureMaxBrightness = WhitePoint;
			Settings.bOverride_AutoExposureBias = true;
			Settings.AutoExposureBias = 0.f;
			Exposure->SetActorLabel(TEXT("ReviewExposure"));
		}
		UMaterialInterface* FloorMaterial = BuildFloorMaterial();
		if (FloorActor && FloorMaterial)
		{
			FloorActor->GetStaticMeshComponent()->SetMaterial(0, FloorMaterial);
		}
		if (!bFog || !bKey || !FloorActor || !FloorMaterial || !Exposure)
		{
			UE_LOG(LogPhysica, Error, TEXT("Gallery setup incomplete (fog %d, key light %d, floor %d, floor material %d, exposure %d)."),
				bFog, bKey, FloorActor != nullptr, FloorMaterial != nullptr, Exposure != nullptr);
			bOk = false;
		}
		UE_LOG(LogPhysica, Display, TEXT("Gallery: removed %d outdoor actor(s); deep blue backdrop, dark floor, key light %.0f lux from %s, fixed exposure EV100 %.2f."),
			Outdoor.Num(), KeyLightLux, *KeyLightFrom.ToString(), Ev100);
		return bOk;
	}
}

UPhysicaBuildSliceMapCommandlet::UPhysicaBuildSliceMapCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

int32 UPhysicaBuildSliceMapCommandlet::Main(const FString& Params)
{
	UWorld* World = UEditorLoadingAndSavingUtils::NewMapFromTemplate(TemplateMap, false);
	if (!World)
	{
		UE_LOG(LogPhysica, Error, TEXT("Cannot create a map from %s."), TemplateMap);
		return 1;
	}

	// Stand the exhibit on the template's floor: the top of the large mesh under the origin.
	double FloorZ = 0.0;
	AStaticMeshActor* Floor = nullptr;
	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
		const FBox Bounds = It->GetComponentsBoundingBox();
		if (Bounds.IsValid && Bounds.GetSize().X > 1000.0 && Bounds.GetSize().Y > 1000.0
			&& Bounds.Min.X < 0.0 && Bounds.Max.X > 0.0 && Bounds.Min.Y < 0.0 && Bounds.Max.Y > 0.0
			&& (!Floor || Bounds.Max.Z > FloorZ))
		{
			FloorZ = Bounds.Max.Z;
			Floor = *It;
		}
	}
	if (!Floor)
	{
		UE_LOG(LogPhysica, Warning, TEXT("%s has no floor under the origin; placing the exhibit at z = 0."), TemplateMap);
	}
	if (!MakeGallery(World, Floor))
	{
		return 1;
	}

	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	APhysicaMassEnergyExhibit* Exhibit = World->SpawnActor<APhysicaMassEnergyExhibit>(FVector(0.0, 0.0, FloorZ), FRotator::ZeroRotator, Spawn);
	if (!Exhibit)
	{
		UE_LOG(LogPhysica, Error, TEXT("Cannot place the Mass-Energy Observatory."));
		return 1;
	}
	Exhibit->SetActorLabel(TEXT("REL001_MassEnergyObservatory"));

	APlayerStart* Start = nullptr;
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		Start = *It;
		break;
	}
	if (!Start)
	{
		Start = World->SpawnActor<APlayerStart>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
	}
	if (!Start)
	{
		UE_LOG(LogPhysica, Error, TEXT("Cannot place the player start."));
		return 1;
	}
	// Facing the exhibit (-Y).
	Start->SetActorLocationAndRotation(FVector(0.0, 0.0, FloorZ) + PlayerStartOffset, FRotator(0.0, -90.0, 0.0));

	if (!UEditorLoadingAndSavingUtils::SaveMap(World, MapPath))
	{
		UE_LOG(LogPhysica, Error, TEXT("Saving %s failed."), MapPath);
		return 1;
	}
	UE_LOG(LogPhysica, Display, TEXT("PhysicaBuildSliceMap: saved %s (floor at %.1f cm, exhibit at the origin, player start %s)."),
		MapPath, FloorZ, *Start->GetActorLocation().ToString());
	return 0;
}
