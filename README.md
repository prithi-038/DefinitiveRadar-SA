# DefinitiveUI-SA

Unified radar and Mobile-style top-right HUD ASI plugin for **GTA San Andreas 1.0 US (Win32 / x86)**, combining `DefinitiveRadar-SA` and `DefinitiveHUD-SA` (with `WeaponIcons.txd` support) into a single Release Win32 plugin without custom menus, localization, save slots, or `WindowMode` hooks.

## Features
- **3D / 2D Radar (`RadarRender`):** Extracted from `The-Definitive-UI`, compatible with `GInputSA`, `Widescreen Fix`, `Proper Shaders`, `Proper Streaming`, `VoidWeaponWheel`, and `GPS Redux` (`GPS = 0` in `.ini` disables built-in GPS patches).
- **Reversed-Z Compatibility (`ReversedDepthBuffer = 1`):** `border.fx`, `circle.fx`, and `green_square.fx` disable depth writes/testing, and `DrawRadarImpl()` saves/restores D3D9 depth, cull, and blend states.
- **Compressed Blip Sprite Fallback (`fmt=0x300`):** `AddRef()` fallback inside `BlipManager.cpp` borrows the underlying `IDirect3DTexture9*` from the RenderWare D3D9 raster extension when `RwImageSetFromRaster` fails.
- **Player Arrow Layering & Indoor Fix:**
  - `BlipManager::DrawPlayerArrowOverlay()` renders `RADAR_SPRITE_CENTRE` using RenderWare's `CRadar::DrawRotatingRadarSprite()` (no raw D3D9 state leaks after `EndRadarZone()`, keeping `CFont` and `VoidWeaponWheel` intact).
  - Drawn strictly after `DrawStockOverlay()` and `RenderAirstrips()` outdoors when the Blip RT is active, hidden when flying a plane (`!m_cachedIsInPlane`), and skipped indoors where stock `CRadar::DrawBlips()` already draws the arrow.
- **Aircraft Radar Improvements:**
  - Loads `radarRingPlane` / `radarringplane` directly from GTA SA's loaded `models\hud.txd` (vanilla or modded) via `BlipManager::LoadTextureFromTxdSlot()` on init and lazily during render, rotating with wing-to-wing roll over the green pitch overlay and under all blips.
  - `RenderAirstrips()` renders three evenly spaced yellow `RADAR_SPRITE_LIGHT` dots pulsing sequentially along the visible runway strip.
- **No-Map Radar Background:** Defaults to `#738AAD` (`115, 138, 173, 255`).
- **Mobile-Style Top-Right HUD (`TopRightHud`):**
  - Uses isolated `900.0f` base-resolution scaling helpers inside `src/hud/TopRightHud.cpp` so radar scaling is never modified.
  - Tuned top-right alignment, slimmer bars (`8.0f` height) with thicker black borders, exact 15-entry `hudcolor.dat` palette, and wanted stars.
  - **Health & Armor Scaling:** Equal at `100` HP / `100` Armor (`1.00x`, `120px` in 900p base) and equal at `176` HP / `150` Armor (`1.76x`, `211.2px`), scaling independently and linearly in between (`armorScale = 1.0 + ((maxArmor - 100) / 50) * 0.76`).
  - **Custom Weapon Icons (`WeaponIconsTxd = 1`):** Merges `JuniorDjjr/WeaponIconsTXD` lookup into `MyDrawWeaponIcon`, checking `weaponicons.txd`, `modloader\DefinitiveUI-SA\WeaponIcons.txd`, `modloader\definitive ui\WeaponIcons.txd`, `modloader\definitive radar\WeaponIcons.txd`, and `modloader\Weapon Icons TXD\WeaponIcons.txd`.

## Configuration (`DefinitiveUI-SA.ini`)
Generated automatically beside `DefinitiveUI-SA.asi` if missing. Key toggles:
- `RadarRender = 1` — enable/disable the radar renderer
- `TopRightHud = 1` — enable/disable the unified Mobile-style top-right HUD
- `WeaponIconsTxd = 1` — enable/disable custom `WeaponIcons.txd` lookup
- `GPS = 0` — disable built-in GPS patches when using `GPS Redux`
- `CustomRadarTxd = 0` — use stock `radar00`–`radar143` tiles (see Assets Note below)
- `DeIcons = 1` — enable DE-style radar blip icons
- `BackgroundColor = 115, 138, 173, 255` — `#738AAD` radar background when no map texture is shown

## Assets Note
`assets\Radar.SA\blip.txd` and `assets\Radar.SA\map.txd` are Git LFS pointer stubs. Place real TXDs in `Radar.SA\` before setting `CustomRadarTxd = 1`.

## Building
See [BUILD.md](BUILD.md) for CMake / Visual Studio Build Tools (`x86`, C++23, `/MT`, `plugin-sdk`, `d3dx9`) instructions.
