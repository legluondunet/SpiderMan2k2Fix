#!/usr/bin/env python3
"""Read-only menu audio audit for the original MENU.pkg.
Uses the existing research parser; does not launch or modify the game.
"""
import argparse
import hashlib
import re
from pathlib import Path
from inspect_pause_script import package_scripts, descriptors, instructions

# Known video object executable starts in the US 1.3 MENU.SXL.
VIDEO_STARTS = {1442, 54340, 2420, 55242, 10016, 62066}
AUDIO = re.compile(r"sound|audio|sfx|snd|play_?effect", re.I)
TIMING = re.compile(r"wait|delay|timer|sleep|time|show|visible|animate|transition", re.I)

def report(path):
    print("menu_audio_audit_schema=1")
    print(f"package={path.name} mode=read_only")
    found = False
    for name, sx, sxl in package_scripts(path):
        if name != "MENU.SX":
            continue
        found = True
        funcs = list(descriptors(sx, sxl))
        owners = {obj for obj, _, _, at, _, _ in funcs if at in VIDEO_STARTS}
        print(f"script={name} bytes={len(sxl)} sha256={hashlib.sha256(sxl).hexdigest()}")
        print(f"video_owners={sorted(owners)!r}")
        for obj, ordinal, fn, at, code, refs in funcs:
            direct_audio = any(AUDIO.search(x) for x in refs)
            target = obj in owners or "video" in obj.lower() or "control" in obj.lower()
            if not (direct_audio or target):
                continue
            print(f"function={obj}::{fn} ordinal={ordinal} offset={at} bytes={len(code)}")
            for i, value in enumerate(refs):
                if AUDIO.search(value) or (target and TIMING.search(value)):
                    print(f"  ref[{i}]={value!r}")
            try:
                ops = list(instructions(code))
            except (ValueError, IndexError) as err:
                print(f"  decode_error={err}")
                continue
            for i, (pos, op, mode, value) in enumerate(ops):
                if (op, mode) != (4, 10):
                    continue
                cls, method = value >> 16, value & 65535
                if cls >= len(refs) or method >= len(refs):
                    print(f"  unresolved_call offset={at+pos} ref={cls},{method}")
                    continue
                target_name = refs[cls] + "::" + refs[method]
                if not (AUDIO.search(target_name) or (target and TIMING.search(target_name))):
                    continue
                print(f"  call={target_name} function_offset={pos} absolute_offset={at+pos}")
                for qpos, qop, qmode, qval in ops[max(0, i-4):i+2]:
                    print(f"    instruction offset={qpos} op={qop} mode={qmode} value={qval}")
    if not found:
        raise ValueError("MENU.SX not found in supplied package")
    print("result=complete")
    return 0

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package", type=Path)
    args = parser.parse_args()
    raise SystemExit(report(args.package))
