# QA Plan and Acceptance Criteria

## Test layers
1. Unit tests for scientific calculations and utility functions.
2. Data validation for world/experiment content.
3. Functional automation for interaction flows.
4. Visual inspection in Unreal Editor.
5. Packaged Windows smoke tests.
6. VR hardware comfort/performance tests.
7. Audio and subtitle QA.
8. Scientific and editorial review.
9. License/provenance audit.
10. Release regression.

## Critical acceptance rules
- No critical crash or progression blocker.
- No unexplained or unlabelled scientific simplification.
- No formula without units and test cases.
- No third-party asset without recorded provenance and rights review.
- No narration without approved script, subtitles and rights.
- No release claim of VR support before a real target headset test.
- No final hero asset without in-engine inspection.

## Test evidence
For each backlog item keep one or more of: test output/log; screenshot/video capture; performance profile; scientific reference calculation; asset inspection checklist; license snapshot/source link; reviewer sign-off.

## Performance reporting

Report platform, engine version, build configuration, resolution, headset and refresh rate, GPU/CPU, average/percentile frame timing where available, worst-case scene, memory, draw calls and known spikes. Do not report one FPS number without test conditions.

## Bug severity
- Blocker: build cannot launch, save corruption, scientific result materially wrong, unsafe/comfort-critical VR defect.
- Critical: core lesson/exhibit unusable, major crash, serious performance failure.
- Major: significant interaction or visual defect with workaround.
- Minor: low-impact polish issue.

All blockers and critical issues must be resolved before release candidate approval.
