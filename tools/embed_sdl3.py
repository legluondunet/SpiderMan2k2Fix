"""Embed the verified SDL3 DLL and its upstream license and notices."""
import pathlib
import sys

directory, output = map(pathlib.Path, sys.argv[1:])
with output.open("w", encoding="ascii", newline="\n") as out:
    out.write('#include "sdl3_probe.h"\n')
    for name, symbol in (("SDL3.dll", "sdl3_payload"), ("SDL3-LICENSE.txt", "sdl3_license_payload")):
        data = (directory / name).read_bytes()
        if not 0 < len(data) < 16 * 1024 * 1024:
            raise SystemExit("Invalid SDL3 payload size")
        out.write(f"const unsigned char {symbol}[] = {{\n")
        for offset in range(0, len(data), 24):
            out.write("    " + ", ".join(str(b) for b in data[offset:offset+24]) + ",\n")
        out.write(f"}};\nconst std::size_t {symbol}_size = sizeof({symbol});\n")
