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

## Verified supplied archive

The maintainer supplied stm_patch_v1.3.zip containing exactly one member, stm_patch_v1.3.exe. The executable is 3,115,657 bytes; MD5 and SHA-1 match the archived metadata above. SHA-256: 888f32a79ac8e633ef154412fc230bdc5229a9e622225756cb4037ce951c9081. The installer is Wise, PE32 x86, four sections, overlay starts at byte 14848. Read-only inspection using Python zipfile, struct and zlib; no execution. Starting at byte 15022, 73 consecutive raw DEFLATE streams each followed by their matching little-endian CRC32 consume the entire remaining file, ending at byte 3115657. Total inflated bytes 9344676. Stream index 1 (zero based) at offset 20083 inflates to a 12913-byte installation script. The script references 52 distinct game data .pkg paths, including COMMON.pkg, bonus, heroes and level packages (including ORIGIN_A/B/C/Z); both full-file and delta-like payloads are present, but exact package mappings and delta format remain to be verified. The script references the Activision installation registry key and explicitly warns that prior saves are incompatible. It also names SpiderMan.exe, Extra/anet.inf and Docs files. No registry actions or backup steps have been executed.

A full PE32 executable is embedded as stream 66, offset 894674, compressed length 1932814, inflated length 5652480, SHA-256 3d465f68d1595278ec7d7026a8194aafbc517a830ec4d7110bd1a70dc60c8572, seven sections, entry RVA 0x0046f318, COFF timestamp 1054248316. The script names SpiderMan.exe in the corresponding file operation; this is the candidate 1.3 executable, not yet validated in a complete patched installation. Replacing the executable alone is insufficient because the update also changes game packages. Need fully decode script file operations, identify exact old/new package requirements and validate all resulting bytes before any integration. Do not redistribute proprietary payloads. The preceding download-failure notes describe the earlier state, now superseded by this supplied archive.

## Regional correction portability strategy

Maintainer proposes either adapting official patch 1.3 for all editions or independently porting its corrections. Adopt a hybrid research strategy: validate official update on the intended US input; validate EN independently, since executable identity alone does not establish resource compatibility. For FR, FR2 and other editions, prefer an edition-specific implementation of confirmed fixes if the official update is incompatible. The US updater is a behavioral reference, not a universal executable or resource replacement. Do not assume language support from strings alone. Establish exact original and updated file hashes and map individual changes to the documented release notes. Separate engine logic, configuration, scripts, level packages and localized resources. Compare functions semantically across builds rather than reuse absolute addresses. Verify each correction against a reproducible bug and a regional regression test. Keep original language, dialogue and assets; never commit original binaries, proprietary payloads or localized resources. Preserve distinct receipts for each supported edition. No change to disc checks or endpoint protection is part of this migration.

Initial priorities: establish first-level gameplay on patched US; identify the full set of changed files and patch operation input requirements; derive a per-fix ledger (symptom, evidence, component, original/patched comparison, regional applicability, test result). Only then choose a direct official update or independent correction per edition. No compatibility or completed port is claimed yet.

## Exact updater destination mapping and localization decision gate

Read-only reinspection of the supplied ZIP confirmed the exact SHA-256 above. The 111 path occurrences in the installer script are 52 paired differential destinations plus seven single full-file destinations. The two 32-bit stream boundary offsets located 40 and 36 bytes before each first path, plus base 127738, match the verified decompression stream boundaries for all 59 distinct destinations. Differential payloads are streams 14–65; full files are SpiderMan.exe (66), Extra/anet.inf (67), Docs/License.rtf (6), Docs/License.txt (68), Docs/MSR.rtf (7), Docs/Readme.rtf (69), Docs/Support.rtf (70). Counts: 24 level packages, 17 bonus packages, 10 hero packages, COMMON.pkg, seven full files. The manifest tool tools/inspect_patch13.py generates paths, stream indexes, lengths, SHA-256, and both CRC32/size header pairs without writing any proprietary payload. First/second direction must be confirmed by actual package CRC and an authorized before/after update; no delta application implemented.

Compare with maintainer-supplied CD1-inventory.csv and CD2-inventory.csv (profile A executable, regional identity not independently established), and the French ISO CD inspection log. All 41 present profile-A destination packages match the second header size (13 match both sizes, 28 match only the second); in the French inventory 11 match both, 30 match neither. Both inventories lack 11 destination paths in Setup/Data/data/levels: ACME_E.pkg, BRIDGE_A.pkg, BRIDGE_C.pkg, BRIDGE_Z.pkg, CATH_A.pkg, CATH_B.pkg, CATH_C.pkg, CITY_B.pkg, CITY_D.pkg, CITY_E.pkg, CITY_Q.pkg. These absences do not establish that the retail installer or complete installed game lacks them; investigate installer data archives and source disc layout before asserting an edition is incomplete. No actual package bytes inspected, no CRC or output verified. Do not equate exact size with compatibility. This finding also raises an independent question about completeness of the current portable extraction and the first-level failure, without proving causation.

Decision gate: prefer a single US 1.3 engine if verified localized resources can be imported without losing dialogue, text or corrected level logic. Compare local resource inventories by filename/hash and format, isolate text, voices, movies, loading tips, embedded package localization and engine language selection. Never overwrite patched packages wholesale with regional originals merely to restore language. If resource formats or language-specific engine logic prevent a faithful localization import, independently port confirmed fixes to those editions. First prove a full original US installation and official update, then compare before/after file inventories (added, removed, changed and unchanged), package CRCs and semantic differences. No supported localization or completed patch claimed.

## Reference engine and localization feasibility gate

Maintainer decision: US 1.3 is the canonical behavioral reference. Before choosing regional architecture, establish an exhaustive before/after US installation manifest: relative path, original and updated SHA-256 and size, added/removed/modified/unchanged status, update operation and component (engine, gameplay/script package, localized text, speech, video, documentation/configuration). Record installer-generated configuration/registry changes separately from file changes. Validate official updater output in an authorized isolated environment against the original US input, and keep mutable saves/configuration separate. Static archive extraction is not equivalent to this complete manifest.

Evaluate a single verified US 1.3 engine plus optional resources imported from user-owned regional discs as the preferred simplification candidate. Determine actual text, speech, video, fonts and language selection dependencies; check package formats, internal resource IDs, references, encoding and overlap with patched gameplay packages. Never copy a regional package over a corrected US package merely because its filename matches. Localized text/dialogue import must preserve 1.3 gameplay corrections and pass first-level, menu, cinematic, audio and progression tests. No proprietary assets are distributed. If this fails or requires excessive engine changes, fall back to independent per-profile correction ports. Architecture choice remains provisional until evidence. Keep US 1.3 as the first supported target, EN/FR/FR2 support unconfirmed.

## CD1 Setup.exe breakthrough (2026-12-02)

All eleven missing level packages recovered and verified against original-size/CRC header pairs in the supplied official updater. See [US CD1 Wise installer](us-cd1-wise-installer.md) for exact offsets, hashes and expected updated CRCs. Prior missing-archive blocker resolved; actual portable installer integration and delta output validation remain pending.

## Actual US installation audit gate

Wine test of 3155-file candidate baseline succeeded on verification but first-level Game Over persists even without skipping the intro; video audio without picture reported only under Wine. Runtime graphics code was not loaded. Rechecked actual supplied setup and patch bytes: all eleven recovered original package sizes and CRCs match the second delta header pair. The delta codec remains unknown; Wise runtime libraries WISE0132.dll and WISE0232.DLL are embedded in streams 2 and 3. No evidence that this is standard xdelta or RTPatch. Do not execute extracted libraries directly or apply guessed transformations.

New read-only tool: python3 tools/audit_patch13.py stm_patch_v1.3.exe /path/to/untouched/game > original-audit.json. Accepts the original ZIP as well. Expected input: 53 verified targets (52 PKGs plus original executable), six unconstrained full-file baseline destinations. Once a separately patched installation exists, add --patched /path/to/patched/game to compare all files with SHA-256, CRC32 and sizes; all 59 patched targets must pass. Report also inventories unexpected changes. No files are modified, no registry is touched. CRC checks verify delta header compatibility, not authenticity of the entire original disc. Full exact patch application and actual output hashes remain unverified. Use official installer in a separate authorized Wine environment if needed to establish reference output, never alter the sole baseline. The report is data-only; do not upload proprietary content.

## Actual original US audit passed (2026-12-02)

Maintainer supplied original-audit.json from the Wine installation produced by 4b1bc4c. Patch SHA-256 matches the expected installer. Original audit summary: 53 ok (all 52 differential PKG input sizes and CRC32 values plus the original executable SHA-256), 0 missing, 0 mismatch, 6 unconstrained full-file destinations absent; failed_checks=0. Total audited PKG input bytes: 363391358. Inventory contains 3156 files, including managed fix.dll (87040 bytes) in addition to the 3155 original extraction entries; game.ini is mutable. All eleven embedded levels match their known SHA-256. This proves the patch input compatibility of the observed installation, not complete retail installation or gameplay correctness. The original installation contains five .lng files under data/locales, including French, German and Spanish; language behavior remains a separate question.

Next gate: run the verified official updater on a separate copy of the validated installation with an isolated Wine prefix. The script reads Software\\Activision\\Spiderman The Movie / InstallPath; set that installation path only in the isolated prefix if necessary, never change the normal user prefix or overwrite the baseline. The installer also writes Language=US and Version=1.3. Confirm the chosen installation destination and audit the result using tools/audit_patch13.py --patched. This will establish all 59 resulting file identities, including SHA-256 of differential outputs. The updater has not been executed in the research environment and no delta interpreter is implemented yet.

## Official US 1.3 output reference established (2026-12-02)

Maintainer supplied patched-audit.json (SHA-256 4091b696d0a5a244dbb65d8952455dd6006537631040ea93d7ab39d28e57bc77) from the separate updated installation. Original checks: 53/53; updated checks: 59/59; failed_checks=0. All 52 package outputs match the update's expected size and CRC32; seven full-file outputs match embedded SHA-256. Complete comparison: 53 modified, 6 added, 0 removed, 3103 unchanged, no unexpected file changes. Totals including the already deployed but inactive fix.dll and mutable game.ini: original 3156 files / 1267167962 bytes, patched 3162 files / 1267534331 bytes (+366369). The official update modifies all 52 packages and SpiderMan.exe and adds six Docs/Extra files. Reference metadata for all 59 outputs: [us-1.3-patched-files.tsv](us-1.3-patched-files.tsv), canonical LF TSV SHA-256 01804564d016b643a32fc0cb7e7eb3cbcf76a6cf8318a8e87bd93f07a6ebad2f. No game binaries or proprietary assets committed. This verifies the observed update result, not a fully playable baseline. Next gate: run the verified patched executable directly in its own working directory with CD2 available and native windowed mode (-w) as a diagnostic; do not use the unpatched-only launcher. Check first-level progression and movie rendering. Independent delta interpreter still pending; use official output SHA-256 as acceptance criteria.

## First playable US 1.3 baseline (2026-12-02)

Maintainer reports access to gameplay after the verified official update under Linux/Wine. Supplied screenshot shows a rendered windowed rooftop scene with player character and HUD. The prior immediate Game Over no longer prevents access in this test. No specific engine or package change has been isolated as the cause. Full progression, movie rendering, intro skipping and Windows 11 behavior of 1.3 remain unverified. Next: implement deterministic patch application using all 59 known output fingerprints; retain native windowed diagnostic launch and avoid speculative graphics changes until the updated baseline is integrated.
