# SpiderMan2k2Fix

A modern compatibility and graphics improvement project for the original Windows release of **Spider-Man (2002)**.

## Features

- Single portable Windows x86 launcher and installer. Windows and Wine use the same executable.
- Borderless fullscreen at the desktop resolution, corrected widescreen 3D projection, and a centered 4:3 HUD and menus.
- Improved native font sizes, menu layout, animated UI models and compass proportions.
- High-quality graphics settings, with a read-only Video Options page.
- Detailed animated character shadows for Spider-Man and NPCs, including projected wall shadows and 3D cutscenes, with softer edges.
- Modern keyboard controls and SDL3 gamepad support for gameplay and menus, including Xbox/PlayStation button prompts, controller reference screens and vibration.
- Configurable loading-screen readability, Bink movie presentation corrections and Alt+Tab audio-focus improvements.
- F9 lossless PNG screenshots with a native-style in-game confirmation, including during Bink videos.

## Download and installation

Download **SpiderMan2k2Fix.exe** from [Releases](https://github.com/legluondunet/SpiderMan2k2Fix/releases). Development builds are available from [GitHub Actions](https://github.com/legluondunet/SpiderMan2k2Fix/actions/workflows/build.yml).

The initial supported edition is the original **US English PC release with the official 1.3 update**. You must provide your own original US CD1 and CD2 images and the unmodified official update, named `stm_patch_v1.3.exe`. No original game executable, resources, or updater are included in this project.

1. Create a new empty directory.
2. Place the launcher, both original disc images (ISO or CUE with its referenced tracks), and `stm_patch_v1.3.exe` in that directory. Keep only the matching disc pair there.
3. Run `SpiderMan2k2Fix.exe` on Windows, or on Linux:

   ```sh
   wine SpiderMan2k2Fix.exe
   ```

If the disc pair cannot be identified or the required update is missing, unreadable or invalid, installation stops before extracting game files and reports the reason together with the list of required inputs. Place the original CD1 and CD2 images and the unmodified US 1.3 update named `stm_patch_v1.3.exe` beside `SpiderMan2k2Fix.exe` and try again. An ordinary launch (without command-line options) displays an installation error dialog regardless of whether it is started from a file manager or a terminal, on Windows or through Wine. The console output and installer log are retained. For automated or headless launches, set the environment variable `SPIDERMAN2K2FIX_NO_ERROR_DIALOG=1` to suppress the dialog. Explicit inspection and maintenance commands remain noninteractive.

The launcher identifies the discs, verifies the official inputs and update, extracts the game into `game/`, deploys the embedded runtime and SDL3 DLLs, and launches the verified installation. The installation receipt and notes are in `state/` and `docs/`. Corrections use a checked derived executable and in-memory edits; the original verified executable and resource archives stay unchanged.

To update an existing **verified US 1.3 installation**, exit the game and replace only the launcher with the new executable. The managed DLLs are updated when needed. Your existing settings and installation files are preserved. Do not mix files from different editions; an incompatible or incomplete installation is rejected.

## Configuration

The installer creates `SpiderMan2k2Fix.ini` beside the launcher. Edit it with the game closed.

```ini
[Graphics]
AspectRatio=auto
FPSLimit=0

[Features]
LoadingTipsDuration=5000
LoadingWaitDuration=2500
Vibration=1

[Debug]
Log=0
```

| Setting | Meaning |
| --- | --- |
| `AspectRatio` | `auto`: use the supported desktop aspect. `4:3`: centered 4:3 scene at the largest supported size. |
| `FPSLimit` | `0` (default): original game timing, without an extra cap from the fix. `60`: high-precision 60 FPS cap with reduced CPU busy-waiting. |
| `LoadingTipsDuration` | Minimum display time for recognized tips, in milliseconds (0–30000). |
| `LoadingWaitDuration` | Minimum display time for recognized illustrated/Please Wait screens, in milliseconds (0–30000). |
| `Vibration` | `1` on, `0` off. The game's Controller Vibration option updates the INI immediately; its value is authoritative on startup. |
| `Log` | `0` (default): no new ordinary runtime log or temporary HD trace. `1`: enable runtime logging. Explicit diagnostic commands still record their traces. |

With `FPSLimit=0`, the game's native ceiling (nominally 120 FPS, typically 111 FPS with its millisecond timer) remains untouched. `FPSLimit=60` uses high-precision timing for the main loop and native frame presentations (including loading screens), sleeping for most spare frame time. Pre-rendered movies retain their own playback cadence; the engine receives measured elapsed time, not a forced simulation rate. The original timer remains a fallback. Only 0 and 60 are supported. Existing INI values are preserved on update; change a previously saved 60 to 0 if you prefer the original timing.

Loading-screen holds are best effort and can end early on input, focus/device loss or pending messages. A value of zero disables the corresponding extra hold.

The automatic display profile supports widescreen up to the 5120×2160 render envelope and an aspect ratio of 2.4:1. Native 4:3 rendering is supported independently of widescreen. Unsupported geometries (including 32:9) fall back to a modernized 1024×768 4:3 profile instead of stretching the image. QHD, UHD and 3440×1440 have been exercised under Wine/Gamescope; not all supported modes have been tested on every platform.

## Controls and screenshots

The game uses keyboard and SDL3 gamepad input. The obsolete mouse-specific settings have been removed from the modernized menus. Use the in-game controller reference page for the available bindings. When remapping a keyboard key accidentally with a controller, the controller cancel button exits the waiting state.

Press **F9** with the game focused to save a PNG to `screenshots/` beside the launcher. The integrated profile displays SCREENSHOT SAVED or SCREENSHOT FAILED for two seconds without including the confirmation in the saved image. This works in the menus, gameplay, 3D scenes and prerendered Bink movies.

## Troubleshooting

- To get a diagnostic log regardless of `Log`, run `SpiderMan2k2Fix.exe --launch-standard-test` (prefix with `wine` under Linux).
- The installer journal is `SpiderMan2k2Fix_installer.log`; the runtime journal is `SpiderMan2k2Fix.log`. They are replaced on the corresponding logged action, not appended indefinitely. Existing logs are retained when logging is disabled. Share the relevant journal after reviewing it.
- `--verify` checks the existing installation; `--version` prints the launcher version; `--help` lists diagnostic commands.
- `--launch-classic` is a separate original-layout comparison profile, not the same as modernized `AspectRatio=4:3`.

### Known limitations

- Other regional releases, localized languages and Xbox-exclusive missions/bonus content are not supported yet.
- Some scenery may still pop in at the edges of high-resolution widescreen views ([#18](https://github.com/legluondunet/SpiderMan2k2Fix/issues/18)).
- The original game can return unrelated Windows message values on normal closure. Standard SpiderMan2k2Fix launches correct this native return in their private runtime image; the original executable and reference launches remain unchanged. Actual abnormal process exit statuses are still reported.
- The latest complete feature validation is primarily under Wine; native Windows builds pass automated tests and earlier native rendering tests, but coverage of every final feature, controller and display combination is not exhaustive.

See the [roadmap](docs/ROADMAP.md) and [technical research](docs/research/) for the development history. Earlier experimental launch behavior is recorded in the [pre-1.0 README](https://github.com/legluondunet/SpiderMan2k2Fix/blob/ce2f4e15a25df09ac8c3c2299e72975e9855e85b/README.md).

## License

The original SpiderMan2k2Fix code is licensed under the [GNU General Public License v3.0 or later](LICENSE) (`GPL-3.0-or-later`). The original game remains proprietary; no permission to redistribute its files is granted by this license. SDL3, its third-party components, and zlib retain their respective licenses; see [NOTICE](NOTICE) and [third_party](third_party/).

Run `SpiderMan2k2Fix.exe --license` to display the license and third-party notices (prefix with `wine` on Linux). The corresponding project source is available in this repository and in the source archive attached to each release; the pinned dependency sources are linked in [NOTICE](NOTICE).

## Building

Use CMake 3.20+, a Windows x86 C++17 toolchain (Visual Studio Win32 recommended), Python 3 and the build's pinned dependencies. From the repository root:

```powershell
cmake -S . -B build -A Win32
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The deliverable is `build/Release/SpiderMan2k2Fix.exe`. The runtime and SDL3 are embedded, and SDL3's original license and additional upstream notices are deployed with its DLL. No game files are required to compile or run the automated tests.
