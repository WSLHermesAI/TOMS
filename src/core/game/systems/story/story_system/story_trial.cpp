// story_trial.cpp -- the reward events and the weapon trial of the start (docs/gameplay/07 phases 3 and 6), part of cStorySystem (story_system.h).
#include "story_system.h"

#include "Audio.h"
#include "arena_state.h"
#include "battle_signals.h"
#include "battle_state.h"
#include "battle_system.h"
#include "battle_tuning.h"
#include "combo_play.h"
#include "dialogue_state.h"
#include "event_bus.h"
#include "field_keys.h"
#include "game_content.h"
#include "game_events.h"
#include "game_helpers.h"
#include "hero_progress.h"
#include "item_book.h"
#include "localization.h"
#include "menu_state.h"
#include "mini_game.h"
#include "mini_game_state.h"
#include "new_run.h"
#include "owned_gear.h"
#include "player.h"
#include "res_keys.h"
#include "run_state.h"
#include "text_keys.h"

#include <cstdio>
#include <string>

using namespace toms::game_detail;

void toms::cStorySystem::f_OpenMiniGame(const std::string& l_strId) {
    const toms::sMiniGameDef* l_pDef = m_oMiniGames.f_Find(l_strId);
    if (!l_pDef) { std::fprintf(stderr, "[minigame] no \"%s\" in data/minigames.json\n", l_strId.c_str()); return; }
    if (l_pDef->m_iLimit > 0 && m_oRun.f_Counter("minigame." + l_strId) >= l_pDef->m_iLimit) {   // played out for this run
        m_vNotifications.push_back({m_oLocale.f_Tr(toms::MINIGAME_TEXT::g_pszUsedUp), 3000});
        return;
    }
    m_oMiniGame = sMiniGameState{};
    m_oMiniGame.m_bOpen = true;
    m_oMiniGame.m_strId = l_strId;
    m_oAudio.f_Play(toms::key::g_pszSfxDialoguePopup);
}

void toms::cStorySystem::f_MiniGameTap() {
    if (!m_oMiniGame.m_bOpen) return;
    const toms::sMiniGameDef* l_pDef = m_oMiniGames.f_Find(m_oMiniGame.m_strId);
    if (!l_pDef) { f_CloseMiniGame(); return; }
    if (m_oMiniGame.m_iPhase == 0) {   // start
        m_oMiniGame.m_oPlay.f_Start(l_pDef->m_oPlay, 0.0f);
        m_oMiniGame.m_iPhase = 1;
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        return;
    }
    if (m_oMiniGame.m_iPhase == 1) {
        const auto l_eT = m_oMiniGame.m_oPlay.f_Tap();
        m_oAudio.f_Play(l_eT == toms::cComboPlay::eTap::Hit ? toms::key::g_pszSfxConfirmClick : toms::key::g_pszSfxDeny);
        if (m_oMiniGame.m_oPlay.f_Done()) f_FinishMiniGame();
        return;
    }
    f_CloseMiniGame();   // the result: done
}

void toms::cStorySystem::f_FinishMiniGame() {
    const toms::sMiniGameDef* l_pDef = m_oMiniGames.f_Find(m_oMiniGame.m_strId);
    m_oMiniGame.m_iPhase = 2;
    if (!l_pDef) return;
    m_oMiniGame.m_iReward = toms::f_MiniGameReward(*l_pDef, m_oMiniGame.m_oPlay.f_Result());
    if (l_pDef->m_strCurrency == "crystals") m_oPl.m_iCrystals += m_oMiniGame.m_iReward;
    else m_oPl.m_iGold += m_oMiniGame.m_iReward;
    m_oRun.f_AddCounter("minigame." + m_oMiniGame.m_strId, 1);
    m_oAudio.f_Play(m_oMiniGame.m_iReward > 0 ? toms::key::g_pszSfxGetItem : toms::key::g_pszSfxDeny);
    m_oBus.f_Publish(toms::sProgressChanged{});
}

bool toms::cStorySystem::f_MiniGameWon() const {
    const toms::sComboResult l_oR = m_oMiniGame.m_oPlay.f_Result();
    return m_oMiniGame.m_iPhase == 2 && !l_oR.m_bFailed && l_oR.m_iPoints > 0 && l_oR.m_iHits == l_oR.m_iPoints;
}

void toms::cStorySystem::f_CloseMiniGame() {
    if (m_oMiniGame.m_iPhase == 1) return;   // playing: the play ends by itself
    const toms::sMiniGameDef* l_pDef = m_oMiniGame.m_bOpen ? m_oMiniGames.f_Find(m_oMiniGame.m_strId) : nullptr;   // (closed before it began: not won)
    const bool l_bWon = f_MiniGameWon();
    m_oMiniGame = sMiniGameState{};
    if (l_pDef) f_RunStoryActions(l_bWon ? l_pDef->m_jWonDo : l_pDef->m_jLostDo);
}

// The start story: the prologue first when the data has one (docs/gameplay/23 §4, chapter 1: the morning at home; its
// last choice takes the player to the weapon master), else the weapon master at once.
std::string toms::cStorySystem::f_TrialHowTo(const std::string& l_strWeapon) const {
    for (const sTrialWeapon& l_oW : m_oTuning.m_vTrialWeapons)
        if (l_oW.m_strId == l_strWeapon && !l_oW.m_jHowTo.is_null()) return m_oLocale.f_Field(l_oW.m_jHowTo);
    return std::string();
}

std::string toms::cStorySystem::f_TrialWeaponsAbout() const {
    std::string l_strOut;
    for (const sTrialWeapon& l_oW : m_oTuning.m_vTrialWeapons) {
        if (!l_oW.m_bOffered || l_oW.m_jAbout.is_null() || !m_oData.m_mapEquipmentDefs.count(l_oW.m_strId)) continue;
        if (!l_strOut.empty()) l_strOut += " ";   // one paragraph, as the master says it
        l_strOut += m_oLocale.f_Field(l_oW.m_jAbout);
    }
    return l_strOut;
}

void toms::cStorySystem::f_StartWeaponTrial() {
    m_setTutorialSeen.clear();
    m_oBus.f_Publish(toms::sFightSoon{m_oTuning.m_oTutorial.m_strEnemy});   // its files come during the talk
    f_StartDialogue(f_ReadDialogue("prologue_morning").is_object() ? "prologue_morning" : "weapon_master");
}

void toms::cStorySystem::f_TryWeapon(const std::string& l_strWeaponId) {
    if (!m_oData.m_mapEquipmentDefs.count(l_strWeaponId)) return;
    m_oGear.f_Equipped().m_strWeaponId = l_strWeaponId;   // worn for the trial; owned only when chosen
    f_EndDialogue();
    m_oArena = sArena{};
    m_oArena.m_bOn = true;
    m_oArena.m_bTrial = true;
    m_oArena.m_vEnemies = {m_oTuning.m_oTutorial.m_strEnemy};   // the tutorial's monster, gentler (battle.json "tutorial")
    m_oArena.m_jOverrides = m_oTuning.m_oTutorial.m_jOverrides;
    m_oBus.f_Publish(sArenaNextAsked{});
    m_oBattleSys.f_TutorialGoTo(0);
    m_oCs.m_strLog = m_oLocale.f_Tr(toms::TRIAL_TEXT::g_pszFightLog);
}

void toms::cStorySystem::f_EndWeaponTrialFight() {
    m_oArena = sArena{};
    m_oCs = sCombatState{};
    m_oPl.m_iHp = m_oProgress.f_EffectiveMaxHp();
    f_StartDialogue("weapon_master");
    if (m_oDlg.m_bInDialogue) { m_oDlg.m_strDlgNode = "after"; f_EnterNode(m_oDlg.m_strDlgNode); }
}

void toms::cStorySystem::f_ChooseWeapon() {
    const std::string l_strChosen = m_oGear.f_Equipped().m_strWeaponId.empty() ? std::string(toms::g_pszStartWeapon) : m_oGear.f_Equipped().m_strWeaponId;
    m_oGear.f_Owned().clear();              // only the chosen weapon goes with the player
    m_oProgress.f_OwnGear(l_strChosen, true);
    m_oMenuState.m_bNewsGear = false;
    m_oRun.f_SetFlag("start.weapon." + l_strChosen);
    f_EndDialogue();
    m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszItemTitle), f_TrParam(m_oLocale.f_Tr(toms::TRIAL_TEXT::g_pszChosen), toms::field::g_pszName, m_oItems.f_Name(l_strChosen, m_oLocale))});   // (a dialog: announce.h)
    m_oBus.f_Publish(toms::sProgressChanged{});
}
