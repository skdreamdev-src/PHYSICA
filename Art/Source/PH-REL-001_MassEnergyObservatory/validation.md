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
| Outputs | `source.blend`, FBX (with collision), GLB (without collision), beauty preview and clay preview. All present. |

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
- Rigging or sockets for the moving parts. Pivots exist; Unreal-side animation does not.
- **Visual check of the Unreal import** (normals, shading, materials in the viewport). The import itself is now scripted and checked (see below); judging how it looks needs a GPU workstation (D-006).
- Art-direction review against `docs/design_reference/generated_images/05_E_MC2_Flagship_Exhibit.jpg` by a human.

## Unreal import (2026-12-01)

`scripts/Import-ArtAsset.ps1 -Asset PH-REL-001_MassEnergyObservatory` imports the FBX headless with the settings in `unreal_import.json`, into `/Game/Art/Exhibits/REL001`. The automation test `Physica.Assets.REL001.ImportMatchesBlenderReport` then compares the Unreal asset with `validation.json`:

| Check | Result |
|---|---|
| Size (420 x 512.5 x 187.5 cm), Z up, pivot on the floor | Pass |
| LOD0 triangles equal Blender's render triangles (32,508) | Pass |
| 8 material slots, named and assigned as in Blender | Pass |
| 3 convex collision hulls from the `UCX_` proxies, no auto-generated hulls | Pass |
| Nanite off; one LOD | Pass (both deliberate until target hardware is known) |

**Bugs this found and fixed:**
- The first import was 100 times too small, because Unreal was told not to convert the FBX's metres. At that scale the importer also discarded about 12,000 triangles as degenerate.
- No collision was imported. When Unreal combines meshes, it attaches a `UCX_` proxy only if the proxy is named after one of the render meshes. The proxies were named after the whole asset, so they are now `UCX_GEO_Plinth_00`, `UCX_GEO_CentralColumn_01` and `UCX_GEO_ConsoleDesk_02`.
- Re-importing over an existing asset kept the old import options, so the script now clears the asset's own folder first.

**Limitation:** the import merges every part into one static mesh. The carousel and balance beam lose their own pivots, so they cannot rotate in Unreal yet. Animating them (P2-006) needs them exported as separate meshes.

Materials are the importer's flat colour materials, not production materials. Lightmap UVs are not generated, because the project uses dynamic lighting only (`r.AllowStaticLighting=False`).

