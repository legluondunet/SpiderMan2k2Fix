# SpiderMan2k2Fix

Modern compatibility, enhanced graphics and optional restoration of Xbox-exclusive content for Spider-Man (2002), original Windows release.

**Status: development.** Portable data extraction and receipt verification validated on one PC edition; runtime patch and playable release pending. This repository contains no original game assets or executables.

## Target game version

Future runtime compatibility uses the official PC patch **1.3** as a behavioral reference. Apply the official updater only to verified compatible editions; independently port confirmed fixes for other regional editions, preserving original localization. The current installer still extracts and verifies the unpatched PC-20020410-A baseline. Update application and regional fix ports are not implemented yet. Do not mix patched files into an existing verified receipt and expect verification to succeed. See [migration research](docs/research/official-patch-1.3.md).

## First investigation

Run the read-only inventory tool using Python 3.9+ on clean, unmodified game files or original disc images:

```sh
python3 tools/inventory.py /path/to/clean-install /path/to/disc1.iso /path/to/disc2.iso -o SpiderMan2k2Fix_inventory.json
```

On Windows, use `py -3` in place of `python3`. An optional extracted Xbox disc or its image can be inventoried in a separate run. The report contains relative filenames, sizes, SHA-256 hashes and basic PE metadata for executables and DLLs. It does not include game file contents or absolute input paths. Review filenames before sharing.

## Intended architecture

One Windows x86 launcher/installer, compatible with Wine/Proton. Game files in `game/`, alongside root-level `state/` and `docs/`. No intermediate wrapper or support directory is created. All required runtime DLLs, including the planned `fix.dll` and `SDL3.dll`, belong directly beside `game/SpiderMan.exe`. A single INI and non-cumulative logs beside the launcher. Default runtime logging disabled. Runtime hooks and version validation must be established against authenticated original binaries before implementation.

### Runtime DLL update policy

All DLLs distributed and managed by SpiderMan2k2Fix are installed directly in `game/`. When a managed DLL is already identical to the bundled version, leave it untouched. Otherwise replace it with the bundled version after staging and validation, without creating any persistent backup (`.bak`, `.old`, or versioned copies). If replacement fails, report the error and do not launch with a partial runtime update. This policy does not authorize replacing unrelated original game DLLs or user files.

### Read-only launch diagnostics

`--diagnose-launch` writes an installer diagnostic log, reports Windows/Wine and the count of optical volumes with the expected CD2 label, and validates the reference installation without launching the game or deploying a DLL. A matching label is informational, not authentication. Ordinary launch records the same environment information, elapsed game-process time and raw game exit code; the game's original media checks are unchanged. The in-game runtime and its log remain pending.

### Static executable analysis

`--inspect-imports [file]` reads a PE32 x86 executable without loading or running it. By default it inspects `game/SpiderMan.exe`. The installer log records its SHA-256, known profile, static imported modules, named and ordinal imports, and Direct3D8 factory import status. Delay imports are flagged but not decoded; dynamically resolved APIs and the active renderer require separate evidence.

### Graphics settings (planning and diagnostics)

```ini
[Graphics]
AspectRatio=auto
FPSLimit=60

[Debug]
Log=0
```

Target: fullscreen borderless, desktop aspect for `auto` or centered original `4:3`, with the HUD and menus preserving their proportions. FPSLimit is an integer from 1 to 240 (provisional accepted range). Existing INIs lacking Graphics keys keep these defaults without being rewritten. `--diagnose-graphics` reports the primary display's planned scene and HUD rectangles and target frame period without starting the game. These are configuration and geometry calculations only: actual borderless rendering, camera/HUD corrections and FPS enforcement are not implemented in the game yet. 60 FPS gameplay stability is not validated.

### Standalone D3D8 presentation probe

`--probe-d3d8` creates a temporary borderless test window on the default D3D8 adapter monitor, opens the system Direct3D8 factory/device normally, renders a synthetic scene for fifteen seconds, and records actual Present calls, geometry and measured FPS. Esc closes the probe; F5 requests a local device reset. Alt+Tab pauses the probe when inactive. The blue scene is full desktop aspect or centered 4:3, with a green 4:3 HUD reference strip and an elapsed-time-driven moving square. No original game is started, no game files are modified, and no display mode is switched. It uses the configured FPS cap, with no catch-up burst. It does not prove that the original engine runs at 60 FPS or that its FOV/HUD are corrected. The probe now handles cooperative device loss/reset, pauses while inactive, and records reset and focus counts plus active presentation interval statistics. The original game's resource lifecycle and integration remain pending. A real graphics-capable Windows/Wine test is needed; CI validates only build and pure geometry/timing tests.

### Shared graphics runtime

The bundled `fix.dll` exposes a versioned presentation-plan API, tested by the launcher at DLL deployment. The standalone probe and launcher diagnostics now use the same presentation plan (desktop dimensions, scene, 4:3 HUD, projection multiplier, frame interval). Windowed D3D8 parameter construction is exported through a second explicit ABI. A CI-only executable imports fix.dll through ordinary link-time imports and tests the actual DLL's windowed parameters without a graphics device. The synthetic executable is not distributed. The DLL is loaded by the launcher only for an ordinary self-test; it is not loaded by SpiderMan.exe yet. No original engine rendering has changed.

### Original game windowed experiment

Static inspection of profile PC-20020410-A confirms the original game recognizes `-w`, sets its own windowed flag and passes it into graphics initialization. `--launch-windowed` starts the verified original with this argument and logs the unique visible Spider-Man window. `--launch-borderless` additionally makes one ordinary window-manager request to remove its caption/frame and size it to its current monitor. No process memory modification, elevation, exclusive mode or original executable change. If the expected window is absent or the request is refused, leave the game in its native mode; do not retry. After the initial request, both experimental launches observe the game window at 500 ms intervals until exit, logging geometry changes, observed focus transitions, monitor coverage and observed display-mode changes. They never reposition repeatedly. Sampling can miss transient changes and does not establish the rendered aspect, internal backbuffer, FOV or FPS cap. These commands are opt-in experiments; normal launch remains unchanged. Actual behavior is not yet validated under Wine or Windows. Follow the endpoint incident's authorization requirements for managed systems.

See [roadmap](docs/ROADMAP.md).

### Updated US extraction baseline

The original CD1 root Setup.exe supplies eleven additional level packages, verified and extracted without executing it. New installations contain 3155 files (3154 immutable plus game.ini). Earlier 3144-file installations are incomplete relative to this baseline and are not accepted for launch; install in a new directory. The official 1.3 delta application is not implemented yet.

### Official US 1.3 automatic installation (experimental)

Place the two original US CD images and the verified original `stm_patch_v1.3.exe` next to `SpiderMan2k2Fix.exe`. Use a fresh directory. The launcher extracts all original resources, independently applies all 52 Wise differential updates and seven full files, and checks all 59 outputs against the official SHA-256 reference before publishing. The new receipt identifies `PC-US-1.3` (3161 files, 3160 immutable). No registry writes or external updater execution. Old unpatched installations are not accepted for launch. Test `--launch-windowed` if the display cannot safely switch to native fullscreen. End-to-end validation pending.
