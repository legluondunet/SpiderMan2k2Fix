# SpiderMan2k2Fix

Modern compatibility, enhanced graphics and optional restoration of Xbox-exclusive content for Spider-Man (2002), original Windows release.

**Status: research only.** No runtime patch, installer, supported hashes or playable release yet. This repository contains no original game assets or executables.

## First investigation

Run the read-only inventory tool using Python 3.9+ on clean, unmodified game files or original disc images:

```sh
python3 tools/inventory.py /path/to/clean-install /path/to/disc1.iso /path/to/disc2.iso -o SpiderMan2k2Fix_inventory.json
```

On Windows, use `py -3` in place of `python3`. An optional extracted Xbox disc or its image can be inventoried in a separate run. The report contains relative filenames, sizes, SHA-256 hashes and basic PE metadata for executables and DLLs. It does not include game file contents or absolute input paths. Review filenames before sharing.

## Intended architecture

One Windows x86 launcher/installer, compatible with Wine/Proton. Game files in `game/`, alongside root-level `state/` and `docs/`. No intermediate wrapper or support directory is created. All required runtime DLLs, including the planned `fix.dll` and `SDL3.dll`, belong directly beside `game/SpiderMan.exe`. A single INI and non-cumulative logs beside the launcher. Default runtime logging disabled. Runtime hooks and version validation must be established against authenticated original binaries before implementation.

See [roadmap](docs/ROADMAP.md).
