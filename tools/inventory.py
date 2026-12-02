#!/usr/bin/env python3
"""Read-only inventory of user-supplied game data. Standard library only."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys


def pe_metadata(path):
    with path.open('rb') as f:
        h = f.read(64)
        if len(h) != 64 or h[:2] != b'MZ':
            return None
        offset = struct.unpack_from('<I', h, 60)[0]
        if offset > path.stat().st_size - 24:
            return None
        f.seek(offset)
        header = f.read(24)
        if header[:4] != b'PE\0\0':
            return None
        machine, sections, stamp, _, _, optsize, flags = struct.unpack('<HHIIIHH', header[4:])
        optional = f.read(optsize)
        result = {'machine': f'0x{machine:04x}', 'sections': sections,
                  'coff_timestamp': stamp, 'characteristics': f'0x{flags:04x}'}
        if len(optional) >= 20:
            result['optional_magic'] = f'0x{struct.unpack_from("<H", optional)[0]:04x}'
            result['entry_rva'] = f'0x{struct.unpack_from("<I", optional, 16)[0]:08x}'
        return result


def inventory_file(path, name):
    before = path.stat()
    digest = hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b''):
            digest.update(chunk)
    record = {'path': name, 'size': before.st_size, 'sha256': digest.hexdigest()}
    if path.suffix.lower() in ('.exe', '.dll'):
        record['pe'] = pe_metadata(path)
    after = path.stat()
    if (before.st_size, before.st_mtime_ns) != (after.st_size, after.st_mtime_ns):
        raise OSError('File changed during scan')
    return record


def scan(root, label, excluded):
    result = {'source': label, 'kind': 'directory' if root.is_dir() else 'file', 'files': [], 'errors': []}
    paths = sorted(root.rglob('*'), key=lambda p: p.relative_to(root).as_posix()) if root.is_dir() else [root]
    for path in paths:
        name = path.relative_to(root).as_posix() if root.is_dir() else path.name
        try:
            if path.is_symlink() or not path.is_file() or path.resolve() == excluded:
                continue
            result['files'].append(inventory_file(path, name))
        except OSError as e:
            result['errors'].append({'path': name, 'error_type': type(e).__name__})
    return result


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('sources', nargs='+', type=Path)
    p.add_argument('-o', '--output', type=Path, default=Path('SpiderMan2k2Fix_inventory.json'))
    args = p.parse_args()
    if args.output.exists() or args.output.is_symlink():
        p.error('Output already exists; choose a new filename.')
    for root in args.sources:
        if root.is_symlink() or not (root.is_file() or root.is_dir()):
            p.error(f'Not a regular file or directory: {root}')
    report = {'schema': 1, 'sources': [scan(root, f'source_{i}', args.output.resolve()) for i, root in enumerate(args.sources, 1)]}
    with args.output.open('x', encoding='utf-8') as f:
        json.dump(report, f, indent=2, ensure_ascii=False)
        f.write('\n')
    count = sum(len(x['files']) for x in report['sources'])
    errors = sum(len(x['errors']) for x in report['sources'])
    print(f'{count} files inventoried; {errors} errors. Report: {args.output}')
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
