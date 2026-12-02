# PHYSICA: THE LIVING UNIVERSE

## See it working (updated 2026-12-01)

The flagship E = mc² exhibit (REL-001, Mass-Energy Observatory) is **playable on desktop** in Unreal Engine 5.8, with a guided tour in plain words. Full evidence (videos, screenshots, test results and what is still missing): **[Documentation/EVIDENCE.md](Documentation/EVIDENCE.md)**.

![The guided tour in the running game: pressing Run, answering a question, and "Do it for me"](Documentation/Evidence/2026-12-01/explainer_preview.gif)

| | |
|---|---|
| [![After Run: the result and "What this means"](Documentation/Evidence/2026-12-01/E03_result_what_this_means.jpg)](Documentation/Evidence/2026-12-01/E03_result_what_this_means.jpg) | [![Reaction mode on the console and the panel](Documentation/Evidence/2026-12-01/C04_reaction_result.jpg)](Documentation/Evidence/2026-12-01/C04_reaction_result.jpg) |
| A result, explained in everyday terms | Reaction mode: only the lost mass gives the energy released |

- **Videos:** [E = mc² explained in plain words](https://github.com/skdreamdev-src/PHYSICA/blob/phase2/headless-slice/Documentation/Guide/PHYSICA_E_mc2_Explained.mp4) (2 min 40 s) and [How to use the program](https://github.com/skdreamdev-src/PHYSICA/blob/phase2/headless-slice/Documentation/Guide/PHYSICA_How_To_Use.mp4) (1 min 55 s), both recorded from the running game.
- **Tests:** 80 of 80 Unreal automation tests pass; editor, game and shipping builds have 0 warnings.
- **Not done yet:** final art, sound, a real VR headset test, and the physicist's review.
- **Code:** branch [`phase2/headless-slice`](https://github.com/skdreamdev-src/PHYSICA/tree/phase2/headless-slice), waiting for the owner's review before it is merged into `master`.

The rest of this file is the original planning handoff (version 1.2.0, 2026-11-30), kept as delivered. Its "Status" line describes the package before development started.

---

## Claude Code end-to-end development handoff

**Package version:** 1.2.0  
**Prepared:** 2026-11-30  
**Project type:** Interactive scientific education experience / futuristic science museum  
**Target platforms:** Windows PC + VR (OpenXR path; exact headset is a deployment decision)  
**Proposed engine family:** Unreal Engine 5  
**Primary implementation agent:** Claude Code  
**3D creation:** Blender  
**Status:** Design and production specification. No finished game, Unreal project, final 3D assets, voice recordings or compiled builds are included.

## Start here

1. Extract this ZIP into a clean working directory.
2. Open the extracted root folder in Claude Code.
3. Ask Claude Code to read `CLAUDE.md` completely before making changes.
4. Ask it to perform **Phase 0 — Environment and repository audit** from `planning/IMPLEMENTATION_BACKLOG.csv`.
5. Have it report the installed Unreal Engine, Visual Studio/toolchain, Blender, OpenXR runtimes, target VR headset, available disk space, GPU and driver before creating the project.
6. Approve a concrete implementation plan and a version lock file before it generates the Unreal project.
7. Build the first vertical slice: museum atrium + one complete E=mc² exhibit + desktop/VR input paths + audio/VFX + automated scientific tests.
8. Do not start all eight worlds in parallel. Complete the vertical slice and pass its acceptance matrix first.
9. Run `python scripts/validate_handoff.py` and `python scripts/validate_asset_register.py` to check package/config structure; these scripts do not verify external license truth or in-engine quality.

### Suggested first Claude Code message

> Read `CLAUDE.md` and all linked project documents. Do not start implementation yet. First inspect my installed development environment and report the exact Unreal Engine version, Blender version, compiler/toolchain, VR runtime/headset (if present), GPU/driver, and required plugins. Then produce a dependency-aware Phase 0 plan and identify every decision that requires my approval. Preserve all requirements in the handoff. Do not claim that any feature or asset exists until it has been built and tested.

## What is in this handoff

- Master project charter and production bible.
- Eight individual world design specifications.
- Flagship E=mc² exhibit specification and experiment catalog.
- Scientific correctness, units, validation and lesson standards.
- Unreal Engine C++/Blueprint architecture and project structure.
- PC and VR interaction, comfort and performance requirements.
- Blender modeling, automation, import and optimization workflow.
- Free-asset sourcing and license-compliance process.
- Visual art, environment, VFX, audio and voice bibles.
- UI/UX specification and navigation flows.
- Claude Code operating instructions, execution playbook, phase prompt library, backlog, QA matrix and release plan.
- World delivery matrix and platform performance budgets.
- JSON data examples, CSV registers, templates and utility scripts.

## Important interpretation of the session's design references

The package includes nine generated raster concept-art references under `docs/design_reference/generated_images/`, along with `GENERATED_IMAGE_REFERENCES.md`. They communicate the overall museum look, atrium, scientific-world visual language, alternate design directions, and E=mc² flagship exhibit. They are visual references only—not editable source designs, Blender scenes, production 3D models, final UI layouts, or scientifically authoritative diagrams. Read the accompanying guide before using them.

## Generated visual design references (expanded in v1.2.0)

Nine full-resolution JPEG concept images are included in `docs/design_reference/generated_images/`. They are compressed for a smaller download while retaining the original image dimensions. Use them to guide museum architecture, lighting, exhibit focal points, world presentation, alternate compositions, and the E=mc² gallery mood. The accompanying `docs/design_reference/GENERATED_IMAGE_REFERENCES.md` explains each image and its limitations. Claude Code must not treat generated in-image text as authoritative UI copy or scientific content.

## Product promise

PHYSICA makes scientific concepts explorable through interactive exhibits. Every important visual must be paired with an explanation, a measurable variable, a model with a stated fidelity level, and a way to test understanding. Beauty is mandatory, but never at the expense of scientific honesty, accessibility, comfort or performance.

## File map

- `CLAUDE.md` — top-level agent contract; read first.
- `docs/` — detailed project and content specifications.
- `docs/worlds/` — the eight individual world designs.
- `docs/experiments/` — flagship and experiment catalog.
- `docs/assets/` — asset acquisition rules, register and custom model briefs.
- `docs/design_reference/` — session design capture and prompt briefs.
- `planning/` — milestones, implementation backlog, acceptance matrix and Claude Code phase prompts.
- `config/` — machine-readable world, experiment and units examples.
- `scripts/` — handoff/asset validation utilities and Blender proof-of-pipeline script.
- `templates/` — reusable specification templates.

## Truthfulness and scope

This is a detailed production blueprint, not a finished application. Claude Code must create the working Unreal project, scripts, models, content, integrations, tests and builds on the user's machine. Acquiring third-party assets, accessing paid services, installing software, downloading large files, recording voice, and deploying to VR hardware require the user's environment, credentials, approvals or physical devices where applicable.
