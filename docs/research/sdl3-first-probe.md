# SDL3 integration – first diagnostic (2026-12-11)

The mouse-free US 1.3 trial was accepted under Wine in builds 137–139.
The next stage is isolated SDL3 discovery and normalized sampling, not game input.

* Official pinned SDL3 3.4.18 x86 ZIP, exact archive length and SHA-256, copied packaging validation from SpiderMan2k1Fix.
* Bundle SDL3.dll and unmodified upstream license in the single launcher. The explicit probe extracts to a unique temporary directory, verifies both payloads, loads only the absolute staged DLL and removes the directory after shutdown.
* `--probe-sdl3` takes 45 seconds. Connect a mapped gamepad, press buttons, move both sticks and triggers, then disconnect and reconnect. Repeat for available hardware.
* `--probe-sdl3-smoke` initializes, enumerates once and shuts down without requiring a controller. CI uses this mode.
* Sample bit indices are SDL3 semantic button indices (0 South, 1 East, 2 West, 3 North, 4 Back, 5 Guide, 6 Start, 7/8 stick clicks, 9/10 shoulders, 11–14 D-pad). Axes: left X/Y, right X/Y, left/right trigger. No engine mapping is inferred from this diagnostic.

No change to ordinary game launch, original game files, mouse-free trial or native input yet. The future in-game deployment will place SDL3.dll and license next to fix.dll, with initialization outside DllMain. Next: verify native action layout and implement neutral-first activity ownership, then bridge explicit menu/gameplay contexts without duplicated input.
