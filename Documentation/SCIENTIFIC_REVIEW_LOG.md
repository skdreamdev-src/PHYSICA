# Scientific Review Log (P0-006)

Every factual claim an exhibit makes is recorded here before it ships (docs/08 "Scientific review process", docs/references/SCIENTIFIC_REFERENCE_PLAN.md).

**Two separate kinds of evidence:**
- **Implementation evidence** shows that the code computes the stated equation correctly. Automated tests produce it.
- **Scientific review** shows that the claim, its wording and its caveats are correct and appropriate for learners. Only a physics-competent human reviewer can give it.

Claude Code can supply the first kind. It must never mark the second as done.

**Release gate:** an experiment's `review_status` in its JSON file stays `pending_review` until every one of its claims below is **Approved**. P5-002 will make release builds refuse anything that is not `approved`.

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

### LES-REL-001 guided lesson and glossary (draft 0.1.0)

Sources: lesson file `Physica/Content/PhysicaData/Lessons/LES-REL-001.json`, glossary `Physica/Content/PhysicaData/Glossary.json`.
Both are `pending_review`, and only the claims that go beyond C01–C07 are listed.

| Claim ID | Statement | Where used | Source | Accessed | Supports | Implementation evidence | Reviewer | Status |
|---|---|---|---|---|---|---|---|---|
| REL-001-C08 | c² is about 9 × 10¹⁶ in SI units. | Narration n04 | Follows from C01 (c² = 8.988 × 10¹⁶ m²/s²) | — | Rest-energy mode | `Physica.Core.Constants.SpeedOfLight` | — | Pending review |
| REL-001-C09 | After a reaction, most of the mass is still there, in the products. | Narration n07; challenge feedback | Needs a nuclear or particle physics citation | — | Reaction mode | Mass-accounting view always draws the final mass (`Physica.Presentation.Visualization.MassAccounting`) | — | Pending review: **source missing** |
| REL-001-C10 | Chemical reactions change the total mass far less than nuclear reactions do. | Narration n07 | docs/08 states this; it needs an external citation | — | Reaction mode | n/a | — | Pending review: **source missing** |
| REL-001-C11 | The released energy appears as kinetic energy of the products and as radiation. | Investigate layer | Needs a citation | — | Reaction mode | n/a | — | Pending review: **source missing** |
| REL-001-C12 | Rest mass is the mass measured by someone not moving relative to the object. | Glossary `rest_mass` | Needs a citation; wording to be checked for 12+ readers | — | Definitions | n/a | — | Pending review |
| REL-001-C13 | c is exactly 299,792,458 m/s because the metre is defined using it. | Glossary `speed_of_light` | BIPM SI defining constants (handoff reference) | — | C01 | n/a | — | Pending review |
| REL-001-C14 | Prediction feedback: "it is c that is squared, not m, so doubling m doubles E". | Question `double_mass` | Follows from C02 and C04 | — | Rest-energy mode | `Physica.Education.Lessons.GuidedWalkthrough` | — | Pending review |

**Not yet recorded, because none of this exists yet:**
- Recorded narration for the lesson (D-009); the script exists and its claims are listed above.
- The scale comparisons the spec asks for; each needs its own sourced value (EXP-REL-001 "Outputs").
- Captions and the Investigate-layer explanation of dimensional analysis.

They are added here when they are written.
