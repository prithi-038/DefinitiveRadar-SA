/*****************************************************************************
 *
 *  PROJECT:     DefinitiveUI-SA
 *  FILE:        src/Main.cpp
 *  PURPOSE:     Unified radar + top-right HUD plugin entry point (GTA SA 1.0 US)
 *
 *****************************************************************************/

#include "plugin.h"
#include "RenderWare.h"

#include "CrashDump.h"
#include "Config.h"
#include "HookManager.h"
#include "Radar.h"
#include "GpsRender.h"
#include "TopRightHud.h"

class DefinitiveUISA
{
public:
    DefinitiveUISA()
    {
        s_self = this;
        CrashDump::Install();

        plugin::Events::initRwEvent += [this]() {
            RadarConfig::Load();
            GpsRenderer::SetPathfindingPatchesEnabled(RadarConfig::GetGps());

            if (RadarConfig::GetRadarRender())
                m_hookManager.InstallRadar(&DrawRadarThunk);

            if (RadarConfig::GetRadarRender())
                EnsureRadarGpu();

            TopRightHud::OnInitRw();
        };

        plugin::Events::initScriptsEvent += []() {
            TopRightHud::OnInitScripts();
        };

        plugin::Events::drawHudEvent += []() {
            TopRightHud::OnDrawHud();
        };

        plugin::Events::shutdownRwEvent += [this]() { Shutdown(); };
        plugin::Events::d3dLostEvent += [this]() { OnDeviceLost(); };
        plugin::Events::d3dResetEvent += [this]() {
            if (RadarConfig::GetRadarRender())
                EnsureRadarGpu();
        };
    }

    ~DefinitiveUISA()
    {
        Shutdown();
        if (s_self == this)
            s_self = nullptr;
    }

private:
    static DefinitiveUISA* s_self;

    static void DrawRadarImpl()
    {
        if (!s_self)
            return;
        if (!s_self->EnsureRadarGpu())
            return;

        auto* device = Device();
        DWORD zEnable = 0, zWrite = 0, zFunc = 0, cull = 0;
        DWORD alphaBlend = 0, srcBlend = 0, dstBlend = 0;
        if (device)
        {
            device->GetRenderState(D3DRS_ZENABLE, &zEnable);
            device->GetRenderState(D3DRS_ZWRITEENABLE, &zWrite);
            device->GetRenderState(D3DRS_ZFUNC, &zFunc);
            device->GetRenderState(D3DRS_CULLMODE, &cull);
            device->GetRenderState(D3DRS_ALPHABLENDENABLE, &alphaBlend);
            device->GetRenderState(D3DRS_SRCBLEND, &srcBlend);
            device->GetRenderState(D3DRS_DESTBLEND, &dstBlend);

            device->SetRenderState(D3DRS_ZENABLE, FALSE);
            device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
            device->SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
            device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        }

        s_self->m_radar.Render();

        if (device)
        {
            device->SetRenderState(D3DRS_ZENABLE, zEnable);
            device->SetRenderState(D3DRS_ZWRITEENABLE, zWrite);
            device->SetRenderState(D3DRS_ZFUNC, zFunc);
            device->SetRenderState(D3DRS_CULLMODE, cull);
            device->SetRenderState(D3DRS_ALPHABLENDENABLE, alphaBlend);
            device->SetRenderState(D3DRS_SRCBLEND, srcBlend);
            device->SetRenderState(D3DRS_DESTBLEND, dstBlend);
        }
    }

    static void DrawRadarThunk()
    {
        __try { DrawRadarImpl(); }
        __except (CrashDump::Filter(GetExceptionInformation())) {}
    }

    static LPDIRECT3DDEVICE9 Device()
    {
        return reinterpret_cast<LPDIRECT3DDEVICE9>(RwD3D9GetCurrentD3DDevice());
    }

    bool EnsureRadarGpu()
    {
        auto* device = Device();
        if (!device)
            return false;
        if (!m_radar.IsInitialized() && !m_radar.Initialize(device))
            return false;
        return true;
    }

    void OnDeviceLost()
    {
        m_radar.Shutdown();
    }

    void Shutdown()
    {
        m_radar.Shutdown();
    }

    Config      m_config;
    HookManager m_hookManager;
    Radar       m_radar;
} gDefinitiveUISA;

DefinitiveUISA* DefinitiveUISA::s_self = nullptr;
