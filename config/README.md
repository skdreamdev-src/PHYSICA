# config/: handoff examples (frozen)

These JSON files are the handoff package's original machine-readable examples. They are kept unchanged as a record. `scripts/validate_handoff.py` still parses them.

**The game does not read them.** Live data is in `Physica/Content/PhysicaData/`:
- `Worlds.json`: an unchanged copy of `world_registry.json`.
- `Experiments/<ID>.json`: experiment definitions in schema `physica.experiment` version 2.

`experiments/e_mc2_mass_energy.json` does not pass its own `experiment_schema.json`. It was converted to version 2 as `Physica/Content/PhysicaData/Experiments/REL-001.json`; see `Documentation/DECISIONS.md` D-013 for what changed and why.

Physical constants used in calculations are defined once, in `Physica/Source/PhysicaCore/Public/PhysicaConstants.h`. The test `Physica.Core.Constants.SpeedOfLight` pins c to the exact value given here (299792458 m/s). It does not read this folder.
