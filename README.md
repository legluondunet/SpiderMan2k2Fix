# SpiderMan2k2Fix

Modern compatibility, enhanced graphics and optional restoration of Xbox-exclusive content for Spider-Man (2002), original Windows release.

**Status: development.** Portable data extraction and receipt verification validated on one PC edition; runtime patch and playable release pending. This repository contains no original game assets or executables.

## First investigation

Run the read-only inventory tool using Python 3.9+ on clean, unmodified game files or original disc images:

```sh
python3 tools/inventory.py /path/to/clean-install /path/to/disc1.iso /path/to/disc2.iso -o SpiderMan2k2Fix_inventory.json
```

On Windows, use `py -3` in place of `python3`. An optional extracted Xbox disc or its image can be inventoried in a separate run. The report contains relative filenames, sizes, SHA-256 hashes and basic PE metadata for executables and DLLs. It does not include game file contents or absolute input paths. Review filenames before sharing.

## Intended architecture

One Windows x86 launcher/installer, compatible with Wine/Proton. Game files in `game/`, alongside root-level `state/` and `docs/`. No intermediate wrapper or support directory is created. All required runtime DLLs, including the planned `fix.dll` and `SDL3.dll`, belong directly beside `game/SpiderMan.exe`. A single INI and non-cumulative logs beside the launcher. Default runtime logging disabled. Runtime hooks and version validation must be established against authenticated original binaries before implementation.

### Runtime DLL update policy

All DLLs distributed and managed by SpiderMan2k2Fix are installed directly in `game/`. When a managed DLL is already identical to the bundled version, leave it untouched. Otherwise replace it with the bundled version after staging and validation, without creating any persistent backup (`.bak`, `.old`, or versioned copies). If replacement fails, report the error and do not launch with a partial runtime update. This policy does not authorize replacing unrelated original game DLLs or user files.

### Read-only launch diagnostics

`--diagnose-launch` writes an installer diagnostic log, reports Windows/Wine and the count of optical volumes with the expected CD2 label, and validates the reference installation without launching the game or deploying a DLL. A matching label is informational, not authentication. Ordinary launch records the same environment information, elapsed game-process time and raw game exit code; the game's original media checks are unchanged. The in-game runtime and its log remain pending.

See [roadmap](docs/ROADMAP.md).
