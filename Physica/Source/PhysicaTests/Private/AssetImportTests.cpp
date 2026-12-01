#include "PhysicaTestUtils.h"

// Editor-only: it reads the Blender report from Art/Source (not packaged) and uses
// editor-only mesh data.
#if WITH_EDITOR
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/BodySetup.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

// Checks imported scripted assets against the report their Blender script wrote, so a
// change on either side (model script, export settings, import settings) is caught.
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

	/** Blender metres (JSON array of three numbers) to Unreal centimetres. */
	FVector MetresToCm(const FJsonObject& Object, const TCHAR* Field)
	{
		const TArray<TSharedPtr<FJsonValue>>& Values = Object.GetArrayField(Field);
		return Values.Num() == 3
			? FVector(Values[0]->AsNumber(), Values[1]->AsNumber(), Values[2]->AsNumber()) * 100.0
			: FVector(NAN);
	}

	/** One exported mesh against its section of the Blender report. */
	void CheckImportedMesh(FAutomationTestBase& Test, const FString& Folder, const FString& Name, const FJsonObject& Expected)
	{
		const FString ObjectPath = FString::Printf(TEXT("%s/%s.%s"), *Folder, *Name, *Name);
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *ObjectPath);
		if (!Test.TestNotNull(FString::Printf(TEXT("%s imported (run scripts/Import-ArtAsset.ps1)"), *Name), Mesh))
		{
			return;
		}

		// Scale, orientation and pivot. The report rounds to millimetres.
		const FBox Box = Mesh->GetBoundingBox();
		const FVector SizeCm = MetresToCm(Expected, TEXT("bounds_m"));
		// Blender is right-handed and Unreal left-handed: the importer mirrors Y, so Unreal's
		// minimum Y is minus Blender's maximum Y.
		const FVector BlenderMinCm = MetresToCm(Expected, TEXT("bounds_min_m"));
		const FVector MinCm(BlenderMinCm.X, -(BlenderMinCm.Y + SizeCm.Y), BlenderMinCm.Z);
		Test.TestTrue(FString::Printf(TEXT("%s size %s cm matches Blender %s cm"), *Name, *Box.GetSize().ToString(), *SizeCm.ToString()),
			Box.GetSize().Equals(SizeCm, 0.11));
		Test.TestTrue(FString::Printf(TEXT("%s pivot: bounds minimum %s cm matches Blender %s cm"), *Name, *Box.Min.ToString(), *MinCm.ToString()),
			Box.Min.Equals(MinCm, 0.11));

		// Geometry: every render triangle arrived and no collision proxy was rendered.
		Test.TestEqual(FString::Printf(TEXT("%s LOD0 triangles"), *Name), Mesh->GetNumTriangles(0),
			static_cast<int32>(Expected.GetNumberField(TEXT("render_tris"))));
		Test.TestEqual(FString::Printf(TEXT("%s has one LOD until the headset budget is set (D-007)"), *Name), Mesh->GetNumLODs(), 1);
		Test.TestTrue(FString::Printf(TEXT("%s has texture UVs"), *Name), Mesh->GetNumUVChannels(0) >= 1);

		// Materials: one slot per Blender material used by this mesh, same names, all assigned.
		TArray<FString> ExpectedMaterials;
		for (const TSharedPtr<FJsonValue>& Value : Expected.GetArrayField(TEXT("materials")))
		{
			ExpectedMaterials.Add(Value->AsString());
		}
		const TArray<FStaticMaterial>& Slots = Mesh->GetStaticMaterials();
		Test.TestEqual(FString::Printf(TEXT("%s material slot count"), *Name), Slots.Num(), ExpectedMaterials.Num());
		for (const FStaticMaterial& Slot : Slots)
		{
			const FString SlotName = Slot.MaterialSlotName.ToString();
			Test.TestTrue(FString::Printf(TEXT("%s slot %s is a Blender material"), *Name, *SlotName), ExpectedMaterials.Contains(SlotName));
			Test.TestTrue(FString::Printf(TEXT("%s slot %s has its imported material"), *Name, *SlotName),
				Slot.MaterialInterface != nullptr && Slot.MaterialInterface->GetName() == SlotName);
		}

		// Collision: the hand-made UCX proxies, one convex hull each, nothing auto-generated.
		const int32 ExpectedProxies = static_cast<int32>(Expected.GetNumberField(TEXT("collision_proxies")));
		const UBodySetup* Body = Mesh->GetBodySetup();
		const int32 Convexes = Body ? Body->AggGeom.ConvexElems.Num() : 0;
		const int32 OtherShapes = Body ? Body->AggGeom.BoxElems.Num() + Body->AggGeom.SphereElems.Num() + Body->AggGeom.SphylElems.Num() : 0;
		Test.TestEqual(FString::Printf(TEXT("%s convex hulls (one per UCX proxy)"), *Name), Convexes, ExpectedProxies);
		Test.TestEqual(FString::Printf(TEXT("%s has no auto-generated shapes"), *Name), OtherShapes, 0);
		if (Body)
		{
			Test.TestTrue(FString::Printf(TEXT("%s uses simple collision for queries"), *Name), Body->CollisionTraceFlag != CTF_UseComplexAsSimple);
		}

		// The project uses dynamic lighting only (r.AllowStaticLighting=False); lightmap UVs are
		// required only if that changes.
		static const TConsoleVariableData<int32>* AllowStaticLighting =
			IConsoleManager::Get().FindTConsoleVariableDataInt(TEXT("r.AllowStaticLighting"));
		if (AllowStaticLighting && AllowStaticLighting->GetValueOnAnyThread() != 0)
		{
			Test.TestTrue(FString::Printf(TEXT("%s: static lighting is on, so a lightmap UV channel is required"), *Name), Mesh->GetNumUVChannels(0) >= 2);
		}
#if WITH_EDITORONLY_DATA
		Test.TestFalse(FString::Printf(TEXT("%s: Nanite off until tested on target hardware (CLAUDE.md 1.1)"), *Name), Mesh->IsNaniteEnabled());
#endif
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaRel001ImportTest, "Physica.Assets.REL001.ImportMatchesBlenderReport",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPhysicaRel001ImportTest::RunTest(const FString& Parameters)
{
	const FString Folder = TEXT("/Game/Art/Exhibits/REL001");
	const TSharedPtr<FJsonObject> Report = LoadBlenderReport(*this, TEXT("PH-REL-001_MassEnergyObservatory"));
	const TSharedPtr<FJsonObject>* Exports = nullptr;
	const TSharedPtr<FJsonObject>* Sockets = nullptr;
	if (!Report.IsValid() || !Report->TryGetObjectField(TEXT("exports"), Exports) || !Report->TryGetObjectField(TEXT("sockets"), Sockets))
	{
		AddError(TEXT("Blender report has no exports or sockets"));
		return false;
	}

	// The base, carousel, beam, pan (both pans), arc segment (24), dial (4) and button (2).
	TestEqual(TEXT("seven exported meshes"), (*Exports)->Values.Num(), 7);
	int32 TotalTriangles = 0;
	for (const TPair<FString, TSharedPtr<FJsonValue>>& Export : (*Exports)->Values)
	{
		CheckImportedMesh(*this, Folder, Export.Key, *Export.Value->AsObject());
		// A mesh placed more than once (the two pans share one) counts once per placement.
		int32 Instances = 1;
		Export.Value->AsObject()->TryGetNumberField(TEXT("instances"), Instances);
		TotalTriangles += Instances * static_cast<int32>(Export.Value->AsObject()->GetNumberField(TEXT("render_tris")));
	}
	const TSharedPtr<FJsonObject>* Totals = nullptr;
	if (Report->TryGetObjectField(TEXT("totals"), Totals))
	{
		TestEqual(TEXT("the exports together hold every render triangle"), TotalTriangles,
			static_cast<int32>((*Totals)->GetNumberField(TEXT("render_tris"))));
	}

	// The moving parts attach to sockets on the base, placed at their Blender pivots.
	const UStaticMesh* Base = LoadObject<UStaticMesh>(nullptr, *(Folder + TEXT("/SM_REL001_MassEnergyObservatory.SM_REL001_MassEnergyObservatory")));
	if (TestNotNull(TEXT("base mesh"), Base))
	{
		TestEqual(TEXT("socket count"), Base->Sockets.Num(), (*Sockets)->Values.Num());
		for (const TPair<FString, TSharedPtr<FJsonValue>>& Expected : (*Sockets)->Values)
		{
			const UStaticMeshSocket* Socket = Base->FindSocket(*Expected.Key);
			if (!TestNotNull(FString::Printf(TEXT("socket %s"), *Expected.Key), Socket))
			{
				continue;
			}
			// Blender +Y is Unreal -Y (the same mirror as the bounds check above). The report rounds
			// to 0.1 mm, hence the 0.05 cm tolerance.
			const TArray<TSharedPtr<FJsonValue>>& LocationM = Expected.Value->AsArray();
			const FVector ExpectedCm = LocationM.Num() == 3
				? FVector(LocationM[0]->AsNumber(), -LocationM[1]->AsNumber(), LocationM[2]->AsNumber()) * 100.0
				: FVector(NAN);
			TestTrue(FString::Printf(TEXT("socket %s at %s cm, Blender pivot mirrored %s cm"), *Expected.Key, *Socket->RelativeLocation.ToString(), *ExpectedCm.ToString()),
				Socket->RelativeLocation.Equals(ExpectedCm, 0.05));
			// Socket rotation is not checked: the Blender pivots are unrotated, but the legacy FBX
			// importer gives every socket a 180-degree flip (P=0 Y=180 R=180), whatever the export
			// axes. APhysicaMassEnergyExhibit therefore uses socket positions only.
		}
	}
	return true;
}

#endif // WITH_EDITOR
