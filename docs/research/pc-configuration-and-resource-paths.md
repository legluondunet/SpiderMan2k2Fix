# PC configuration and resource paths (2026-12-02)

## Source observations

Maintainer supplied game.ini (355 bytes), sm_paths.txt (1919 bytes), Launch.ini (382 bytes) and autorun(2).inf (151 bytes). Sizes match CD1 inventory; both CDs list a 382-byte Launch.ini, but identical contents have not been independently established. CD2 autorun.inf is listed as 73 bytes and has not been supplied. No original file contents are redistributed here.

- game.ini has Flags and JOYSTICK sections. Observed defaults: 640x480, 32-bit framebuffer, texture depth 16bpp disabled, texture max size 0, dynamic lighting off, shadow detail 0, detail level 1, environment mapping off, mouse sensitivity 1, controller type 0. Joystick section includes 11 action-to-button assignments (jump, attacks, crouch, start, swing, zip, modifier, camera lock, target camera). Numeric ranges, semantics, best quality levels and persistence remain to establish.
- Static ASCII strings in the previously identified PC executable corroborate GAME.INI, GAME_RESOLUTION, GAME_DEPTH, TEXTURE_MAX_SIZE, TEXTURE_DEPTH_16BPP, DYNAMIC_LIGHTING_ON, SHADOW_DETAIL, DETAIL_LEVEL, ENVMAP_ON, CONTROLLER_TYPE and LANGUAGE. Imports include GetPrivateProfileIntA, GetPrivateProfileStringA and WritePrivateProfileStringA. These do not alone establish code paths or valid values.
- sm_paths.txt contains explicit platform-specific mesh extension groups (.ps2mesh, .gcmesh, .xbmesh, .txtmesh), and texture extension groups (.tm2, .tga, .gct, .dds), with common directory patterns. The PC executable contains ASCII .xbmesh, .ps2mesh and .txtmesh strings, but the availability of corresponding loaders is unproven. The disc inventory lists 42 .pkg files and no loose platform meshes, so inspect package contents before drawing compatibility conclusions.
- Launch.ini configures DemoShield (Setup/rsrc/demo32.exe, Spiderman.dbd). The supplied autorun launches Setup/rsrc/Autorun.exe and offers DirectX installation. Neither file describes the original installation registry writes.
- Native executable imports GetDriveTypeA, SetCurrentDirectoryA, GetCurrentDirectoryA, RegOpenKeyA, RegOpenKeyExA, RegQueryValueExA and RegSetValueExA. Need identify actual registry keys and startup dependencies, rather than assume a file-only install works.

## Next validation

1. Test the original installed game on Windows 11 with original disc mounted and no community fix. Capture exact errors if any; compare actual installed tree and game.ini with disc inventory.
2. Establish original configuration ranges using the original menu and native code; do not force guessed shadow/detail values.
3. Test a separate clean merged Setup/Data tree with the second original disc mounted, leaving existing installations untouched. Check path resolution and startup without a wrapper.
4. Identify package structure and platform loaders before Xbox restoration; use privately supplied samples only.

No runtime patch or validated installer yet.
