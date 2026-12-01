# Build Status

**Updated:** 2026-12-01
**Milestone:** Phase 2, vertical slice, headless half: logic, data and content that can be built and tested without a GPU, speakers or headset (DECISIONS D-011).
**Branches:**
- Phase 1 is merged into `master` (merge commit `976bad3`).
- Phase 2 work is on `phase2/headless-slice`, not merged; it awaits owner review.

**Overall:** the engine-side logic of the E=mc² slice exists and is tested. One signature experiment per world now also has tested calculations and draft data (D-016, proposed). The slice logic covers calculation, exhibit session, lesson, captions, audio buses, interaction, comfort, UI tokens and visual mappings. The hero model blockout is imported into Unreal. Its import is checked against Blender. An exhibit actor assembles it and tilts its balance beam from the experiment result. A content catalog now loads all science data at startup and applies the release gate in Shipping. The exhibit panel exists as a widget: a desktop overlay and the console screen in the world, both drawn from one model. **The exhibit has now been seen running:** the owner chose no hardware and simulated visual review (D-017), so the real engine renders it on this PC, including simulated headset views (`VISUAL_REVIEW.md`). Nothing has been heard or tried on a real headset; comfort, frame rate and final lighting still need hardware.

---

## How to build, test and publish

Run everything through the short path `D:\PHYSICA` (D-014):

```powershell
D:\PHYSICA\scripts\Test-Physica.ps1                 # validators, Python tests, ASCII check, editor build, automation tests
D:\PHYSICA\scripts\Build-Physica.ps1 -Target Game   # packaged-game target, Development
D:\PHYSICA\scripts\Publish-Physica.ps1              # commit + push to github.com/skdreamdev-src/PHYSICA (D-015)
blender -b --factory-startup --python-exit-code 1 --python Art\Source\PH-REL-001_MassEnergyObservatory\model.py
```

## Latest results (2026-12-01)

| Check | Result | Evidence |
|---|---|---|
| Editor build | Pass, no warnings | `TestResults/test-20261201-050422` |
| Unreal automation tests `Physica.*` (headless) | **67 / 67 passed, 0 warnings** | same run, `automation/index.json` |
| Data-driven experiment tests (inside `DataDrivenTestsPass`) | 49 / 49 across 9 experiments | same run |
| Python tests (register validator, publish redaction) | 36 / 36 passed | `python -m unittest discover -s scripts/tests -t scripts`, 2026-12-01 |
| Handoff, register and ASCII-source checks | Pass | same run |
| Game target (`Physica.exe`), all ten modules | Pass, 112 s incremental, no warnings | `TestResults/build-20261201-045858` |
| Game target, **Shipping** | Pass, 49 s incremental, no warnings. `Physica.Showcase` is compiled out. The content catalog applies the release gate; the test module is excluded. Not packaged, not run (SM6 needs a GPU). | `TestResults/build-20261201-050051` |
| PH-REL-001 Blender build | Pass: 71 meshes, 32.5k triangles, 0 automated problems; previews inspected | `Art/Source/PH-REL-001_MassEnergyObservatory/validation.md` |
| PH-REL-001 Unreal import (headless) | Pass: 4 meshes match Blender (size, pivot, triangles, materials, collision, 5 sockets) | `TestResults/import-20261201-045511`; test `Physica.Assets.REL001.ImportMatchesBlenderReport` |
| Public publishing | **Working** since 2026-12-01: all branches pushed; a fresh clone matched both heads and passed the LFS check. The exporter now refuses to publish if any committed text file contains a redaction target. | `Artifacts/Logs/publish.log`; D-015 |
| **Visual review (simulated, D-017)** | Real engine on this PC's GPU (D3D11, shader model 5): 6 desktop shots and 3 simulated-headset stereo pairs, about 4 min per set. 12 findings: 3 fixed (pans, selected mark, button contrast), 2 confirmed OK, 7 open (VR legibility, decorative console controls, small-tilt visibility, glass material and others). | `Documentation/VISUAL_REVIEW.md`, `Documentation/VisualReview/2026-12-01/` |

## Backlog items

The Status column states exactly which part of each Definition of Done has evidence.

| ID | Task | Status | Evidence / what is missing |
|---|---|---|---|
| P0-001 – P0-004 | Audit, targets, toolchain, Git | Done (P0-002 open items) | Phase 0 docs; D-007 and D-008 are still open |
| P0-005 | Technical decision record | Written; awaiting owner review | `TECHNICAL_DECISIONS.md` |
| P0-006 | Science review workflow | Adopted for REL-001 and LES-REL-001 | `SCIENTIFIC_REVIEW_LOG.md`: 14 claims (5 lacking a source) and 1 visualization (V01), no reviewer yet |
| P1-001 – P1-006, P1-014, P1-015 | Foundation | Done (Phase 1) | See Phase 1 commits |
| P1-007 | Desktop interaction adapter | **Logic only** | `UPhysicaRayInteractorComponent`: picking rules and real line traces tested. Missing: Enhanced Input bindings, desktop test map, visual check. |
| P1-008 | OpenXR interaction adapter | **Logic only** | The same component takes a motion-controller aim pose. Missing: OpenXR plugin (not enabled), runtime, headset (D-006, D-007). |
| P1-009 | UI tokens | **Tokens and contrast rules** | `Physica.Presentation.Tokens.*`. Missing: review on a real display and in VR. |
| P1-010 | Captions and subtitles | **Logic only** | WebVTT parsing, timing, transcript, readability warnings. Missing: on-screen caption widget, size and contrast controls in UI. |
| P1-011 | Audio buses | **Logic and routing code** | Gain rules tested. Missing: Sound Class and Mix assets, listening test in a package (no audio device). |
| P1-012 | Voice playback | **Cue status only** | Narration lines are never "final" without recordings. Missing: audio, playback, caption sync (D-009). |
| P1-013 | VR comfort | **Rules only** | `Physica.XR.Comfort`. Missing: pawn integration and headset QA. |
| P2-001, P2-002 | Atrium blockout and art | Not started | Needs D-006 |
| P2-003 | Hero exhibit model | **Blockout v0.2, imported and rendered** | Scripted model and previews. The import is scripted and checked by a test against Blender's numbers: four meshes (the pans hang from hooks and stay upright, VIS-001) and a console-screen socket. Rendered in Unreal and inspected (D-017). Missing: final modelling, textures, LODs, and a check of materials and lighting on target hardware. |
| P2-004 | Mass-energy calculator | Code and tests done; science review pending | Phase 1 |
| P2-005 | Exhibit controls | **Built and rendered; VR legibility open** | `MakeExhibitPanelModel` is the one model behind both panels. `SPhysicaExhibitPanel` draws it: modes with fidelity labels, value entry, unit buttons, allowed range, Run/Reset, significant figures, status and results with the worked equation. On desktop it is a screen overlay; on the exhibit it is the console screen in the world (`UWidgetComponent` at the `ConsoleScreen` socket). Tested: the model (`Physica.Presentation.Exhibit.PanelModel`), the actor and the screen placement. Rendered and inspected (VISUAL_REVIEW.md). Missing: clicking through it in a running game (no input bindings yet), and VR legibility (VIS-005: the screen is too small for the full panel in a headset). |
| P2-006 | Result visualization | **Data mappings done; beam tilt drives the model** | Tested mappings: proportional scale, mass accounting, graph and beam tilt. The beam tilt is review item REL-001-V01. Missing: energy arc, carousel motion, rendering and Niagara. |
| P2-007 | Guided lesson | **Draft 0.1.0** | LES-REL-001 and glossary validated; runner walkthrough tested. Missing: physics and editorial review. |
| P2-008 – P2-010 | Audio, VFX, slice QA | Not started | Need D-006, D-009, D-010 |
| P4-001 | Science library | Started | Glossary with 7 terms |
| P3-01 – P3-08 | World production | **Calculation and draft data only** (D-016, proposed; ahead of the P2-010 gate) | One signature experiment per world: MEC-002, THM-001, EM-001, WAV-003, QM-001, REL-002, AST-001, NUC-002. Tests: 16 `Physica.Physics.World.*` plus each definition's data tests. Missing: science review (claims logged as Draft), environments, hero assets, lessons, audio, VFX, PC/VR QA, and the other experiments in each world document. |

## Acceptance matrix (planning/ACCEPTANCE_MATRIX.csv)

| Row | State |
|---|---|
| A-001 Clean build | Pass (editor and game target) |
| A-004 Asset records | Pass. No third-party assets; PH-REL-001 is original. |
| A-006 Fidelity, units, assumptions, tests | Data done; review record pending |
| A-007 1 g reference | **Pass** |
| A-008 Rest vs reaction energy | Code, data and lesson draft done (separate modes and functions, prediction and challenge). **Lesson review pending.** |
| A-011 Reduced effects keeps meaning | Supported by design: the visual mappings are data and the effects only decorate them. Not testable until effects exist. |
| A-013 Text scale, captions, contrast | The panel uses the tokens; its button contrast is tested and was checked in renders. The text-scale and high-contrast options exist in the widget but have no settings screen yet; captions are not on screen. |
| Others | Not started (need visual, audio, VR or packaged-build work) |

## Blockers and owner decisions

| Item | Topic | Blocks |
|---|---|---|
| D-006 | Development hardware | **Owner: no hardware (D-017).** Visual work proceeds with simulated review. Audio, headset comfort and performance stay unverifiable. |
| D-007 | Target headset | XR tuning, VR acceptance |
| D-008 | Commercial distribution | Final licence rules |
| D-009 / D-010 | Voice and music | Narration and score |
| Reviews | D-013, TECHNICAL_DECISIONS, science claims | Merge and release |
| **D-016** | World science before the slice gate | Keeping or removing the eight world experiments |

## Asset and audio provenance

- **Third-party files:** 0 assets and 0 audio files.
- **Original work:** PH-REL-001 (source, script and exports under `Art/Source`; Unreal assets under `Content/Art/Exhibits/REL001`, stored with Git LFS).

## Scientific limitations

- REL-001 and LES-REL-001 are `pending_review`.
- 5 of 14 REL-001 claims need a citable source (C02, C05, C09, C10, C11).
- The eight world experiments are `draft`. They have 19 claims logged, and 16 of them have no source yet (`SCIENTIFIC_REVIEW_LOG.md`).
- Known scope gaps against the world documents:
  - EM-001 has no lamps, switches or free-form circuits.
  - AST-001 is two-body, not N-body.

## Performance

No measurements, because there is no representative hardware.

## Known issues

- Packaged builds target SM6 and will not render on this machine's iGPU. Game-mode renders from the editor (shader model 5) work (D-017).
- VR: the console screen is too small for the whole panel in a headset (VIS-005), and its dials and buttons do nothing yet (VIS-006).
- JSON learner text is not yet part of localisation (P4-004).
- Pushing depends on two repository-local Git settings (credential helper and LFS access mode; D-015). They are not versioned, so a fresh clone needs them set again before it can publish.
- In Shipping, the content catalog withholds every experiment until science review approves it. The E=mc² exhibit therefore stays inactive in a Shipping build today, and logs why.
- The legacy FBX importer flips each socket by 180°. The exhibit uses socket positions only (`validation.md`).
- The imported materials are flat colours, not production materials.

## Manual actions for the owner

1. Decide D-006 to D-010.
2. Review D-013, D-015, **D-016**, `TECHNICAL_DECISIONS.md` and `SCIENTIFIC_REVIEW_LOG.md`, then merge `phase2/headless-slice`.
3. Optionally, move the repository to a short path (D-014).
4. Optionally (D-015), choose a licence for the public repository, and decide whether to rewrite history to change the commit author or remove one early folder-name comment.
