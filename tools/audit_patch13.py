#!/usr/bin/env python3
"""Read-only US 1.3 input/output audit and complete installation comparison."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import stat
import zipfile
import zlib
from inspect_patch13 import manifest, SIZE, EXPECTED

ORIGINAL_EXE = "9bb50a9810798e3a2e83d659852ff578241dcc8e25941a7331a1290c51a60a38"

def patch_manifest(path):
    if path.suffix.lower() == ".zip":
        with zipfile.ZipFile(path) as archive:
            members = archive.infolist()
            if len(members) != 1 or members[0].filename.lower() != "stm_patch_v1.3.exe" or members[0].file_size != SIZE:
                raise ValueError("Unexpected patch archive")
            data = archive.read(members[0])
    else:
        if path.stat().st_size != SIZE:
            raise ValueError("Unexpected patch size")
        data = path.read_bytes()
    return manifest(data)

def fingerprint(path):
    sha = hashlib.sha256()
    crc = size = 0
    before = path.stat(follow_symlinks=False)
    if not stat.S_ISREG(before.st_mode):
        raise ValueError("Not a regular file: " + str(path.name))
    with path.open("rb") as stream:
        while chunk := stream.read(1024 * 1024):
            sha.update(chunk)
            crc = zlib.crc32(chunk, crc)
            size += len(chunk)
    after = path.stat(follow_symlinks=False)
    if (before.st_size, before.st_mtime_ns, before.st_ino) != (after.st_size, after.st_mtime_ns, after.st_ino) or size != before.st_size:
        raise ValueError("File changed during scan: " + str(path.name))
    return dict(bytes=size, crc32=f"{crc:08x}", sha256=sha.hexdigest())

def snapshot(root):
    root = root.resolve(strict=True)
    if not root.is_dir():
        raise ValueError("Expected game directory")
    result = {}
    def fail(error):
        raise error
    for current, dirs, names in os.walk(root, followlinks=False, onerror=fail):
        for name in dirs + names:
            p = Path(current) / name
            if p.is_symlink() or getattr(p.stat(follow_symlinks=False), "st_file_attributes", 0) & 0x400:
                raise ValueError("Unsafe link or reparse point: " + p.relative_to(root).as_posix())
        for name in names:
            path = Path(current) / name
            relative = path.relative_to(root).as_posix()
            key = relative.casefold()
            if key in result:
                raise ValueError("Case-insensitive path collision: " + relative)
            result[key] = dict(path=relative, **fingerprint(path))
    return result

def audit(files, rows, phase):
    results = []
    for row in rows:
        key = row["path"].casefold()
        f = files.get(key)
        if row["kind"] == "differential":
            prefix = "second" if phase == "original" else "first"
            expected = dict(bytes=row[prefix+"_size"], crc32=row[prefix+"_crc32"])
        elif phase == "patched":
            expected = dict(bytes=row["file_bytes"], sha256=row["file_sha256"])
        elif key == "spiderman.exe":
            expected = dict(bytes=5660672, sha256=ORIGINAL_EXE)
        else:
            results.append(dict(path=row["path"], status="baseline_not_constrained", actual=f))
            continue
        status = "missing" if f is None else "ok" if all(f[k] == v for k,v in expected.items()) else "mismatch"
        results.append(dict(path=row["path"], status=status, expected=expected, actual=f))
    return results

def compare(before, after, targets):
    rows = []
    for key in sorted(before.keys() | after.keys()):
        old, new = before.get(key), after.get(key)
        if old is None:
            status = "added"
        elif new is None:
            status = "removed"
        elif old["sha256"] != new["sha256"] or old["bytes"] != new["bytes"]:
            status = "modified"
        else:
            status = "unchanged"
        if status != "unchanged" or key in targets:
            rows.append(dict(path=(new or old)["path"], status=status, expected_destination=key in targets, before=old, after=new))
    return rows

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("patch", type=Path)
    parser.add_argument("original", type=Path, help="untouched original game directory")
    parser.add_argument("--patched", type=Path, help="separate updated game directory")
    args = parser.parse_args()
    rows = patch_manifest(args.patch)["files"]
    before = snapshot(args.original)
    original = audit(before, rows, "original")
    report = dict(schema=1, patch_sha256=EXPECTED, original_files=len(before),
                  original_audit=original, original_inventory=list(before.values()))
    failures = sum(r["status"] in ("missing","mismatch") for r in original)
    if args.patched:
        if args.original.resolve() == args.patched.resolve():
            raise ValueError("Original and patched directories must be distinct")
        after = snapshot(args.patched)
        updated = audit(after, rows, "patched")
        changes = compare(before, after, {r["path"].casefold() for r in rows})
        report.update(patched_files=len(after), patched_audit=updated,
                      patched_inventory=list(after.values()), changes=changes,
                      unexpected_changes=[r["path"] for r in changes if r["status"]!="unchanged" and not r["expected_destination"]],
                      patched_summary={s:sum(r["status"]==s for r in updated) for s in ("ok","missing","mismatch")})
        failures += sum(r["status"] in ("missing","mismatch") for r in updated)
    report["original_summary"] = {s:sum(r["status"]==s for r in original) for s in ("ok","missing","mismatch","baseline_not_constrained")}
    report["failed_checks"] = failures
    print(json.dumps(report, indent=2))
    return int(bool(failures))

if __name__ == "__main__":
    raise SystemExit(main())
