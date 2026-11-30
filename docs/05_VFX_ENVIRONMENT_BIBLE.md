# VFX and Environment Bible

## Principle

Every visual effect must have a purpose: explain a concept, show a state change, guide attention or create a sense of place. Effects should not be merely decorative noise.

## Required effect families
- Ambient dust/particles with controlled density.
- Localized volumetric light shafts where supported.
- Holographic labels and linework.
- Data-driven graphs and field visualizations.
- Energy transfer and reaction visualization.
- Wavefronts, trajectories and orbit paths.
- Environmental machinery animation.
- Door/portal transitions and exhibit activation feedback.
- Niagara systems for scalable particle effects.

## Niagara requirements
- Use deterministic or seeded variants when reproducibility matters.
- Expose scalability controls for particle count, spawn rate, translucency and simulation complexity.
- Avoid full-screen overdraw and large overlapping translucent volumes in VR.
- Avoid tick-heavy per-particle Blueprint logic.
- Use pooling/reusable systems where appropriate.
- Profile CPU and GPU cost separately.
- Do not use visual explosions as a generic representation for every energy process.

## Scientific visual grammar
| Concept | Visual encoding | Required caveat |
|---|---|---|
| Force | vector arrows / applied interaction | vector scale and units shown |
| Field | field lines or vector field | lines are visualization, not physical threads |
| Temperature | calibrated color map | palette is mapped to a numeric range |
| Wave | amplitude vs position/time | label plotted variable and axes |
| Quantum probability | probability density / measurement sample | cloud is not a literal electron shell |
| Spacetime curvature | curved grid | analogy/visualization, not a full GR solution |
| Particle detection | tracks and detector layers | display is detector reconstruction/visual model |
| Stellar evolution | staged sequence | pathways depend on mass and composition |

## Environment systems
- World-specific ambient loop and light behavior.
- Exhibit state changes that can be paused and reset.
- Safe fallback when an effect fails or is disabled.
- A reduced-effects profile that retains essential information.
- Scene streaming and level partitioning should be selected based on measured needs, not applied indiscriminately.

## Quality gate

Review every effect in-editor and in packaged PC/VR builds. Capture video and still frames at target settings. Check for aliasing, shimmer, clipping, color accessibility, motion discomfort, translucency overdraw and effect readability.
