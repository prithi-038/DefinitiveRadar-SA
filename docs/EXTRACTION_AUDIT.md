# DefinitiveRadar-SA — Extraction Audit

Extracted from `C:\Users\zahin\Downloads\The-Definitive-UI-main` (source untouched).

## Excluded Subsystems
- `source\tdui\ui\help\**`
- `source\tdui\ui\menu\**` (MainMenu, PauseMenu)
- `source\tdui\localization\**` (LanguageManager, DictionaryStore)
- `source\tdui\persistence\**` (SaveSlots)
- `source\tdui\game\WindowMode.*`
- `assets\The-Definitive-UI.SA\ui-text\**`, `MainMenu.txd`, and menu `*.png` files

## Coupling Status (Resolved)
1. **`GameState.h` / `GameState.cpp`** — **RESOLVED:** copied to `src\game\GameState.h` and `src\game\GameState.cpp`.
2. **`LanguageManager.h`** — **RESOLVED:** `#include "LanguageManager.h"` removed from `src\radar\render\RadarRenderer.cpp`, and `stationName` stubbed to `""` to skip custom radio station label rendering.
3. **`HookManager.h` / `HookManager.cpp`** — **RESOLVED:** trimmed to radar-only `HookManager::InstallRadar` (removed `HelpGxt.h`, `InputManager.h`, `WindowMode.h`, and all menu/pause/help/radio hooks).
4. **Asset path constants** in `src\radar\Radar.h` — **RESOLVED:** updated `MapTxd`, `BlipTxd`, `BlipLinePng`, and `BlipRingPng` from `The-Definitive-UI.SA\\...` to `Radar.SA\\...`.
5. **External libraries required to compile:**
   - GTA SA `plugin-sdk` (`plugin.h`, `RenderWare.h`, `CRadar.h`, etc.)
   - `safetyhook.hpp` (used by `StockRadarDraw.cpp` and `HookManager.cpp`)
   - `stb_image.h` (used by `Base64Image.cpp` for the embedded exit-interior icon in `RadarRenderer.cpp`)
   - DirectX 9 SDK (`d3d9.h`, `d3dx9.h`)

## Compatibility Notes
- **ReversedDepthBuffer = 1 (Proper Shaders / SkyGfx):**
  - `RadarRenderer`, `StockRadarDraw.cpp:774-775`, and `DxDrawPrimitives.cpp:135-136, 180-181, 726-727, 819-820, 867-868, 1010-1011` explicitly save/restore and disable `D3DRS_ZENABLE` / `D3DRS_ZWRITEENABLE` when drawing 2D radar overlays and render targets. They do not set custom `D3DRS_ZFUNC` depth comparisons, so reversed-Z should remain unconflicted for the radar draw passes.
- **ProperStreaming (`radar*` handling):**
  - `MapChunkManager.cpp` loads `map.txd` when `CustomRadarTxd = 1` via `TxdManager`. When `CustomRadarTxd = 0`, it falls back to stock `radar00`–`radar143` tiles, which may interact with ProperStreaming if both hook/replace radar streaming slots.
- **Build status:** Not compiled (scaffold only; requires `plugin-sdk`, `d3dx9`, `safetyhook`, `stb_image`, and stubbing the 3 items above).
