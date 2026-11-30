# Audio, Voice and Music Bible

## Audio vision

Audio should make PHYSICA feel inhabited, premium and emotionally engaging without becoming loud or fatiguing. The museum has a quiet, intelligent sonic identity. Each world has its own soundscape, but transitions and UI feedback remain part of one coherent brand.

## Required buses
- Master
- Music
- Ambience
- Voice / Narration
- UI
- SFX / Interaction
- Optional Accessibility Cues

Each bus must have an independent user control. Provide master mute and restore defaults. Do not make essential information available through sound alone.

## Narration voice direction
- One consistent principal narrator for the initial release.
- Natural, clear, warm, confident and curious; not theatrical or sales-like.
- Precise pronunciation of scientific terms, symbols and unit names.
- Short sentences, well-timed pauses and a natural rhythm.
- Beginner-facing copy first; optional deeper narration follows.
- Record separate language tracks; do not use automatic translation as final narration without human review.

## Voice production specification
- Record in a treated environment with a suitable microphone and pop filter.
- Capture clean takes with room tone.
- Edit mouth noise, clicks and distracting breaths without making the voice unnatural.
- Use consistent loudness and tonal balance across all clips.
- Export a lossless master and the engine delivery format; use consistent sample rate/bit depth selected for the project pipeline.
- Keep script, take ID, speaker, language, rights, edit version and file path in a voice asset register.
- Create subtitles from the approved script and verify synchronization against final audio.

## Music direction

Original cinematic electronic/orchestral hybrid: restrained, curious, expansive and elegant. Avoid constant trailer-style percussion. Use adaptive stems or layered loops where useful, with calm sections for reading and experiments.

Each world needs an ambient bed, exploration layer, exhibit activation accent, transition cue and optional discovery/reward cue. Music must not mask narration or interaction feedback.

## World sound palettes
- Atrium: spacious air, subtle mechanical movement, soft harmonic textures.
- Mechanics: precise mechanical ticks, calibrated impacts, subtle kinetic movement.
- Energy/thermal: soft thermal flow, low mechanical hum, restrained valve and pump sounds.
- Electromagnetism: smooth electric hum, controlled coil resonance, magnetic interaction accents.
- Light/waves: airy tones, filtered sweeps and harmonic wave textures.
- Quantum: sparse, delicate, abstract textures; never imply that subatomic events literally sound like synthesized beeps.
- Relativity: deep resonant tones, clockwork detail and slow spatial movement.
- Cosmos: wide, low-density soundscape with restrained stellar and orbital motifs.
- Nuclear/particle: detector ticks, controlled accelerator ambience and short collision accents.

## Spatial audio and VR
- Spatialize interactive objects and world-local emitters where beneficial.
- Keep narration intelligible and anchored to the user or a chosen guide position.
- Avoid constant low-frequency rumble and sudden high-volume events.
- Provide reduced spatial movement / mono compatibility options where needed.

## Mix and QA
- Use loudness targets consistently across all clips; decide numeric targets after platform and delivery format are confirmed.
- No clipping, abrupt loop seams, clicks, missing subtitles or contradictory voice text.
- Verify mix on headphones, ordinary speakers and the target VR headset.
- Include voice ducking as an option, not an unavoidable behavior.
- Test all volume controls and mute states in packaged builds.

## Asset rights

Only original or correctly licensed music, recordings and SFX may ship. Keep written performer agreements and usage scope for commissioned voices. Verify per-file license/attribution for online sound effects. Do not assume a sample pack's preview track or bundled loops have the same license as its website images.
