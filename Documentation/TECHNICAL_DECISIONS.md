# Technical Decisions (P0-005)

How the PHYSICA code base is built and why. Product-level decisions and owner approvals live in `DECISIONS.md`; this file covers engineering choices.

**State:** Phase 1 merged; Phase 2 headless work, including the world science pre-production of D-016, on branch `phase2/headless-slice`, 2026-11-30.

---

## 1. Module layout

CLAUDE.md §5 lists nine logical systems. All nine now exist as modules (PhysicaTests included). The four added in Phase 2 hold only logic and data, which can be built and tested headless; their visual, audio and headset halves wait for D-006.

| Module | Type | Depends on | Responsibility |
|---|---|---|---|
| `Physica` | Runtime (primary) | Engine, InputCore, EnhancedInput; Slate, SlateCore, UMG and all Physica modules (private) | Framework assembly: `APhysicaGameMode` (the project default), the desktop visitor `APhysicaVisitorCharacter` with its Enhanced Input bindings, and `APhysicaPlayerController` (cursor, desktop panel, control hints). |
| `PhysicaCore` | Runtime | Core, CoreUObject, DeveloperSettings; Json and JsonUtilities (private) | Constants, units, display formatting, IDs, `LogPhysica`, project settings, versioned save system. Does **not** depend on Engine. |
| `PhysicaPhysics` | Runtime | Core, PhysicaCore | Pure calculation services: `Relativity/MassEnergy` (REL-001) and `PhysicaWorldPhysics` (one signature experiment per world, D-016), with shared error codes in `PhysicaPhysicsError.h`. Has no UObjects and no presentation code. |
| `PhysicaExperiments` | Runtime | Core, CoreUObject, PhysicaCore; Json and PhysicaPhysics (private) | Experiment definitions, validation, model registry, evaluation, data-driven tests. |
| `PhysicaInteraction` | Runtime | Core, CoreUObject, PhysicaCore | `IPhysicaInteractable` and the platform-independent `FPhysicaInteractionDriver`. |
| `PhysicaPresentation` | Runtime | Core, CoreUObject, Engine, Slate, SlateCore, UMG, PhysicaCore, PhysicaExperiments, PhysicaInteraction; PhysicaEducation, Json, RHI (private) | UI design tokens with WCAG contrast rules; the data mappings behind exhibit visuals (proportional energy scale and arc segments, mass accounting, graphs, beam tilt); the exhibit panel model and its Slate widget (desktop and console layouts, raised exponents); exhibit actors (`APhysicaMassEnergyExhibit`) that apply them to the hero models; the console controls (`UPhysicaConsoleControlComponent`); the material-state contract (`PhysicaMaterialState.h`); the dev-only `Physica.Showcase` capture command (compiled out of Shipping, D-017). Uses precise floating point. |
| `PhysicaEducation` | Runtime | Core, CoreUObject, Engine, PhysicaCore, PhysicaExperiments; Json (private) | WebVTT captions, narration-line status, lesson and glossary data, `FPhysicaLessonRunner`, the release gate, and the content catalog (`FPhysicaContentCatalog`, loaded once per game instance by `UPhysicaContentSubsystem`). |
| `PhysicaAudio` | Runtime | Core, CoreUObject, Engine, DeveloperSettings, PhysicaCore | Bus gain rules (master, mute, optional ducking) and routing to Sound Classes through a Sound Mix configured in project settings. |
| `PhysicaXR` | Runtime | Core, PhysicaCore | VR comfort rules: snap turn, teleport validation, constant-speed locomotion, opt-in vignette. No XR plugin until D-007. |
| `PhysicaEditor` | Editor | Engine, RHI, UnrealEd, MaterialEditor, AssetRegistry, Json, PhysicaCore, PhysicaPresentation | Commandlets that build assets from repository data: `PhysicaBuildMaterials` (master materials and an exhibit's material instances) and `PhysicaBuildSliceMap` (the slice map). Never part of a Game or Shipping build. |
| `PhysicaTests` | DeveloperTool | all of the above, plus Engine, EngineSettings, InputCore, EnhancedInput | Automation tests. Never part of a Shipping build. |

Dependencies only point downward: Core ← Physics ← Experiments ← Education ← Presentation, and Core ← Interaction ← Presentation, Audio, XR. Only the tests depend on the primary module. Physics calculations live in exactly one place (CLAUDE.md §4), and Blueprints never hold equations.

## 2. Experiment data

- **Format:** JSON with schema `physica.experiment` version 2, one file per experiment at `Physica/Content/PhysicaData/Experiments/<ID>.json`.
  - The files are staged into packaged builds by `+DirectoriesToAlwaysStageAsUFS=(Path="PhysicaData")` in `DefaultGame.ini`.
  - Why v2, and how it differs from the handoff example: `DECISIONS.md` D-013.
- **Why JSON rather than Data Assets:**
  - It is plain text, so it can be diffed, reviewed and audited for science.
  - It can be written without the editor, which cannot be used reliably on the current machine (D-006).
  - It can be validated headless.
  - The architecture doc (docs/07) explicitly allows "a validated JSON pipeline".
- **Validation is strict.** A definition with any error is not returned to the game. Each problem is reported with a JSON path (`modes[0].inputs[0].unit: unknown unit "KG" ...`). Unknown fields are warnings, to catch typos.
- **Models.**
  - A mode names a `model_id`. A small adapter in `PhysicaExperiments/Private/Models` maps named inputs to a `PhysicaPhysics` function.
  - The validator checks every mode against its model's signature: input IDs, quantities and units, output IDs, and option values. Data and code therefore cannot drift apart silently.
- **Units.**
  - An input may be declared in any unit of the right quantity, e.g. grams. The evaluator converts it to the model's SI unit and converts outputs back to each output's declared unit.
  - Display units (mg, g, kg, t) are listed per input for the UI.
- **Optional learner fields (Phase 2):** `label` (inputs and outputs), `default_display_unit`, and `equation_template` (placeholders must name an input, an output or a listed constant; validated). Adding them kept schema version 2, because they are optional.
- **Shared reader:** the path-aware JSON reader lives in `PhysicaExperiments/Public/PhysicaJsonReader.h` and is used by the experiment, lesson and glossary parsers.
- **Exhibit session:** `FPhysicaExperimentSession` keeps the mode, unit-aware input values, precision and last result. Editing an input clears the result, so a stale value is never shown. It produces learner-facing recovery messages and calculates nothing itself.
- **Lessons:** schema `physica.lesson` v1 enforces the docs/01 section 6 structure (1–3 objectives, a prediction, a transfer challenge, three explanation levels, a limitation note, a final recap) and specific feedback for every answer option. A narration line counts as final only with recorded audio, timed captions and no placeholder flag.
- **Release gate:**
  - `PhysicaReleaseGate.h` in PhysicaEducation, the lowest module that knows both experiments and lessons.
  - In Shipping (`UE_BUILD_SHIPPING`), only `approved` content reaches learners. Lessons whose experiment is withheld are withheld too.
  - Loading still validates every file in every build; the gate only filters afterwards.
  - The future content subsystem must call it.
- **Data-driven tests.** Each definition carries its own acceptance tests with explicit tolerances. `Physica.Experiments.ProjectData.DataDrivenTestsPass` runs them all.
- **World registry:** `Physica/Content/PhysicaData/Worlds.json`, an unchanged copy of the handoff's `config/world_registry.json`.
- **Open item:** learner-facing text in JSON (titles, objectives, assumptions) is English source text. Unreal's localisation gatherer does not read it. Backlog P4-004 needs a gather step or a move to string tables.

## 3. Numerical policy

- **Precision:** science runs in `double`. Constants exist only in `PhysicaConstants.h`.
  - `c = 299792458` is exact.
  - `c^2` is stored as the nearest double (relative error 4.5e-17).
  - A test pins both values.
- **Floating-point mode:** `FPSemantics = FPSemanticsMode.Precise` is set on PhysicaCore, PhysicaPhysics, PhysicaExperiments and PhysicaTests.
  - With UBT build settings V7, **Editor targets compile with `/fp:precise` but Game targets default to `/fp:fast`** (`UnrealBuildTool/Platform/Windows/VCToolChain.cs`, the FPSemantics block).
  - Without the override, the packaged game could compute different results from the tested editor build, and `/fp:fast` may optimise away NaN checks.
  - The game-target build log shows `SharedPCH.CoreUObject.Project.FPPrecise...`, which confirms the override is applied.
- **Domain checks:** every calculation checks for non-finite input, negative mass, overflow and negative zero. Error codes are stable `lower_snake_case` strings because data files refer to them.
- **Stochastic models (QM-001, NUC-002):**
  - **Repeatable:** they take an explicit seed and use `FRandomStream`, so the same inputs always give the same run (CLAUDE.md §4).
  - **Random precision:** decay times use 53 random bits per draw, because the stream's own fractions carry only 23.
  - **Bounded run time:** rejection sampling refuses a setup whose acceptance rate would fall below `Quantum::MinimumAcceptanceRate` (1e-3), and also caps its attempts. A setup the data allows can therefore never hang the game. QM-001's bounds keep the worst case at about 1.9e-3.
  - **Statistical tests:** these use fixed seeds with tolerances of four to five standard deviations, so they are deterministic and still meaningful.
- **Orbits:** Kepler's equation is solved by Newton's method, starting at M (e < 0.8) or pi. The time is first reduced modulo the period so long times keep precision. The worst residual over a grid of e up to 0.999 is 8.9e-16 rad.
- **Integrals:** the double-slit intensity integral uses Simpson's rule with at least 40 intervals per fringe, so wide screens cannot alias the fringes.
- **Display:** formatting (`PhysicaFormat`) is separate from calculation.
  - Significant figures round half away from zero. Digits are built from an integer, so text is never rounded twice.
  - Learner text uses the player's culture for grouping and the decimal separator; tests cover the invariant, `en` and `de` cultures.
  - Scientific notation is returned both as text (`8.988 × 10^13 J`) and as parts, so the UI can draw a raised exponent.

## 4. Save system

- **Location and format:** `Saved/SaveGames/PhysicaSave.json`, human-readable JSON written through `FJsonObjectConverter`.
- **Contents:** settings (audio buses, accessibility, VR comfort), learning progress and a resume point. No personal data (docs/14).
- **Versioning:** `schemaVersion` plus a chain of step-wise migrations. The production chain is empty at version 1; the mechanism is tested with test-only steps.
- **Crash safety:** the save is written to `.tmp` and then replaces the main file. The previous save is kept as `.bak`, and loading falls back to the `.bak` when the main file is unusable.
- **Load rules:**
  - Values are clamped to their documented ranges, NaN is replaced with the default, and invalid IDs are dropped.
  - Unknown fields are ignored and missing fields take their defaults.
  - A save written by a newer build is reported (`UnsupportedFutureVersion`), never silently replaced. Callers must ask the user before overwriting it.

## 5. Interaction

- **One driver per input source:** `FPhysicaInteractionDriver` runs the lifecycle for the mouse or for each VR hand.
- **Thin adapters:** the desktop and OpenXR adapters (P1-007, P1-008) only translate input into driver calls, so exhibit logic is written once against `IPhysicaInteractable`.
- **Desktop adapter (P1-007, 2026-12-01):** `APhysicaVisitorCharacter` points its `UPhysicaRayInteractorComponent` through the mouse cursor (the view centre for a gamepad). Its Enhanced Input actions and key mappings are created in code, so there are no input assets to keep in step; a rebinding screen would need them as assets later. The cursor stays visible so the desktop panel and the exhibit's own controls can both be clicked.
- **Several controls per actor:** each console dial and button is a `UPhysicaConsoleControlComponent` that implements the interface itself, so the ray picks the component rather than the exhibit (the rule the ray interactor already had).
- **Guarantees:**
  - A begun interaction always receives exactly one `EndInteraction`, with a cancelled flag.
  - The interaction survives focus changes, so a slider drag keeps working off the handle.
  - Each event is stamped with the driver's input source.
  - A destroyed target is never called.

## 6. XR, plugins and rendering

- **OpenXR:** the plugin ships with the engine but is **not enabled yet**. With no OpenXR runtime installed, enabling it would only add a startup dependency that cannot be tested. It will be enabled with P1-008 (D-005, D-006, D-007).
- **Plugins:**
  - The template's `ModelingToolsEditorMode` plugin is not enabled: Blender is the modelling tool (CLAUDE.md §4: no unnecessary plugins).
  - No third-party plugins are used.
- **Asset import:** `scripts/Import-ArtAsset.ps1` runs the engine's `ImportAssets` commandlet headless, using each asset's `unreal_import.json`. It needs no plugin; the Python editor plugin was considered and is not needed.
  - The script uses the legacy FBX factory, with Interchange turned off for that run only. Its options are plain JSON, so every import is reproducible.
  - Each import starts clean, because re-importing over an existing asset keeps its old options.
  - A test per asset compares the result with the Blender report: `Physica.Assets.*`, editor only.
  - Imported meshes keep Nanite off and one LOD until the target hardware is known.
- **Materials (2026-12-01):** the `PhysicaBuildMaterials` commandlet (module `PhysicaEditor`, run by `scripts/Build-ArtMaterials.ps1`) builds three master materials in C++ (opaque surface, translucent glass, emissive indicator) and one instance per Blender material from the asset's `unreal_materials.json`. No Python editor plugin is needed.
  - The exhibit swaps the importer's flat materials for these instances by slot name at construction, so a re-import never loses them.
  - Per-component state (an arc segment lit, a control's focus accent) is one **custom primitive data** value read by the masters (`PhysicaMaterialState.h`), so no dynamic material instances are created.
- **Slice map:** `PhysicaBuildSliceMap` (`scripts/Build-SliceMap.ps1`) builds `/Game/Maps/L_REL001_Observatory` from the engine's lit template: the exhibit, the player start, and review lighting for World 06 (deep blue backdrop, dark floor, key light). The map holds placement only.
- **Rendering:** the template defaults are kept: DX12, SM6 targeted, virtual shadow maps on, no static lighting.
  - The choices of forward vs. deferred shading and Lumen/Nanite for VR wait for D-006 and D-007.
  - Consequence: packaged builds cook SM6 shaders only, so **a packaged build will not render on this machine's Intel UHD 630**, which supports SM5 only. The editor runs here at SM5.

## 7. Build environment

- **Version lock:** UE 5.8.3, MSVC 14.44.35229, Windows SDK 10.0.22621 (D-001, D-002). `scripts/PhysicaEnv.ps1` finds the engine through the Epic launcher manifest or `PHYSICA_UE_ROOT`, and stops if it is not 5.8.
- **Short path (D-014):**
  - The repository's real path is 124 characters. Intermediate files push action paths past UBT's 260-character limit, so the first build failed.
  - The fix is the junction `D:\PHYSICA` → the repository. All builds run through it, and the scripts refuse to run from a path longer than 60 characters.
  - **Removing the junction:** use `cmd /c rmdir D:\PHYSICA`. Do **not** use `Remove-Item -Recurse` in Windows PowerShell 5.1, which may follow the link and delete the real files.
- **Commands:**
  - `D:\PHYSICA\scripts\Build-Physica.ps1 [-Target Editor|Game] [-Configuration ...] [-Clean]`
  - `D:\PHYSICA\scripts\Test-Physica.ps1 [-Filter Physica.] [-SkipBuild] [-SkipPython]`
  - Content, in order: `Import-ArtAsset.ps1 -Asset <folder>`, `Build-ArtMaterials.ps1 -Asset <folder>`, `Build-SliceMap.ps1`; then `Capture-Showcase.ps1 [-Set desktop|vr|play|all]` to render (D-017).
  - Playing: `Play PHYSICA.bat` (repository root) runs `scripts/Play-Physica.ps1`: the editor binary in game mode on the slice map with D3D11, since this PC cannot run packaged SM6 builds. It passes `r.WarnOfBadDrivers=0` for that run only, because this PC's 2020 Intel driver is denylisted and the engine would otherwise stop at a dialog.
  - Video guide: `scripts/Record-Guide.ps1` runs the dev-only `Physica.RecordGuide` (a scripted visit through the real visitor: `SetPointerOverride` moves its ray like a mouse) at a fixed 20 fps with `-ForceRes`, then `scripts/make_guide_video.py` adds title cards (Roboto from the engine, Apache 2.0) and encodes H.264 with ffmpeg. Captions only, no synthetic voice (CLAUDE.md 1.4).
- **Logs and reports:** these go to `TestResults/<kind>-<timestamp>/`, which Git ignores.

## 8. Source hygiene

- **ASCII only:** C++ and build-rule files must be ASCII. Non-ASCII text is written as backslash-u escapes. `scripts/check_source_ascii.py` checks this (`--fix` converts) and runs in `Test-Physica.ps1`.
- **Namespace names:** avoid namespaces Unreal already declares at global scope (`UI`, `Audio`). Physica uses `Physica::Tokens` and `Physica::AudioBuses`.

## 9. Publishing

See DECISIONS D-015. `scripts/Publish-Physica.ps1` runs after each Claude turn (Stop hook) and daily (scheduled task), and pushes to the public repository with a redacted session log.

## 10. Testing

- **Unreal automation tests:** named `Physica.<Area>.<Topic>`, with flags `EditorContext | ClientContext | ProductFilter`. They run headless with `-nullrhi`.
- **World tests:** the ray interactor test creates a game world and calls `InitializeActorsForPlay` before spawning, because `AActor::ProcessEvent` ignores interface events until a world's actors are initialized.
- **Expected warnings:** log warnings caused on purpose by negative tests are declared with `AddExpectedMessage`, so a clean run has no warnings.
- **Python:** `unittest` covers the register validator (`scripts/tests`).
- **One command:** `Test-Physica.ps1` runs the validators, the Python tests, the editor build and the automation tests. It fails if any step fails **or if zero automation tests ran**, so a bad filter cannot produce a false pass.
