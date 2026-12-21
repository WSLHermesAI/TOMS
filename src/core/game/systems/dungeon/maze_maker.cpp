// maze_maker.cpp -- see maze_maker.h.
#include "maze_maker.h"

#include "field_keys.h"   // toms::field
#include "game_names.h"   // toms::maze, toms::room_shape
#include "maze_maker/maze_grid.h"

#include <json.hpp>

#include <algorithm>
#include <cstdlib>

namespace toms {
namespace {

eRoomShape f_RoomShape(const std::string& l_strK) {
    if (l_strK == room_shape::g_pszRound) return eRoomShape::Round;
    if (l_strK == room_shape::g_pszDiamond) return eRoomShape::Diamond;
    if (l_strK == room_shape::g_pszCross) return eRoomShape::Cross;
    return eRoomShape::Cut;
}

// What is left apart from the biggest open region is closed (every open tile can be walked to), and the maze's rows are written.
// Its regions as they were; none: nothing is open
std::vector<std::vector<int>> f_Settle(sMazeGrid& l_oG, sMaze& l_oM) {
    std::vector<std::vector<int>> l_vRegions = l_oG.f_Regions();
    l_oM.m_vRows.clear();
    if (l_vRegions.empty()) return l_vRegions;
    for (size_t l_nR = 1; l_nR < l_vRegions.size(); l_nR++) for (int l_iT : l_vRegions[l_nR]) l_oG.m_vOpen[(size_t)l_iT] = 0;
    l_oM.m_iOpen = (int)l_vRegions[0].size();
    for (int l_iY = 0; l_iY < l_oM.m_iHeight; l_iY++) {
        std::string l_strRow;
        for (int l_iX = 0; l_iX < l_oM.m_iWidth; l_iX++) l_strRow += l_oG.f_Is(l_iX, l_iY) ? '.' : '#';
        l_oM.m_vRows.push_back(std::move(l_strRow));
    }
    return l_vRegions;
}

// The places for the stairs, the packs and the treasure: open all round, so a stair never closes a way
std::vector<std::pair<int, int>> f_Places(const sMazeGrid& l_oG, const std::vector<sMazeRoom>& l_vRooms, const std::vector<int>& l_vOpen, bool l_bCave, sMazeRandom& l_oRnd) {
    std::vector<std::pair<int, int>> l_vOut;
    for (const sMazeRoom& l_oR : l_vRooms) {
        const int l_iX = (l_oR.m_iX + sMazeGrid::m_iOne / 2) / sMazeGrid::m_iOne, l_iY = (l_oR.m_iY + sMazeGrid::m_iOne / 2) / sMazeGrid::m_iOne;
        if (l_oG.f_Clear3x3(l_iX, l_iY)) l_vOut.emplace_back(l_iX, l_iY);
    }
    for (int l_iK = 0; l_bCave && l_iK < 600 && l_vOut.size() < 16; l_iK++) {   // a cave: spread over it, 6 tiles apart
        const int l_iT = l_vOpen[(size_t)l_oRnd.f_Range(0, (int)l_vOpen.size() - 1)], l_iX = l_iT % l_oG.m_iW, l_iY = l_iT / l_oG.m_iW;
        const bool l_bApart = std::all_of(l_vOut.begin(), l_vOut.end(), [&](const std::pair<int, int>& l_pairP) {
            return std::abs(l_pairP.first - l_iX) >= 6 || std::abs(l_pairP.second - l_iY) >= 6;
        });
        if (l_bApart && l_oG.f_Clear3x3(l_iX, l_iY)) l_vOut.emplace_back(l_iX, l_iY);
    }
    return l_vOut;
}

// The place farthest from one, and the steps to it
std::pair<int, int> f_Farthest(const sMaze& l_oM, const std::pair<int, int>& l_pairFrom, int& l_iSteps) {
    const std::vector<int> l_vD = cMazeMaker::f_Steps(l_oM, l_pairFrom.first, l_pairFrom.second);
    std::pair<int, int> l_pairBest = l_pairFrom;
    l_iSteps = 0;
    for (const std::pair<int, int>& l_pairP : l_oM.m_vRooms) {
        const int l_iD = l_vD[(size_t)l_pairP.second * (size_t)l_oM.m_iWidth + (size_t)l_pairP.first];
        if (l_iD > l_iSteps) { l_iSteps = l_iD; l_pairBest = l_pairP; }
    }
    return l_pairBest;
}

}  // namespace

sMazeSpan f_MazeSpan(const nlohmann::json& l_jS, const char* l_pszKey, sMazeSpan l_oElse) {
    const nlohmann::json l_jV = l_jS.value(l_pszKey, nlohmann::json());
    if (l_jV.is_number()) return {l_jV.get<int>(), l_jV.get<int>()};
    if (l_jV.is_array() && l_jV.size() == 2 && l_jV[0].is_number() && l_jV[1].is_number()) return {l_jV[0].get<int>(), l_jV[1].get<int>()};
    return l_oElse;
}

bool cMazeMaker::f_Load(const nlohmann::json& l_jDungeon) {
    m_vShapes.clear();
    m_vNames.clear();
    m_oRules = sMazeRules{};
    m_strView = "{}";
    if (!l_jDungeon.is_object()) return false;
    const nlohmann::json l_jR = l_jDungeon.value(field::g_pszRules, nlohmann::json::object());
    m_oRules.m_iMinSteps = l_jR.value(field::g_pszMinSteps, m_oRules.m_iMinSteps);
    m_oRules.m_fOpenMin = l_jR.value(field::g_pszOpenMin, m_oRules.m_fOpenMin);
    m_oRules.m_fOpenMax = l_jR.value(field::g_pszOpenMax, m_oRules.m_fOpenMax);
    m_oRules.m_iTries = std::max(1, l_jR.value(field::g_pszTries, m_oRules.m_iTries));
    m_strView = l_jDungeon.value(field::g_pszView, nlohmann::json::object()).dump();
    const nlohmann::json l_jShapes = l_jDungeon.value(field::g_pszShapes, nlohmann::json::array());
    for (const nlohmann::json& l_jS : l_jShapes) {
        if (!l_jS.is_object()) continue;
        sMazeShape l_oS;
        l_oS.m_strId = l_jS.value(field::g_pszId, std::string());
        l_oS.m_eType = l_jS.value(field::g_pszType, std::string(maze::g_pszRooms)) == maze::g_pszCave ? eMazeType::Cave : eMazeType::Rooms;
        const sMazeSpan l_oSize = f_MazeSpan(l_jS, field::g_pszSize, {l_oS.m_iWidth, l_oS.m_iHeight});
        l_oS.m_iWidth = l_oSize.m_iLow;
        l_oS.m_iHeight = l_oSize.m_iHigh;
        l_oS.m_oRooms = f_MazeSpan(l_jS, field::g_pszRooms, l_oS.m_oRooms);
        l_oS.m_oRoomSize = f_MazeSpan(l_jS, field::g_pszRoomSize, l_oS.m_oRoomSize);
        const nlohmann::json l_jKinds = l_jS.value(field::g_pszRoomShapes, nlohmann::json());
        if (l_jKinds.is_array()) {
            l_oS.m_vRoomShapes.clear();
            for (const nlohmann::json& l_jK : l_jKinds) if (l_jK.is_string()) l_oS.m_vRoomShapes.push_back(f_RoomShape(l_jK.get<std::string>()));
        }
        l_oS.m_fPassageWidth = l_jS.value(field::g_pszPassageWidth, l_oS.m_fPassageWidth);
        l_oS.m_fWander = l_jS.value(field::g_pszWander, l_oS.m_fWander);
        l_oS.m_iLoops = l_jS.value(field::g_pszLoops, l_oS.m_iLoops);
        l_oS.m_fRock = l_jS.value(field::g_pszRock, l_oS.m_fRock);
        l_oS.m_iSmooth = l_jS.value(field::g_pszSmooth, l_oS.m_iSmooth);
        l_oS.m_strLook = l_jS.value(field::g_pszLook, std::string());
        m_vNames.push_back(l_jS.value(field::g_pszName, nlohmann::json(l_oS.m_strId)).dump());
        m_vShapes.push_back(std::move(l_oS));
    }
    return !m_vShapes.empty();
}

const sMazeShape* cMazeMaker::f_Find(const std::string& l_strId) const {
    for (const sMazeShape& l_oS : m_vShapes) if (l_oS.m_strId == l_strId) return &l_oS;
    return nullptr;
}

std::vector<int> cMazeMaker::f_Steps(const sMaze& l_oM, int l_iX, int l_iY) {
    std::vector<int> l_vD((size_t)l_oM.m_iWidth * (size_t)l_oM.m_iHeight, -1);
    if (!l_oM.f_Open(l_iX, l_iY)) return l_vD;
    std::vector<int> l_vQueue{l_iY * l_oM.m_iWidth + l_iX};
    l_vD[(size_t)l_vQueue[0]] = 0;
    for (size_t l_nI = 0; l_nI < l_vQueue.size(); l_nI++) {
        const int l_iAt = l_vQueue[l_nI], l_iCx = l_iAt % l_oM.m_iWidth, l_iCy = l_iAt / l_oM.m_iWidth;
        for (int l_iDy = -1; l_iDy <= 1; l_iDy++)
            for (int l_iDx = -1; l_iDx <= 1; l_iDx++) {
                if ((l_iDx == 0 && l_iDy == 0) || !l_oM.f_Open(l_iCx + l_iDx, l_iCy + l_iDy)) continue;
                if (l_iDx != 0 && l_iDy != 0 && !(l_oM.f_Open(l_iCx + l_iDx, l_iCy) && l_oM.f_Open(l_iCx, l_iCy + l_iDy))) continue;
                const int l_iN = (l_iCy + l_iDy) * l_oM.m_iWidth + l_iCx + l_iDx;
                if (l_vD[(size_t)l_iN] >= 0) continue;
                l_vD[(size_t)l_iN] = l_vD[(size_t)l_iAt] + 1;
                l_vQueue.push_back(l_iN);
            }
    }
    return l_vD;
}

sMaze cMazeMaker::f_Make(const sMazeShape& l_oShape, uint32_t l_uSeed) const {
    const bool l_bCave = l_oShape.m_eType == eMazeType::Cave;
    sMaze l_oM;
    for (int l_iTry = 0; l_iTry < m_oRules.m_iTries; l_iTry++) {
        l_oM = sMaze{};
        l_oM.m_uSeed = l_uSeed;
        l_oM.m_iTries = l_iTry + 1;
        l_oM.m_iWidth = std::clamp(l_oShape.m_iWidth, 24, 128);
        l_oM.m_iHeight = std::clamp(l_oShape.m_iHeight, 24, 128);
        sMazeRandom l_oRnd(l_uSeed + (uint32_t)l_iTry * 2654435761u);
        sMazeGrid l_oG(l_oM.m_iWidth, l_oM.m_iHeight);
        std::vector<sMazeRoom> l_vRooms;
        if (l_bCave) l_oG.f_MakeCave(l_oShape, l_oRnd);
        else l_oG.f_MakeRooms(l_oShape, l_oRnd, l_vRooms);
        l_oG.f_Tidy();
        const std::vector<std::vector<int>> l_vRegions = f_Settle(l_oG, l_oM);
        if (l_vRegions.empty()) { l_oM.m_strWhy = "nothing is open"; continue; }
        l_oM.m_vRooms = f_Places(l_oG, l_vRooms, l_vRegions[0], l_bCave, l_oRnd);
        if (l_oM.m_vRooms.size() < 2) { l_oM.m_strWhy = "no two places for the stairs"; continue; }
        // the way back and the way up: the farthest place from one, then the farthest from that
        int l_iFar = 0;
        const std::pair<int, int> l_pairDown = f_Farthest(l_oM, l_oM.m_vRooms[0], l_iFar), l_pairUp = f_Farthest(l_oM, l_pairDown, l_oM.m_iSteps);
        if (l_oShape.m_iHall > 0) {   // the boss's hall: more ground opens, so the way there is measured again
            l_oG.f_Round(l_pairUp.first, l_pairUp.second, l_oShape.m_iHall);
            l_oG.f_Tidy();
            f_Settle(l_oG, l_oM);
            l_oM.m_iHall = l_oShape.m_iHall;
            l_oM.m_iSteps = std::max(0, f_Steps(l_oM, l_pairDown.first, l_pairDown.second)[(size_t)l_pairUp.second * (size_t)l_oM.m_iWidth + (size_t)l_pairUp.first]);
        }
        if (l_oM.m_iSteps < m_oRules.m_iMinSteps) { l_oM.m_strWhy = "the way up is only " + std::to_string(l_oM.m_iSteps) + " steps away"; continue; }
        const float l_fOpen = (float)l_oM.m_iOpen / (float)(l_oM.m_iWidth * l_oM.m_iHeight);
        if (l_fOpen < m_oRules.m_fOpenMin || l_fOpen > m_oRules.m_fOpenMax) { l_oM.m_strWhy = std::to_string((int)(l_fOpen * 100.0f)) + "% of the map is open"; continue; }
        l_oM.m_iUpX = l_pairUp.first; l_oM.m_iUpY = l_pairUp.second;
        l_oM.m_iStartX = l_pairDown.first; l_oM.m_iStartY = l_pairDown.second + 1;   // he stands in front of the stair he came by
        l_oM.m_vRows[(size_t)l_pairDown.second][(size_t)l_pairDown.first] = 'D';
        l_oM.m_vRows[(size_t)l_oM.m_iUpY][(size_t)l_oM.m_iUpX] = 'U';
        l_oM.m_vRows[(size_t)l_oM.m_iStartY][(size_t)l_oM.m_iStartX] = '@';
        l_oM.m_bOk = true;
        return l_oM;
    }
    return l_oM;
}

nlohmann::json cMazeMaker::f_ToStage(const sMaze& l_oM, const sMazeShape& l_oShape, const sMazeStage& l_oStage) const {
    nlohmann::json l_jName = l_oShape.m_strId;
    for (size_t l_nI = 0; l_nI < m_vShapes.size(); l_nI++) if (m_vShapes[l_nI].m_strId == l_oShape.m_strId) l_jName = nlohmann::json::parse(m_vNames[l_nI]);
    auto l_fnLink = [](const std::string& l_strTo) { return l_strTo.empty() ? nlohmann::json(nullptr) : nlohmann::json(l_strTo); };
    nlohmann::json l_jS = nlohmann::json::object();
    l_jS[field::g_pszId] = l_oStage.m_strId;
    l_jS[field::g_pszName] = l_jName;
    l_jS[field::g_pszSubtitle] = "";
    l_jS[field::g_pszIndex] = 0;
    l_jS[field::g_pszWidth] = l_oM.m_iWidth;
    l_jS[field::g_pszHeight] = l_oM.m_iHeight;
    l_jS[field::g_pszTiles] = l_oM.m_vRows;
    l_jS[field::g_pszLegend] = {{"U", field::g_pszStairsUp}, {"D", field::g_pszStairsDown}, {"@", maze::g_pszPlayerStart}};   // name-ok (the map's letters)
    l_jS[field::g_pszConnect] = {{field::g_pszUp, l_fnLink(l_oStage.m_strUp)}, {field::g_pszDown, l_fnLink(l_oStage.m_strDown)}};
    l_jS[field::g_pszStoryNote] = "";
    l_jS[field::g_pszTheme] = l_oShape.m_strLook;
    l_jS[field::g_pszSeed] = l_oM.m_uSeed;
    l_jS[field::g_pszView] = nlohmann::json::parse(m_strView);
    if (l_oStage.m_bTest) l_jS[field::g_pszTest] = true;
    return l_jS;
}

}  // namespace toms
