# Blender Original Asset Production Pipeline

## Objective

Use Blender to create original, production-ready models when no suitable free asset meets the quality and licensing rules. Claude Code should automate repeatable parts with Blender Python and keep `.blend` source files.

## Per-asset packet
- Asset ID and world/exhibit.
- Purpose and user interaction.
- Reference board or approved concept description.
- Orthographic views where geometry is complex.
- Dimensions and real-world scale.
- Required moving parts and articulation.
- Material list and surface intent.
- UV/texture requirements.
- LOD and collision requirements.
- Pivot and export orientation.
- In-engine lighting preview.
- Performance budget.
- Acceptance checklist.

Use `templates/ASSET_SPEC_TEMPLATE.md`.

## Modeling sequence
1. Blockout silhouette and dimensions.
2. Validate function and ergonomics in the exhibit.
3. Build primary forms and moving parts.
4. Refine bevels, panel gaps, fasteners and details where visible.
5. Create clean topology and shading.
6. UV unwrap and pack to planned texel density.
7. Create PBR materials and texture sets.
8. Add collision proxies and LODs.
9. Set origin/pivot and apply transforms as needed.
10. Export engine-ready version.
11. Import into Unreal and inspect scale, normals, materials, collision and animation.
12. Capture preview render and record version/hash.

## Technical standards
- Work to real-world scale, usually metric.
- Keep collections organized: `GEO`, `DETAIL`, `COLLISION`, `LIGHTS`, `CAMERAS`, `EXPORT`.
- Use object and material naming conventions.
- Avoid non-manifold geometry on production hard-surface meshes unless intentionally required.
- Apply modifiers when stable and appropriate; retain editable source where possible.
- Avoid excessive microgeometry that does not read at target distance.
- Build modular moving parts as separate objects with tested pivots.
- Create a simplified collision proxy; do not use the full render mesh as complex collision by default.
- Provide LOD0/LOD1/LOD2 for important assets when justified by profiling.
- Preserve source `.blend` and export files.

## Automation
- Inspect installed Blender version first.
- Run background scripts with logs and nonzero exit codes on failure.
- Make scripts idempotent where possible.
- Validate output existence, object count, material assignments, transforms and export file size.
- Do not overwrite approved assets without version increment and backup.

## Starter script

`scripts/blender/build_relativity_exhibit_blockout.py` creates a simple graybox/proof-of-pipeline only. Claude Code must replace/refine it into the final unique hero asset using `CUSTOM_MODEL_BRIEFS.md`. It is not approved final art.
