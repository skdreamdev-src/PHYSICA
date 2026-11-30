# EXP-REL-001 — Mass-Energy Observatory (Flagship Exhibit)

## Purpose

Teach the meaning of `E = mc²` through a visual, hands-on calculator and a carefully explained mass-defect comparison. This is the first complete vertical-slice exhibit.

## Learning objectives

By the end, the learner can:
1. Identify `E` as rest energy, `m` as rest mass, and `c` as the speed of light in vacuum.
2. Explain why squaring the very large speed of light makes the energy equivalent of a small mass very large.
3. Distinguish an object's rest energy from the energy released by a particular reaction.
4. Explain that reaction energy is associated with a difference in total initial and final rest mass, with conservation accounting.

## Exhibit story

The user enters a circular observatory built around a precision mass chamber and an energy visualization ring. A small sample capsule sits on a calibrated balance. A control desk lets the user choose a mass, select the explanation level, and switch between “rest energy” and “reaction mass difference.” The system shows the calculation, units, a readable comparison scale, and an animated visualization. The animation is an explanatory representation, not a literal conversion of a capsule into a physical energy cloud.

## Core equations

Rest energy: `E0 = m * c^2`  
Reaction energy from a positive mass defect: `E_release = (m_initial - m_final) * c^2`  
Exact constant: `c = 299792458 m/s`.

## Input variables

| Variable | Type | Unit | Default | Bounds / validation |
|---|---|---|---:|---|
| Rest mass `m` | double | kg | 0.001 | finite, `m >= 0`; sensible UI range 1e-12 to 1e3 kg |
| Initial mass | double | kg | 0.001 | finite and non-negative |
| Final mass | double | kg | 0.0009 | finite, non-negative, not greater than initial when showing positive released energy |
| Display precision | integer | significant figures | 4 | clamp 2–8 |

The UI can use mg, g, kg and tonne presets but converts to kg internally. Explain scientific notation.

## Outputs

- Rest energy in joules.
- Reaction energy in joules where input masses are valid.
- Mass difference in kg and a user-friendly unit.
- A compact equation with substituted values.
- A scale comparison selected by the educator/content team; every comparison needs a sourced value and context.
- A graph/table showing how energy scales linearly with mass difference for fixed `c`.

## Example reference calculation

For `m = 0.001 kg`:

`E0 = 0.001 * 299792458^2 ≈ 8.987551787e13 J`.

This is the rest energy equivalent of one gram. It is not a claim that one gram of ordinary material can be fully converted into usable energy in a normal process.

For an illustrative mass defect of `0.0001 kg`:

`E_release ≈ 8.987551787e12 J`.

Label this as a purely numerical example unless tied to a specific reviewed reaction with complete product accounting.

## Guided flow

1. Welcome: “Mass and energy are connected. Let's measure the energy equivalent of a mass.”
2. Explain the three symbols and the square.
3. User chooses a sample mass (default 1 g).
4. Animate the input mass indicator, not a destructive transformation.
5. Reveal `c` and why the square matters.
6. Display calculation with units.
7. Compare with reaction mode and explain mass defect.
8. Ask the user to predict how doubling mass changes rest energy.
9. Show answer: energy doubles because the relationship is linear in mass for fixed `c`.
10. Complete a short challenge and recap the key distinction.

## Free experiment mode

Adjustable mass slider and unit selector; numeric entry for exact values; toggle between rest-energy and reaction mass-difference modes; graph of energy versus mass; pause/reset/replay visualization; optional copyable result summary.

## Investigate mode

Show exact value of `c` and units; dimensional analysis (`kg × (m/s)^2 = kg·m²/s² = J`); significant figures and rounding; assumptions and mass accounting.

## Visual direction

Hero asset: **Mass-Energy Observatory**. A precision circular instrument with nested calibrated rings, a central transparent sample capsule, a suspended balance mechanism, segmented energy-display arc and tactile control console. Geometry should feel engineered and physically plausible. Avoid generic atom spheres/orbits as the core metaphor.

VFX states:
- Inactive: low-energy ambient ring.
- Focused: selected controls receive restrained luminous accents.
- Calculating: numeric radial sweep synchronized to calculation completion.
- Result: energy-scale arc expands proportionally, with exact numeric display.
- Compare: initial/final mass markers appear on a balance axis; the difference is represented by a labeled energy equivalent.

VFX must not imply that mass has vanished or energy appears from nowhere.

## Audio/voice brief

Narration voice: warm, clear, calm, museum educator. Include pauses for the learner to inspect the equation. Avoid dramatic explosion sounds. Music/ambience is subdued so the equation and result remain the focus. All narration has reviewed captions and transcript.

## Accessibility

Every control accessible by keyboard and VR controller; numeric input has slider alternative; result always visible in text; high contrast and color-independent state markers; motion-reduced result animation; pause, replay and skip narration.

## Acceptance tests

1. `m=0` returns `E0=0`.
2. `m=0.001 kg` returns approximately `8.987551787e13 J` within defined numerical/display tolerance.
3. Doubling `m` doubles `E0` within floating-point tolerance.
4. Negative, NaN and infinite input rejected with useful message.
5. `m_initial == m_final` returns zero reaction energy.
6. `m_initial < m_final` is rejected in the positive-release mode or explicitly shown as an energy-input case with correct sign convention.
7. Units displayed correctly for every selected unit.
8. Beginner explanation distinguishes rest energy from released reaction energy.
9. No visual/audio cue misrepresents full conversion of the sample.
10. All actions work on PC and target VR headset.
11. Captions, reduced motion and volume controls work in packaged build.
12. Physics calculation is tested independently from visual animation.

A physics reviewer must approve the final lesson, comparisons and mass-defect explanation before public release.
