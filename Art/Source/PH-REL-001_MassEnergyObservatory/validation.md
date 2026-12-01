# PH-REL-001 validation (v0.3)

**Generated:** 2026-12-01 with Blender 5.3.0, headless (`model.py`). The machine-readable report is `validation.json`.

## Changes in v0.3 (2026-12-01)

Made so Unreal can drive the parts the visual review found static or decorative (`Documentation/VISUAL_REVIEW.md`):
- **Energy arc:** the 24 segments are numbered in the order they light. Segment 01 is at the visitor's left; they sweep clockwise over the back to 24 at the visitor's right. One segment mesh is exported and Unreal places it at 24 sockets (`ArcSegment_01` to `_24`), so each segment can light on its own (P2-006).
- **Dials:** each dial has a white pointer at 12 o'clock and its own collision proxy. One dial mesh is exported and placed at 4 sockets (`ConsoleDial_01` to `_04`), so the dials can turn and be pointed at (VIS-006).
- **Buttons:** one button mesh with a collision proxy, placed at 2 sockets (`ConsoleButton_Run`, `ConsoleButton_Reset`).
- **Buttons now sit on the panel.** They were placed at the panel centre's height, but the panel slopes down towards the visitor, so they floated 1.6 cm above it (VIS-013). They are now placed in the panel's own frame.
- **Console screen enlarged** from 56 × 26 cm to 60 × 35 cm, so text of about 1 degree fits in a headset (VIS-005).
- **Console panel extended 8 cm up the slope.** The panel is set into the desk, and its lowest 11 cm lie under the desk top. The enlarged screen's bottom edge and the button labels were buried there (VIS-016). Everything on the panel is now placed in the panel's own frame, within its visible 39 cm: the screen, then dials and buttons in two rows on the right.
- **Desk collision** now stops at the desk top, so the interaction ray reaches the controls above it.
- Export bounds are measured from vertices, because rotated exports make bounding-box corners too large.

## Automated checks

| Check | Result |
|---|---|
| Script runs headless and deterministically | Pass (about 30 s on CPU, including two renders) |
| Mesh objects | 81 (72 render meshes + 9 `UCX_` collision proxies: plinth, column, desk, 4 dials, 2 buttons) |
| Render triangles | 32,556 (budget not yet set; needs the target headset, D-007) |
| Bounds | 4.2 × 5.125 × 1.875 m, real-world scale |
| Every render mesh has a material and UVs | Pass (smart-projected UVs) |
| Non-manifold edges | 0 reported |
| Unapplied object scale | None |
| Copies of a part are identical (triangles) | Pass (arc segments, dials, buttons, pans) |
| Outputs | `source.blend`; seven FBX files (base with collision and 35 sockets, carousel, beam, pan, arc segment, dial, button); GLB of the whole model without collision; beauty and clay previews. All present. |

## Visual inspection

**Blender previews (v0.2):** the first render showed four problems, all fixed then:
- the collision proxies were being rendered;
- one proxy z-fought with the deck;
- the lighting was overexposed;
- the solid glass read as a milky rod.

The v0.3 previews look the same apart from the parts listed above.

**Unreal renders:** see `Documentation/VISUAL_REVIEW.md` for the 2026-12-01 reviews, rendered in the real engine without hardware (D-017).

## Not done (required before "final hero model", docs/10 and the docs/03 quality bar)

- Hand-modelled detail: panel seams, fasteners, cable routing, engraved numerals and labels on the scales.
- Texture sets (albedo, roughness, normal) and a texel-density plan. Materials are built from flat PBR values (see below).
- LOD1/LOD2. Wait for the target headset's budget.
- Art-direction review against `docs/design_reference/generated_images/05_E_MC2_Flagship_Exhibit.jpg` by a human.

## Unreal import

`scripts/Import-ArtAsset.ps1 -Asset PH-REL-001_MassEnergyObservatory` imports seven FBX files headless, with the settings in `unreal_import.json`, into `/Game/Art/Exhibits/REL001`:

| Mesh | Triangles | Placed | Contents |
|---|---:|---:|---|
| `SM_REL001_MassEnergyObservatory` | 20,348 | 1 | Everything fixed, 3 collision hulls, 35 sockets |
| `SM_REL001_SampleCarousel` | 2,852 | 1 | Carousel and holders, pivot on the column axis |
| `SM_REL001_BalanceBeam` | 868 | 1 | Beam and counterweights; pivot at the fulcrum |
| `SM_REL001_BalancePan` | 616 | 2 | Pan and hanger rod; pivot at the hook |
| `SM_REL001_EnergyArcSegment` | 228 | 24 | One arc segment, centred on +X |
| `SM_REL001_ConsoleDial` | 392 | 4 | Dial and pointer, axis on +Z; 1 collision hull |
| `SM_REL001_ConsoleButton` | 108 | 2 | Button, axis on +Z; 1 collision hull |

The automation test `Physica.Assets.REL001.ImportMatchesBlenderReport` compares each Unreal mesh with `validation.json`. All checks pass:
- size, with Blender's +Y mirrored to Unreal's -Y;
- pivot position;
- triangles, which together equal Blender's 32,556 (each mesh counted once per placement);
- material slots;
- `UCX_` collision hulls;
- socket positions, mirrored like the bounds;
- Nanite off and one LOD, both deliberate until the target hardware is known.

`APhysicaMassEnergyExhibit` assembles the meshes. It turns the parts it places several times (segments about the column axis, dials and buttons onto the 20-degree panel), because Unreal uses socket positions only (see the quirk below).

**Materials:** `scripts/Build-ArtMaterials.ps1` builds three master materials (opaque surface, translucent glass, emissive indicator) and one instance per Blender material from `unreal_materials.json`. The exhibit replaces the importer's flat materials by slot name. Colours, metallic and roughness are checked against `model.py` by `scripts/tests/test_art_materials.py`, and the built instances against the JSON by `Physica.Assets.REL001.MaterialsMatchDefinitions`.

**Bugs the import pipeline found and fixed:**
- The first import was 100 times too small, because Unreal was told not to convert the FBX's metres. At that scale the importer also discarded about 12,000 triangles as degenerate.
- No collision was imported. When Unreal combines meshes, it attaches a `UCX_` proxy only if the proxy is named after one of the render meshes, so the proxies are named after the part they enclose.
- Re-importing over an existing asset kept the old import options, so the script now clears the asset's own folder first.
- The import merged every part into one mesh, so nothing could move. Moving parts are now exported separately, with their pivots at the origin.
- **Found by visual review (D-017):** the pans were part of the beam mesh and tipped with it (VIS-001); the buttons floated above the panel (VIS-013).
- The socket test did not mirror Y. Every socket used to sit at Y = 0, so this only showed when `ConsoleScreen` was added.

**Known quirk:** the legacy FBX importer gives each socket a 180-degree flip (pitch 0, yaw 180, roll 180), even when exported in Blender's own axes. The Blender pivots have no rotation, so the exhibit uses socket positions only.

Lightmap UVs are not generated, because the project uses dynamic lighting only (`r.AllowStaticLighting=False`).
