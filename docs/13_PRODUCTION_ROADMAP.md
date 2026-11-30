# Production Roadmap

This is a dependency-ordered roadmap, not a fixed calendar promise. Actual duration depends on team/tool access, target hardware, asset availability, quality bar and review bandwidth.

## Phase 0 — Environment and decisions
- Audit Unreal, compiler, Blender, VR hardware/runtime, GPU and storage.
- Select stable engine/toolchain versions.
- Confirm commercial intent, target headset and minimum PC requirements strategy.
- Initialize Git and project documentation.

**Exit:** reproducible environment record and approved technical decisions.

## Phase 1 — Core foundation
- Create Unreal project and module boundaries.
- Establish logging, settings, save format and data model.
- Implement common interaction interface and desktop/VR input adapters.
- Build UI tokens, subtitle system and audio buses.
- Integrate asset manifest validation.

**Exit:** test map with a working interactable on PC and VR path (VR hardware test when available).

## Phase 2 — Flagship vertical slice
- Build Observatory Atrium graybox, then art pass.
- Create original Mass-Energy Observatory hero exhibit.
- Implement E=mc² calculation service and tests.
- Build the guided lesson, free experiment, investigation layer and challenge.
- Add world-specific VFX and original sound design.
- Package PC build and test VR on the selected headset.

**Exit:** pass vertical-slice acceptance matrix.

## Phase 3 — Remaining worlds, one at a time

Suggested sequence: Mechanics → Energy/Thermodynamics → Electromagnetism → Light/Waves → Quantum → Cosmos → Nuclear/Particle. Relativity is represented by the vertical slice and can be expanded afterward. Sequence may change based on asset/research dependencies.

Each world follows: science brief → exhibit briefs → art blockout → asset production → interaction → simulation → education → audio/VFX → QA → acceptance.

## Phase 4 — Completion and polish
- Science Library and glossary.
- Progress and achievement UX.
- Accessibility and localization.
- Audio coverage and final voice production.
- Environment transitions and performance tuning.

## Phase 5 — Release readiness
- Complete provenance and rights audit.
- Scientific review and editorial proofing.
- PC and VR release builds.
- Installation/update docs.
- Crash/performance regression.
- Release notes and support information.

## Quality gates
Do not move a world to “complete” until its world acceptance criteria, experiment tests, model inspection, audio review and platform checks pass. Use `planning/ACCEPTANCE_MATRIX.csv`.
