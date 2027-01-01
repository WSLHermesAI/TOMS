// floor_rules_scenario.cpp -- game_scenario.cpp's code, part of cFloorRules (see floor_rules.h).
#include "floor_rules.h"

#include "battle_cells.h"
#include "battle_rules.h"
#include "battle_state.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "game_content.h"
#include "localization.h"
#include "magic_book.h"
#include "memory_echo.h"
#include "stage.h"
#include "tower_names.h"
#include "tower_state.h"
#include "foe_traits.h"
#include "trait_names.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <string>

namespace {

namespace fs = std::filesystem;

} // namespace

bool toms::cFloorRules::f_EnemyFromData(const std::string& l_strId, const nlohmann::json& l_jGiven, sEnemyInst& l_oEn) const {
    auto l_itT = m_oData.m_mapEnemyTpl.find(l_strId);
    if (l_itT == m_oData.m_mapEnemyTpl.end()) return false;
    l_oEn = sEnemyInst{};
    nlohmann::json l_jB = l_jGiven;   // a battle setup's own numbers, over its record's
    if (const auto l_itE = m_oSt.m_mapEchoes.find(l_strId); l_itE != m_oSt.m_mapEchoes.end()) {   // here it is remembered: another's numbers (memory_echo.h)
        const auto l_itAs = m_oData.m_mapEnemyTpl.find(l_itE->second.m_strAs);
        l_jB = toms::f_EchoNumbers(l_itE->second, l_itAs != m_oData.m_mapEnemyTpl.end() ? &l_itAs->second : nullptr);
        l_jB.update(l_jGiven);
        l_oEn.m_bEcho = true;
    } else if (m_oSt.m_jBossNumbers.is_object() && l_strId == m_oSt.m_strBoss) {   // a floor of the dungeon tower: its boss as strong as the floor
        l_jB = m_oSt.m_jBossNumbers;
        l_jB.update(l_jGiven);
    }
    l_oEn.m_strId = l_strId; l_oEn.m_strName = f_EnemyDisplayName(l_strId);
    l_oEn.m_iHp = l_jB.value(toms::field::g_pszHp, l_itT->second.value(toms::field::g_pszHp, 1)); l_oEn.m_iAtk = l_jB.value(toms::field::g_pszAtk, l_itT->second.value(toms::field::g_pszAtk, 0));
    l_oEn.m_iDef = l_jB.value(toms::field::g_pszDef, l_itT->second.value(toms::field::g_pszDef, 0));
    l_oEn.m_iExp = l_jB.value(toms::field::g_pszExp, l_itT->second.value(toms::field::g_pszExp, 0)); l_oEn.m_iGold = l_jB.value(toms::field::g_pszGold, l_itT->second.value(toms::field::g_pszGold, 0));
    l_oEn.m_iWeaponExp = std::max(0, l_jB.value(toms::field::g_pszWeaponExp, l_itT->second.value(toms::field::g_pszWeaponExp, 1)));
    l_oEn.m_fEva = std::clamp(l_jB.value(toms::field::g_pszEva, l_itT->second.value(toms::field::g_pszEva, 0.0f)), 0.0f, 1.0f);
    l_oEn.m_iDex = std::max(0, l_jB.value(toms::field::g_pszDex, l_itT->second.value(toms::field::g_pszDex, 0)));
    l_oEn.m_oWeaponResist = toms::f_WeaponResistFromJson(l_jB.contains(toms::field::g_pszWeaponResist) ? l_jB[toms::field::g_pszWeaponResist] : l_itT->second.value(toms::field::g_pszWeaponResist, nlohmann::json()));
    l_oEn.m_uTraits = toms::f_TraitsFromJson(l_jB.contains(toms::field::g_pszTraits) ? l_jB[toms::field::g_pszTraits] : l_itT->second.value(toms::field::g_pszTraits, nlohmann::json()));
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
    if (m_oTower.m_oClimb.m_bOn && (m_oTower.m_oClimb.m_bChallenge || m_oTower.m_oClimb.m_iMonsterLv > 0)) {
        // a challenge chapter: stronger monsters that pay more (docs/gameplay/27 §3.2); a chapter with a level: that level's (49 §6.2)
        l_oEn.m_iHp = std::max(1, (int)std::lround((float)l_oEn.m_iHp * m_oTower.m_oClimb.m_fHpX));
        l_oEn.m_iAtk = (int)std::lround((float)l_oEn.m_iAtk * m_oTower.m_oClimb.m_fAtkX);
        l_oEn.m_iGold = (int)std::lround((float)l_oEn.m_iGold * m_oTower.m_oClimb.m_fGoldX);
        l_oEn.m_iDef = (int)std::lround((float)l_oEn.m_iDef * m_oTower.m_oClimb.m_fDefX);
        l_oEn.m_iExp = (int)std::lround((float)l_oEn.m_iExp * m_oTower.m_oClimb.m_fExpX);
    }
    return true;
}
