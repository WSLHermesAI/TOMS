// game_quick_kill.cpp -- the game's side of a far weaker monster cut down on the map (docs/gameplay/58_QUICK_KILL.md; quick_kill.h
// has the rule and the clock): the question, the win given without a battle, the sounds.
#include "game_internal.h"   // game.h, game_helpers.h
#include "Audio.h"
#include "battle_state.h"
#include "battle_system.h"
#include "battle_tuning.h"
#include "event_bus.h"
#include "field_keys.h"
#include "floor_rules.h"
#include "floor_signals.h"
#include "game_content.h"
#include "game_events.h"
#include "arena_state.h"
#include "hero_progress.h"
#include "item_book.h"
#include "player.h"
#include "localization.h"
#include "names/quick_names.h"
#include "quick_kill.h"
#include "res_keys.h"
#include "stage.h"
#include "text_keys.h"
#include "travel_state.h"
#include "walk_state.h"

using namespace toms::game_detail;

void cGame::f_LoadQuickKill() {
    m_oQuickKill.f_Load(m_oTuning.m_jBattleJson.value(toms::field::g_pszQuickKill, nlohmann::json()));
    m_oQuickKill.f_SetOnCut([this] { m_oAudio.f_Play(toms::key::g_pszSfxBattleHit); });
    m_oQuickKill.f_SetOnOver([this] { f_GiveQuickKill(); });
}

// A monster touched: far too weak for him, and the player is asked instead of the fight starting. True: asked.
bool cGame::f_OfferQuickKill(const sEnemyInst& l_oFoe, const std::vector<sEnemyInst>& l_vParty) {
    if (m_oArena.m_bOn || f_AutoRunning()) return false;   // (an auto-play run measures the fights themselves)
    std::vector<toms::sQuickFoe> l_vFoes{m_oBattleSys.f_QuickFoe(l_oFoe)};
    for (const sEnemyInst& l_oM : l_vParty) l_vFoes.push_back(m_oBattleSys.f_QuickFoe(l_oM));
    if (!m_oQuickKill.f_Easy(l_vFoes, m_oProgress.f_EffectiveMaxHp())) return false;
    int l_iAt = -1;
    for (size_t l_nI = 0; l_nI < m_oSt.m_vEntities.size(); l_nI++) {
        const sEntity& l_oE = m_oSt.m_vEntities[l_nI];
        if (!l_oE.m_bConsumed && l_oE.m_iX == l_oFoe.m_iX && l_oE.m_iY == l_oFoe.m_iY && l_oE.m_strId == l_oFoe.m_strId) l_iAt = (int)l_nI;
    }
    if (l_iAt < 0) return false;
    toms::sNotice l_oN;
    l_oN.m_strTitle = m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszQuickTitle);
    l_oN.m_strBody = toms::f_FillText(m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszQuickBody), {{toms::field::g_pszName, l_oFoe.m_strName}});
    l_oN.m_strYes = m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszQuickYes);
    l_oN.m_strOk = m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszQuickNo);
    const std::string l_strFloor = m_oSt.m_strId;
    l_oN.m_fnYes = [this, l_iAt, l_strFloor] {
        if (m_oSt.m_strId != l_strFloor || l_iAt >= (int)m_oSt.m_vEntities.size() || m_oSt.m_vEntities[(size_t)l_iAt].m_bConsumed) return;
        bool l_bPaid = true;
        m_oBus.f_Publish(toms::sFightPayAsked{&l_bPaid});   // it costs a climb's stamina as a fight does
        if (!l_bPaid) return;
        const sEntity& l_oE = m_oSt.m_vEntities[(size_t)l_iAt];
        if (const glm::ivec2 l_v2To(l_oE.m_iX - m_oPl.m_iX, l_oE.m_iY - m_oPl.m_iY); l_v2To != glm::ivec2(0)) m_oWalk.m_v2HeroFace = glm::clamp(l_v2To, glm::ivec2(-1), glm::ivec2(1));
        m_oTravel.m_bCutting = true;
        m_oAudio.f_Play(toms::key::g_pszSfxSwordSlash);
        m_oQuickKill.f_Start(l_iAt);
    };
    l_oN.m_fnNo = [this, l_iAt, l_strFloor] {
        if (m_oSt.m_strId == l_strFloor && l_iAt < (int)m_oSt.m_vEntities.size() && !m_oSt.m_vEntities[(size_t)l_iAt].m_bConsumed)
            m_oFloorRules.f_EngageMonster(m_oSt.m_vEntities[(size_t)l_iAt], false);
    };
    m_oTravel.m_vNotices.push_back(std::move(l_oN));
    return true;
}

// The cut is over: the same win as a battle's (gold, EXP, drops, cards, its events), with no result screen; a line says it
void cGame::f_GiveQuickKill() {
    sEnemyInst l_oFoe;
    const int l_iAt = m_oQuickKill.f_Entity();
    if (l_iAt < 0 || l_iAt >= (int)m_oSt.m_vEntities.size() || !m_oFloorRules.f_FoeOf(m_oSt.m_vEntities[(size_t)l_iAt], l_oFoe)) return;
    m_oBattleSys.f_WinAtOnce(l_oFoe, m_oFloorRules.f_PartyOf(l_oFoe));
    const sCombatState::sResult& l_oR = m_oCs.m_oResult;
    m_vNotifications.push_back({toms::f_FillText(m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszQuickDone), {{toms::field::g_pszName, l_oFoe.m_strName},
                                {toms::field::g_pszExp, std::to_string(l_oR.m_iExp)}, {toms::field::g_pszGold, std::to_string(l_oR.m_iGold)}}), 2600});
    for (const std::string& l_strItem : l_oR.m_vDrops)
        m_vNotifications.push_back({toms::f_FillText(m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszQuickItem), {{toms::field::g_pszName, m_oItems.f_Name(l_strItem, m_oLocale)}}), 2600});
    if (!l_oR.m_strCard.empty()) m_vNotifications.push_back({l_oR.m_strCard, 2600});
}

void cGame::f_StepQuickKill(int l_iDtMs) {
    m_oQuickKill.f_Update(l_iDtMs);
    m_oTravel.m_bCutting = m_oQuickKill.f_On();
    m_oWalk.m_bCutting = m_oQuickKill.f_On();
    m_oWalk.m_fLunge = m_oQuickKill.f_Lunge();
}
