# STM_Disk1 discovery failure

Maintainer reported --install-only rejecting STM_Disk1.cue before extraction. The supplied CUE contains a single MODE1/2352 track with INDEX 01 00:00:00 and REM LEAD-OUT 68:43:70. That syntax is accepted by the current parser on synthetic data. Original BIN is not available in this environment, so the precise underlying failure is unknown. Previous automatic discovery discarded the exception reason and stopped on the first failure.

This change retains fail-closed installation, reports each unreadable image with its actual error, adds CUE file/line and raw sector/volume/extent context, handles trailing CR explicitly, and preserves raw track details in inspection reports before reading the ISO volume. No filesystem validation is relaxed. Test exact supplied CUE syntax with synthetic data; also test missing BIN, partial sector, invalid sync, oversized volume, and installer log reporting of multiple failures.

Fast diagnostic with the previous or new build: `SpiderMan2k2Fix.exe --inspect-disc STM_Disk1.cue` (only reads volume descriptors; if successful, use `--list-disc STM_Disk1.cue` to exercise the directory catalog). New installer log gives the reason directly. Do not edit the source images to accommodate the parser before diagnosis.
