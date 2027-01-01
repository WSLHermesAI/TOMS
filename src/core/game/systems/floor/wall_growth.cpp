// wall_growth.cpp -- see wall_growth.h.
#include "wall_growth.h"

#include "field_keys.h"
#include "floor_scenery.h"   // f_TileRandom, f_TextHash
#include "names/real_names.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace toms {
namespace {

enum eAsk : uint32_t { AskFoot = 400, AskFootKind, AskFootAlong, AskFootSize, AskClimb, AskClimbKind, AskClimbAlong, AskClimbSize, AskHang, AskHangKind, AskHangAlong, AskHangSize, AskWild };

// One kind of place: its pieces, how often there is one
struct sKind {
    std::vector<std::pair<std::string, float>> m_vPieces;
    float m_fShare = 0.0f, m_fAll = 0.0f;

    sKind(const nlohmann::json& l_jG, const char* l_pszPieces, const char* l_pszShare) {
        m_fShare = l_jG.value(l_pszShare, 0.0f);
        const auto l_itP = l_jG.find(l_pszPieces);
        if (l_itP == l_jG.end() || !l_itP->is_object()) return;
        for (auto l_itK = l_itP->begin(); l_itK != l_itP->end(); ++l_itK) {
            m_vPieces.push_back({l_itK.key(), l_itK->get<float>()});
            m_fAll += m_vPieces.back().second;
        }
    }
    const std::string& f_Choose(float l_fR) const {
        l_fR *= m_fAll;
        for (const auto& l_oP : m_vPieces) if ((l_fR -= l_oP.second) < 0.0f) return l_oP.first;
        return m_vPieces.back().first;
    }
};

class cGrower {
public:
    cGrower(const nlohmann::json& l_jFloor, const std::vector<glm::ivec2>& l_vBare) : m_vBare(l_vBare) {
        m_vRows = l_jFloor.value(field::g_pszWalls, std::vector<std::string>());
        m_fWall = l_jFloor.value(field::g_pszWallHeight, 1.0f);
        const nlohmann::json l_jRelief = l_jFloor.value(field::g_pszRelief, nlohmann::json::object());
        m_vLevels = l_jRelief.value(field::g_pszLevels, std::vector<std::string>());
        m_vTall = l_jRelief.value(field::g_pszTall, std::vector<std::string>());
        m_fRaised = l_jRelief.value(field::g_pszRaised, 0.0f);
        for (const std::string& l_strR : m_vRows) { m_uSeed = m_uSeed * 31u + f_TextHash(l_strR); m_iW = std::max(m_iW, (int)l_strR.size()); }
    }

    nlohmann::json f_Grow(const nlohmann::json& l_jG) {
        const sKind l_oFeet(l_jG, field::g_pszFeet, field::g_pszFeetShare), l_oClimb(l_jG, field::g_pszClimb, field::g_pszClimbShare), l_oHang(l_jG, field::g_pszHang, field::g_pszHangShare);
        const int l_iEach = std::clamp(l_jG.value(field::g_pszFeetEach, 2), 1, 4);
        for (int l_iZ = 0; l_iZ < (int)m_vRows.size(); l_iZ++)
            for (int l_iX = 0; l_iX < m_iW; l_iX++) {
                if (f_Cell(l_iX, l_iZ) != '#') continue;
                static const glm::ivec2 l_arrOut[4] = {{0, 1}, {1, 0}, {0, -1}, {-1, 0}};
                for (int l_iS = 0; l_iS < 4; l_iS++) {
                    const glm::ivec2 l_v2O = l_arrOut[l_iS];
                    const char l_cBeside = f_Cell(l_iX + l_v2O.x, l_iZ + l_v2O.y);
                    if (l_cBeside == '#' || l_cBeside == 'U' || l_cBeside == 'D' || f_Bare(l_iX + l_v2O.x, l_iZ + l_v2O.y)) continue;
                    f_Side({l_iX, l_iZ}, l_iS, l_v2O, l_cBeside == ' ', l_iEach, l_oFeet, l_oClimb, l_oHang);
                }
            }
        return std::move(m_jOut);
    }

private:
    static char f_At(const std::vector<std::string>& l_vR, int l_iX, int l_iZ, char l_cElse) {
        return l_iZ >= 0 && l_iZ < (int)l_vR.size() && l_iX >= 0 && l_iX < (int)l_vR[(size_t)l_iZ].size() ? l_vR[(size_t)l_iZ][(size_t)l_iX] : l_cElse;
    }
    char f_Cell(int l_iX, int l_iZ) const { return f_At(m_vRows, l_iX, l_iZ, ' '); }   // ' ': outside the floor
    bool f_Bare(int l_iX, int l_iZ) const { return std::find(m_vBare.begin(), m_vBare.end(), glm::ivec2(l_iX, l_iZ)) != m_vBare.end(); }

    // Some parts of a floor are overgrown, some nearly bare: 0.25 .. 1.75, smooth over about three tiles
    float f_Wild(float l_fX, float l_fZ) const {
        const float l_fU = l_fX / 3.0f, l_fV = l_fZ / 3.0f, l_fA = l_fU - std::floor(l_fU), l_fB = l_fV - std::floor(l_fV);
        const int l_iX = (int)std::floor(l_fU), l_iZ = (int)std::floor(l_fV);
        const auto l_fnR = [&](int l_iDx, int l_iDz) { return f_TileRandom(m_uSeed, l_iX + l_iDx, l_iZ + l_iDz, AskWild); };
        return 0.25f + 1.5f * glm::mix(glm::mix(l_fnR(0, 0), l_fnR(1, 0), l_fA), glm::mix(l_fnR(0, 1), l_fnR(1, 1), l_fA), l_fB);
    }

    void f_Side(const glm::ivec2& l_v2C, int l_iS, const glm::ivec2& l_v2O, bool l_bOutside, int l_iEach, const sKind& l_oFeet, const sKind& l_oClimb, const sKind& l_oHang) {
        const glm::vec3 l_v3Out((float)l_v2O.x, 0.0f, (float)l_v2O.y), l_v3Along((float)l_v2O.y, 0.0f, (float)-l_v2O.x);
        const glm::vec3 l_v3Mid = glm::vec3((float)l_v2C.x + 0.5f, 0.0f, (float)l_v2C.y + 0.5f) + l_v3Out * 0.5f;   // the side's middle, on the ground
        const float l_fTurn = glm::degrees(std::atan2(l_v3Out.x, l_v3Out.z)), l_fWild = f_Wild(l_v3Mid.x, l_v3Mid.z);
        const auto l_fnR = [&](int l_iK, uint32_t l_uAsk) { return f_TileRandom(m_uSeed, l_v2C.x * 4 + l_iS, l_v2C.y * 4 + l_iK, l_uAsk); };
        const auto l_fnPut = [&](const sKind& l_oK, int l_iK, uint32_t l_uKind, const glm::vec3& l_v3At, float l_fSize) {
            m_jOut[l_oK.f_Choose(l_fnR(l_iK, l_uKind))].push_back({l_v3At.x, l_v3At.y, l_v3At.z, l_fTurn + (l_fnR(l_iK, l_uKind + 50u) - 0.5f) * 24.0f, l_fSize});
        };
        const float l_fTop = m_fWall + (float)(f_At(m_vTall, l_v2C.x, l_v2C.y, '0') - '0') * 0.1f;
        if (!l_oHang.m_vPieces.empty() && l_fnR(0, AskHang) < l_oHang.m_fShare * l_fWild)
            l_fnPut(l_oHang, 0, AskHangKind, l_v3Mid + l_v3Along * ((l_fnR(0, AskHangAlong) - 0.5f) * 0.6f) + glm::vec3(0.0f, l_fTop + 0.05f, 0.0f) + l_v3Out * 0.06f, 0.75f + 0.5f * l_fnR(0, AskHangSize));
        const char l_cLevel = f_At(m_vLevels, l_v2C.x + l_v2O.x, l_v2C.y + l_v2O.y, '.');
        if (l_bOutside || l_cLevel == 'p' || l_cLevel == 'n') return;   // (the sea, a pool, a nook with its figure)
        const float l_fGround = l_cLevel == 'r' ? m_fRaised : 0.0f;
        if (!l_oClimb.m_vPieces.empty() && l_fnR(0, AskClimb) < l_oClimb.m_fShare * l_fWild)
            l_fnPut(l_oClimb, 0, AskClimbKind, l_v3Mid + l_v3Along * ((l_fnR(0, AskClimbAlong) - 0.5f) * 0.5f) + glm::vec3(0.0f, l_fGround, 0.0f) + l_v3Out * 0.04f, (0.75f + 0.3f * l_fnR(0, AskClimbSize)) * (l_fTop - l_fGround));
        for (int l_iK = 0; l_iK < l_iEach && !l_oFeet.m_vPieces.empty(); l_iK++)
            if (l_fnR(l_iK, AskFoot) < l_oFeet.m_fShare * l_fWild) {
                const float l_fAlong = ((float)l_iK + 0.2f + 0.6f * l_fnR(l_iK, AskFootAlong)) / (float)l_iEach - 0.5f;
                l_fnPut(l_oFeet, l_iK, AskFootKind, l_v3Mid + l_v3Along * l_fAlong + l_v3Out * 0.03f + glm::vec3(0.0f, l_fGround, 0.0f), 0.65f + 0.5f * l_fnR(l_iK, AskFootSize));
            }
    }

    const std::vector<glm::ivec2>& m_vBare;
    std::vector<std::string> m_vRows, m_vLevels, m_vTall;
    float m_fWall = 1.0f, m_fRaised = 0.0f;
    uint32_t m_uSeed = 17u;
    int m_iW = 0;
    nlohmann::json m_jOut = nlohmann::json::object();
};

}  // namespace

nlohmann::json f_GrowOnWalls(const nlohmann::json& l_jGrowth, const nlohmann::json& l_jFloor, const std::vector<glm::ivec2>& l_vBare) {
    return l_jGrowth.is_object() && l_jFloor.contains(field::g_pszWalls) ? cGrower(l_jFloor, l_vBare).f_Grow(l_jGrowth) : nlohmann::json::object();
}

}  // namespace toms
