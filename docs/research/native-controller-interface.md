# Native controller interface (US 1.3)

Read-only static inspection of the maintainer-supplied original executable,
5,652,480 bytes, SHA-256 `3d465f68d1595278ec7d7026a8194aafbc517a830ec4d7110bd1a70dc60c8572`.
No game executable or assets are committed.

## Native paths verified

- Device vtable at VA 0x8a9e48, slot 4 / offset 0x10: logical-to-object lookup, VA 0x8218e0. Existing isolation bypasses its joystick path. The model selector at 0x189ca88 is initialized from CONTROLLER_TYPE (0x8c84a0).
- Slot 5 / offset 0x14 (0x822180) reads the current normalized object value. Slot 6 / offset 0x18 (0x8223b0) reads the previous value. Slot 7 / offset 0x1c (0x8223e0) reads the current-minus-previous difference. The latter two are not interchangeable. Object size is 0x150, current at +0x148, previous at +0x14c. Native POV conversion is special.
- The manager path at 0x7c4620 is a logical input query, using per-action lists and virtual reads; the path checks previous/current and accumulates results. It must not be globally replaced or all keyboard bindings would be lost.
- Script controller is_button_pressed invokes 0x52f330; reads virtual mapping and delta, compares with 1.0 at 0x899f3c. The direction queries resolve to 0x52f450 (up), 0x52f570 (down), 0x52f690 (left), 0x52f7b0 (right). Up/down use native logical axis 3, left/right axis 2. Threshold magnitude 0.8 (double at 0x899fc0); up/left negative, down/right positive.
- Script get_jump_button etc. return numeric constants: jump 184, kick 185, punch 186, web 187, web modifier 188, lock camera 189, swing 192. These are script-facing identifiers, not physical SDL indices or verified logical manager action IDs.
- The native controller configuration getter at 0x823430 reads group 2 from a table at 0x8fb8b8 (11 pairs of values). Original/default pairs are (0,48) through (10,58); the setter at 0x8234c0 uses the same table and enforces unique assignments. The group 2 table is not an SDL mapping.
- is_controller_plugged_in script method returns constant 1.0 at 0x51d341; this must not be treated as hardware presence.
- Script event name table at 0x8c8ba8 includes X/Square/Triangle/Circle, L/R buttons, directions, Start/Select, raw DirectInput buttons. Event table ordinals are not yet proven to equal logical input IDs.

## SDL normalization

Convert the gated owner snapshot to signed stick floats [-1,1] and unsigned trigger floats [0,1]. Per-axis stick dead zone ±8000 and trigger dead zone 0..4000 match existing neutral arming. Rescale remaining travel; preserve both signed endpoints and exact rest zero. These are initial conservative thresholds, not a final gameplay sensitivity choice. Add bounded diagnostic log fields and exhaustive monotonicity/boundary tests. No game input writes yet.

## Next gate

Determine native input dispatch for script events and actual gameplay action bindings, then choose a virtual logical state bridge that preserves keyboard and supplies current/previous/delta consistently, independent of a native joystick instance. Do not equate script identifiers with physical indices. Maintain isolation as reference until the first mapped actions are proven.

## First frontend event trial

Exact original US 1.3 static evidence: event name table at 0x8c8ba8 and ID/state pairs at 0x8c89a0 confirm X=0, Circle=6, Left=20, Right=22, Up=24, Down=26; release follows press. Original script update at 0x52f8d0 uses vtable slot +0x10 to dispatch these IDs directly when its arbitration flag is false. Controller class table 0x899f48 contains update slot 7 (0x405f33 -> 0x52f8d0) and dispatch slot 4 (0x405e48 -> 0x4a09d0). Constructor 0x52e8e4..0x52e905 creates two 0x14-byte objects, stores the first at 0x9143b8. Dispatcher returns with ret 4; update returns with no arguments. These are native script events, not synthetic keys.

`--launch-sdl3-menu-test` retains isolation and installs a guarded process-local vtable slot shim from the existing GUI-thread Present observer. Calls original update first, then emits at most one event on player 1 only when focused, fresh frontend geometry was presented, and the original script direct-dispatch gates permit it. No arbitrary gameplay inputs, no Start, no repeat, no right stick or trigger actions. D-pad/left-stick directions and South/East only. On focus/context/owner loss, discard pending edges and require neutral. Normal launch and read-only isolation command are unchanged. Hook is restored on explicit shutdown. Tests cover button/axis transitions, owner changes, neutral gating and hysteresis; actual native dispatch and menu recognition need Wine/Windows validation. Native arbitration mode is deliberately not yet supported; logs may reveal this is a required path.

## Build 147 feedback and gate diagnostics

Wine log: SDL3 initialized, Sony 054c:05c4 selected, 119 changed samples (including South/East and D-pad), frontend hook installed, frontend evidence toggled active/inactive, zero dispatched SDL3 menu events. Maintainer confirms no reaction. Thus no successful native menu routing is claimed. No evidence of a hardware/normalization failure.

The original update's arbitration path ends at 0x53141f (thunk 0x40277f -> 0x52f2f0), flushing its native event list through the same virtual dispatcher at +0x10. The next trial allows independent SDL ownership to dispatch after that original update, regardless of arbitration flag, but preserves native enable/disable, abort, object, freshness, focus, and frontend gates. No legacy device selection/queue/flag changes. Add bounded once-per-second gate reports (including callback counts and foreign-thread counts) to establish which condition prevents delivery. This is a hypothesis-driven change, not a confirmed diagnosis. The frontend geometry gate remains conservative; transition coverage is still incomplete. Retest using the same launch command.

## Build 148: identified false dispatch gate

Maintainer reports no menu response. Wine log: 81 changed SDL samples, 1134 update callbacks, zero foreign-thread callbacks, frontend context active, owner 1 armed, native enable=1 disable=0 arbitration=1 block=0, events=0. During the stable menu, every gate report says native_abort (1). The old diagnostic name is misleading.

Rechecked original US 1.3 image SHA-256 3d465f68d1595278ec7d7026a8194aafbc517a830ec4d7110bd1a70dc60c8572. Initial bytes at 0x8c8ba0 are 01 01 00 00. At 0x52fa4f..0x52fa56, the native scan checks byte 0x8c8ba1 and branches to 0x53140d if set. That tail still dispatches the arbitration queue via 0x53141f -> 0x52f2f0 when arbitration is enabled. The native event dispatcher at 0x4a09d0 tests the controller object block bit, not this scan-stop byte. Therefore remove the extra post-update abort gate, retaining the byte in diagnostics, not changing native memory or the original scan. Other guards remain unchanged; test the extracted pure dispatch gate for enable/disable/block. Actual frontend response is pending live verification.

## Build 149 acceptance and pause menu trial

Maintainer confirms navigation and confirmation work in the frontend with a DS4 under Wine. CI build 149 passed. The log shows 27 native events and 4249 update calls (no foreign-thread calls); directional and South button events were dispatched. East was sampled outside the frontend, so back/cancel is not yet visually validated. During missions and the subsequent pause screen the frontend gate remained false. No gameplay or pause controls are claimed working yet.

Extend the existing six-button menu event trial to the pause context: use the existing verified pause backdrop predicate only under the combat script geometry gate, require successful draw on the device and successful Present, consume the frame evidence every Present, and keep frontend/pause/none contexts distinct. Reset edge policy on context change; no repeat or gameplay actions. Log the actual scope. Open pause using the keyboard for this test; Start-to-pause will require a separately verified native action path. Same launch command. Pause backdrop recognition and event delivery in this context still need live validation.

## Build 150 acceptance and Start trial

Maintainer confirms navigation, validation and back in both frontend and pause under Wine (DS4). CI 150 passed. Log records 53 native events; pause directions trigger change_focus_top_level. Native arbitration is 0 in pause/gameplay and 1 in frontend in this run. No gameplay action mapping yet.

Original image SHA-256 verified locally. Event-name pointers 0x8c8c18/0x8c8c1c identify START_PRESSED/START_RELEASED (28/29), confirmed by the native scan at 0x52f9bd and corresponding release path. The original dispatcher is already validated for menus. Try these native events from the selected SDL Start button (index 6), without synthesizing Escape. Start has its own edge latch across gameplay/pause; it requires neutral after owner/focus/eligibility loss and cannot repeat while held. Only permit outside pause with the verified gameplay script plan, non-arbitrated native update, and no recognized loading frame/active hold. This is not a comprehensive cinematic detector. Menu directions/face actions remain disabled outside menu contexts. Start behavior is experimental: event receipt does not prove that the PC gameplay script is subscribed to Start. If ignored, investigate the PC pause command path rather than assuming it is a hardware issue. Same launch command. Add pure policy regression tests for hold, release, context interruption and owner change.

## Build 151 feedback: native pause method and Exit modal

Wine build 151 passed CI. Seven Start press/release pairs reached native script dispatcher in gameplay but maintainer confirms no pause response. Exit confirmation also cannot be operated by controller. Log shows frontend becoming none immediately after opening Exit, while native arbitration remains 1 and input updates continue. The native MENU.SXL zfrontend::sub_menu function (offset 201784, 674 bytes) explicitly subscribes UP_PRESSED, DOWN_PRESSED, X_PRESSED and CIRCLE_PRESSED for the exit dialog, at offsets 468–578. Therefore the Exit issue is frontend detection, not a missing script button mapping. Recognize the two verified black matte halves (depth .0003325 / rhw 332500, diffuse ff000000, UV .5, bounds x=-.15..1.15, y=-.05.. .55 and .55..1.15), require both successful draws on the same presented device under the verified frontend script plan. Separate Exit context, reuse existing navigation; no automatic confirmation or native exit call. Pure geometry checks added.

For Start, original US 1.3 SHA256 reverified. Global script pause_game(num), registered at 0x51bdc7 with table 0x89940c, handler 0x51ea60 calls thiscall 0x40ff92 -> 0x5c5c40 on nonzero, and 0x404ae3 -> 0x5c5e20 on zero, using game object [0x920690]. is_paused() handler 0x51e970 reads game byte +0x18b. Opening method invokes native activate path at 0x5c5d1d..0x5c5d50 and sets paused at 0x5c5d63; resume clears paused at 0x5c5f6d. Trial calls those methods once per armed Start press on the existing GUI thread, after native controller update, with signatures checked and explicit gameplay/unpaused or pause/paused agreement. Keep all existing focus, owner, freshness, loading and context gates. Start release merely rearms; remove duplicate script Start dispatch. This is native pause_game behavior, not yet proven identical to all keyboard Escape paths. Pause before/after state diagnostics and context mismatch tests added. No gameplay movement, keyboard emulation or changes to native pause flags. Same launch command. Live Wine/Windows validation pending.
