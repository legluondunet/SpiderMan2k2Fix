# Native disc diagnostic

The first C++17 component is a read-only diagnostic, not yet the installer or launcher. No external virtual drive, Python runtime or proprietary files are needed by the executable.

```powershell
.\SpiderMan2k2Fix.exe --inspect-disc "D:\Images\STM_Disk2.cue"
```

It prints sector_size, data_start, data_sectors, audio_tracks, filesystem, volume_blocks, root_extent and root_bytes. For an original CUE with separate MODE1/2352 and AUDIO BIN files, the expected structural result is sector_size=2352 and audio_tracks=1, subject to validation with the actual image. Use the original CUE rather than the data-only mounting workaround; both BINs must be available. The tool does not read or extract the audio contents.

Supported: ISO 2048-byte sectors, quoted sibling binary FILE entries, sequential TRACK numbers, MODE1/2048 and MODE1/2352 data, AUDIO metadata, INDEX 00/01 track boundaries, ISO9660 and detection of Joliet supplementary volume descriptors. Mixed physical sector sizes inside one BIN, multiple data tracks, MODE2, alternate encodings and arbitrary CUE layouts are not supported. PREGAP/POSTGAP metadata does not change file offsets in this reader. Raw sector sync/mode headers are checked for sectors actually read, not all sectors or EDC/ECC. This diagnostic is not an image-integrity verifier.

Next: bounded directory enumeration preserving names (including Joliet), identify Setup/Data, compare both disc trees against the supplied inventories, verify duplicate file content and authenticated executable hash, stage extraction transactionally, and establish native startup requirements. Do not patch or launch the original game until those checks are implemented.

CI: one Windows x86 Release executable; synthetic fixture tests; one-day artifact retention. Runtime compatibility with actual discs is not yet demonstrated.
