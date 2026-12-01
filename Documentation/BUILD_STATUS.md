# Build Status

**Updated:** 2026-12-01
**Milestone:** Phase 2, vertical slice, headless half: logic, data and content that can be built and tested without a GPU, speakers or headset (DECISIONS D-011).
**Branches:**
- Phase 1 is merged into `master` (merge commit `976bad3`).
- Phase 2 work is on `phase2/headless-slice`, not merged; it awaits owner review.

**Overall:** the engine-side logic of the E=mc² slice exists and is tested. One signature experiment per world now also has tested calculations and draft data (D-016, proposed). The slice logic covers calculation, exhibit session, lesson, captions, audio buses, interaction, comfort, UI tokens and visual mappings. The hero model blockout is imported into Unreal. Its import is checked against Blender. An exhibit actor assembles it and tilts its balance beam from the experiment result. A content catalog now loads all science data at startup and applies the release gate in Shipping. **Nothing has been seen in a running level, heard, or tried on a headset.** The development hardware decision (D-006) still blocks that.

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
| Editor build | Pass, no warnings | `TestResults/test-20261201-040247` |
| Unreal automation tests `Physica.*` (headless) | **67 / 67 passed, 0 warnings** | same run, `automation/index.json` |
| Data-driven experiment tests (inside `DataDrivenTestsPass`) | 49 / 49 across 9 experiments | same run |
| Python tests (register validator, publish redaction) | 36 / 36 passed | `python -m unittest discover -s scripts/tests -t scripts`, 2026-12-01 |
| Handoff, register and ASCII-source checks | Pass | same run |
| Game target (`Physica.exe`), all ten modules | Pass, 48 s incremental, no warnings | `TestResults/build-20261201-040345` |
| Game target, **Shipping** | Pass, 25 s incremental, no warnings. The content catalog applies the release gate; the test module is excluded. Not packaged, not run (SM6 needs a GPU). | `TestResults/build-20261201-040433` |
| PH-REL-001 Blender build | Pass: 71 meshes, 32.5k triangles, 0 automated problems; previews inspected | `Art/Source/PH-REL-001_MassEnergyObservatory/validation.md` |
| PH-REL-001 Unreal import (headless) | Pass: 3 meshes match Blender (size, pivot, triangles, materials, collision, sockets) | `TestResults/import-20261201-012806`; test `Physica.Assets.REL001.ImportMatchesBlenderReport` |
| Public publishing | **Working** since 2026-12-01: all branches pushed; a fresh clone matched both heads and passed the LFS check. The exporter now refuses to publish if any committed text file contains a redaction target. | `Artifacts/Logs/publish.log`; D-015 |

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
| P2-003 | Hero exhibit model | **Blockout v0.2, imported** | Scripted model and previews. The import is scripted and checked by a test against Blender's numbers: three meshes, with the carousel and beam on sockets. Missing: final modelling, textures, LODs, and a visual check in Unreal (needs D-006). |
| P2-004 | Mass-energy calculator | Code and tests done; science review pending | Phase 1 |
| P2-005 | Exhibit controls | **Logic, actor and panel model done; no widgets** | `FPhysicaExperimentSession` tests. `APhysicaMassEnergyExhibit` exposes mode, input, unit, significant figures, run and reset to Blueprints, and is tested in a world. `MakeExhibitPanelModel` (`PhysicaExhibitPanel.h`) is the one model the desktop panel and the VR console both draw: mode choices with fidelity labels, input rows (value, unit choices, bounds in the display unit, problem message), Run/Reset state, a status line, result rows and the substituted equation (`Physica.Presentation.Exhibit.PanelModel`). Missing: the UMG widgets that draw it, and checking them on a display and in VR (D-006). |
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
| A-013 Text scale, captions, contrast | Tokens and contrast rules exist; UI not built |
| Others | Not started (need visual, audio, VR or packaged-build work) |

## Blockers and owner decisions

| Item | Topic | Blocks |
|---|---|---|
| D-006 | Development hardware | All visual, audio and VR work |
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

- Packaged builds target SM6 and will not render on this machine's iGPU.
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
