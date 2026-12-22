# Native vibration investigation — PC US 1.3

## 2026-12-20 — static inspection

Original executable SHA-256 `3d465f68d1595278ec7d7026a8194aafbc517a830ec4d7110bd1a70dc60c8572` (5,652,480 bytes). The executable contains actual script bindings, not only menu labels:

| Script API | Registration vtable | Native scheduler entry |
| --- | --- | --- |
| `vibrate_controller(num)` | 0x899964 | thunk 0x405b6e -> 0x7c7890 |
| `vibrate_controller(num,num)` | 0x899970 | thunk 0x401d70 -> 0x7c7ba0 |
| `vibrate_controller(num,num,num,num,num,num)` | 0x89997c | same six-argument scheduler |
| `stop_vibration()` | 0x899958 | 0x407bcb -> 0x7c73f0 |
| `set_vibration_resume(num)` | 0x89994c | writes scheduler+0x5c |
| `enable_vibrator()` | 0x899934 | 0x406c9e -> 0x7c7340 |
| `disable_vibrator()` | 0x899940 | 0x40eeee -> 0x7c7370 |

Entity constants RUMBLE_LOW/MEDIUM/HIGH/STOP are registered as IDs 11/12/13/14. Natives outside the script handlers also call the six-argument scheduler. The one-argument script handler supplies the magnitude and a true flag. The two-argument handler supplies the two user parameters and default values 0,0,1,0. The scheduler clamps the first float to [0,1], uses the second float for a countdown, and carries additional ramp/repetition fields; the frame update at 0x7c7460 subtracts elapsed time, computes output amplitude and handles stop/resume. Candidate fields: +0x04 peak, +0x08 duration, +0x1c current amplitude, +0x4c remaining, +0x58 active, +0x5c resume gate. The steady variant uses a negative duration sentinel; an independent native restore path (thunk 0x40a83f -> 0x7c79c0) accepts a saved effect snapshot.

The scheduler checks bit 1 in the input manager's +0x20 at global 0x9473a8, its own +0x5c byte, and whether a native input object is resolved from the manager's selected slot (+0x58). After these gates it sends scalar amplitude through the input object's virtual method at vtable+0x3c, and stops via +0x40. There is also a native VIBRATION option read in menu/configuration code. A surviving timer system does not prove that the PC device methods can drive any particular controller, nor that SDL3's isolated gameplay input path provides a corresponding native device object. The first experiment therefore observes requests *before* these gates and samples native state rather than constructing invented vibration events or enabling legacy DirectInput.

## Opt-in first trace

Launch integrated standard with `SPIDERMAN2K2FIX_VIBRATION_TRACE=1`. No SDL rumble is issued; standard launches without the flag are unchanged. Verify exact base/signatures of all six scheduler thunks and their destination bodies before redirecting the thunk jumps to small private RX stubs. Each stub saves flags, GPRs and x87/SSE, calls the bounded trace helper, restores native state and tail-jumps to the original body. Arguments, return address, scheduler state and selected device/method addresses are recorded, not altered. Existing original code and files are preserved. Native calls are still executed once. A failed signature check leaves the original paths untouched. Log at most 384 request events and 150 state samples, on the render thread, from the first Present.

Test with a connected SDL3 controller: allow the intro scene to play, run/jump, web swing, fight, receive damage, pause/resume, then quit. The trace will establish whether the game actually requests vibration, which parameter forms it uses, the menu/resume gate, and whether native output is reached or blocked. Next stage: identify the actual PC virtual output method(s) and route the verified native amplitude envelope to the current SDL3 owner, with explicit stop/cleanup and native option handling. Do not assign arbitrary durations or vibration events yet.


## Build 303 — first trace result and finer guards

Native Windows log 20261220-181819: the controller is recognized as PS4 (VID 054c, PID 09cc) and selected by SDL3. The trace reports `vibration_probe=0/6`, so no event capture was active. This cannot establish whether the game requests vibration. The next build independently checks each thunk and exact destination signature and reports the observed bytes if there is a mismatch. A matching site can be traced even if another independently guarded site differs. It also reports allocation/protection failures and samples the read-only scheduler state when the preferred image base and SSE checks pass, even if no hooks install. The standard rendering, input and vibration behavior remain unchanged; no SDL rumble calls yet.

## Build 305 — native transport validated on Linux/Wine

The 20261221-152606 session installed all eight observation hooks. The native
scheduler emitted timed effects at amplitude 0.5 (including 0.4 and 0.6
second effects); 52 SDL3 output/stop calls reported success. The tester
confirmed physical vibration. The SDL transport forwards the game's own
amplitude, timing and stop events to the current SDL3 controller rather than
constructing new effects.

## Default transport and original controller option

The game already initializes its VIBRATION value (game info +0x14dc) to 1.
The existing Control Options menu exposes Controller Vibration, and the
native enable handler honors that same value. Preserve the native setting,
including an existing Off selection; no second INI setting or trial flag.
Install only the three required guarded transport hooks by default, with
all eight observation hooks available via VIBRATION_TRACE=1.

The original MENU.SXL activation branch calls enable_vibrator and requests
the 1.0 / 0.25 second preview before writing VIBRATION=1. Since enable
checks the existing option, this order can prevent re-enabling from Off.
Within the already authenticated global menu edit transaction, move the
original three setter instructions ahead of enable; preserve byte count,
instruction operands, branches, original Off callback and persistence path.
Allow only the verified native 0.25 second preview through the SDL menu
gate, and bound it even if the native scheduler pauses in the frontend.
Stop active output on native disable/stop, focus loss or ownership change.
The native preference is also checked while an effect is active. When no
effect is active, avoid extra per-Present scheduler reads.

The original menu and physical On/Off behavior require live validation;
unit tests cover exact byte edits and preview recognition.

## Build 306 validation and INI persistence

The player verified physical On/Off and the native confirmation preview under
Wine. The original preference is not persistent across process restarts.
The launcher now creates/migrates `[Features] Vibration=1` (0 or 1 only)
and passes the absolute INI path to the integrated child. The runtime
authenticates the constructor store at 0x5ccaa6 and named VIBRATION setter at
0x5d6ae0; both redirect through context-preserving stubs that write the master
value to the original field. Only a setter following the verified controller
menu's disable call (0x5206f1, authenticated frontend, bounded time window)
saves a new INI preference. Other native writes and reconstruction use the
master value. The initial existing object is synchronized and Off also
disables the native scheduler. No polling-based persistence or editing of
other keys. Actual restart and live pause menu validation remain required.
