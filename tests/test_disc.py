"""Synthetic fixtures only: no game files needed."""
import pathlib
import struct
import subprocess
import sys
import tempfile

exe = pathlib.Path(sys.argv[1]).resolve()

def dual(n, width):
    return n.to_bytes(width, 'little') + n.to_bytes(width, 'big')

def iso(joliet=False):
    data = bytearray(32 * 2048)
    def descriptor(n, typ):
        pos = n * 2048
        data[pos:pos+7] = bytes([typ]) + b'CD001\x01'
        data[pos+80:pos+88] = dual(32, 4)
        data[pos+128:pos+132] = dual(2048, 2)
        root = pos + 156
        data[root] = 34
        data[root+2:root+10] = dual(24, 4)
        data[root+10:root+18] = dual(2048, 4)
        data[root+25] = 2
        data[root+28:root+32] = dual(1, 2)
        data[root+32] = 1
        return pos
    descriptor(16, 1)
    if joliet:
        p = descriptor(17, 2)
        data[p+88:p+91] = b'%/E'
    descriptor(18 if joliet else 17, 255)
    return bytes(data)

def raw(data):
    header = b'\x00' + b'\xff'*10 + b'\x00\x00\x02\x00\x01'
    return b''.join(header + data[i:i+2048] + bytes(288)
                    for i in range(0, len(data), 2048))

def check(path, success=True, **expected):
    p = subprocess.run([str(exe), '--inspect-disc', str(path)],
                       capture_output=True, text=True, timeout=10)
    assert (p.returncode == 0) == success, (path, p.returncode, p.stdout, p.stderr)
    fields = dict(line.split('=', 1) for line in p.stdout.splitlines() if '=' in line)
    for k, v in expected.items():
        assert fields.get(k) == str(v), (path, k, v, fields)

with tempfile.TemporaryDirectory(prefix='disc test ') as folder:
    root = pathlib.Path(folder)
    (root/'test.iso').write_bytes(iso())
    check(root/'test.iso', sector_size=2048, data_start=0, data_sectors=32,
          audio_tracks=0, filesystem='ISO9660', volume_blocks=32)
    (root/'joliet.iso').write_bytes(iso(True))
    check(root/'joliet.iso', filesystem='Joliet')
    (root/'disc (Track 1).bin').write_bytes(raw(iso()))
    (root/'disc (Track 2).bin').write_bytes(bytes(2352*151))
    cue = root/'disc.cue'
    cue.write_text('CATALOG 0000000000000\nFILE "disc (Track 1).bin" BINARY\n'
                   ' TRACK 01 MODE1/2352\n  INDEX 01 00:00:00\n'
                   'FILE "disc (Track 2).bin" BINARY\n TRACK 02 AUDIO\n'
                   '  INDEX 00 00:00:00\n  INDEX 01 00:02:00\n', encoding='utf-8')
    check(cue, sector_size=2352, data_start=0, data_sectors=32, audio_tracks=1)
    (root/'shared.bin').write_bytes(raw(iso()) + bytes(2352*151))
    (root/'shared.cue').write_text('FILE "shared.bin" BINARY\n TRACK 01 MODE1/2352\n'
                                  '  INDEX 01 00:00:00\n TRACK 02 AUDIO\n'
                                  '  INDEX 00 00:00:32\n  INDEX 01 00:02:32\n')
    check(root/'shared.cue', data_sectors=32, audio_tracks=1)
    (root/'offset.bin').write_bytes(bytes(2352*3) + raw(iso()))
    (root/'offset.cue').write_text('FILE "offset.bin" BINARY\n TRACK 01 MODE1/2352\n'
                                  '  INDEX 01 00:00:03\n')
    check(root/'offset.cue', data_start=3, data_sectors=32)
    (root/'cooked.bin').write_bytes(iso())
    (root/'cooked.cue').write_text('FILE "cooked.bin" BINARY\n TRACK 01 MODE1/2048\n'
                                  '  INDEX 01 00:00:00\n')
    check(root/'cooked.cue', sector_size=2048)
    (root/'short.iso').write_bytes(iso()[:-1])
    check(root/'short.iso', False)
    bad = bytearray(iso())
    bad[16*2048+80:16*2048+88] = dual(33, 4)
    (root/'outside.iso').write_bytes(bad)
    check(root/'outside.iso', False)
    (root/'missing.cue').write_text('FILE "missing.bin" BINARY\n TRACK 01 MODE1/2352\n'
                                   '  INDEX 01 00:00:00\n')
    check(root/'missing.cue', False)
    (root/'invalid.cue').write_text('FILE "shared.bin" BINARY\n TRACK 01 MODE1/2352\n'
                                   '  INDEX 01 00:00:75\n')
    check(root/'invalid.cue', False)
    (root/'disc (Track 2).bin').write_bytes(b'x')
    check(cue, False)
print('11 synthetic disc diagnostics passed')
