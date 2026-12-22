# SpiderMan2k2Fix 1.0.0

First public release of SpiderMan2k2Fix, for the original US English PC release of Spider-Man (2002) updated to official 1.3.

## Highlights

- Single portable installer/launcher for Windows and Wine, using your own original game media and official updater.
- Borderless fullscreen, widescreen projection and proportional 4:3 HUD and menus, with native font scaling and improved UI layout.
- High-quality graphics configuration and read-only video information.
- Optional high-precision 60 FPS limiter with reduced CPU busy-waiting; original game timing by default.
- Animated, softer silhouette shadows for Spider-Man and NPCs, including wall projections and 3D cinematics.
- SDL3 gamepad support, modern keyboard mapping, controller reference pages and adaptive button prompts, including in-game combo unlock notifications.
- Controller vibration enabled by default; changes in the game's options persist to the launcher INI.
- Improved Bink movie rendering, audio focus handling and configurable loading-screen timings.
- F9 lossless PNG captures with a native-style confirmation in menus, gameplay and videos.

## Installation

Download `SpiderMan2k2Fix.exe` and follow the [installation instructions](https://github.com/legluondunet/SpiderMan2k2Fix#download-and-installation). Original game media and the official 1.3 update are required and are not included.

## Known limitations

US English PC 1.3 only. Other PC editions, additional languages and Xbox-exclusive bonus missions are future work. Residual lateral scenery pop-in remains tracked in issue [#18](https://github.com/legluondunet/SpiderMan2k2Fix/issues/18); native 32:9 is not supported. The original process can report a nonzero exit code even after the game closes normally. Final gameplay validation is primarily under Wine; Windows CI covers automated diagnostics, not the entire game.

## License and source

SpiderMan2k2Fix's original code is provided under GPL-3.0-or-later. The license and third-party notices accompany the executable and are also available via `--license`. The source archive for this release contains the corresponding project source and build scripts. SDL3, its third-party components, and zlib retain their respective licenses; the pinned source locations are in [NOTICE](https://github.com/legluondunet/SpiderMan2k2Fix/blob/v1.0.0/NOTICE). No license to redistribute the original game is granted.
