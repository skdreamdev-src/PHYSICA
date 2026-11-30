# Asset Acquisition, Provenance and Quality Pipeline

## Priority order
1. Find a high-quality free asset with a compatible license and format.
2. Verify the exact asset's terms, source and technical quality.
3. Import a test copy and validate scale, UVs, materials, normals, collision and platform performance.
4. Record full provenance in `docs/assets/ASSET_REGISTER.csv`.
5. If no asset meets the quality bar, create an original Blender asset from an approved brief.

## Asset quality rubric (score 0–5 each)
- Visual fidelity and realism.
- Scientific/functional correctness.
- Silhouette uniqueness.
- Topology and shading quality.
- UV and texture quality.
- Material quality.
- Scale and proportions.
- Optimization and LOD readiness.
- Collision/pivot suitability.
- License clarity and provenance.

Do not accept an asset that fails license clarity or scientific correctness, regardless of its visual score. Set a project-specific passing threshold before production; hero assets should score at least 4/5 in visual, uniqueness, technical and scientific categories after inspection.

## Source policy

See `docs/assets/SOURCING_SHORTLIST.md`. Poly Haven and ambientCG document CC0 licensing for their downloadable assets. Fab offers different license types; verify each listing and tier. Any other library must be reviewed asset-by-asset.

## Import conventions
- Preserve original download in a controlled source directory when license permits.
- Keep normalized game-ready export separate from source.
- Use meaningful naming: `PH_[WORLD]_[CATEGORY]_[NAME]_v###`.
- Record real-world scale or intentional scale factor.
- Use consistent units and axis conventions; validate through a test export/import round trip.
- Generate collision meshes and LODs appropriate to interactivity and platform.
- Use texture resolutions based on visible pixel density and target hardware.

## Asset provenance record

Required fields: Asset ID, title, creator, source URL, platform/library, license identifier, license URL, attribution text, downloaded date, source hash, file path, modification notes, project locations, approval and reviewer.

## Free does not mean unrestricted

A free download may require attribution, prohibit redistribution, have a professional tier, or include third-party content with different terms. Keep the exact license text or a snapshot of the source listing where permitted. Recheck terms before release.
