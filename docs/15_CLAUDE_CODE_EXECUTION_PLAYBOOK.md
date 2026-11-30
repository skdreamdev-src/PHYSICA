# Claude Code Execution Playbook

## Purpose

This playbook turns the PHYSICA handoff into a controlled, auditable implementation workflow. Claude Code is the primary implementation agent. It should automate all safe and practical work, but must not claim that editor-only, hardware-dependent, licensing or sensory QA has happened unless evidence exists.

## Operating principles

1. Read `CLAUDE.md` before changing files.
2. Treat the handoff documents as the product requirements baseline.
3. Audit the real machine and installed software before choosing engine/plugin versions.
4. Use small vertical slices, tests and review gates; do not generate all eight worlds at once.
5. Prefer scripts and repeatable pipelines over fragile manual steps.
6. Keep the scientific model separate from its visual metaphor.
7. Record every third-party asset and audio license before import.
8. Record decisions and deviations; never silently drop a requirement.
9. Keep a working build available after each milestone.
10. Report evidence, not confidence language.

## Required working documents in the implementation repository

Claude Code should create and maintain:

- `Documentation/ENVIRONMENT_AUDIT.md`
- `Documentation/DECISIONS.md`
- `Documentation/BUILD_STATUS.md`
- `Documentation/ASSET_AND_AUDIO_PROVENANCE.md` or the supplied CSV registers
- `Documentation/SCIENTIFIC_REVIEW_LOG.md`
- `Documentation/PERFORMANCE_REPORTS/`
- `Documentation/RELEASE_CHECKLIST.md`

## Phase 0 — Environment and feasibility audit

Inspect and record:

- OS edition/build, CPU, RAM, GPU, VRAM, driver and storage.
- Unreal Engine installations and supported project templates.
- Visual Studio, compiler, Windows SDK and build tools.
- Blender version and background-mode availability.
- Python version and packages actually needed.
- XR runtime, headset model, controller availability and connection state.
- Audio recording/playback equipment if voice production is planned.
- Free disk space and expected source/build/artifact storage.

Then report:

- What can be automated immediately.
- What requires a GUI/editor launch.
- What requires a connected headset or physical review.
- What requires a human voice actor, licensed library or paid service.
- Proposed stable version set and plugin matrix.
- Risks and decisions requiring user approval.

Do not create a project with an unverified engine/plugin combination. Do not select a headset that the user has not identified.

## Phase 1 — Repository and build foundation

- Initialize Git and a clean ignore policy.
- Create a reproducible project structure.
- Establish engine version, compiler version, plugin list and build instructions.
- Add a clean build script and smoke-test map.
- Add CI or local automation where feasible.
- Set up logging, settings, save-data versioning and error reporting.

Exit gate: project builds from a clean checkout, launches, and records the exact toolchain.

## Phase 2 — Shared scientific and experiment core

Implement:

- SI unit/constants service.
- Typed scientific quantities or explicit unit-bearing naming conventions.
- Experiment definition schema and validation.
- Platform-independent experiment runtime.
- Simulation clock with pause/step/time scaling where pedagogically appropriate.
- Deterministic test fixtures.
- Results display and assumption/fidelity disclosures.

Exit gate: example experiments load from data; invalid data fails clearly; formula tests pass.

## Phase 3 — Interaction and presentation foundation

Implement shared interaction interfaces with separate desktop and OpenXR adapters. Include focus, select, grab, drag, sliders, buttons, reset, pause and help. Implement UI scaling, subtitles, settings, comfort options and input remapping. Add the audio bus architecture before lessons are authored.

Exit gate: the same experiment logic works through desktop controls and VR controls without duplicated physics logic.

## Phase 4 — First vertical slice: Observatory Atrium + E=mc²

Build only the minimum polished end-to-end product slice:

1. Central Observatory Atrium and one route to the Relativity gallery.
2. Entry signage, onboarding and return-to-hub navigation.
3. Mass-Energy Observatory (`EXP-REL-001`).
4. Rest-energy calculator and separate mass-defect reaction mode.
5. Professionally designed hero instrument, interaction surfaces and scientific labels.
6. Desktop and VR interactions.
7. Ambient soundscape, original/licensed music, UI/SFX and one finished narration lesson.
8. Subtitles/transcript and voice/music/ambience controls.
9. Scalable VFX profiles for PC and VR.
10. Unit tests, experiment acceptance tests, packaged PC test and headset test when hardware is available.

Exit gate: all applicable rows in `planning/ACCEPTANCE_MATRIX.csv` pass; evidence is attached to the build report; no critical bug remains.

## Phase 5 — World production waves

Suggested waves after the vertical slice:

- Wave A: Mechanics and Energy/Thermodynamics.
- Wave B: Electricity/Magnetism and Light/Waves.
- Wave C: Quantum and Nuclear/Particle Physics.
- Wave D: Cosmos/Astrophysics and expanded Relativity.

The order can change if dependencies, science review or asset readiness justify it. Each world must have at least one complete signature experiment, a curated gallery route, onboarding, its own audio identity, platform checks and acceptance evidence before it is marked complete.

## Asset acquisition decision tree

For each visible asset:

1. Identify the real-world reference and functional role.
2. Search approved sources for a suitable asset.
3. Inspect silhouette, proportions, resolution, materials, geometry, animation, collision needs, scale and import format.
4. Read the exact item's license, including commercial use, modification, redistribution and attribution obligations.
5. Compare the candidate to the project quality bar.
6. If it passes both quality and license checks, log and integrate it.
7. If not, reject it and create an original Blender asset from the related brief.
8. Inspect the exported model in Unreal, not only in Blender.

Never download an asset merely because a search result labels it “free.”

## Blender automation protocol

For each custom asset, create a folder with:

- `brief.md` — purpose, reference, dimensions, silhouette, interaction and detail requirements.
- `model.py` — deterministic and rerunnable Blender script where procedural creation is suitable.
- `source.blend` — native editable file.
- `export/` — tested engine import format.
- `preview/` — render and turntable if useful.
- `validation.md` — geometry, scale, UV, material, collision, LOD, pivot and export checks.

A procedural blockout is not a finished hero model. Use appropriate modeling methods where organic or complex forms cannot be credibly generated procedurally.

## Visual, VFX and audio review protocol

- Capture the same camera views for each review iteration.
- Inspect under target lighting and material conditions.
- Review visual noise, clipping, readability, flicker, transparency sorting and motion comfort.
- Profile VFX counts, overdraw and particle cost.
- Listen to the full audio path on actual speakers/headphones; inspect voice intelligibility and loudness consistency.
- Confirm subtitles match the narration and all scientific terms are pronounced correctly.
- Compare PC and VR versions for content parity while accepting platform-specific presentation changes.

A screenshot cannot prove audio quality; a waveform cannot prove that a voice performance is engaging. Use the correct evidence for each discipline.

## Suggested milestone prompt template

> Read `CLAUDE.md` and the documents relevant to milestone [ID]. Inspect the current repository and build status first. Work only on the next dependency-ready backlog tasks. Before implementation, summarize scope, files to change, risks, tests and any user approval needed. Implement in small increments, run relevant tests/builds, inspect the result where possible, update `Documentation/BUILD_STATUS.md`, and report completed task IDs with evidence. Do not mark visual, audio, VR, scientific or licensing work complete without the matching inspection or verification evidence. Preserve all fixed project rules.

## Stop conditions

Stop and report a blocker instead of faking completion when:

- The installed engine/toolchain cannot build the selected project.
- A plugin is unsupported or incompatible with the required platform.
- An asset license is unclear or incompatible.
- A scientific model cannot be validated within its claimed fidelity.
- VR hardware is unavailable for headset-specific acceptance.
- A voice/audio source lacks the required rights or quality.
- A task requires an unapproved destructive change or paid purchase.

Continue with safe, independent tasks while clearly documenting the blocker.
