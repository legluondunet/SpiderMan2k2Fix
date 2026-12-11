#!/usr/bin/env python3
"""Read-only input-path inventory for the exact official US 1.3 game executable.

Requires Python 3 and GNU objdump (binutils). Never executes the game.
Only bounded instruction excerpts and address metadata are printed.
"""
import argparse
from collections import defaultdict, deque
import hashlib
from pathlib import Path
import re
import shutil
import struct
import subprocess
import uuid

EXPECTED = "3d465f68d1595278ec7d7026a8194aafbc517a830ec4d7110bd1a70dc60c8572"
APIS = re.compile(r"^(?:DirectInput(?:8)?Create(?:Ex|A|W)?|"
                  r"Get(?:Async)?KeyState|GetKeyboardState|GetCursorPos|"
                  r"SetCursorPos|ClipCursor|GetClipCursor|ShowCursor|SetCursor|"
                  r"GetCursorInfo|SetCapture|ReleaseCapture|GetCapture|"
                  r"ScreenToClient|ClientToScreen|GetRawInputData|"
                  r"RegisterRawInputDevices|GetRawInputBuffer|"
                  r"GetMessage(?:A|W)|PeekMessage(?:A|W)|DispatchMessage(?:A|W)|"
                  r"GetProcAddress|LoadLibrary(?:Ex)?[AW])$", re.I)
STRINGS = re.compile(rb"mouse|mse_moved|mse_setup", re.I)
HEX = re.compile(r"(?<![A-Za-z0-9_])(?:0x)?([0-9a-f]{6,8})(?![A-Za-z0-9_])", re.I)
INSN = re.compile(r"^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2}\s+)+)\s*(.*)$", re.I)

def inventory(data):
    u16 = lambda at: struct.unpack_from("<H", data, at)[0]
    u32 = lambda at: struct.unpack_from("<I", data, at)[0]
    if data[:2] != b"MZ":
        raise ValueError("not a PE executable")
    pe = u32(0x3c)
    if data[pe:pe+4] != b"PE\0\0" or u16(pe+4) != 0x14c:
        raise ValueError("not PE32 x86")
    count, opt = u16(pe+6), pe+24
    if u16(opt) != 0x10b or u16(pe+20) < 112 or count > 96:
        raise ValueError("unsupported PE layout")
    base = u32(opt+28)
    table = opt+u16(pe+20)
    sections = []
    for i in range(count):
        at = table+40*i
        name = data[at:at+8].split(b"\0",1)[0].decode("ascii","replace")
        vs, va, size, raw = struct.unpack_from("<IIII", data, at+8)
        if raw+size > len(data):
            raise ValueError("section exceeds file")
        sections.append((name, va, size, raw, u32(at+36)))
    def offset(rva, size=1):
        for _, va, n, raw, _ in sections:
            if va <= rva and rva-va+size <= n:
                return raw+rva-va
        raise ValueError(f"unbacked RVA {rva:08x}")
    def cstring(at):
        end = data.find(b"\0", at, min(at+512,len(data)))
        if end < 0:
            raise ValueError("unterminated import name")
        return data[at:end].decode("ascii","replace")
    imports = []
    irva, isize = struct.unpack_from("<II",data,opt+104)
    if irva and isize:
        for i in range(min(isize//20,512)):
            original,stamp,chain,nrva,first = struct.unpack_from("<IIIII",data,offset(irva+i*20,20))
            if not any((original,stamp,chain,nrva,first)):
                break
            dll = cstring(offset(nrva))
            for k in range(4096):
                entry = u32(offset((original or first)+k*4,4))
                if not entry:
                    break
                name = f"ordinal_{entry&65535}" if entry&0x80000000 else cstring(offset(entry+2))
                imports.append((dll,name,base+first+k*4))
            else:
                raise ValueError("unterminated import thunk")
        else:
            raise ValueError("unterminated import descriptors")
    return base,sections,imports

def audit(path, objdump):
    data = path.read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    print(f"input_audit_schema=1 mode=read_only bytes={len(data)} sha256={digest}")
    if digest != EXPECTED:
        raise ValueError("expected exact official US 1.3 SpiderMan.exe")
    base,sections,imports = inventory(data)
    targets = defaultdict(list)
    for dll,name,va in imports:
        if APIS.fullmatch(name) or "dinput" in dll.lower():
            print(f"import={dll}!{name} iat_va=0x{va:08x}")
            targets[va].append(f"import:{dll}!{name}")
    guids = {
        "GUID_SysMouse":"6f1d2b60-d5a0-11cf-bfc7-444553540000",
        "GUID_SysKeyboard":"6f1d2b61-d5a0-11cf-bfc7-444553540000",
        "GUID_Joystick":"6f1d2b70-d5a0-11cf-bfc7-444553540000",
    }
    for name,rva,size,raw,flags in sections:
        print(f"section={name} va=0x{base+rva:08x} bytes={size} executable={int(bool(flags&0x20000000))}")
        part = data[raw:raw+size]
        for label,guid in guids.items():
            needle = uuid.UUID(guid).bytes_le
            start=0
            while True:
                pos=part.find(needle,start)
                if pos<0:
                    break
                va=base+rva+pos
                print(f"guid={label} va=0x{va:08x}")
                targets[va].append(label)
                start=pos+1
        if not flags&0x20000000:
            n=0
            for m in re.finditer(rb"[\x20-\x7e]{4,100}\x00",part):
                value=m.group()[:-1]
                if not STRINGS.search(value):
                    continue
                va=base+rva+m.start()
                print(f"string={value.decode('ascii')!r} va=0x{va:08x}")
                targets[va].append("string:"+value.decode("ascii"))
                n+=1
                if n>=100:
                    print(f"string_limit_reached={name}")
                    break
    # Discover native import thunks and direct absolute references in
    # one streaming pass, then resolve relative calls in a second pass.
    def scan(known, discover=False):
        previous=deque(maxlen=6)
        tail=0
        matches=0
        seen=defaultdict(int)
        with subprocess.Popen([objdump,"-d","-M","intel",str(path.resolve())],
                              stdout=subprocess.PIPE,text=True,errors="replace") as proc:
            for line in proc.stdout:
                line=line.rstrip()
                m=INSN.match(line)
                if not m:
                    continue
                at=int(m.group(1),16)
                asm=m.group(3)
                found=set()
                for v in HEX.findall(asm.split("#",1)[0]):
                    found.update(known.get(int(v,16),()))
                if discover:
                    if asm.lstrip().startswith("jmp") and found:
                        for label in sorted(found):
                            if label.startswith("import:"):
                                targets[at].append("thunk:"+label[7:])
                else:
                    active=sorted(x for x in found if seen[x]<12)
                    if active and matches<400:
                        for label in active:
                            seen[label]+=1
                        matches+=1
                        print(f"\nxref=0x{at:08x} targets={';'.join(active)}")
                        for p in previous:
                            print("  "+p)
                        print(" >"+line)
                        tail=8
                    elif tail:
                        print("  "+line)
                        tail-=1
                previous.append(line)
            if proc.wait():
                raise RuntimeError("objdump failed")
        if not discover:
            print(f"\nstatic_xref_excerpts={matches} max_per_target=12 global_limit=400")
    scan(dict(targets),True)
    scan(dict(targets))
    print("result=complete")
    print("limitation=static references only; dynamic COM calls and runtime input ownership still require verification")

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable",type=Path)
    parser.add_argument("--objdump",default="objdump")
    args=parser.parse_args()
    tool=shutil.which(args.objdump)
    if not tool:
        parser.error("GNU objdump is required (binutils)")
    audit(args.executable,tool)
