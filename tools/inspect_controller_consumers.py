#!/usr/bin/env python3
"""Read-only US 1.3 controller consumer audit. Python 3 + GNU objdump.

Uses the same PE inventory and executable hash guard as inspect_mouse_input.
Prints vtable entries, logical controller names and bounded code references.
Does not execute or modify the game.
"""
import argparse
from collections import defaultdict, deque
import hashlib
from pathlib import Path
import re
import shutil
import struct
import subprocess
from inspect_mouse_input import EXPECTED, HEX, INSN, inventory

# Verified from the original mouse-engine disassembly, not game action IDs.
DEVICE_VTABLE = 0x8A9E48
KNOWN = {
    0x8218E0: "device_logical_object_lookup",
    0x822180: "device_object_axis_read",
    0x822450: "device_state_poll",
    DEVICE_VTABLE: "device_vtable",
    0x189CA88: "native_controller_model_selector",
}
NAMES = re.compile(rb"script_controller|CONTROLLER_[12]|"
                   rb"(?:CAMERA|LOOK|SWING|JUMP|ATTACK|PUNCH|KICK|WEB|PAUSE|"
                   rb"LOCK_ON|TARGET|MOVE|STICK|BUTTON|PAD|TRIGGER|DPAD)"
                   rb"[_A-Z0-9]*(?:PRESSED|RELEASED|DOWN|UP|AXIS|CONTROL|BUTTON|LEFT|RIGHT)|"
                   rb"(?:X|CIRCLE|SQUARE|TRIANGLE|L[123]|R[123]|START|SELECT|"
                   rb"UP|DOWN|LEFT|RIGHT)_PRESSED", re.I)

def audit(path, tool):
    data = path.read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    print(f"controller_consumer_audit_schema=1 mode=read_only sha256={digest}")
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
    targets = defaultdict(set)
    for va,label in KNOWN.items():
        targets[va].add(label)
    # No assumption about table length: stop at the first non-code pointer,
    # and label entries as candidates rather than a proven class ABI.
    for slot in range(24):
        va = struct.unpack_from("<I",data,offset(DEVICE_VTABLE+slot*4,4))[0]
        if not executable(va):
            print(f"device_vtable_stop slot={slot} value=0x{va:08x}")
            break
        label = f"device_vtable_candidate_{slot:02d}"
        print(f"{label} offset=0x{slot*4:02x} function=0x{va:08x}")
        targets[va].add(label)
    names = {}
    for name,rva,n,raw,flags in sections:
        if flags&0x20000000:
            continue
        part = data[raw:raw+n]
        for m in re.finditer(rb"[\x20-\x7e]{4,120}\x00",part):
            value=m.group()[:-1]
            if not NAMES.search(value):
                continue
            va=base+rva+m.start()
            if len(names)>=256:
                break
            names[va]=value.decode("ascii")
            targets[va].add("name:"+names[va])
            print(f"controller_name va=0x{va:08x} value={names[va]!r}")
    # Native script registrations often refer to an aligned pointer in data,
    # not directly to the name. Find a bounded set of these references.
    pointer_count=0
    for name,rva,n,raw,flags in sections:
        if flags&0x20000000:
            continue
        for pos in range(0,n-3,4):
            value=struct.unpack_from("<I",data,raw+pos)[0]
            if value not in names:
                continue
            va=base+rva+pos
            targets[va].add("name_pointer:"+names[value])
            pointer_count+=1
            if pointer_count<=256:
                lo=max(0,pos-8);hi=min(n,pos+24)
                words=data[raw+lo:raw+hi]
                print(f"name_pointer va=0x{va:08x} name={names[value]!r} nearby_bytes={words.hex()}")
            if pointer_count>=256:
                break
        if pointer_count>=256:
            break
    # Keep priority for known native entry points. Collect each occurrence
    # with a bounded context; never dump the whole executable.
    previous=deque(maxlen=10)
    reports=[]
    counts=defaultdict(int)
    pending=[]
    with subprocess.Popen([tool,"-d","-M","intel","--insn-width=16",str(path.resolve())],
                          stdout=subprocess.PIPE,text=True,errors="replace") as proc:
        for line in proc.stdout:
            line=line.rstrip()
            m=INSN.match(line)
            if not m:
                continue
            va=int(m.group(1),16)
            asm=m.group(3).split("#",1)[0].strip()
            # objdump may print embedded jump tables as instructions.
            # These are static candidates only, not verified execution.
            for record in pending:
                record[3].append(line)
            pending=[record for record in pending if len(record[3])<10]
            found=set()
            for v in HEX.findall(asm):
                found.update(targets.get(int(v,16),()))
            selected=[]
            for label in sorted(found):
                limit=32 if not label.startswith(("name:","name_pointer:")) else 4
                if counts[label]<limit:
                    selected.append(label)
            if selected and len(reports)<1200:
                for label in selected:
                    counts[label]+=1
                record=(va,selected,list(previous)+[">"+line],[])
                reports.append(record)
                pending.append(record)
            previous.append(line)
        if proc.wait():
            raise RuntimeError("objdump failed")
    reports.sort(key=lambda r:(all(x.startswith(("name:","name_pointer:")) for x in r[1]),r[0]))
    for va,labels,before,after in reports:
        print(f"\nxref=0x{va:08x} targets={';'.join(labels)}")
        print("\n".join(before+after))
    print(f"\ncontroller_names={len(names)} name_pointer_candidates={pointer_count} xref_excerpts={len(reports)}")
    print("limitation=static candidates only; virtual dispatch and logical action IDs require runtime evidence")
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
