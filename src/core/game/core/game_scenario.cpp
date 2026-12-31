// game_scenario.cpp -- test scenarios: start the game straight in one scene from a setting file
// (docs/gameplay/08_TEST_SCENARIOS.md). toms_game --scenario=<folder or file> plays it; --scenario-test also runs the
// scenario's own "test" frames and keys and exits 3 when scenarioCheck fails (tests/scenarios/, ctest scenario.*).
//
// A scenario never writes a save: its run has no slot (newGame(-1)), and a save it starts from is read from the
// scenario's folder, never from the player's save folder.
#include "actor_cast.h"
#include "arena_state.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "game.h"
#include "game_ui_system.h"
#include "story_system.h"
#include "walk_camera.h"
#include "town_view.h"
#include "walk_view3d.h"
#include "game_names.h"
#include "town_work.h"
#include "work_names.h"
#include "floor_rules.h"
#include "floor_signals.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "mission_system.h"
#include "save_slots.h"
#include "save_system.h"
#include "game_scenario/scenario_parts.h"
#include "scenario_state.h"
#include "weapon_play.h"

#include <json.hpp>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <utility>

using namespace toms::scenario;   // f_Strings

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

} // namespace

bool cGame::f_StartScenario(const std::string& l_strPathIn, std::string& l_strError) {
    fs::path l_oFile = l_strPathIn;
    std::error_code l_oEc;
    if (fs::is_directory(l_oFile, l_oEc)) l_oFile /= "scenario.json";
    nlohmann::json l_jSc;
    if (!f_ReadScenarioJson(l_oFile, l_jSc, l_strError)) return false;
    return f_StartScenarioJson(l_jSc, l_oFile.parent_path().filename().string(), l_strError);
}

bool cGame::f_ScenarioBad(std::string& l_strError, const std::string& l_strWhat) const {
    l_strError = m_oScenario.m_strScenarioName + ": " + l_strWhat;
    return false;
}

// The scenario's settings: its name, the battle's play, the view, and its "test" frames, keys and acts.
void cGame::f_ScenarioSettings(const nlohmann::json& l_jSc, const std::string& l_strDefaultName) {
    m_oScenario.m_strScenarioName = l_jSc.value(toms::field::g_pszName, l_strDefaultName);
    m_oArena = sArena{};
    m_oScenario.m_strScenarioScene = l_jSc.value(toms::field::g_pszScene, std::string(toms::scene::g_pszStage));
    m_oScenario.m_jScenarioExpect = l_jSc.value(toms::field::g_pszExpect, nlohmann::json::object());
    // the attack's play (touch_play.h): scenarios play the track unless their battle sets "play" ("weapon": the weapon's)
    m_oScenario.m_strPlayOverride = l_jSc.value(toms::field::g_pszBattle, nlohmann::json::object()).value(toms::field::g_pszPlay, std::string("track"));
    m_oScenario.m_strCommand = l_jSc.value(toms::field::g_pszBattle, nlohmann::json::object()).value(toms::field::g_pszCommand, std::string());
    m_oScenario.m_strUltimateOverride = l_jSc.value(toms::field::g_pszBattle, nlohmann::json::object()).value(toms::field::g_pszUltimate, std::string());
    m_oScenario.m_fScenarioViewScale = std::clamp(l_jSc.value(toms::field::g_pszViewScale, 1.0f), 0.5f, 4.0f);   // the walking view (docs/gameplay/24)
    // stage3d.json's view, camera and fog, whatever settings.json saved (not written); a scenario's "gameplayDebug": as if
    // settings.json had saved it (docs/gameplay/29 §2), then its "viewMode" if it says one
    m_oGameplayDebug.f_Apply(l_jSc.value(toms::field::g_pszGameplayDebug, nlohmann::json::object()));
    if (!l_jSc.value(toms::field::g_pszGameplayDebug, nlohmann::json::object()).contains(toms::field::g_pszViewMode))
        m_oWalkView.f_SetFirstPerson(false);   // a scenario is seen from above unless it says (the game's default is first person)
    if (l_jSc.contains(toms::field::g_pszViewMode))
        m_oWalkView.f_SetFirstPerson(l_jSc.value(toms::field::g_pszViewMode, std::string(toms::view_mode::g_pszAbove)) == toms::view_mode::g_pszFirstPerson);   // (docs/gameplay/29)
    {   // the camera's level: normal, no introduction to a floor, unless it says (docs/gameplay/45)
        const std::string l_strLevel = l_jSc.value(toms::field::g_pszCameraLevel, std::string());
        int l_iLevel = (int)toms::eCameraLevel::Normal;
        for (int l_iK = 0; l_iK < toms::camera_level::g_iCount; l_iK++) if (l_strLevel == toms::camera_level::g_arrAll[l_iK]) l_iLevel = l_iK - 1;
        m_oWalkView.f_Camera().f_SetLevel((toms::eCameraLevel)l_iLevel);
        m_oWalkView.f_Camera().f_SetIntroOn(l_jSc.value(toms::field::g_pszFloorIntro, false));
    }
    if (const int l_iGfx = l_jSc.value(toms::field::g_pszGraphicsLevel, -1); l_iGfx >= 0) {   // Settings > Graphics quality (toms::gfx::eLevel), not saved
        for (int l_iO = 0; l_iO < toms::gfx::g_iCount; ++l_iO) m_oSettings.m_arrGfx[(size_t)l_iO] = toms::gfx::f_LevelChoice(l_iGfx, l_iO, m_bPhone);
        m_oSettings.m_iBattle3D = toms::gfx::f_LevelBattle3D(l_iGfx);
    }
    m_oScenario.m_fScenarioBattleSpeed = std::max(0.1f, l_jSc.value(toms::field::g_pszBattle, nlohmann::json::object()).value(toms::field::g_pszSpeed, 1.0f));
    if (l_jSc.value(toms::field::g_pszActors3d, false)) m_oCast.f_SetAllowed(true);   // the 3D hero and monsters (docs/engine/29 §4)
    if (l_jSc.value(toms::field::g_pszBattle3d, false)) { m_oBView.m_bBattle3DAllowed = true; m_oCast.f_SetAllowed(true); }   // the battle drawn (docs/gameplay/21), as in normal play
    const nlohmann::json l_jTest = l_jSc.value(toms::field::g_pszTest, nlohmann::json::object());
    m_oScenario.m_iScenarioTestFrames = l_jTest.value(toms::field::g_pszFrames, 0);
    m_oScenario.m_strScenarioTestKeys = l_jTest.value(toms::field::g_pszKeys, std::string());
    m_oScenario.m_strScenarioTestDrags = l_jTest.value(toms::field::g_pszDrags, std::string());     // "x0:y0:x1:y1:frames@frame,..." (design px), like --drag
    m_oScenario.m_strScenarioTestClicks = l_jTest.value(toms::field::g_pszClicks, std::string());   // "x:y@frame,..." (design px), like --clicks
    m_oScenario.m_vScenarioActs.clear();   // "acts": "name:arg@frame,..." -- UI events by name (docs/gameplay/30 §6)
    m_oScenario.m_iScenarioFrame = 0;
    {
        const std::string l_strActs = l_jTest.value(toms::field::g_pszActs, std::string());
        size_t l_nAt = 0;
        while (l_nAt < l_strActs.size()) {
            size_t l_nEnd = l_strActs.find(',', l_nAt);
            if (l_nEnd == std::string::npos) l_nEnd = l_strActs.size();
            const std::string l_strOne = l_strActs.substr(l_nAt, l_nEnd - l_nAt);
            l_nAt = l_nEnd + 1;
            const size_t l_nFrame = l_strOne.find('@');
            if (l_nFrame == std::string::npos) continue;
            sScenarioAct l_oA;
            std::string l_strHead = l_strOne.substr(0, l_nFrame);
            l_oA.m_iFrame = std::atoi(l_strOne.c_str() + l_nFrame + 1);
            const size_t l_nColon = l_strHead.find(':');
            if (l_nColon != std::string::npos) { l_oA.m_iArg = std::atoi(l_strHead.c_str() + l_nColon + 1); l_strHead.resize(l_nColon); }
            l_oA.m_strName = l_strHead;
            if (!l_oA.m_strName.empty()) m_oScenario.m_vScenarioActs.push_back(l_oA);
        }
    }
}

bool cGame::f_StartScenarioJson(const nlohmann::json& l_jSc, const std::string& l_strDefaultName, std::string& l_strError) {
    f_ScenarioSettings(l_jSc, l_strDefaultName);

    // 1. The run: from a save file in the scenario's folder, or a new game. Neither is ever written.
    if (m_oScenario.m_strScenarioScene == toms::scene::g_pszTitle) return true;   // the title as the game starts: nothing to set up
    if (l_jSc.contains(toms::field::g_pszSave)) {
        toms::sMetaSaveData l_oM;
        toms::sRunSaveData l_oR;
        int l_iPlaySec = 0;
        const fs::path l_oSave = l_jSc[toms::field::g_pszSave].get<std::string>();   // absolute (readScenarioJson)
        if (!toms::f_ReadSaveFile(l_oSave.string(), l_oM, l_oR, &l_iPlaySec)) return f_ScenarioBad(l_strError, "cannot read the save " + l_oSave.string());
        m_oUi.f_ApplyLoadedRun(l_oM, l_oR, /*slot=*/0, l_iPlaySec);
        m_oSave.m_bSlotReadOnly = true;
    } else {
        m_oUi.f_NewGame(-1);
    }
    m_oTown.f_SetWebLocked(l_jSc.value(toms::field::g_pszWebLocked, false));   // a test opens the town where its files are downloaded too

    // 2. The floor: a floor id (F04), a stage id, or a stage file next to the scenario.
    if (l_jSc.contains(toms::field::g_pszStage)) {
        f_LoadStage(l_jSc[toms::field::g_pszStage].get<std::string>());   // a stage file's path is already absolute (readScenarioJson)
        if (l_jSc.value(toms::field::g_pszCleared, false)) {   // the floor as cleared: its monsters beaten, its stairs up reached (docs/gameplay/45 §1)
            m_oFloorRules.f_NoteStairReached(m_oSt.m_strId);
            for (sEntity& l_oE : m_oSt.m_vEntities) if (l_oE.m_strKind.rfind(toms::key_prefix::g_pszMonster, 0) == 0) l_oE.m_bConsumed = true;
        }
    }

    if (l_jSc.contains(toms::field::g_pszMaze)) {   // ... or a maze made now: {"shape": "caves", "seed": 4} (docs/gameplay/38)
        const nlohmann::json& l_jMz = l_jSc[toms::field::g_pszMaze];
        if (!m_oMazeLab.f_Walk(l_jMz.value(toms::field::g_pszShape, std::string()), l_jMz.value(toms::field::g_pszSeed, 1u)))
            return f_ScenarioBad(l_strError, "no maze: " + m_oMazeLab.f_Last().m_strWhy);
    }

    f_ScenarioStory(l_jSc);                                      // 3. the story so far
    if (!f_ScenarioPlayer(l_jSc, l_strError)) return false;      // 4. the player
    if (!f_ScenarioScene(l_jSc, l_strError)) return false;       // 5. the scene
    std::fprintf(stderr, "[scenario] %s: scene %s started\n", m_oScenario.m_strScenarioName.c_str(), m_oScenario.m_strScenarioScene.c_str());
    return true;
}

void cGame::f_ScenarioStory(const nlohmann::json& l_jSc) {
    if (l_jSc.contains(toms::field::g_pszStairLocks))
        for (const auto& l_jL : l_jSc[toms::field::g_pszStairLocks]) {   // "event": one, or "events": several (W38: all must be done)
            for (const std::string& l_strE : f_Strings(l_jL, toms::field::g_pszEvent)) f_DebugLockStairs(l_jL.value(toms::field::g_pszFloor, std::string()), l_strE);
            for (const std::string& l_strE : f_Strings(l_jL, toms::field::g_pszEvents)) f_DebugLockStairs(l_jL.value(toms::field::g_pszFloor, std::string()), l_strE);
        }
    for (const std::string& l_strF : f_Strings(l_jSc, toms::field::g_pszFlags)) f_DebugSetFlag(l_strF);
    for (const std::string& l_strE : f_Strings(l_jSc, toms::field::g_pszEventsDone)) f_DebugFinishEvent(l_strE);
    if (l_jSc.contains(toms::field::g_pszVars) && l_jSc[toms::field::g_pszVars].is_object())   // event variables: { "ledger_pages": 2 } (docs/gameplay/23)
        for (auto l_oIt = l_jSc[toms::field::g_pszVars].begin(); l_oIt != l_jSc[toms::field::g_pszVars].end(); ++l_oIt)
            if (l_oIt.value().is_number_integer()) m_oRun.f_SetVar(l_oIt.key(), l_oIt.value().get<int>());
    if (l_jSc.contains(toms::field::g_pszCounters) && l_jSc[toms::field::g_pszCounters].is_object())   // the story's counters: { "mercy": 4 } (docs/gameplay/23 §6)
        for (auto l_oIt = l_jSc[toms::field::g_pszCounters].begin(); l_oIt != l_jSc[toms::field::g_pszCounters].end(); ++l_oIt)
            if (l_oIt.value().is_number_integer()) m_oRun.f_SetCounter(l_oIt.key(), l_oIt.value().get<int>());
    if (l_jSc.contains(toms::field::g_pszMissions) && l_jSc[toms::field::g_pszMissions].is_object())   // quests and their state: { "m_c3_ledger": "active" }
        for (auto l_oIt = l_jSc[toms::field::g_pszMissions].begin(); l_oIt != l_jSc[toms::field::g_pszMissions].end(); ++l_oIt) {
            if (!l_oIt.value().is_string()) continue;
            toms::sMissionTracker& l_oT = m_mapMissionTrackers[l_oIt.key()];
            l_oT.m_strMissionId = l_oIt.key();
            l_oT.m_eState = toms::f_MissionStateFromString(l_oIt.value().get<std::string>());
        }
    if (l_jSc.contains(toms::field::g_pszCards) && l_jSc[toms::field::g_pszCards].is_object())   // monster cards held: { "slime": 2 } (the training ground, 16 §5)
        for (auto l_oIt = l_jSc[toms::field::g_pszCards].begin(); l_oIt != l_jSc[toms::field::g_pszCards].end(); ++l_oIt)
            if (l_oIt.value().is_number_integer()) m_oMeta.m_mapCards[l_oIt.key()].m_iCopies = std::max(0, l_oIt.value().get<int>());
}

bool cGame::f_ScenarioPlayer(const nlohmann::json& l_jSc, std::string& l_strError) {
    // items and gear first (gear can change the stats), then the numbers as given. A new game starts with
    // the starting weapon (the bow) equipped; "unarmed": true takes it off.
    const nlohmann::json l_jP = l_jSc.value(toms::field::g_pszPlayer, nlohmann::json::object());
    if (l_jP.value(toms::field::g_pszUnarmed, false)) m_oGear.f_Equipped().m_strWeaponId.clear();
    for (const std::string& l_strId : f_Strings(l_jP, toms::field::g_pszGive)) m_oStory.f_DebugGive(l_strId);
    for (const std::string& l_strId : f_Strings(l_jP, toms::field::g_pszEquip))
        if (!f_DebugEquip(l_strId)) return f_ScenarioBad(l_strError, "no equipment \"" + l_strId + "\" in data/items.json");
    if (l_jP.contains(toms::field::g_pszX)) m_oPl.m_iX = l_jP[toms::field::g_pszX].get<int>();
    if (l_jP.contains(toms::field::g_pszY)) m_oPl.m_iY = l_jP[toms::field::g_pszY].get<int>();
    if (l_jP.contains(toms::field::g_pszMaxhp)) m_oPl.m_iMaxhp = l_jP[toms::field::g_pszMaxhp].get<int>();
    if (l_jP.contains(toms::field::g_pszHp)) m_oPl.m_iHp = l_jP[toms::field::g_pszHp].get<int>();
    if (l_jP.contains(toms::field::g_pszAtk)) m_oPl.m_iAtk = l_jP[toms::field::g_pszAtk].get<int>();
    if (l_jP.contains(toms::field::g_pszDef)) m_oPl.m_iDef = l_jP[toms::field::g_pszDef].get<int>();
    if (l_jP.contains(toms::field::g_pszGold)) m_oPl.m_iGold = l_jP[toms::field::g_pszGold].get<int>();
    if (l_jP.contains(toms::field::g_pszExp)) m_oPl.m_iExp = l_jP[toms::field::g_pszExp].get<int>();
    if (l_jP.contains(toms::field::g_pszLv)) m_oPl.m_iLv = l_jP[toms::field::g_pszLv].get<int>();
    if (l_jP.contains(toms::field::g_pszMp)) m_oPl.m_iMp = l_jP[toms::field::g_pszMp].get<int>();   // the MP to start with (docs/gameplay/33)
    if (l_jP.contains(toms::field::g_pszCrystals)) m_oPl.m_iCrystals = std::max(0, l_jP[toms::field::g_pszCrystals].get<int>());
    if (l_jP.contains(toms::field::g_pszAttrPoints)) m_oPl.m_iAttrPoints = std::max(0, l_jP[toms::field::g_pszAttrPoints].get<int>());   // to place on the Status tab
    if (l_jP.contains(toms::field::g_pszKeys)) {
        const nlohmann::json& l_jK = l_jP[toms::field::g_pszKeys];
        m_oPl.m_iKeyYellow = l_jK.value(toms::field::g_pszYellow, m_oPl.m_iKeyYellow);
        m_oPl.m_iKeyBlue = l_jK.value(toms::field::g_pszBlue, m_oPl.m_iKeyBlue);
        m_oPl.m_iKeyRed = l_jK.value(toms::field::g_pszRed, m_oPl.m_iKeyRed);
    }
    if (l_jP.contains(toms::field::g_pszAttrs))
        for (auto l_oIt = l_jP[toms::field::g_pszAttrs].begin(); l_oIt != l_jP[toms::field::g_pszAttrs].end(); ++l_oIt) m_oPl.m_mapAttrs[l_oIt.key()] = l_oIt.value().get<int>();
    if (l_jP.contains(toms::field::g_pszInventory)) m_oPl.m_vInv = f_Strings(l_jP, toms::field::g_pszInventory);
    if (l_jP.contains(toms::field::g_pszWeaponLevel) && l_jP[toms::field::g_pszWeaponLevel].is_object())   // its level (the EXP that reaches it); then "weaponExp" may set more (docs/gameplay/30)
        for (auto l_oIt = l_jP[toms::field::g_pszWeaponLevel].begin(); l_oIt != l_jP[toms::field::g_pszWeaponLevel].end(); ++l_oIt) {
            m_oWeaponLevels.f_Exp()[l_oIt.key()] = toms::f_WeaponExpForLevel(m_oTuning.m_oWeaponPlay.f_Get(l_oIt.key()), l_oIt.value().get<int>());
            m_oWeaponLevels.f_Levels()[l_oIt.key()] = l_oIt.value().get<int>();   // as if the smith had raised it (docs/gameplay/30)
        }
    if (l_jP.contains(toms::field::g_pszWeaponExp) && l_jP[toms::field::g_pszWeaponExp].is_object())   // each weapon's EXP (docs/gameplay/17 §19)
        for (auto l_oIt = l_jP[toms::field::g_pszWeaponExp].begin(); l_oIt != l_jP[toms::field::g_pszWeaponExp].end(); ++l_oIt) m_oWeaponLevels.f_Exp()[l_oIt.key()] = l_oIt.value().get<int>();

    return true;
}

void cGame::f_StepScenarioActs() {
    if (m_oScenario.m_vScenarioActs.empty()) return;
    const int l_iFrame = ++m_oScenario.m_iScenarioFrame;
    for (const sScenarioAct& l_oA : m_oScenario.m_vScenarioActs)
        if (l_oA.m_iFrame == l_iFrame) {
            std::fprintf(stderr, "[scenario] act %s:%d @%d\n", l_oA.m_strName.c_str(), l_oA.m_iArg, l_iFrame);
            if (l_oA.m_strName == toms::scenario_act::g_pszWinFight) f_DebugForceWin();   // the fight now is won / lost at once
            else if (l_oA.m_strName == toms::scenario_act::g_pszLoseFight) f_DebugForceLose();
            else if (l_oA.m_strName == toms::scenario_act::g_pszReloadRun) m_oUi.f_ApplyLoadedRun(m_oMeta, toms::f_RunFromJson(toms::f_ToJson(m_oUi.f_RunSaveFromState())), 0, m_oSave.m_iPlayTimeSec);
            else if (l_oA.m_strName == toms::scenario_act::g_pszJobLevel) m_oWork.f_DebugLevel(l_oA.m_iArg);
            else if (l_oA.m_strName == toms::scenario_act::g_pszFinishJob) m_oWork.f_DebugFinish(l_oA.m_iArg);   // the town's job: over with this score
            else if (l_oA.m_strName == toms::scenario_act::g_pszTakeStairs) {
                const std::string l_strTo = l_oA.m_iArg ? m_oSt.m_strUp : m_oSt.m_strDown;
                if (!l_strTo.empty() && (!l_oA.m_iArg || m_oFloorRules.f_StairGuard().empty())) {   // (a boss before it keeps the way up shut)
                    m_oBus.f_Publish(toms::sStairsAsked{l_strTo, l_oA.m_iArg != 0}); f_ConfirmStageTransition(); }
            }
            else f_UiEvent(l_oA.m_strName, l_oA.m_iArg);
        }
}
