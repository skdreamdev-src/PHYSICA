# Platform Performance and Quality Budgets

## Status and intent

These are planning targets, not claims about measured performance. Claude Code must replace provisional assumptions with a hardware-specific performance profile after the environment audit and target headset decision.

## Platform profiles

### Windows PC

Create at least three scalability profiles after hardware inspection:

- **Minimum supported:** reliable interaction, readable UI, stable simulation timing and appropriately reduced visual quality.
- **Recommended:** target presentation quality for the chosen primary desktop hardware tier.
- **High-end:** optional higher resolution, shadow/reflection quality, denser particles and enhanced post-processing.

Do not announce minimum/recommended GPU requirements until a packaged build has been profiled on representative hardware.

### VR

- Confirm headset, runtime, refresh rate, render resolution and controller capabilities before final tuning.
- Aim to meet the headset's native refresh target; common refresh modes include 72 Hz and 90 Hz, but the selected headset/runtime is authoritative.
- Use motion reprojection/spacewarp only as a documented fallback, not as a substitute for profiling.
- Prioritize frame pacing, low latency, readable UI and locomotion comfort over decorative detail.
- Use dynamic quality scaling cautiously; avoid visible instability during a lesson.

Frame-time reference:

| Refresh rate | Approximate frame budget |
|---:|---:|
| 72 Hz | 13.89 ms |
| 80 Hz | 12.50 ms |
| 90 Hz | 11.11 ms |
| 120 Hz | 8.33 ms |

These are frame budgets, not guaranteed application render times. Leave headroom for compositor/runtime overhead and device-specific requirements.

## Content scalability

Every exhibit should expose quality controls or scalability hooks for:

- Particle count and spawn rate.
- Volumetric effects and fog quality.
- Shadow distance/resolution.
- Reflection method and quality.
- Transparent materials and overdraw.
- Texture pool and texture resolution.
- Mesh LOD and Nanite use where supported.
- Post-processing and motion effects.
- Audio voice count and spatialization cost.

## VR comfort acceptance

- Teleportation is available.
- Smooth locomotion is optional, not mandatory.
- Snap turning is available; smooth turning is optional.
- Seated and standing play are supported where practical.
- No forced camera roll, head bob, shake or artificial acceleration.
- No required interaction outside reachable comfort zones.
- Important UI can be comfortably read and reached.
- Avoid sudden exposure/fade changes and high-frequency flicker.
- Provide recentering and pause controls.

## Profiling evidence

For each supported target, save:

- Hardware and driver details.
- Engine build/configuration and content revision.
- Resolution and refresh rate.
- Average, 1% low and frame-time captures where meaningful.
- CPU/GPU bottleneck evidence.
- Memory and VRAM use.
- Worst-case particle/transparent exhibit measurement.
- Loading and transition measurements.
- Any reprojection or dropped-frame observations.

Do not claim a target is supported until the actual packaged build has been tested on representative hardware.
