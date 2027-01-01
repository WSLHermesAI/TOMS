// floor_air.cpp -- see floor_air.h.
#include "floor_air.h"

#include "field_keys.h"
#include "floor_scenery.h"
#include "names/real_names.h"
#include "names/work_names.h"
#include "render_iface.h"

#include <json.hpp>

#include <algorithm>

namespace toms {
namespace {

constexpr float g_fNearM = 11.0f, g_fFarM = 13.0f;   // begins nearer than this, ends farther (metres)
constexpr int g_iShore = 2;                          // tiles of the sea that count, from the ground

char f_At(const std::vector<std::string>& l_vRows, int l_iX, int l_iY) {
    return l_iY >= 0 && l_iY < (int)l_vRows.size() && l_iX >= 0 && l_iX < (int)l_vRows[(size_t)l_iY].size() ? l_vRows[(size_t)l_iY][(size_t)l_iX] : '#';
}

bool f_ByTheGround(const std::vector<std::string>& l_vRows, int l_iX, int l_iY) {
    for (int l_iDy = -g_iShore; l_iDy <= g_iShore; l_iDy++)
        for (int l_iDx = -g_iShore; l_iDx <= g_iShore; l_iDx++)
            if (f_At(l_vRows, l_iX + l_iDx, l_iY + l_iDy) == '.') return true;
    return false;
}

}  // namespace

std::vector<glm::vec3> f_AirSpots(const std::vector<std::string>& l_vRows, bool l_bSea, int l_iEvery, uint32_t l_uSalt) {
    std::vector<glm::vec3> l_vOut;
    for (int l_iY = 0; l_iY < (int)l_vRows.size(); l_iY++)
        for (int l_iX = 0; l_iX < (int)l_vRows[(size_t)l_iY].size(); l_iX++) {
            if (f_TileHash(91u, l_iX, l_iY, l_uSalt) % (uint32_t)std::max(1, l_iEvery) != 0u) continue;
            const char l_cC = f_At(l_vRows, l_iX, l_iY);
            if (l_bSea ? l_cC == '#' && f_ByTheGround(l_vRows, l_iX, l_iY) : l_cC == '.') l_vOut.push_back(glm::vec3(l_iX + 0.5f, 0.0f, l_iY + 0.5f));
        }
    return l_vOut;
}

void cFloorAir::f_Set(const nlohmann::json& l_jAir, const std::vector<std::string>& l_vRows) {
    m_vSpots.clear();
    if (!l_jAir.is_array()) return;
    uint32_t l_uSalt = 0;
    for (const nlohmann::json& l_jA : l_jAir) {
        const bool l_bSea = l_jA.value(field::g_pszOver, std::string()) == field::g_pszSea;
        for (glm::vec3 l_v3At : f_AirSpots(l_vRows, l_bSea, l_jA.value(field::g_pszEvery, 20), ++l_uSalt)) {
            sSpot l_oS;
            l_oS.m_strFx = l_jA.value(field::g_pszFx, std::string());
            l_v3At.y = l_jA.value(field::g_pszHigh, 0.0f);
            l_oS.m_v3At = l_v3At;
            l_oS.m_fSize = l_jA.value(field::g_pszSize, 1.0f);
            m_vSpots.push_back(std::move(l_oS));
        }
    }
}

void cFloorAir::f_Update(float l_fDtSeconds, const glm::vec2& l_v2Hero, const tFind& l_fnFind) {
    uint32_t l_uSeed = 0;
    for (sSpot& l_oS : m_vSpots) {
        l_uSeed += 7919u;
        const float l_fFar = glm::length(glm::vec2(l_oS.m_v3At.x, l_oS.m_v3At.z) - l_v2Hero);
        const bool l_bNear = l_fFar < (l_oS.m_bNear ? g_fFarM : g_fNearM);
        if (l_bNear && !l_oS.m_bNear) {                        // there already when he comes: three seconds of it at once
            const fx::sEffect* l_pE = l_fnFind ? l_fnFind(l_oS.m_strFx) : nullptr;
            l_oS.m_bPlays = l_pE != nullptr;
            if (l_pE) {
                l_oS.m_oFx.f_Play(l_pE, l_uSeed);
                for (int l_iK = 0; l_iK < 30; l_iK++) l_oS.m_oFx.f_Update(0.1f);
            }
        }
        l_oS.m_bNear = l_bNear;
        if (l_bNear && l_oS.m_bPlays) l_oS.m_oFx.f_Update(l_fDtSeconds);
    }
}

int cFloorAir::f_Shown() const {
    return (int)std::count_if(m_vSpots.begin(), m_vSpots.end(), [](const sSpot& l_oS) { return l_oS.m_bNear && l_oS.m_bPlays; });
}

void cFloorAir::f_Draw(cIRenderer* l_pRen, const anim::sAtlasSet& l_oAtlases, const tPlace& l_fnPlace, const std::function<float(float, float)>& l_fnSight) {
    for (sSpot& l_oS : m_vSpots) {
        if (!l_oS.m_bNear || !l_oS.m_bPlays) continue;
        const float l_fSight = l_fnSight(l_oS.m_v3At.x, l_oS.m_v3At.z);
        if (l_fSight <= 0.02f) continue;
        const float l_arrTint[4] = {1.0f, 1.0f, 1.0f, l_fSight};
        const glm::mat4 l_mat4M = l_fnPlace(l_oS.m_v3At);
        l_pRen->f_BeginWorld(&l_mat4M[0][0], false);
        l_oS.m_oFx.f_Draw(l_pRen, l_oAtlases, anim::f_Placement(0.0f, 0.0f, l_oS.m_fSize), l_arrTint);
        l_pRen->f_EndWorld();
    }
}

}  // namespace toms
