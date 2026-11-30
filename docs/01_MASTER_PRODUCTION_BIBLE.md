# Master Production Bible

## 1. Experience overview

PHYSICA is a futuristic interactive science museum that feels like a coherent place rather than a menu with unrelated mini-games. The central atrium is a monumental indoor environment containing a luminous, abstract universe installation and eight clearly identifiable portals or galleries. Every world has a recognizable architectural language while preserving the same premium design system.

## 2. Main spaces

### Central Atrium — The Observatory
- Grand vertical volume with a central suspended cosmic sculpture.
- Eight world gateways arranged as an intuitive ring or radial promenade.
- Orientation desk, progress wall, accessible seating and a quiet reflection zone.
- World portals use distinct silhouettes and restrained accent colors; no portal should rely on color alone for identification.
- Distant environmental activity provides scale without distracting from navigation.
- Include a clear route back to the hub from every exhibit.

### Orientation Gallery
- Teaches controls for PC and VR separately.
- Includes a safe object-grab demonstration, UI explanation, teleport/snap-turn practice and subtitle/audio settings.
- Can be skipped but must remain accessible from the pause/settings menu.

### Science Library
- Searchable glossary, units, equations, assumptions, biographies where licensed/appropriate, and citations.
- Every scientific exhibit links to relevant glossary entries and sources.

## 3. World identity

Each world specification defines architecture, palette, hero object, exhibit list, learning goals and scientific caveats. Use shared wayfinding but avoid repeating the same room shell, hero model or identical VFX composition. Reuse modular structural parts only when they genuinely belong to the same architectural kit.

## 4. Player/user profile

The experience is non-combat and non-competitive by default. The user is an explorer/learner. Progress is based on discovery and understanding, not speed or failure penalties. Challenges invite prediction and explanation.

## 5. Interaction vocabulary

- **Select:** focus an exhibit or UI option.
- **Inspect:** open a contextual information panel.
- **Grab/manipulate:** move a supported physical object or control.
- **Adjust:** change a scientific variable through a slider, dial, knob or numeric entry.
- **Run/pause/reset:** control an experiment.
- **Compare:** show predicted and observed results.
- **Explain:** open a concise explanation, a deeper explanation and a mathematical view.
- **Reflect:** answer a prediction or post-experiment question.

No button, handle, dial or prop should imply an interaction that is not implemented. Provide visible affordances and feedback.

## 6. Lesson structure

Every lesson should include:
1. One-sentence hook.
2. Learning objectives (1–3).
3. A concrete question or prediction.
4. A guided experiment with one primary variable at a time.
5. A result display with units.
6. Explanation at beginner level.
7. Optional deeper explanation and equations.
8. A limitation/assumption note.
9. One transfer challenge.
10. A concise recap.

## 7. Explanation levels

- **Discover:** plain language, analogy used carefully, no unexplained formula.
- **Explore:** variables, diagrams, units and cause/effect.
- **Investigate:** equations, assumptions, approximations and model limits.

Never hide important caveats from the Investigate layer. Avoid analogies that create false physical pictures; explicitly state where an analogy stops working.

## 8. Navigation and session flow

- Start at the museum welcome area or saved resume point.
- The user can reach any unlocked world from the atrium.
- No world should trap the user in an exhibit.
- Autosave progress at safe checkpoints; manual resume must not depend on network availability.
- Provide a quick-return-to-atrium action in desktop and VR.
- Reduce forced interruptions; narration can be paused/replayed.

## 9. Tone and writing

Curious, intelligent, welcoming and precise. Avoid childish over-excitement, fake certainty or excessive jargon. Narration should sound like a skilled museum educator speaking to an interested visitor. Technical labels should be concise and consistent.

## 10. Content safety and trust

- Clearly label artistic representations.
- Do not imply a visual explosion is a literal scale model of an event.
- Do not use dangerous real-world procedures as interactive instructions.
- Include source references for factual claims and constants.
- Make uncertainty visible where the science itself is probabilistic or model-dependent.
