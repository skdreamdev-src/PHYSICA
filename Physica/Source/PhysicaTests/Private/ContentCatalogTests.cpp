#include "PhysicaTestUtils.h"
#include "PhysicaContentCatalog.h"
#include "PhysicaContentSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

// The content catalog is the single place the running game gets experiments and lessons
// from. These tests load the real project data.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaCatalogLoadsProjectTest, "Physica.Education.Catalog.LoadsProjectContent", PHYSICA_TEST_FLAGS)
bool FPhysicaCatalogLoadsProjectTest::RunTest(const FString& Parameters)
{
	FPhysicaContentCatalog Catalog;
	FPhysicaContentCatalog::FLoadOptions Options;
	Options.bApplyReleaseGate = false;
	const bool bClean = Catalog.Load(Options);

	TestTrue(TEXT("project data has no validation errors"), bClean);
	if (Catalog.GetReport().HasErrors())
	{
		AddError(Catalog.GetReport().ToString());
	}
	TestTrue(TEXT("loaded"), Catalog.IsLoaded());
	TestEqual(TEXT("eight worlds"), Catalog.GetWorlds().Num(), 8);
	TestTrue(TEXT("at least nine experiments"), Catalog.GetExperiments().Num() >= 9);
	TestTrue(TEXT("at least one lesson"), Catalog.GetLessons().Num() >= 1);
	TestTrue(TEXT("glossary loaded"), Catalog.GetGlossary().Terms.Num() > 0);
	TestEqual(TEXT("every experiment passes its own reference tests"), Catalog.GetSelfTestFailures().Num(), 0);
	TestFalse(TEXT("gate not applied when turned off"), Catalog.WasReleaseGateApplied());

	TestNotNull(TEXT("flagship experiment present"), Catalog.FindExperiment(TEXT("REL-001")));
	TestNotNull(TEXT("flagship lesson present"), Catalog.FindLesson(TEXT("LES-REL-001")));
	TestNotNull(TEXT("relativity world present"), Catalog.FindWorld(TEXT("W06_RELATIVITY")));
	TestNull(TEXT("unknown experiment"), Catalog.FindExperiment(TEXT("NOPE-999")));

	const TArray<const FPhysicaExperimentDefinition*> Relativity = Catalog.GetExperimentsInWorld(TEXT("W06_RELATIVITY"));
	TestTrue(TEXT("relativity world lists REL-001"), Relativity.ContainsByPredicate([](const FPhysicaExperimentDefinition* E) { return E->Id == TEXT("REL-001"); }));
	TestTrue(TEXT("relativity world lists REL-002"), Relativity.ContainsByPredicate([](const FPhysicaExperimentDefinition* E) { return E->Id == TEXT("REL-002"); }));
	TestTrue(TEXT("no experiment from another world"), Relativity.FindByPredicate([](const FPhysicaExperimentDefinition* E) { return E->WorldId != TEXT("W06_RELATIVITY"); }) == nullptr);

	const TArray<const FPhysicaLessonDefinition*> FlagshipLessons = Catalog.GetLessonsForExperiment(TEXT("REL-001"));
	TestTrue(TEXT("flagship lesson linked to its experiment"), FlagshipLessons.ContainsByPredicate([](const FPhysicaLessonDefinition* L) { return L->Id == TEXT("LES-REL-001"); }));

	// Every world in the registry has at least one experiment (one signature experiment each, D-016).
	for (const FPhysicaWorldInfo& World : Catalog.GetWorlds())
	{
		TestTrue(FString::Printf(TEXT("world %s has an experiment"), *World.Id), Catalog.GetExperimentsInWorld(World.Id).Num() > 0);
	}

	// Reloading gives the same content rather than duplicating it.
	const int32 ExperimentCount = Catalog.GetExperiments().Num();
	Catalog.Load(Options);
	TestEqual(TEXT("reload does not duplicate"), Catalog.GetExperiments().Num(), ExperimentCount);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaCatalogShippingViewTest, "Physica.Education.Catalog.ShippingViewWithholdsUnreviewed", PHYSICA_TEST_FLAGS)
bool FPhysicaCatalogShippingViewTest::RunTest(const FString& Parameters)
{
	FPhysicaContentCatalog Full;
	FPhysicaContentCatalog::FLoadOptions FullOptions;
	FullOptions.bApplyReleaseGate = false;
	Full.Load(FullOptions);

	FPhysicaContentCatalog Shipping;
	FPhysicaContentCatalog::FLoadOptions ShippingOptions;
	ShippingOptions.bApplyReleaseGate = true;
	Shipping.Load(ShippingOptions);

	TestTrue(TEXT("gate applied"), Shipping.WasReleaseGateApplied());
	TestEqual(TEXT("worlds are not content and stay listed"), Shipping.GetWorlds().Num(), Full.GetWorlds().Num());

	// Whatever is approved stays; everything else is withheld and reported.
	int32 Approved = 0;
	for (const FPhysicaExperimentDefinition& Experiment : Full.GetExperiments())
	{
		const bool bApproved = Experiment.ReviewStatus == EPhysicaReviewStatus::Approved;
		Approved += bApproved ? 1 : 0;
		TestEqual(FString::Printf(TEXT("%s visible only if approved"), *Experiment.Id), Shipping.FindExperiment(Experiment.Id) != nullptr, bApproved);
	}
	TestEqual(TEXT("shipping experiments are exactly the approved ones"), Shipping.GetExperiments().Num(), Approved);
	TestEqual(TEXT("withheld count reported"), Shipping.GetReleaseGateResult().RemovedExperimentIds.Num(), Full.GetExperiments().Num() - Approved);

	for (const FPhysicaLessonDefinition& Lesson : Shipping.GetLessons())
	{
		TestTrue(FString::Printf(TEXT("%s is approved"), *Lesson.Id), Lesson.ReviewStatus == EPhysicaReviewStatus::Approved);
		TestNotNull(FString::Printf(TEXT("%s experiment ships too"), *Lesson.Id), Shipping.FindExperiment(Lesson.ExperimentId));
	}

	// Today nothing has passed science review, so nothing would ship. When the first item is
	// approved this check starts failing on purpose: update BUILD_STATUS and this count together.
	TestEqual(TEXT("no content is approved yet"), Approved, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaContentSubsystemTest, "Physica.Education.Catalog.SubsystemLoadsWithGameInstance", PHYSICA_TEST_FLAGS)
bool FPhysicaContentSubsystemTest::RunTest(const FString& Parameters)
{
	if (!TestNotNull(TEXT("engine"), GEngine))
	{
		return false;
	}

	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->InitializeStandalone();
	UWorld* World = GameInstance->GetWorld();

	UPhysicaContentSubsystem* Content = GameInstance->GetSubsystem<UPhysicaContentSubsystem>();
	if (TestNotNull(TEXT("content subsystem created with the game instance"), Content))
	{
		const FPhysicaContentCatalog& Catalog = Content->GetCatalog();
		TestTrue(TEXT("catalog loaded at startup"), Catalog.IsLoaded());
		TestFalse(TEXT("gate is off outside Shipping"), Catalog.WasReleaseGateApplied());
		TestEqual(TEXT("worlds exposed"), Content->GetWorlds().Num(), 8);

		FPhysicaExperimentDefinition Flagship;
		TestTrue(TEXT("flagship found through the subsystem"), Content->FindExperiment(TEXT("REL-001"), Flagship));
		TestEqual(TEXT("flagship world"), Flagship.WorldId, FString(TEXT("W06_RELATIVITY")));
		TestFalse(TEXT("unknown experiment"), Content->FindExperiment(TEXT("NOPE-999"), Flagship));
		TestTrue(TEXT("relativity experiments"), Content->GetExperimentsInWorld(TEXT("W06_RELATIVITY")).Num() >= 2);
		TestTrue(TEXT("flagship lesson ids"), Content->GetLessonIdsForExperiment(TEXT("REL-001")).Contains(TEXT("LES-REL-001")));
	}

	GameInstance->Shutdown();
	if (World)
	{
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}
	return true;
}
