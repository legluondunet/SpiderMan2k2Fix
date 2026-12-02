# CD inspection (no installation)

Put the original ISO/CUE images and all referenced BIN files beside SpiderMan2k2Fix.exe, then run:

```powershell
.\SpiderMan2k2Fix.exe --inspect-cd
```

Alternatively pass one or more image paths or directories: `--inspect-cd "D:\Images\USA" "D:\Images\FR"`. Directories are scanned one level only. All candidates are inspected, including unknown executable variants; no extraction, mounting, game launch or registry changes. Only ISO and CUE inputs are selected; BIN files are resolved via their CUE.

Send the generated `SpiderMan2k2Fix_inspect-cd.log` beside the executable. It contains a section per image: image name/size/SHA-256, primary ISO volume label, sector layout, CUE tracks and raw BIN hashes, candidate CD role, executable hash/profile, full file inventory and file SHA-256. No absolute input paths are intentionally included. It replaces the prior report on each invocation; use one run for all editions or rename each report. Review file and image names before sharing. Image and file hashing reads all listed data and can take time. Failed images or individual unreadable files are reported without losing other successful sections; return code 1 indicates partial or failed scan. No regional provenance or full disc authentication is inferred from filenames, volume labels or executable hash. Original media is never written.
