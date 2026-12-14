# SDL3 integration – first diagnostic (2026-12-11)

The mouse-free US 1.3 trial was accepted under Wine in builds 137–139.
The next stage is isolated SDL3 discovery and normalized sampling, not game input.

* Official pinned SDL3 3.4.18 x86 ZIP, exact archive length and SHA-256, copied packaging validation from SpiderMan2k1Fix.
* Bundle SDL3.dll and unmodified upstream license in the single launcher. The explicit probe extracts to a unique temporary directory, verifies both payloads, loads only the absolute staged DLL and removes the directory after shutdown.
* `--probe-sdl3` takes 45 seconds. Connect a mapped gamepad, press buttons, move both sticks and triggers, then disconnect and reconnect. Repeat for available hardware.
* `--probe-sdl3-smoke` initializes, enumerates once and shuts down without requiring a controller. CI uses this mode.
* Sample bit indices are SDL3 semantic button indices (0 South, 1 East, 2 West, 3 North, 4 Back, 5 Guide, 6 Start, 7/8 stick clicks, 9/10 shoulders, 11–14 D-pad). Axes: left X/Y, right X/Y, left/right trigger. No engine mapping is inferred from this diagnostic.

No change to ordinary game launch, original game files, mouse-free trial or native input yet. The future in-game deployment will place SDL3.dll and license next to fix.dll, with initialization outside DllMain. Next: verify native action layout and implement neutral-first activity ownership, then bridge explicit menu/gameplay contexts without duplicated input.

## Ownership acceptance (builds 141–142)

- Wine: DualShock 4 054C:05C4 detected, all tested controls sampled, disconnect/reconnect changed the SDL instance ID from 1 to 2, no errors.
- Wine: DualShock 4 and Xbox 360 045E:028E simultaneously connected. Initial automatic selection at 5744 ms, Xbox attached at 19681 ms without stealing ownership, claimed by stick activity at 21907 ms, Sony reclaimed at 40310 ms by South button. 174 scans, 221 state changes, 0 errors, 3 owner changes including first selection.
- Automatic fallback now resets arming of all surviving devices after active-owner loss, preventing already held inputs from being forwarded. A gated selected sample returns neutral for no owner, unavailable or unarmed owner. Synthetic tests cover held buttons, sticks, focus loss and multiple survivors. Live active-device removal with a second pad held remains to verify.

## In-game read-only trial

Build 143 Wine log: two mapped pads at boot, Sony owns first, disconnect transfers ownership to Xbox, Sony reconnects with new instance ID and reclaims on deliberate activity. 174 scans, no errors. No held-input fallback was exercised live; synthetic regression tests cover it.

`--launch-sdl3-test` deploys the verified x86 DLL and license next to fix.dll. In-game discovery and state sampling run on the original GUI thread after the existing successful Present path, using explicit SDL_UpdateGamepads, no native event pumping. New handles and focus recovery have a 150 ms settling interval before neutral arming. Loss of focus clears ownership. Window destruction explicitly shuts SDL down when observed; process termination is not a DllMain cleanup path. No SDL-driven gameplay or menu writes, and existing native joystick behavior is unchanged. Normal launch is unchanged.

## Native controller isolation trial

Maintainer observed continuous camera rotation with a connected controller in both `--launch-sdl3-test` and `--launch-video-lock-test`, but a stationary camera with no controller. SDL3 reports neutral trigger states and near-neutral sticks; it does not drive engine actions yet. A native mapping issue is suspected, not a confirmed trigger assignment.

`--launch-sdl3-isolation-test` additionally bypasses the verified joystick-specific logical-to-object lookup (US 1.3 VA 0x8218f9 -> existing unsupported control return at 0x821a03). Mouse and keyboard branches remain untouched. DirectInput enumeration and polling still run, and SDL3 remains read-only. This is a narrow A/B diagnostic, not final native controller replacement. Test camera stability using keyboard with a connected pad; compare with `--launch-sdl3-test`. If rotation remains, audit the other native controller consumers and device-enumeration path before changing calibration.

## Native isolation acceptance (build 145)

Wine: maintainer confirmed the camera is stationary with the DualShock 4 connected under `--launch-sdl3-isolation-test`. Prior comparison had rotation with a connected pad both with and without SDL3, absent without a pad. SDL3 remained read-only; the trigger-specific cause is unproven. CI passed. Game exit 40 instead of earlier 38 remains unexplained. No full removal of native enumeration/polling is claimed.

Next step: use `tools/inspect_controller_consumers.py` against the exact original US 1.3 executable, alongside `tools/inspect_mouse_input.py`. Identify controller vtable candidates and script-control registration references before choosing the semantic bridge. Existing isolation remains the A/B reference; no additional executable changes in this audit-only commit.
