# Technical Architecture

## Guiding architecture

Separate scientific domain calculations, exhibit presentation, user interaction, learning content, audio and platform-specific rendering. Keep the physics models testable outside the visual layer wherever practical.

## Logical systems

- **Core:** project settings, constants, units, save service, localization, logging, shared data types.
- **Science:** calculation services for each domain; explicit model assumptions.
- **Experiments:** experiment lifecycle, variable inputs, run/pause/reset, result snapshots, validation.
- **Interaction:** common interactable interface; desktop and VR adapters.
- **Education:** lesson sequencing, captions, glossary links, quizzes and progress.
- **Presentation:** exhibit actors, visualization adapters, Niagara control and environment state.
- **Audio:** buses, voice playback, ambience zones, cues and accessibility settings.
- **Platform:** Windows configuration and OpenXR integration.
- **Testing:** unit tests, functional tests, packaged smoke tests and performance captures.

## Suggested source layout

```text
Source/Physica/
  Core/
  Science/{Mechanics,Thermodynamics,Electromagnetism,OpticsWaves,Quantum,Relativity,Astrophysics,NuclearParticle}/
  Experiments/  Interaction/  Education/  Presentation/  Audio/
  Platform/{Desktop,XR}/  Tests/
```

This is a logical structure; Claude Code should choose a buildable module arrangement for the approved engine version.

## Data model

Use data-driven experiment definitions (Primary Data Assets, Data Tables or a validated JSON pipeline). Each experiment definition includes a unique ID and version, world/exhibit IDs, title, learning objectives, fidelity label, inputs with types/units/bounds/defaults, model ID/parameters, outputs and units, assumptions/limitations, lesson/narration references and test case references. Machine-readable examples live in `config/`.

## Scientific calculation policy

- SI units internally.
- Constants centralized in one tested location.
- Use double precision for calculations where scale/dynamic range requires it.
- Keep display formatting separate from calculation.
- Do not hard-code the same constant in multiple systems.
- Provide validated conversion functions.
- Validate input range and finite values.
- Avoid unitless fields for physical quantities.

## Save system

Local save data should track accessibility settings, current world/exhibit, completed lessons, challenge results, preferences and progress. Version the save format and provide migration tests. Do not store unnecessary personal data.

## Localization

All learner-facing text, subtitles, tooltips and captions must be localization-ready. Do not concatenate English sentence fragments in code. Keep symbols and units consistent across locales.

## Plugin policy

Start with the minimum required plugins. Verify engine version, platform support, license and maintenance before enabling additional plugins. Record enabled plugins in `Documentation/TECHNICAL_DECISIONS.md`.

## Build pipeline

1. Validate source and configuration.
2. Run C++ build.
3. Run automation/unit tests.
4. Cook/package a development build.
5. Run smoke tests.
6. Capture logs and build metadata.
7. Package release candidate only after acceptance.

## Versioning

Pin the chosen Unreal Engine release, compiler, Windows SDK, Blender version, plugin versions and asset import conventions in `Documentation/ENVIRONMENT_AUDIT.md` and repository config after inspection. Avoid unverified latest/preview versions. Do not silently upgrade a production project.
