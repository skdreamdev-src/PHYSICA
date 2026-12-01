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
| VIS-005 | In a headset, the 56 x 26 cm console screen is too small for the whole panel. Body text subtends about 0.6 degrees seated (72 cm away) and about 0.8 degrees standing and looking down. Comfortable VR reading needs about 1 degree or more. | VR usability | **Fixed in the second review** (below): both recommendations were done. |
| VIS-006 | The four dials and two buttons on the console are decorative: nothing uses them yet. | Interaction | **Fixed in the second review.** |
| VIS-007 | Powers of ten appear as `10^-4`. The format API can produce raised exponents (`ToScientificParts`), but the panel draws plain text. | Science communication | **Fixed in the second review.** |
| VIS-008 | "Numerical mass resolution" is listed among the learner's results. It is a limit of the calculation, not a property of the reaction. | Content | **Open:** for science and editorial review; it may belong in the Investigate layer. |
| VIS-009 | Sightlines: the beam and both pans are visible over the console and under the guard rail, from both standing (165 cm) and seated (120 cm) eye heights. | VR, accessibility | OK |
| VIS-010 | The console screen shows the panel the right way round and lined up with the modelled screen; the desktop overlay and the console show the same model. | PC/VR parity | OK |
| VIS-011 | All energy-arc segments are lit all the time. The arc is not yet driven by the result (P2-006). | Visualization | **Fixed in the second review** (P2-006). |
| VIS-012 | The protective capsule at the top of the column is transparent in Blender, with the sample inside. In Unreal it renders as an opaque white drum: the importer turned `M_REL001_ProtectiveGlass` into a flat opaque colour. The sample is hidden. The arc's glow is also lost (no emission). | Materials | **Fixed in the second review.** |

**Not judged** (needs hardware, D-017):
- comfort and presence in a headset;
- frame rate;
- final lighting and materials (the materials are importer flat colours);
- colour accuracy over Remote Desktop.

**Tooling note:** the first beam close-up camera (eye at 150 cm, 2.3 m away) was blocked by the guard rail. It was moved to 128 cm. This was a camera choice, not an exhibit problem: from the visitor positions the rail passes above the beam (VIS-009).

## 2026-12-01 (second review): materials, driven arc, working console, desktop slice

**What changed since the first review:**
- **Real materials (VIS-012):** built from data by `scripts/Build-ArtMaterials.ps1`.
- **A driven energy arc and carousel (VIS-011).**
- **Console controls that work (VIS-006):** dials and buttons operate the experiment through the shared interaction contract.
- **Console screen (VIS-005):** a large-text layout on an enlarged screen.
- **Raised exponents (VIS-007).**
- **A playable desktop slice:** game mode, visitor, input, and the map `L_REL001_Observatory` with review lighting for World 06.

**How it was rendered:**
- `scripts/Capture-Showcase.ps1` on the slice map, D3D11 on this PC's Intel UHD 630, scalability Epic.
- Desktop: 8 shots. Simulated headset: 4 stereo pairs. Play: 3 shots from the visitor's own view with the game's HUD.
- The manifests record each shot's:
  - arc reading;
  - the input the mass dial changes;
  - material slots using built materials (47 of 47 in every shot);
  - the console's smallest text, in degrees from that eye.

It took several render passes. Earlier passes found the problems listed below; the final pass (all three sets on the same map build) shows the fixes.

**Evidence:** `Documentation/VisualReview/2026-12-01b/` (final pass; `gallery.json` has every shot's state).

### Findings

| ID | Finding | Kind | Status |
|---|---|---|---|
| VIS-005 | The screen is now 60 x 35 cm. The console layout uses only the Title and Display text sizes x 1.2 (smallest 38 px), because the physical dials and buttons are the controls. Measured from the simulated eyes, the smallest text subtends 0.94-0.98 degrees seated (eye 120 cm high, about 70 cm away) and 0.88 standing (V03, V04); looking straight at the exhibit it is about 1.0 (V01, V02). | VR usability | **Much improved, not fully at target:** up from 0.6-0.8 degrees, but still just under the ~1 degree aim. Moving the screen up the slope (VIS-016) put it slightly farther from the eye. Larger text does not fit with every result line; dropping a line is a content decision (VIS-008). A headset check should decide (D-017). `Physica.Presentation.Panel.ConsoleTextSize` guards the size. |
| VIS-006 | The dials and buttons operate the experiment: mass (press for the next value), unit, mode, precision, Run and Reset. The screen marks the value the mass dial changes ("Mass dial" tag). A focused control shows a restrained gold accent; a turned dial's pointer turns 15 degrees per detent. | Interaction | **Fixed.** Rendered in D08 (press, three detents down, Run: final mass 0.47 g, beam 6.36 degrees, 23 segments) and in play P02/P03 through the visitor's own ray. Tested: `Physica.Presentation.Exhibit.ConsoleControls`, `Physica.Game.VisitorUsesConsole`. |
| VIS-007 | Powers of ten are drawn with raised exponents on both panels. | Science communication | **Fixed.** `Physica.Presentation.Panel.Exponents`. |
| VIS-011 | The arc lights in proportion to the energy result on a labelled scale; the screen states it ("22 of 24 segments lit, full scale 1 x 10^14 J"). | Visualization | **Fixed.** The scale choice is review item REL-001-V02. |
| VIS-012 | The protective glass is translucent and the sample is visible inside (D07); the arc glows. | Materials | **Fixed.** |
| VIS-013 | Found while modelling v0.3: the buttons floated 1.6 cm above the sloped panel, because they were placed at the panel centre's height. | Model | **Fixed:** placed in the panel's own frame. |
| VIS-014 | On the engine's outdoor template, auto exposure washed the exhibit out (the near-black console read light grey). A dark gallery with auto exposure then rendered as a pale lavender room. | Lighting (review setup) | **Fixed for review:** the slice map has a deep blue backdrop, a dark floor, a 10-lux key light and a fixed exposure. The project's luminance range is the engine default, so exposure limits are luminances, not EV100; the first try with EV100 values rendered pure white. Final lighting remains P2-001. |
| VIS-015 | Dark labels printed on the white Run and Reset buttons rendered grey and low in contrast (lit text material). | Legibility | **Fixed:** all six labels are printed in white on the dark panel, below their controls. |
| VIS-016 | The console panel is set into the desk, and its lowest 11 cm lie under the desk top. The enlarged screen's last line and the button labels were buried there. | Model | **Fixed:** the panel extends 8 cm further up the slope. The screen, dials and buttons are laid out within its visible 39 cm. |
| VIS-017 | Lit arc segments were washed out to near white (emissive strength 4). | Materials | **Fixed:** strength 1.5; they read blue. |
| VIS-018 | Wrapped text split quantities: the unit "J" sat alone on a line, and "4.494 x 10" could part from its exponent. | Science communication | **Fixed:** a quantity (number, multiplication sign, power of ten, unit) never wraps. |
| VIS-019 | The focus accent first lit a whole dial cream-white. | UI | **Fixed:** strength 0.6 to 0.35; it reads as a gold tint. |
| VIS-020 | A jagged highlight runs along the top inner rim of the capsule glass (D07): translucency sorting on the thin double wall. | Materials | **Open (minor):** for final art; it does not hide the sample. |
| VIS-021 | Faint text in the sky (D01, V01). Enlarged, it read "YOUR SCENE CONTAINS A SKYDOME MESH WITH A SKY MATERIAL BUT IT DOES NOT COVER THAT PART OF THE SCREEN": the renderer's own warning, because the template's sky sphere stayed after its atmosphere was removed. | Lighting (review setup) | **Fixed:** the slice map removes the sky sphere too, and its build log lists every actor it keeps. |
| VIS-022 | In play, after Run was pressed through the visitor's ray, the desktop panel showed the result but the console screen still read "Press Run to calculate". A world widget stops redrawing when it has not been "recently rendered", which off-screen capture does not update. In windowed play it would refresh when looked at again, but it must never show a stale result. | UI correctness | **Fixed:** the console screen redraws 10 times a second whether or not it is on view (`Physica.Presentation.Exhibit.MassEnergyObservatory` checks the setting). |
| VIS-023 | In play, with on-screen messages shown, the engine warned in red that the sky light captures in real time but there is no sky to capture. | Lighting (review setup) | **Fixed:** the sky light captures the gallery once. Confirmed in the final play renders. |
| VIS-004 | The lesson default 1 g to 0.9 g still tilts the beam 1.2 degrees, which is hard to see. The arc does not help compare the results, because each result is shown on its own scale (22 of 24 segments for 1 g at rest, for 50% and for 10%). | Visualization design | **Open:** for the science reviewer (REL-001-V01, V02). |
| VIS-008 | "Numerical mass resolution" is still among the learner's results. | Content | **Open:** science and editorial review. |

**Play renders (P01–P03):**
- The game starts on `L_REL001_Observatory` with the visitor (`PhysicaVisitorCharacter`) at the player start, the desktop panel and a hint line.
- Turned towards the Run button, the visitor's pointer focuses it, and the hint reads "Press: run the calculation."
- A press through the visitor's own interaction ray (the path a left click takes) runs the experiment: the panel shows 8.988 × 10¹³ J with the worked equation, and the arc lights 22 of 24 segments.
- The idle arc (dim glow on a blue base) and the lit arc (pale, bright) are told apart by brightness and hue. The difference could be stronger; art direction can decide.

**Capture note:** when the Remote Desktop session is disconnected, a windowed capture blocks while starting up. `Capture-Showcase.ps1 -Offscreen` renders without a window and works then (about 3 times slower).

**Not judged** (needs hardware, D-017): comfort and presence; frame rate; final lighting (this is a review setup); colour accuracy over Remote Desktop; how the controls feel to use.
