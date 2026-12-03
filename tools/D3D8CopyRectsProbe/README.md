# D3D8 CopyRects compatibility probe

Minimal standalone x86 Windows console reproducer for oversized Direct3D 8 surface copies. Derived from the tested SpiderMan2k2Fix movie-copy diagnostic. No game, assets, installer, legacy DirectX SDK, or proprietary files required. No administrator access needed. Tested copy parameters are unchanged from the original probe.

## Run

Native Windows (system D3D8):
```powershell
.\D3D8CopyRectsProbe.exe > native-windows.log
```

Wine (builtin D3D8, WineD3D):
```sh
WINEDLLOVERRIDES="d3d8=b" wine D3D8CopyRectsProbe.exe > wined3d.log 2>&1
```

DXVK: use matching x32 d3d8.dll and d3d9.dll from the DXVK release. For example, from a test directory containing the probe and these two DLLs:
```sh
WINEDLLOVERRIDES="d3d8,d3d9=n" wine D3D8CopyRectsProbe.exe --dll d3d8.dll > dxvk.log 2>&1
```
The explicit DLL path selects the provider; verify the DXVK logs to confirm the backend loaded. Use only a trusted provider DLL. Default loading selects the system D3D8, not an arbitrary DLL beside the probe. No DLLs are bundled.

## Method

One 1024x512 one-level X8R8G8B8 SYSTEMMEM texture, usage 0, filled with an orange 640x427 rectangle and blue padding. Windowed lockable X8R8G8B8 backbuffers of 640x480 and 1024x768, DISCARD swap effect. Compare whole-surface CopyRects (NULL, count 0, NULL) against explicit rectangle (0,0,640,427) and destination point (0,0). Clear to black first, read back each destination before Present, count each RGB color (ignore unused high byte). Report actual HRESULTs; a rejected CopyRects is a valid observation, not a harness failure. A setup or readback failure must not be interpreted as a copy result. GPU/display session required.

Reference results from the original integrated probe (not a fresh run of this standalone build):

| 640x480 destination | HRESULT | Content | Padding | Black |
| --- | --- | ---: | ---: | ---: |
| Native Windows, whole | 0x0 | 273280 | 33920 | 0 |
| WineD3D, whole | 0x0 | 0 | 0 | 307200 |
| Both, explicit rectangle | 0x0 | 273280 | 0 | 33920 |

The native counts are consistent with clipping, not scaling. This tests a lockable backbuffer; it is not a trace of the original game's device. DXVK standalone results are pending.

## Build

From this directory with Visual Studio C++ tools and CMake:
```powershell
cmake -S . -B build -A Win32
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

CI builds x86 and tests command-line handling only; it does not test GPU behavior. Please attach the full output and indicate OS, GPU/driver, Wine and DXVK versions where applicable.

Related discussion: https://github.com/doitsujin/dxvk/issues/4665
