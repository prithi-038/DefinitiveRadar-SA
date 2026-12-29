# DefinitiveRadar-SA

Standalone radar-only ASI plugin for **GTA San Andreas 1.0 US (Win32 / x86)**, extracted from `The-Definitive-UI` without custom menus, localization, save slots, or `WindowMode` hooks so it stays compatible with `GInputSA`, `Widescreen Fix`, `Proper Shaders`, and `Proper Streaming`.

## Included Fixes (`v1.0.0-fixed`)
- **Reversed-Z Compatibility (`ReversedDepthBuffer = 1`):** Updated `border.fx`, `circle.fx`, and `green_square.fx` to use `ZEnable = false; ZWriteEnable = false; ZFunc = Always;`, and wrapped `DrawRadarImpl()` in `src/Main.cpp` to save/restore D3D9 depth, cull, and blend states.
- **Compressed Blip Sprite Fallback (`fmt=0x300`):** Added an `AddRef()` fallback inside `BlipManager.cpp`'s `RwTextureToD3D9` to borrow the underlying `IDirect3DTexture9*` directly from the RenderWare D3D9 raster extension (`raster + 1`) when `RwImageSetFromRaster` fails.
- **Player Arrow Draw Order:** Moved `RADAR_SPRITE_CENTRE` to the end of `BlipManager::DrawBlipsToRenderTarget` so the player arrow renders on top of safehouse and mission blips.

## Assets Note
`assets\Radar.SA\blip.txd` and `assets\Radar.SA\map.txd` are Git LFS pointer stubs. `DefinitiveRadar-SA.ini` defaults to `CustomRadarTxd = 0` (stock `radar00`–`radar143` tiles).

## Building
See [BUILD.md](BUILD.md) for CMake / Visual Studio Build Tools (`x86`, C++23, `plugin-sdk`, `d3dx9`, `stb_image`) instructions, and [docs/EXTRACTION_AUDIT.md](docs/EXTRACTION_AUDIT.md) for the extraction audit.
