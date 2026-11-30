# Initial Experiment Catalog

The following list defines the planned breadth. Every entry requires its own `experiment_spec` before implementation. Each is initially scoped as a simplified educational model unless a more rigorous model is explicitly designed, tested and reviewed.

| ID | World | Exhibit / experiment | Main interaction | Key output |
|---|---|---|---|---|
| MEC-001 | Mechanics | Newton's laws | Change force and mass | Acceleration, vector display |
| MEC-002 | Mechanics | Collision table | Change masses/velocities | Momentum and energy before/after |
| MEC-003 | Mechanics | Gravity/orbit | Change initial conditions | Trajectory, orbital data |
| MEC-004 | Mechanics | Gyroscope | Change torque/inertia | Angular behavior |
| MEC-005 | Mechanics | Pendulum | Change length/angle | Period, angle trace |
| THM-001 | Thermodynamics | Thermal exchange | Set masses/temperatures | Equilibrium temperature |
| THM-002 | Thermodynamics | Insulation | Change material/thickness | Heat transfer rate |
| THM-003 | Thermodynamics | Phase change | Adjust heat input | Temperature-time curve |
| THM-004 | Thermodynamics | Heat engine | Change cycle parameters | Work, heat, efficiency |
| THM-005 | Thermodynamics | Entropy microstates | Change number of components | Microstate count/probability |
| EM-001 | Electromagnetism | Circuit table | Build series/parallel circuit | Voltage/current/resistance |
| EM-002 | Electromagnetism | Electric field | Move point charges | Field/potential |
| EM-003 | Electromagnetism | Coil field | Change current/turns | Magnetic field model |
| EM-004 | Electromagnetism | Induction | Rotate coil/magnet | Induced emf |
| EM-005 | Electromagnetism | Motor | Change current/field | Force/torque direction |
| WAV-001 | Light & Waves | Prism spectrum | Change input wavelength band | Spectrum plot |
| WAV-002 | Light & Waves | Lens bench | Change focal length/object distance | Image location/magnification |
| WAV-003 | Light & Waves | Double slit | Change slit separation/wavelength | Intensity distribution |
| WAV-004 | Light & Waves | Wave tank | Change frequency/amplitude | Wavefront and interference |
| WAV-005 | Light & Waves | Doppler | Move source/observer | Observed frequency |
| QM-001 | Quantum | Double-slit statistics | Number of samples / slit setup | Detection pattern |
| QM-002 | Quantum | Atomic state explorer | Choose state/view | Probability density / energy level |
| QM-003 | Quantum | Measurement | Choose state and measurement basis | Outcome probabilities |
| QM-004 | Quantum | Tunneling | Adjust barrier width/height | Transmission probability |
| QM-005 | Quantum | Spin measurement | Select axis/state | Outcome probabilities |
| REL-001 | Relativity | Mass-energy observatory | Set mass / mass defect | Rest energy / reaction energy |
| REL-002 | Relativity | Time dilation | Set relative velocity | Proper time comparison |
| REL-003 | Relativity | Length contraction | Set relative velocity | Measured length |
| REL-004 | Relativity | Light-speed runway | Change travel scenario | Time/distance comparison |
| REL-005 | Relativity | Spacetime visualization | Change model parameters | Illustrative grid/curvature |
| AST-001 | Cosmos | Solar system | Change orbit parameters | Orbital position/period |
| AST-002 | Cosmos | Star life cycle | Set initial mass/composition category | Evolution pathway |
| AST-003 | Cosmos | Black-hole lensing | Set mass/impact parameter | Ray-path visualization |
| AST-004 | Cosmos | Redshift | Set emitted wavelength/recession model | Observed wavelength |
| AST-005 | Cosmos | Expansion model | Scrub scale factor/time | Expansion history |
| NUC-001 | Nuclear | Mass defect | Compare initial/final mass | Binding/reaction energy |
| NUC-002 | Nuclear | Half-life | Choose half-life/sample size | Decay curve and sample noise |
| NUC-003 | Nuclear | Fusion/fission | Choose reviewed example reaction | Energy accounting |
| NUC-004 | Particle | Detector event | Inspect simulated event | Hit/track reconstruction |
| NUC-005 | Particle | Standard Model map | Explore particle family | Properties/interactions |

## Priority

Implement REL-001 first as the vertical-slice flagship. Then use MEC, THM, EM and WAV as foundational mechanics/interaction training before higher-abstraction Quantum and Nuclear exhibits. Cosmos and advanced Relativity can be developed after the core scientific and visualization architecture is stable.
