# Automated test results, 2026-12-01

Unreal automation run `test-20261201-180646` (UE 5.8.3, headless, `Physica.` filter), after the last code change of the day.
Result: **80 passed, 0 passed with warnings, 0 failed, 0 not run**, in 1 s.

Produced by `scripts/Test-Physica.ps1`; the full HTML report stays on the development PC (`TestResults/` is not versioned).
These tests check calculations, data, interaction and presentation logic. They do not judge visual quality, comfort in VR, or scientific review: see `Documentation/VISUAL_REVIEW.md` and `Documentation/SCIENTIFIC_REVIEW_LOG.md`.

## Assets (2)

| Test | Result | Time (s) |
|---|---|---|
| `Physica.Assets.REL001.ImportMatchesBlenderReport` | Pass | 0.04 |
| `Physica.Assets.REL001.MaterialsMatchDefinitions` | Pass | 0.01 |

## Audio (1)

| Test | Result | Time (s) |
|---|---|---|
| `Physica.Audio.BusGains` | Pass | 0.01 |

## Core (12)

| Test | Result | Time (s) |
|---|---|---|
| `Physica.Core.Constants.SpeedOfLight` | Pass | 0.01 |
| `Physica.Core.Format.Quantity` | Pass | 0.01 |
| `Physica.Core.Format.SignificantFigures` | Pass | 0.01 |
| `Physica.Core.Ids` | Pass | 0.01 |
| `Physica.Core.Save.MigrationChain` | Pass | 0.01 |
| `Physica.Core.Save.MissingAndUnknownFields` | Pass | 0.01 |
| `Physica.Core.Save.RejectsBadFiles` | Pass | 0.01 |
| `Physica.Core.Save.RoundTrip` | Pass | 0.01 |
| `Physica.Core.Save.Sanitize` | Pass | 0.01 |
| `Physica.Core.Save.StoreAndBackup` | Pass | 0.02 |
| `Physica.Core.Units.Conversions` | Pass | 0.01 |
| `Physica.Core.Units.Symbols` | Pass | 0.01 |

## Education (9)

| Test | Result | Time (s) |
|---|---|---|
| `Physica.Education.Captions.Readability` | Pass | 0.01 |
| `Physica.Education.Captions.WebVTT` | Pass | 0.01 |
| `Physica.Education.Catalog.LoadsProjectContent` | Pass | 0.04 |
| `Physica.Education.Catalog.ShippingViewWithholdsUnreviewed` | Pass | 0.04 |
| `Physica.Education.Catalog.SubsystemLoadsWithGameInstance` | Pass | 0.03 |
| `Physica.Education.Lessons.GuidedWalkthrough` | Pass | 0.01 |
| `Physica.Education.Lessons.InvalidDataIsReported` | Pass | 0.03 |
| `Physica.Education.Lessons.ProjectDataLoads` | Pass | 0.02 |
| `Physica.Education.ReleaseGate.OnlyApprovedContentShips` | Pass | 0.01 |

## Experiments (8)

| Test | Result | Time (s) |
|---|---|---|
| `Physica.Experiments.Evaluation.InputsAndModels` | Pass | 0.01 |
| `Physica.Experiments.ProjectData.DataDrivenTestsPass` | Pass | 0.02 |
| `Physica.Experiments.ProjectData.LoadsCleanly` | Pass | 0.01 |
| `Physica.Experiments.Session.RecoveryMessages` | Pass | 0.01 |
| `Physica.Experiments.Session.RestEnergyFlow` | Pass | 0.02 |
| `Physica.Experiments.Validation.DuplicateIdsAcrossFiles` | Pass | 0.01 |
| `Physica.Experiments.Validation.FixtureIsValid` | Pass | 0.01 |
| `Physica.Experiments.Validation.InvalidDataIsReported` | Pass | 0.02 |

## Game (3)

| Test | Result | Time (s) |
|---|---|---|
| `Physica.Game.DesktopBindings` | Pass | 0.01 |
| `Physica.Game.DesktopSetup` | Pass | 0.01 |
| `Physica.Game.VisitorUsesConsole` | Pass | 0.04 |

## Interaction (7)

| Test | Result | Time (s) |
|---|---|---|
| `Physica.Interaction.Driver.CancelAndReset` | Pass | 0.01 |
| `Physica.Interaction.Driver.DestroyedTarget` | Pass | 0.01 |
| `Physica.Interaction.Driver.FocusChangeDuringInteraction` | Pass | 0.01 |
| `Physica.Interaction.Driver.FocusLifecycle` | Pass | 0.01 |
| `Physica.Interaction.Driver.InteractionLifecycle` | Pass | 0.01 |
| `Physica.Interaction.Driver.SourceIsStamped` | Pass | 0.01 |
| `Physica.Interaction.RayInteractor` | Pass | 0.01 |

## Physics (20)

| Test | Result | Time (s) |
|---|---|---|
| `Physica.Physics.MassEnergy.Linearity` | Pass | 0.01 |
| `Physica.Physics.MassEnergy.ReactionMassDefect` | Pass | 0.01 |
| `Physica.Physics.MassEnergy.RejectsInvalidMass` | Pass | 0.01 |
| `Physica.Physics.MassEnergy.RestEnergyReference` | Pass | 0.01 |
| `Physica.Physics.World.Astrophysics.KeplerEquation` | Pass | 0.01 |
| `Physica.Physics.World.Astrophysics.KeplerThirdLaw` | Pass | 0.01 |
| `Physica.Physics.World.Astrophysics.OrbitPosition` | Pass | 0.01 |
| `Physica.Physics.World.Electromagnetism.SeriesAndParallel` | Pass | 0.01 |
| `Physica.Physics.World.ErrorCodes` | Pass | 0.01 |
| `Physica.Physics.World.Mechanics.CollisionReference` | Pass | 0.01 |
| `Physica.Physics.World.Mechanics.ConservationOverGeneratedInputs` | Pass | 0.01 |
| `Physica.Physics.World.Mechanics.Rejections` | Pass | 0.01 |
| `Physica.Physics.World.Nuclear.HalfLife` | Pass | 0.01 |
| `Physica.Physics.World.Nuclear.RandomSample` | Pass | 0.04 |
| `Physica.Physics.World.Quantum.DetectionStatistics` | Pass | 0.07 |
| `Physica.Physics.World.Relativity.TwinJourney` | Pass | 0.01 |
| `Physica.Physics.World.Thermodynamics.ApproachToEquilibrium` | Pass | 0.01 |
| `Physica.Physics.World.Thermodynamics.ExchangeAndSecondLaw` | Pass | 0.00 |
| `Physica.Physics.World.Waves.DoubleSlitPattern` | Pass | 0.01 |
| `Physica.Physics.World.Waves.IntegralResolvesFringes` | Pass | 0.08 |

## Presentation (17)

| Test | Result | Time (s) |
|---|---|---|
| `Physica.Presentation.Console.DialSteps` | Pass | 0.01 |
| `Physica.Presentation.Exhibit.BeamTiltMapping` | Pass | 0.01 |
| `Physica.Presentation.Exhibit.ConsoleControls` | Pass | 0.04 |
| `Physica.Presentation.Exhibit.EnergyArcAndCarousel` | Pass | 0.04 |
| `Physica.Presentation.Exhibit.MassEnergyObservatory` | Pass | 0.04 |
| `Physica.Presentation.Exhibit.PanelModel` | Pass | 0.02 |
| `Physica.Presentation.Panel.ConsoleTextSize` | Pass | 0.01 |
| `Physica.Presentation.Panel.Exponents` | Pass | 0.01 |
| `Physica.Presentation.Plain.Numbers` | Pass | 0.01 |
| `Physica.Presentation.Tokens.Contrast` | Pass | 0.01 |
| `Physica.Presentation.Tokens.ScaleAndMotion` | Pass | 0.01 |
| `Physica.Presentation.Tour.PanelDrivesExhibit` | Pass | 0.04 |
| `Physica.Presentation.Tour.View` | Pass | 0.02 |
| `Physica.Presentation.Visualization.ArcSegments` | Pass | 0.01 |
| `Physica.Presentation.Visualization.LinearGraph` | Pass | 0.01 |
| `Physica.Presentation.Visualization.MassAccounting` | Pass | 0.01 |
| `Physica.Presentation.Visualization.ProportionalScale` | Pass | 0.01 |

## XR (1)

| Test | Result | Time (s) |
|---|---|---|
| `Physica.XR.Comfort` | Pass | 0.01 |
