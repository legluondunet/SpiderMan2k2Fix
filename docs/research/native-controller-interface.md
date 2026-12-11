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
