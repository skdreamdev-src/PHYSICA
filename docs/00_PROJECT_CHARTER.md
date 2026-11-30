# Project Charter

## Identity

**Working title:** PHYSICA: THE LIVING UNIVERSE  
**Tagline:** Explore Everything. Understand Anything.  
**Product:** Premium interactive scientific museum and simulation experience.  
**Platforms:** Windows PC and VR.  
**Engine:** Unreal Engine 5, stable version selected after environment audit.  
**Development:** Claude Code-led implementation; Blender for original 3D production.

The name is a working product name, not a trademark or domain clearance. Run a trademark/name review before public launch.

## Mission

Make difficult scientific concepts understandable by letting learners see, manipulate, experiment, measure, predict and explain. The application should be engaging enough to invite exploration and rigorous enough not to misrepresent science.

## Audience

- Curious learners aged approximately 12+ (final age guidance and safeguarding policy to be decided).
- Students and educators.
- Families exploring science together.
- Science enthusiasts and museum visitors.
- Advanced learners who want to inspect assumptions, variables and equations.

The application is not a substitute for a formal physics course, laboratory training or professional scientific software.

## Product pillars

1. **Scientific honesty:** distinguish accurate models, educational simplifications and illustrations.
2. **Embodied learning:** manipulate exhibits and controls rather than only watch videos.
3. **Premium museum craft:** coherent architecture, original hero assets, cinematic lighting, polished audio and transitions.
4. **Accessible explanation:** multiple levels of explanation, captions, readable labels and repeatable lessons.
5. **Platform-aware immersion:** PC and VR share learning logic but use appropriate interfaces and performance budgets.
6. **Measurable learning:** every exhibit has objectives, feedback and an assessment or reflection.

## Scope

Eight connected worlds:
1. Mechanics
2. Energy & Thermodynamics
3. Electricity & Magnetism
4. Light & Waves
5. The Quantum World
6. Relativity
7. Cosmos & Astrophysics
8. Nuclear & Particle Physics

A central museum atrium is the navigation hub. The first release milestone is a fully developed vertical slice consisting of the atrium and the Relativity world's E=mc² flagship exhibit. All other worlds are planned content, not implied to be already built.

## Core loop

Arrive → choose a world → receive a short orientation → inspect a concept → manipulate one or more variables → observe a model → compare prediction with outcome → receive explanation → complete a challenge → save progress → explore another exhibit.

## Non-goals for initial release

- No mandatory online account or cloud service.
- No multiplayer/social system unless later approved.
- No claim to be a precision research simulator.
- No mobile VR target until specifically scoped.
- No real-world nuclear engineering or hazardous experiment instructions.
- No unreviewed generative-AI answers presented as authoritative science.

## Success measures

- A first-time learner can complete the flagship lesson without external instructions.
- Users can correctly explain rest-energy equivalence at an age-appropriate level after the lesson.
- The calculator passes exact reference tests and edge-case tests.
- PC and VR interactions are both usable and comfortable on declared target devices.
- Asset provenance is complete for all shipped third-party assets.
- All shipped voices, music and SFX have documented rights.
- No critical crashes or blockers in the release test suite.

## Decisions deliberately left open

- Exact Unreal Engine point release.
- Exact VR headset(s) and refresh-rate targets.
- Commercial vs educational/non-commercial distribution.
- Localization launch languages.
- Whether to ship on a storefront or direct download.
- Budget and human voice talent.

Claude Code should document recommendations and request approval for material decisions, while proceeding on safe, reversible implementation tasks.
