"""Synthetic package fixture: no downloads or game files needed."""
import hashlib
import importlib.util
import io
import pathlib
import struct
import tempfile
import zipfile

root = pathlib.Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("package_sdl3", root / "tools/package_sdl3_x86.py")
package = importlib.util.module_from_spec(spec)
spec.loader.exec_module(package)

# Check the actual packaging path with a minimal synthetic PE32 image.
dll = bytearray(512)
dll[:2] = b"MZ"
struct.pack_into("<I", dll, 0x3c, 0x40)
dll[0x40:0x44] = b"PE\0\0"
struct.pack_into("<H", dll, 0x44, 0x14c)
struct.pack_into("<H", dll, 0x58, 0x10b)
buffer = io.BytesIO()
with zipfile.ZipFile(buffer, "w") as archive:
    archive.writestr("SDL3.dll", dll)
data = buffer.getvalue()
package.ASSET_SIZE = len(data)
package.SHA256 = hashlib.sha256(data).hexdigest()
extract = package.extract_verified_runtime
# The production function binds its pinned digest at definition time.
package.extract_verified_runtime = lambda archive: extract(archive, package.SHA256)

with tempfile.TemporaryDirectory() as directory:
    path = pathlib.Path(directory)
    upstream = package.LICENSE.read_bytes()
    additional = package.ADDITIONAL_NOTICES.read_bytes()
    assert b"HIDAPI" in additional and b"YUV2RGB" in additional
    package.package(path / "ok", data)
    assert (path / "ok/SDL3.dll").read_bytes() == dll
    assert (path / "ok/SDL3-LICENSE.txt").read_bytes() == upstream + b"\n" + additional

    for notice in (path / "missing", path / "empty"):
        if notice.name == "empty":
            notice.touch()
        package.ADDITIONAL_NOTICES = notice
        dest = path / ("reject-" + notice.name)
        try:
            package.package(dest, data)
        except (OSError, ValueError):
            assert not (dest / "SDL3.dll").exists()
        else:
            raise AssertionError("SDL3 packaging accepted missing or empty notices")

print("SDL3 redistribution notice checks passed")
