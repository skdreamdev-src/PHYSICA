# Scientific Validation and Content Integrity

## Fidelity labels

Every simulation and major visualization carries one of these labels:

1. **Scientifically Accurate Model** — a defined mathematical model is implemented and tested within a stated domain and assumptions. This does not imply a complete model of all real-world complexity.
2. **Simplified Educational Model** — intentionally omits factors to teach a core relationship. Disclose the simplification and the conditions where it is useful.
3. **Illustrative Visualization** — a visual explanation or metaphor, not a predictive simulation. Label it clearly.

## Scientific review process

Write a concept brief and learning objective; identify primary references (standards bodies, national labs, universities, peer-reviewed sources, recognized scientific institutions); state assumptions and equations; independently calculate reference values; create boundary, nominal and invalid-input tests; compare model output with analytical or trusted reference results; obtain physics-competent review before release; store sources and review notes with each exhibit.

## SI and constants

- Internal unit system: SI.
- Speed of light in vacuum: `c = 299792458 m/s` exactly (defined value).
- Do not use rounded `3e8` in the core calculation when exact value is readily available. A rounded value may appear in an explicitly approximate beginner explanation.
- Display significant figures appropriate to the model and context; do not imply false precision.

## E = mc² correctness

`E0 = m * c^2` calculates an object's rest energy for rest mass `m` in kilograms.

For a reaction or process, energy available from a positive mass difference is:

`E_release = (m_initial - m_final) * c^2`

when the mass difference is positive and the initial/final mass accounting includes all relevant products and states. Explain that this does not mean an ordinary object can be converted completely into usable energy in a typical process. Chemical reactions generally involve much smaller mass changes than nuclear reactions; the exhibit should not equate rest energy with practical extractable energy.

For 1 gram of rest mass, using exact c:
`E0 = 0.001 kg * (299792458 m/s)^2 ≈ 8.987551787e13 J`.
This is rest energy, not a claim that a gram of ordinary material can be converted wholly into released energy in a practical process.

## Other physics caveats

- Newtonian mechanics is a low-speed/weak-field model; state its domain.
- Thermodynamic entropy is not merely “messiness”; relate it to macrostates/microstates at the appropriate level.
- Field lines are visual conventions and do not represent physical strings.
- A quantum probability cloud is a visualization of a state/probability distribution, not a planetary path.
- Double-slit demonstrations must distinguish single-particle detection events from an accumulated interference distribution and must explain measurement setup.
- Spacetime grid curvature is an analogy unless a precise metric/solution is implemented.
- Black-hole lensing/accretion imagery may be illustrative; state model level and assumptions.
- Stellar evolution depends on initial mass, composition and environment; do not show one universal path for all stars.
- Nuclear fission/fusion exhibits should be educational models of reaction energy and mass defect, not real-world design or operating instructions.

## Formula test requirements

Reference-value tests; unit-conversion tests; zero/near-zero values; negative/invalid mass rejection where not physically supported; extremely large/small finite input tests; NaN/infinity rejection; sign-convention tests for mass defect; formatting and significant-figure tests.

## Editorial rules

Do not call an analogy a fact. Do not say that mass “turns into energy” without explaining the conservation/accounting context when needed. Prefer “mass and energy are related; a system's rest energy is mc²” and “a decrease in total rest mass corresponds to released energy in a reaction, with the appropriate accounting.”
