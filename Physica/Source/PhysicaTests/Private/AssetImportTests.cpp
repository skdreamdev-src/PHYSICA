#include "PhysicaTestUtils.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/BodySetup.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

// Checks an imported scripted asset against the report its Blender script wrote, so a
// change on either side (model script, export settings, import settings) is caught.
// Editor-only: it reads the Blender report from Art/Source, which is not packaged.
// What it cannot check is how the asset looks; that needs a GPU workstation (D-006).

namespace
{
	TSharedPtr<FJsonObject> LoadBlenderReport(FAutomationTestBase& Test, const TCHAR* AssetFolder)
	{
		const FString Path = FPaths::ConvertRelativePathToFull(
			FPaths::Combine(FPaths::ProjectDir(), TEXT(".."), TEXT("Art"), TEXT("Source"), AssetFolder, TEXT("validation.json")));
		FString Json;
		if (!FFileHelper::LoadFileToString(Json, *Path))
		{
			Test.AddError(FString::Printf(TEXT("Blender report not found: %s"), *Path));
			return nullptr;
		}
		TSharedPtr<FJsonObject> Root;
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root.IsValid())
		{
			Test.AddError(FString::Printf(TEXT("Blender report is not valid JSON: %s"), *Path));
			return nullptr;
		}
		return Root;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaRel001ImportTest, "Physica.Assets.REL001.ImportMatchesBlenderReport",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPhysicaRel001ImportTest::RunTest(const FString& Parameters)
{
	const TSharedPtr<FJsonObject> Report = LoadBlenderReport(*this, TEXT("PH-REL-001_MassEnergyObservatory"));
	const TSharedPtr<FJsonObject>* Totals = nullptr;
	if (!Report.IsValid() || !Report->TryGetObjectField(TEXT("totals"), Totals))
	{
		AddError(TEXT("Blender report has no totals"));
		return false;
	}

	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr,
		TEXT("/Game/Art/Exhibits/REL001/SM_REL001_MassEnergyObservatory.SM_REL001_MassEnergyObservatory"));
	if (!TestNotNull(TEXT("imported mesh exists (run scripts/Import-ArtAsset.ps1)"), Mesh))
	{
		return false;
	}

	// Scale and orientation: Blender metres become Unreal centimetres, Z stays up.
	const TArray<TSharedPtr<FJsonValue>>& BoundsM = (*Totals)->GetArrayField(TEXT("bounds_m"));
	const FBox Box = Mesh->GetBoundingBox();
	const FVector SizeCm = Box.GetSize();
	if (TestEqual(TEXT("bounds have three axes"), BoundsM.Num(), 3))
	{
		const FVector ExpectedCm(BoundsM[0]->AsNumber() * 100.0, BoundsM[1]->AsNumber() * 100.0, BoundsM[2]->AsNumber() * 100.0);
		// The report rounds to millimetres.
		TestTrue(FString::Printf(TEXT("size %s cm matches Blender %s cm"), *SizeCm.ToString(), *ExpectedCm.ToString()),
			SizeCm.Equals(ExpectedCm, 0.11));
	}
	TestTrue(FString::Printf(TEXT("pivot on the floor (min Z %.3f cm)"), Box.Min.Z), FMath::Abs(Box.Min.Z) < 0.5);
	TestTrue(TEXT("pivot centred on the instrument axis (X)"), FMath::Abs(Box.GetCenter().X) < 1.0);

	// Geometry: every render triangle arrived, no collision proxy was rendered.
	const int32 ExpectedTriangles = static_cast<int32>((*Totals)->GetNumberField(TEXT("render_tris")));
	const int32 Triangles = Mesh->GetNumTriangles(0);
	TestEqual(TEXT("LOD0 triangles match Blender render triangles"), Triangles, ExpectedTriangles);
	TestEqual(TEXT("single LOD until the headset budget is set (D-007)"), Mesh->GetNumLODs(), 1);

	// Materials: one slot per Blender material, same names, all assigned.
	TArray<FString> ExpectedMaterials;
	for (const TSharedPtr<FJsonValue>& Value : (*Totals)->GetArrayField(TEXT("materials")))
	{
		ExpectedMaterials.Add(Value->AsString());
	}
	const TArray<FStaticMaterial>& Slots = Mesh->GetStaticMaterials();
	TestEqual(TEXT("material slot count"), Slots.Num(), ExpectedMaterials.Num());
	for (const FStaticMaterial& Slot : Slots)
	{
		const FString Name = Slot.MaterialSlotName.ToString();
		TestTrue(FString::Printf(TEXT("slot %s is a Blender material"), *Name), ExpectedMaterials.Contains(Name));
		TestTrue(FString::Printf(TEXT("slot %s has its imported material"), *Name),
			Slot.MaterialInterface != nullptr && Slot.MaterialInterface->GetName() == Name);
	}

	// Collision: the hand-made UCX proxies, one convex hull each, no auto-generated hulls.
	const int32 ExpectedProxies = static_cast<int32>((*Totals)->GetNumberField(TEXT("collision_proxies")));
	UBodySetup* Body = Mesh->GetBodySetup();
	if (TestNotNull(TEXT("collision body"), Body))
	{
		TestEqual(TEXT("one convex per UCX proxy"), Body->AggGeom.ConvexElems.Num(), ExpectedProxies);
		TestEqual(TEXT("no boxes"), Body->AggGeom.BoxElems.Num(), 0);
		TestEqual(TEXT("no spheres"), Body->AggGeom.SphereElems.Num(), 0);
		TestTrue(TEXT("simple collision is used for queries"), Body->CollisionTraceFlag != CTF_UseComplexAsSimple);
	}

	// Lighting and rendering settings agreed for now. The project uses dynamic lighting only
	// (r.AllowStaticLighting=False), so lightmap UVs are needed only if that changes.
	TestTrue(TEXT("texture UVs present"), Mesh->GetNumUVChannels(0) >= 1);
	static const TConsoleVariableData<int32>* AllowStaticLighting =
		IConsoleManager::Get().FindTConsoleVariableDataInt(TEXT("r.AllowStaticLighting"));
	if (AllowStaticLighting && AllowStaticLighting->GetValueOnAnyThread() != 0)
	{
		TestTrue(TEXT("static lighting is on, so a lightmap UV channel is required"), Mesh->GetNumUVChannels(0) >= 2);
	}
#if WITH_EDITORONLY_DATA
	TestFalse(TEXT("Nanite off until tested on target hardware (CLAUDE.md 1.1)"), Mesh->IsNaniteEnabled());
#endif
	return true;
}
