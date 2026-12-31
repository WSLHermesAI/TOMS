// town_plan.cpp -- see town_plan.h.
#include "town_plan.h"

#include "field_keys.h"
#include "work_names.h"
#include "hero_mover.h"   // cHeroMover::f_PlanPath: the way over a grid

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace toms {
namespace {

glm::vec2 f_Vec2(const nlohmann::json& l_jIn, const char* l_pszKey, const glm::vec2& l_v2Else = glm::vec2(0.0f)) {
    const auto l_itV = l_jIn.find(l_pszKey);
    if (l_itV == l_jIn.end() || !l_itV->is_array() || l_itV->size() != 2) return l_v2Else;
    return glm::vec2((*l_itV)[0].get<float>(), (*l_itV)[1].get<float>());
}

}  // namespace

bool cTownPlan::f_Stands(const nlohmann::json& l_jPiece, int l_iPeople) {
    return l_iPeople >= l_jPiece.value(field::g_pszPeople, 0) && l_iPeople < l_jPiece.value(field::g_pszUntil, 1 << 20);
}

int cTownPlan::f_Stage(const nlohmann::json& l_jFile, int l_iPeople) {
    int l_iLast = 0;
    for (const char* l_pszList : {field::g_pszSizes, field::g_pszPlots, field::g_pszGround, field::g_pszProps}) {
        const auto l_itL = l_jFile.find(l_pszList);
        if (l_itL == l_jFile.end()) continue;
        for (const nlohmann::json& l_jP : *l_itL) if (f_Stands(l_jP, l_iPeople)) l_iLast = std::max(l_iLast, l_jP.value(field::g_pszPeople, 0));
    }
    return l_iLast;
}

bool cTownPlan::f_Load(const nlohmann::json& l_jFile, int l_iPeople) {
    m_vPlots.clear();
    m_vAreas.clear();
    m_vRoads.clear();
    m_vRound.clear();
    m_v2From = m_v2Size = glm::vec2(0.0f);
    if (!l_jFile.is_object()) return false;
    const nlohmann::json l_jSizes = l_jFile.value(field::g_pszSizes, nlohmann::json::array());
    for (const nlohmann::json& l_jS : l_jSizes) {   // the last one that fits
        if (!f_Stands(l_jS, l_iPeople)) continue;
        m_v2From = f_Vec2(l_jS, field::g_pszFrom);
        m_v2Size = f_Vec2(l_jS, field::g_pszTo) - m_v2From;
    }
    const nlohmann::json l_jGround = l_jFile.value(field::g_pszGround, nlohmann::json::array());
    for (const nlohmann::json& l_jG : l_jGround) {
        if (!l_jG.value(field::g_pszRoad, false) || !f_Stands(l_jG, l_iPeople)) continue;
        const glm::vec2 l_v2At = f_Vec2(l_jG, field::g_pszAt);
        m_vRoads.push_back(glm::vec4(l_v2At, l_v2At + f_Vec2(l_jG, field::g_pszSize)));
    }
    const nlohmann::json l_jAreas = l_jFile.value(field::g_pszAreas, nlohmann::json::array());
    for (const nlohmann::json& l_jA : l_jAreas)
        if (f_Stands(l_jA, l_iPeople)) m_vAreas.push_back({l_jA.value(field::g_pszName, std::string()), f_Vec2(l_jA, field::g_pszAt), f_Vec2(l_jA, field::g_pszSize) * 0.5f, l_jA.value(field::g_pszRadius, 0.0f)});
    const nlohmann::json l_jModels = l_jFile.value(field::g_pszModels, nlohmann::json::object());
    const nlohmann::json l_jProps = l_jFile.value(field::g_pszProps, nlohmann::json::array());
    for (const nlohmann::json& l_jP : l_jProps) {   // a prop whose model is "solid" (its radius) is walked round
        const float l_fSolid = l_jModels.value(l_jP.value(field::g_pszModel, std::string()), nlohmann::json::object()).value(field::g_pszSolid, 0.0f) * l_jP.value(field::g_pszScale, 1.0f);
        if (l_fSolid > 0.0f && f_Stands(l_jP, l_iPeople)) m_vRound.push_back(glm::vec3(f_Vec2(l_jP, field::g_pszAt), l_fSolid));
    }
    const nlohmann::json l_jTrunks = l_jFile.value(field::g_pszTerrain, nlohmann::json::object()).value(field::g_pszWoods, nlohmann::json::object()).value(field::g_pszSolid, nlohmann::json::object());
    const nlohmann::json l_jTrees = l_jFile.value(field::g_pszTrees, nlohmann::json::array());
    for (const nlohmann::json& l_jT : l_jTrees) {   // a trunk is walked round, its crown not
        const float l_fSolid = l_jTrunks.value(l_jT.value(field::g_pszKind, std::string()), 0.0f) * l_jT.value(field::g_pszScale, 1.0f);
        if (l_fSolid > 0.0f && f_Stands(l_jT, l_iPeople)) m_vRound.push_back(glm::vec3(f_Vec2(l_jT, field::g_pszAt), l_fSolid));
    }
    m_v2Start = f_Vec2(l_jFile, field::g_pszStart, f_Middle());
    const nlohmann::json l_jPlots = l_jFile.value(field::g_pszPlots, nlohmann::json::array());
    for (const nlohmann::json& l_jP : l_jPlots) {
        if (!f_Stands(l_jP, l_iPeople)) continue;
        sTownPlot l_oP;
        l_oP.m_strId = l_jP.value(field::g_pszId, std::string());
        l_oP.m_strName = l_jP.value(field::g_pszName, std::string());
        l_oP.m_strAct = l_jP.value(field::g_pszAct, std::string());
        l_oP.m_v2At = f_Vec2(l_jP, field::g_pszAt);
        l_oP.m_v2Block = f_Vec2(l_jP, field::g_pszBlock);
        l_oP.m_v2Door = f_Vec2(l_jP, field::g_pszDoor, l_oP.m_v2At + glm::vec2(0.0f, l_oP.m_v2Block.y * 0.5f + 0.8f));
        l_oP.m_fHeight = l_jP.value(field::g_pszHeight, 4.0f);
        l_oP.m_bBuilt = l_jP.value(field::g_pszBuilt, true);
        m_vPlots.push_back(std::move(l_oP));
    }
    return f_Loaded();
}

nlohmann::json cTownPlan::f_Terrain(const nlohmann::json& l_jFile, int l_iPeople) const {
    nlohmann::json l_jT = l_jFile.value(field::g_pszTerrain, nlohmann::json::object());
    nlohmann::json l_jTrees = nlohmann::json::array(), l_jRoads = nlohmann::json::array(), l_jBlocks = nlohmann::json::array(), l_jRound = nlohmann::json::array();
    const nlohmann::json l_jGround = l_jFile.value(field::g_pszGround, nlohmann::json::array());
    for (const nlohmann::json& l_jG : l_jGround) if (f_Stands(l_jG, l_iPeople)) l_jRoads.push_back(l_jG);
    const nlohmann::json l_jAllTrees = l_jFile.value(field::g_pszTrees, nlohmann::json::array());
    for (const nlohmann::json& l_jP : l_jAllTrees) if (f_Stands(l_jP, l_iPeople)) l_jTrees.push_back(l_jP);
    for (const sTownPlot& l_oP : m_vPlots) {
        const glm::vec2 l_v2A = l_oP.m_v2At - l_oP.m_v2Block * 0.5f, l_v2B = l_oP.m_v2At + l_oP.m_v2Block * 0.5f;
        if (l_oP.m_v2Block.x > 0.0f) l_jBlocks.push_back({l_v2A.x, l_v2A.y, l_v2B.x, l_v2B.y});
    }
    for (const glm::vec3& l_v3R : m_vRound) l_jRound.push_back({l_v3R.x, l_v3R.y, l_v3R.z});
    l_jT[field::g_pszGround] = std::move(l_jRoads);
    l_jT[field::g_pszTrees] = std::move(l_jTrees);
    l_jT[field::g_pszBlocks] = std::move(l_jBlocks);
    l_jT[field::g_pszRound] = std::move(l_jRound);
    return l_jT;
}

bool cTownPlan::f_IsRoad(const glm::vec2& l_v2At) const {
    for (const glm::vec4& l_v4R : m_vRoads) if (l_v2At.x >= l_v4R.x && l_v2At.y >= l_v4R.y && l_v2At.x <= l_v4R.z && l_v2At.y <= l_v4R.w) return true;
    return false;
}

bool cTownPlan::f_Free(const glm::vec2& l_v2At) const {
    const glm::vec2 l_v2In = l_v2At - m_v2From;
    if (l_v2In.x < m_fBody || l_v2In.y < m_fBody || l_v2In.x > m_v2Size.x - m_fBody || l_v2In.y > m_v2Size.y - m_fBody) return false;
    for (const glm::vec3& l_v3R : m_vRound) if (glm::length(l_v2At - glm::vec2(l_v3R)) < l_v3R.z + m_fBody) return false;
    for (const sTownPlot& l_oP : m_vPlots) {
        if (l_oP.m_v2Block.x <= 0.0f || l_oP.m_v2Block.y <= 0.0f) continue;
        const glm::vec2 l_v2Out = glm::max(glm::abs(l_v2At - l_oP.m_v2At) - l_oP.m_v2Block * 0.5f, glm::vec2(0.0f));
        if (glm::dot(l_v2Out, l_v2Out) < m_fBody * m_fBody) return false;
    }
    return true;
}

glm::vec2 cTownPlan::f_Walk(const glm::vec2& l_v2From, const glm::vec2& l_v2Step) const {
    glm::vec2 l_v2At = l_v2From;
    const int l_iParts = std::max(1, (int)std::ceil(glm::length(l_v2Step) / (m_fBody * 0.5f)));   // (a long frame passes no wall)
    const glm::vec2 l_v2Part = l_v2Step / (float)l_iParts;
    for (int l_iI = 0; l_iI < l_iParts; l_iI++) {
        if (f_Free(l_v2At + l_v2Part)) l_v2At += l_v2Part;
        else if (f_Free(l_v2At + glm::vec2(l_v2Part.x, 0.0f))) l_v2At.x += l_v2Part.x;
        else if (f_Free(l_v2At + glm::vec2(0.0f, l_v2Part.y))) l_v2At.y += l_v2Part.y;
        else break;
    }
    return l_v2At;
}

bool cTownPlan::f_LineFree(const glm::vec2& l_v2A, const glm::vec2& l_v2B) const {
    const int l_iParts = std::max(1, (int)std::ceil(glm::length(l_v2B - l_v2A) / 0.15f));
    for (int l_iI = 0; l_iI <= l_iParts; l_iI++)
        if (!f_Free(glm::mix(l_v2A, l_v2B, (float)l_iI / (float)l_iParts))) return false;
    return true;
}

std::vector<glm::vec2> cTownPlan::f_Way(const glm::vec2& l_v2From, const glm::vec2& l_v2To) const {
    if (!f_Loaded() || !f_Free(l_v2To)) return {};
    if (f_LineFree(l_v2From, l_v2To)) return {l_v2To};
    // over a grid of half metres, then only the corners that are needed
    constexpr float l_fCell = 0.5f;
    const glm::vec2 l_v2A = l_v2From - m_v2From, l_v2B = l_v2To - m_v2From;
    auto l_fnMid = [l_fCell, this](int l_iX, int l_iY) { return m_v2From + glm::vec2((float)l_iX + 0.5f, (float)l_iY + 0.5f) * l_fCell; };
    sMoveGrid l_oG;
    l_oG.m_iWidth = (int)(m_v2Size.x / l_fCell);
    l_oG.m_iHeight = (int)(m_v2Size.y / l_fCell);
    l_oG.m_iHeroX = std::clamp((int)(l_v2A.x / l_fCell), 0, l_oG.m_iWidth - 1);
    l_oG.m_iHeroY = std::clamp((int)(l_v2A.y / l_fCell), 0, l_oG.m_iHeight - 1);
    l_oG.m_bEightWay = true;
    l_oG.m_fnWall = [](int, int) { return false; };
    l_oG.m_fnPassable = [&](int l_iX, int l_iY) { return f_Free(l_fnMid(l_iX, l_iY)); };
    std::vector<std::pair<int, int>> l_vCells;
    if (!cHeroMover::f_PlanPath(l_oG, std::clamp((int)(l_v2B.x / l_fCell), 0, l_oG.m_iWidth - 1), std::clamp((int)(l_v2B.y / l_fCell), 0, l_oG.m_iHeight - 1), l_vCells)) return {};
    std::vector<glm::vec2> l_vAll;
    for (const std::pair<int, int>& l_oC : l_vCells) l_vAll.push_back(l_fnMid(l_oC.first, l_oC.second));
    l_vAll.push_back(l_v2To);
    std::vector<glm::vec2> l_vWay;
    glm::vec2 l_v2At = l_v2From;
    for (size_t l_nI = 0; l_nI < l_vAll.size();) {
        size_t l_nFar = l_nI;
        for (size_t l_nK = l_nI; l_nK < l_vAll.size(); l_nK++) if (f_LineFree(l_v2At, l_vAll[l_nK])) l_nFar = l_nK;
        l_v2At = l_vAll[l_nFar];
        l_vWay.push_back(l_v2At);
        l_nI = l_nFar + 1;
    }
    return l_vWay;
}

int cTownPlan::f_DoorNear(const glm::vec2& l_v2At) const {
    int l_iBest = -1;
    float l_fBest = m_fDoorNear;
    for (size_t l_nI = 0; l_nI < m_vPlots.size(); l_nI++) {
        const float l_fFar = glm::length(m_vPlots[l_nI].m_v2Door - l_v2At);
        if (!m_vPlots[l_nI].m_strAct.empty() && l_fFar < l_fBest) { l_fBest = l_fFar; l_iBest = (int)l_nI; }
    }
    return l_iBest;
}

int cTownPlan::f_Hit(const glm::vec3& l_v3Eye, const glm::vec3& l_v3Dir, float& l_fAt) const {
    int l_iBest = -1;
    for (size_t l_nI = 0; l_nI < m_vPlots.size(); l_nI++) {
        const sTownPlot& l_oP = m_vPlots[l_nI];
        if (l_oP.m_v2Block.x <= 0.0f || l_oP.m_v2Block.y <= 0.0f) continue;
        const glm::vec3 l_v3Min(l_oP.m_v2At.x - l_oP.m_v2Block.x * 0.5f, 0.0f, l_oP.m_v2At.y - l_oP.m_v2Block.y * 0.5f);
        const glm::vec3 l_v3Max(l_oP.m_v2At.x + l_oP.m_v2Block.x * 0.5f, l_oP.m_fHeight, l_oP.m_v2At.y + l_oP.m_v2Block.y * 0.5f);
        float l_fIn = 0.0f, l_fOut = 1e9f;
        for (int l_iA = 0; l_iA < 3 && l_fIn <= l_fOut; l_iA++) {
            if (std::fabs(l_v3Dir[l_iA]) < 1e-6f) {
                if (l_v3Eye[l_iA] < l_v3Min[l_iA] || l_v3Eye[l_iA] > l_v3Max[l_iA]) l_fOut = -1.0f;
                continue;
            }
            const float l_fA = (l_v3Min[l_iA] - l_v3Eye[l_iA]) / l_v3Dir[l_iA], l_fB = (l_v3Max[l_iA] - l_v3Eye[l_iA]) / l_v3Dir[l_iA];
            const float l_fNear = l_fA < l_fB ? l_fA : l_fB, l_fFar = l_fA < l_fB ? l_fB : l_fA;
            if (l_fNear > l_fIn) l_fIn = l_fNear;
            if (l_fFar < l_fOut) l_fOut = l_fFar;
        }
        if (l_fIn > l_fOut || (l_iBest >= 0 && l_fIn >= l_fAt)) continue;
        l_iBest = (int)l_nI;
        l_fAt = l_fIn;
    }
    return l_iBest;
}

float cTownPlan::f_Clear(const glm::vec3& l_v3From, const glm::vec3& l_v3To) const {
    float l_fAt = 1.0f;
    return f_Hit(l_v3From, l_v3To - l_v3From, l_fAt) >= 0 && l_fAt < 1.0f ? l_fAt : 1.0f;
}

}  // namespace toms
