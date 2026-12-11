# Development roadmap

**Target revision (2026-12-02): official PC patch 1.3 is the behavioral reference.** Apply the official update only to editions whose input and output compatibility is verified. For other editions, independently port confirmed engine and resource fixes to their original regional profiles, preserving localization. Do not require the US patched executable universally. The unpatched PC-20020410-A receipt is still an extraction baseline; verify the updated US baseline and first-level gameplay before resuming graphics work. See [official patch migration](research/official-patch-1.3.md).

1. Inventory original PC discs and clean installation. Identify editions, executable hashes, installer format, graphics/audio/input imports and official patch provenance. Establish an untouched baseline on Windows and Wine.
2. Implement deterministic installation and receipts for verified editions; reject unknown executables before applying version-dependent hooks. No bundled game files. Single Windows x86 release executable, one build artifact per test, short CI artifact retention.
3. Fix reproducible compatibility problems. Establish display and input behavior before modification. Borderless fullscreen, desktop resolution, DPI awareness, Alt+Tab, correct 3D aspect and 4:3 UI, SDL3 gamepad support and keyboard fallback.
4. Default requested FPS cap is 60, configurable through [Graphics] FPSLimit. Measure native frame timing and validate gameplay, scripts, cinematics and menus at 60 and lower caps. Do not equate render cap with simulation timing. Correct reproducible timing issues before declaring 60 FPS supported.
5. Investigate Xbox-exclusive Kraven missions using legally supplied Xbox and PC data. Compare resource formats, mission tables, scripts, localization, cutscenes, unlocks and progression. Confirm whether an existing converter works and its license before reuse. Optional import must leave the base PC edition usable; no proprietary resources in releases.
6. Compare original PC and Xbox visuals and controls. Restore only verified differences with measurable or visible benefit. Keep native Xbox recompilation as a separate reference, not a dependency.

## References

- https://www.pcgamingwiki.com/wiki/Spider-Man_(2002)
- https://github.com/xdivorex-gif/spiderman-2002-pc
- https://www.wsgf.org/dr/spider-man-movie
- https://www.mobygames.com/game/6217/spider-man/

## Acceptance policy

Reproduce bugs before changing behavior. Validate changes on authenticated binaries. Do not claim compatibility or imported content until tested. No release before a usable baseline exists.

Managed runtime DLL updates: identical DLLs remain untouched; changed DLLs supplied by SpiderMan2k2Fix are replaced without persistent backups. All runtime DLLs are located beside game/SpiderMan.exe. Preserve unrelated original game files. Test successful replacement, identical-file handling and failure behavior before enabling runtime updates.

## Graphics target

Always use a desktop-sized borderless window (planned). AspectRatio=auto uses desktop aspect; AspectRatio=4:3 centers a pillarboxed/letterboxed 4:3 scene. Preserve 4:3 HUD/menu geometry separately and avoid stretching 3D; camera projection and actual Direct3D device behavior remain to implement and validate. Existing INIs without Graphics settings use auto and 60 without being rewritten. FPSLimit valid range 1–240 is a provisional configuration bound, not a promise of supported rates. The current build computes and reports the requested geometry and timing only; no in-game graphics changes yet.

## Regional support decision gate

Prefer one verified US 1.3 engine with imported original regional localization, provided language and corrected gameplay can be preserved. Otherwise independently port fixes to regional engine profiles. Before selecting either approach, complete the US installation and updater manifest, compare actual before/after files, and investigate 11 level packages absent from the current Setup/Data inventories. No new rendering work until the patched baseline is playable.

## Regional architecture decision gate

US 1.3 is the canonical reference. Produce the exhaustive original-to-patched US file manifest before implementing regional support. Evaluate a single US 1.3 engine importing resources from owned localized editions first; fall back to regional ports if localization would overwrite gameplay corrections or is incompatible. Do not promise regional support until tested. See the migration research for the manifest and localization acceptance criteria.

## Modern menus and controls (maintainer request, 2026-12-03)

Native Windows HD test confirms 1920x1200 movie backbuffer, 920 stable borderless samples and 9 focus loss/return pairs. Screenshots demonstrate main menu circle stretched into an ellipse and small pause-menu labels. Targets:

- Main menus and HUD: preserve 4:3 proportions independently of desktop-sized 3D rendering; correct the camera projection separately, not by stretching the entire game. Increase pause-menu text readability; maintain original visual identity.
- Video Options: show actual active desktop resolution, read-only; enforce highest verified graphics quality and 32-bit color, make video settings read-only, remove or disable defaults/custom controls that would override policy. Do not equate reported INI resolution with measured backbuffer.
- Input: keyboard and SDL3 controller only; suppress gameplay/menu mouse actions without interfering with Windows focus or keyboard. Remove Mouse Setup from Control Options. Rename Controller Setup to Controller, replace remapping screen with an informational controller diagram reflecting fixed default actions; choose diagrams for Xbox and Sony-style layouts as in the other fixes. No in-game rebinding on the diagram; keyboard fallback retained.
- Keep changes version-locked. Verify the 2D and perspective draw paths and native menu action routes before patching, and validate on Windows and Wine. Establish a working controller mapping before removing native input options. Actual pause font scaling, read-only menu, mouse disable and controller integration are pending.

## Enhanced dynamic shadows (Xbox visual reference)

Track in [issue #8](https://github.com/legluondunet/SpiderMan2k2Fix/issues/8). Proposed `[Features] EnhancedShadows=1` enables the enhanced renderer once validated; `0` restores original PC shadow behavior. Do not ship an inactive configuration key. Aim for animated silhouettes of characters and eligible objects, responsive to relevant light sources and projected correctly onto supported receiving surfaces. Compare the PC maximum native shadow setting against the original Xbox release in matching scenes before choosing the implementation. Prefer an existing compatible engine path; otherwise investigate a separate Direct3D8-compatible solution. The original Xbox technique remains unverified. Test geometry, lighting, animation, occlusion, widescreen, device resets, level transitions and frame-time cost on Windows and Wine. Keep this independent of maximum native graphics quality and avoid changing simulation timing or redistributing proprietary assets.

### HD presentation follow-up

Maintainer screenshots from build 57 confirm F8 restores the proportions of the main menu circle and background while some animated logo/arrow elements remain offset. Gameplay HUD still requires coverage of all component draw paths. Keep the HUD and menus within the same centered 4:3 reference canvas on widescreen, with matching normalized positions and proportions; do not reposition individual elements to the physical widescreen edges. The 3D scene and aiming indicators require independent projection/ownership analysis. In auto mode fit decoded Bink video dimensions to the physical backbuffer without cropping or stretching; in classic mode preserve the 640x480 reference canvas. Do not remove encoded black bars by guessing. Retain the A/B toggle and collect additional runtime samples before promoting the partial UI fix.

Build 57 runtime journal (maintainer test): 324250 ms, 632/632 borderless observations, seven focus loss/return pairs, no display-mode/geometry changes. Five scaled Bink sizes succeeded, including 640x291. The journal includes 57 quad samples and 38 reported F8 toggle events; no timestamps in that version establish whether they were intentional. Observed UI-like quads with nonzero near depth and RHW approximately 582500–999167, but also a z=0, RHW=20 family with both on-screen and multi-million-pixel off-screen coordinates. One in-range member was remapped. Ownership remains unknown; preserve this family in the experimental path rather than treating every pretransformed quad as HUD. Add a focus-aware, stable-release F8 latch and timestamped toggle diagnostics. Test both the observed protected family and normal candidate geometry, including focus changes. HUD coverage and animated menu alignment still pending.


## SDL3 input integration sequence (2026-12-07)

Build 97 passed Windows x86 CI (run 47895999751). Its pause and startup typography remain pending visual acceptance. Keep the existing runtime binary unchanged until that test.

Use the current SpiderMan2k1Fix activity-based ownership policy as a design reference, not its engine-specific hooks or action bindings. SpiderMan2k2Fix currently builds a single x86 launcher with embedded fix.dll; the DLL is deployed beside the game executable. Preserve this delivery model when adding SDL3; use a pinned x86 SDL3 dependency and embed/deploy its DLL beside fix.dll, with its license. No new user-installed dependencies. SDL initialization and teardown must occur outside DllMain.

Implementation gates:
1. Identify native PC input actions and polling/acquisition lifetime in the verified US 1.3 engine and original documentation. Establish a keyboard baseline, including menu confirm/cancel, pause and gameplay. Do not copy 2001 action mappings into the 2002 game.
2. Add isolated SDL3 device enumeration and normalized samples, with diagnostic logging controlled by existing log policy. Test Xbox, Sony and generic mapped gamepads on Windows and Wine.
3. Establish one active controller, with automatic selection for a single connected mapped device, deliberate activity rather than drift or an obligatory Start press for ownership changes, and neutral/release gating on focus loss or disconnect. Keep keyboard fallback; never merge analog axes or duplicate native and SDL input.
4. Connect verified actions in the correct menu/gameplay/cinematic contexts. On device removal release owned actions and preserve the game session. Track unplug regression in issue #6; its native cause is still unknown.
5. Only once gameplay and menu navigation work reliably, suppress native mouse/controller paths where redundant and replace legacy setup menus with Xbox/Sony informational diagrams. Keep video and typographic work separate.

No SDL3 library, native input hook, or controller mapping has been added in this documentation commit. No additional build is necessary for the build 97 acceptance test.

## Current implementation priorities (updated 2026-12-09)

This section supersedes earlier pending-status statements, not the original technical goals.

1. Preserve the accepted graphics baseline. Compass correction targets the actual shell model, with positive native Windows 1920x1200 visual evidence and active narrowing confirmed on Wine 1920x1080. Do not force a circular shape or change unrelated widgets. Keep the accepted Exit, pause confirmation, combat controls and frontend corrections. F9 capture framing was verified on native Windows; Wine F9 and remaining visual/aspect checks remain open.
2. Loading transition timings are implemented on main and visually accepted by the maintainer in build 120. Five of five Wine transitions reached the selected target (5000 ms tips, 2500 ms illustrated/Please Wait). Independent `[Features]` keys LoadingTipsDuration and LoadingWaitDuration, range 0..30000 ms, zero disables the corresponding extra hold. Preserve this baseline. Native Windows, custom/zero runtime values, early confirmation and ordinary-launch promotion remain tracked in issue #9.
3. Next graphics task: Video Options. Show the actual active internal resolution rather than trusting game.ini or external window dimensions. Display the enforced 32-bit and maximum native quality settings, read-only; remove/disable Defaults and editable Custom Setup without breaking Back/Escape, navigation or the 16-bit warning path. Identify the two menu owners and all commit paths first, including exit from each submenu. Keep settings independent of the proposed EnhancedShadows feature. Existing launcher quality configuration is not proof of actual GPU settings. See the latest research entry.
4. Finish outstanding visual regression checks and promote the accepted combined graphics launch coherently; preserve classic reference, verified original executable and Log=0 policy. Do not enable all experiments merely to promote one accepted feature.
5. Resume SDL3 after graphics acceptance, following the existing controller integration plan. Enhanced shadows and Xbox mission import are separate future research, not a prerequisite for stabilizing the base presentation.

Build 120 is the current accepted transition baseline; CI 48388556807 passed all 22 tests. Keep one executable per test and one-day artifact retention.

### Accepted Video Options redesign (2026-12-10)

Maintainer approves one read-only information page, retaining the original visual identity and replacing Video Options plus Custom Setup. Seven aligned rows: actual Screen Resolution and Color Depth, Max Texture Size, Force 16-Bit Textures, Lighting Scope, Environment Maps, Shadows. No editable arrows, Defaults, or Custom Setup link. Back is the only selection, Escape returns to the previous menu. Keep the existing launcher INI aspect selection. Build 122 establishes that the native menu reports 1024x768 while D3D8 reports 1920x1080 X8R8G8B8. The initial implementation centralizes the unchanged quality policy and builds a separately tested page model; native rendering, ownership and mutation prevention remain pending. Do not describe the original menu as locked until integration has been tested.

### Video Options functional acceptance (2026-12-11)

Build 124 CI passed and maintainer confirmed that Video Options values, Defaults and Custom Setup cannot be changed and Escape returns under Wine. Preserve the eight accepted menu-lock edits. Next visual trial uses the original bound Chiselwide atlas and observed native menu ownership/geometry, replacing the body with the seven-row model and an ESC - BACK instruction. No clickable Back yet. The menu visual trial is restricted to the existing explicit video-lock test; normal and loading-test launches remain unchanged. Validate rendering, re-entry and absence of effects on other menus before promotion.
