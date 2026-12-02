# Development roadmap

**Target revision (2026-12-02): official PC patch 1.3 is required for future game runtime development.** The current reference PC-20020410-A is an unpatched extraction baseline only. Keep its known checks and the existing installer until the official update's inputs, output files, edition compatibility and hashes are verified. No unpatched graphics changes or speculative version-dependent addresses. Static inspection of the supplied 1.3 installer reveals 52 differential PKG updates, eleven of whose input paths are absent from our merged Setup/Data baseline. Investigate CD1 Setup.exe before treating the extraction as complete. First validate first-level gameplay on the official patched game, then resume fullscreen borderless, aspect and FPS work. See [official patch migration](research/official-patch-1.3.md).

1. Inventory original PC discs and clean installation. Identify editions, executable hashes, installer format, graphics/audio/input imports and official patch provenance. Establish an untouched baseline on Windows and Wine.
2. Implement deterministic installation and receipts for verified editions; reject unknown executables before applying version-dependent hooks. No bundled game files. Single Windows x86 release executable, one build artifact per test, short CI artifact retention.
3. Fix reproducible compatibility problems. Establish display and input behavior before modification. Borderless fullscreen, desktop resolution, DPI awareness, Alt+Tab, correct 3D aspect and 4:3 UI, SDL3 gamepad support and keyboard fallback.
4. Default requested FPS cap is 60, configurable through [Graphics] FPSLimit. Measure native frame timing and validate gameplay, scripts, cinematics and menus at 60 and lower caps. Do not equate render cap with simulation timing. Correct reproducible timing issues before declaring 60 FPS supported.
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

## Graphics target

Always use a desktop-sized borderless window (planned). AspectRatio=auto uses desktop aspect; AspectRatio=4:3 centers a pillarboxed/letterboxed 4:3 scene. Preserve 4:3 HUD/menu geometry separately and avoid stretching 3D; camera projection and actual Direct3D device behavior remain to implement and validate. Existing INIs without Graphics settings use auto and 60 without being rewritten. FPSLimit valid range 1–240 is a provisional configuration bound, not a promise of supported rates. The current build computes and reports the requested geometry and timing only; no in-game graphics changes yet.
