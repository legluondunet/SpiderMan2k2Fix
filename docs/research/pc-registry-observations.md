# Registry observations — PC-20020410-A

Static inspection of the locally supplied executable, SHA-256 9bb50a9810798e3a2e83d659852ff578241dcc8e25941a7331a1290c51a60a38, using GNU objdump and direct string inspection. Preferred VAs, not portable to other variants.

- 0x826251 and 0x826328 call RegOpenKeyExA for HKCU\Software\Microsoft\Windows\CurrentVersion\Policies\Explorer (string VA 0x8FDEAC) with access 0xF003F. Value name NoDriveTypeAutoRun (VA 0x8FDE94).
- 0x826284 queries this value; 0x8262AB writes a four-byte REG_BINARY value 0x000000FF if its native conditions are met. 0x826346 writes the saved value on another path. This resembles legacy AutoRun suppression/restoration, not an installation path. Do not have the launcher write this policy; assess reachability and failure behavior before deciding whether a runtime guard is necessary.
- 0x84E718 and 0x84E797 call RegOpenKeyA for HKLM\Software\Microsoft\Direct3D (VA 0x8AEDB0). 0x84E7BF queries DisableMMX (VA 0x8AEDCC), and another helper queries a caller-supplied value. These look like legacy graphics-library configuration, not game installation registration.
- No game-specific installation registry key has been established from these direct call sites. Indirect calls, dynamic APIs, installer behavior and runtime dependencies remain unverified. Do not manufacture registry entries or modify machine policy.

The original executable has not been run on the work PC or modified. Keep first runtime tests confined to a personal test system.
