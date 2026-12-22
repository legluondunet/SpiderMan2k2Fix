# SpiderMan2k2Fix

Modern compatibility, enhanced graphics and optional restoration of Xbox-exclusive content for Spider-Man (2002), original Windows release.

**Status: development.** The combined US 1.3 widescreen, native font scaling, custom menu and SDL3 profile has been accepted under Wine, including adaptive combat prompts (build 212) and shared custom-menu rendering (build 215). The superseded typography paths have been retired and the launcher consolidated into named profiles (build 232 passed CI). The cleaned widescreen profile passed its exercised native Windows regression in build 235. This branch proposes aspect-independent functional improvements; native 4:3 and final Wine validation are pending. Native Windows regression, physical controller hotplug and broader resolution support remain pending. This repository contains no original game assets or executables.

## Standard launch candidate

Run `SpiderMan2k2Fix.exe` without arguments (or use `--launch-borderless`). The launcher installs if needed, verifies US 1.3 and selects a profile using the primary display and `[Graphics] AspectRatio`.

- `auto`: use the accepted combined widescreen profile within 640x480 through 5120x2160, strictly wider than 4:3 and no wider than 2.4:1 (commercial 21:9 modes; 3440x1440 validated). This includes native font compensation, centered 4:3 HUD, FOV, movie/audio fixes, SDL3, modern keyboard mapping, menu replacements and loading holds.
- `4:3`: select a centered exact 4:3 backbuffer (640x480 through 2880x2160, bounded to the current render envelope), with the same integrated SDL3, menus, font, loading and audio/movie corrections. No widescreen projection patch is applied. On an eligible native 4:3 display, `auto` selects the same modernized profile.
- Unsupported automatic display geometry: report the fallback and use a modernized 1024x768 4:3 backbuffer. This includes 32:9, ratios above 2.4:1 and sizes beyond 5120x2160. The 5120x1440 and 7680x2160 experiments initialized successfully in builds 266–267 under Wine/Gamescope, but the maintainer subsequently rejected their visual rendering quality. Native 32:9 support was deliberately withdrawn. Rounded 16:9 modes such as 1366x768 are accepted at their actual dimensions. Native QHD and UHD rendering, intro/story movie playback and initial gameplay were validated under Wine/Gamescope in build 263; controller and native Windows high-resolution tests remain pending. 3440x1440 initial gameplay, movie rendering, controller input and corrected compass geometry were tested under Wine/Gamescope in builds 264–265. Other 21:9 modes remain to be tested. The compact Bink source remains 1024x512. All integrated functional improvements remain enabled in fallback. No automatic display-mode change.

`--launch-standard-test` selects the identical profile but always records a diagnostic journal. Ordinary launch honors `[Debug] Log=0` (default). The accepted `--launch-global-font-sdl3-test` and `--launch-classic` commands remain available unchanged for comparisons. In particular, `--launch-classic` is the original 1024x768 reference with native controls, distinct from standard `AspectRatio=4:3`. The original verified executable and resource archives remain unchanged; corrections use a checked derived image and in-memory script edits. FPSLimit is still a configuration/probe setting, not an active in-game cap. Loading duration settings are best-effort at the observed native boundary and may be shortened by input, focus/device loss or pending messages.

The research sections below document historical experiments and their original launch behavior; the standard-launch policy above takes precedence. The legacy per-screen font scaling and VM scalar substitutions are retired. The old `--launch-typography-test`, `--launch-loading-test`, `--launch-video-lock-test`, `--launch-sdl3-test`, `--launch-sdl3-isolation-test`, `--launch-sdl3-menu-test` and `--diagnose-loading` commands are no longer available. Use `--launch-standard-test` for the integrated profile with logging. Keep the explicit original, classic and global-font comparison paths for diagnostics.

## Current implementation and validation

Both standard aspect profiles use a single native font scaling mechanism. The same native font metrics are used for rendering, text measurement and wrapping. The 4:3 UI mapping is separate from the widescreen scene projection. Functional UI replacement and recognition also operate on exact 4:3 identity geometry. Custom controller and video pages share one atlas text renderer; combat sequences preserve their native order and availability state, with Xbox/PlayStation prompts following the active input. The original advanced-impact web symbol is retained.

The launch profile definitions live in `src/launch_profiles.h`. The launcher selects its standard profile after checking the installation and reading the INI and desktop dimensions. The integrated profile enables loading holds, read-only video information, mouse-menu removal, modern keyboard mapping and SDL3 together. Explicit comparison commands retain their previous options. The derived game image is checked, written privately, and removed after exit when its identity still matches; the original executable and resources are not overwritten. The script observer authenticates the original menu image before applying only the behavioral edits in memory; old font operands remain unchanged. The VM literal hook observes video-page ownership and returns the original value.

For regression testing, run the standard launch with logging:

```sh
wine SpiderMan2k2Fix.exe --launch-standard-test
```

On Windows use `.\SpiderMan2k2Fix.exe --launch-standard-test` in PowerShell. Verify menu navigation, Video Options, Controller Setup, keyboard settings, adaptive combat prompts, pause/confirmation dialogs, loading durations, gameplay, Alt+Tab and exit. F7 and F9 remain available for focused diagnostic capture. A fresh Wine and native Windows regression pass is still required for the cleaned branch. Nonzero original game exit codes have been observed even when the derived image is removed; the cause remains unestablished. Do not treat successful cleanup as proof of a clean native game exit.

## Target game version

The sole currently supported game baseline is official **US 1.3**, automatically reconstructed from the verified original US discs and original official updater. Other editions and localized assets remain research targets. Do not mix patched files into an existing verified receipt and expect verification to succeed. See [migration research](docs/research/official-patch-1.3.md).

## First investigation

Run the read-only inventory tool using Python 3.9+ on clean, unmodified game files or original disc images:

```sh
python3 tools/inventory.py /path/to/clean-install /path/to/disc1.iso /path/to/disc2.iso -o SpiderMan2k2Fix_inventory.json
```

On Windows, use `py -3` in place of `python3`. An optional extracted Xbox disc or its image can be inventoried in a separate run. The report contains relative filenames, sizes, SHA-256 hashes and basic PE metadata for executables and DLLs. It does not include game file contents or absolute input paths. Review filenames before sharing.

## Intended architecture

One Windows x86 launcher/installer, compatible with Wine/Proton. Game files in `game/`, alongside root-level `state/` and `docs/`. No intermediate wrapper or support directory is created. All required runtime DLLs, including the planned `fix.dll` and `SDL3.dll`, belong directly beside `game/SpiderMan.exe`. A single INI and non-cumulative logs beside the launcher. Default runtime logging disabled. Runtime hooks and version validation must be established against authenticated original binaries before implementation.

### Log policy

Both logs are beside the launcher and non-cumulative. `SpiderMan2k2Fix_installer.log` records installation and actual managed runtime DLL installation/update; ordinary launches and read-only diagnostics do not replace it. `SpiderMan2k2Fix.log` records launch/runtime diagnostics. `[Debug] Log=0` (default) does not write or replace the runtime log on a normal launch, including `--launch-windowed` and `--launch-borderless`; `Log=1` enables it. Explicit diagnostic and experimental launch commands always write the runtime log, including `--launch-audio-fix`. A first automatic installation includes DLL deployment in the same installer journal. Unchanged DLLs do not replace the installer log. Existing logs are not deleted when logging is disabled. Journals are published at completion of each action; HD movie scaling traces from the managed DLL are collected into the same runtime journal after game exit. A private per-launch spool is removed by the launcher; no new persistent state/movie-scale-test.log is created. Existing legacy logs are not deleted.

### Runtime DLL update policy

All DLLs distributed and managed by SpiderMan2k2Fix are installed directly in `game/`. When a managed DLL is already identical to the bundled version, leave it untouched. Otherwise replace it with the bundled version after staging and validation, without creating any persistent backup (`.bak`, `.old`, or versioned copies). If replacement fails, report the error and do not launch with a partial runtime update. This policy does not authorize replacing unrelated original game DLLs or user files.

### Read-only launch diagnostics

`--diagnose-launch` writes an installer diagnostic log, reports Windows/Wine and the count of optical volumes with the expected CD2 label, and validates the reference installation without launching the game or deploying a DLL. A matching label is informational, not authentication. Ordinary launch records the same environment information, elapsed game-process time and raw game exit code; the game's original media checks are unchanged. The in-game runtime and its log remain pending.

### CD2 resource audit

`--audit-cd2-resources [image]` compares every BIK file in the supplied candidate CD2's Setup/Data/movies and Setup/Data/animatic folders against its local copy in game/, checking size and SHA-256. With no argument, use the existing automatic disc-pair discovery. The command does not start the game, mount media, alter resources or validate the original media check. It logs to SpiderMan2k2Fix.log regardless of Debug.Log. This audit establishes local resource equality only, not whether the engine uses those files during play. Runtime file-access tracing is a separate task.

### Static executable analysis

`--inspect-imports [file]` reads a PE32 x86 executable without loading or running it. By default it inspects `game/SpiderMan.exe`. The installer log records its SHA-256, known profile, static imported modules, named and ordinal imports, and Direct3D8 factory import status. Delay imports are flagged but not decoded; dynamically resolved APIs and the active renderer require separate evidence.

### Graphics settings (planning and diagnostics)

```ini
[Graphics]
AspectRatio=auto
FPSLimit=60

[Features]
LoadingTipsDuration=5000
LoadingWaitDuration=2500
Vibration=1

[Debug]
Log=0
```

Target: fullscreen borderless, desktop aspect for `auto` or centered original `4:3`, with the HUD and menus preserving their proportions. FPSLimit is an integer from 1 to 240 (provisional accepted range). Existing INIs lacking Graphics keys keep these defaults without being rewritten. `--diagnose-graphics` reports the primary display's planned scene and HUD rectangles and target frame period without starting the game. The standalone diagnostic reports planned values only; actual rendering corrections are enabled by the combined profile described above. In-game FPS enforcement and 60 FPS gameplay stability are not validated.

### Loading screen duration

The combined standard widescreen profile uses two independent minimum display durations in `SpiderMan2k2Fix.ini`, section `[Features]`:

- `LoadingTipsDuration=5000`: screens with a recognized gameplay tip.
- `LoadingWaitDuration=2500`: illustrated loading screens, including Please Wait without a recognized tip.

Both are integer milliseconds from 0 to 30000. Zero disables the corresponding extra hold. Existing INIs receive only missing keys on the integrated launch; invalid values are reported rather than silently overwritten. Time already spent displaying the recognized screen counts toward the minimum; there is no extra wait for a long enough load. The final image is held only at the tested native loading boundary, with early Enter/Space continuation and release on focus/device loss or pending messages. F7 and F9 remain available. These settings also apply to the combined standard widescreen candidate and its explicit combined trial. They apply to modernized standard 4:3 as well; they do not apply to the explicit classic comparison command.

### Controller vibration

The standard profile forwards the original game's vibration effects to the selected SDL3 gamepad. `[Features] Vibration=1` (default) enables them; `0` disables them. The launcher INI is authoritative at startup and when the game recreates its internal settings. Changing **Controller Vibration** in the original Control Options menu immediately saves the new value to the same INI, including when logging is disabled. Edit the file with the game closed. Existing INIs receive the missing key only. The obsolete Mouse Sensitivity row is removed from the supported pause Options scripts while retaining both camera settings.

### Standalone D3D8 presentation probe

`--probe-d3d8` creates a temporary borderless test window on the default D3D8 adapter monitor, opens the system Direct3D8 factory/device normally, renders a synthetic scene for fifteen seconds, and records actual Present calls, geometry and measured FPS. Esc closes the probe; F5 requests a local device reset. Alt+Tab pauses the probe when inactive. The blue scene is full desktop aspect or centered 4:3, with a green 4:3 HUD reference strip and an elapsed-time-driven moving square. No original game is started, no game files are modified, and no display mode is switched. It uses the configured FPS cap, with no catch-up burst. It does not prove that the original engine runs at 60 FPS or that its FOV/HUD are corrected. The probe now handles cooperative device loss/reset, pauses while inactive, and records reset and focus counts plus active presentation interval statistics. The original game's resource lifecycle and integration remain pending. A real graphics-capable Windows/Wine test is needed; CI validates only build and pure geometry/timing tests.

### Shared graphics runtime

The bundled `fix.dll` exposes a versioned presentation-plan API, tested by the launcher at DLL deployment. The standalone probe and launcher diagnostics now use the same presentation plan (desktop dimensions, scene, 4:3 HUD, projection multiplier, frame interval). Windowed D3D8 parameter construction is exported through a second explicit ABI. A CI-only executable imports fix.dll through ordinary link-time imports and tests the actual DLL's windowed parameters without a graphics device. The synthetic executable is not distributed. The DLL is loaded by the launcher only for an ordinary self-test; it is not loaded by SpiderMan.exe yet. No original engine rendering has changed.

### Original game windowed experiment

Static inspection of profile PC-20020410-A confirms the original game recognizes `-w`, sets its own windowed flag and passes it into graphics initialization. `--launch-windowed` starts the verified original with this argument and logs the unique visible Spider-Man window. `--launch-borderless` additionally makes one ordinary window-manager request to remove its caption/frame and size it to its current monitor. No process memory modification, elevation, exclusive mode or original executable change. If the expected window is absent or the request is refused, leave the game in its native mode; do not retry. After the initial request, both experimental launches observe the game window at 500 ms intervals until exit, logging geometry changes, observed focus transitions, monitor coverage and observed display-mode changes. They never reposition repeatedly. Sampling can miss transient changes and does not establish the rendered aspect, internal backbuffer, FOV or FPS cap. Borderless window geometry and focus transitions have been verified under Wine. Normal launch now uses the same borderless path. Native Windows regression testing remains pending. Follow the endpoint incident's authorization requirements for managed systems.

See [roadmap](docs/ROADMAP.md).

### Updated US extraction baseline

The original CD1 root Setup.exe supplies eleven additional level packages, verified and extracted without executing it. New installations contain 3155 files (3154 immutable plus game.ini). Earlier 3144-file installations are incomplete relative to this baseline and are not accepted for launch; install in a new directory. This intermediate baseline is superseded by the official 1.3 automatic installation below.

### Official US 1.3 automatic installation (experimental)

Place the two original US CD images and the verified original `stm_patch_v1.3.exe` next to `SpiderMan2k2Fix.exe`. Use a fresh directory. The launcher extracts all original resources, independently applies all 52 Wise differential updates and seven full files, and checks all 59 outputs against the official SHA-256 reference before publishing. The new receipt identifies `PC-US-1.3` (3161 files, 3160 immutable). No registry writes or external updater execution. Old unpatched installations are not accepted for launch. End-to-end installation has been validated under Wine. Ordinary launch uses native windowed mode and borderless geometry, without an exclusive display-mode switch.


### Bink movie compatibility and normal launch

Run SpiderMan2k2Fix.exe without arguments to install if necessary, verify the official US 1.3 files, and select the standard borderless profile described above. Local media compatibility is enabled in the standard profile; the explicit `--launch-original` comparison can still require the original CD2.

The original Bink library decodes correctly under Wine, but the game requests a whole-surface D3D8 CopyRects operation from a padded texture into a smaller backbuffer. Our standalone probe reproduces S_OK with zero transferred pixels; a bounded copy works. The game-side correction was confirmed by the maintainer under Wine. It is now selected automatically under Wine/Proton; native Windows uses the original movie path until regression testing. The correction creates the same hash-verified temporary local executable as the successful experiment, without overwriting SpiderMan.exe or modifying its receipt. A stale test file is never overwritten; normal shutdown removes only the known derived image. No Bink replacement, DXVK dependency, or proprietary assets are distributed.

- `--launch-borderless`: same behavior as ordinary launch.
- `--launch-windowed`: same movie policy without borderless resize.
- `--launch-original`: borderless comparison with original movie routine.
- `--launch-movie-fix`: explicitly select the correction for diagnostic testing, including authorized native Windows testing.
- `--probe-movie-copy`: independent synthetic D3D8 reproduction, no original media required.

The original executable and all immutable game files remain verified on each launch. Full video regression testing and native Windows validation are still required. Internal HD rendering and FPS settings remain planning-only. See [movie research](docs/research/us-1.3-window-and-movie-path.md).


### Download a Win32 test build

In [GitHub Actions](https://github.com/legluondunet/SpiderMan2k2Fix/actions/workflows/build.yml), select a successful **SpiderMan2k2Fix build** run and download the **SpiderMan2k2Fix-win32** artifact. If expired, use **Run workflow** to compile the single Windows x86 executable. The same executable runs natively on Windows and through Wine/Proton on Linux. No separate native Linux game executable is produced. Automatic push builds support both; one artifact is retained for one day. CI tests are executed on Windows, not on Wine.

Extract the artifact beside the original installation media or the existing verified installation. On native Windows, run SpiderMan2k2Fix.exe. On Linux, run `wine SpiderMan2k2Fix.exe`. Use a personal or explicitly authorized test system. Native Windows HD testing is now available explicitly via `--launch-hd`; use `--launch-audio-fix --hd` for the combined graphics/audio experiment. Both use the bounded movie correction as the verified intermediate, even on native Windows. Normal non-HD graphics policy is unchanged. The HD test supports primary-display dimensions of 640x480 through 2048x2048; native Windows rendering and combined runtime behavior are not yet validated. Set aside a separate short test session before relying on HD for gameplay.

### HD quality experiment

Explicit HD launches now prepare the native US 1.3 custom detail profile in mutable `game/game.ini`: 32-bit color, no forced 16-bit textures or texture-size reduction, dynamic lighting 3, environment mapping on and shadows 2. The launcher stages the INI and checks the written keys before starting the game; other settings are retained. The change persists in game.ini and is reapplied on HD launch when necessary. It does not yet lock Video Options or prove every setting takes effect on the GPU. Native menu layout, actual displayed resolution, mouse removal and fixed controller diagram remain planned.

### HD UI quad A/B experiment

`--launch-ui-test` starts an explicit HD test with one candidate screen-space quad draw path instrumented. It starts with corrected candidate geometry. To compare original geometry, use `--launch-ui-test --original-ui` in a separate session. The UI policy stays fixed during each session. Only the verified US 1.3 call using a four-vertex XYZRHW diffuse TEX1 strip is considered; full-screen effects and edge cinematic bands are excluded heuristically. This path is not yet confirmed to own menus exclusively. Compare main menu, pause, HUD, world effects and cinematics. The shared runtime journal records bounded samples; regular launch and existing HD mode do not enable this experiment. No claims of a complete UI or FOV fix yet.

HD movies now respect `[Graphics] AspectRatio`: `auto` fits the decoded image as large as possible without cropping or stretching, while `4:3` retains the centered original 640x480 canvas. Encoded black bars are preserved; the layout does not analyze or crop video pixels. The selected aspect is passed only to the HD child, and the movie journal records the requested destination rectangle. The UI trial starts enabled after the first positive menu comparison; animated 3D menu elements, remaining HUD paths and camera projection still require separate validation. F8 live switching has been retired for this trial. The classic mode also has a dedicated original-layout 4:3 rendering trial (see below).

The UI A/B trial now preserves the observed z=0/RHW=20 projection-candidate family even for in-range coordinates. The previous F8 comparison exposed cached widget transforms; use the separate original-UI launch instead. This is a conservative diagnostic safeguard, not a confirmed classification of every engine draw path.

The HD UI trial also tests a separate normalized anchor mapping for native entity widgets (animated 3D interface models), sharing the fixed session policy and the last observed full viewport. It leaves the original rotation matrix and widget data intact; `ui_widget_transform=sample` reports original and requested corrected anchor. The spider emblem's initial corrected alignment was validated on native Windows at 1920x1200; Wine and other menu models still need regression testing.

#### Targeted HUD comparison (HD UI trial)

While standing still in gameplay, press F7 once to capture a bounded 750 ms sample of distinct HUD candidate geometry and the second native draw path. Up to four captures per session are supported. For an A/B comparison, exit and start a second session with `--original-ui`, then press F7 in the same scene. The additional 64-byte vertex path is forwarded unchanged; its shader, stride and draw counts are observed only during captures. This diagnostic does not change the world camera, HUD sizing policy or validated menu anchor. Use screenshots with the runtime journal to identify the remaining HUD components.

#### Experimental Hor+ projection

`--launch-fov-test` adds a projection-only A/B test (compare with `--launch-ui-test`) to the existing HD UI trial. Requires `[Graphics] AspectRatio=auto` and an HD aspect above 4:3 through 16:9, within the current 2048-per-dimension limit. It retains the original 4:3 vertical perspective angle and the actual display aspect, without modifying the shared degrees-to-radians constant. Culling and all menu-model alignment under the new projection remain to be verified; objects may disappear near the wider edges. The UI policy remains fixed; `--launch-fov-test --original-ui` retains the FOV experiment while disabling UI mapping for that session. No normal launch behavior changed. See the [research notes](docs/research/us-1.3-window-and-movie-path.md).

Both `--launch-ui-test` and `--launch-fov-test` now include the previously validated paired audio-focus correction and request the audio session diagnostic. The combined configuration needs Wine regression testing. The UI trial also preserves the observed overscan matte outlines in their original coordinate space, matching their unmodified panels. F7 capture remains available; normal launch behavior is unchanged.

#### Focus diagnostics (UI/FOV trials)

The native render hook attempts to install a passive WH_CALLWNDPROC observer on the Direct3D creation focus window, only if it belongs to the current process and current GUI thread. It records activation/focus/minimize/size/cancel/destroy notifications with monotonic time, plus the foreground PID-match boolean, in the existing runtime journal. It does not change window messages or audio behavior. `focus_observer=installed` is required before interpreting absent `focus_message` records. Up to 16 installation attempts and 240 message records. Compare with launcher polling; a successful hook still cannot observe X11 events that Wine never delivers. No system-wide hook or input capture.

The launcher additionally records `game_launch_tick_ms` for approximate correlation with in-process notification timestamps. Installation failures include same-process/thread checks. An absent notification is not evidence that the game failed to receive it unless the observer was successfully installed; the observer sees only the selected focus window after installation. Validated gameplay and audio behavior are unchanged.

#### HUD and pause capture refinement

F7 still captures 750 ms, up to four times per session. The capture now reserves independent quotas for projected quads (16), large panels (16), small atlas-like regions (40), and other small quads (24), plus the existing alternate draw path (16). Geometry and UV coordinates are deduplicated with a capture-local stage-zero texture token (0=no texture, -1=token table full, -2=query failed). Tokens are not resource names and are not comparable across captures; atlas candidates can include non-text artwork. The capture only observes these properties; rendering is unchanged. For the next test capture once during normal gameplay and once in the pause menu; include a screenshot of each. Actual pause font scaling is intentionally pending a confirmed draw family.

## Historical graphics support policy (2026-12-04)

The original limits below are retained for historical context; the current native render envelope and validation status are documented in the Graphics section above.

Quality and stability take precedence over arbitrary native resolutions. The following reference formats define the intended support envelope, not a claim that every mode is already implemented or validated.

| Display format | Reference internal render size | Intended support |
| --- | --- | --- |
| 4:3 | 1600x1200 | Native |
| 5:4 | 1280x1024 | Proportional 4:3 adaptation |
| 16:9 | 1920x1080 | Native Hor+ |
| 16:10 | 1920x1200 | Native Hor+ |
| 21:9 / 32:9 | Within the supported envelope | No native ultrawide rendering |
| Higher resolutions, including 4K | Within the supported envelope | Proportional presentation scaling only |

- Cap internal rendering at 1920 pixels wide and 1200 pixels high; preserve the chosen supported aspect ratio (1920x1200 is a dimensional ceiling, not a forced render mode).
- Preserve the original 4:3 UI/HUD canvas, including text proportions, positions and alignment. The world may use Hor+ up to 16:9.
- Scale pause-menu typography automatically in proportion to the effective 4:3 rendering canvas, not the physical desktop resolution or fixed pixel sizes. Preserve whole-line centering, line spacing, selection hierarchy and localization; do not scale individual glyphs independently of their advances. No new INI control is required.
- Preserve movie aspect ratio; no stretching or cropping for presentation scaling. On unsupported display ratios, preserve the supported content aspect with unused margins as needed.
- Do not expand or restructure the original engine solely to support higher native resolutions. The project limit is a quality policy, not a demonstrated absolute engine limit.

Current validation: 1920x1080 under Wine and 1920x1200 under native Windows have been exercised with the experimental HD path; the combined Hor+ trial is visually validated at 1920x1080 on tested scenes. The remaining formats, native render/display separation, and automatic pause typography are implementation and acceptance tasks. Existing experimental limits remain unchanged until the new policy is implemented and tested.

#### Menu typography status

The first pause-only quad scaling experiment was rejected after visual testing: the heading appeared doubled and entries did not improve sufficiently. It has been removed. The next design should operate at the native text/widget layout level, preserving whole-line centering, selection animation, all glyph layers and localization. Apply automatic canvas-relative sizing only to confirmed screens needing improvement, including pause and its submenus. Existing HUD and UI mappings remain unchanged. No general font scaling is enabled yet.

#### Native menu resource research

`--inspect-menu-resources [package]` scans local installed `game/data/COMMON.pkg` and `game/data/bonus/MENU.pkg` by default, or one explicitly supplied file. It records counts and at most eight byte offsets per predefined ASCII marker, case-insensitively, without extracting assets, launching the game or modifying resources. The bounded streaming scan is not a package parser: zero matches may mean binary encoding or compression, and positive matches do not establish script entry boundaries or ownership. This diagnostic is independent of Log=0 normal launches. Pause typography remains unchanged pending the research.

`--inspect-script-index` inventories the observed v8 package indexes in installed data/, data/bonus/ and data/levels/. It reads only indexes and bounded .SX metadata, records .SX/.SXL/.SCN locations, and distinguishes an exact pause_menu object from a substring match. Unsupported layouts or metadata are explicitly reported. No extraction, game launch or modification. This is a research diagnostic, not a general package decoder.

#### Native script load observer (UI/FOV trials)

The explicit UI/FOV trials now observe the original SXL load return before descriptor construction. The original loader is called once with its original arguments. The returned data is copied into a bounded private snapshot (up to 2 MiB), and five complete pause-function SHA-256 signatures are checked. The journal reports sizes, read status, memory protection/type, counts and offsets, not script bytes. Maximum 48 observations. No game buffers or archives are modified; typography remains original. A matching snapshot does not itself prove ownership or permission to write. Test a gameplay level and open pause; send the normal runtime log. Existing normal launch path and graphics policy unchanged.

#### Historical native pause typography (retired)

`--launch-typography-test` combines the existing HD UI/FOV/audio trials with an opt-in VM float-literal substitution. The script observer must identify all five exact original pause function SHA-256 signatures and all 58 base literal locations. Combat layout additionally requires four unique exact function signatures and five validated operands; missing combat signatures leave the base pause correction intact. The plan is cleared on each new script load, restricted to the same thread, and each actual substitution requires the original address, expected float bits, and matching full function structure except symbol-link operands. No script or archive bytes are written. Second trial (maintainer-approved): title (both layers) 2.2 -> 2.97 (+35%), ordinary entries 1.2 -> 1.8 (+50%), pulse peak 2.0 -> 2.5 (+25%). Original positions, timing and rule guards unchanged. Unrecognized or changed functions keep native values. This first trial is limited to the existing FOV test resolution/aspect constraints and does not change ordinary launch. Check pause, audio and general options, selected entry animation, return to gameplay; send the runtime log and screenshot. The first trial confirmed native title scaling and 34 distinct substitutions in a gameplay level under Wine. The revised sizes, audio/general options, combat controls and other levels remain to be visually validated.

Third typography trial: pause sizes stay unchanged; the title foreground red channel rises from 0.239216 to 0.38 (shadow unchanged). Combat title 1.4 -> 1.75, attack labels 0.85 -> 1.275, command widget creation scale 0.55 -> 0.99, vertical button origin 0.17 -> 0.184. Two columns, row spacing, lock colors and original assets stay intact. The vertical offset is an estimate based on the previous screenshot, not a measured final alignment. Green Goblin uses the shared combat layout too; its longer text needs a separate visual check. Test using the existing --launch-typography-test command.

Combat contrast trial: six exact RGB literals in the unavailable-combo branch of display_combo increase 0.30 to 0.55 for labels and button widgets, independently gated by its exact function signature. Existing combat sizing remains active even if this extra signature is absent. Available-combo colors are unchanged. F7 capture now also reports input/output quad aspect and first vertex diffuse color; use it on the combat screen to investigate icon distortion before changing geometry. No geometry change yet.

Combat icon aspect trial: the build 79 F7 sample shows native 32.67 x 35.64 rectangles compressed to 24.50 x 35.64 at 1920x1080. The explicit typography trial now restores native width around the mapped center for the four measured circular atlas cells only, after recognizing the black combat panel and an armed combat plan. Native rectangle aspect is preserved (texture padding is not assumed square); y, UV, tint and text remain unchanged. Other icons and punctuation are unchanged. Limited to observed widescreen range; other aspect ratios, icon variants and actual roundness/spacing remain to be tested. F7 logs the restoration flag and output bounds.

Build 81 trial: retain the restored circular-icon width, expand only the measured combat sequence strip advance around the first-button anchor (target pitch 4.25% of effective canvas height), and move small uniformly tinted separator glyphs by the same rule without rescaling them. Locked color changes 0.55 -> 0.40; measured native unlocked 0xffafafaf tint becomes 0xffe6e6e6 only on combat command glyphs and attack label rows with the contrast plan armed. No unlock-state or gameplay change. F7 has a dedicated 32-sample sequence quota, including before/after colors and spacing. Punctuation recognition and visual spacing still need validation; other screens unchanged.

Build 82 extends the exact combat atlas width-restoration guard to two additional cells measured in build 81: the fifth circular cell and the native square WC cell (only at the start of either column). The build 81 spacing and contrast are unchanged. Test the final ADV IMPACT WEB row and WC + button combinations; confirm native width and clearance around plus signs. No other UI changes.

#### Combat controls visual acceptance (build 82)

Maintainer approved the 1920x1080 Wine appearance on 2026-12-05: current title/label/icon sizes, native icon aspect, sequence spacing, punctuation placement and available/unavailable contrast are the visual baseline. Retain them. This is visual acceptance, not cross-platform certification; Windows, other supported aspect ratios, additional level scripts and Green Goblin remain to be tested. The correction remains in the explicit typography trial, not normal launch. Next investigate frontend menu typography independently, retaining the validated gameplay UI.

#### Historical main-menu typography (retired)

The existing `--launch-typography-test` now also recognizes the exact observed US 1.3 MENU.SXL and adjusts only the starting scale of two native zfrontend width-fitting helpers (1.4 -> 1.82, +30%). Both the main label and its native trailing text layers use the same starting scale. The original maximum width, iterative reduction, alignment, color, animation, circle, arrows and spider remain unchanged. The frontend plan is independent of the accepted pause/combat plan, requires the full script SHA-256 plus both complete function SHA-256 values, and is revoked on each script load. No archive or source script is written. Other frontend pages are not yet rescaled. Test main-menu labels including long entries and return from a level; F7 captures and a screenshot will establish actual rendering. Local portable guard tests passed; the Windows build and in-game appearance are not yet verified.

Build 84 frontend dialog outline trial: in the exact recognized frontend script session, clip only the thin borders of the observed oversized exit-dialog backdrop panels at x=-0.15..1.15 and y=-0.05..0.55..1.15 of the viewport, with the measured native depth. Do not change the central box, its text, input handling, normal main-menu matte, or combat UI. Both known frontend sizing substitutions remain unchanged. Actual seam and side clipping need screenshot/F7 validation.


#### Classic 4:3 reference mode

Use `--launch-classic` for a single comparison session, or set `[Graphics] AspectRatio=4:3` in SpiderMan2k2Fix.ini to enable the same mode on ordinary launches. The selected reference backbuffer is 1024x768 (representative 2002 4:3 comparison target, not a proven original engine maximum). The existing HD path requests this size independently of desktop resolution; the game window is centered and fitted to the monitor without stretching (1440x1080 on 1920x1080). No widescreen FOV or UI/typography trial is enabled, and native frontend animation is preserved. The existing HD movie compatibility/scaling and high-detail configuration remain active. The first Wine test confirmed the 1024x768 movie backbuffer, centered 1440x1080 client and 331/331 matching classic observations with ten focus loss/return pairs. A new launcher-owned black margin trial covers only the unused monitor area while the game is foreground, hides on focus loss or invalid geometry, and destroys its windows at exit. The subsequent Wine test confirmed the black margins, but the desktop panel still overlapped the game client. The next trial temporarily promotes only the verified classic game window to topmost while it is foreground, restoring its prior non-topmost state on focus loss, invalid geometry or exit. No shell/taskbar window or desktop settings are changed. Panel visibility under the Wine window manager and native Windows behavior still need validation. `--launch-original` and `--launch-windowed` keep their separate diagnostic behavior. Set `AspectRatio=auto` for widescreen UI/FOV/typography trials.

The build 84 frontend outline clipping was withdrawn: the maintainer reports the lines are part of the native menu animation. Retain the native outline rather than treating it as a rendering defect; compare with the classic mode first.


Frontend reference follow-up: the typography trial preserves only the measured native vertical overscan outlines of the exit dialog in their offscreen coordinate space. The intentional horizontal seam, central box, text, animations, and existing typography rules are unchanged. Up to three automatic bounded geometry captures supplement the four manual F7 captures: two observed startup tile families and the recognized frontend dialog backdrop. Capture labels identify draw geometry, not proven screen ownership. This is diagnostic work toward shared dialog/legal typography; no new font size is applied yet.


Shared frontend dialog scale trial: in the corrected panoramic typography experiment only, an exact US 1.3 MENU.SXL resource is recognized by its complete SHA-256, constructor hash and two original arithmetic operands. Increase the normal and selected input multipliers together from 1.0/1.4 to 1.4/1.96 (+40%). Native measurements, frame sizing and focus animations remain active. This differs from the earlier read-only literal bridge: the two same-length resource operands are changed in the native loader's verified writable buffer before it returns to the game, never in the installed MENU.pkg or executable. The modified resource digest is verified in a private copy before committing; other scripts are not changed. The 4:3 and original-UI modes are unchanged. Trial size and horizontal compression still require visual validation; legal screen ownership remains unproven.


Build 90 follow-up: withdraw the special exit vertical-outline exception at the maintainer's request. Both orientations of the animated lines use the previous ordinary canvas rules. Keep the shared +40% dialogue scale trial. The measured centered exit frame is now 329x181 mapped from 439x181 native; target about 392x181 at 1080p. Apply the same bounded width factor to its fill and four border quads; restore the native horizontal advance and width of the observed white centered frontend glyph layers around the common screen center, not each glyph center. Other draw families and the selection glow are untouched. The new width correction only runs in the exact armed frontend trial; other menus may need different anchors and are not confirmed. F7 on New Game/Options is useful for their labels and titles. Legal screen remains pending. Log observer mode accurately reflects the resource trial.


Frontend sizing follow-up: raise the shared dialog multipliers from 1.4/1.96 to 1.5/2.1 (+7.14%). Preserve the verified frontend glyph aspect and center anchor. The frame guard now accepts bounded centered native measurements after the font change and retains the 392-pixel reference width at 1080p while allowing the native height to follow text. Move only the measured long exit seam outlines upward by 5% of viewport height, preserving their native animation offsets and vertical outlines. Both changes remain experimental and do not affect classic mode. New Game/Options titles and legal artwork are not yet generalized.


Frontend uppercase font trial: New Game F7 identifies separate title and centered-entry layers with an uppercase atlas row height of 0.080078125. Restore native glyph proportions and increase both dimensions 40% around the title's existing left anchor or the entries' center anchor. The selected entry's original animated size and row center are retained relative to the enlargement. Existing accepted Exit dialog logic has priority and is unchanged. Other screens using this measured family may benefit, but Options and other menu variants require visual validation; no claim that all frontend fonts are covered. Legal screen remains separate.

### Screenshots

Press **F9** while the game window is focused to save a lossless PNG of its client area to the automatically created `screenshots/` directory next to SpiderMan2k2Fix.exe. Each filename includes the local date and time; existing captures are never overwritten. No clipboard or Alt+Tab required. F7 retains its diagnostic purpose. The integrated profile captures the D3D8 backbuffer before presentation and shows a two-second in-game confirmation (SCREENSHOT SAVED or SCREENSHOT FAILED) after capture, using the native font when available. The same confirmation is supported during Bink videos, including early startup videos; before the native font is initialized, it can read the atlas from the locally installed game menu package. The confirmation is not drawn into the PNG. The separate classic comparison path captures the visible focused client rectangle instead; visible overlays in that rectangle may appear. A wholly black frame is rejected and reported (press F9 again after the transition). Native Windows and Wine must be validated. The launch log reports screenshot success or failure. No additional executable, DLL or external dependency.

### Historical video menu read-only navigation trial

`--launch-video-lock-test` includes the accepted combined graphics/loading trial and adds an **experimental**, version-locked Video Options input/return-path change. The original editing/selection callbacks are disabled (verified under Wine). An experimental seven-row information display reuses the game's font and keeps the existing title/background. If native owner and frame recognition succeeds, it replaces the old controls without a separate Back caption; otherwise the original locked display remains. Escape and the original controller cancel callback are retained, and the original menu return/cleanup paths skip graphics setting changes. No effect on ordinary launches or `--launch-loading-test`. If menu navigation fails, use the existing combined test without this option. Test entering Video Options, attempting edits and Defaults/Custom Setup, then returning with Escape and re-entering; verify the original menu remains responsive. The page renderer is experimental; native Windows acceptance remains pending. The resource file on disk is unchanged.
