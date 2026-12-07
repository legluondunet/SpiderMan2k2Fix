#!/usr/bin/env python3
"""Read-only inventory of pause and combat script variants in a US 1.3 installation.

Run with the installed game directory as argument. Reports hashes and numeric
metadata only; never runs the game, modifies packages, or exports game code.
"""
import argparse
import hashlib
import json
from pathlib import Path
from inspect_pause_script import package_scripts, descriptors, instructions
from verify_pause_typography import HASHES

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
    report = {"schema": 1, "package_count": len(packages),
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
        except (OSError, ValueError, KeyError, IndexError, OverflowError) as exc:
            report["errors"].append({"package": rel, "error": type(exc).__name__})
        except Exception as exc:
            # Malformed package/struct errors are visible, not silently dropped.
            report["errors"].append({"package": rel, "error": type(exc).__name__})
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
