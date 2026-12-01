# PH-REL-001 Mass-Energy Observatory: asset brief

**Source brief:** docs/assets/CUSTOM_MODEL_BRIEFS.md PH-REL-001.
**Exhibit:** EXP-REL-001 (World 06 Relativity, flagship).
**Status:** v0.3 procedural detail blockout (arc segments, dials and buttons are separate meshes Unreal drives). Not final hero art (CLAUDE.md 1.1).

## Purpose

A circular precision instrument where visitors set a mass and compare initial and final mass. The visual story is measurement and equivalence, never explosion or disappearance.

## Parts and functions

| Part | Function | Moving? |
|---|---|---|
| Plinth with engraved gold scale (180 ticks) | Base; reads as a calibrated instrument | No |
| Calibration ring on 4 posts, with its own scale | Frames the exhibit; scale reference | No |
| Segmented energy arc: 24 emissive segments over 270° | Shows the proportional result (P2-006 scale mapping); open towards the console | Segments light per result |
| Central column and collar | Carries the balance and chamber | No |
| Sample carousel with 6 holders | Mass selection | Rotates about Z (own pivot) |
| Balance beam, pans and counterweights | Compares initial and final mass | Tilts about its centre (own pivot) |
| Capsule chamber: thin-walled glass with end caps and stays | Transparent protective enclosure around the sample | No |
| Sample capsule | The mass being measured | Swappable |
| Console: desk 0.85 m with knee space, angled panel, 60 × 35 cm screen, 4 dials (mass, unit, mode, precision), Run and Reset | Tactile controls; usable standing or seated; they operate the experiment (VIS-006) | Dials turn and buttons press (separate meshes) |

## Scale and orientation

- Metric, 1 unit = 1 m. Z up.
- Visitors approach from −Y. The console is at y = −2.75 m, outside the plinth's 2.1 m radius.
- Overall bounds 4.2 × 5.1 × 1.9 m.

## Materials

Relativity palette (docs/03): graphite composite, satin titanium, engraved gold, ceramic, tactile polymer and protective glass. Emission is used only for active data: the energy arc and the console screen.

## Collision

Unreal `UCX_` convex proxies:
- the plinth cylinder;
- the central column and chamber;
- the console box.

They are exported in the FBX, excluded from render and from the glTF.
