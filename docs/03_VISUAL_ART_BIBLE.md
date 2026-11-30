# Visual Art Bible

## Art direction statement

A futuristic interactive science museum: architectural, immersive, precise and cinematic. It should feel like a world-class research institution imagined several decades ahead, not a neon nightclub or generic sci-fi corridor. The exhibits are the stars. Architecture frames them; lighting guides attention; VFX explains scientific ideas.

## Visual hierarchy
1. Hero exhibit silhouette.
2. Scientific interaction controls.
3. Result visualization and labels.
4. Wayfinding and contextual explanation.
5. Atmospheric detail.

Atmosphere must never obscure labels, controls or scientific content.

## Material language
- Architectural finishes: dark mineral composites, satin metal, glass, ceramic, restrained translucent panels.
- Warm touch surfaces: tactile metal, matte polymer or subtle fabric where users interact.
- Scientific visualization: luminous emission reserved for active data, field traces and selected elements.
- Avoid mirror-like surfaces everywhere; reflection noise reduces readability and performance.
- PBR materials must use plausible roughness/metalness values and consistent scale.

## Lighting language
- Large architectural key lights and controlled practical fixtures.
- Volumetric beams only where atmosphere has a clear composition purpose.
- High contrast around hero objects, but maintain shadow detail.
- Use baked/static lighting where suitable for VR; evaluate dynamic lighting features against target hardware.
- Provide a reduced-effects option.

## Color system

Use neutral architectural foundations with a controlled world accent. Pair every color with iconography, text and silhouette; never rely on color alone.

| World | Accent direction | Shape/motif |
|---|---|---|
| Mechanics | amber / warm white | arcs, trajectories, calibrated rings |
| Energy & Thermodynamics | orange / white | gradients, thermal bands, cycles |
| Electricity & Magnetism | cyan / indigo | field loops, circuit paths |
| Light & Waves | prism spectrum | wavefronts, lenses, diffraction lines |
| Quantum | violet / cool white | probability volumes, discrete states |
| Relativity | deep blue / gold | spacetime grids, clock faces |
| Cosmos | deep violet / stellar gold | orbital paths, star fields |
| Nuclear & Particle | teal / magenta accents | collision tracks, detector layers |

## Model quality bar
- Unique silhouette and functional detail for every hero model.
- Scientifically recognizable proportions when the object represents a real instrument or physical object.
- Deliberate topology, UVs, smoothing, bevels and material breakup.
- No obvious texture stretching, floating intersections, z-fighting or accidental sharp edges.
- Appropriate real-world scale or a clear label when scale is intentionally enlarged.
- Include a technical inspection turntable and in-engine lighting review.

## PC vs VR visual treatment

PC may use higher texture resolution, denser particles, more advanced reflections and longer draw distance where hardware supports it. VR uses the same art identity but simplified materials, controlled overdraw, fewer transparent layers, restrained post-processing and robust frame pacing. Do not let the desktop screenshot dictate the VR configuration.

## Originality rule

Free assets may support background dressing but should not dominate the signature look. Customize permitted assets only within license terms. Create original hero exhibits and signature architectural elements when no suitable model exists.
