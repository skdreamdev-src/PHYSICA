# Windows PC and VR Experience Specification

## Platform promise

PC and VR are both first-class product experiences. Core science calculations, lesson flow, save data and exhibit state are shared. Input, UI, locomotion and rendering are platform-adapted.

## Windows PC
- Keyboard/mouse as baseline; gamepad support is recommended.
- Configurable key bindings and sensitivity.
- First-person navigation with stable camera and optional comfort settings.
- Mouse hover/focus states for interactive controls.
- Numeric input and sliders for precision variables.
- Resizable/readable panels and adjustable text size.
- Graphics scalability tiers and frame-rate diagnostics.
- No required online login for the core experience.

## VR
- OpenXR architecture unless a verified device limitation requires an alternative.
- Target headset to be confirmed after environment audit.
- Controller-based grab/point/select and direct UI interaction.
- Teleportation as default movement; optional smooth locomotion with speed controls.
- Snap turn default; optional smooth turn.
- Seated and standing modes.
- Recenter and floor-height calibration.
- Adjustable interaction reach and dominant hand.
- Comfort vignette optional; never force it without user control.
- No forced camera roll, shake, artificial acceleration or automatic viewpoint movement.
- Avoid UI too close to the user's face or requiring extreme neck angles.
- Provide a quick pause and exit route.

## Shared interaction abstraction

Define an `IPhysicaInteractable` (or equivalent interface) with operations such as `CanInteract`, `BeginFocus`, `BeginInteraction`, `UpdateInteraction`, `EndInteraction`, `GetContextText` and `GetFeedbackState`. Desktop and VR adapters translate input into this shared interaction vocabulary. Do not create two unrelated copies of the experiment logic.

## Rendering and performance

No single frame-rate number is valid for all headsets. Measure and target the selected device's native refresh mode. Example frame budgets are 13.89 ms at 72 Hz, 11.11 ms at 90 Hz and 8.33 ms at 120 Hz. Choose only rates supported by the actual headset and runtime. Consistent frame pacing is more important than a fluctuating peak.

- Use device-specific scalability profiles.
- Profile with Unreal Insights, stat commands and XR runtime tools.
- Test worst-case scenes, not just empty rooms.
- Control particle counts, translucency, shadow casters, reflection cost and draw calls.
- Use foveated rendering only when supported and tested.
- Evaluate Lumen, Nanite, virtual shadow maps and expensive post-processing individually against the target headset; do not assume desktop settings are viable in VR.
- Document PC minimum/recommended requirements after measurement on actual hardware.

## Testing matrix

Windows keyboard/mouse; Windows gamepad (if shipped); VR standing; VR seated; left/right-hand configurations; teleport and optional smooth locomotion; reduced effects and captions; packaged build, not only editor preview.

## Unknown hardware policy

Until the exact VR headset is selected, keep implementation OpenXR-oriented and avoid marketing a specific headset as supported. Maintain a device capability table once tested.
