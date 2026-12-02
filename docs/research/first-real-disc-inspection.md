# First real inspection reports — 2026-12-02

Two ISO scans succeeded with zero file read errors. Their labels and exact image hashes are observed, not independent proof of pressing provenance.

| | Disc 1 | Disc 2 |
|---|---|---|
| Volume | STM_DISK1 | STM_DISK2 |
| ISO bytes | 642824192 | 689455104 |
| ISO SHA-256 | 394338c0dec68015bac2403dcffe1b25acd31b45d2181865df3121316d5eae64 | 88f494023925b4a471c9f9d32a27a1933118bace549275919fe68dae518959c5 |
| Total files | 3804 | 61 |
| Setup/Data files | 3655 | 38 |
| Setup/Data bytes | 548243360 | 669431522 |
| Executable | PC-20020508-B, SHA-256 5d0e4cca4d83c330dd3381eccd4f026acedcc88ef10e21c3fde7e62f2524b5cd | absent |

CD1 contains French audio resource paths and five locale filenames (including French and English). No top-level texture.dat. CD2 has 23 animatic BIKs, 14 movie BIKs and an icon. No Setup/Data overlap, so the proposed union is 3693 files / 1217674882 bytes. ISO images only expose data tracks; no conclusion about original audio tracks or physical disc provenance. Profile B is not enabled for install-only or runtime.

The first log failed for cd1.cue and cd2.cue: INDEX 1 was rejected by the parser, unlike INDEX 01. Both use sibling .img files as raw MODE1/2352 tracks; cd2 contains an AUDIO track with INDEX 1 at 73:10:52. Another supplied CUE pair uses STM_Disk1.bin and STM_Disk2.bin; the latter includes PREGAP 00:02:00, audio INDEX 01 73:45:26 and REM LEAD-OUT 75:57:23. No scan of that pair is present. Fix parser to accept zero-padded and unpadded INDEX 0/1; regression-test shared raw file and PREGAP syntax. File offsets remain based on stored indexes; PREGAP describes a generated gap, not bytes to skip.

Broaden structural candidate roles: CD1 requires exe, game.ini, binkw32.dll and COMMON.pkg; CD2 requires animatic and movies, not an exe. Reject hybrid/ambiguous roles. Retain the previous stricter reference A extraction gate (texture.dat and duplicated executable required); do not infer regional pairing or enable profile B from structural detection. User retained one of USA/EN after identical executable hashes; complete media equivalence was not established.
