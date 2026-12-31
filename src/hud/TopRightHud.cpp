#include "TopRightHud.h"
#include "Config.h"

#include "plugin.h"
#include "CHud.h"
#include "CHudColours.h"
#include "CSprite.h"
#include "CSprite2d.h"
#include "CFont.h"
#include "CWorld.h"
#include "CStats.h"
#include "CTimer.h"
#include "CTxdStore.h"
#include "CModelInfo.h"
#include "CKeyGen.h"
#include "CDarkel.h"
#include "CWeaponInfo.h"
#include "CRGBA.h"
#include "common.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <windows.h>

using namespace plugin;

namespace {

int g_initRwCount = 0;
unsigned int g_currentStar = 0;
RwTexDictionary* g_weaponIconsDict = nullptr;

// Isolated 900.0f base-resolution scaling helpers so plugin::screen's global
// base resolution (used by the radar renderer) is never modified.
inline float HudBaseDim() {
    const float w = static_cast<float>(RsGlobal.maximumWidth);
    const float h = static_cast<float>(RsGlobal.maximumHeight);
    return (w > h) ? h : w;
}

inline float HudCoord(float a) {
    return static_cast<float>(static_cast<int>(a * HudBaseDim() / 900.0f));
}

inline float HudCoordRight(float a) {
    return static_cast<float>(RsGlobal.maximumWidth) - HudCoord(a);
}

inline float HudMult(float a) {
    return a * HudBaseDim() / 900.0f;
}

inline float HudMaxX() {
    return static_cast<float>(RsGlobal.maximumWidth);
}

inline float HudWidth() {
    return static_cast<float>(RsGlobal.maximumWidth);
}

struct HudColorEntry {
    eHudColours index;
    unsigned char r, g, b, a;
};

// Exact 15-entry palette from mobile-hud-ref/resources/MobileHud/hudcolor.dat
constexpr HudColorEntry kHudColorPalette[15] = {
    { HUD_COLOUR_RED,         255,  38,  41, 255 },
    { HUD_COLOUR_GREEN,        82, 157,  67, 255 },
    { HUD_COLOUR_BLUEDARK,     50,  60, 127, 255 },
    { HUD_COLOUR_BLUELIGHT,   172, 203, 241, 255 },
    { HUD_COLOUR_WHITE,       255, 255, 255, 255 },
    { HUD_COLOUR_BLACK,         0,   0,   0, 255 },
    { HUD_COLOUR_ORANGE,      215, 146,  24, 255 },
    { HUD_COLOUR_PURPLE,      168, 110, 252, 255 },
    { HUD_COLOUR_GREY,        150, 150, 150, 255 },
    { HUD_COLOUR_REDDARK,     104,  15,  17, 255 },
    { HUD_COLOUR_GREENDARK,    38,  71,  31, 255 },
    { HUD_COLOUR_ORANGELIGHT, 226, 192,  99, 255 },
    { HUD_COLOUR_GREYDARK,     74,  90, 107, 255 },
    { HUD_COLOUR_BLUE,         20,  25, 200, 255 },
    { HUD_COLOUR_YELLOW,      255, 255,   0, 255 },
};

struct Vec2 {
    float x, y;
};

// Tuned top-right HUD layout (900.0f base resolution for 2256x1504 / 3:2)
struct TopRightLayout {
    Vec2  vecWeaponIconPosn       { 166.0f,  18.0f };
    Vec2  vecWeaponIconScale      { 150.0f, 150.0f };
    Vec2  vecWeaponAmmoPosn       {  91.0f, 152.0f };
    Vec2  vecWeaponAmmoScale      {  0.82f,  1.55f };
    Vec2  vecClockPosn            { 180.0f,  32.0f };
    Vec2  vecClockScale           {  0.95f,  1.75f };
    Vec2  vecMoneyPosn            { 180.0f,  66.0f };
    Vec2  vecMoneyScale           {  0.88f,  1.62f };
    Vec2  vecHealthPosn           { 182.0f, 104.0f };
    Vec2  vecHealthScale          { 120.0f,   8.0f }; // base width for 100 HP; grows to 176% at max HP
    Vec2  vecArmorPosn            { 182.0f, 120.0f };
    Vec2  vecArmorScale           { 120.0f,   8.0f }; // fixed width even when max armor upgrades 100 -> 150
    Vec2  vecBreathPosn           { 182.0f, 136.0f };
    Vec2  vecBreathScale          { 120.0f,   8.0f };
    Vec2  vecWantedLevelPosn      {  18.0f, 178.0f };
    Vec2  vecWantedLevelStarScale {   1.2f,   2.3f };
    float fWantedLevelStarSpace   = 46.0f;
    float fSecondPlayerOffsetY    = 190.0f;
};

constexpr TopRightLayout kLayout{};

__declspec(naked) void MyStoreCurrentStar(short) {
    __asm mov g_currentStar, edi
    __asm retn
}

void WriteLog(const char* message) {
    char path[MAX_PATH]{};
    HMODULE self = nullptr;
    if (GetModuleHandleExA(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCSTR>(&WriteLog),
            &self) && self) {
        GetModuleFileNameA(self, path, MAX_PATH);
        char* slash = std::strrchr(path, '\\');
        if (slash) {
            std::strcpy(slash + 1, "DefinitiveUI-SA.log");
        } else {
            std::strcpy(path, "DefinitiveUI-SA.log");
        }
    } else {
        std::strcpy(path, "DefinitiveUI-SA.log");
    }

    FILE* fp = std::fopen(path, "a");
    if (fp) {
        std::fprintf(fp, "[TopRightHud] %s\n", message);
        std::fclose(fp);
    }
}

// Merged from JuniorDjjr/WeaponIconsTXD: checks weaponicons.txd first, then falls back to the model's TXD.
RwTexture* __cdecl FindWeaponIconTexture(RwTexDictionary* fallbackDict, int hash) {
    RwTexture* tex = nullptr;
    if (g_weaponIconsDict) {
        tex = RwTexDictionaryFindHashNamedTexture(g_weaponIconsDict, hash);
    }
    if (!tex && fallbackDict) {
        tex = RwTexDictionaryFindHashNamedTexture(fallbackDict, hash);
    }
    return tex;
}

void LoadWeaponIconsTxd() {
    if (g_weaponIconsDict) {
        return;
    }

    int txdSlot = CTxdStore::FindTxdSlot("weaponicons");
    const bool alreadyExisted = (txdSlot != -1);
    if (!alreadyExisted) {
        txdSlot = CTxdStore::AddTxdSlot("weaponicons");
        if (txdSlot == -1) {
            WriteLog("WeaponIconsTXD: AddTxdSlot('weaponicons') failed");
            return;
        }
    }

    TxdDef* txd = CTxdStore::ms_pTxdPool ? CTxdStore::ms_pTxdPool->GetAt(txdSlot) : nullptr;
    if (!txd || !txd->m_pRwDictionary) {
        const char* kCandidates[] = {
            "weaponicons.txd",
            "modloader\\DefinitiveUI-SA\\WeaponIcons.txd",
            "modloader\\definitive ui\\WeaponIcons.txd",
            "modloader\\definitive radar\\WeaponIcons.txd",
            "modloader\\Weapon Icons TXD\\WeaponIcons.txd",
        };
        bool loaded = false;
        for (const char* path : kCandidates) {
            if (CTxdStore::LoadTxd(txdSlot, path)) {
                loaded = true;
                break;
            }
        }
        if (!loaded) {
            char buf[160]{};
            std::snprintf(buf, sizeof(buf),
                "WeaponIconsTXD: slot=%d alreadyExisted=%d LoadTxd failed for all paths",
                txdSlot, alreadyExisted ? 1 : 0);
            WriteLog(buf);
            return;
        }
        CTxdStore::AddRef(txdSlot);
        CTxdStore::AddRef(txdSlot);
        txd = CTxdStore::ms_pTxdPool ? CTxdStore::ms_pTxdPool->GetAt(txdSlot) : nullptr;
    }

    g_weaponIconsDict = txd ? txd->m_pRwDictionary : nullptr;
    if (!g_weaponIconsDict) {
        char buf[128]{};
        std::snprintf(buf, sizeof(buf),
            "WeaponIconsTXD: slot=%d alreadyExisted=%d but m_pRwDictionary is null",
            txdSlot, alreadyExisted ? 1 : 0);
        WriteLog(buf);
        return;
    }

    const bool hasFist = (RwTexDictionaryFindHashNamedTexture(
        g_weaponIconsDict, CKeyGen::GetUppercaseKey("fist")) != nullptr);
    if (hasFist) {
        CTxdStore::PushCurrentTxd();
        CTxdStore::SetCurrentTxd(txdSlot);
        CHud::Sprites[HUDSPRITE_FIST].SetTexture(const_cast<char*>("fist"));
        CTxdStore::PopCurrentTxd();
    }

    patch::RedirectCall(0x58E895, FindWeaponIconTexture);

    char buf[160]{};
    std::snprintf(buf, sizeof(buf),
        "WeaponIconsTXD: OK | slot=%d | alreadyExisted=%d | hasFist=%d",
        txdSlot, alreadyExisted ? 1 : 0, hasFist ? 1 : 0);
    WriteLog(buf);
}

void ApplyHudColorPalette() {
    for (const auto& entry : kHudColorPalette) {
        HudColour.SetRGBAValue(entry.index, entry.r, entry.g, entry.b, entry.a);
    }
}

void EnsureHudColorPalette() {
    const auto& red    = HudColour.m_aColours[HUD_COLOUR_RED];
    const auto& green  = HudColour.m_aColours[HUD_COLOUR_GREEN];
    const auto& orange = HudColour.m_aColours[HUD_COLOUR_ORANGE];
    const auto& blueL  = HudColour.m_aColours[HUD_COLOUR_BLUELIGHT];

    if (red.red != 255 || red.green != 38 || red.blue != 41 ||
        green.red != 82 || green.green != 157 || green.blue != 67 ||
        orange.red != 215 || orange.green != 146 || orange.blue != 24 ||
        blueL.red != 172 || blueL.green != 203 || blueL.blue != 241) {
        ApplyHudColorPalette();
    }
}

// From mobile-hud-ref/source/Utility.cpp
void DrawProgressBar_BilinearOffset_RightAlign(
    float x, float y, float width, float height,
    float progress, float borderSize,
    CRGBA const& color, CRGBA const& borderColor)
{
    progress = std::clamp(progress, 0.0f, 1.0f);
    CSprite2d::DrawRect(
        CRect(
            static_cast<int>(x - width - borderSize) - 0.5f,
            static_cast<int>(y - borderSize) - 0.5f,
            static_cast<int>(x + borderSize) - 0.5f,
            static_cast<int>(y + height + borderSize) - 0.5f
        ),
        borderColor
    );
    if (progress < 1.0f) {
        CSprite2d::DrawRect(
            CRect(
                static_cast<int>(x - width) - 0.5f,
                static_cast<int>(y) - 0.5f,
                static_cast<int>(x) - 0.5f,
                static_cast<int>(y + height) - 0.5f
            ),
            CRGBA(color.r, color.g, color.b, color.a / 2)
        );
    }
    CSprite2d::DrawRect(
        CRect(
            static_cast<int>(x - width) - 0.5f,
            static_cast<int>(y) - 0.5f,
            static_cast<int>(x - width * (1.0f - progress)) - 0.5f,
            static_cast<int>(y + height) - 0.5f
        ),
        color
    );
}

bool IsRel32BranchTo(uintptr_t site, unsigned char expectedOpcode, const void* target) {
    const auto* bytes = reinterpret_cast<const unsigned char*>(site);
    if (bytes[0] != expectedOpcode) {
        return false;
    }
    int32_t rel = 0;
    std::memcpy(&rel, bytes + 1, sizeof(rel));
    const uintptr_t dest = site + 5 + static_cast<intptr_t>(rel);
    return dest == reinterpret_cast<uintptr_t>(target);
}

class MobilePlayerInfo {
public:
    static void InstallPatches() {
        static float shadowOffsetMp = 0.0009765625f;
        patch::SetPointer(0x719D7C + 2, &shadowOffsetMp);
        patch::SetPointer(0x719D94 + 2, &shadowOffsetMp);
        patch::SetPointer(0x719DB5 + 2, &shadowOffsetMp);
        patch::SetPointer(0x719DD1 + 2, &shadowOffsetMp);
        patch::SetPointer(0x719DF2 + 2, &shadowOffsetMp);
        patch::SetPointer(0x719E0E + 2, &shadowOffsetMp);
        patch::SetPointer(0x719E2F + 2, &shadowOffsetMp);
        patch::SetPointer(0x719E4B + 2, &shadowOffsetMp);
        patch::SetPointer(0x719E6F + 2, &shadowOffsetMp);
        patch::SetPointer(0x719E97 + 2, &shadowOffsetMp);
        patch::SetPointer(0x719EBF + 2, &shadowOffsetMp);
        patch::SetPointer(0x719EE3 + 2, &shadowOffsetMp);

        patch::SetUInt(0x719D90, 0xC17048);
        patch::SetUInt(0x719DCD, 0xC17048);
        patch::SetUInt(0x719E0A, 0xC17048);
        patch::SetUInt(0x719E47, 0xC17048);
        patch::SetUInt(0x719E63, 0xC17048);
        patch::SetUInt(0x719E8B, 0xC17048);

        patch::RedirectJump(0x58D7D0, MyDrawWeaponIcon);
        patch::RedirectJump(0x5893B0, MyDrawWeaponAmmo);
        patch::RedirectCall(0x58EB4E, MySetClockScale);
        patch::RedirectCall(0x58EC21, MyDrawClock);
        patch::RedirectCall(0x58F56B, MySetMoneyScale);
        patch::RedirectCall(0x58F607, MyDrawMoney);
        patch::RedirectJump(0x589270, MyDrawHealth);
        patch::RedirectJump(0x5890A0, MyDrawArmor);
        patch::RedirectJump(0x589190, MyDrawBreath);
        patch::RedirectCall(0x58DD42, MyStoreCurrentStar);
        patch::RedirectCall(0x58DFD3, MyDrawWantedLevel);

        patch::SetRaw(0x866C8C, const_cast<char*>("$-%d"), 5);
        patch::SetRaw(0x866C94, const_cast<char*>("$%d"), 4);
    }

    static void GuardedReapplyHooks() {
        struct HookSite {
            uintptr_t addr;
            unsigned char opcode; // 0xE8 = CALL, 0xE9 = JMP
            void* target;
            const char* name;
        };

        const HookSite kSites[] = {
            { 0x58D7D0, 0xE9, reinterpret_cast<void*>(&MyDrawWeaponIcon),   "weapon_icon" },
            { 0x5893B0, 0xE9, reinterpret_cast<void*>(&MyDrawWeaponAmmo),   "ammo" },
            { 0x58EB4E, 0xE8, reinterpret_cast<void*>(&MySetClockScale),    "clock_scale" },
            { 0x58EC21, 0xE8, reinterpret_cast<void*>(&MyDrawClock),        "clock_draw" },
            { 0x58F56B, 0xE8, reinterpret_cast<void*>(&MySetMoneyScale),    "money_scale" },
            { 0x58F607, 0xE8, reinterpret_cast<void*>(&MyDrawMoney),        "money_draw" },
            { 0x589270, 0xE9, reinterpret_cast<void*>(&MyDrawHealth),       "health" },
            { 0x5890A0, 0xE9, reinterpret_cast<void*>(&MyDrawArmor),        "armor" },
            { 0x589190, 0xE9, reinterpret_cast<void*>(&MyDrawBreath),       "breath" },
            { 0x58DD42, 0xE8, reinterpret_cast<void*>(&MyStoreCurrentStar), "wanted_star_idx" },
            { 0x58DFD3, 0xE8, reinterpret_cast<void*>(&MyDrawWantedLevel),  "wanted_draw" },
        };

        for (const auto& site : kSites) {
            if (!IsRel32BranchTo(site.addr, site.opcode, site.target)) {
                if (site.opcode == 0xE8) {
                    patch::RedirectCall(site.addr, site.target);
                } else {
                    patch::RedirectJump(site.addr, site.target);
                }
                char msg[128]{};
                std::snprintf(msg, sizeof(msg), "Re-applied overwritten hook 0x%08X (%s)",
                    static_cast<unsigned int>(site.addr), site.name);
                WriteLog(msg);
            }
        }
    }

    static void MyDrawWeaponIcon(CPed* player, int, int, float alpha) {
        if (!player) {
            return;
        }
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, reinterpret_cast<void*>(rwFILTERLINEAR));
        const unsigned int slot = player->m_nSelectedWepSlot;
        const eWeaponType wepType = player->m_aWeapons[slot].m_eWeaponType;
        const CWeaponInfo* wepInfo = CWeaponInfo::GetWeaponInfo(wepType, 1);
        const int weapModel = wepInfo ? wepInfo->m_nModelId : -1;
        const unsigned char alphaByte = static_cast<unsigned char>(std::clamp(alpha, 0.0f, 255.0f));

        float baseY = 0.0f;
        if (player == CWorld::Players[1].m_pPed) {
            baseY = kLayout.fSecondPlayerOffsetY;
        }

        if (weapModel <= 0) {
            CHud::Sprites[HUDSPRITE_FIST].Draw(
                CRect(
                    HudCoordRight(kLayout.vecWeaponIconPosn.x),
                    HudCoord(baseY + kLayout.vecWeaponIconPosn.y),
                    HudCoordRight(kLayout.vecWeaponIconPosn.x) + HudCoord(kLayout.vecWeaponIconScale.x),
                    HudCoord(baseY + kLayout.vecWeaponIconPosn.y + kLayout.vecWeaponIconScale.y)
                ),
                CRGBA(255, 255, 255, alphaByte)
            );
        } else {
            CBaseModelInfo* model = CModelInfo::GetModelInfo(weapModel);
            TxdDef* txd = model ? CTxdStore::ms_pTxdPool->GetAt(model->m_nTxdIndex) : nullptr;
            RwTexDictionary* fallbackDict = txd ? txd->m_pRwDictionary : nullptr;
            const int hash = model ? static_cast<int>(CKeyGen::AppendStringToKey(model->m_nKey, "ICON")) : 0;
            RwTexture* iconTex = model ? FindWeaponIconTexture(fallbackDict, hash) : nullptr;
            if (iconTex) {
                RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 0);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, iconTex->raster);
                CSprite::RenderOneXLUSprite(
                    HudCoordRight(kLayout.vecWeaponIconPosn.x) + HudCoord(kLayout.vecWeaponIconScale.x * 0.5f),
                    HudCoord(baseY + kLayout.vecWeaponIconPosn.y + kLayout.vecWeaponIconScale.y * 0.5f),
                    1.0f,
                    HudCoord(kLayout.vecWeaponIconScale.x * 0.5f),
                    HudCoord(kLayout.vecWeaponIconScale.y * 0.5f),
                    255, 255, 255, alphaByte, 1.0f, 255, 0, 0
                );
                RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
            }
        }
    }

    static void MyDrawWeaponAmmo(CPed* player, int, int, float alpha) {
        (void)alpha;
        if (!player) {
            return;
        }
        const unsigned int slot = player->m_nSelectedWepSlot;
        const unsigned int ammoInClip = player->m_aWeapons[slot].m_nAmmoInClip;
        const unsigned int totalAmmo = player->m_aWeapons[slot].m_nAmmoTotal;
        const eWeaponType wepType = player->m_aWeapons[slot].m_eWeaponType;
        const CWeaponInfo* wepInfo = CWeaponInfo::GetWeaponInfo(wepType, player->GetWeaponSkill());
        const unsigned short maxAmmoInClip = wepInfo ? wepInfo->m_nAmmoClip : 0;

        if (maxAmmoInClip <= 1 || maxAmmoInClip >= 1000) {
            std::sprintf(gString, "%d", totalAmmo);
        } else if (wepType == WEAPONTYPE_FTHROWER) {
            unsigned int total = 9999;
            if ((totalAmmo - ammoInClip) / 10 <= 9999) {
                total = (totalAmmo - ammoInClip) / 10;
            }
            std::sprintf(gString, "%d-%d", total, ammoInClip / 10);
        } else {
            unsigned int total = totalAmmo - ammoInClip;
            if (total > 9999) {
                total = 9999;
            }
            std::sprintf(gString, "%d-%d", total, ammoInClip);
        }

        CFont::SetBackground(false, false);
        CFont::SetScale(HudMult(kLayout.vecWeaponAmmoScale.x), HudMult(kLayout.vecWeaponAmmoScale.y));
        CFont::SetOrientation(ALIGN_CENTER);
        CFont::SetCentreSize(HudWidth());
        CFont::SetProportional(true);
        CFont::SetEdge(2);
        CFont::SetDropColor(CRGBA(0, 0, 0, 255));
        CFont::SetFontStyle(FONT_SUBTITLES);

        const CWeaponInfo* baseInfo = CWeaponInfo::GetWeaponInfo(wepType, 1);
        if ((totalAmmo - ammoInClip) >= 9999
            || CDarkel::FrenzyOnGoing()
            || wepType == WEAPONTYPE_UNARMED
            || wepType == WEAPONTYPE_DETONATOR
            || (wepType >= WEAPONTYPE_DILDO1 && wepType < WEAPONTYPE_GRENADE)
            || wepType == WEAPONTYPE_PARACHUTE
            || (baseInfo && baseInfo->m_nWeaponFire == 5)
            || (baseInfo && baseInfo->m_nSlot <= 1)) {
            CFont::SetEdge(0);
        } else {
            CFont::SetColor(HudColour.GetRGBA(HUD_COLOUR_WHITE));
            float baseY = 0.0f;
            if (player == CWorld::Players[1].m_pPed) {
                baseY = kLayout.fSecondPlayerOffsetY;
            }
            CFont::PrintString(
                HudCoordRight(kLayout.vecWeaponAmmoPosn.x),
                HudCoord(baseY + kLayout.vecWeaponAmmoPosn.y),
                gString
            );
            CFont::SetEdge(0);
        }
    }

    static void MySetClockScale(float scaleX, float scaleY) {
        (void)scaleX;
        (void)scaleY;
        CFont::SetScale(HudMult(kLayout.vecClockScale.x), HudMult(kLayout.vecClockScale.y));
    }

    static void MyDrawClock(float x, float y, char* text) {
        (void)x;
        (void)y;
        CFont::PrintString(HudCoordRight(kLayout.vecClockPosn.x), HudCoord(kLayout.vecClockPosn.y), text);
    }

    static void MySetMoneyScale(float scaleX, float scaleY) {
        (void)scaleX;
        (void)scaleY;
        CFont::SetScale(HudMult(kLayout.vecMoneyScale.x), HudMult(kLayout.vecMoneyScale.y));
    }

    static void MyDrawMoney(float x, float y, char* text) {
        (void)x;
        (void)y;
        CFont::PrintString(HudCoordRight(kLayout.vecMoneyPosn.x), HudCoord(kLayout.vecMoneyPosn.y), text);
    }

    static void MyDrawHealth(int playerId, int, int) {
        CPlayerPed* ped = CWorld::Players[playerId].m_pPed;
        if (!ped) {
            return;
        }
        if (CHud::m_ItemToFlash != 4 || (CTimer::m_FrameCounter & 8)) {
            if (ped->m_fHealth >= 10.0f || (CTimer::m_FrameCounter & 8)) {
                const float maxHealth = static_cast<float>(CWorld::Players[playerId].m_nMaxHealth);
                const float barSize = std::clamp(maxHealth / 100.0f, 0.5f, 1.76f);
                float progress = (maxHealth > 0.0f) ? (ped->m_fHealth / maxHealth) : 0.0f;
                if (progress > 1.0f) {
                    progress = 1.0f;
                }
                float positionY = kLayout.vecHealthPosn.y;
                if (playerId == 1) {
                    positionY += kLayout.fSecondPlayerOffsetY;
                }
                DrawProgressBar_BilinearOffset_RightAlign(
                    HudCoordRight(kLayout.vecHealthPosn.x),
                    HudCoord(positionY),
                    HudCoord(kLayout.vecHealthScale.x) * barSize,
                    HudCoord(kLayout.vecHealthScale.y),
                    progress,
                    std::max(3.0f, HudCoord(2.5f)),
                    HudColour.GetRGBA(HUD_COLOUR_RED),
                    CRGBA(0, 0, 0, 255)
                );
            }
        }
    }

    static void MyDrawArmor(int playerId, int, int) {
        CPlayerPed* ped = CWorld::Players[playerId].m_pPed;
        if (!ped) {
            return;
        }
        if ((CHud::m_ItemToFlash != 3 || (CTimer::m_FrameCounter & 8)) && ped->m_fArmour > 1.0f) {
            const float maxArmor = static_cast<float>(CWorld::Players[playerId].m_nMaxArmour);
            // Equal to Health at 100 (1.00x) and at 150 vs 176 (1.76x), linear in between.
            const float armorScale = std::clamp(1.0f + ((maxArmor - 100.0f) / 50.0f) * 0.76f, 0.5f, 1.76f);
            float progress = (maxArmor > 0.0f) ? (ped->m_fArmour / maxArmor) : 0.0f;
            if (progress > 1.0f) {
                progress = 1.0f;
            }
            float positionY = kLayout.vecArmorPosn.y;
            if (playerId == 1) {
                positionY += kLayout.fSecondPlayerOffsetY;
            }
            DrawProgressBar_BilinearOffset_RightAlign(
                HudCoordRight(kLayout.vecArmorPosn.x),
                HudCoord(positionY),
                HudCoord(kLayout.vecArmorScale.x) * armorScale,
                HudCoord(kLayout.vecArmorScale.y),
                progress,
                std::max(3.0f, HudCoord(2.5f)),
                HudColour.GetRGBA(HUD_COLOUR_WHITE),
                CRGBA(0, 0, 0, 255)
            );
        }
    }

    static void MyDrawBreath(int playerId, int, int) {
        CPlayerPed* ped = CWorld::Players[playerId].m_pPed;
        if (!ped || !ped->m_pPlayerData) {
            return;
        }
        if (CHud::m_ItemToFlash != 10 || (CTimer::m_FrameCounter & 8)) {
            const float maxHealth = static_cast<float>(CWorld::Players[playerId].m_nMaxHealth);
            const float healthScale = std::clamp(maxHealth / 100.0f, 0.5f, 1.76f);
            const float maxAir = CStats::GetFatAndMuscleModifier(STAT_MOD_AIR_IN_LUNG);
            float progress = (maxAir > 0.0f) ? (ped->m_pPlayerData->m_fBreath / maxAir) : 0.0f;
            if (progress > 1.0f) {
                progress = 1.0f;
            }
            float positionY = kLayout.vecBreathPosn.y;
            if (playerId == 1) {
                positionY += kLayout.fSecondPlayerOffsetY;
            }
            DrawProgressBar_BilinearOffset_RightAlign(
                HudCoordRight(kLayout.vecBreathPosn.x),
                HudCoord(positionY),
                HudCoord(kLayout.vecHealthScale.x) * healthScale,
                HudCoord(kLayout.vecBreathScale.y),
                progress,
                std::max(3.0f, HudCoord(2.5f)),
                HudColour.GetRGBA(HUD_COLOUR_BLUELIGHT),
                CRGBA(0, 0, 0, 255)
            );
        }
    }

    static void MyDrawWantedLevel(float x, float y, char* text) {
        (void)x;
        (void)y;
        CPlayerPed* ped = FindPlayerPed(-1);
        if (ped && ped->m_pPlayerData && ped->m_pPlayerData->m_pWanted &&
            static_cast<unsigned int>(ped->m_pPlayerData->m_pWanted->m_nWantedLevel) > g_currentStar) {
            CFont::SetEdge(2);
        } else {
            CFont::SetEdge(0);
        }
        CFont::SetScale(
            HudMult(kLayout.vecWantedLevelStarScale.x),
            HudMult(kLayout.vecWantedLevelStarScale.y)
        );
        CFont::PrintString(
            HudMaxX() - HudCoord(kLayout.vecWantedLevelPosn.x) - HudCoord(kLayout.fWantedLevelStarSpace) * g_currentStar,
            HudCoord(kLayout.vecWantedLevelPosn.y),
            text
        );
    }
};

} // namespace

namespace TopRightHud {

void OnInitRw() {
    if (!RadarConfig::GetTopRightHud()) {
        WriteLog("TopRightHud disabled via DefinitiveUI-SA.ini");
        return;
    }

    ++g_initRwCount;
    ApplyHudColorPalette();

    static bool s_hooksInstalled = false;
    if (!s_hooksInstalled) {
        s_hooksInstalled = true;
        MobilePlayerInfo::InstallPatches();
    } else {
        MobilePlayerInfo::GuardedReapplyHooks();
    }

    char buf[192]{};
    std::snprintf(
        buf, sizeof(buf),
        "initRwEvent #%d | resolution=%dx%d | isolatedBaseRes=900 | weaponIconsTxd=%d",
        g_initRwCount,
        RsGlobal.maximumWidth,
        RsGlobal.maximumHeight,
        RadarConfig::GetWeaponIconsTxd() ? 1 : 0
    );
    WriteLog(buf);
}

void OnInitScripts() {
    if (!RadarConfig::GetTopRightHud() || !RadarConfig::GetWeaponIconsTxd())
        return;
    WriteLog("initScriptsEvent fired");
    LoadWeaponIconsTxd();
}

void OnDrawHud() {
    if (!RadarConfig::GetTopRightHud())
        return;

    static bool s_triedHudLoad = false;
    if (!s_triedHudLoad && RadarConfig::GetWeaponIconsTxd() && !g_weaponIconsDict) {
        s_triedHudLoad = true;
        WriteLog("drawHudEvent fallback calling LoadWeaponIconsTxd()");
        LoadWeaponIconsTxd();
    }

    static unsigned int s_frameCounter = 0;
    if ((s_frameCounter++ % 30) == 0) {
        EnsureHudColorPalette();
        MobilePlayerInfo::GuardedReapplyHooks();
    }
}

} // namespace TopRightHud
