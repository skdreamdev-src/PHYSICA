# Environment Audit — Phase 0 (P0-001)

**Audit date:** 2026-11-30
**Performed by:** Claude Code, on the machine that will run the build
**Backlog item:** P0-001 Inspect local environment
**Method:** Every result below was read from the machine itself (WMI/CIM, the registry, `vswhere`, the engine's install files, tool version commands) or produced by a test build. Nothing is assumed from the handoff documents.

---

## 1. Verdict

| Area | Found | Fit for PHYSICA |
|---|---|---|
| Unreal Engine | 5.8.3 (promoted launcher build) | **Ready.** A C++ probe project compiled cleanly (§4). |
| C++ toolchain | VS Build Tools 2022 17.14.41, MSVC 14.44.35229, Windows SDK 10.0.22621 + 10.0.26100 | **Ready.** UBT accepted it with no warnings. |
| Blender | 5.3.0, background mode works, FBX + glTF exporters present | **Ready** for scripted modelling and export. Rendering is CPU-only. |
| Python / Git / LFS | Python 3.12.10, Git 2.55.0, Git LFS 3.7.1 | **Ready.** |
| CPU / RAM / disk | i7-8700 (6C/12T), 64 GB, 2 × 1 TB NVMe (659 GB free on D:) | **Adequate.** C++ and shader compiles will be slow-ish but workable. |
| **GPU** | **Intel UHD Graphics 630 only (integrated), driver from Jan 2020** | **Blocker** for art, lighting, VFX, performance work and all VR. |
| **Display / session** | **No physical monitor. Machine is used over Remote Desktop.** | **Blocker** for VR. Limits editor visual review. |
| **VR** | **No OpenXR runtime, no SteamVR, no Quest Link, no headset** | **Blocker** for every VR acceptance item. |
| **Audio** | **Only "Remote Audio" (RDP redirection). No local output, no microphone.** | **Blocker** for audio QA and voice recording on this machine. |

**Summary:** The software toolchain is complete and works. The hardware is not suitable for most of the vertical slice. This machine can carry the work that does not need a real GPU, speakers or a headset: the C++ science core, tests, data validation, scripted Blender modelling, build automation and documentation. Everything visual, audible or VR-related needs different hardware (see `DECISIONS.md` D-006).

**Update 2026-12-01 (D-017):** the owner chose not to provide hardware. Visual work now proceeds by rendering the real engine on this GPU in game mode (shader model 5, D3D11), with simulated headset views. This works: a set of 6 shots takes about 4 minutes. Audio, headset comfort and performance remain unverifiable here (`VISUAL_REVIEW.md`).

---

## 2. Hardware

| Item | Value |
|---|---|
| OS | Windows 11 Pro 25H2, build 26200.9457, 64-bit |
| CPU | Intel Core i7-8700 @ 3.20 GHz, 6 cores / 12 threads |
| RAM | 64 GB |
| Active GPU | Intel UHD Graphics 630, driver 26.20.100.7642 (2020-01-21) |
| Other display adapters | Microsoft Remote Display Adapter (RDP). Stale, not-present device entries for an NVIDIA GeForce GT 710 and a "Microsoft Basic Display Adapter" — leftovers from earlier hardware. **No discrete GPU is installed.** |
| Monitor | None detected. The Intel adapter reports a 1024 × 768 fallback mode. |
| Storage | Samsung NVMe SSD 1 TB and Toshiba NVMe SSD 1 TB |
| Free space | C: 357 GB of 954 GB, D: 659 GB of 954 GB (project lives on D:) |
| Audio devices | "Remote Audio" endpoint only. The NVIDIA HD Audio entry is a not-present leftover. |
| Session | Remote Desktop session (RDP-Tcp). |

**Why the GPU matters here:** UHD 630 is an integrated, 2018-era chip that shares system memory. It cannot drive a PC VR headset (Quest Link, SteamVR and OpenXR PC runtimes need a discrete NVIDIA/AMD GPU). It is far below Unreal 5's recommended spec for Lumen, Nanite and Niagara. Any performance numbers captured on it would be meaningless for the target devices.

**Why the RDP session matters:** A VR headset has to be physically attached to the PC that renders it. RDP audio is compressed and resampled, so it is not usable for mix or voice QA. Editor viewport review over RDP works, but colour and frame pacing are not trustworthy.

---

## 3. Software

### Unreal Engine
| Item | Value |
|---|---|
| Installed | **UE 5.8.3**, changelist 58210709, branch `++UE5+Release-5.8`, promoted build (Epic launcher) |
| Location | `C:\Program Files\Epic Games\UE_5.8` (29.9 GB) |
| Key binaries | `UnrealEditor.exe`, `UnrealEditor-Cmd.exe`, `RunUAT.bat`, `Build.bat`, UnrealBuildTool — all present |
| XR plugins bundled | OpenXR, OpenXRHandTracking, OpenXREyeTracker, OpenXRMsftHandInteraction, OpenXRViveTracker, XRBase, PICOController, Steam |
| Relevant templates | TP_Blank (C++), TP_FirstPerson (C++), TP_VirtualRealityBP |
| Other versions | None. A stale registry entry "4.0" points to a folder that does not exist; it is harmless. |

Other Epic tools present but not needed: Twinmotion (2023.2–2026.1), RealityScan 2.0–2.2, RealityCapture 1.5, Fortnite.

### Compiler toolchain
| Item | Value |
|---|---|
| Visual Studio | **Build Tools 2022 17.14.41** (Sept 2026). No Visual Studio IDE is installed. |
| MSVC | Folder `14.44.35207`, compiler binary **14.44.35229** (`cl.exe` 19.44.35229) |
| Windows SDK | 10.0.22621.0 (UE 5.8's main version) and 10.0.26100.0 |
| .NET | .NET SDK 10.0.403. UE 5.8 also uses its own bundled .NET 10 for UBT. |
| Clang | Not installed (optional) |

**UE 5.8 requirements**, from `Engine/Config/Windows/Windows_SDK.json`:
- Preferred MSVC is 14.44.35207–14.44.99999 (VS 2022 17.14) or 14.50.35717+ (VS 2026).
- Banned MSVC is 14.44.0–14.44.35210.
- Main Windows SDK is 10.0.22621.0.

The MSVC folder name falls in the banned range, but UBT reads the real compiler version (14.44.35229), which is preferred. The probe build confirmed this (§4).

**Components UE suggests that are missing:** the NativeGame and ManagedDesktop workloads, the .NET 4.6.2 targeting pack, Clang, and the Unreal IDE integration. None of these blocked the command-line build. A Visual Studio IDE (or Rider) is only needed if you want interactive C++ debugging.

### Blender
| Item | Value |
|---|---|
| Version | **Blender 5.3.0** (build date 2026-11-10), bundled Python 3.13.13 |
| Background mode | Works (`blender -b --factory-startup --python-expr ...`) |
| Exporters | `io_scene_fbx` and `io_scene_gltf2` both available |
| Cycles devices | CPU only. CUDA, OptiX and HIP all failed to initialise (no supported GPU). |
| EEVEE | Not tested headless. It needs a working GPU context, so expect it to be unreliable here. |

The package's `scripts/blender/build_relativity_exhibit_blockout.py` was written without a stated Blender version. It must be checked against the 5.3 Python API before use (CLAUDE.md §6).

### Other tools
| Tool | Version |
|---|---|
| Python | 3.12.10 (64-bit, per-user install, on PATH; `py` launcher present) |
| Git | 2.55.0.windows.3 |
| Git LFS | 3.7.1 |
| VS Code | 1.148.0 |
| Steam | Installed. Only Dota 2 and Steamworks Shared in the library; **SteamVR is not installed.** |

### XR runtime and headset
| Check | Result |
|---|---|
| OpenXR active runtime (`HKLM\SOFTWARE\Khronos\OpenXR\1\ActiveRuntime`) | **Not set**. No runtime registered. |
| SteamVR | Not installed |
| Meta Quest Link / Horizon app | Not installed |
| Windows Mixed Reality | Not installed (removed from Windows 11 24H2 and later anyway) |
| Connected headset or VR USB devices | **None** |

---

## 4. Build and launch evidence

### 4.1 C++ compile probe
A minimal throwaway UE 5.8 C++ project (one runtime module, Editor target) was created outside the repository and built with:

```
Engine\Build\BatchFiles\Build.bat UbtProbeEditor Win64 Development -Project=<probe>\UbtProbe.uproject -WaitMutex
```

Key log lines:
```
Using Visual Studio 14.44.35229 toolchain (...\MSVC\14.44.35207) and Windows 10.0.22621.0 SDK
[1/7] Compile Resource [x64] Default.rc2
[2/7] Compile [x64] SharedPCH.UnrealEd.Project.ValApi.ValExpApi.Cpp20.cpp
...
[6/7] Link [x64] UnrealEditor-UbtProbe.dll
Result: Succeeded
Total execution time: 66.55 seconds
```

No toolchain warnings were emitted. **A UE 5.8.3 C++ module builds on this machine.** This is a probe, not PHYSICA. Acceptance item A-001 still needs the real project.

### 4.2 Editor launch probes
Both probes ran `UnrealEditor-Cmd.exe` on the probe project.

**Headless (`-nullrhi -unattended`, `-ExecCmds="Automation List;Quit"`)**
- Started, found **6,529 automation tests**, and exited cleanly (exit code 0) in **25 s**.
- **Conclusion:** C++ unit and automation tests that do not render (the science core, data validation, save migration) can run unattended on this machine.

**D3D12 offscreen (`-d3d12 -RenderOffscreen`, `-ExecCmds=Quit`)**
- UE chose the Intel UHD 630. It reports feature level 12_1, shader model 6.5 and **no 64-bit atomics**. It has 128 MB dedicated plus about 48 GB shared memory, and the D3D12 adapter list shows the 2020-01-22 driver.
- Log line: `Using Highest Feature Level of D3D12: SM5`. The adapter does not qualify for UE's SM6 path.
  - **Nanite and Virtual Shadow Maps are therefore unavailable on this GPU**, because they need SM6 and 64-bit atomics.
  - Anything authored or profiled here would be judged under a different renderer than the target hardware.
- The driver denylist check ran. The log also says "Intel Extensions Framework not supported by driver. Please check if a driver update is available."
- The editor received `Cmd: Quit` at 19:57:30 UTC but was still running about 100 s later, with no further log output. Claude Code terminated it. One run is not enough to diagnose this; possible causes include D3D12 over RDP and shutdown under the old driver. Recorded as **unclean exit, cause not established**.

**Conclusion:** The editor can open with D3D12 here, but only on the SM5 feature set of a 2018 integrated GPU. That is acceptable for checking that maps load. It is not acceptable for art, lighting, VFX or performance decisions.

---

## 5. Handoff package integrity

| Check | Result |
|---|---|
| `SHA256SUMS.txt` | 66 / 66 files OK |
| `python scripts/validate_handoff.py` | Pass: 14 required files, 4 JSON, 4 CSV, 8 worlds, backlog IDs unique |
| `python scripts/validate_asset_register.py` | Pass. The register is empty (header only), as expected. |

These scripts check structure only. They do not verify licences, builds, visual or audio quality, or scientific review.

---

## 6. What can and cannot be done here

| Category | On this machine now | Needs something else |
|---|---|---|
| **Automatable now** | Git repo and LFS setup. Unreal C++ project creation and command-line builds. Science core (units, constants, E=mc² and mass-defect services) with unit tests. JSON schema validation. Experiment data pipeline. Asset/audio register validators. Scripted Blender modelling, FBX/glTF export and CPU preview renders. Build scripts. Documentation. | — |
| **Needs the editor GUI** | Level layout, material and lighting look-dev, Niagara authoring, UMG layout review. It can be scripted or done over RDP, but visual judgement on UHD 630 is unreliable. | A workstation with a discrete GPU and a local monitor. |
| **Needs a headset** | — | All of P1-008, P1-013, A-003, A-012, A-014 (VR), P5-004. Needs a VR-capable GPU, a runtime and the headset physically attached. |
| **Needs a human or a paid/licensed service** | — | Final narration (voice talent and recording setup), music composition or licensed music, listening QA on real speakers/headphones, physics-competent science review (P5-002), commercial-use decisions on Fab assets. |

---

## 7. Proposed version lock

Pending approval in `DECISIONS.md` (D-001 to D-005).

| Component | Proposed pin | Status |
|---|---|---|
| Unreal Engine | 5.8.3 (CL 58210709) | Verified by build |
| MSVC | 14.44.35229 (VS Build Tools 2022 17.14.41) | Verified by build |
| Windows SDK | 10.0.22621.0 | Verified by build (UE 5.8 main version) |
| Blender | 5.3.0 | Verified, background mode |
| Python (repo tooling) | 3.12.x | Verified |
| Git / Git LFS | 2.55 / 3.7.1 | Verified |
| XR plugin | Engine-bundled OpenXR only | Not testable here (no runtime) |
| Third-party plugins | None | — |
