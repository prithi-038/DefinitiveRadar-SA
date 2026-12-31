# Building DefinitiveUI-SA.asi

Target: **Win32 / x86** DLL renamed to `DefinitiveUI-SA.asi` for **GTA San Andreas 1.0 US** (`/MT` static CRT, C++23).

## Prerequisites
1. **Visual Studio 2022 Build Tools** (or VS 2022) with *Desktop development with C++* (x86/Win32 toolset), **CMake 3.20+**, and **Ninja** (recommended).
2. **plugin-sdk** (built for `GTASA` Release/Debug x86) — set `PLUGIN_SDK_DIR`.
3. **DirectX SDK (June 2010)** (`d3d9.h`, `d3dx9.h`, `Lib/x86/d3dx9.lib`) — set `DXSDK_DIR`.
4. `safetyhook.hpp` is already bundled inside `plugin-sdk`.

## CMake Build (Ninja, Win32 x86 Developer Prompt)
```bat
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release ^
  -DPLUGIN_SDK_DIR="C:\dev\plugin-sdk" ^
  -DDXSDK_DIR="C:\dev\dxsdk"
cmake --build build --config Release
```
Output: `build\DefinitiveUI-SA.asi`.

If you already have an initialized Ninja `build\` cache, run `cmake -S . -B build && cmake --build build --config Release` without `-A Win32`.

## Modloader Deployment
Copy into `modloader\DefinitiveUI-SA\`:
- `DefinitiveUI-SA.asi`
- `DefinitiveUI-SA.ini`
- `WeaponIcons.txd` (optional, for `WeaponIconsTxd = 1`)
- `Radar.SA\` (shaders & optional custom radar TXDs)

## Assets (`CustomRadarTxd = 0` Default)
`assets\Radar.SA\blip.txd` and `assets\Radar.SA\map.txd` are Git LFS pointer stubs. `src\config\Config.cpp` defaults `CustomRadarTxd` to `0` (`false`) so the radar falls back to stock `radar00`–`radar143` tiles until real TXD assets are placed in `Radar.SA\`.
