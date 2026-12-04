#!/usr/bin/env python3
"""Read-only development aid for observed v8 gameplay script packages.
Reports direct native scale call references and adjacent literal operands.
Not a full VM decompiler; does not execute or modify package contents.
"""
import argparse
import struct
from pathlib import Path

SCALE_NAMES = {"set_scale(num)", "scale_to(num)", "scale_to(num,num,num)"}

def package_scripts(path):
    if path.stat().st_size > 512 * 1024 * 1024:
        raise ValueError("package too large")
    data = path.read_bytes()
    version, count, payload = struct.unpack_from("<III", data)
    base = len(data) - payload
    if version != 8 or not 0 < count <= 65536 or base < 12 + count * 48:
        raise ValueError("unsupported package index")
    entries = {}
    expected = 0
    for i in range(count):
        raw, size, offset = struct.unpack_from("<40sII", data, base-count*48+i*48)
        if b"\0" not in raw or offset != expected or offset+size > payload:
            raise ValueError("unsupported entry")
        name = raw.split(b"\0", 1)[0].decode("ascii").upper()
        if not name or name in entries:
            raise ValueError("invalid or duplicate name")
        entries[name] = (base+offset, size)
        expected += size
    if expected != payload:
        raise ValueError("incomplete index")
    for name, (offset, size) in entries.items():
        if not name.endswith(".SX"):
            continue
        code_at, code_size = entries[name+"L"]
        if size > 8*1024*1024 or code_size > 32*1024*1024:
            raise ValueError("script exceeds research limit")
        yield name, data[offset:offset+size].decode("latin1"), data[code_at:code_at+code_size]

def descriptors(text, code):
    lines = text.splitlines()
    if lines[0] != "strngtbl":
        raise ValueError("unknown SX header")
    n = int(lines[1])
    if not 0 <= n <= 100000:
        raise ValueError("invalid string count")
    strings = []
    for line in lines[2:2+n]:
        if not (line.startswith('"') and line.endswith('"')):
            raise ValueError("invalid string table")
        strings.append(line[1:-1])
    i = lines.index("scrobjs", 2+n)+1
    obj = ""
    ordinal = 0
    while i < len(lines):
        if lines[i] == "scrobj":
            obj = strings[int(lines[i+1])]
            ordinal = 0
            i += 2
            continue
        if lines[i] != "xecutabl":
            i += 1
            continue
        name = strings[int(lines[i+1])]
        j = lines.index("codesiz", i)
        k = lines.index("Nstrings", i, j)
        nr = int(lines[k+1])
        if nr < 0 or k+2+nr != j:
            raise ValueError("unexpected reference table")
        refs = [strings[int(x)] for x in lines[k+2:k+2+nr]]
        length, start = int(lines[j+1]), int(lines[j+3])
        if lines[j+2] != "code" or not 0 <= start <= start+length <= len(code):
            raise ValueError("invalid code span")
        yield obj, ordinal, name, start, code[start:start+length], refs
        ordinal += 1
        i = j+4

def instructions(code):
    p = 0
    while p < len(code):
        at = p
        word, = struct.unpack_from("<H", code, p)
        p += 2
        op, mode = word >> 8, word & 127
        if op > 46 or mode > 16:
            raise ValueError(f"unknown instruction at {at}")
        if word & 128:
            p += 2
        width = 4 if 1 <= mode <= 3 or 8 <= mode <= 11 else 2 if 4 <= mode <= 7 or 15 <= mode <= 16 else 0
        if p+width > len(code):
            raise ValueError(f"truncated operand at {at}")
        raw = code[p:p+width]
        p += width
        value = ((int.from_bytes(raw[:2], "little") << 16) | int.from_bytes(raw[2:], "little")
                 if width == 4 else int.from_bytes(raw, "little") if width else None)
        yield at, op, mode, value

def preceding_literals(ops, i):
    values = []
    for _, op, mode, value in reversed(ops[:i]):
        if (op, mode) != (29, 1):
            break
        values.append(struct.unpack("<f", struct.pack("<I", value))[0])
    return list(reversed(values))

def report(path):
    print(f"package={path.name}")
    for name, sx, sxl in package_scripts(path):
        funcs = list(descriptors(sx, sxl))
        seen = 0
        count = 0
        for obj, ordinal, fn, start, code, refs in funcs:
            if obj != "pause_menu":
                if fn == "pulse_text":
                    print(f"helper={obj}::{fn} ordinal={ordinal} offset={start} bytes={len(code)}")
                continue
            seen += 1
            ops = list(instructions(code))
            for i, (at, op, mode, value) in enumerate(ops):
                if (op, mode) != (4, 10):
                    continue
                cls, method = value >> 16, value & 65535
                if cls >= len(refs) or method >= len(refs):
                    raise ValueError(f"invalid call reference in {fn}+{at}")
                if refs[method] in SCALE_NAMES:
                    count += 1
                    print(f"call={fn}+{at} target={refs[cls]}::{refs[method]} adjacent_literals={preceding_literals(ops,i)}")
        print(f"script={name} pause_functions={seen} direct_scale_calls={count}")
    return 0

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("packages", nargs="+", type=Path)
    args = parser.parse_args()
    for package in args.packages:
        report(package)
