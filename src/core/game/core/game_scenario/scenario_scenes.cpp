// scenario_scenes.cpp -- the scene a test scenario starts in: a battle, the arena, a dialogue, a menu page ...
#include "battle_cells.h"
#include "battle_rules.h"
#include "battle_state.h"
#include "cinema_names.h"
#include "combat_system.h"
#include "dialogue_state.h"
#include "climb_names.h"
#include "tower_names.h"
#include "field_keys.h"
#include "game.h"
#include "floor_rules.h"
#include "game_ui_system.h"
#include "story_system.h"
#include "battle_system.h"
#include "game_internal.h"
#include "game_names.h"
#include "menu_rows.h"
#include "menu_state.h"
#include "save_system.h"
#include "scenario_parts.h"
#include "stage.h"
#include "touch_play.h"

#include <json.hpp>

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace toms::game_detail;
using namespace toms::scenario;

bool cGame::f_ScenarioScene(const nlohmann::json& l_jSc, std::string& l_strError) {
    const std::string& l_strS = m_oScenario.m_strScenarioScene;
    m_oTower.m_bDeveloper = l_jSc.value(toms::field::g_pszDeveloper, false);   // (docs/gameplay/49 Q313; the store: docs/gameplay/11)
    if (l_strS == toms::scene::g_pszStage) {
        // the walking scene as it is now
    } else if (l_strS == toms::scene::g_pszBattle || l_strS == toms::scene::g_pszBattleWon) {
        return f_ScenarioBattle(l_jSc, l_strError);
    } else if (l_strS == "arena") {
        return f_ScenarioArena(l_jSc, l_strError);
    } else if (l_strS == toms::scene::g_pszCinematic) {   // "cinematic": { "event": its tile stepped on, or "scene": "<folder>/<id>", "step" }
        return f_ScenarioCinematic(l_jSc.value(toms::field::g_pszCinematic, nlohmann::json::object()), l_strError);
    } else if (l_strS == "miniGame") {   // a reward event (docs/gameplay/07 phase 6): "miniGame": "<id in data/minigames.json>"
        m_oStory.f_OpenMiniGame(l_jSc.value(toms::field::g_pszMiniGame, std::string()));
        if (!m_oMiniGame.m_bOpen) return f_ScenarioBad(l_strError, "no mini-game \"" + l_jSc.value(toms::field::g_pszMiniGame, std::string()) + "\" (data/minigames.json)");
    } else if (l_strS == "weaponTrial") {   // the start story (docs/gameplay/07 phase 3): the weapon master's dialogue
        if (l_jSc.value(toms::field::g_pszBattle, nlohmann::json::object()).contains(toms::field::g_pszHp)) m_oTuning.m_oTutorial.m_jOverrides[toms::field::g_pszHp] = l_jSc[toms::field::g_pszBattle][toms::field::g_pszHp];   // a short tutorial fight
        m_oStory.f_StartWeaponTrial();
        // "tryWeapon": past the prologue and the weapon master, straight into the trial fight with that weapon
        const std::string l_strTry = l_jSc.value(toms::field::g_pszBattle, nlohmann::json::object()).value(toms::field::g_pszTryWeapon, std::string());
        if (!l_strTry.empty()) m_oStory.f_TryWeapon(l_strTry);
    } else if (l_strS == "dialogue") {
        return f_ScenarioDialogue(l_jSc, l_strError);
    } else if (l_strS == toms::scene::g_pszTalk) {
        const std::string l_strNpc = l_jSc.value(toms::field::g_pszTalk, nlohmann::json::object()).value(toms::field::g_pszNpc, std::string());
        if (l_strNpc.empty()) return f_ScenarioBad(l_strError, "\"talk\": { \"npc\": ... } is missing");
        m_oStory.f_TalkTo(l_strNpc);
    } else if (l_strS == "store") {   // name-ok
        m_oShop.m_bStoreUnlocked = true;
        m_oShop.m_bStoreUnlockDlg = false;
        m_oUi.f_OpenStore(/*anyway=*/true);
    } else if (l_strS == "menu") {
        return f_ScenarioMenu(l_jSc, l_strError);
    } else if (l_strS == "saveLoad") {
        const nlohmann::json l_jSl = l_jSc.value(toms::field::g_pszSaveLoad, nlohmann::json::object());
        const std::string l_strMode = l_jSl.value(toms::field::g_pszMode, std::string("load"));
        // "fill": [1, 3]: the run written to these slots first (the scenario's own save folder), e.g. for the Debug tab
        for (const auto& l_jN : l_jSl.value(toms::field::g_pszFill, nlohmann::json::array()))
            if (l_jN.is_number_integer()) {
                m_oSave.m_iActiveSlot = l_jN.get<int>();
                m_oSave.m_bSlotReadOnly = false;
                m_oUi.f_SaveCurrentRun();
            }
        m_oSave.m_iActiveSlot = 0;
        m_oUi.f_OpenPlayerMenu((int)eMenuTab::System);
        m_oUi.f_OpenSaveLoad(l_strMode == "save" ? 0 : l_strMode == "debug" ? 2 : 1);   // debug: the Debug tab (docs/engine/26 §4.5)
    } else if (l_strS == "stageSelect") {
        m_oUi.f_OpenStageSelect();
    } else if (l_strS == "stairsConfirm") {
        const nlohmann::json l_jC = l_jSc.value(toms::field::g_pszStairs, nlohmann::json::object());
        f_RequestStageTransition(l_jC.value(toms::field::g_pszTo, std::string("F02")), l_jC.value(toms::field::g_pszUp, true));
    } else if (l_strS == "notice") {
        // the notice comes from the setup (a stair lock and its event finished); nothing more to open
    } else if (l_strS == "ending") {
        const std::string l_strId = l_jSc.value(toms::field::g_pszEnding, nlohmann::json::object()).value(toms::field::g_pszId, std::string());
        if (l_strId.empty()) return f_ScenarioBad(l_strError, "\"ending\": { \"id\": ... } is missing");
        m_oStory.f_TriggerEnding(l_strId);
    } else if (l_strS == toms::field::g_pszMain) {   // the main screen (docs/gameplay/27 §6)
        f_OpenMainScreen();
    } else if (l_strS == toms::field::g_pszClimb) {   // a climb: "climb": { "chapter", "stamina", "cleared": [ids before], "end": "died" | "cleared" }
        const nlohmann::json l_jC = l_jSc.value(toms::field::g_pszClimb, nlohmann::json::object());
        for (const auto& l_jId : l_jC.value(toms::field::g_pszCleared, nlohmann::json::array()))
            if (l_jId.is_string()) m_oRun.f_SetFlag(std::string(toms::key_prefix::g_pszTowerCleared) + l_jId.get<std::string>());
        if (l_jC.contains(toms::field::g_pszStamina)) { m_oTower.m_oStamina.m_iNow = l_jC[toms::field::g_pszStamina].get<int>(); m_oTower.m_oStamina.m_llNextAt = 0; }
        m_oStory.f_StartClimb(l_jC.value(toms::field::g_pszChapter, std::string("ch_01")), l_jC.value(toms::field::g_pszSeed, 0u), l_jC.value(toms::field::g_pszStartHigh, false));   // ("seed": the dungeon tower's mazes)
        if (!m_oTower.m_oClimb.m_bOn) return f_ScenarioBad(l_strError, "the chapter could not be climbed (unknown, or not open yet)");
        if (l_jC.contains(toms::field::g_pszFloor)) f_LoadStage(l_jC[toms::field::g_pszFloor].get<std::string>());   // straight to a floor of it
        if (const nlohmann::json l_jAt = l_jC.value(toms::field::g_pszAt, nlohmann::json()); l_jAt.is_array() && l_jAt.size() == 2) { m_oPl.m_iX = l_jAt[0].get<int>(); m_oPl.m_iY = l_jAt[1].get<int>(); }
        const std::string l_strEnd = l_jC.value(toms::field::g_pszEnd, std::string());
        if (l_strEnd == toms::field::g_pszCleared) m_oStory.f_ClimbCleared();
        else if (l_strEnd == toms::field::g_pszGaveUp) m_oStory.f_ClimbGiveUp();   // the menu's "give up" (docs/gameplay/30 §5)
        else if (!l_strEnd.empty()) m_oStory.f_ClimbDied();
    } else if (l_strS == "hub") {
        const std::string l_strLoc = l_jSc.value(toms::field::g_pszHub, nlohmann::json::object()).value(toms::field::g_pszLocation, std::string());
        if (!m_oStory.f_ActivateHubLocation(l_strLoc)) return f_ScenarioBad(l_strError, "hub location \"" + l_strLoc + "\" is unknown or locked");
    } else {
        return f_ScenarioBad(l_strError, "unknown scene \"" + l_strS + "\" (docs/gameplay/08_TEST_SCENARIOS.md lists them)");
    }
    return true;
}

bool cGame::f_ScenarioBattle(const nlohmann::json& l_jSc, std::string& l_strError) {
    const std::string& l_strS = m_oScenario.m_strScenarioScene;
    const nlohmann::json l_jB = l_jSc.value(toms::field::g_pszBattle, nlohmann::json::object());
    const std::string l_strId = l_jB.value(toms::field::g_pszEnemy, std::string());
    sEnemyInst l_oEn;
    if (!m_oFloorRules.f_EnemyFromData(l_strId, l_jB, l_oEn)) return f_ScenarioBad(l_strError, "no enemy \"" + l_strId + "\" in data/enemies.json");
    // "party": the monsters beside it (ids, or {"enemy": id, ...overrides}; docs/gameplay/13 §4.6)
    std::vector<sEnemyInst> l_vParty;
    for (const auto& l_jM : l_jB.value(toms::field::g_pszParty, nlohmann::json::array())) {
        const nlohmann::json l_jO = l_jM.is_object() ? l_jM : nlohmann::json::object();
        const std::string l_strMid = l_jM.is_string() ? l_jM.get<std::string>() : l_jO.value(toms::field::g_pszEnemy, std::string());
        sEnemyInst l_oPm;
        if (!m_oFloorRules.f_EnemyFromData(l_strMid, l_jO, l_oPm)) return f_ScenarioBad(l_strError, "no enemy \"" + l_strMid + "\" in data/enemies.json");
        l_vParty.push_back(l_oPm);
    }
    m_oScenario.m_strPlace = l_jB.value(toms::field::g_pszPlace, std::string());
    m_oScenario.m_strPaceOverride = l_jB.value(toms::field::g_pszPace, std::string());   // "cooldown" / "stamina" (docs/gameplay/13 §6.3)
    {   // "rules": data/battle.json's values for this battle ({"stamina": {...}, "break": {...}}), as the battle editor tries them
        nlohmann::json l_jRules = m_oTuning.m_jBattleJson;
        if (l_jB.contains(toms::field::g_pszRules) && l_jB[toms::field::g_pszRules].is_object()) l_jRules.merge_patch(l_jB[toms::field::g_pszRules]);
        m_oTuning.m_oPaceSettings = toms::f_PaceFromJson(l_jRules);
        m_oTuning.m_oBreakSettings = toms::f_BreakFromJson(l_jRules);
        m_oTuning.m_oFeel = toms::f_FeelFromJson(l_jRules);
        m_oCellRules = toms::f_CellRulesFromJson(l_jRules);
        m_oTuning.m_oMonsterMp = toms::f_MonsterMpFromJson(l_jRules);
        m_oTouchSettings = toms::f_TouchPlayFromJson(l_jRules);
        m_oTuning.m_jFeelFx = l_jRules.value(toms::field::g_pszFeelFx, nlohmann::json::object());   // the attack feel (docs/gameplay/20)
        m_oTuning.m_jBodyScale = l_jRules.value(toms::field::g_pszBodyScale, nlohmann::json::object());
        m_oTuning.m_jOnFoeDeath = l_jRules.value(toms::field::g_pszOnFoeDeath, nlohmann::json::object());
        m_oTuning.m_oGrade = toms::f_GradeFromJson(l_jRules);
        m_oTuning.m_oGuard = toms::f_GuardFromJson(l_jRules);
        m_oCombat.m_oRules = toms::f_CombatRulesFromJson(l_jRules, m_oCombat.m_oRules);   // its timing rules (combat_system.h)
        m_oTuning.m_bComboRunsThroughAttacks = l_jRules.value(toms::field::g_pszComboRunsThroughAttacks, true);
    }
    // a boss's sequence (docs/gameplay/25): "gauntlet": its guards, fought one at a time before it
    std::vector<sEnemyInst> l_vGuards;
    for (const std::string& l_strG : f_Strings(l_jB, toms::field::g_pszGauntlet)) {
        sEnemyInst l_oG;
        if (m_oFloorRules.f_EnemyFromData(l_strG, l_jB.value(toms::field::g_pszGuards, nlohmann::json::object()), l_oG)) l_vGuards.push_back(l_oG);
    }
    // "at": [x, y]: the fight is with the floor's monster on that tile (beaten: its tile clears, its linked events fire)
    if (l_jB.contains(toms::field::g_pszAt) && l_jB[toms::field::g_pszAt].is_array() && l_jB[toms::field::g_pszAt].size() == 2) {
        const int l_iAx = l_jB[toms::field::g_pszAt][0].get<int>(), l_iAy = l_jB[toms::field::g_pszAt][1].get<int>();
        for (const sEntity& l_oE : m_oSt.m_vEntities)
            if (!l_oE.m_bConsumed && l_oE.m_iX == l_iAx && l_oE.m_iY == l_iAy) { l_oEn.m_iX = l_iAx; l_oEn.m_iY = l_iAy; l_oEn.m_strMapId = l_oE.m_strId; }
        if (l_oEn.m_strMapId.empty()) return f_ScenarioBad(l_strError, "no monster on the tile \"at\"");
    }
    if (!l_vGuards.empty()) m_oBattleSys.f_StartGauntlet(l_oEn, l_vGuards);
    else { m_oBattleSys.f_EndGauntlet(); m_oBattleSys.f_StartCombat(l_oEn, l_vParty); }
    if (l_jB.contains(toms::field::g_pszSuper)) {   // the ultimate ready (docs/gameplay/16 §6): true: charged to the full; a number: so many points
        const nlohmann::json& l_jSuper = l_jB[toms::field::g_pszSuper];
        if (l_jSuper.is_number_integer()) m_oCs.m_iSuperCharge = std::clamp(l_jSuper.get<int>(), 0, m_oBattleSys.f_SuperCap());
        else if (l_jSuper.is_boolean() && l_jSuper.get<bool>()) m_oCs.m_iSuperCharge = m_oBattleSys.f_SuperCap();
    }
    if (l_strS == toms::scene::g_pszBattleWon) m_oBattleSys.f_FinishCombatWin();
    return true;
}

bool cGame::f_ScenarioArena(const nlohmann::json& l_jSc, std::string& l_strError) {
    // the weapon test arena: "battle": { "enemies": [...] } (or "enemy"), fought in turn; the weapon is the
    // player's ("player": { "equip": [...] }; the starting bow unless "unarmed": true)
    const nlohmann::json l_jB = l_jSc.value(toms::field::g_pszBattle, nlohmann::json::object());
    m_oArena.m_vEnemies = f_Strings(l_jB, toms::field::g_pszEnemies);
    if (m_oArena.m_vEnemies.empty()) m_oArena.m_vEnemies = f_Strings(l_jB, toms::field::g_pszEnemy);
    if (m_oArena.m_vEnemies.empty()) return f_ScenarioBad(l_strError, "\"battle\": { \"enemies\": [...] } is missing");
    for (const std::string& l_strId : m_oArena.m_vEnemies) {
        sEnemyInst l_oProbe;
        if (!m_oFloorRules.f_EnemyFromData(l_strId, l_jB, l_oProbe)) return f_ScenarioBad(l_strError, "no enemy \"" + l_strId + "\" in data/enemies.json");
    }
    m_oArena.m_jOverrides = l_jB;
    m_oArena.m_bOn = true;
    f_ArenaNextFight();
    return true;
}

bool cGame::f_ScenarioDialogue(const nlohmann::json& l_jSc, std::string& l_strError) {
    const nlohmann::json l_jD = l_jSc.value(toms::field::g_pszDialogue, nlohmann::json::object());
    if (l_jD.contains(toms::field::g_pszFile)) {
        const fs::path l_oF = l_jD[toms::field::g_pszFile].get<std::string>();   // absolute (readScenarioJson)
        nlohmann::json l_jData = toms::f_ReadJsonFileSafe(l_oF.string());
        if (!l_jData.is_object()) return f_ScenarioBad(l_strError, "cannot read the dialogue " + l_oF.string());
        m_oDlg.m_strDlgNpc = l_jD.value(toms::field::g_pszId, l_oF.stem().string());
        m_oDlg.m_strDlgSpeaker.clear(); m_oDlg.m_strDlgTalkNpc.clear();
        m_oStory.f_OpenDialogue(l_jData, eDlgMode::Plain);
    } else {
        const std::string l_strId = l_jD.value(toms::field::g_pszId, std::string());
        if (!m_oStory.f_ReadDialogue(l_strId).is_object()) return f_ScenarioBad(l_strError, "no dialogue \"" + l_strId + "\" in data/dialogue/");
        m_oStory.f_StartDialogue(l_strId);
    }
    if (l_jD.contains(toms::field::g_pszNode)) { m_oDlg.m_strDlgNode = l_jD[toms::field::g_pszNode].get<std::string>(); m_oStory.f_EnterNode(m_oDlg.m_strDlgNode); }   // its words too
    return true;
}

bool cGame::f_ScenarioMenu(const nlohmann::json& l_jSc, std::string& l_strError) {
    const nlohmann::json l_jMenu = l_jSc.value(toms::field::g_pszMenu, nlohmann::json::object());
    const std::string l_strTab = l_jMenu.value(toms::field::g_pszTab, std::string("status"));   // name-ok
    const int l_iI = f_MenuTabIndex(l_strTab);
    if (l_iI < 0) return f_ScenarioBad(l_strError, "menu tab \"" + l_strTab + "\" (status, gear, items, events, cards, system)");
    m_oUi.f_OpenPlayerMenu(l_iI);
    // "page": "settings" opens the System tab's Settings page; "row": "downloadQuality" puts the cursor on its
    // first Graphics quality row (docs/engine/27 §1.2); "graphics" on the first Graphics row
    if (l_jMenu.value(toms::field::g_pszPage, std::string()) == "settings") {   // name-ok: the scenario's own word
        m_oMenuState.m_eInGameMenuPage = eInGameMenuPage::Settings;
        m_oMenuState.m_iInGameMenuSel = m_oLocale.f_LanguageIndex();
        if (l_jMenu.value(toms::field::g_pszRow, std::string()) == toms::field::g_pszDownloadQuality)
            m_oMenuState.m_iInGameMenuSel = m_oUi.f_SettingsFirstQualityRow();
        // "row": "graphics": the first Graphics row (docs/engine/27)
        if (l_jMenu.value(toms::field::g_pszRow, std::string()) == toms::field::g_pszGraphics)
            m_oMenuState.m_iInGameMenuSel = m_oUi.f_SettingsFirstGraphicsRow();
    }
    // "row": "debug" (no page): the cursor on the System list's Debug: gameplay row (docs/gameplay/29 §2)
    if (l_jMenu.value(toms::field::g_pszRow, std::string()) == toms::field::g_pszDebug)
        m_oMenuState.m_iInGameMenuSel = m_oUi.f_MainMenuRowIndex(eMainMenuRow::Debug);
    // "row": "controls": Settings > Controls open over the menu (docs/gameplay/46)
    if (l_jMenu.value(toms::field::g_pszRow, std::string()) == toms::field::g_pszControls) {
        m_oMenuState.m_iInGameMenuSel = m_oUi.f_MainMenuRowIndex(eMainMenuRow::Controls);
        m_oControlsScreen.f_Open();
    }
    return true;
}
