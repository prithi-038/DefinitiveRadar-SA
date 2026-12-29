# Building DefinitiveRadar-SA.asi

Target: **Win32 / x86** DLL renamed to `DefinitiveRadar-SA.asi` for **GTA San Andreas 1.0 US**.

> **Note:** Not yet compiled in this environment (`cmake`, `ninja`, `msbuild`, `cl`, `PLUGIN_SDK_DIR`, and `DXSDK_DIR` are not installed here).

## Prerequisites
1. **Visual Studio 2022** with *Desktop development with C++* (x86/Win32 toolset) and **CMake 3.20+**.
2. **plugin-sdk** (built for `GTASA` Release/Debug x86) — set `PLUGIN_SDK_DIR`.
3. **DirectX SDK (June 2010)** (`d3d9.h`, `d3dx9.h`, `Lib/x86/d3dx9.lib`) — set `DXSDK_DIR`.
4. **safetyhook** (`safetyhook.hpp` + Zydis if required by your copy) — pass `-DSAFETYHOOK_DIR=...`.
5. **stb_image.h** — pass `-DSTB_DIR=...`.

## CMake Build (Win32)
```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A Win32 `
  -DPLUGIN_SDK_DIR="C:\path\to\plugin-sdk" `
  -DDXSDK_DIR="C:\Program Files (x86)\Microsoft DirectX SDK (June 2010)" `
  -DSAFETYHOOK_DIR="C:\path\to\safetyhook" `
  -DSTB_DIR="C:\path\to\stb"

cmake --build build --config Release
```
Output: `build\Release\DefinitiveRadar-SA.asi`.

## Visual Studio `.vcxproj` Mapping
If porting into a `.vcxproj` instead of CMake:
- Configuration Type: `DynamicLibrary (.dll)`, Target Extension: `.asi`, Platform: `Win32`.
- C++ Language Standard: `stdcpp20`, Precompiled Header: `src\pch.h` (create via `src\pch.cpp`).
- Defines, Include Directories, Library Directories, and `d3d9.lib; d3dx9.lib; plugin.lib` mirror `CMakeLists.txt`.

## Assets (`CustomRadarTxd = 0` Default)
`assets\Radar.SA\blip.txd` (132 B) and `assets\Radar.SA\map.txd` (134 B) are currently **Git LFS pointer stubs**.
`src\config\Config.cpp` defaults `CustomRadarTxd` to `0` (`false`) so the radar falls back to stock `radar00`–`radar143` tiles until real TXD assets are placed in `Radar.SA\`.
