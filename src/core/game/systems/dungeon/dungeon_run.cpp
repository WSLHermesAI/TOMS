// dungeon_run.cpp -- see dungeon_run.h.
#include "dungeon_run.h"

#include "climb_names.h"
#include "tower_names.h"
#include "field_keys.h"
#include "game_names.h"
#include "tower_state.h"

#include <json.hpp>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>

namespace toms {
namespace {

std::string f_Filled(std::string l_strText, const std::string& l_strToken, const std::string& l_strBy) {
    const size_t l_nAt = l_strText.find(l_strToken);
    return l_nAt == std::string::npos ? l_strText : l_strText.replace(l_nAt, l_strToken.size(), l_strBy);
}

}  // namespace

cDungeonRun::cDungeonRun() : m_upFloorName(std::make_unique<nlohmann::json>()), m_upStages(std::make_unique<nlohmann::json>(nlohmann::json::object())), m_upSavedClimb(std::make_unique<nlohmann::json>()) {}
cDungeonRun::~cDungeonRun() = default;

bool cDungeonRun::f_Load(const nlohmann::json& l_jDungeon) {
    m_vFloors.clear();
    const bool l_bShapes = m_oMaker.f_Load(l_jDungeon);
    m_oFiller.f_Load(l_jDungeon);
    const nlohmann::json l_jT = l_jDungeon.is_object() ? l_jDungeon.value(field::g_pszTower, nlohmann::json::object()) : nlohmann::json::object();
    m_iStamina = std::max(0, l_jT.value(field::g_pszStamina, 1));
    m_iHall = std::max(0, l_jT.value(field::g_pszHall, 6));
    *m_upFloorName = l_jT.value(field::g_pszFloorName, nlohmann::json());
    for (const nlohmann::json& l_jF : l_jT.value(field::g_pszFloors, nlohmann::json::array())) {
        if (!l_jF.is_object()) continue;
        sDungeonFloor l_oF;
        l_oF.m_strShape = l_jF.value(field::g_pszShape, std::string());
        l_oF.m_strLook = l_jF.value(field::g_pszLook, std::string());
        l_oF.m_mapName = l_jF.value(field::g_pszName, std::map<std::string, std::string>{});
        l_oF.m_iMonsters = std::max(1, l_jF.value(field::g_pszMonsters, 1));
        l_oF.m_fHpX = std::max(0.1f, l_jF.value(field::g_pszHpX, 1.0f));
        l_oF.m_fAtkX = std::max(0.1f, l_jF.value(field::g_pszAtkX, 1.0f));
        l_oF.m_fGoldX = std::max(0.0f, l_jF.value(field::g_pszGoldX, 1.0f));
        l_oF.m_strBoss = l_jF.value(field::g_pszBoss, std::string());
        l_oF.m_mapBossNumbers = l_jF.value(field::g_pszBossNumbers, std::map<std::string, int>{});
        l_oF.m_vGuards = l_jF.value(field::g_pszGuards, std::vector<std::string>{});
        if (m_oMaker.f_Find(l_oF.m_strShape)) m_vFloors.push_back(std::move(l_oF));
        else std::fprintf(stderr, "[dungeon] no shape \"%s\"\n", l_oF.m_strShape.c_str());
    }
    return l_bShapes && !m_vFloors.empty();
}

int cDungeonRun::f_FloorOf(const std::string& l_strId) {
    if (l_strId.size() < 3 || l_strId[0] != maze::g_cTowerFloor) return 0;
    if (!std::all_of(l_strId.begin() + 1, l_strId.end(), [](char l_cC) { return std::isdigit((unsigned char)l_cC) != 0; })) return 0;
    return std::atoi(l_strId.c_str() + 1);
}

std::string cDungeonRun::f_Id(int l_iFloor) {
    return std::string(1, maze::g_cTowerFloor) + (l_iFloor < 10 ? "0" : "") + std::to_string(l_iFloor);
}

std::vector<std::string> cDungeonRun::f_Ids(int l_iFrom) const {
    std::vector<std::string> l_vOut;
    for (int l_iN = std::max(1, l_iFrom); l_iN <= f_Floors(); l_iN++) l_vOut.push_back(f_Id(l_iN));
    return l_vOut;
}

const sDungeonFloor* cDungeonRun::f_Floor(const std::string& l_strId) const {
    const int l_iN = f_FloorOf(l_strId);
    return l_iN >= 1 && l_iN <= f_Floors() ? &m_vFloors[(size_t)l_iN - 1] : nullptr;
}

void cDungeonRun::f_Begin(int l_iFrom, uint32_t l_uSeed) {
    m_iFrom = std::clamp(l_iFrom, 1, std::max(1, f_Floors()));
    m_uSeed = l_uSeed;
    *m_upStages = nlohmann::json::object();
    *m_upSavedClimb = nlohmann::json();
}

bool cDungeonRun::f_Has(const std::string& l_strId) const {
    const int l_iN = f_FloorOf(l_strId);
    return m_iFrom > 0 && l_iN >= m_iFrom && l_iN <= f_Floors();
}

const nlohmann::json* cDungeonRun::f_Stage(const std::string& l_strId) {
    if (!f_Has(l_strId)) return nullptr;
    if (const auto l_it = m_upStages->find(l_strId); l_it != m_upStages->end()) return &*l_it;
    const int l_iN = f_FloorOf(l_strId);
    const sDungeonFloor& l_oF = m_vFloors[(size_t)l_iN - 1];
    sMazeShape l_oShape = *m_oMaker.f_Find(l_oF.m_strShape);
    if (!l_oF.m_strLook.empty()) l_oShape.m_strLook = l_oF.m_strLook;
    if (!l_oF.m_strBoss.empty()) l_oShape.m_iHall = m_iHall;
    sMazeFillRules l_oRules = m_oFiller.f_Rules();
    l_oRules.m_strBoss = l_oF.m_strBoss;
    l_oRules.m_vGuards = l_oF.m_vGuards;
    uint32_t l_uSeed = m_uSeed * 31u + (uint32_t)l_iN * 7919u;
    sMaze l_oM = m_oMaker.f_Make(l_oShape, l_uSeed);
    for (int l_iTry = 0; !l_oM.m_bOk && l_iTry < 20; l_iTry++) l_oM = m_oMaker.f_Make(l_oShape, ++l_uSeed);   // (none of its tries kept the rules: rare)
    if (!l_oM.m_bOk) { std::fprintf(stderr, "[dungeon] no maze for %s: %s\n", l_strId.c_str(), l_oM.m_strWhy.c_str()); return nullptr; }
    const sMazeFill l_oFill = m_oFiller.f_Fill(l_oM, l_oRules, m_fnMonsters ? m_fnMonsters(l_oF.m_iMonsters) : std::vector<std::string>{}, l_uSeed);
    sMazeStage l_oAs;
    l_oAs.m_strId = l_strId;
    l_oAs.m_strUp = f_Id(l_iN + 1);   // (the last floor's too: that stair ends the climb)
    if (l_iN > m_iFrom) l_oAs.m_strDown = f_Id(l_iN - 1);
    nlohmann::json l_jStage = m_oMaker.f_ToStage(l_oM, l_oShape, l_oAs);
    m_oFiller.f_AddTo(l_jStage, l_oFill, l_oRules, l_uSeed);
    l_jStage[field::g_pszDungeon] = l_iN;
    if (!l_oF.m_strBoss.empty()) l_jStage[field::g_pszBoss] = l_oF.m_strBoss;
    if (!l_oF.m_mapBossNumbers.empty()) l_jStage[field::g_pszBossNumbers] = l_oF.m_mapBossNumbers;
    if (l_oAs.m_strDown.empty())      // nothing is below the climb's first floor
        for (nlohmann::json& l_jRow : l_jStage[field::g_pszTiles]) {
            std::string l_strRow = l_jRow.get<std::string>();
            std::replace(l_strRow.begin(), l_strRow.end(), 'D', '.');   // name-ok (the map's letters)
            l_jRow = l_strRow;
        }
    if (m_upFloorName->is_object()) {
        nlohmann::json l_jName = nlohmann::json::object();
        const nlohmann::json l_jShape = l_jStage.value(field::g_pszName, nlohmann::json());
        for (const auto& [l_strLang, l_jText] : m_upFloorName->items())
            if (l_jText.is_string()) {
                const auto l_itOwn = l_oF.m_mapName.find(l_strLang);
                const std::string l_strPlace = l_itOwn != l_oF.m_mapName.end() ? l_itOwn->second : l_jShape.is_object() ? l_jShape.value(l_strLang, l_oF.m_strShape) : l_oF.m_strShape;
                l_jName[l_strLang] = f_Filled(f_Filled(l_jText.get<std::string>(), "{n}", std::to_string(l_iN)), "{shape}", l_strPlace);
            }
        l_jStage[field::g_pszName] = std::move(l_jName);
    }
    return &((*m_upStages)[l_strId] = std::move(l_jStage));
}

void cDungeonRun::f_Reached(const std::string& l_strId) {
    if (f_Has(l_strId)) m_iBest = std::max(m_iBest, f_FloorOf(l_strId));
}

nlohmann::json cDungeonRun::f_Save(const nlohmann::json& l_jClimb, int l_iX, int l_iY) const {
    nlohmann::json l_jOut = nlohmann::json::object();
    if (m_iBest > 0) l_jOut[field::g_pszBest] = m_iBest;
    if (!l_jClimb.is_object() || m_iFrom <= 0) return l_jOut;
    l_jOut[field::g_pszClimb] = l_jClimb;
    l_jOut[field::g_pszFrom] = m_iFrom;
    l_jOut[field::g_pszSeed] = m_uSeed;
    l_jOut[field::g_pszAt] = {l_iX, l_iY};
    l_jOut[field::g_pszStages] = *m_upStages;
    return l_jOut;
}

void cDungeonRun::f_Restore(const nlohmann::json& l_jSaved) {
    m_iFrom = 0;
    m_uSeed = 0;
    *m_upStages = nlohmann::json::object();
    m_iBest = 0;
    *m_upSavedClimb = nlohmann::json();
    m_iX = m_iY = -1;
    if (!l_jSaved.is_object()) return;
    m_iBest = std::max(0, l_jSaved.value(field::g_pszBest, 0));
    const nlohmann::json l_jClimb = l_jSaved.value(field::g_pszClimb, nlohmann::json());
    const nlohmann::json l_jAt = l_jSaved.value(field::g_pszAt, nlohmann::json()), l_jStages = l_jSaved.value(field::g_pszStages, nlohmann::json());
    if (!l_jClimb.is_object() || !l_jStages.is_object() || !l_jAt.is_array() || l_jAt.size() != 2 || !l_jAt[0].is_number_integer() || !l_jAt[1].is_number_integer()) return;
    f_Begin(l_jSaved.value(field::g_pszFrom, 1), l_jSaved.value(field::g_pszSeed, 0u));
    for (const auto& [l_strId, l_jS] : l_jStages.items()) if (l_jS.is_object() && f_Has(l_strId)) (*m_upStages)[l_strId] = l_jS;
    m_iX = l_jAt[0].get<int>();
    m_iY = l_jAt[1].get<int>();
    *m_upSavedClimb = l_jClimb;
}

const nlohmann::json& cDungeonRun::f_SavedClimb() const { return *m_upSavedClimb; }

nlohmann::json f_ClimbToJson(const sClimb& l_oC, long long l_llNow) {
    return {{field::g_pszChapter, l_oC.m_strChapter}, {field::g_pszFloors, l_oC.m_vFloors}, {field::g_pszChallenge, l_oC.m_bChallenge},
            {field::g_pszHpX, l_oC.m_fHpX}, {field::g_pszAtkX, l_oC.m_fAtkX}, {field::g_pszGoldX, l_oC.m_fGoldX},
            {field::g_pszDefX, l_oC.m_fDefX}, {field::g_pszExpX, l_oC.m_fExpX}, {field::g_pszMonsterLevel, l_oC.m_iMonsterLv},
            {field::g_pszGold, l_oC.m_iGold0}, {field::g_pszCrystals, l_oC.m_iCrystals0}, {field::g_pszMonster, l_oC.m_iMonsters},
            {field::g_pszCombo, l_oC.m_iBestCombo}, {field::g_pszPerfect, l_oC.m_iPerfects}, {field::g_pszDamage, l_oC.m_iDamage},
            {field::g_pszSecond, std::max(0LL, l_llNow - l_oC.m_llStart)}, {field::g_pszSeen, l_oC.m_setFloors}, {field::g_pszStartHigh, l_oC.m_bHigh}};
}

sClimb f_ClimbFromJson(const nlohmann::json& l_jC, long long l_llNow) {
    sClimb l_oC;
    if (!l_jC.is_object()) return l_oC;
    l_oC.m_strChapter = l_jC.value(field::g_pszChapter, std::string());
    l_oC.m_vFloors = l_jC.value(field::g_pszFloors, std::vector<std::string>{});
    l_oC.m_bOn = !l_oC.m_strChapter.empty() && !l_oC.m_vFloors.empty();
    l_oC.m_bChallenge = l_jC.value(field::g_pszChallenge, false);
    l_oC.m_fHpX = l_jC.value(field::g_pszHpX, 1.0f);
    l_oC.m_fAtkX = l_jC.value(field::g_pszAtkX, 1.0f);
    l_oC.m_fGoldX = l_jC.value(field::g_pszGoldX, 1.0f);
    l_oC.m_fDefX = l_jC.value(field::g_pszDefX, 1.0f);
    l_oC.m_fExpX = l_jC.value(field::g_pszExpX, 1.0f);
    l_oC.m_iMonsterLv = l_jC.value(field::g_pszMonsterLevel, 0);
    l_oC.m_iGold0 = l_jC.value(field::g_pszGold, 0);
    l_oC.m_iCrystals0 = l_jC.value(field::g_pszCrystals, 0);
    l_oC.m_iMonsters = l_jC.value(field::g_pszMonster, 0);
    l_oC.m_iBestCombo = l_jC.value(field::g_pszCombo, 0);
    l_oC.m_iPerfects = l_jC.value(field::g_pszPerfect, 0);
    l_oC.m_iDamage = l_jC.value(field::g_pszDamage, 0);
    l_oC.m_llStart = l_llNow - std::max(0LL, l_jC.value(field::g_pszSecond, 0LL));
    l_oC.m_bHigh = l_jC.value(field::g_pszStartHigh, false);
    l_oC.m_setFloors = l_jC.value(field::g_pszSeen, std::set<std::string>{});
    return l_oC;
}

}  // namespace toms
