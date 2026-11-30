# Build Status

**Updated:** 2026-11-30
**Milestone:** Phase 1 foundation, headless-safe subset (DECISIONS D-011)
**Branch:** `phase1/foundation` was merged into `master` by the owner on 2026-11-30 (merge commit `976bad3`). The merged tree is identical to the tested branch tip `0f456e2`, so the results below apply to `master`.
**Overall:** the core foundation builds and its automated tests pass. **No visual, audio or VR work has started**, because development hardware is blocked (D-006). Nothing here is close to "complete".

---

## How to build and test

Run everything through the short path `D:\PHYSICA` (D-014):

```powershell
D:\PHYSICA\scripts\Test-Physica.ps1                 # validators, Python tests, editor build, automation tests
D:\PHYSICA\scripts\Build-Physica.ps1 -Target Game   # packaged-game target, Development
D:\PHYSICA\scripts\Build-Physica.ps1 -Clean         # rebuild from scratch
```

Results and logs are written to `D:\PHYSICA\TestResults\<kind>-<timestamp>\`, which Git ignores.

## Latest results (2026-11-30)

| Check | Result | Evidence |
|---|---|---|
| Editor build, from a clean `Intermediate`/`Binaries` | Pass, 73 s, no warnings | `TestResults/build-20261130-132511` |
| Game target (`Physica.exe`), Development | Pass, 72 s, no warnings. The science modules compiled with the `FPPrecise` PCH. | `TestResults/build-20261130-131954` |
| Unreal automation tests `Physica.*` (headless `-nullrhi`) | **28 / 28 passed, 0 warnings** | `TestResults/test-20261130-132810/automation/index.json` |
| Python register-validator unit tests | 29 / 29 passed | same run, `python_unittest.log` |
| `validate_handoff.py` | Pass | same run |
| `validate_asset_register.py` (both registers and the unregistered-file scan) | Pass; registers are empty | same run |
| Test-script guard: a filter matching no tests must fail | Fails as intended (exit 1) | `TestResults/test-20261130-131954` |

**REL-001 data tests**, run through the full data → model → physics path:

| Test | Outcome |
|---|---|
| `zero_mass_has_zero_rest_energy` | 0 J |
| `one_gram_rest_energy` | 8.98755178736818e13 J, difference 0 |
| `doubling_mass_doubles_rest_energy` | difference 0 |
| `maximum_exhibit_mass` | 1000 kg, difference 0 |
| `negative_mass_rejected` | rejected: `below_minimum` |
| `mass_above_exhibit_range_rejected` | rejected: `above_maximum` |
| `illustrative_mass_defect` | E_release difference 3.9e-3 J on 8.99e12 J (relative 4e-16) |
| `equal_masses_release_nothing` | 0 J |
| `final_mass_above_initial_rejected` | rejected: `final_mass_exceeds_initial` |

## Backlog items

The Status column states exactly which part of each Definition of Done has evidence.

| ID | Task | Status | Evidence / what is missing |
|---|---|---|---|
| P0-001 | Environment audit | Done | `ENVIRONMENT_AUDIT.md`, commit `9e4caa0` |
| P0-002 | Deployment targets | **Open items** | Headset (D-007) and commercial intent (D-008) not decided |
| P0-003 | Toolchain lock | Done | D-001, D-002, D-003 approved; enforced by `scripts/PhysicaEnv.ps1` |
| P0-004 | Git repository | Done | `.gitattributes` (LFS), `.gitignore`, branch policy in D-004, commits `e0d92a0` → |
| P0-005 | Technical decision record | **Written, awaiting owner review** | `TECHNICAL_DECISIONS.md` |
| P0-006 | Science source/review workflow | Template adopted for REL-001 | `SCIENTIFIC_REVIEW_LOG.md`. Two claims lack a source; no reviewer yet. |
| P1-001 | Create Unreal project | Done for building and headless open | Builds and opens headless (each test run loads it). **GUI editor open not verified** on this machine (D-006). |
| P1-002 | C++ build pipeline | Done | Clean editor build and game-target build; `Build-Physica.ps1` |
| P1-003 | Core module | Done | `Physica.Core.Constants/Units/Ids/Format.*` pass |
| P1-004 | Data-driven experiment definitions | Done | `Physica.Experiments.Validation.*`: 27 broken definitions (25 table cases, truncated JSON, the handoff's old format) each reported at the right JSON path; live data loads with no issues |
| P1-005 | Save system | Done | `Physica.Core.Save.*`: round trip, rejection, migration chain (test steps), sanitise, crash-safe store with backup |
| P1-006 | Interactable interface | Done | `Physica.Interaction.Driver.*`: test object responds through the interface |
| P1-014 | Asset manifest validator | Done | 29 Python tests, including incomplete records and unregistered files |
| P1-015 | Test framework / local command | Done (local) | `Test-Physica.ps1`. There is no CI server because no remote is configured. |
| P2-004 | Mass-energy calculator | Code and tests done; **science review pending** | `Physica.Physics.MassEnergy.*` and 9 data tests. A physics reviewer must still approve (SCIENTIFIC_REVIEW_LOG). |

**Held by D-006** (no GPU, monitor, speakers or headset): P1-007, P1-008, P1-009, P1-010, P1-011, P1-012, P1-013, and everything in P2 except P2-004.

## Acceptance matrix (planning/ACCEPTANCE_MATRIX.csv)

| Row | State |
|---|---|
| A-001 Clean build on the approved engine | **Pass** for build; "project opens" verified headless only |
| A-004 Third-party asset records | Pass (vacuously): no third-party assets yet |
| A-006 Fidelity, units, assumptions and tests per experiment | Data side done for REL-001; **review record pending**, so not passed |
| A-007 1 g reference within tolerance | **Pass**: C++ test to relative 1e-15; data test to 1e-12 (actual difference 0) |
| A-008 Rest energy distinguished from reaction energy | Data and code side done (separate modes, labels and functions). **Lesson review checklist not started** (lesson not written). |
| A-002, A-003, A-005, A-009 to A-015 | Not started: they need visual, audio, VR or packaged-build work |

## Blockers and owner decisions

| Decision | Topic | Blocks |
|---|---|---|
| D-006 | Development hardware | All visual, audio and VR work |
| D-007 | Target headset | XR tuning and VR acceptance |
| D-008 | Commercial distribution | Final licence rules (interim rule in force) |
| D-009 | Narration voice source | A-010 |
| D-010 | Music source | Final music |
| D-013 | Experiment schema v2 | **Please review** (in use; reversible) |
| P0-005 | TECHNICAL_DECISIONS.md | **Please review** |

## Asset and audio provenance

- 0 third-party assets and 0 audio files in the project.
- Both registers are empty and valid.
- No unregistered files exist in the `ThirdParty` folders.

## Scientific limitations

- REL-001 is `pending_review`. Two claims (C02 and C05) still need a citable source beyond the handoff's NIST/BIPM constant links.
- The lesson script, scale comparisons and captions do not exist yet, so none of them has been reviewed.

## Performance

No measurements. This machine (Intel UHD 630, SM5 only, Remote Desktop) is not representative of any target (ENVIRONMENT_AUDIT §4.2).

## Known issues

- A packaged build targets SM6 and will **not render on this machine's iGPU** (TECHNICAL_DECISIONS §6).
- In Phase 0, a D3D12 editor launch over Remote Desktop did not exit after `Quit`. This has not been retested; headless test runs exit cleanly.
- JSON learner text is not yet part of localisation (P4-004).
- `config/experiments/e_mc2_mass_energy.json` is invalid under its own schema. It is kept as a record; see D-013.

## Manual actions for the owner

1. Decide D-006 to D-010.
2. Review D-013 and `TECHNICAL_DECISIONS.md`.
3. Optionally, move the repository to a short path instead of using the `D:\PHYSICA` junction (D-014).
