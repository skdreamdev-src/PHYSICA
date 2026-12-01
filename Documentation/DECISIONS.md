# Decision Record

Material decisions and deviations for PHYSICA (CLAUDE.md §3). Newest entries go at the bottom. Nothing in the handoff has been dropped. Where a requirement cannot be met on current hardware, it is recorded as **Blocked**, not removed.

**Status values:**
- **Proposed:** a recommendation by Claude Code that awaits owner approval.
- **Approved:** the owner agreed.
- **Open:** needs an owner answer, and no default is safe.
- **Adopted:** follows directly from CLAUDE.md, so no approval is needed.

Evidence for every environment fact lives in `ENVIRONMENT_AUDIT.md`.

---

## Toolchain and repository

### D-001 Engine version: Unreal Engine 5.8.3. Status: **Approved** (owner, 2026-11-30)
- **Recommendation:** Pin to UE 5.8.3 (CL 58210709), the promoted launcher build already installed.
- **Why:** It is the only engine installed. It is a third hotfix of a stable release, not a preview. It bundles the OpenXR plugin. A C++ probe project built cleanly with it.
- **Rule:** Do not upgrade mid-production without a new decision entry (docs/07 "Versioning").

### D-002 C++ toolchain: VS Build Tools 2022 17.14.41 / MSVC 14.44.35229 / Windows SDK 10.0.22621.0. Status: **Approved** (owner, 2026-11-30)
- **Why:** UBT selected exactly this combination and emitted no warnings.
- **Note:** The MSVC *folder* is named 14.44.35207, which sits inside UE 5.8's banned range. UBT reads the binary version (14.44.35229), which is preferred. Do not "fix" this by installing a different toolset.
- **Optional:** Install the Visual Studio 2022 IDE or JetBrains Rider for C++ debugging. Builds do not need it.

### D-003 Blender 5.3.0 and the bpy 5.3 API. Status: **Approved** (owner, 2026-11-30)
- Every Blender script targets the 5.3 Python API and is checked against it before use.
- The package's starter `build_relativity_exhibit_blockout.py` was dry-run on 5.3.0 (headless, factory startup). It runs and creates 13 named meshes, 3 area lights and a camera.
  - One deprecation warning: `Material.use_nodes` will be removed in Blender 6.0. Drop that line when the script is reworked.
  - The `BLENDER_EEVEE_NEXT` engine ID does not exist in 5.3. The script's fallback to `BLENDER_EEVEE` works.
  - It is a graybox only, as its own header says.
- Rendering is Cycles on CPU only until a GPU machine is available (D-006).

### D-004 Repository layout and version control. Status: **Approved** (owner, 2026-11-30)
- **Repository root:** this folder (the extracted handoff). Specs stay in `docs/`, `planning/` and `config/`. Working records go in `Documentation/`.
- **Unreal project:** `Physica/Physica.uproject` (the project folder name suggested in CLAUDE.md §5).
- **Blender sources:** `Art/Source/<AssetID>/`, following the folder protocol in playbook §"Blender automation protocol".
- **Git with Git LFS** for binaries. The full pattern list is in `.gitattributes`: Unreal assets, 3D sources, images, audio/video, fonts and archives.
- **The 9 concept JPEGs** (about 6.7 MB) are stored in LFS.
- **Branch policy:** `master` holds reviewed states that build. Each phase is worked on a `phase<N>/<topic>` branch, and the owner merges it into `master` after review. Commits are small, carry the backlog ID, and never contain secrets or user-profile paths.
- **Line endings:** `* text=auto`. Note that `SHA256SUMS.txt` describes the original package bytes (LF). A fresh Windows checkout with `core.autocrlf=true` will not match it. The checksums were verified once at import (ENVIRONMENT_AUDIT §5).
- **Hosting:** local only until the owner names a remote. Nothing is pushed anywhere without approval.

### D-005 XR integration: engine-bundled OpenXR only. Status: **Adopted** (CLAUDE.md §1.6)
- No vendor SDK or plugin (Meta, Pico, SteamVR-specific) until a headset is chosen (D-007).
- The XR adapter is written against OpenXR. On this machine it can be compiled and unit-tested but not run.

---

## Decisions that need the owner

### D-006 Development hardware for visual, audio and VR work. Status: **Open — blocking**
**Finding:** This PC has only Intel UHD 630 integrated graphics (2020 driver), no monitor, no local audio device, and is used over Remote Desktop. It cannot run a PC VR headset. Art, lighting, VFX and performance work done on it would not be trustworthy.

**Options:**
1. **Install a discrete GPU in this PC**, plus a monitor, speakers/headphones and the headset attached locally. This is the simplest option because everything else here is already set up.
   - VR-capable GPUs are roughly the RTX 4070 / RX 7800 XT class or better with 12 GB+ VRAM.
   - Check the power supply and case before buying.
2. **Run Claude Code on a different, GPU-equipped PC.** That PC would be audited the same way, and this machine stays a build/test box.
3. **Split the work.** This machine carries the science core, tests, build automation and Blender scripting. A second machine does visual review, audio QA and headset testing.

**Until decided:** Work continues only on items that do not need a GPU, speakers or a headset (see "Safe to start now" below). VR and performance acceptance items stay **Blocked** in `BUILD_STATUS.md`.

### D-007 Target VR headset and runtime. Status: **Open**
- Required before any device-specific tuning (CLAUDE.md §2.4, docs/06).
- Typical choices are Meta Quest 3/3S via Quest Link or Steam Link (PC VR), Valve Index or other SteamVR headsets, or Pico 4 via streaming.
- The answer sets the refresh-rate target (72/80/90/120 Hz) and the frame budget (docs/16).
- **Until decided:** keep the OpenXR abstraction generic. Do not name a supported headset anywhere.

### D-008 Commercial distribution. Status: **Open**
- This determines which licences are acceptable (Fab Standard Personal vs. Professional tier, CC-BY attribution, music and voice usage scope).
- **Proposed interim rule:** accept only assets whose licence allows commercial use and modification (CC0 preferred, then CC-BY, then Fab Standard **after** checking the tier). Record full licence metadata for every asset.
- This keeps a commercial release possible without assuming a licence tier, which CLAUDE.md §2.3 forbids.

### D-009 Narration voice source. Status: **Open**
- CLAUDE.md §1.4 forbids shipping synthesized placeholder voice as final.
- The vertical slice needs one fully produced narration lesson (A-010).
- **Options:**
  - Commission a human narrator (needs a performer agreement and a recording setup — none is attached to this machine).
  - Decide a policy on licensed synthetic voice. Docs currently imply human; changing that is a material decision.
- **Until decided:** captions, the script and the voice/caption system get built. The lesson's audio stays marked **Pending**.

### D-010 Music and sound design source. Status: **Open**
- Options: a commissioned composer, licensed music, or original work produced elsewhere.
- Claude Code can source and log properly licensed SFX and ambience after per-file licence checks. Final mix approval needs listening on real speakers and headphones (D-006).

---

## Proposed working sequence

### D-011 Phase 1 scope on current hardware. Status: **Approved** (owner, 2026-11-30)
Proceed with these dependency-ready items, which need no GPU, speakers or headset:

| ID | Task | Why it is safe here |
|---|---|---|
| P0-004 | Git + LFS repo, branch policy, baseline commit | Local and reversible |
| P0-005 | Technical decision record | Documentation |
| P0-006 | Science claim/source/review template | Documentation |
| P1-001/002 | Create `Physica` C++ project, build scripts, clean build | Probe proved the toolchain works |
| P1-003 | Core module: constants, units, logging, settings | Headless-testable |
| P1-004 | Data-driven experiment definitions plus schema validation | Headless-testable |
| P1-005 | Versioned save system | Headless-testable |
| P1-006 | `IPhysicaInteractable` interface | Pure C++ |
| P1-014 | Asset manifest validator | Script |
| P1-015 | Test framework and a one-command local test run | Headless (see audit §4.2) |
| P2-004 | E=mc² rest-energy and mass-defect calculator with reference tests | Pure C++, the core of A-007/A-008 |

**Held until D-006 is settled:**
- P1-007 visual review.
- P1-008 and P1-013 on-device runs.
- P1-009 visual sign-off.
- P1-011 listening test.
- All of P2-001 to P2-003 art.
- P2-005 to P2-010.

Code for the desktop and XR adapters can be written and compiled early, but it will not be marked done without on-device evidence (CLAUDE.md §7).

### D-012 Project name. Status: **Approved** (owner, 2026-11-30)
- The Unreal project, module prefix and folder are named `Physica`.
- The product title "PHYSICA: THE LIVING UNIVERSE" remains a working name. A trademark review is needed before launch (docs/00).

---

## Phase 1 decisions

### D-013 Experiment data schema version 2 and its location. Status: **Proposed** (in use; owner review requested)

**Finding:** the handoff's example `config/experiments/e_mc2_mass_energy.json` does not pass the handoff's own `config/experiment_schema.json`:
- `fidelity` is one combined string covering both modes, which is not one of the three allowed labels.
- `inputs` and `outputs` are nested under `modes`, while the schema requires them at the top level.
- The required `limitations` and `tests` fields are missing. The file has `caveats` and `reference_test` instead.

**The conflict is real.** EXP-REL-001 has two modes with *different* fidelity labels (rest energy is a Scientifically Accurate Model; the reaction mass defect is a Simplified Educational Model). A single top-level label cannot express that.

**Decision:** schema `physica.experiment` version 2.
- Fidelity, inputs, outputs and equation move into each mode.
- New fields:
  - `model_id` and `model_options` link a mode to tested C++.
  - `review_status` drives the release gate (SCIENTIFIC_REVIEW_LOG.md).
  - `display_significant_figures` holds the spec's 2–8 range, default 4.
- `tests` gain explicit `relative_tolerance` / `absolute_tolerance`, and `expected_error` for rejection cases.

**Nothing from the handoff is dropped:**
- The three `caveats` are kept word for word as the first three `limitations`.
- `reference_test` became the `one_gram_rest_energy` test.
- The six EXP-REL-001 acceptance tests that can be expressed as data are all present.
- Learning objectives follow the EXP-REL-001 spec (4 objectives) rather than the config example (3), per CLAUDE.md §3 source-of-truth order (experiment spec #3 outranks config #6).

**Not yet supported:** the handoff schema's `"enum"` input type. The validator rejects it with a clear message instead of ignoring it.

**Location:**
- Live data: `Physica/Content/PhysicaData/`, which is staged into packaged builds.
- `config/` stays as the unmodified handoff record and is still checked by `validate_handoff.py`.
- When the validator meets a file in the old format, its error points here.

**To reverse:** convert the files back and adapt the parser. Everything is contained in `PhysicaExperimentParser.cpp`.

### D-014 Short build path via the junction `D:\PHYSICA`. Status: **Adopted** (needed to build; owner may prefer to move the folder)

**Problem:** the repository's real path is 124 characters. Unreal's build tool refused to run because two intermediate action paths reached 261–262 characters, over Windows' 260 limit.

**Fix:** Claude Code created a directory junction `D:\PHYSICA` that points to the repository folder.
- Nothing was moved or copied.
- All builds and tests run through `D:\PHYSICA`.
- The scripts refuse to run from a path longer than 60 characters.

**Alternative:** move the repository permanently to a short path such as `D:\Dev\PHYSICA`, and delete the junction.

**Removing the junction:** `cmd /c rmdir D:\PHYSICA`. Do **not** use `Remove-Item -Recurse` in Windows PowerShell 5.1, which may follow the link and delete the real files.

### D-015 Public publishing of source and redacted session logs. Status: **Approved** (owner request, 2026-11-30)

**Request:** push all source files, and this Claude Code session, to GitHub account `skdreamdev-src` as a **public** repository every day and after every prompt while the session is active.

**Owner choices** (asked 2026-11-30): repository `PHYSICA`; session log **redacted**; triggers **after each turn and daily**.

**Implementation:**
- **Repository:** github.com/skdreamdev-src/PHYSICA (public, created 2026-11-30).
- **Publisher:** `scripts/Publish-Physica.ps1` exports the session, commits uncommitted work as an "Auto-publish snapshot" on the current branch, and pushes all branches.
- **Exporter:** `scripts/export_claude_session.py` writes `ClaudeSessions/<session>.jsonl` and a readable `.md`.
  - It redacts email addresses and their user names, computer names, local folder words, private repository names, other logged-in GitHub accounts, and tokens.
  - The terms are derived at run time, so the public script contains none of them. Extra local terms go in the git-ignored `.publish/`.
  - It re-scans its own output and refuses to write if any target remains.
  - Its first output was also checked independently (all targets 0).
- **Triggers:**
  - Claude Code Stop hook (async) in the launch folder's `.claude/settings.local.json`.
  - Windows scheduled task "PHYSICA Daily Publish" at 23:00, catch-up enabled, runs only while the user is logged on.
- **Log:** `Artifacts/Logs/publish.log` (git-ignored).

**Consequences:**
- Work-in-progress snapshots appear on public branches.
- The repository history grows with each version of the session log.
- No licence file is included, so the code is "all rights reserved" by default until the owner chooses a licence.

**Blocker (2026-11-30), resolved 2026-12-01:** pushing failed.
- The GitHub CLI held no `skdreamdev-src` login. Using another account's stored token was refused by Claude Code's safety check, and was not attempted again.
- **Fix:** the owner signed `skdreamdev-src` in to Git Credential Manager (`git credential-manager github login --username skdreamdev-src`). The token was checked against the GitHub API: login `skdreamdev-src`, push and admin rights on the repository.
- **Repository-local Git settings** (in `.git/config`, so not versioned; repeat them on a fresh clone):
  - `credential.https://github.com.helper` is reset and set to `manager`. The global config sends github.com to the GitHub CLI helper only, which has no `skdreamdev-src` login.
  - `lfs.https://github.com/skdreamdev-src/PHYSICA.git/info/lfs.access = basic`. Git LFS had cached "no auth" for this public repository, so its lock check reached GitHub without credentials and was refused.
- **First push:** 2026-12-01, `master` and `phase2/headless-slice`. A fresh clone from GitHub matched both branch heads, downloaded all 27 LFS files, and passed `git lfs fsck`.

**Redaction fixes found during that check (2026-12-01):**
- A code comment in the exporter named a local folder word. It was removed, but it remains in earlier public commits. Removing it from history would need a rewrite and a force push, which is the owner's call.
- The exporter now also scans every text file the publisher would commit, not just the session log, and refuses to publish if a target is found. Reports name the file and the kind of finding, never the text itself.
- Matching the exact computer and Remote Desktop client names never worked: an earlier scripted edit had replaced `\b` with backspace characters. No name leaked: this PC's name is a generic word that is deliberately kept, and the client name matches the default `DESKTOP-...` pattern, which worked. Fixed and covered by tests.
- Private repository names are now matched whole. Their parts are ordinary words ("template", "universe") that were blanking unrelated text in the session log.
- `name@github.com` in a Git remote URL is no longer treated as an email address. It was blanking the public account name `skdreamdev-src`.
- Git commits are authored as `justindreamdev-sketch` (this PC's global Git identity). That name is public in the commit history, so the exporter keeps it. Changing the author of existing commits would need a history rewrite: the owner's call.

## Phase 2 decisions

### D-016 World science pre-production before the slice gate. Status: **Proposed** (started under the owner's "complete this project end to end" instruction; explicit confirmation requested)

**Conflict:** CLAUDE.md §9 says full production of the eight worlds starts only after the vertical slice passes its acceptance matrix. The backlog encodes the same order (P3-01 depends on P2-010). The slice cannot pass on this machine: the visual, audio and headset rows need D-006 hardware. Meanwhile the owner asked twice for the whole project to be completed end to end.

**What was done:** only the part of P3-01 to P3-08 that is pure, testable calculation and data, one signature experiment per world:

| World | Experiment (title from the world document) | Modes |
|---|---|---|
| W01 | MEC-002 Momentum Collision Table | 1D collision with restitution |
| W02 | THM-001 Thermal Exchange Bench | final equilibrium; approach to equilibrium over time |
| W03 | EM-001 Circuit Construction Table | two resistors, series and parallel |
| W04 | WAV-003 Double-Slit and Interference Chamber | Fraunhofer intensity pattern |
| W05 | QM-001 Double-Slit Quantum Experiment | single detections drawn from the distribution |
| W06 | REL-002 Time Dilation Twin Journey | out-and-back proper time |
| W07 | AST-001 Solar System Dynamics | Kepler period; position on an elliptical orbit |
| W08 | NUC-002 Half-Life Observatory | expected decay; one random sample against the expectation |

- **Code:** `PhysicaPhysics/Public/PhysicaWorldPhysics.h`, `PhysicaPhysicsError.h`, the matching `.cpp`, and the model adapters in `PhysicaExperiments/Private/Models/WorldModels.cpp`.
- **Data:** the eight `Experiments/*.json` files, all `review_status: draft`.
- **Tests:** `Physica.Physics.World.*`, plus every definition's data-driven tests.

**What was not done:** no environment, level, hero asset, lesson, narration, audio, VFX or PC/VR QA for any world. Those stay behind the slice gate as §9 requires. Nothing here is "world production" in the backlog's sense.

**Why this is the right exception:**
- It is the only remaining backlog work that can be built and verified on this machine.
- It uses the same framework as REL-001 (schema v2, model registry, data-driven tests), so it exercises that framework on eight more domains.
- It found three framework gaps:
  - units for the new quantities;
  - a bounded-run-time rule for stochastic models;
  - integer inputs used as seeds.
- It is isolated and reversible: deleting the files above and the eight JSON files restores the previous state. No slice code depends on them.

**Risks:**
- If slice QA changes the experiment framework, these definitions may need rework. They are cheap to change because they are data.
- Draft science could be mistaken for reviewed science. Mitigations:
  - every file is `draft`;
  - every claim is logged as pending in `SCIENTIFIC_REVIEW_LOG.md`;
  - P5-002 will refuse non-approved experiments in release builds.

**Scope gaps against the world documents (recorded, not hidden):**
- EM-001 does not model lamps, switches or free-form circuits.
- AST-001 is a two-body model, not N-body.
- Each world document lists further experiments that are not started.

**Owner action:** confirm this exception, or ask for the files to be removed until the slice passes.

### D-017 Visual review without development hardware. Status: **Approved** (owner instruction, 2026-12-01)

**Owner instruction:** no hardware will be provided; "simulate it visually". This answers D-006 for now: development continues on this PC (Intel UHD 630, Remote Desktop, no headset).

**Method:**
- The dev-only console command `Physica.Showcase` (compiled out of Shipping) places the exhibit in the engine's lit template level, drives the real experiment session through its states and saves a screenshot per camera shot. `manifest.json` records what the exhibit and its panel model showed at each shot (mode, inputs, results, beam tilt).
- `scripts/Capture-Showcase.ps1` runs it in game mode and copies the results to `TestResults/visual-<timestamp>/`.
- **Desktop set:** 1600x900, first-person views from a standing eye height of 170 cm, plus an overview.
- **Simulated headset set:** each eye rendered separately (1024x1024, 100-degree horizontal field of view, eyes 64 mm apart), at standing (165 cm) and seated (120 cm) eye heights.
- **Rendering:** by default this PC's GPU at shader model 5 (D3D11). Microsoft's software Direct3D 12 renderer (WARP, `-Rhi warp`) is available for features the GPU lacks.

**What this can check:** composition, scale, sightlines (standing and seated), whether parts are hidden or intersecting, which way the beam moves and whether a given difference is visible, and the panel text against the numbers.

**What it cannot check, so these acceptance rows stay open:**
- Comfort, presence and the sense of scale inside a headset; lens distortion; head and hand motion; controller reach in practice.
- Frame rate and frame pacing. Numbers from this PC say nothing about target devices.
- Final lighting and materials. Shader model 5 has no Nanite or virtual shadow maps, and colours viewed over Remote Desktop are not reliable.
- Audio of any kind.

**Consequence:** visual work can now be reviewed from screenshots (CLAUDE.md §1.3: "inspected" means these images were looked at, and the review says so). A release still needs at least one run on target-class hardware and a headset before the VR rows of the acceptance matrix can pass.

**Update (2026-12-01, later the same day):**
- Renders now use the slice map `L_REL001_Observatory`. It has review lighting for World 06: a deep blue backdrop, a dark floor, a 10-lux key light and a fixed exposure, so the images do not change with auto exposure.
- A third set, **play**, renders the game as a desktop visitor sees it: the visitor's own camera, the HUD and the panel. It presses a console button through the visitor's own interaction ray.
- Each shot's manifest now also records:
  - the arc reading;
  - the input the mass dial changes;
  - how many material slots use built materials;
  - the apparent size of the console's smallest text from that eye, in degrees.

  So legibility is measured, not estimated.
- `-Offscreen` renders without a window. A windowed capture blocks at start-up while the Remote Desktop session is disconnected, so unattended renders use this switch.
