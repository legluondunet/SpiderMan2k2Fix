#!/usr/bin/env python3
"""Read-only inventory of original menu input and mouse setup paths."""
import argparse
import hashlib
import re
import struct
from pathlib import Path
from inspect_pause_script import package_scripts, descriptors, instructions

MOUSE = re.compile(r"mouse|cursor|mse_setup", re.I)
INPUT = re.compile(r"callback|input|keyboard|controller|key_down|button_press|focus|select|setup", re.I)

def report(path):
    print(f"package={path.name}")
    for name, sx, sxl in package_scripts(path):
        funcs = list(descriptors(sx, sxl))
        relevant = [(obj, ordinal, fn, at, code, refs)
                    for obj, ordinal, fn, at, code, refs in funcs
                    if obj.lower() == "controller_setup"
                    or MOUSE.search(obj + "::" + fn)
                    or any(MOUSE.search(r) for r in refs)]
        if not relevant:
            continue
        print(f"script={name} bytes={len(sxl)} sha256={hashlib.sha256(sxl).hexdigest()} relevant_functions={len(relevant)}")
        for obj, ordinal, fn, at, code, refs in relevant:
            detailed = obj.lower() == "controller_setup" or (
                not MOUSE.search(fn) and any(MOUSE.search(r) for r in refs))
            print(f"function={obj}::{fn} ordinal={ordinal} offset={at} bytes={len(code)} sha256={hashlib.sha256(code).hexdigest()}")
            for i, ref in enumerate(refs):
                if detailed or MOUSE.search(ref) or INPUT.search(ref):
                    print(f"  ref[{i}]={ref!r}")
            try:
                ops = list(instructions(code))
            except (ValueError, IndexError, struct.error) as error:
                print(f"  decode_error={error}")
                continue
            if detailed:
                # The actual original instruction spans are included so that
                # any subsequent edit can be constrained to verified operands.
                for i, (pos, op, mode, value) in enumerate(ops):
                    end = ops[i+1][0] if i+1 < len(ops) else len(code)
                    label = ""
                    if (op, mode) == (4, 10):
                        cls, method = value >> 16, value & 65535
                        if cls < len(refs) and method < len(refs):
                            label = f" call={refs[cls]}::{refs[method]}"
                    elif (op, mode) == (29, 3) and value >> 16 < len(refs):
                        label = f" literal={refs[value >> 16]!r}"
                    print(f"  +{pos:05d} {code[pos:end].hex()} op={op} mode={mode} value={value}{label}")
            else:
                for pos, op, mode, value in ops:
                    if (op, mode) != (4, 10):
                        continue
                    cls, method = value >> 16, value & 65535
                    if cls < len(refs) and method < len(refs):
                        target = refs[cls] + "::" + refs[method]
                        if MOUSE.search(target) or INPUT.search(target):
                            print(f"  call={target} offset={pos}")
    return 0

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("packages", nargs="+", type=Path)
    args = parser.parse_args()
    print("mouse_audit_schema=1 mode=read_only")
    for package in args.packages:
        report(package)
    print("result=complete")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
