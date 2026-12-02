# US CD1 Wise installer — 2026-12-02

Supplied Setup(5).exe matches CD1 inventory size 39,239,685 bytes (not 39,396,685 as previously transcribed). SHA-256 b1192495b874acb8f26c28974540d2f2b6ed1a7f19f5c9d2bf54f4e011b45f11. PE32 Wise installation stub, overlay at 0x3a00. No execution. Script raw DEFLATE at 20091 through 117087 (including CRC trailer), expands to 1,150,466 bytes, CRC32 bfa736d4. Script records preceding %MAINDIR% destinations contain relative start/end offsets at -40/-36, uncompressed size at -28, CRC32 at -4. Add base 206536 to offsets. Script repeats records with zero CRC; use CRC-bearing records. A small nonstandard framed block before the level stream means blindly iterating raw streams as for patch 1.3 fails; use script boundaries instead.

Validated 17 distinct embedded destination records with exact raw DEFLATE end, four-byte CRC32 trailer, script size and script CRC. Eleven are the missing data/levels files; others Uninstall/Unwise.ini (5984 bytes), Extra/anet.inf (293), Extra/Getinfo.dll (23552), Extra/register.exe (131072), Extra/sysinfo.exe (84480), Extra/sysinv.dll (38912). This is not a full retail-install audit; script also includes external disc copies, conditional language-specific paths and other destinations. Do not execute or deploy ancillary registration/uninstaller tools by default.

All eleven level files were decoded in memory and hashed. Every original size and CRC matches the SECOND header pair in the official patch's corresponding delta stream; the FIRST pair is the expected updated size and CRC. Direction confirmed for these eleven input packages; updated output not yet reconstructed. No proprietary payload written to repository.

| Relative level filename | Absolute stream start | End (exclusive incl CRC) | Original bytes | Original CRC32 | Original SHA-256 | Expected patched bytes | Expected patched CRC32 |
|---|---:|---:|---:|---|---|---:|---|
| ACME_E.pkg | 5683752 | 14617826 | 17199442 | 55b469d0 | f1216785563f775f2310a36a4df0b5eb6a9cb1b5b79cca421407c609b4ecfec2 | 17200684 | 1f59f91f |
| BRIDGE_A.pkg | 14617826 | 16036240 | 3447338 | be4a36af | 84a172c48dd421d9b86af99e787907ae38bfe347d83cd780850195b1ac594d14 | 3448581 | 901e1f1a |
| BRIDGE_C.pkg | 16036240 | 16581965 | 1634196 | c7ab7499 | a5226f55d8ec22d98c030519140f79b684d705c8a87dd289e2541418f0b438bb | 1635439 | af8c59ad |
| BRIDGE_Z.pkg | 16581965 | 17886936 | 2607670 | 269ed6a3 | bdf41f16d06abf36c104963b28b823582f6ad1cde12d40e2c1efbf3462e66dd6 | 2608916 | 4329931c |
| CATH_A.pkg | 17886936 | 22733400 | 9363000 | d5841af5 | 79143c642bd3128ba9bd4e8aa3656db15110b8936bbf586c2d0a2d0b8816e195 | 9364243 | 3e2d3c16 |
| CATH_B.pkg | 22733400 | 24889385 | 4463553 | e47c818f | 65de7735f543d61d94c3eade60755b4f4bb92284f3824543257ccfc7840daf10 | 4464796 | 684a67fb |
| CATH_C.pkg | 24889385 | 26585914 | 3223913 | 3953dfae | 4ae3ad993137085782b2507c6ed1783d50e2feb5ca75d849c6efbfe3f048080f | 3225160 | e6390867 |
| CITY_B.pkg | 26585914 | 30535568 | 7811158 | 0738114d | 9f16546bc2644b78e92b6ade5ec74151a9d4d86dbd13332ecea82115206fc4b7 | 7812405 | 990595b7 |
| CITY_D.pkg | 30535568 | 36729179 | 11432736 | 7f868787 | 7f0f950df1ec9d6ac154fb31fb0a36e440616567eca1ffa3b5216241712e616c | 11433979 | 20f54866 |
| CITY_E.pkg | 36729179 | 39055994 | 4785078 | 110375f2 | ff593095f9444fd12680a23f94d2696212bc5d8b5227f99ff8a27fd2e9b9b1db | 4786320 | b7b49874 |
| CITY_Q.pkg | 39055994 | 39200714 | 615953 | 39d4c5c3 | 636146f7fceda618ff6e913c0e8bee2ff962509ba939ca283e0a98c7f5404cea | 617196 | b122edc8 |

Total missing level data 66,584,037 bytes. Current Wine verification of profile A (3143 hashed files, 1 mutable presence, zero errors, 2026-12-02 18:24:20 UTC) proves consistency with old receipt, not complete retail installation. Next: implement bounded, hash-locked extraction from CD1 Setup.exe into staging, integrate into receipt and compare conditional external-copy semantics; do not silently repair existing receipts. Then verify all 52 original patch package CRCs and reconstruct delta output with validation. First-level failure cause remains unproven.

## Installer integration

Production extraction now requires the exact CD1 root Setup.exe SHA-256, decodes only the eleven verified streams via statically linked zlib, and validates stream boundaries, CRC32, SHA-256 and read-back before publication. New candidate baseline: 3155 files, 1267080559 bytes, 3154 hashed plus mutable game.ini. Old receipts remain inspectable but are not accepted as the new launch reference. Use a fresh directory; no automatic migration or deletion. Research fixture extraction unchanged. Ancillary setup utilities omitted. No update application yet; the full official install audit and actual gameplay validation remain pending.
