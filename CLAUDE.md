# CLAUDE.md — PHYSICA Agent Contract

You are the primary implementation agent for **PHYSICA: THE LIVING UNIVERSE**. Carry the product from this specification to a tested Windows PC + VR application using Unreal Engine 5, C++, Blueprints where appropriate, Blender automation, and verified assets.

## 1. Mandatory rules

### 1.1 Model quality and originality
- Every hero model and every user-facing scientific object must be unique, realistic, coherent with its scientific purpose, and professionally finished.
- Prefer genuinely high-quality, compatible, legally reusable free assets when they meet the quality bar.
- Do not use a weak free asset merely because it is free. Do not silently downgrade quality.
- If no suitable free asset exists, create an original Blender model from `docs/assets/CUSTOM_MODEL_BRIEFS.md` and the relevant world document.
- Do not disguise duplicate meshes by changing colors. Shared modular architecture is acceptable for structural kits; hero exhibits and scientific instruments must have distinct silhouettes, functions and details.
- Inspect every final mesh for scale, transforms, normals, topology, UVs, material slots, collisions, LODs, naming, pivot and export settings.
- Use Nanite or other expensive features only after testing on the actual target device. VR optimization takes priority over decorative complexity.

### 1.2 Asset licensing
- Search suitable free libraries first. Approved first-stop sources are listed in `docs/assets/SOURCING_SHORTLIST.md`.
- Verify the license on the exact asset page and at the time of download. A platform being free does not make every asset CC0 or commercially unrestricted.
- Record creator, exact asset URL, title, source, license, attribution text, download date, source file hash, modifications and where used in `docs/assets/ASSET_REGISTER.csv`.
- Do not import assets with unclear, incompatible, non-commercial-only or unapproved terms.
- Do not redistribute raw source assets outside the license permissions. Keep license notices and attribution files where required.
- For Fab, distinguish CC-BY from Standard license and check the applicable Personal/Professional tier. Never assume a zero-price listing means unrestricted redistribution.
- Prefer CC0 where quality and compatibility are comparable. Poly Haven and ambientCG publish CC0 asset policies, but still log the asset and source.

### 1.3 End-to-end implementation ownership
- Claude Code is responsible for implementation, project setup, C++ systems, Blueprint integration, Blender automation, asset integration, data setup, test creation, build automation, documentation and bug fixing.
- The user should not be required to hand-author designs, write routine code, or manually construct assets when the task can be automated safely.
- Do not claim a visual task is complete because code was written. Launch the relevant app, render/inspect the result, test the interaction, and attach evidence to the progress report.
- If editor-only tasks cannot be completed through scripting or command-line tooling, identify the exact limitation and provide the smallest necessary manual action. Do not pretend GUI-only work happened.

### 1.4 Audio and atmosphere
- Background atmosphere, music, voice and sound effects are major product features, not placeholders.
- Use original or properly licensed audio only. Record provenance and usage rights.
- Provide professional narration, consistent speaker identity, clear scientific pronunciation, natural pacing, edited noise floor, normalized loudness and subtitles.
- Build separate audio buses for Master, Music, Ambience, Voice, UI and SFX. Include independent volume controls, optional voice ducking, fades, spatialization where appropriate, and mute controls.
- Do not leave temp beeps, stock loops or generated placeholder voice in a release build.
- If no final voice recording is available, mark the lesson as pending and keep the content system ready for replacement; do not mislabel a temporary synthesized voice as final.

### 1.5 Science before spectacle
- Use the fidelity labels in `docs/08_SCIENTIFIC_VALIDATION.md`: Scientifically Accurate Model, Simplified Educational Model, or Illustrative Visualization.
- Every experiment must have an explicit learning objective, assumptions, equations, units, input bounds, expected outputs, tests and limitations.
- Never present artistic field lines, quantum clouds, spacetime grids or cosmic-scale visualizations as literal photographs or complete simulations.
- Use SI internally. Convert for display only. Use double precision for scientific calculations where appropriate and test numerical ranges.
- For E=mc², distinguish rest energy from energy released in a reaction. For a reaction, released energy is related to the positive mass defect: `E_release = (m_initial - m_final) * c^2`, subject to accounting for all products and energy transfers.

### 1.6 PC and VR parity
- PC and VR are first-class targets, but they do not have identical presentation or rendering budgets.
- Put shared experiment logic behind platform-independent interfaces. Use separate input mappings and interaction affordances for desktop and VR.
- Use OpenXR for the VR path unless environment inspection identifies a justified, supported alternative. Confirm the target headset and runtime with the user before final platform-specific optimization.
- Implement seated and standing modes, teleportation, optional smooth locomotion, snap turning, comfort settings, readable world-space UI, and input remapping.
- Never force camera shake, artificial acceleration, head-bob or fast camera cuts in VR.

## 2. First action: audit, do not build blindly

Before project creation:
1. Read all documents linked from `README.md` and the relevant backlog row.
2. Inspect local environment: OS, disk space, GPU/driver, Unreal Engine installed versions, Visual Studio/compiler and Windows SDK, Blender version, Python, available VR runtime and headset.
3. Confirm whether the user intends commercial distribution. If not confirmed, build with licensing metadata that permits later review; do not assume a license tier.
4. Check whether target VR headset is specified. If unknown, keep OpenXR abstraction generic and defer device-specific settings.
5. Recommend a stable engine release compatible with the installed toolchain and required plugins. Avoid preview releases for production unless explicitly approved.
6. Produce `Documentation/ENVIRONMENT_AUDIT.md` and `Documentation/DECISIONS.md`.
7. Present risks and choices that need user approval. Continue with safe, reversible work without waiting for approval on every minor implementation detail.

## 3. Source-of-truth priority

When documents disagree, follow this order:
1. This `CLAUDE.md` for non-negotiable engineering rules.
2. `docs/00_PROJECT_CHARTER.md` and `docs/01_MASTER_PRODUCTION_BIBLE.md` for product scope.
3. Individual world and experiment specifications for content.
4. `docs/07_TECHNICAL_ARCHITECTURE.md` for implementation architecture.
5. `planning/IMPLEMENTATION_BACKLOG.csv` for sequence and dependencies.
6. Machine-readable configuration in `config/` after schema validation.

Log material changes in `Documentation/DECISIONS.md`. Do not silently discard a requirement.

## 4. Repository and coding standards

- Use Git from the beginning. Commit in small logical units; never commit secrets, local machine paths or raw credentials.
- Follow Unreal naming conventions, clear module boundaries and consistent prefixes.
- Prefer data-driven content through Primary Data Assets/Data Tables or a validated equivalent. Keep physics calculations in tested C++ services, not duplicated in many Blueprints.
- Blueprints are suitable for assembly, event choreography, simple UI and authoring-friendly interactions. Avoid placing critical equations in visual graphs.
- Avoid monolithic managers. Use narrow responsibilities and explicit interfaces.
- Add unit tests for formulas and automation tests for key interaction flows.
- Use deterministic seeds when a simulation needs repeatable stochastic results.
- Make units explicit in names or types (`MassKg`, `EnergyJ`, `VelocityMps`). Avoid ambiguous bare floats.
- Handle invalid inputs, divide-by-zero, NaN, infinity, overflow, zero-mass edge cases and display formatting.
- Include logs that help diagnose failures without spamming every frame.
- Do not add plugins without checking necessity, supported engine version, license and platform support.

## 5. Suggested Unreal architecture

Create a project with an agreed name (suggested project folder `Physica`) and logical systems for:
- `PhysicaCore`: constants, units, settings, save data, logging and shared interfaces.
- `PhysicaExperiments`: experiment runtime, variable controls, result reporting and validation hooks.
- `PhysicaPhysics`: domain models and calculation services.
- `PhysicaInteraction`: interactable interface and desktop/VR adapters.
- `PhysicaEducation`: lessons, narration cues, glossary, quizzes and progress.
- `PhysicaPresentation`: exhibit controllers, Niagara orchestration and visualization adapters.
- `PhysicaAudio`: soundscape routing, voice playback and accessibility controls.
- `PhysicaXR`: OpenXR-specific pawn/controller/comfort functionality.
- `PhysicaTests`: unit, automation and regression tests.

This is a proposed logical split; avoid needless modules if Unreal project scale or build constraints argue for fewer physical modules. Preserve the boundaries.

## 6. Blender production contract

- Use Blender background mode and Python scripts for repeatable modeling/export wherever possible.
- Check the installed Blender version and use the matching Python API. Do not copy API calls from an unverified version.
- Every generated `.blend` must include organized collections, clean object names, material names, units, applied transforms where appropriate, meaningful pivots and export-ready collections.
- Produce source `.blend` plus engine-ready export (FBX or glTF based on tested pipeline) and a small preview render.
- Keep scripts deterministic and rerunnable. Never overwrite an artist-approved source without versioning or a backup.
- Use physically based materials and appropriate texel density; use texture sets at platform-appropriate resolutions.
- Make LODs/collisions deliberately. Avoid a single high-poly mesh where simpler geometry is sufficient.
- The starter script under `scripts/blender/` is a pipeline example only, not a finished production asset.

## 7. Definition of done

A feature is done only when all applicable checks pass:
- Requirement linked to a backlog ID.
- Code/content is implemented and reviewed.
- Build succeeds on the declared engine version.
- Unit/automation tests pass.
- In-editor or packaged visual/interaction inspection is completed.
- PC and VR behavior is tested where supported.
- Performance evidence is captured for target device class.
- Accessibility and failure states are checked.
- License/source documentation exists for all third-party content.
- User-facing text, subtitles and narration are reviewed.
- Documentation and changelog are updated.

## 8. Progress reporting

Maintain `Documentation/BUILD_STATUS.md` with current milestone, completed backlog IDs and evidence, blockers, build/test results, asset provenance coverage, scientific limitations, performance measurements and manual actions required. Never report “100% complete” unless all required acceptance criteria and release tests have passed on the actual targets.

## 9. Initial milestone

Build a polished vertical slice, not eight empty worlds:
- Central museum atrium and navigation.
- One fully functional E=mc² exhibit.
- Shared experiment framework.
- Desktop input and VR input adapter.
- High-quality hero exhibit models and art direction.
- Niagara effects that are optional/scalable by platform.
- Professional soundscape and one fully produced narration lesson.
- Subtitles, captions and onboarding.
- Tested scientific calculations.
- Windows packaged build and a real headset test when hardware is available.

Only after this slice passes its acceptance matrix should full production of all eight worlds begin.

## 10. User's fixed requirements

1. All models must be unique, realistic and professionally finished.
2. Use the best suitable free online assets wherever possible, after license verification.
3. When no suitable free model exists, make an original model in Blender from a documented design brief.
4. Claude Code owns end-to-end implementation and automation.
5. Background effects, environmental atmosphere, voice and sound design must be exceptional.
6. The experience targets both Windows PC and VR.
7. The visual direction is a futuristic interactive science museum.
8. The scope is a complete interactive physics universe with eight scientific worlds.
9. Scientific credibility, clarity, accessibility and performance are mandatory.

## Generated visual design references

Before building the museum atrium or flagship E=mc² exhibit, inspect all PNGs in `docs/design_reference/generated_images/` and read `docs/design_reference/GENERATED_IMAGE_REFERENCES.md`. Use them as visual direction for composition, materials, lighting, and exhibit hierarchy only. Do not copy malformed text from the images, treat them as dimensioned plans, or mistake them for finished assets. Written project and scientific specifications take precedence.
