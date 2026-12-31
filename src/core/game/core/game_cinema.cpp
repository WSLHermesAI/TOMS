// game_cinema.cpp -- the game and its cinematics (systems/cinema/cinema_system.h, docs/gameplay/48_CINEMATIC_STORY.md §7): an event's scene
// started, what the scene asks for answered (its place, its fight, its story), and the event finished when it was seen.
#include "game.h"

#include "actor_book.h"
#include "actor_cast.h"
#include "battle_state.h"
#include "battle_system.h"
#include "bond_names.h"
#include "cinema_names.h"
#include "cinema_system.h"
#include "field_keys.h"
#include "file_gate.h"
#include "floor_rules.h"
#include "game_art.h"
#include "game_internal.h"
#include "game_names.h"
#include "res_keys.h"
#include "scene_book.h"
#include "story_signals.h"
#include "story_system.h"
#include "town_view.h"

#include <json.hpp>

#include <algorithm>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

using namespace toms::game_detail;

// An event's "cinematic" action; null: it has none
static nlohmann::json f_SceneActionOf(const std::map<std::string, toms::sEventDef>& l_mapDefs, const std::string& l_strEvent) {
    const auto l_itD = l_mapDefs.find(l_strEvent);
    return l_itD == l_mapDefs.end() ? nlohmann::json() : toms::cSceneBook::f_ActionIn(l_itD->second.m_jActions);
}

nlohmann::json cGame::f_ReadScene(const std::string& l_strScene) const {
    if (l_strScene.empty()) return nlohmann::json();
    return toms::cSceneBook::f_ForNow(toms::f_ReadJsonFileSafe(m_oArt.f_PathFor(toms::pattern::g_pszCinematic, l_strScene)), [this](const nlohmann::json& l_jC) {
        return toms::f_Evaluate(l_jC, cGameConditionContext(m_oPl, m_oMeta, m_mapMissionTrackers, m_oRun, m_oGear.f_Equipped()));
    });
}

void cGame::f_SetUpCinema() {
    toms::sCinemaAnswers l_oA;
    l_oA.m_fnPlace = [this](const std::string& l_strPlace) {
        static const nlohmann::json l_jTown = {{toms::field::g_pszId, toms::cinema_word::g_pszTown}};
        if (l_strPlace == toms::cinema_word::g_pszTown) return m_oTown.f_Has() && !m_oTown.f_Locked() ? &l_jTown : nullptr;
        return m_oBattleSys.f_PlaceNamed(l_strPlace);
    };
    l_oA.m_fnLoadFx = [this] { m_oBattleSys.f_LoadBattleFxFile(); };
    l_oA.m_fnNameOf = [this](const std::string& l_strActor) {
        for (const auto& [l_strId, l_jT] : m_oData.m_mapEnemyTpl)
            if (m_oCast.f_Book().f_Monster(l_strId) == l_strActor) return m_oLocale.f_Field(l_jT.value(toms::field::g_pszName, nlohmann::json()));
        return std::string();
    };
    l_oA.m_fnStory = [this](const nlohmann::json& l_jAction) { m_oStory.f_RunStoryActions(l_jAction); };
    l_oA.m_fnFight = [this](const nlohmann::json& l_jMonsters, const std::string& l_strPlace) { f_SceneFight(l_jMonsters, l_strPlace); };
    l_oA.m_fnEnd = [this](const std::string& l_strScene, const std::string& l_strFor, bool l_bSeen) {
        m_oRun.f_SetFlag(toms::run_flag::g_pszSceneAgain + l_strScene, !l_bSeen);   // its fight lost: the next try starts before the fight
        if (l_bSeen) m_oCinemaRun.m_strEnded = l_strFor;                             // (finished in f_StepCinema: the scene is still on its way out here)
        m_oBus.f_Publish(toms::sProgressChanged{});
    };
    m_oCinema.f_SetAnswers(std::move(l_oA));
    m_vStoryAnswers.push_back(m_oBus.f_Listen<toms::sCinematicAsked>([this](const toms::sCinematicAsked& l_oE) {
        if (m_oCinemaRun.m_strShownFor.empty() && !f_StartScene(l_oE.m_strScene, std::string()) && !l_oE.m_strTalk.empty())
            m_oStory.f_RunDialogueAction({{toms::field::g_pszType, toms::story_action::g_pszStartDialogue}, {toms::field::g_pszDialogue, l_oE.m_strTalk}});
    }));
    m_vStoryAnswers.push_back(m_oBus.f_Listen<toms::sEndingSceneAsked>([this](const toms::sEndingSceneAsked& l_oE) { m_oEndingScene = {l_oE.m_strEnding, l_oE.m_strScene}; }));
}

// An ending waiting: once nothing else plays its cut scene, then its page (docs/gameplay/48 §9)
void cGame::f_StepEndingScene() {
    if (m_oEndingScene.m_strEnding.empty() || m_oCinema.f_On()) return;
    if (const std::string l_strScene = std::exchange(m_oEndingScene.m_strScene, std::string()); !l_strScene.empty() && f_StartScene(l_strScene, std::string())) return;
    m_oStory.f_ShowEnding(std::exchange(m_oEndingScene.m_strEnding, std::string()));
}

bool cGame::f_StartScene(const std::string& l_strScene, const std::string& l_strEvent) {
    if (!m_oCinema.f_CanPlay() || m_oCinema.f_On() || f_AutoRunning() || f_Replaying()) return false;   // (nobody watches: the talk instead)
    const nlohmann::json l_jScene = f_ReadScene(l_strScene);
    if (!l_jScene.is_object()) { std::fprintf(stderr, "[cinema] no scene \"%s\"\n", l_strScene.c_str()); return false; }
    const toms::sScene l_oScene = toms::cSceneBook::f_Read(l_jScene);
    std::vector<std::string> l_vParts = {toms::download_part::g_pszScene + l_strScene};   // the web: checked again, as a battle does (another weapon put on since)
    l_vParts.push_back(std::string(toms::download_part::g_pszGear) + m_oGear.f_WeaponKey());
    if (l_oScene.m_strPlace == toms::cinema_word::g_pszTown) l_vParts.push_back(toms::download_part::g_pszTown);
    m_oFileGate.f_GateOn(l_vParts, true);
    f_SetSceneSpot(l_jScene);
    m_oCinemaRun = toms::sCinemaRun{};
    f_CancelWalk();
    return m_oCinema.f_Start(l_jScene, m_oRun.f_Flag(toms::run_flag::g_pszSceneAgain + l_oScene.m_strId) ? l_oScene.f_Again() : 0, l_strEvent);
}

bool cGame::f_PlayEventScene(const std::string& l_strEvent) {
    const nlohmann::json l_jA = f_SceneActionOf(m_oData.m_mapEventDefs, l_strEvent);
    if (!l_jA.is_object() || m_oCinemaRun.m_strShownFor == l_strEvent) return false;
    if (m_oRun.f_EventFinished(l_strEvent) && !m_oStory.f_CanRepeat(l_strEvent)) return false;
    return f_StartScene(l_jA.value(toms::field::g_pszScene, std::string()), l_strEvent);
}

// The files of the floor's scenes, asked for as it is entered: a scene opens without a wait
void cGame::f_CinemaAhead() {
    if (!m_oCinema.f_CanPlay()) return;
    for (const sEntity& l_oE : m_oSt.m_vEntities) {
        const nlohmann::json l_jA = l_oE.m_bConsumed ? nlohmann::json() : f_SceneActionOf(m_oData.m_mapEventDefs, l_oE.m_strId);
        if (!l_jA.is_object()) continue;
        const nlohmann::json l_jUses = toms::cSceneBook::f_Uses(f_ReadScene(l_jA.value(toms::field::g_pszScene, std::string())));
        for (const auto& l_jName : l_jUses[toms::field::g_pszActors]) m_oCast.f_Ahead(m_oCast.f_Book().f_Find(l_jName.get<std::string>()));
        m_oCast.f_Ahead(m_oCast.f_Hero(m_oGear.f_Equipped().m_strWeaponId, false));
    }
}

void cGame::f_SceneFight(const nlohmann::json& l_jMonsters, const std::string& l_strPlace) {
    std::vector<sEnemyInst> l_vFoes;
    for (const auto& l_jM : l_jMonsters.is_array() ? l_jMonsters : nlohmann::json::array()) {
        const std::string l_strId = l_jM.is_string() ? l_jM.get<std::string>() : l_jM.value(toms::field::g_pszEnemy, std::string());
        sEnemyInst l_oE;
        if (!m_oFloorRules.f_EnemyFromData(l_strId, l_jM.is_object() ? l_jM : nlohmann::json::object(), l_oE)) { std::fprintf(stderr, "[cinema] no monster \"%s\"\n", l_strId.c_str()); continue; }
        l_oE.m_iX = l_oE.m_iY = -1;   // (it stands on no tile)
        l_vFoes.push_back(l_oE);
    }
    m_oCinemaRun.m_bFightBegan = m_oCinemaRun.m_bWon = false;
    if (l_vFoes.empty()) { m_oCinema.f_FightOver(true); return; }   // (nobody to fight: the story goes on)
    m_oBattleSys.f_AskPlace(l_strPlace);
    m_oBattleSys.f_StartCombat(l_vFoes.front(), std::vector<sEnemyInst>(l_vFoes.begin() + 1, l_vFoes.end()));
}

bool cGame::f_FightShown() const { return m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_bWinPending || m_oCs.m_iResultPauseMs > 0; }
bool cGame::f_SceneFightLeft() const { return m_oCinemaState.m_bFight && m_oCinemaRun.m_bFightBegan && !f_FightShown(); }

void cGame::f_SetSceneSpot(const nlohmann::json& l_jScene) {   // a scene in the town: the town as big as its people, its people there
    if (l_jScene.value(toms::field::g_pszPlace, std::string()) != toms::cinema_word::g_pszTown) return;
    m_oTown.f_KeepReady(1000);
    m_oCinema.f_SetTownSpot(m_oTown.f_SceneSpot(l_jScene.value(toms::field::g_pszSpots, nlohmann::json::array())));
}

void cGame::f_StepCinema(int l_iDtMs) {
    if (m_oCinema.f_On() && m_oTitle.f_IsOpen()) { m_oCinema.f_Stop(); m_oBattleSys.f_AskPlace(std::string()); }
    if (m_oCinemaState.m_bFight) {
        m_oCinemaRun.m_bFightBegan = m_oCinemaRun.m_bFightBegan || f_FightShown();
        m_oCinemaRun.m_bWon = m_oCinemaRun.m_bWon || m_oCs.m_bWon;
        if (f_SceneFightLeft()) {
            m_oBattleSys.f_AskPlace(std::string());
            m_oCinema.f_FightOver(m_oCinemaRun.m_bWon);
        }
    }
    m_oCinema.f_Update(l_iDtMs);
    f_FinishSceneEvent();
    if (m_oTitle.f_IsOpen()) m_oEndingScene = toms::sEndingScene{};
    f_StepEndingScene();
}

void cGame::f_FinishSceneEvent() {
    if (m_oCinemaRun.m_strEnded.empty()) return;
    m_oCinemaRun.m_strShownFor = std::exchange(m_oCinemaRun.m_strEnded, std::string());   // the event itself, now without its scene
    for (const auto& l_spO : std::vector<std::shared_ptr<cMapObject>>(m_oFloor.f_Objects())) {
        const sEntity* l_pE = l_spO->f_Entity();
        if (!l_pE || l_pE->m_bConsumed || l_pE->m_strId != m_oCinemaRun.m_strShownFor) continue;
        l_spO->f_OnTouch(l_pE->m_iX, l_pE->m_iY);
        break;
    }
    m_oCinemaRun.m_strShownFor.clear();
}

// A test scenario's scene (docs/gameplay/08_TEST_SCENARIOS.md)
bool cGame::f_ScenarioCinematic(const nlohmann::json& l_jC, std::string& l_strError) {
    const std::string l_strEvent = l_jC.value(toms::field::g_pszEvent, std::string());
    if (!l_strEvent.empty()) {   // the hero steps on the event's tile, as in play
        for (const auto& l_spO : std::vector<std::shared_ptr<cMapObject>>(m_oFloor.f_Objects())) {
            const sEntity* l_pE = l_spO->f_Entity();
            if (!l_pE || l_pE->m_strId != l_strEvent) continue;
            m_oPl.m_iX = l_pE->m_iX;
            m_oPl.m_iY = l_pE->m_iY;
            l_spO->f_OnTouch(l_pE->m_iX, l_pE->m_iY);
            return true;
        }
        l_strError = "the floor has no event \"" + l_strEvent + "\"";
        return false;
    }
    const nlohmann::json l_jScene = f_ReadScene(l_jC.value(toms::field::g_pszScene, std::string()));
    f_SetSceneSpot(l_jScene);
    const int l_iStep = toms::cSceneBook::f_Read(l_jScene).f_Step(l_jC.value(toms::field::g_pszStep, std::string()));
    if (l_jScene.is_object() && m_oCinema.f_Start(l_jScene, std::max(0, l_iStep), std::string())) return true;
    l_strError = "the cinematic cannot be played (no such scene, or no 3D: \"battle3d\" and \"actors3d\" must be true)";
    return false;
}
