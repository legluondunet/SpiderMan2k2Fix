#!/usr/bin/env python3
"""Read-only US 1.3 controller handler audit. Requires GNU objdump and Python 3."""
import argparse
import hashlib
from pathlib import Path
import re
import shutil
import struct
import subprocess
from collections import deque
from inspect_mouse_input import EXPECTED, inventory, INSN

# Registration instructions observed in controller-audit.log.
# The three adjacent pointers are candidate VM methods, not action IDs.
TABLES = {
    "camera_axis": 0x8976ac, "camera_axis_update": 0x8976a0,
    "action_button_down": 0x899a18, "start_pressed": 0x8999a0,
    "jump_button": 0x89949c, "kick_button": 0x899490,
    "punch_button": 0x899484, "web_button": 0x899478,
    "web_mod_button": 0x89946c, "lock_camera_button": 0x899460,
    "swing_button": 0x89943c, "button_pressed": 0x899fa0,
    "up_pressed": 0x899f94, "down_pressed": 0x899f88,
    "left_pressed": 0x899f7c, "right_pressed": 0x899f70,
}
DIRECT = re.compile(r"^(?:call|jmp)\s+(?:0x)?([0-9a-f]{6,8})\b", re.I)

def audit(path, tool):
    data = path.read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    print(f"controller_handler_audit_schema=1 mode=read_only sha256={digest}")
    if digest != EXPECTED:
        raise ValueError("expected exact official US 1.3 SpiderMan.exe")
    base, sections, _ = inventory(data)
    if base != 0x400000:
        raise ValueError("unexpected image base")
    def offset(va, size=1):
        for _, rva, n, raw, _ in sections:
            if base+rva <= va and va-base-rva+size <= n:
                return raw+va-base-rva
        raise ValueError(f"unbacked VA {va:08x}")
    def executable(va):
        return any(flags&0x20000000 and base+rva <= va < base+rva+n
                   for _, rva, n, _, flags in sections)
    def u32(va):
        return struct.unpack_from("<I",data,offset(va,4))[0]
    def resolve(va):
        seen = set()
        while executable(va) and va not in seen and len(seen)<8:
            seen.add(va)
            off=offset(va)
            if data[off]!=0xe9:
                return va
            dest=va+5+struct.unpack_from("<i",data,offset(va+1,4))[0]
            print(f"thunk=0x{va:08x} target=0x{dest:08x}")
            va=dest
        return va
    roots=set()
    for label,table in TABLES.items():
        print(f"\nmethod={label} table=0x{table:08x}")
        for slot in range(3):
            va=u32(table+4*slot)
            print(f"slot={slot} value=0x{va:08x} executable={int(executable(va))}")
            if executable(va):
                root=resolve(va)
                if executable(root):
                    roots.add(root)
    # Include native input device methods and the manager constructor
    # candidates found in the prior audit, for comparison.
    for slot in range(18):
        va=u32(0x8a9e48+4*slot)
        if executable(va):
            print(f"device_slot={slot} value=0x{va:08x}")
            root=resolve(va)
            if executable(root):
                roots.add(root)
    # Capture full initial basic blocks and bounded reachable call bodies.
    # A range is not asserted to be an exact function boundary.
    queue=deque((va,0) for va in sorted(roots))
    visited=set()
    while queue and len(visited)<144:
        va,depth=queue.popleft()
        if va in visited or not executable(va):
            continue
        visited.add(va)
        span=0x300 if depth==0 else 0x140
        print(f"\nhandler=0x{va:08x} depth={depth} max_bytes={span}")
        output=subprocess.check_output([tool,"-d","-M","intel","--insn-width=16",
            f"--start-address={va:#x}",f"--stop-address={va+span:#x}",
            str(path.resolve())],text=True,errors="replace")
        for line in output.splitlines():
            match=INSN.match(line)
            if not match:
                continue
            asm=match.group(3).strip()
            if asm=="int3":
                break
            print(line)
            target=DIRECT.match(asm)
            if depth<2 and target:
                dest=int(target.group(1),16)
                if executable(dest):
                    root=resolve(dest)
                    if root not in visited and executable(root):
                        queue.append((root,depth+1))
    print(f"\nroot_handlers={len(roots)} handler_excerpts={len(visited)} pending={len(queue)}")
    print("limitation=bounded static disassembly; event IDs, argument meaning and live action routing require validation")
    print("result=complete")

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable",type=Path)
    parser.add_argument("--objdump",default="objdump")
    args=parser.parse_args()
    tool=shutil.which(args.objdump)
    if not tool:
        parser.error("GNU objdump is required (binutils)")
    audit(args.executable,tool)
