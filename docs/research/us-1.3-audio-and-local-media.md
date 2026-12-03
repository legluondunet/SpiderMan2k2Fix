# US 1.3 audio and local media observations

## Evidence

Read-only local analysis of the official updater supplied by the maintainer. The raw DEFLATE executable stream at offset 894674 was decompressed again: 5652480 bytes, SHA-256 3d465f68d1595278ec7d7026a8194aafbc517a830ec4d7110bd1a70dc60c8572, matching the supported US 1.3 baseline. Preferred PE addresses below are specific to this build.

The maintainer's earlier patched inventory contains:
- movies/: 14 BIK files, 415504864 bytes.
- animatic/: 22 BIK files, 245282956 bytes.
- data/audio/: 2870 files, 231854864 bytes (2356 BIK and 514 WAV).
- data/audio/MUSIC/: 34 BIK files, 33869248 bytes, included in the preceding audio totals.
- data/audio/LEVELS/M0MENU/: local WAV menu effects including PAUSE2.WAV, UNPAUSE2.WAV, button_confirm.wav and button_scroll.wav.

This identifies local music resources but does not establish which individual track is active in the menu or whether every runtime resource lookup uses the local copies. The original executable contains the explicit CD2 prompt and imports GetDriveTypeA and mciSendCommandA. Those imports alone do not establish CDDA playback or the nature of the disc requirement. Preserve original media verification and existing access checks. No change to disc logic.

## Audio focus issue (#4)

Static import inspection: DSOUND.dll ordinal 1 at IAT 0x18a97f0, thunk 0x8364d8. At 0x81953c the audio initialization routine calls this thunk with null device GUID, output at 0x148522c and null outer object. At 0x81955a it calls IDirectSound vtable +0x18 with HWND from 0x1485228 and cooperative level 3 (DSSCL_EXCLUSIVE). At 0x819600 it calls vtable +0x0c (CreateSoundBuffer), descriptor size 0x24 and flags 0x81, consistent with primary buffer plus volume control. Secondary buffer creation occurs at 0x81e0f3 with descriptor from table 0x1489c14. The engine includes strings for buffer loss and DirectSound failure reporting, but no observed loss or restore failure has yet been established. The executable also imports BinkPause, BinkSetSoundOnOff and BinkSetVolume. This makes both native stream control and DirectSound buffer state relevant to the investigation; imports and initialization alone do not establish the failure mechanism.

Next diagnostic on the already working HD build: short WINEDEBUG=-all,+timestamp,+dsound trace with one reproducible menu focus loss/return. Record whether menu effects still play after music disappears. Compare the ordinary non-HD launch only if needed. Inspect Play, Stop, Restore, GetStatus, buffer flags and cooperative level events around the focus transition. No global-focus flag changes, automatic restart or other audio behavior changes without runtime evidence. No new build required for this step.

## Local installation (#7)

The verified installer already reconstructs the local movie, animatic and audio inventory. Next establish supported local resource use, and distinguish installation-media dependencies from any access/authentication requirement. Do not treat file presence as proof of disc independence. The existing CD check is unchanged. No proprietary assets, user logs or absolute personal paths committed.

## Standalone native Windows / Wine focus diagnostic

Rechecked actual local 1.3 executable SHA-256 and original DirectSound creation at 0x81953c, exclusive cooperative level at 0x81955a, primary buffer flags 0x81 at 0x8195ef, secondary allocation at 0x81e0f3. Added --probe-audio-focus: no game or media needed, normal system DirectSound API, generated quiet looping PCM tone, same exclusive cooperative level and primary buffer flags as original. Two independent secondary buffers compare normal focus and GLOBALFOCUS, each up to 45 seconds, F2 advances, Esc cancels. Records focus transitions, HRESULTs, buffer status, lost/playing flags, cursors and stopped samples after return. Does not restart or restore playback automatically. Native Windows and Wine can run the exact same Win32 executable. This measures the isolated audio API, not Bink streaming or the original menu; a playing status alone cannot prove audible output. Original menu trace under Wine remains needed if isolated probe is normal. Controller issue #6 remains separate; no speculative input changes. CI compile and physical audio test pending. No game code changed, no proprietary files, no security settings changes.

## Native Windows reference — 2026-12-03

Build 2ad255b compiled successfully and the maintainer's standalone PCM diagnostic completed with exit code 0. Normal focus: two losses and two returns (away intervals 12.610 s and 2.812 s). GLOBALFOCUS: one loss and one return (6.922 s). Both phases reported zero stopped samples after return, zero query errors, no lost buffers in sampled status, advancing play cursors, and successful Stop. This establishes a native API-level reference only: subjective audibility was not reported, and the original game/Bink menu was not exercised. Do not mark issue #4 fixed or alter focus policy on this evidence. Next compare the identical binary under Wine, then collect a short original-menu trace if needed. No raw user log committed.

## Actual game audio telemetry

`SpiderMan2k2Fix.exe --diagnose-audio` launches the verified original via the ordinary borderless path. `--diagnose-audio --hd` selects the existing HD experiment (Wine only). No sound policy changes. After initial window setup, every roughly 500 ms the launcher records foreground focus transitions and queries active render endpoints for audio sessions owned by the launched game's exact PID. It reports session state counts, maximum session peak level, session volume range, mute count, HRESULT for endpoint enumeration and query error counts. Missing sessions or meters are explicitly distinguished from zero peak. No PCM, unrelated session details, endpoint identifiers or personal paths are logged by this probe. It does not expose individual Bink music tracks, internal DirectSound buffer states, or guarantee that audio reached the speakers. Wine may not expose matching sessions or meters; compare a short `WINEDEBUG=-all,+timestamp,+dsound` trace if so (and review it before sharing). Reproduce on the menu: listen for music, Alt+Tab for a few seconds, return, wait 5–10 seconds, try menu effects, then exit normally to publish the installer log. Do not mark the issue fixed based on telemetry alone.

## Native Windows real-game reproduction — 2026-12-03

The maintainer confirms the same main-menu defect on native Windows and Wine: switching away pauses animation and audio; returning resumes animation and menu effects but not music. Native session telemetry from build 32f27a3 used the verified US 1.3 executable, ordinary borderless mode, no movie correction or HD experiment. All 281 samples matched a game-owned session and returned a meter; no query errors, mute, or session volume changes (1.0). Focus loss at 16.094 s was followed by near-zero peak at 16.609 s and an inactive session at 36.328 s. Focus return at 138.515 s was followed by an active session and nonzero peak at 141.625 s. The aggregate meter cannot identify individual music and effects. The user observation establishes the selective music failure; telemetry confirms the session persists and output can resume. Windows-only or Wine-only explanations are insufficient; prioritize the original music stream's pause/resume path, including Bink and DirectSound music buffers. Compare native windowed mode to exclude the external borderless request as a necessary condition. Game exit 13 was observed again but no causal link is established. No raw log or proprietary data committed. No audio policy changes.

## Native windowed comparison and targeted static call inventory

The maintainer reports the same selective music loss with `--launch-windowed` on native Windows. External borderless resizing and HD rendering are therefore not necessary for reproduction. Added `--inspect-audio-calls` (commit 5053bcd): a read-only scan of the exact official US 1.3 executable for Bink and DirectSound import slots, absolute IAT call/jump patterns and relative branches to matching import thunks in executable sections. The report contains candidate preferred VAs and file offsets, not instruction-level disassembly or runtime observations. False positives and missed indirect calls are possible. Use the resulting inventory to guide manual disassembly of music pause/resume paths before any patch. No game process started, no binary changes. CI pending.
