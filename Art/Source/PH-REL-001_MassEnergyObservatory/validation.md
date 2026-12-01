# PH-REL-001 validation (v0.2)

**Generated:** 2026-11-30 with Blender 5.3.0, headless (`model.py`). The machine-readable report is `validation.json`.

## Automated checks

| Check | Result |
|---|---|
| Script runs headless and deterministically | Pass (about 30 s on CPU, including two renders) |
| Mesh objects | 71 (68 render meshes + 3 `UCX_` collision proxies) |
| Render triangles | 32,508 (budget not yet set; needs the target headset, D-007) |
| Bounds | 4.2 × 5.125 × 1.875 m, real-world scale |
| Every render mesh has a material and UVs | Pass (smart-projected UVs) |
| Non-manifold edges | 0 reported |
| Unapplied object scale | None |
| Outputs | `source.blend`; four FBX files (base with collision and sockets, carousel, balance beam, pan); GLB of the whole model without collision; beauty and clay previews. All present. |

## Visual inspection of the preview renders

**Fixed in this version.** The first render looked wrong:
- the collision proxies were being rendered;
- one proxy's top face z-fought with the deck (dark triangles);
- the lighting was overexposed;
- the solid glass read as a milky rod.

All four were fixed: collision is hidden from render, lighting is rebalanced, and the glass is now a thin-walled tube. The renders from before and after these fixes were compared directly.

**What reads correctly now:**
- the calibrated scales;
- the segmented arc, open towards the visitor;
- the slim column and carousel;
- the balance beam with pans and counterweights;
- the capsule visible inside the glass;
- the console's knee space, screen, dials and buttons.

## Not done (required before "final hero model", docs/10 and the docs/03 quality bar)

- Hand-modelled detail: panel seams, fasteners, cable routing, engraved numerals and labels on the scales.
- Texture sets (albedo, roughness, normal) and a texel-density plan. Current materials are flat PBR values.
- LOD1/LOD2. Wait for the target headset's budget.
- Animation of the moving parts. They are separate meshes on sockets, and the beam tilts from the experiment result; there is no carousel motion or easing.
- **Visual check of the Unreal import** (normals, shading, materials in the viewport). The import itself is now scripted and checked (see below); judging how it looks needs a GPU workstation (D-006).
- Art-direction review against `docs/design_reference/generated_images/05_E_MC2_Flagship_Exhibit.jpg` by a human.

## Unreal import (2026-12-01)

`scripts/Import-ArtAsset.ps1 -Asset PH-REL-001_MassEnergyObservatory` imports four FBX files headless, with the settings in `unreal_import.json`, into `/Game/Art/Exhibits/REL001`:

| Mesh | Triangles | Contents |
|---|---:|---|
| `SM_REL001_MassEnergyObservatory` | 27,556 | Everything fixed, 3 collision hulls, sockets `Carousel`, `BalancePivot`, `PanHook_L`, `PanHook_R` and `ConsoleScreen` |
| `SM_REL001_SampleCarousel` | 2,852 | Carousel and holders, pivot on the column axis |
| `SM_REL001_BalanceBeam` | 868 | Beam and counterweights; pivot at the beam's fulcrum |
| `SM_REL001_BalancePan` | 616 (placed twice) | Pan and hanger rod; pivot at the hook, so the pan hangs from it |

The automation test `Physica.Assets.REL001.ImportMatchesBlenderReport` compares each Unreal mesh with `validation.json`. All checks pass:
- size, with Blender's +Y mirrored to Unreal's -Y;
- pivot position;
- triangles, which together equal Blender's 32,508 (the pan counted once per placement);
- material slots;
- `UCX_` collision hulls;
- socket positions, mirrored like the bounds;
- Nanite off and one LOD, both deliberate until the target hardware is known.

`APhysicaMassEnergyExhibit` assembles the meshes and tilts the beam from the experiment result. The pans follow their hooks but stay upright, and the exhibit panel is shown on the console screen at the `ConsoleScreen` socket (`Physica.Presentation.Exhibit.MassEnergyObservatory`).

**Bugs this found and fixed:**
- The first import was 100 times too small, because Unreal was told not to convert the FBX's metres. At that scale the importer also discarded about 12,000 triangles as degenerate.
- No collision was imported. When Unreal combines meshes, it attaches a `UCX_` proxy only if the proxy is named after one of the render meshes. The proxies are now `UCX_GEO_Plinth_00`, `UCX_GEO_CentralColumn_01` and `UCX_GEO_ConsoleDesk_02`.
- Re-importing over an existing asset kept the old import options, so the script now clears the asset's own folder first.
- The import merged every part into one mesh, so nothing could move. The carousel and beam are now exported separately, with their pivots at the origin.
- **Found by visual review (D-017, 2026-12-01):** the pans were part of the beam mesh, so they tipped with it and their hanger rods leaned. On a real balance the pans hang straight down. The pans are now a separate mesh hanging from hook sockets at the beam ends.
- The socket test did not mirror Y. Every socket used to sit at Y = 0, so this only showed when `ConsoleScreen` was added.

**Known quirk:** the legacy FBX importer gives each socket a 180-degree flip (pitch 0, yaw 180, roll 180), even when exported in Blender's own axes. The Blender pivots have no rotation, so the exhibit uses socket positions only.

Materials are the importer's flat-colour materials, not production materials. Lightmap UVs are not generated, because the project uses dynamic lighting only (`r.AllowStaticLighting=False`).
