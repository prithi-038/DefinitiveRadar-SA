/*****************************************************************************
 *
 *  PROJECT:     DefinitiveRadar-SA
 *  FILE:        src/core/HookManager.cpp
 *  PURPOSE:     Radar-only hook manager (trimmed from The-Definitive-UI)
 *
 *****************************************************************************/

#include "HookManager.h"
#include "safetyhook.hpp"

HookManager::DrawFn HookManager::s_drawRadar = nullptr;

namespace
{
    SafetyHookInline s_radarHook;
}

void HookManager::InstallRadar(DrawFn drawRadar)
{
    s_drawRadar = drawRadar;
    if (s_drawRadar && !s_radarHook)
        s_radarHook = safetyhook::create_inline(
            reinterpret_cast<void*>(Addr::DrawRadar), DrawRadar_Detour);
}

void __cdecl HookManager::DrawRadar_Detour()
{
#ifdef _DEBUG
    if (s_radarHook)
        s_radarHook.ccall<void>();
#endif
    if (s_drawRadar)
        s_drawRadar();
}
