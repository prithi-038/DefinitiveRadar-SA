/*****************************************************************************
 *
 *  PROJECT:     DefinitiveUI-SA
 *  FILE:        src/config/Config.cpp
 *  PURPOSE:     Unified radar + top-right HUD INI config
 *
 *****************************************************************************/

#include "Config.h"
#include "plugin.h"
#include <Windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>

namespace RadarConfig
{
    static const char* s_configFileName = "DefinitiveUI-SA.ini";
    static std::string s_configPath;
    static std::map<std::string, std::string> s_values;

    static bool s_shapeCircle      = true;
    static bool s_radar3D          = true;
    static bool s_showGangZones    = true;
    static bool s_blipEdgeFade     = false;
    static int  s_blipIconScalePct = 200;
    static bool s_radarRender      = true;
    static bool s_topRightHud      = true;
    static bool s_weaponIconsTxd   = true;
    static bool s_deIcons          = true;
    static bool s_customRadarTxd   = false; // 0 = stock radar00-radar143 (map.txd / blip.txd are Git LFS stubs)
    static bool s_gps              = true;
    static std::string s_zoomKeyStr = "G";
    static int  s_zoomKeyVk        = 'G';
    static int  s_circleSize       = 265;
    static int  s_squareSizeX      = 265;
    static int  s_squareSizeY      = 265;
    static int  s_borderThickness  = 7;
    static int  s_offsetX          = 85;
    static int  s_offsetY          = 55;
    static int  s_backgroundColorR = 115;
    static int  s_backgroundColorG = 138;
    static int  s_backgroundColorB = 173;
    static int  s_backgroundColorA = 255;
    static int  s_circleColorR = 255;
    static int  s_circleColorG = 255;
    static int  s_circleColorB = 255;
    static int  s_circleColorA = 255;
    static int  s_borderColorR = 0;
    static int  s_borderColorG = 0;
    static int  s_borderColorB = 0;
    static int  s_borderColorA = 255;

    static float s_cullRadiusMul       = 1.0f;
    static float s_cullRadiusAdd       = 0.0f;
    static const float s_cullNdcMargin = 0.35f;
    static RadarCamOffsets s_camCtx[static_cast<int>(RadarCamContext::Count)]{};

    static const char* CamContextPrefix(RadarCamContext ctx)
    {
        switch (ctx)
        {
        case RadarCamContext::Ped:     return "CamPed";
        case RadarCamContext::Vehicle: return "CamVehicle";
        case RadarCamContext::Plane:   return "CamPlane";
        case RadarCamContext::Heli:    return "CamHeli";
        case RadarCamContext::ZoomMax: return "CamZoom";
        default:                       return "CamPed";
        }
    }

    static void ClampCamOffsetSet(RadarCamOffsets& o)
    {
        if (o.offsetX < -150.0f) o.offsetX = -150.0f;
        if (o.offsetX >  150.0f) o.offsetX =  150.0f;
        if (o.offsetY < -150.0f) o.offsetY = -150.0f;
        if (o.offsetY >  150.0f) o.offsetY =  150.0f;
        if (o.offsetZ < -150.0f) o.offsetZ = -150.0f;
        if (o.offsetZ >  150.0f) o.offsetZ =  150.0f;
        if (o.pitchDeg < -15.0f) o.pitchDeg = -15.0f;
        if (o.pitchDeg >  15.0f) o.pitchDeg =  15.0f;
        if (o.fovDeg   < -12.0f) o.fovDeg   = -12.0f;
        if (o.fovDeg   >  12.0f) o.fovDeg   =  12.0f;
    }

    static void BuildConfigPath()
    {
        if (!s_configPath.empty())
            return;
        if (const char* p = PLUGIN_PATH(s_configFileName))
            s_configPath = p;
    }

    static void Trim(std::string& s)
    {
        size_t start = s.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) { s.clear(); return; }
        size_t end = s.find_last_not_of(" \t\r\n");
        s = s.substr(start, end - start + 1);
    }

    static int ParseZoomVk(const std::string& raw, std::string& outStr)
    {
        if (raw.size() == 1)
        {
            unsigned char c = static_cast<unsigned char>(raw[0]);
            if (c >= 'a' && c <= 'z') c = static_cast<unsigned char>(c - 32);
            if (c >= 'A' && c <= 'Z') { outStr.assign(1, static_cast<char>(c)); return static_cast<int>(c); }
        }
        outStr = "G";
        return 'G';
    }

    static void ParseRGBA(const std::string& raw, int& r, int& g, int& b, int& a)
    {
        std::string s = raw;
        s.erase(std::remove(s.begin(), s.end(), ' '), s.end());
        size_t c1 = s.find(',');
        size_t c2 = s.find(',', c1 + 1);
        if (c1 == std::string::npos || c2 == std::string::npos) return;
        int nr = atoi(s.substr(0, c1).c_str());
        int ng = atoi(s.substr(c1 + 1, c2 - c1 - 1).c_str());
        size_t c3 = s.find(',', c2 + 1);
        int nb = 0, na = 255;
        if (c3 != std::string::npos) { nb = atoi(s.substr(c2 + 1, c3 - c2 - 1).c_str()); na = atoi(s.substr(c3 + 1).c_str()); }
        else { nb = atoi(s.substr(c2 + 1).c_str()); }
        if (nr >= 0 && nr <= 255 && ng >= 0 && ng <= 255 && nb >= 0 && nb <= 255 && na >= 0 && na <= 255)
        { r = nr; g = ng; b = nb; a = na; }
    }

    static void WriteConfigFile(FILE* f)
    {
        fprintf(f, "# DefinitiveUI-SA.ini\n\n");
        fprintf(f, "RadarRender = %d\n", s_radarRender ? 1 : 0);
        fprintf(f, "TopRightHud = %d\n", s_topRightHud ? 1 : 0);
        fprintf(f, "WeaponIconsTxd = %d\n", s_weaponIconsTxd ? 1 : 0);
        fprintf(f, "ZoomKey = %s\n", s_zoomKeyStr.c_str());
        fprintf(f, "DeIcons = %d\n", s_deIcons ? 1 : 0);
        fprintf(f, "CustomRadarTxd = %d\n", s_customRadarTxd ? 1 : 0);
        fprintf(f, "GPS = %d\n", s_gps ? 1 : 0);
        fprintf(f, "Shape = %d\n", s_shapeCircle ? 1 : 0);
        fprintf(f, "Radar3D = %d\n", s_radar3D ? 1 : 0);
        fprintf(f, "ShowGangZones = %d\n", s_showGangZones ? 1 : 0);
        fprintf(f, "BlipEdgeFade = %d\n", s_blipEdgeFade ? 1 : 0);
        fprintf(f, "BlipIconScale = %d\n", s_blipIconScalePct);
        fprintf(f, "CircleSize = %d\n", s_circleSize);
        fprintf(f, "SquareSizeX = %d\n", s_squareSizeX);
        fprintf(f, "SquareSizeY = %d\n", s_squareSizeY);
        fprintf(f, "BorderThickness = %d\n", s_borderThickness);
        fprintf(f, "OffsetX = %d\n", s_offsetX);
        fprintf(f, "OffsetY = %d\n", s_offsetY);
        fprintf(f, "BackgroundColor = %d, %d, %d, %d\n", s_backgroundColorR, s_backgroundColorG, s_backgroundColorB, s_backgroundColorA);
        fprintf(f, "CircleColor = %d, %d, %d, %d\n", s_circleColorR, s_circleColorG, s_circleColorB, s_circleColorA);
        fprintf(f, "BorderColor = %d, %d, %d, %d\n\n", s_borderColorR, s_borderColorG, s_borderColorB, s_borderColorA);
        for (int i = 0; i < static_cast<int>(RadarCamContext::Count); ++i)
        {
            const char* p = CamContextPrefix(static_cast<RadarCamContext>(i));
            const auto& o = s_camCtx[i];
            fprintf(f, "%s_OffsetX = %.1f\n%s_OffsetY = %.1f\n%s_OffsetZ = %.1f\n%s_Pitch = %.1f\n%s_Fov = %.1f\n\n",
                p, o.offsetX, p, o.offsetY, p, o.offsetZ, p, o.pitchDeg, p, o.fovDeg);
        }
        fprintf(f, "CullRadiusMul = %.2f\nCullRadiusAdd = %.0f\n", s_cullRadiusMul, s_cullRadiusAdd);
    }

    void Load()
    {
        BuildConfigPath();
        s_values.clear();
        FILE* f = nullptr;
        if (s_configPath.empty() || fopen_s(&f, s_configPath.c_str(), "r") != 0 || !f)
        {
            Save();
            return;
        }
        char buf[512];
        while (fgets(buf, sizeof(buf), f))
        {
            std::string line(buf);
            Trim(line);
            if (line.empty() || line[0] == '#' || line[0] == ';') continue;
            size_t eq = line.find('=');
            if (eq == std::string::npos) continue;
            std::string key = line.substr(0, eq);
            std::string val = line.substr(eq + 1);
            Trim(key); Trim(val);
            if (!key.empty()) s_values[key] = val;
        }
        fclose(f);

        auto getB = [](const char* k, bool& v) { auto it = s_values.find(k); if (it != s_values.end()) v = (atoi(it->second.c_str()) != 0); };
        auto getI = [](const char* k, int& v, int lo, int hi) { auto it = s_values.find(k); if (it != s_values.end()) { int x = atoi(it->second.c_str()); if (x >= lo && x <= hi) v = x; } };
        auto getF = [](const char* k, float& v) { auto it = s_values.find(k); if (it != s_values.end()) v = static_cast<float>(atof(it->second.c_str())); };

        getB("RadarRender", s_radarRender);
        getB("TopRightHud", s_topRightHud);
        getB("WeaponIconsTxd", s_weaponIconsTxd);
        getB("Shape", s_shapeCircle);
        getB("Radar3D", s_radar3D);
        getB("ShowGangZones", s_showGangZones);
        getB("BlipEdgeFade", s_blipEdgeFade);
        getB("DeIcons", s_deIcons);
        getB("CustomRadarTxd", s_customRadarTxd);
        getB("GPS", s_gps);
        getI("BlipIconScale", s_blipIconScalePct, 25, 400);
        getI("CircleSize", s_circleSize, 50, 800);
        getI("SquareSizeX", s_squareSizeX, 50, 800);
        getI("SquareSizeY", s_squareSizeY, 50, 800);
        getI("BorderThickness", s_borderThickness, 1, 50);
        getI("OffsetX", s_offsetX, 0, 1000);
        getI("OffsetY", s_offsetY, 0, 1000);
        if (auto it = s_values.find("ZoomKey"); it != s_values.end()) s_zoomKeyVk = ParseZoomVk(it->second, s_zoomKeyStr);
        if (auto it = s_values.find("BackgroundColor"); it != s_values.end()) ParseRGBA(it->second, s_backgroundColorR, s_backgroundColorG, s_backgroundColorB, s_backgroundColorA);
        if (auto it = s_values.find("CircleColor"); it != s_values.end()) ParseRGBA(it->second, s_circleColorR, s_circleColorG, s_circleColorB, s_circleColorA);
        if (auto it = s_values.find("BorderColor"); it != s_values.end()) ParseRGBA(it->second, s_borderColorR, s_borderColorG, s_borderColorB, s_borderColorA);
        for (int i = 0; i < static_cast<int>(RadarCamContext::Count); ++i)
        {
            const char* p = CamContextPrefix(static_cast<RadarCamContext>(i));
            char k[48];
            sprintf_s(k, "%s_OffsetX", p); getF(k, s_camCtx[i].offsetX);
            sprintf_s(k, "%s_OffsetY", p); getF(k, s_camCtx[i].offsetY);
            sprintf_s(k, "%s_OffsetZ", p); getF(k, s_camCtx[i].offsetZ);
            sprintf_s(k, "%s_Pitch", p);   getF(k, s_camCtx[i].pitchDeg);
            sprintf_s(k, "%s_Fov", p);     getF(k, s_camCtx[i].fovDeg);
            ClampCamOffsetSet(s_camCtx[i]);
        }
        getF("CullRadiusMul", s_cullRadiusMul);
        getF("CullRadiusAdd", s_cullRadiusAdd);
    }

    void Save()
    {
        BuildConfigPath();
        if (s_configPath.empty()) return;
        FILE* f = nullptr;
        if (fopen_s(&f, s_configPath.c_str(), "w") != 0 || !f) return;
        WriteConfigFile(f);
        fclose(f);
    }

    const char* GetConfigPath() { BuildConfigPath(); return s_configPath.c_str(); }
    bool GetShapeCircle() { return s_shapeCircle; }
    bool GetRadar3D() { return s_radar3D; }
    bool GetShowGangZones() { return s_showGangZones; }
    bool GetBlipEdgeFade() { return s_blipEdgeFade; }
    int  GetBlipIconScalePercent() { return s_blipIconScalePct; }
    bool GetRadarRender() { return s_radarRender; }
    bool GetTopRightHud() { return s_topRightHud; }
    bool GetWeaponIconsTxd() { return s_weaponIconsTxd; }
    bool GetDeIcons() { return s_deIcons; }
    bool GetCustomRadarTxd() { return s_customRadarTxd; }
    bool GetGps() { return s_gps; }
    int  GetZoomKeyVk() { return s_zoomKeyVk; }
    int  GetCircleSize() { return s_circleSize; }
    int  GetSquareSizeX() { return s_squareSizeX; }
    int  GetSquareSizeY() { return s_squareSizeY; }
    int  GetBorderThickness() { return s_borderThickness; }
    int  GetOffsetX() { return s_offsetX; }
    int  GetOffsetY() { return s_offsetY; }
    void GetBackgroundColor(int& r, int& g, int& b) { r = s_backgroundColorR; g = s_backgroundColorG; b = s_backgroundColorB; }
    void GetBackgroundColor(int& r, int& g, int& b, int& a) { r = s_backgroundColorR; g = s_backgroundColorG; b = s_backgroundColorB; a = s_backgroundColorA; }
    void GetCircleColor(int& r, int& g, int& b, int& a) { r = s_circleColorR; g = s_circleColorG; b = s_circleColorB; a = s_circleColorA; }
    void GetBorderColor(int& r, int& g, int& b, int& a) { r = s_borderColorR; g = s_borderColorG; b = s_borderColorB; a = s_borderColorA; }
    RadarCamOffsets GetCamOffsets(RadarCamContext ctx) { int i = static_cast<int>(ctx); return (i >= 0 && i < static_cast<int>(RadarCamContext::Count)) ? s_camCtx[i] : RadarCamOffsets{}; }
    void SetCamOffsetX(RadarCamContext ctx, float v, bool persist) { s_camCtx[static_cast<int>(ctx)].offsetX = v; ClampCamOffsetSet(s_camCtx[static_cast<int>(ctx)]); if (persist) Save(); }
    void SetCamOffsetY(RadarCamContext ctx, float v, bool persist) { s_camCtx[static_cast<int>(ctx)].offsetY = v; ClampCamOffsetSet(s_camCtx[static_cast<int>(ctx)]); if (persist) Save(); }
    void SetCamOffsetZ(RadarCamContext ctx, float v, bool persist) { s_camCtx[static_cast<int>(ctx)].offsetZ = v; ClampCamOffsetSet(s_camCtx[static_cast<int>(ctx)]); if (persist) Save(); }
    void SetCamPitchDeg(RadarCamContext ctx, float v, bool persist) { s_camCtx[static_cast<int>(ctx)].pitchDeg = v; ClampCamOffsetSet(s_camCtx[static_cast<int>(ctx)]); if (persist) Save(); }
    void SetCamFovDeg(RadarCamContext ctx, float v, bool persist) { s_camCtx[static_cast<int>(ctx)].fovDeg = v; ClampCamOffsetSet(s_camCtx[static_cast<int>(ctx)]); if (persist) Save(); }
    float GetCullRadiusMul() { return s_cullRadiusMul; }
    float GetCullRadiusAdd() { return s_cullRadiusAdd; }
    float GetCullNdcMargin() { return s_cullNdcMargin; }
    void SetShapeCircle(bool v) { s_shapeCircle = v; Save(); }
    void SetRadar3D(bool v) { s_radar3D = v; Save(); }
    void SetShowGangZones(bool v) { s_showGangZones = v; Save(); }
    void SetBlipEdgeFade(bool v) { s_blipEdgeFade = v; Save(); }
    void SetBlipIconScalePercent(int p) { s_blipIconScalePct = (p < 25) ? 25 : ((p > 400) ? 400 : p); Save(); }
    void SetTopRightHud(bool v) { s_topRightHud = v; Save(); }
    void SetWeaponIconsTxd(bool v) { s_weaponIconsTxd = v; Save(); }
    void SetDeIcons(bool v) { s_deIcons = v; Save(); }
    void SetCustomRadarTxd(bool v) { s_customRadarTxd = v; Save(); }
    void SetGps(bool v) { s_gps = v; Save(); }
    void SetCircleSize(int v) { s_circleSize = v; Save(); }
    void SetSquareSizeX(int v) { s_squareSizeX = v; Save(); }
    void SetSquareSizeY(int v) { s_squareSizeY = v; Save(); }
    void SetBorderThickness(int v) { s_borderThickness = v; Save(); }
    void SetOffsetX(int v) { s_offsetX = v; Save(); }
    void SetOffsetY(int v) { s_offsetY = v; Save(); }
    void SetBackgroundColor(int r, int g, int b, int a, bool persist) { s_backgroundColorR = r; s_backgroundColorG = g; s_backgroundColorB = b; s_backgroundColorA = a; if (persist) Save(); }
    void SetCircleColor(int r, int g, int b, int a, bool persist) { s_circleColorR = r; s_circleColorG = g; s_circleColorB = b; s_circleColorA = a; if (persist) Save(); }
    void SetBorderColor(int r, int g, int b, int a, bool persist) { s_borderColorR = r; s_borderColorG = g; s_borderColorB = b; s_borderColorA = a; if (persist) Save(); }
    void SetCullRadiusMul(float v, bool persist) { s_cullRadiusMul = v; if (persist) Save(); }
    void SetCullRadiusAdd(float v, bool persist) { s_cullRadiusAdd = v; if (persist) Save(); }
    void ResetRadarAppearance() { s_shapeCircle = true; s_circleSize = 265; s_squareSizeX = 265; s_squareSizeY = 265; s_borderThickness = 7; s_offsetX = 85; s_offsetY = 55; Save(); }
    void ResetRadarCamera() { for (auto& o : s_camCtx) o = {}; Save(); }
}
