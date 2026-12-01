# Build Status

**Updated:** 2026-12-01
**Milestone:** Phase 2, vertical slice, headless half: logic, data and content that can be built and tested without a GPU, speakers or headset (DECISIONS D-011).
**Branches:**
- Phase 1 is merged into `master` (merge commit `976bad3`).
- Phase 2 work is on `phase2/headless-slice`, not merged; it awaits owner review.

**Overall (updated later on 2026-12-01):** the E=mc² slice can now be **played on desktop**. The game starts on the slice map with a desktop visitor, and the exhibit's console dials and buttons, its desktop panel, its energy arc and its real Unreal materials all work and have been rendered and inspected without hardware (D-017; `VISUAL_REVIEW.md`, second review). Headset play, audio, final art and science review are still missing.

**To play it:** double-click `Play PHYSICA.bat` in the project folder.

**For visitors with no physics:**
- A **guided tour** beside the exhibit takes them through the lesson in plain words, with a "Do it for me" button on every action step.
- Every result is followed by **"What this means"**: the number in words, in kilowatt-hours, and as a light bulb's running time.

Two captioned videos are in `Documentation/Guide/`: E = mc² explained, and how to use the controls. The same steps are written out in `Documentation/HOW_TO_PLAY.md`.

**Earlier summary:** the engine-side logic of the E=mc² slice exists and is tested. One signature experiment per world now also has tested calculations and draft data (D-016, proposed). The slice logic covers calculation, exhibit session, lesson, captions, audio buses, interaction, comfort, UI tokens and visual mappings. The hero model blockout is imported into Unreal. Its import is checked against Blender. An exhibit actor assembles it and tilts its balance beam from the experiment result. A content catalog now loads all science data at startup and applies the release gate in Shipping. The exhibit panel exists as a widget: a desktop overlay and the console screen in the world, both drawn from one model. **The exhibit has now been seen running:** the owner chose no hardware and simulated visual review (D-017), so the real engine renders it on this PC, including simulated headset views (`VISUAL_REVIEW.md`). Nothing has been heard or tried on a real headset; comfort, frame rate and final lighting still need hardware.

---

## How to build, test and publish

Run everything through the short path `D:\PHYSICA` (D-014):

```powershell
D:\PHYSICA\scripts\Test-Physica.ps1                 # validators, Python tests, ASCII check, editor build, automation tests
D:\PHYSICA\scripts\Build-Physica.ps1 -Target Game   # packaged-game target, Development
D:\PHYSICA\scripts\Publish-Physica.ps1              # commit + push to github.com/skdreamdev-src/PHYSICA (D-015)
D:\PHYSICA\scripts\Import-ArtAsset.ps1 -Asset PH-REL-001_MassEnergyObservatory    # FBX -> Unreal
D:\PHYSICA\scripts\Build-ArtMaterials.ps1 -Asset PH-REL-001_MassEnergyObservatory # materials from data
D:\PHYSICA\scripts\Build-SliceMap.ps1                # the playable slice map
D:\PHYSICA\scripts\Capture-Showcase.ps1 [-Set desktop|vr|play|all] [-Offscreen]   # renders for visual review (D-017)
D:\PHYSICA\Play PHYSICA.bat                         # play on this PC (scripts\Play-Physica.ps1)
D:\PHYSICA\scripts\Record-Guide.ps1                 # re-record the video guide (Documentation\Guide)
blender -b --factory-startup --python-exit-code 1 --python Art\Source\PH-REL-001_MassEnergyObservatory\model.py
```

## Latest results (2026-12-01)

| Check | Result | Evidence |
|---|---|---|
| Editor build (11 modules, including the new `PhysicaEditor`) | Pass, no warnings | `TestResults/test-20261201-095912` |
| Unreal automation tests `Physica.*` (headless) | **77 / 77 passed, 0 warnings** (10 new: console controls, dial steps, exponents, arc segments, arc and carousel, materials, console text size, game setup, key bindings, visitor using the console) | same run, `automation/index.json` |
| Data-driven experiment tests (inside `DataDrivenTestsPass`) | 49 / 49 across 9 experiments | same run |
| Python tests (register validator, publish redaction, Blender/Unreal materials) | 38 / 38 passed | `python -m unittest discover -s scripts/tests -t scripts`, 2026-12-01 |
| Handoff, register and ASCII-source checks | Pass | same run |
| Game target (`Physica.exe`) | Pass, no warnings (the editor-only `PhysicaEditor` module is excluded) | `TestResults/build-20261201-094240` |
| Game target, **Shipping** | Pass, no warnings. `Physica.Showcase` is compiled out. The content catalog applies the release gate; the test module is excluded. Not packaged, not run (SM6 needs a GPU). | `TestResults/build-20261201-094325` |
| PH-REL-001 Blender build (v0.3) | Pass: 81 meshes, 32.6k triangles, 0 automated problems | `Art/Source/PH-REL-001_MassEnergyObservatory/validation.md` |
| PH-REL-001 Unreal import (headless) | Pass: 7 meshes match Blender (size, pivot, triangles, materials, collision, 35 sockets) | `TestResults/import-20261201-090733`; test `Physica.Assets.REL001.ImportMatchesBlenderReport` |
| Materials (headless) | Pass: 3 masters and 8 instances built from `unreal_materials.json`, values checked against Blender and the JSON | `TestResults/materials-20261201-090752`; `Physica.Assets.REL001.MaterialsMatchDefinitions` |
| Slice map (headless) | Pass: `L_REL001_Observatory` with exhibit, player start, review lighting and fixed exposure | `TestResults/slicemap-20261201-093223` |
| Public publishing | **Working** since 2026-12-01: all branches pushed; a fresh clone matched both heads and passed the LFS check. The exporter now refuses to publish if any committed text file contains a redaction target. | `Artifacts/Logs/publish.log`; D-015 |
| **Visual review (simulated, D-017)** | First review: 12 findings, 3 fixed then. **Second review:** 8 desktop shots, 4 simulated-headset stereo pairs and 3 play shots (the game from the visitor's view, Run pressed through the visitor's own ray), all on the slice map. 47 of 47 material slots on built materials. 14 findings fixed (console controls, arc, glass, exponents, buried screen, lighting and others). Open: VR text 0.88–0.98° (just under the ~1° aim), a jagged glass rim, small-tilt visibility and arc scale (science review), and one content question. | `Documentation/VISUAL_REVIEW.md`, `Documentation/VisualReview/2026-12-01/` and `2026-12-01b/` |

## Backlog items

The Status column states exactly which part of each Definition of Done has evidence.

| ID | Task | Status | Evidence / what is missing |
|---|---|---|---|
| P0-001 – P0-004 | Audit, targets, toolchain, Git | Done (P0-002 open items) | Phase 0 docs; D-007 and D-008 are still open |
| P0-005 | Technical decision record | Written; awaiting owner review | `TECHNICAL_DECISIONS.md` |
| P0-006 | Science review workflow | Adopted for REL-001 and LES-REL-001 | `SCIENTIFIC_REVIEW_LOG.md`: 18 claims (6 lacking a source) and 3 visualizations (V01 to V03), no reviewer yet |
| P1-001 – P1-006, P1-014, P1-015 | Foundation | Done (Phase 1) | See Phase 1 commits |
| P1-007 | Desktop interaction adapter | **Playable on desktop; rendered** | `APhysicaGameMode` (project default) with the visitor `APhysicaVisitorCharacter`: walking at 150 cm/s with eyes at 167 cm, Enhanced Input bindings for keyboard, mouse and gamepad, and a ray through the mouse cursor onto the exhibit's controls. `APhysicaPlayerController` shows the desktop panel near the exhibit and a hint naming what the control under the pointer does. The slice map `L_REL001_Observatory` (`scripts/Build-SliceMap.ps1`) is the default map. Tested: `Physica.Game.*` (bindings; the visitor's own ray presses Run and turns a dial). Rendered in play (`Capture-Showcase.ps1 -Set play`). Launcher `Play PHYSICA.bat`, checked by starting it and reading back the map, visitor and exhibit. Video guide recorded from the real game (`scripts/Record-Guide.ps1`: 13 captioned steps, every press through the visitor's own ray). Missing: hands-on play by a person, a rebinding screen, and the settings screen (text size, reduced motion). |
| P1-008 | OpenXR interaction adapter | **Logic only** | The same component takes a motion-controller aim pose. Missing: OpenXR plugin (not enabled), runtime, headset (D-006, D-007). |
| P1-009 | UI tokens | **Tokens and contrast rules** | `Physica.Presentation.Tokens.*`. Missing: review on a real display and in VR. |
| P1-010 | Captions and subtitles | **Logic only** | WebVTT parsing, timing, transcript, readability warnings. Missing: on-screen caption widget, size and contrast controls in UI. |
| P1-011 | Audio buses | **Logic and routing code** | Gain rules tested. Missing: Sound Class and Mix assets, listening test in a package (no audio device). |
| P1-012 | Voice playback | **Cue status only** | Narration lines are never "final" without recordings. Missing: audio, playback, caption sync (D-009). |
| P1-013 | VR comfort | **Rules only** | `Physica.XR.Comfort`. Missing: pawn integration and headset QA. |
| P2-001, P2-002 | Atrium blockout and art | Not started | Needs D-006 |
| P2-003 | Hero exhibit model | **Blockout v0.3 with built materials, imported and rendered** | Scripted model and previews. The import is scripted and checked by a test against Blender's numbers: seven meshes, 35 sockets; the arc segments, dials and buttons are separate so Unreal can light, turn and press them. Real Unreal materials are built from data (`scripts/Build-ArtMaterials.ps1`): translucent glass, emissive arc, PBR metals, ceramic and polymer, checked against Blender and against the JSON. Rendered in Unreal and inspected (D-017). Missing: final modelling, textures, LODs, and a check of materials and lighting on target hardware. |
| P2-004 | Mass-energy calculator | Code and tests done; science review pending | Phase 1 |
| P2-005 | Exhibit controls | **Built, playable on desktop, rendered** | `MakeExhibitPanelModel` is the one model behind both panels. `SPhysicaExhibitPanel` draws it in two layouts. On desktop it is a screen overlay with every control. On the console's 60 × 35 cm screen it is a large-text layout (VIS-005), and the console's own dials and buttons are the controls (`UPhysicaConsoleControlComponent`, VIS-006): mass (press for the next value), unit, mode, precision, Run and Reset. Powers of ten have raised exponents (VIS-007). Tested: the model, the controls through the interaction contract, and the visitor's own ray pressing Run (`Physica.Presentation.Exhibit.*`, `Physica.Game.VisitorUsesConsole`). Rendered and inspected (VISUAL_REVIEW.md). Missing: use by real people on desktop and in a headset. |
| P2-006 | Result visualization | **Beam, energy arc and carousel drive the model; rendered** | The beam tilts with the mass difference (REL-001-V01). The 24-segment energy arc lights in proportion to the energy result on a labelled scale, sweeping up after each run (REL-001-V02, `Physica.Presentation.Exhibit.EnergyArcAndCarousel`). The carousel turns one holder per sample change (REL-001-V03). Reduced motion applies changes at once. Missing: Niagara effects (the "calculating" sweep is the arc's own), the graph widget, and science review of V01 to V03. |
| P2-007 | Guided lesson | **Draft 0.1.0, playable as the guided tour** | LES-REL-001 and glossary validated; runner walkthrough tested. The lesson is shown in the game as the guided tour (`SPhysicaTourPanel`, `Physica::Presentation::MakeTourView`): a welcome, steps with "words to know" tiles, what to do now, "Do it for me" (lesson actions now list their values), questions with feedback, and the recap. Runs made with the console or the panel count. Tested: `Physica.Presentation.Tour.*`. Recorded in the explainer video. Missing: physics and editorial review, narration audio (D-009) and a VR version of the panel. |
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
- **Original work:**
  - PH-REL-001: source, script and exports under `Art/Source`; Unreal assets under `Content/Art/Exhibits/REL001`, stored with Git LFS.
  - The master materials (`Content/Art/Materials`) and the slice map (`Content/Maps`), generated by this repository's commandlets.
  - The map starts from the engine's own default template level and uses only engine content beyond that.

## Scientific limitations

- REL-001 and LES-REL-001 are `pending_review`.
- 6 of 18 REL-001 claims need a citable source (C02, C05, C09, C10, C11, C16). C15 to C18 are the new plain-language wording.
- The eight world experiments are `draft`. They have 19 claims logged, and 16 of them have no source yet (`SCIENTIFIC_REVIEW_LOG.md`).
- Known scope gaps against the world documents:
  - EM-001 has no lamps, switches or free-form circuits.
  - AST-001 is two-body, not N-body.

## Performance

No measurements, because there is no representative hardware.

## Known issues

- Packaged builds target SM6 and will not render on this machine's iGPU. Game-mode renders from the editor (shader model 5) work (D-017).
- JSON learner text is not yet part of localisation (P4-004).
- Pushing depends on two repository-local Git settings (credential helper and LFS access mode; D-015). They are not versioned, so a fresh clone needs them set again before it can publish.
- In Shipping, the content catalog withholds every experiment until science review approves it. The E=mc² exhibit therefore stays inactive in a Shipping build today, and logs why.
- The legacy FBX importer flips each socket by 180°. The exhibit uses socket positions only (`validation.md`).
- Materials are built from flat PBR values (no textures yet), and the slice map's lighting is a review setup, not final lighting (P2-001).
- VR console text measures 0.88–0.98° from simulated eyes, just under the ~1° aim (VIS-005); a headset check should decide whether to drop a result line or enlarge the screen further.
- In the slice map the arc gives each result its own scale, so it does not compare results (REL-001-V02, for the science reviewer).
- While the Remote Desktop session is disconnected, windowed captures block at start-up; use `Capture-Showcase.ps1 -Offscreen`.

## Manual actions for the owner

1. Decide D-006 to D-010.
2. Review D-013, D-015, **D-016**, `TECHNICAL_DECISIONS.md` and `SCIENTIFIC_REVIEW_LOG.md`, then merge `phase2/headless-slice`.
3. Optionally, move the repository to a short path (D-014).
4. Optionally (D-015), choose a licence for the public repository, and decide whether to rewrite history to change the commit author or remove one early folder-name comment.
