# Build Status

**Updated:** 2026-11-30
**Milestone:** Phase 2, vertical slice, headless half: logic, data and content that can be built and tested without a GPU, speakers or headset (DECISIONS D-011).
**Branches:**
- Phase 1 is merged into `master` (merge commit `976bad3`).
- Phase 2 work is on `phase2/headless-slice`, not merged; it awaits owner review.

**Overall:** the engine-side logic of the E=mc² slice exists and is tested. One signature experiment per world now also has tested calculations and draft data (D-016, proposed). The slice logic covers calculation, exhibit session, lesson, captions, audio buses, interaction, comfort, UI tokens and visual mappings. A detailed blockout of the hero model exists. **Nothing has been seen in a running level, heard, or tried on a headset.** The development hardware decision (D-006) still blocks that.

---

## How to build, test and publish

Run everything through the short path `D:\PHYSICA` (D-014):

```powershell
D:\PHYSICA\scripts\Test-Physica.ps1                 # validators, Python tests, ASCII check, editor build, automation tests
D:\PHYSICA\scripts\Build-Physica.ps1 -Target Game   # packaged-game target, Development
D:\PHYSICA\scripts\Publish-Physica.ps1              # commit + push to github.com/skdreamdev-src/PHYSICA (D-015)
blender -b --factory-startup --python-exit-code 1 --python Art\Source\PH-REL-001_MassEnergyObservatory\model.py
```

## Latest results (2026-11-30)

| Check | Result | Evidence |
|---|---|---|
| Editor build | Pass, no warnings | `TestResults/test-20261130-181628` |
| Unreal automation tests `Physica.*` (headless) | **60 / 60 passed, 0 warnings** | same run, `automation/index.json` |
| Data-driven experiment tests (inside `DataDrivenTestsPass`) | 49 / 49 across 9 experiments | same run |
| Python register-validator tests | 29 / 29 passed | `TestResults/test-20261130-181118` |
| Handoff, register and ASCII-source checks | Pass | same run |
| Game target (`Physica.exe`), all ten modules | Pass, 37 s incremental, no warnings | `TestResults/build-20261130-181230` |
| Game target, **Shipping** | Pass, 102 s, no warnings. The release gate compiles in; the test module is excluded. Not packaged, not run (SM6 needs a GPU). | `TestResults/build-20261130-181722` |
| PH-REL-001 Blender build | Pass: 71 meshes, 32.5k triangles, 0 automated problems; previews inspected | `Art/Source/PH-REL-001_MassEnergyObservatory/validation.md` |
| Public publishing | **Blocked**: push authentication (see "Blockers") | `Artifacts/Logs/publish.log` |

## Backlog items

The Status column states exactly which part of each Definition of Done has evidence.

| ID | Task | Status | Evidence / what is missing |
|---|---|---|---|
| P0-001 – P0-004 | Audit, targets, toolchain, Git | Done (P0-002 open items) | Phase 0 docs; D-007 and D-008 are still open |
| P0-005 | Technical decision record | Written; awaiting owner review | `TECHNICAL_DECISIONS.md` |
| P0-006 | Science review workflow | Adopted for REL-001 and LES-REL-001 | `SCIENTIFIC_REVIEW_LOG.md`: 14 claims, 5 lacking a source, no reviewer yet |
| P1-001 – P1-006, P1-014, P1-015 | Foundation | Done (Phase 1) | See Phase 1 commits |
| P1-007 | Desktop interaction adapter | **Logic only** | `UPhysicaRayInteractorComponent`: picking rules and real line traces tested. Missing: Enhanced Input bindings, desktop test map, visual check. |
| P1-008 | OpenXR interaction adapter | **Logic only** | The same component takes a motion-controller aim pose. Missing: OpenXR plugin (not enabled), runtime, headset (D-006, D-007). |
| P1-009 | UI tokens | **Tokens and contrast rules** | `Physica.Presentation.Tokens.*`. Missing: review on a real display and in VR. |
| P1-010 | Captions and subtitles | **Logic only** | WebVTT parsing, timing, transcript, readability warnings. Missing: on-screen caption widget, size and contrast controls in UI. |
| P1-011 | Audio buses | **Logic and routing code** | Gain rules tested. Missing: Sound Class and Mix assets, listening test in a package (no audio device). |
| P1-012 | Voice playback | **Cue status only** | Narration lines are never "final" without recordings. Missing: audio, playback, caption sync (D-009). |
| P1-013 | VR comfort | **Rules only** | `Physica.XR.Comfort`. Missing: pawn integration and headset QA. |
| P2-001, P2-002 | Atrium blockout and art | Not started | Needs D-006 |
| P2-003 | Hero exhibit model | **Blockout v0.2** | Scripted model, exports, previews, validation. Missing: final modelling, textures, LODs, Unreal import inspection. |
| P2-004 | Mass-energy calculator | Code and tests done; science review pending | Phase 1 |
| P2-005 | Exhibit controls | **Session logic done** | `FPhysicaExperimentSession` tests. Missing: desktop panel and VR console UI. |
| P2-006 | Result visualization | **Data mappings done** | Proportional scale, mass accounting and graph tests prove the visuals match the computed data. Missing: rendering and Niagara. |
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
| **D-015 publishing** | GitHub credentials | Every push. Either re-authenticate the GitHub CLI as `skdreamdev-src`, or approve using the stored credential. |
| Reviews | D-013, TECHNICAL_DECISIONS, science claims | Merge and release |
| **D-016** | World science before the slice gate | Keeping or removing the eight world experiments |

## Asset and audio provenance

- **Third-party files:** 0 assets and 0 audio files.
- **Original work:** PH-REL-001 (source, script and exports under `Art/Source`).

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
- Auto-publish snapshots are being committed locally after every turn (the Stop hook now runs), but none has been pushed (D-015).
- The release gate exists and is tested, but nothing calls it yet: the content subsystem that would call it in Shipping is not written.

## Manual actions for the owner

1. **Fix GitHub authentication** for `skdreamdev-src` (D-015), so the hook and the daily task can push.
2. Decide D-006 to D-010.
3. Review D-013, D-015, **D-016**, `TECHNICAL_DECISIONS.md` and `SCIENTIFIC_REVIEW_LOG.md`, then merge `phase2/headless-slice`.
4. Optionally, move the repository to a short path (D-014).
