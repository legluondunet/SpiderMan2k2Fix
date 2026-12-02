#!/usr/bin/env python3
"""Read-only manifest of the exact supplied US 1.3 Wise updater (no payload output)."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import zipfile
import zlib

EXPECTED = "888f32a79ac8e633ef154412fc230bdc5229a9e622225756cb4037ce951c9081"
SIZE = 3115657

def manifest(data):
    if len(data) != SIZE or hashlib.sha256(data).hexdigest() != EXPECTED:
        raise ValueError("Unknown patch input")
    blocks = {}
    offset = 15022
    while offset < len(data):
        decoder = zlib.decompressobj(-15)
        payload = decoder.decompress(data[offset:], 16 * 1024 * 1024)
        if not decoder.eof:
            raise ValueError("Invalid or oversized stream")
        consumed = len(data) - offset - len(decoder.unused_data)
        end = offset + consumed + 4
        if end > len(data) or struct.unpack_from("<I", data, end - 4)[0] != zlib.crc32(payload):
            raise ValueError("Stream CRC mismatch")
        blocks[offset] = (len(blocks), end, payload)
        offset = end
    if len(blocks) != 73:
        raise ValueError("Unexpected stream count")
    script = blocks[20083][2]
    matches = list(re.finditer(rb"%MAINDIR%\\[^\x00\r\n]+?\.(?:pkg|exe|inf|rtf|txt)\x00", script, re.I))
    if len(matches) != 111:
        raise ValueError("Unexpected destination count")
    for a,b in zip(matches[:104:2], matches[1:104:2]):
        if a.group() != b.group():
            raise ValueError("Unexpected differential destination pair")
    rows = []
    for m in matches[:104:2] + matches[104:]:
        path = m.group()[10:-1].decode("ascii").replace("\\", "/")
        start, stop = struct.unpack_from("<II", script, m.start() - 40)
        index, end, payload = blocks[start + 127738]
        if end != stop + 127738:
            raise ValueError("Script stream boundary mismatch")
        row = dict(path=path, stream=index, payload_bytes=len(payload),
                   payload_sha256=hashlib.sha256(payload).hexdigest())
        if path.lower().endswith(".pkg"):
            if not (14 <= index <= 65 and payload[0] == 1 and payload[13:17] == b"\x19\0\0\0"):
                raise ValueError("Unexpected differential header")
            first_crc, first_size = struct.unpack_from("<II", payload, 5)
            second_crc, second_size = struct.unpack_from("<II", payload, 17)
            row.update(kind="differential", first_crc32=f"{first_crc:08x}",
                       first_size=first_size, second_crc32=f"{second_crc:08x}",
                       second_size=second_size)
        else:
            row.update(kind="full_file", file_sha256=row["payload_sha256"], file_bytes=len(payload))
        rows.append(row)
    if len({r["path"].casefold() for r in rows}) != 59 or len({r["stream"] for r in rows}) != 59:
        raise ValueError("Duplicate destination or payload")
    return {"schema":1,"patch_sha256":EXPECTED,"stream_count":len(blocks),
            "differential_header_direction":"second_size_matches_existing_disc_inventory; CRC direction not yet verified by applying patch",
            "files":rows}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("patch", type=Path)
    args = parser.parse_args()
    if args.patch.suffix.lower() == ".zip":
        with zipfile.ZipFile(args.patch) as archive:
            members = archive.infolist()
            if len(members) != 1 or members[0].filename.lower() != "stm_patch_v1.3.exe" or members[0].file_size != SIZE:
                raise ValueError("Unexpected archive contents")
            data = archive.read(members[0])
    else:
        if args.patch.stat().st_size != SIZE:
            raise ValueError("Unexpected file size")
        data = args.patch.read_bytes()
    print(json.dumps(manifest(data), indent=2))

if __name__ == "__main__":
    main()
