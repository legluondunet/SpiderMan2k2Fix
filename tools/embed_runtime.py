"""Embed the locally built runtime; no game assets are bundled."""
import pathlib
import sys

source, output = map(pathlib.Path, sys.argv[1:])
data = source.read_bytes()
if not data.startswith(b'MZ') or not 0 < len(data) < 16 * 1024 * 1024:
    raise SystemExit("Invalid runtime DLL payload")
lines = ['#include "runtime_payload.h"', 'const unsigned char runtime_payload[] = {']
for offset in range(0, len(data), 24):
    lines.append('    ' + ','.join(str(b) for b in data[offset:offset+24]) + ',')
lines.extend(['};', 'const std::size_t runtime_payload_size = sizeof(runtime_payload);', ''])
output.write_text('\n'.join(lines), encoding='ascii')
