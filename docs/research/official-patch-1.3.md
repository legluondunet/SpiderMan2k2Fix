# Official patch 1.3 migration

Maintainer decision, 2026-12-02: target the official PC patch 1.3 rather than the original disc executable for future runtime development. The reported first-level failure occurs in original fullscreen, native windowed and borderless experiments. The update may help, but its documented changes do not establish a fix for this exact failure.

Sources:
- https://community.pcgamingwiki.com/files/file/791-spider-man-the-movie-patch-13/ (official patch listing, community-uploaded; 2.96 MB)
- https://community.pcgamingwiki.com/files/file/791-spider-man-the-movie-patch-13/?do=download (maintainer-provided download link)
- https://www.ausgamers.com/files/download/72542/spiderman-the-movie-game-patch-v13 (independent archived listing with description and checksums)
- https://worthplaying.com/article/2003/7/15/news/11180-spider-man-the-movie-update-patch-available-now/ (announcement dated 2003-07-15)
- https://community.pcgamingwiki.com/files/file/4011-spider-man-the-movie-game-2002-fix/ (third-party compatibility fix also requires official 1.3; not a dependency of this project)

Archived AusGamers installer metadata, not verified against downloaded bytes:
- filename: stm_patch_v1.3.exe
- bytes: 3115657
- MD5: 2041a296ea5fa0bcdc9070afe7a6f5ab
- SHA-1: 55cdc6c3885d1f53a69ec7e820615776d8cec577

Documented changes include menu resolution-switch handling, ambient/movie audio, mouse controls and camera inversion, level scripting and collision fixes. Direct download from the supplied URL failed in the working environment. No patch bytes or patched executable obtained or executed, SHA-256 unknown, supported regions unknown, installer technology and delta/full-file structure unknown. Archived MD5/SHA-1 alone are not proof of authenticity.

Plan:
1. Obtain original official installer from maintainer or trusted archive. Inspect statically, calculate SHA-256, compare archived metadata, inspect readme, extraction structure and region constraints. Do not distribute proprietary update bytes.
2. On an authorized isolated environment, establish exact patch input requirements and compare full before/after inventories. Determine whether the installer supports the merged portable installation or expects registry/setup state. Avoid speculative registry writes.
3. Identify patched executable(s) by SHA-256, import map and section metadata. Establish version-specific graphics references from scratch.
4. Implement deterministic update stage after disc extraction, verify exact expected inputs and outputs, publish a versioned receipt for patched files. Preserve user configuration and saves; reject unsupported editions. Existing unpatched receipt remains valid for extraction research only. No patch auto-download or execution without verification.
5. Establish a playable original 1.3 baseline (first-level transition, skip/no skip) under authorized Windows/Wine. Then integrate borderless, 4:3/auto and configurable default 60 FPS.

## Supplied installer inspected (2026-12-02)

Maintainer supplied stm_patch_v1.3.zip (3103994 bytes, SHA-256 1bcf7baf5607035abd7ac721bf292c28ffc74ae0360e9ae248ebbe86c45cb1b3), containing stm_patch_v1.3.exe. The extracted installer matches all three archived size/MD5/SHA-1 values above. Installer SHA-256: 888f32a79ac8e633ef154412fc230bdc5229a9e622225756cb4037ce951c9081. PE32 x86 Wise Installation System stub, four sections, overlay at 0x3a00. No Authenticode certificate directory. The supplied bytes were not executed.

The header and raw DEFLATE streams were independently decoded with Python zlib. Starting at 0x3aae, 73 consecutive raw streams each followed by a matching little-endian CRC32 consume the entire installer through 0x2f8a89. Script stream at 0x4e73..0x5f71 expands to 12913 bytes; payload-relative offset base 0x1f2fa. Script destination records map 52 differential PKG streams and seven full-file destinations. The script's CRC matches each stream except two reused RTF records whose script CRC is zero; the stream CRCs still match. Delta data starts 01 91; decompression alone is not application of a delta. Record size on delta entries appears to be target size, not compressed or delta size. No implementation of the delta interpreter yet.

Complete replacement SpiderMan.exe: stream 0xda6d2..0x2b24e4 including CRC32 c1c0f39c; 5652480 bytes; SHA-256 3d465f68d1595278ec7d7026a8194aafbc517a830ec4d7110bd1a70dc60c8572; PE32, COFF timestamp 2003-05-29 22:45:16 UTC; entry RVA 0x0046f318, image base 0x00400000; imports Direct3DCreate8 and DirectInputCreateEx. This identifies the executable in the supplied official installer, not a fully installed 1.3 baseline. Other full files: Extra/anet.inf, Docs/License.rtf, Docs/License.txt, Docs/MSR.rtf, Docs/Readme.rtf, Docs/Support.rtf. Official setup script reads Software\\Activision\\Spiderman The Movie / InstallPath and writes Language=US and Version=1.3; registry hive details not yet established. It explicitly warns existing saves are incompatible. Never discard saves automatically. Regional applicability requires validation.

### Critical discovery: missing original level packages

Comparison with maintainer's earlier CD1-inventory.csv and CD2-inventory.csv (case-insensitive paths relative to Setup/Data) shows only 41 of the 52 delta-target PKGs are present in the merged data inventory. Eleven are absent:

- data/levels/ACME_E.pkg
- data/levels/BRIDGE_A.pkg
- data/levels/BRIDGE_C.pkg
- data/levels/BRIDGE_Z.pkg
- data/levels/CATH_A.pkg
- data/levels/CATH_B.pkg
- data/levels/CATH_C.pkg
- data/levels/CITY_B.pkg
- data/levels/CITY_D.pkg
- data/levels/CITY_E.pkg
- data/levels/CITY_Q.pkg

The earlier French ISO inspection log also lists 42 PKGs and does not list these eleven paths. This is strong evidence that copying Setup/Data alone is incomplete relative to the update's expected installation, not proof of the cause of the first-level bug. CD1 root Setup.exe (39396685 bytes per CSV) is a leading candidate for additional compressed resources. Its bytes have not yet been supplied or inspected. Request CD1 Setup.exe before implementing the final install; compare the setup's actual destinations and file contents, and rebuild the reference inventory if necessary. Do not copy delta streams over original PKGs or replace only SpiderMan.exe and label the result 1.3. No new release or runtime patch yet.

Reference for Wise format: https://old-file-viewer.bobpritchett.com/docs/wise-installers/ and https://manpages.opensuse.org/Tumbleweed/rewise/rewise.1.en.html. Analysis above derives from supplied bytes, not from claims in these sources.
