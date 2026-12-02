# Build results, 2026-12-01

Unreal Engine 5.8.3, MSVC 14.44, Windows 10 SDK 10.0.22621, Win64. Built after the last code change of the day with the scripts named below; the full logs stay on the development PC (`TestResults/` is not versioned).

| Target | Configuration | Result | Compiler warnings | Time | Run |
|---|---|---|---|---|---|
| PhysicaEditor | Development | Succeeded | 0 | 25 s (incremental) | `build-20261201-180646`, by `scripts/Test-Physica.ps1` |
| Physica (game) | Development | Succeeded | 0 | 230 s | `build-20261201-204424`, by `scripts/Build-Physica.ps1 -Target Game` |
| Physica (game) | Shipping | Succeeded | 0 | 76 s | `build-20261201-204814`, by `scripts/Build-Physica.ps1 -Target Game -Configuration Shipping` |

In the Shipping build the content catalog applies the release gate, the test module is excluded and the showcase command is compiled out (`Documentation/BUILD_STATUS.md`). The game has been compiled, not yet packaged (cooked) into an installable build.
