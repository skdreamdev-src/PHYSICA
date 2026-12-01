# Visual Review

Reviews of rendered output, made without development hardware under DECISIONS D-017. Each review lists what was rendered, what was looked at, what was found and what changed. "Inspected" here means a person or Claude looked at the images named; see D-017 for what this method cannot check.

## 2026-12-01: Mass-Energy Observatory (REL-001), first renders

**How it was rendered:**
- `scripts/Capture-Showcase.ps1 -Set all` ran `Physica.Showcase` in game mode on the engine's lit template level, using this PC's Intel UHD 630 at shader model 5 (D3D11). Scalability was set to Epic.
- Desktop set: 6 shots at 1600x900.
- Simulated headset set: 3 stereo pairs. Each eye is 1024x1024 with a 100-degree field of view, the eyes are 64 mm apart, and the eye heights are 165 cm (standing) and 120 cm (seated).
- Each shot drives the real experiment session. `manifest.json` records the mode, inputs, results and beam tilt the image shows.

**Evidence:** `Documentation/VisualReview/2026-12-01/`. It holds the final renders (desktop JPEGs, VR pairs side by side) and `gallery.json` with every shot's camera and exhibit state.

### Findings

| ID | Finding | Kind | Status |
|---|---|---|---|
| VIS-001 | The pans were part of the beam mesh, so at 6 degrees they tipped and their hanger rods leaned. A real balance's pans hang straight down. | Physics shown wrongly | **Fixed.** The pans are a separate mesh hanging from hook sockets. They follow the hooks and stay upright, and the test checks this (`Physica.Presentation.Exhibit.MassEnergyObservatory`). Confirmed in the final renders. |
| VIS-002 | The "selected" mark (U+2713) was drawn by the fallback font like a square-root sign. That is misleading on a physics panel. | UI, science communication | **Fixed.** It is now a bullet plus bold text plus the focus colour. |
| VIS-003 | Selected buttons showed dark text on a darkened amber, because the engine's default button image tints the colour. Unselected buttons were about 1.2:1 against the panel, so their edges disappeared. | Accessibility (contrast) | **Fixed.** The buttons use exact token colours with an outline (TextSecondary, above 3:1 against the panel), and hover and press get a focus-coloured outline. The pairs are covered by `Physica.Presentation.Tokens.Contrast`. |
| VIS-004 | The 6-degree tilt (1 g to 0.5 g) is clearly visible from the console. The lesson's default 1 g to 0.9 g gives 1.2 degrees, which is barely visible from there. | Visualization design | **Open:** recorded on REL-001-V01. It supports the planned labelled inset for small differences; the reviewer decides the scale. |
| VIS-005 | In a headset, the 56 x 26 cm console screen is too small for the whole panel. Body text subtends about 0.6 degrees seated (72 cm away) and about 0.8 degrees standing and looking down. Comfortable VR reading needs about 1 degree or more. | VR usability | **Open (design).** Recommended: drive the inputs, Run and Reset from the console's physical dials and buttons, and let the screen show the results in larger text; or enlarge the screen. |
| VIS-006 | The four dials and two buttons on the console are decorative: nothing uses them yet. | Interaction | **Open:** belongs with VIS-005 and the interaction adapters (P1-007, P1-008). |
| VIS-007 | Powers of ten appear as `10^-4`. The format API can produce raised exponents (`ToScientificParts`), but the panel draws plain text. | Science communication | **Open:** needs rich text in the panel. |
| VIS-008 | "Numerical mass resolution" is listed among the learner's results. It is a limit of the calculation, not a property of the reaction. | Content | **Open:** for science and editorial review; it may belong in the Investigate layer. |
| VIS-009 | Sightlines: the beam and both pans are visible over the console and under the guard rail, from both standing (165 cm) and seated (120 cm) eye heights. | VR, accessibility | OK |
| VIS-010 | The console screen shows the panel the right way round and lined up with the modelled screen; the desktop overlay and the console show the same model. | PC/VR parity | OK |
| VIS-011 | All energy-arc segments are lit all the time. The arc is not yet driven by the result (P2-006). | Visualization | Open (known) |
| VIS-012 | The protective capsule at the top of the column is transparent in Blender, with the sample inside. In Unreal it renders as an opaque white drum: the importer turned `M_REL001_ProtectiveGlass` into a flat opaque colour. The sample is hidden. The arc's glow is also lost (no emission). | Materials | **Open:** needs real Unreal materials (translucent glass, emissive arc); part of the production-materials work in P2-003. |

**Not judged** (needs hardware, D-017):
- comfort and presence in a headset;
- frame rate;
- final lighting and materials (the materials are importer flat colours);
- colour accuracy over Remote Desktop.

**Tooling note:** the first beam close-up camera (eye at 150 cm, 2.3 m away) was blocked by the guard rail. It was moved to 128 cm. This was a camera choice, not an exhibit problem: from the visitor positions the rail passes above the beam (VIS-009).
