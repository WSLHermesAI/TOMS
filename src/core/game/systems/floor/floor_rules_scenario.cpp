// floor_rules_scenario.cpp -- game_scenario.cpp's code, part of cFloorRules (see floor_rules.h).
#include "floor_rules.h"
#include "text_keys.h"     // toms::<GROUP>_TEXT: every line of text by its key
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_internal.h"
#include "job_system.h"
#include "version_label.h"
#include "vfs.h"
#include "image_decode.h"
#include "game_names.h"    // toms::behavior, toms::carry, ...
#include "map_objects.h"
#include <cmath>
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include <filesystem>

// ---- from game_scenario.cpp
using namespace toms::game_detail;   // trParam

namespace {

namespace fs = std::filesystem;

// "include" files first (each may include others), then this file's own fields on top: objects merge key by key,
// anything else is replaced. Paths are relative to the file that names them.
bool f_ReadScenarioJson(const fs::path& l_oFile, nlohmann::json& l_jOut, std::string& l_strError, int l_iDepth = 0) {
    if (l_iDepth > 8) { l_strError = "include nested too deep at " + l_oFile.string(); return false; }
    nlohmann::json l_jJ = toms::f_ReadJsonFileSafe(l_oFile.string());
    if (!l_jJ.is_object()) { l_strError = "cannot read " + l_oFile.string() + " (missing, or not a JSON object)"; return false; }
    // file names in this file are relative to it: made absolute here, so an included file's save or dialogue is
    // found next to that file, not next to the scenario that includes it
    auto l_fnAbsolute = [&](nlohmann::json& l_jV) { if (l_jV.is_string()) l_jV = (l_oFile.parent_path() / l_jV.get<std::string>()).string(); };
    if (l_jJ.contains(toms::field::g_pszSave)) l_fnAbsolute(l_jJ[toms::field::g_pszSave]);
    if (l_jJ.contains(toms::field::g_pszDialogue) && l_jJ[toms::field::g_pszDialogue].is_object() && l_jJ[toms::field::g_pszDialogue].contains(toms::field::g_pszFile)) l_fnAbsolute(l_jJ[toms::field::g_pszDialogue][toms::field::g_pszFile]);
    if (l_jJ.contains(toms::field::g_pszStage) && l_jJ[toms::field::g_pszStage].is_string()) {
        const std::string l_strSt = l_jJ[toms::field::g_pszStage].get<std::string>();
        if (l_strSt.size() > 5 && l_strSt.compare(l_strSt.size() - 5, 5, ".json") == 0) l_fnAbsolute(l_jJ[toms::field::g_pszStage]);
    }
    nlohmann::json l_jBase = nlohmann::json::object();
    if (l_jJ.contains(toms::field::g_pszInclude)) {
        const nlohmann::json l_jInc = l_jJ[toms::field::g_pszInclude].is_array() ? l_jJ[toms::field::g_pszInclude] : nlohmann::json::array({l_jJ[toms::field::g_pszInclude]});
        for (const auto& l_jName : l_jInc) {
            if (!l_jName.is_string()) continue;
            nlohmann::json l_jPart;
            if (!f_ReadScenarioJson(l_oFile.parent_path() / l_jName.get<std::string>(), l_jPart, l_strError, l_iDepth + 1)) return false;
            l_jBase.merge_patch(l_jPart);
        }
        l_jJ.erase(toms::field::g_pszInclude);
    }
    l_jBase.merge_patch(l_jJ);
    l_jOut = std::move(l_jBase);
    return true;
}

std::vector<std::string> f_Strings(const nlohmann::json& l_jJ, const char* l_pszKey) {
    std::vector<std::string> l_vOut;
    if (!l_jJ.contains(l_pszKey)) return l_vOut;
    const nlohmann::json& l_jV = l_jJ[l_pszKey];
    if (l_jV.is_string()) l_vOut.push_back(l_jV.get<std::string>());
    else if (l_jV.is_array()) for (const auto& l_jS : l_jV) if (l_jS.is_string()) l_vOut.push_back(l_jS.get<std::string>());
    return l_vOut;
}

int f_MenuTabIndex(const std::string& l_strName) {
    static const char* l_arrTabs[] = {"status", "gear", "items", "events", "cards", "system"};   // Game::MenuTab order
    for (int l_iI = 0; l_iI < 6; ++l_iI) if (l_strName == l_arrTabs[l_iI]) return l_iI;
    return -1;
}

} // namespace

bool toms::cFloorRules::f_EnemyFromData(const std::string& l_strId, const nlohmann::json& l_jB, sEnemyInst& l_oEn) const {
    auto l_itT = m_oData.m_mapEnemyTpl.find(l_strId);
    if (l_itT == m_oData.m_mapEnemyTpl.end()) return false;
    l_oEn = sEnemyInst{};
    l_oEn.m_strId = l_strId; l_oEn.m_strName = m_oLocale.f_Field(l_itT->second[toms::field::g_pszName]);
    l_oEn.m_iHp = l_jB.value(toms::field::g_pszHp, l_itT->second.value(toms::field::g_pszHp, 1)); l_oEn.m_iAtk = l_jB.value(toms::field::g_pszAtk, l_itT->second.value(toms::field::g_pszAtk, 0));
    l_oEn.m_iDef = l_jB.value(toms::field::g_pszDef, l_itT->second.value(toms::field::g_pszDef, 0));
    l_oEn.m_iExp = l_itT->second.value(toms::field::g_pszExp, 0); l_oEn.m_iGold = l_itT->second.value(toms::field::g_pszGold, 0);
    l_oEn.m_iWeaponExp = std::max(0, l_itT->second.value(toms::field::g_pszWeaponExp, 1));
    l_oEn.m_fEva = std::clamp(l_jB.value(toms::field::g_pszEva, l_itT->second.value(toms::field::g_pszEva, 0.0f)), 0.0f, 1.0f);
    l_oEn.m_iDex = std::max(0, l_jB.value(toms::field::g_pszDex, l_itT->second.value(toms::field::g_pszDex, 0)));
    l_oEn.m_bMetal = l_jB.value(toms::field::g_pszMetal, l_itT->second.value(toms::field::g_pszMetal, false));
    l_oEn.m_iX = l_oEn.m_iY = -1;   // not on the map: winning removes nothing
    l_oEn.m_bBoss = l_itT->second.value(toms::field::g_pszBoss, false);
    l_oEn.m_iAtkIntervalMs = l_jB.value(toms::field::g_pszAtkIntervalMs, l_itT->second.value(toms::field::g_pszAtkIntervalMs, 4000));
    // the battle's rules for it (docs/gameplay/13), each overridable by the battle setup
    const nlohmann::json& l_jTp = l_itT->second;
    l_oEn.m_strMapId = l_strId;
    {
        const nlohmann::json l_jGrid = l_jB.value(toms::field::g_pszCellGrid, l_jTp.value(toms::field::g_pszCellGrid, nlohmann::json()));
        if (l_jGrid.is_array() && l_jGrid.size() == 2 && l_jGrid[0].is_number_integer() && l_jGrid[1].is_number_integer()) {
            l_oEn.m_iCellCols = std::clamp(l_jGrid[0].get<int>(), 1, toms::g_iCellMaxCount);
            l_oEn.m_iCellRows = std::clamp(l_jGrid[1].get<int>(), 1, toms::g_iCellMaxCount / l_oEn.m_iCellCols);
        }
    }
    l_oEn.m_strLook = l_jB.value(toms::field::g_pszLook, l_jTp.value(toms::field::g_pszLook, std::string("monster")));
    l_oEn.m_vMoves = toms::f_MoveChoicesFromJson(l_jB.contains(toms::field::g_pszMoves) ? l_jB[toms::field::g_pszMoves] : l_jTp.value(toms::field::g_pszMoves, nlohmann::json::array()));
    {   // its magic (docs/gameplay/33): its resistances and INT; its spells join its moves
        const nlohmann::json l_jMagic = l_jB.contains(toms::field::g_pszMagic) ? l_jB[toms::field::g_pszMagic] : l_jTp.value(toms::field::g_pszMagic, nlohmann::json());
        l_oEn.m_oMagic = toms::f_MagicResistFromJson(l_jMagic);
        toms::f_AddSpellChoices(l_oEn.m_vMoves, l_jMagic);
    }
    l_oEn.m_iBreakPoints = l_jB.value(toms::field::g_pszBreak, l_jTp.value(toms::field::g_pszBreak, 0));
    l_oEn.m_jMp = l_jB.contains(toms::field::g_pszMp) ? l_jB[toms::field::g_pszMp] : l_jTp.value(toms::field::g_pszMp, nlohmann::json());
    l_oEn.m_jEvents = l_jB.contains(toms::field::g_pszEvents) ? l_jB[toms::field::g_pszEvents] : l_jTp.value(toms::field::g_pszEvents, nlohmann::json::array());
    if (m_oTower.m_oClimb.m_bOn && m_oTower.m_oClimb.m_bChallenge) {   // a challenge chapter: stronger monsters that pay more (docs/gameplay/27 §3.2)
        l_oEn.m_iHp = std::max(1, (int)std::lround((float)l_oEn.m_iHp * m_oTower.m_oClimb.m_fHpX));
        l_oEn.m_iAtk = (int)std::lround((float)l_oEn.m_iAtk * m_oTower.m_oClimb.m_fAtkX);
        l_oEn.m_iGold = (int)std::lround((float)l_oEn.m_iGold * m_oTower.m_oClimb.m_fGoldX);
    }
    return true;
}

