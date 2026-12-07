#!/usr/bin/env python3
"""Read-only inventory of pause and combat script variants in a US 1.3 installation.

Run with the installed game directory as argument. Reports hashes and numeric
metadata only; never runs the game, modifies packages, or exports game code.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

# Standalone copy of the read-only package parser and reference hashes.
HASHES = {
    "position_buttons": "831b325ce1a3a06858e51b0e3ae225b8731f7f261ad07bea63c4c653d85ffe15",
    "kill_focus_top_level": "997a1251a7083dbfe741393e9acca1bbf97cec9291e1d1d8eef05a9ae45be9f9",
    "change_focus_top_level": "6f1ac4b73e360edc08f2a30d59dce8ab3d4eb3ba4759d6c5bec060a6438ebcb6",
    "change_focus_volume_level": "bcf0907a92e09610306dd5671cbb393d8466b0674e5c3881e73c7fd67455fb1e",
    "change_focus_options_level": "7d48d5c72cc037130c7ba04aa179edaf918cf0f3b274f96fbb7bf5c8a204ef88"
}

def package_scripts(path):
    if path.stat().st_size > 512 * 1024 * 1024:
        raise ValueError("package too large")
    data = path.read_bytes()
    if len(data) < 12:
        raise ValueError("package header shorter than 12 bytes")
    # The first word varies between installed packages (1 through 71 in
    # the maintainer inventory). Its meaning is not established; it is
    # not a verified format version. Validate the actual index instead.
    header_word, count, payload = struct.unpack_from("<III", data)
    base = len(data) - payload
    if not 0 < count <= 65536 or base < 12 + count * 48:
        raise ValueError(f"unsupported package index: header_word={header_word}, count={count}, payload={payload}, file_size={len(data)}")
    entries = {}
    spans = []
    for i in range(count):
        raw, size, offset = struct.unpack_from("<40sII", data, base-count*48+i*48)
        if b"\0" not in raw or offset+size > payload:
            raise ValueError(f"invalid index entry {i}: name_terminated={bytes([0]) in raw}, offset={offset}, size={size}, payload={payload}")
        name = raw.split(b"\0", 1)[0].decode("ascii").upper()
        if not name or name in entries:
            raise ValueError("invalid or duplicate name")
        entries[name] = (base+offset, size)
        if size:
            spans.append((offset, offset+size, i))
    # Permit alignment padding and out-of-order entries, but not overlap.
    previous_end = 0
    for start, end, i in sorted(spans):
        if start < previous_end:
            raise ValueError(f"overlapping index entry {i}: offset={start}, previous_end={previous_end}")
        previous_end = end
    for name, (offset, size) in entries.items():
        if not name.endswith(".SX"):
            continue
        code_at, code_size = entries[name+"L"]
        if size > 8*1024*1024 or code_size > 32*1024*1024:
            raise ValueError("script exceeds research limit")
        yield name, data[offset:offset+size].decode("latin1"), data[code_at:code_at+code_size]

def descriptors(text, code):
    lines = text.splitlines()
    if not lines or lines[0] != "strngtbl":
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
            if p+2 > len(code):
                raise ValueError(f"truncated extra size at {at}")
            p += 2
        width = 4 if 1 <= mode <= 3 or 8 <= mode <= 11 else 2 if 4 <= mode <= 7 or 15 <= mode <= 16 else 0
        if p+width > len(code):
            raise ValueError(f"truncated operand at {at}")
        raw = code[p:p+width]
        p += width
        value = ((int.from_bytes(raw[:2], "little") << 16) | int.from_bytes(raw[2:], "little")
                 if width == 4 else int.from_bytes(raw, "little") if width else None)
        yield at, op, mode, value

COMBAT = {"create_combo_list_objects", "create_combo_text", "create_combo_buttons",
          "place_combo_list_widget", "display_combo"}

def sha(data):
    return hashlib.sha256(data).hexdigest()

def inspect(path):
    for name, sx, code in package_scripts(path):
        funcs = []
        for obj, ordinal, fn, start, body, refs in descriptors(sx, code):
            if fn not in COMBAT and (obj != "pause_menu" or fn not in HASHES):
                continue
            digest = sha(body)
            item = {"object": obj, "name": fn, "ordinal": ordinal,
                    "offset": start, "bytes": len(body), "sha256": digest,
                    "reference_table_sha256": sha(json.dumps(refs, ensure_ascii=True,
                                                             separators=(",", ":")).encode("ascii")),
                    "known_pause_exact": digest == HASHES.get(fn)}
            try:
                ops = list(instructions(body))
                item["instruction_count"] = len(ops)
                item["shape_sha256"] = sha(json.dumps([op[:3] for op in ops],
                                                     separators=(",", ":")).encode("ascii"))
            except (ValueError, IndexError, OverflowError) as exc:
                item["decode_error"] = type(exc).__name__
            funcs.append(item)
        if funcs:
            yield {"script": name, "bytes": len(code), "sha256": sha(code),
                   "functions": funcs,
                   "known_pause_complete": all(
                       sum(f["object"] == "pause_menu" and f["name"] == name for f in funcs) == 1
                       and any(f["object"] == "pause_menu" and f["name"] == name
                               and f["known_pause_exact"] for f in funcs)
                       for name in HASHES)}

def audit(root):
    root = root.resolve()
    if not root.is_dir():
        raise ValueError("expected installed game directory")
    packages = sorted(p for p in root.rglob("*")
                      if p.is_file() and p.suffix.lower() == ".pkg")
    report = {"schema": 3, "package_count": len(packages),
              "packages_with_matches": [], "errors": []}
    variants = {}
    for p in packages:
        rel = p.relative_to(root).as_posix()
        try:
            rows = list(inspect(p))
            if rows:
                report["packages_with_matches"].append({"package": rel, "scripts": rows})
                for row in rows:
                    for fn in row["functions"]:
                        key = (fn["object"], fn["name"], fn["sha256"])
                        entry = variants.setdefault(key, {"object": key[0], "name": key[1],
                            "sha256": key[2], "bytes": fn["bytes"], "occurrences": 0})
                        entry["occurrences"] += 1
        except Exception as exc:
            # Keep failures explicit; never classify unsupported archives as empty.
            error = {"package": rel, "error": type(exc).__name__, "detail": str(exc)[:300]}
            try:
                error["file_size"] = p.stat().st_size
                with p.open("rb") as stream:
                    header = stream.read(12)
                if len(header) == 12:
                    error["header_u32_le"] = list(struct.unpack("<III", header))
            except OSError:
                pass
            report["errors"].append(error)
    report["function_variants"] = [variants[k] for k in sorted(variants)]
    report["packages_without_matches"] = (len(packages)
        - len(report["packages_with_matches"]) - len(report["errors"]))
    return report

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path)
    args = parser.parse_args()
    report = audit(args.game)
    print(json.dumps(report, indent=2, ensure_ascii=True))
    return 0 if report["package_count"] and not report["errors"] else 1

if __name__ == "__main__":
    raise SystemExit(main())
