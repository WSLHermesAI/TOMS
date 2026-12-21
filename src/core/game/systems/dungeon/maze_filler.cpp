// maze_filler.cpp -- see maze_filler.h.
#include "maze_filler.h"

#include "field_keys.h"
#include "game_names.h"
#include "maze_filler/maze_places.h"
#include "maze_maker/maze_grid.h"   // sMazeRandom

#include <json.hpp>

#include <algorithm>
#include <map>

namespace toms {
namespace {

constexpr int g_iMostInFight = 4;                              // (battle_party.h g_iMaxFoes)
constexpr int g_iOnWay = 6;                                    // a detour of so many steps still counts as on the way
constexpr int g_iBossBefore = 2;                               // steps from the boss to the way up
constexpr const char* g_pszLetters = "acdefghijklmnopqstuvwxzABCEFGHIJKLMNOPQRSTVWXYZ";   // a tile letter for each kind of thing (y, b, r are doors; U, D the stairs)

std::vector<std::string> f_Names(const nlohmann::json& l_jFrom, const char* l_pszKey) {
    std::vector<std::string> l_vOut;
    if (l_jFrom.is_object() && l_jFrom.contains(l_pszKey) && l_jFrom[l_pszKey].is_array())
        for (const auto& l_jN : l_jFrom[l_pszKey]) if (l_jN.is_string()) l_vOut.push_back(l_jN.get<std::string>());
    return l_vOut;
}

sMazeChestRules f_ChestRules(const nlohmann::json& l_jC) {
    sMazeChestRules l_oR;
    if (!l_jC.is_object()) return l_oR;
    l_oR.m_oCount = f_MazeSpan(l_jC, field::g_pszCount, l_oR.m_oCount);
    l_oR.m_iOffWay = l_jC.value(field::g_pszOffWay, l_oR.m_iOffWay);
    l_oR.m_iLevel = l_jC.value(field::g_pszLevel, l_oR.m_iLevel);
    l_oR.m_oGold = f_MazeSpan(l_jC, field::g_pszGold, l_oR.m_oGold);
    l_oR.m_vItems = f_Names(l_jC, field::g_pszItems);
    return l_oR;
}

std::string f_OneOf(const std::vector<std::string>& l_vFrom, sMazeRandom& l_oRnd) {
    return l_vFrom.empty() ? std::string() : l_vFrom[(size_t)l_oRnd.f_Range(0, (int)l_vFrom.size() - 1)];
}

sMazeChest f_MakeChest(const sMazeChestRules& l_oR, int l_iX, int l_iY, sMazeRandom& l_oRnd) {
    sMazeChest l_oC{l_iX, l_iY, l_oR.m_iLevel, 0, {}};
    l_oC.m_iGold = l_oRnd.f_Range(l_oR.m_oGold.m_iLow, l_oR.m_oGold.m_iHigh);
    l_oC.m_strItem = f_OneOf(l_oR.m_vItems, l_oRnd);
    return l_oC;
}

std::string f_TileKey(int l_iX, int l_iY) { return std::to_string(l_iX) + "," + std::to_string(l_iY); }

}  // namespace

int sMazeFill::f_Elites() const {
    return (int)std::count_if(m_vPacks.begin(), m_vPacks.end(), [](const sMazePack& l_oP) { return l_oP.m_iElite >= 0; });
}

cMazeFiller::cMazeFiller() : m_upNames(std::make_unique<nlohmann::json>(nlohmann::json::array())) {}
cMazeFiller::~cMazeFiller() = default;

void cMazeFiller::f_Load(const nlohmann::json& l_jDungeon) {
    m_oRules = sMazeFillRules{};
    *m_upNames = nlohmann::json::array();
    if (!l_jDungeon.is_object()) return;
    const auto l_fnPart = [&](const char* l_pszKey) { const nlohmann::json l_jP = l_jDungeon.value(l_pszKey, nlohmann::json::object()); return l_jP.is_object() ? l_jP : nlohmann::json::object(); };
    const nlohmann::json l_jP = l_fnPart(field::g_pszPacks);
    sMazePackRules& l_oP = m_oRules.m_oPacks;
    l_oP.m_oCount = f_MazeSpan(l_jP, field::g_pszCount, l_oP.m_oCount);
    l_oP.m_oSize = f_MazeSpan(l_jP, field::g_pszSize, l_oP.m_oSize);
    l_oP.m_oOnWay = f_MazeSpan(l_jP, field::g_pszOnWay, l_oP.m_oOnWay);
    l_oP.m_iFromStart = l_jP.value(field::g_pszFromStart, l_oP.m_iFromStart);
    l_oP.m_iApart = l_jP.value(field::g_pszApart, l_oP.m_iApart);
    l_oP.m_strBehavior = l_jP.value(field::g_pszBehavior, std::string());
    const nlohmann::json l_jE = l_fnPart(field::g_pszElites);
    sMazeEliteRules& l_oE = m_oRules.m_oElites;
    l_oE.m_oCount = f_MazeSpan(l_jE, field::g_pszCount, l_oE.m_oCount);
    l_oE.m_iOffWay = l_jE.value(field::g_pszOffWay, l_oE.m_iOffWay);
    l_oE.m_fHp = l_jE.value(field::g_pszHp, l_oE.m_fHp);
    l_oE.m_fAtk = l_jE.value(field::g_pszAtk, l_oE.m_fAtk);
    l_oE.m_fDef = l_jE.value(field::g_pszDef, l_oE.m_fDef);
    l_oE.m_fPay = l_jE.value(field::g_pszPay, l_oE.m_fPay);
    l_oE.m_vDrops = f_Names(l_jE, field::g_pszDrops);
    if (l_jE.contains(field::g_pszNames) && l_jE[field::g_pszNames].is_array()) *m_upNames = l_jE[field::g_pszNames];
    m_oRules.m_oChests = f_ChestRules(l_fnPart(field::g_pszChests));
    const nlohmann::json l_jR = l_fnPart(field::g_pszTreasureRoom);
    m_oRules.m_oRoom = f_MazeSpan(l_jR, field::g_pszCount, m_oRules.m_oRoom);
    m_oRules.m_strRoomKey = l_jR.value(field::g_pszKey, std::string());
    m_oRules.m_oRoomChests = f_ChestRules(l_jR.value(field::g_pszChests, nlohmann::json::object()));
    const nlohmann::json l_jS = l_fnPart(field::g_pszSpring), l_jN = l_fnPart(field::g_pszRunner), l_jJ = l_fnPart(field::g_pszJoin);
    m_oRules.m_oSpring = f_MazeSpan(l_jS, field::g_pszCount, m_oRules.m_oSpring);
    m_oRules.m_strSpring = l_jS.value(field::g_pszItem, std::string());
    m_oRules.m_oRunner = f_MazeSpan(l_jN, field::g_pszCount, m_oRules.m_oRunner);
    m_oRules.m_strRunner = l_jN.value(field::g_pszMonster, std::string());
    m_oRules.m_strRunnerBehavior = l_jN.value(field::g_pszBehavior, std::string());
    const nlohmann::json l_jV = l_fnPart(field::g_pszEvents);
    m_oRules.m_oEvent = f_MazeSpan(l_jV, field::g_pszCount, m_oRules.m_oEvent);
    m_oRules.m_vEvents = f_Names(l_jV, field::g_pszIds);
    m_oRules.m_iJoinSteps = l_jJ.value(field::g_pszSteps, m_oRules.m_iJoinSteps);
    m_oRules.m_iJoinMax = l_jJ.value(field::g_pszMax, m_oRules.m_iJoinMax);
}

sMazeFill cMazeFiller::f_Fill(sMaze& l_oM, const sMazeFillRules& l_oR, const std::vector<std::string>& l_vMonsters, uint32_t l_uSeed) const {
    sMazeFill l_oOut;
    if (!l_oM.m_bOk) return l_oOut;
    sMazeRandom l_oRnd(l_uSeed ^ 0x5eedf00du);   // its own numbers: the maze stays the same whatever stands on it
    cMazePlaces l_oPlaces(l_oM);                 // (as it is before the treasure room is cut: nothing else goes in there)
    int l_iX = 0, l_iY = 0;

    // the treasure room and its key, before the rest takes the places
    if (l_oRnd.f_Range(l_oR.m_oRoom.m_iLow, l_oR.m_oRoom.m_iHigh) > 0 && !l_oR.m_strRoomKey.empty()) {
        sMazeVault l_oV;
        if (f_CutVault(l_oM, l_oRnd, l_oV) && l_oPlaces.f_Take(l_oRnd, l_oR.m_oChests.m_iOffWay, -1, l_oR.m_oPacks.m_iFromStart, 2, l_iX, l_iY)) {
            l_oOut.m_bRoom = true;
            l_oOut.m_vThings.push_back({l_oV.m_iDoorX, l_oV.m_iDoorY, key_prefix::g_pszGate + l_oR.m_strRoomKey});
            l_oOut.m_vThings.push_back({l_iX, l_iY, key_prefix::g_pszItem + l_oR.m_strRoomKey});
            const int l_iChests = std::clamp(l_oRnd.f_Range(l_oR.m_oRoomChests.m_oCount.m_iLow, l_oR.m_oRoomChests.m_oCount.m_iHigh), 1, (int)l_oV.m_vChests.size());
            for (int l_iK = 0; l_iK < l_iChests; l_iK++) l_oOut.m_vChests.push_back(f_MakeChest(l_oR.m_oRoomChests, l_oV.m_vChests[(size_t)l_iK].first, l_oV.m_vChests[(size_t)l_iK].second, l_oRnd));
        }
    }
    for (int l_iK = l_oRnd.f_Range(l_oR.m_oChests.m_oCount.m_iLow, l_oR.m_oChests.m_oCount.m_iHigh); l_iK > 0; l_iK--)
        if (l_oPlaces.f_Take(l_oRnd, l_oR.m_oChests.m_iOffWay, -1, l_oR.m_oPacks.m_iFromStart, 4, l_iX, l_iY)) l_oOut.m_vChests.push_back(f_MakeChest(l_oR.m_oChests, l_iX, l_iY, l_oRnd));
    if (!l_oR.m_strSpring.empty() && l_oRnd.f_Range(l_oR.m_oSpring.m_iLow, l_oR.m_oSpring.m_iHigh) > 0 &&
        l_oPlaces.f_Take(l_oRnd, 0, -1, l_oR.m_oPacks.m_iFromStart, 2, l_iX, l_iY))
        l_oOut.m_vThings.push_back({l_iX, l_iY, key_prefix::g_pszItem + l_oR.m_strSpring});
    if (!l_oR.m_strBoss.empty() && l_oPlaces.f_TakeBeforeUp(g_iBossBefore, l_iX, l_iY)) {   // the boss, in its hall
        sMazePack l_oP;
        l_oP.m_iX = l_iX;
        l_oP.m_iY = l_iY;
        l_oP.m_bBoss = true;
        l_oP.m_vMonsters = {l_oR.m_strBoss};
        l_oP.m_vMonsters.insert(l_oP.m_vMonsters.end(), l_oR.m_vGuards.begin(), l_oR.m_vGuards.end());
        l_oOut.m_vPacks.push_back(std::move(l_oP));
    }

    // the monsters: the elites off the way, then the packs, some of them on it
    if (l_vMonsters.empty()) return l_oOut;
    const auto l_fnPack = [&](int l_iMost) {
        sMazePack l_oP;
        l_oP.m_iX = l_iX;
        l_oP.m_iY = l_iY;
        l_oP.m_strBehavior = l_oR.m_oPacks.m_strBehavior;
        const int l_iSize = std::clamp(l_iMost, 1, g_iMostInFight);
        for (int l_iK = 0; l_iK < l_iSize; l_iK++) l_oP.m_vMonsters.push_back(f_OneOf(l_vMonsters, l_oRnd));
        return l_oP;
    };
    const int l_iApart = std::max(1, l_oR.m_oPacks.m_iApart), l_iNames = std::max(1, (int)m_upNames->size()), l_iFirst = l_oRnd.f_Range(0, l_iNames - 1);
    l_oPlaces.f_Fresh();   // (packs keep apart from each other; a chest may be guarded)
    const int l_iElites = l_oRnd.f_Range(l_oR.m_oElites.m_oCount.m_iLow, l_oR.m_oElites.m_oCount.m_iHigh);
    for (int l_iK = 0; l_iK < l_iElites; l_iK++) {
        if (!l_oPlaces.f_Take(l_oRnd, l_oR.m_oElites.m_iOffWay, -1, l_oR.m_oPacks.m_iFromStart, l_iApart, l_iX, l_iY)) break;
        sMazePack l_oP = l_fnPack(l_oR.m_oPacks.m_oSize.m_iHigh);   // as many as a pack may be
        l_oP.m_iElite = (l_iFirst + l_iK) % l_iNames;
        l_oP.m_strDrop = f_OneOf(l_oR.m_oElites.m_vDrops, l_oRnd);
        l_oOut.m_vPacks.push_back(std::move(l_oP));
    }
    const int l_iWant = l_oRnd.f_Range(l_oR.m_oPacks.m_oCount.m_iLow, l_oR.m_oPacks.m_oCount.m_iHigh);
    const int l_iOnWay = std::min(l_iWant, l_oRnd.f_Range(l_oR.m_oPacks.m_oOnWay.m_iLow, l_oR.m_oPacks.m_oOnWay.m_iHigh));
    for (int l_iK = 0; l_iK < l_iWant; l_iK++) {
        if (!l_oPlaces.f_Take(l_oRnd, 0, l_iK < l_iOnWay ? g_iOnWay : -1, l_oR.m_oPacks.m_iFromStart, l_iApart, l_iX, l_iY)) break;
        l_oOut.m_vPacks.push_back(l_fnPack(l_oRnd.f_Range(l_oR.m_oPacks.m_oSize.m_iLow, l_oR.m_oPacks.m_oSize.m_iHigh)));
    }
    if (!l_oR.m_strRunner.empty() && l_oRnd.f_Range(l_oR.m_oRunner.m_iLow, l_oR.m_oRunner.m_iHigh) > 0 &&
        l_oPlaces.f_Take(l_oRnd, 0, -1, l_oR.m_oPacks.m_iFromStart, l_iApart, l_iX, l_iY)) {
        sMazePack l_oP;
        l_oP.m_iX = l_iX;
        l_oP.m_iY = l_iY;
        l_oP.m_vMonsters = {l_oR.m_strRunner};
        l_oP.m_strBehavior = l_oR.m_strRunnerBehavior;
        l_oOut.m_vPacks.push_back(std::move(l_oP));
    }
    // a story event, last: a floor with or without one has the same monsters for a seed
    if (!l_oR.m_vEvents.empty() && l_oRnd.f_Range(l_oR.m_oEvent.m_iLow, l_oR.m_oEvent.m_iHigh) > 0 &&
        l_oPlaces.f_Take(l_oRnd, 0, -1, l_oR.m_oPacks.m_iFromStart, 2, l_iX, l_iY))
        l_oOut.m_vThings.push_back({l_iX, l_iY, key_prefix::g_pszEventTile + f_OneOf(l_oR.m_vEvents, l_oRnd)});
    return l_oOut;
}

void cMazeFiller::f_AddTo(nlohmann::json& l_jStage, const sMazeFill& l_oFill, const sMazeFillRules& l_oR, uint32_t l_uSeed) const {
    std::vector<std::string> l_vRows = l_jStage.at(field::g_pszTiles).get<std::vector<std::string>>();
    std::map<std::string, char> l_mapLetter;
    const std::string l_strLetters = g_pszLetters;
    const auto l_fnPut = [&](int l_iX, int l_iY, const std::string& l_strKind) {   // its letter on the tile; false: no letter left for another kind
        if (!l_mapLetter.count(l_strKind)) {
            if (l_mapLetter.size() >= l_strLetters.size()) return false;
            const char l_cNew = l_strLetters[l_mapLetter.size()];
            l_mapLetter[l_strKind] = l_cNew;
            l_jStage[field::g_pszLegend][std::string(1, l_cNew)] = l_strKind;
        }
        l_vRows[(size_t)l_iY][(size_t)l_iX] = l_mapLetter[l_strKind];
        return true;
    };
    for (const sMazeThing& l_oT : l_oFill.m_vThings) l_fnPut(l_oT.m_iX, l_oT.m_iY, l_oT.m_strKind);
    for (const sMazePack& l_oP : l_oFill.m_vPacks) {
        if (l_oP.m_vMonsters.empty() || !l_fnPut(l_oP.m_iX, l_oP.m_iY, key_prefix::g_pszMonster + l_oP.m_vMonsters.front())) continue;
        nlohmann::json l_jO = nlohmann::json::object();
        if (l_oP.m_vMonsters.size() > 1) l_jO[l_oP.m_bBoss ? field::g_pszGauntlet : field::g_pszParty] = std::vector<std::string>(l_oP.m_vMonsters.begin() + 1, l_oP.m_vMonsters.end());
        if (!l_oP.m_strBehavior.empty()) l_jO[field::g_pszBehavior] = l_oP.m_strBehavior;
        if (l_oP.m_iElite >= 0) {
            const sMazeEliteRules& l_oE = l_oR.m_oElites;
            nlohmann::json l_jE = {{field::g_pszHp, l_oE.m_fHp}, {field::g_pszAtk, l_oE.m_fAtk}, {field::g_pszDef, l_oE.m_fDef}, {field::g_pszPay, l_oE.m_fPay}};
            if (l_oP.m_iElite < (int)m_upNames->size()) l_jE[field::g_pszName] = (*m_upNames)[(size_t)l_oP.m_iElite];
            if (!l_oP.m_strDrop.empty()) l_jE[field::g_pszDrop] = l_oP.m_strDrop;
            l_jO[field::g_pszElite] = std::move(l_jE);
        }
        l_jStage[field::g_pszObjects][f_TileKey(l_oP.m_iX, l_oP.m_iY)] = std::move(l_jO);
    }
    l_jStage[field::g_pszTiles] = l_vRows;
    for (size_t l_nI = 0; l_nI < l_oFill.m_vChests.size(); l_nI++) {   // (chest_book.h f_SetFloor; the seed in the id: another maze's opened chest is not this one's)
        const sMazeChest& l_oC = l_oFill.m_vChests[l_nI];
        nlohmann::json l_jC = {{field::g_pszAt, {l_oC.m_iX, l_oC.m_iY}}, {field::g_pszLevel, l_oC.m_iLevel}, {field::g_pszGold, l_oC.m_iGold}, {field::g_pszKeys, nlohmann::json::array()}, {field::g_pszItems, nlohmann::json::array()}};
        if (!l_oC.m_strItem.empty()) l_jC[field::g_pszItems].push_back({{field::g_pszItem, l_oC.m_strItem}, {field::g_pszCount, 1}});
        l_jStage[field::g_pszChests][l_jStage.value(field::g_pszId, std::string()) + "_" + std::to_string(l_uSeed) + "_" + std::to_string(l_nI)] = std::move(l_jC);
    }
    l_jStage[field::g_pszJoin] = {{field::g_pszSteps, l_oR.m_iJoinSteps}, {field::g_pszMax, l_oR.m_iJoinMax}};
}

}  // namespace toms
