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
