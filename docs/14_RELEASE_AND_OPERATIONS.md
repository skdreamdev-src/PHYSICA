# Release and Operations Plan

## Release channels

Keep internal development builds separate from release candidates and public builds. Use a semantic version scheme and record the engine/toolchain version with every build.

## Package contents
- Windows packaged build.
- VR package/build appropriate to the confirmed headset/runtime and distribution route.
- User guide and controls reference.
- Accessibility and comfort guide.
- Credits and third-party attributions.
- License notices required by bundled content.
- Version/build manifest.
- Known issues and support contact.

## Data and privacy

MVP should operate locally without mandatory account creation. Explain what local save data stores. Do not collect telemetry or personal data without a separately reviewed privacy design and user notice.

## Release checklist
- Clean build on the declared toolchain.
- Fresh-machine install/launch test.
- Save/load migration test.
- PC input and graphics configuration test.
- Real headset launch and comfort test.
- Captions/voice and audio mix test.
- Scientific reference test suite passes.
- License and attribution audit passes.
- No debug menus, editor assets, developer paths or secrets in package.
- Changelog, version manifest and user documentation updated.
