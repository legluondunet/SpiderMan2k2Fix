# Development roadmap

1. Inventory original PC discs and clean installation. Identify editions, executable hashes, installer format, graphics/audio/input imports and official patch provenance. Establish an untouched baseline on Windows and Wine.
2. Implement deterministic installation and receipts for verified editions; reject unknown executables before applying version-dependent hooks. No bundled game files. Single Windows x86 release executable, one build artifact per test, short CI artifact retention.
3. Fix reproducible compatibility problems. Establish display and input behavior before modification. Borderless fullscreen, desktop resolution, DPI awareness, Alt+Tab, correct 3D aspect and 4:3 UI, SDL3 gamepad support and keyboard fallback.
4. Measure original frame timing and behavior; select a safe cap from evidence rather than assuming 30 or 60 FPS. Test gameplay, scripts, cinematics and menus.
5. Investigate Xbox-exclusive Kraven missions using legally supplied Xbox and PC data. Compare resource formats, mission tables, scripts, localization, cutscenes, unlocks and progression. Confirm whether an existing converter works and its license before reuse. Optional import must leave the base PC edition usable; no proprietary resources in releases.
6. Compare original PC and Xbox visuals and controls. Restore only verified differences with measurable or visible benefit. Keep native Xbox recompilation as a separate reference, not a dependency.

## References

- https://www.pcgamingwiki.com/wiki/Spider-Man_(2002)
- https://github.com/xdivorex-gif/spiderman-2002-pc
- https://www.wsgf.org/dr/spider-man-movie
- https://www.mobygames.com/game/6217/spider-man/

## Acceptance policy

Reproduce bugs before changing behavior. Validate changes on authenticated binaries. Do not claim compatibility or imported content until tested. No release before a usable baseline exists.

Managed runtime DLL updates: identical DLLs remain untouched; changed DLLs supplied by SpiderMan2k2Fix are replaced without persistent backups. All runtime DLLs are located beside game/SpiderMan.exe. Preserve unrelated original game files. Test successful replacement, identical-file handling and failure behavior before enabling runtime updates.
