# PC disc 2 — multitrack mounting and launcher metadata

Maintainer test (2026-12-02, Windows 11 / ImgDrive): mounting the original split-file CUE with MODE1/2352 data track and AUDIO track failed; mounting a data-only CUE referring to track 1 succeeded. The cause of the original failure is not established. Preserve the original CUE and both BIN files.

The supplied CD2 Launch.ini (382 bytes) is byte-identical to CD1 Launch.ini. CD2 autorun.inf (73 bytes) invokes the same Setup/rsrc/Autorun.exe and uses the same executable icon as CD1, but lacks CD1's optional DirectX installation shell entry. No registry or installation instructions are present in these metadata files.

Installer requirement: parse ISO and CUE/BIN, including separate BIN files and MODE1/2352 data sectors, without mounting or modifying the source image. Keep audio tracks intact and investigate their purpose before deciding whether extraction or CD audio emulation is needed. A successful data-only mount is not evidence that the game never uses the audio track.

No runtime validation or new installer build yet.
