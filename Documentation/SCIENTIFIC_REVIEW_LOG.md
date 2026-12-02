# Scientific Review Log (P0-006)

Every factual claim an exhibit makes is recorded here before it ships (docs/08 "Scientific review process", docs/references/SCIENTIFIC_REFERENCE_PLAN.md).

**Two separate kinds of evidence:**
- **Implementation evidence** shows that the code computes the stated equation correctly. Automated tests produce it.
- **Scientific review** shows that the claim, its wording and its caveats are correct and appropriate for learners. Only a physics-competent human reviewer can give it.

Claude Code can supply the first kind. It must never mark the second as done.

**Release gate:** an experiment's `review_status` in its JSON file stays `draft` or `pending_review` until every one of its claims below is **Approved**. Shipping builds enforce this through `Physica::Lessons::ApplyReleaseGate`, which withholds every experiment and lesson that is not `approved`, and every lesson whose experiment is withheld (test `Physica.Education.ReleaseGate.OnlyApprovedContentShips`). The content subsystem that assembles the game must call it; that subsystem is not written yet.

## How to add a claim

| Field | Content |
|---|---|
| Claim ID | `<EXPERIMENT>-C<nn>`, e.g. `REL-001-C01` |
| Statement | The exact wording shown or spoken to learners, or the equation as displayed |
| Where used | Data file field, lesson script line, or caption ID |
| Source | Title, institution or author, URL/DOI/book, and the section or page (source hierarchy: SCIENTIFIC_REFERENCE_PLAN.md) |
| Accessed | The date a reviewer read the source. Leave blank until then. |
| Model / assumption supported | Which fidelity label or assumption the claim relies on |
| Implementation evidence | The test that checks the calculation, if any |
| Reviewer, date | Name of the physics-competent reviewer, and when |
| Status | Draft, Pending review, Approved, or Rejected (with reason) |

---

## EXP-REL-001: Mass-Energy Observatory

Data file: `Physica/Content/PhysicaData/Experiments/REL-001.json` (`review_status: pending_review`).

Sources listed below come from the handoff (`docs/references/REFERENCES.md`, `config/units_and_constants.json`). **No reviewer has read them for this log yet.**

| Claim ID | Statement | Where used | Source | Accessed | Supports | Implementation evidence | Reviewer | Status |
|---|---|---|---|---|---|---|---|---|
| REL-001-C01 | The speed of light in vacuum is exactly 299 792 458 m/s. | `constants`, assumption 2 | NIST CODATA, "speed of light in vacuum" https://physics.nist.gov/cuu/Constants/Value/c.html; BIPM SI defining constants https://www.bipm.org/en/measurement-units/si-defining-constants | — | Exact constant, no rounding | `Physica.Core.Constants.SpeedOfLight` | — | Pending review |
| REL-001-C02 | E0 = m·c² gives the rest energy of an object with rest mass m. | Mode `rest_energy` (Scientifically Accurate Model), objective 1 | Needs a university-level or institutional citation; none is in the handoff yet | — | Rest-energy mode | `Physica.Physics.MassEnergy.RestEnergyReference` | — | Pending review: **source missing** |
| REL-001-C03 | The rest energy of 1 g is about 8.988 × 10¹³ J. This is not energy that 1 g of ordinary material can release in a normal process. | Test `one_gram_rest_energy`; limitation 1 | Value follows from C01 and C02. The caveat wording comes from docs/08. | — | Rest-energy mode | Data test `one_gram_rest_energy` (relative tolerance 1e-12) and C++ test (1e-15) | — | Pending review |
| REL-001-C04 | For a fixed c, rest energy is proportional to mass, so doubling m doubles E0. | Guided flow steps 8–9 (lesson not yet written) | Follows from C02 | — | Rest-energy mode | `Physica.Physics.MassEnergy.Linearity` (exact) | — | Pending review |
| REL-001-C05 | Energy released in a reaction equals (m_initial − m_final)·c² when the masses account for every reactant and product. | Mode `reaction_mass_defect` (Simplified Educational Model), objective 4, assumption 3 | Needs a nuclear or particle physics citation (mass defect and binding energy); none is in the handoff yet | — | Reaction mode | `Physica.Physics.MassEnergy.ReactionMassDefect` | — | Pending review: **source missing** |
| REL-001-C06 | The default reaction values (1 g → 0.9 g) are a purely numerical example, not a real reaction. | Limitation 4 | EXP-REL-001 spec, "Example reference calculation" | — | Reaction mode | n/a (labelling) | — | Pending review |
| REL-001-C07 | Mass differences at or below about 2.2 × 10⁻¹⁶ of the larger mass cannot be resolved in double precision. | Limitation 5 | IEEE 754 binary64 machine epsilon (2⁻⁵²) | — | Numerical limitation | `MassResolutionKg` check in `ReactionMassDefect` | — | Pending review |

### LES-REL-001 guided lesson and glossary (draft 0.2.0)

Sources: lesson file `Physica/Content/PhysicaData/Lessons/LES-REL-001.json`, glossary `Physica/Content/PhysicaData/Glossary.json`.
Both are `pending_review`, and only the claims that go beyond C01–C07 are listed.
Draft 0.2.0 (2026-12-01) changed wording only, for readers with no physics: n02 and n04 use symbols and plain numbers instead of spoken forms, n03 names the Mass dial and the panel (the build has no slider), the two correct-answer feedbacks no longer repeat their explanations, the recap says "only the mass it loses, times c²" instead of "(m_initial − m_final)c²", and the glossary gives the mass difference the symbol Δm. No claim changed.

| Claim ID | Statement | Where used | Source | Accessed | Supports | Implementation evidence | Reviewer | Status |
|---|---|---|---|---|---|---|---|---|
| REL-001-C08 | c² is about 9 × 10¹⁶ in SI units (n04 since 0.2.0: "about 90,000,000,000,000,000 (90 quadrillion) in metres and seconds"). | Narration n04 | Follows from C01 (c² = 8.988 × 10¹⁶ m²/s²) | — | Rest-energy mode | `Physica.Core.Constants.SpeedOfLight` | — | Pending review |
| REL-001-C09 | After a reaction, most of the mass is still there, in the products. | Narration n07; challenge feedback | Needs a nuclear or particle physics citation | — | Reaction mode | Mass-accounting view always draws the final mass (`Physica.Presentation.Visualization.MassAccounting`) | — | Pending review: **source missing** |
| REL-001-C10 | Chemical reactions change the total mass far less than nuclear reactions do. | Narration n07 | docs/08 states this; it needs an external citation | — | Reaction mode | n/a | — | Pending review: **source missing** |
| REL-001-C11 | The released energy appears as kinetic energy of the products and as radiation. | Investigate layer | Needs a citation | — | Reaction mode | n/a | — | Pending review: **source missing** |
| REL-001-C12 | Rest mass is the mass measured by someone not moving relative to the object. | Glossary `rest_mass` | Needs a citation; wording to be checked for 12+ readers | — | Definitions | n/a | — | Pending review |
| REL-001-C13 | c is exactly 299,792,458 m/s because the metre is defined using it. | Glossary `speed_of_light` | BIPM SI defining constants (handoff reference) | — | C01 | n/a | — | Pending review |
| REL-001-C14 | Prediction feedback: "it is c that is squared, not m, so doubling m doubles E". | Question `double_mass` | Follows from C02 and C04 | — | Rest-energy mode | `Physica.Education.Lessons.GuidedWalkthrough` | — | Pending review |
| REL-001-C15 | "What this means" (plain-language result, owner request 2026-12-01). The result in words rounded to two figures ("about 90 trillion joules"), the same energy in kilowatt-hours, and how long it would keep a 10-watt LED bulb lit. | `Physica::Plain::DescribeEnergy`, desktop panel | Exact unit conversions: 1 kWh = 3.6 × 10⁶ J; 10 W = 10 J/s; 1 year = 365.25 d | 1 g: 25 million kWh; 280,000 years | Both modes | `Physica.Presentation.Plain.Numbers` | — | Draft |
| REL-001-C16 | "This is the energy the whole mass is equivalent to. Ordinary processes, such as burning, release only a tiny part of it." (rest-energy result) | `APhysicaMassEnergyExhibit::DescribeResultPlainly` | Restates glossary `rest_energy` and lesson n07 (chemical reactions change total mass far less than nuclear ones); "such as burning" is new and needs a source | — | Rest-energy mode | `Physica.Presentation.Tour.PanelDrivesExhibit` | — | Draft (lacking a source) |
| REL-001-C17 | "It comes only from the [mass difference] by which the total mass went down. The other [final mass] is still there, in what the reaction produced." (reaction result) | same | Restates lesson n07 and glossary `mass_difference` | — | Reaction mode | same | — | Draft |
| REL-001-C18 | Explainer video card "The idea in one minute": E = mc² gives the energy a mass is equivalent to; c² is about 90 quadrillion (8.988 × 10¹⁶ m²/s²); 1 g is equivalent to about 90 trillion J, as much as 25 million kWh; a reaction releases only the energy of the mass it loses, and the rest of the mass remains. | `scripts/make_guide_video.py`, `Documentation/Guide/PHYSICA_E_mc2_Explained.mp4` | Restates C01 to C05, C07, C10 and C15 | — | Video | — | — | Draft |
| REL-001-V01 | **Illustrative Visualization.** In reaction mode, the hero model's balance beam tilts towards the initial-mass pan, by an angle proportional to the relative mass difference (12° at 100%). The beam is level in rest-energy mode, for equal masses, below numerical resolution, for invalid input, and before a run. Differences under 1% give a tilt too small to see, so the labelled inset carries them. The tilt is a schematic indicator, not a simulation of a real balance. The reviewer should check that it cannot be read as mass disappearing (EXP-REL-001 acceptance test 9). **Rendered 2026-12-01 (VISUAL_REVIEW.md VIS-004):** 6° at 50% is clearly visible from the console; the lesson default (10%, 1.2°) is barely visible, which supports the inset. The pans now hang upright while the beam tilts (VIS-001). | `APhysicaMassEnergyExhibit`, `MakeBeamTiltDegrees` | Design decision; no physics source needed, but needs reviewer approval | — | Reaction mode visuals | `Physica.Presentation.Exhibit.BeamTiltMapping`, `Physica.Presentation.Exhibit.MassEnergyObservatory` | — | Pending review |
| REL-001-V02 | **Proportional Visualization.** The 24-segment energy arc shows the mode's energy result (rest energy, or energy released) on a "nice" full scale of 1, 2 or 5 × 10ⁿ J. Lit segments = fraction of full scale × 24, rounded, with at least one segment for any non-zero result. The console screen always states the reading and the scale, e.g. "Energy arc: 22 of 24 segments lit, full scale 1 × 10¹⁴ J" (EXP-REL-001: "proportional on a labelled scale"). Each result picks its own scale, so the arc always shows 40–100% of its segments: it compares a result with its scale, **not one result with another**. The reviewer should decide whether the rest-energy and reaction arcs should share one scale (the spec's "compare scales"), which would leave small reactions at one segment. A new result sweeps the arc up from empty in about 0.8 s; with reduced motion it lights at once. Unlit segments keep a dim "idle" glow (EXP-REL-001 "Inactive"). | `APhysicaMassEnergyExhibit::UpdateArc`, `MakeLitSegmentCount`, `MakeProportionalScale` | Design decision; needs reviewer approval | — | Both modes | `Physica.Presentation.Visualization.ArcSegments`, `Physica.Presentation.Exhibit.EnergyArcAndCarousel` | — | Pending review |
| REL-001-V03 | **Illustrative Visualization.** The sample carousel turns one holder (60°) whenever the sample mass changes, as the "input mass indicator" of lesson step 4. The holders carry no mass labels and nothing about the sample shrinks or vanishes; the screen states the mass. | `APhysicaMassEnergyExhibit::UpdateCarousel` | Design decision; needs reviewer approval | — | Both modes | `Physica.Presentation.Exhibit.EnergyArcAndCarousel` | — | Pending review |

**Not yet recorded, because none of this exists yet:**
- Recorded narration for the lesson (D-009); the script exists and its claims are listed above.
- The scale comparisons the spec asks for; each needs its own sourced value (EXP-REL-001 "Outputs").
- Captions and the Investigate-layer explanation of dimensional analysis.

They are added here when they are written.

---

## World signature experiments (DECISIONS D-016, draft 0.1.0)

**Files:** `Physica/Content/PhysicaData/Experiments/{MEC-002,THM-001,EM-001,WAV-003,QM-001,REL-002,AST-001,NUC-002}.json`. All eight are `review_status: draft`, one step below `pending_review`: not even the claim list has had an owner read yet.

**Sources:** the handoff cites none for these topics except the constants. A standard open university text, such as OpenStax *University Physics* volumes 1–3, is a reasonable first source, but **no one has checked it against these claims**. Every row stays "source missing" until a reviewer adds and reads a real citation.

**Implementation evidence:**
- **C++ tests:** each `Physica.Physics.World.*` test checks the equation against independent reference values. Where possible it also checks the conservation law behind it over generated inputs.
- **Data-driven tests:** each definition carries its own tests (49 across all nine experiments).

| Claim ID | Statement (as shown to learners) | Where used | Source | Supports | Implementation evidence | Status |
|---|---|---|---|---|---|---|
| MEC-002-C01 | Total momentum is the same before and after the collision, for every restitution value. | Mode `collide`, objective 1 | **Missing** | Isolated system, frictionless track | `Mechanics.ConservationOverGeneratedInputs` (2000 cases) | Draft |
| MEC-002-C02 | Kinetic energy "lost" in an inelastic collision becomes other forms; total energy is conserved. | Limitation 3 | **Missing** | Coefficient-of-restitution model | KE bookkeeping in the same test | Draft |
| THM-001-C01 | Two isolated bodies reach T_eq = (m1c1T1 + m2c2T2)/(m1c1 + m2c2), assuming constant specific heats and no phase change. | Mode `exchange` | **Missing** | Isolated pair, constant c | `Thermodynamics.ExchangeAndSecondLaw` (first law checked over 2000 cases) | Draft |
| THM-001-C02 | The total entropy of the isolated pair increases, and stays unchanged only when the starting temperatures are equal. | Objective 3, output `dS_JpK` | **Missing** | Second law | Same test (dS ≥ 0 over 2000 cases) | Draft |
| THM-001-C03 | The temperature difference shrinks exponentially with time constant tau = 1/(G(1/C1 + 1/C2)). | Mode `approach` (lumped capacitance) | **Missing** | Uniform body temperatures, constant contact conductance | `Thermodynamics.ApproachToEquilibrium` (energy bookkeeping, no overshoot, limit equals exchange result) | Draft |
| THM-001-C04 | The default specific heats (4186 and 900 J/(kg K)) are illustrative values, not measured properties of a named material. | Limitation 3 | n/a (labelling) | — | n/a | Draft |
| EM-001-C01 | Series: R = R1 + R2. Parallel: 1/R = 1/R1 + 1/R2. Each with I = V/R for an ideal source and ohmic resistors. | Modes `series`, `parallel` | **Missing** | Ohm's and Kirchhoff's laws, ideal components | `Electromagnetism.SeriesAndParallel` (KVL, KCL and power balance over 1000 circuits) | Draft |
| WAV-003-C01 | Bright fringes are spaced by lambda L / d (small angles). | Mode `pattern`, objective 2 | **Missing** | Far field, small angle | `Waves.DoubleSlitPattern` | Draft |
| WAV-003-C02 | Intensity is cos²(pi d sin(theta)/lambda) · sinc²(pi a sin(theta)/lambda) for identical slits and monochromatic light. | Equation | **Missing** | Fraunhofer model | Same test (dark fringe and envelope zero ≤ 1e-24, symmetry, range) | Draft |
| QM-001-C01 | Each detection lands at a random place. Only many detections together build up the interference distribution. | Objectives, limitations 1–2 | **Missing**; wording needs a quantum-physics reviewer | Probability distribution, not trajectories | `Quantum.DetectionStatistics` (seeded, converges to the predicted fraction) | Draft |
| QM-001-C02 | The model predicts where detections occur; it does not describe a path between source and screen. | Limitation 2 | **Missing** | Interpretation-neutral wording | n/a (wording) | Draft |
| REL-002-C01 | The traveller ages less than the twin at home, by the factor gamma = 1/sqrt(1 − beta²), for inertial legs and an instantaneous turnaround. | Mode `journey` | **Missing** | Special relativity, home-frame distances | `Relativity.TwinJourney` | Draft |
| REL-002-C02 | Material objects cannot reach the speed of light. | Limitation 2, `beta` maximum | **Missing** | — | Rejection of beta ≥ 1 | Draft |
| AST-001-C01 | T = 2 pi sqrt(a³ / (G(M + m))) (Kepler's third law, Newtonian two-body). | Mode `orbit` | **Missing** | Two-body, no perturbations | `Astrophysics.KeplerThirdLaw` (T²/a³ constant) | Draft |
| AST-001-C02 | G = 6.67430 × 10⁻¹¹ m³ kg⁻¹ s⁻², a measured value with an uncertainty (unlike c). | `constants`, assumption 3 | NIST CODATA "Newtonian constant of gravitation" https://physics.nist.gov/cgi-bin/cuu/Value?bg. Reviewer to confirm the current adjustment's value. | — | `World.ErrorCodes` pins the value | Draft |
| AST-001-C03 | On an elliptical orbit a body moves fastest at closest approach (vis-viva). | Mode `position`, objective 3 | **Missing** | Two-body ellipse, 0 ≤ e < 1 | `Astrophysics.OrbitPosition` (conic equation, energy, r·v at apsides); `KeplerEquation` (residual ≤ 1e-13) | Draft |
| AST-001-C04 | The default central mass is close to, but not exactly, one solar mass, so 1 au gives about, not exactly, one year. | Limitation 1 | n/a (labelling) | — | Period within 0.1 % of 365.25 d | Draft |
| NUC-002-C01 | N(t) = N0 · 2^(−t/T_half) is the expected number remaining, and activity is A = (ln 2 / T_half) · N. | Mode `decay` | **Missing** | Independent decays, constant probability | `Nuclear.HalfLife` | Draft |
| NUC-002-C02 | A single nucleus has no predictable decay time. A random sample fluctuates around the expectation by about sqrt(N p (1 − p)), so small samples fluctuate more. | Mode `sample`, objective 3 | **Missing** | Binomial statistics | `Nuclear.RandomSample` (mean lifetime, survival at 1–4 half-lives within 5 sigma, spread shrinks with N) | Draft |
