# Claude Code Phase Prompt Library

Use one prompt at a time. Each prompt assumes Claude Code has read the root `CLAUDE.md` and current project status.

## Prompt 0 — Environment audit

Read `CLAUDE.md`, `README.md`, `docs/15_CLAUDE_CODE_EXECUTION_PLAYBOOK.md` and the Phase 0 backlog rows. Do not create the Unreal project yet. Audit the actual machine and report OS, CPU, RAM, GPU/VRAM, driver, free disk, Unreal installations, compiler/Visual Studio/Windows SDK, Blender, Python, XR runtime and any connected headset. Recommend a reproducible toolchain and plugin matrix based on what is installed. Create `Documentation/ENVIRONMENT_AUDIT.md` and `Documentation/DECISIONS.md`. Identify decisions that need my approval.

## Prompt 1 — Repository and engine foundation

Implement only the dependency-ready repository and build-foundation tasks in Phase 0/1. Initialize Git if appropriate, set up project structure, toolchain/version lock, build scripts, logging and a smoke-test map. Run a clean build and launch check. Update build status with exact command output and known blockers.

## Prompt 2 — Scientific core

Implement the shared unit/constants service, experiment schema validation, experiment runtime interfaces and automated tests. Start from the JSON examples in `config/`. Keep calculations independent of presentation. Add explicit units, range validation and failure handling. Do not implement all eight worlds yet. Validate the E=mc² calculation and mass-defect mode against documented test cases.

## Prompt 3 — Input, museum hub and audio foundation

Implement the first museum atrium blockout, navigation and return-to-hub flow. Build a platform-independent interaction interface with distinct desktop and OpenXR adapters. Implement UI scaling, captions/subtitles, accessibility controls and the audio bus architecture. Use clearly marked blockout assets only for the prototype and track every replacement.

## Prompt 4 — E=mc² vertical slice

Implement `EXP-REL-001` exactly as specified. Distinguish rest energy from reaction energy. Create the interactive calculator, guided lesson, free experiment mode, explanation, assumptions and challenge. Build the hero exhibit asset or source an approved asset after quality/license review. Complete one narration lesson and environment soundscape with original/licensed audio. Run the acceptance matrix and package a test build.

## Prompt 5 — Produce a scientific world

Read the chosen world specification and `docs/17_WORLD_DELIVERY_MATRIX.md`. Implement the world as one complete gallery, not as a set of empty rooms. Complete its learning outcomes, science reviews, one signature experiment, asset provenance, hero objects, audio identity, subtitles, VFX profile, PC/VR tests and evidence. Close only the backlog items that have passed their definition of done.

## Prompt 6 — Audio and visual polish

Audit all ambience, music, narration, UI feedback and SFX. Remove temporary placeholders from release content. Verify rights, speaker consistency, pronunciation, edit quality, loudness consistency, spatial behavior, subtitle timing and user controls. Audit lighting, materials, post-processing, VFX overdraw, flicker and VR comfort. Provide a before/after evidence report.

## Prompt 7 — Release candidate

Run a clean build from a clean checkout. Execute unit, automation, scientific, asset register, desktop and available VR tests. Validate packaging, installation, startup, settings, save/load, accessibility, subtitles, audio, performance and crash logs. Generate a release checklist and known-issues report. Do not call the release final if any mandatory acceptance item is untested or failed.
