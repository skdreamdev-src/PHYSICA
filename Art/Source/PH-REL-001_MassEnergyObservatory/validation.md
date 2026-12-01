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
- **Unreal import inspection** (scale, normals, materials, collision). It can be scripted, but judging it needs a GPU workstation (D-006).
- Art-direction review against `docs/design_reference/generated_images/05_E_MC2_Flagship_Exhibit.jpg` by a human.
