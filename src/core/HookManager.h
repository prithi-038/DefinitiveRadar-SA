/*****************************************************************************
 *
 *  PROJECT:     DefinitiveRadar-SA
 *  FILE:        src/core/HookManager.h
 *  PURPOSE:     Radar-only hook manager (CHud::DrawRadar redirect)
 *
 *****************************************************************************/

#pragma once

#include <cstdint>

class HookManager
{
public:
    using DrawFn = void (*)();

    struct Addr
    {
        static constexpr uintptr_t DrawRadar = 0x58A330;
    };

    HookManager() = default;
    ~HookManager() = default;

    void InstallRadar(DrawFn drawRadar);

private:
    static DrawFn s_drawRadar;
    static void __cdecl DrawRadar_Detour();
};
