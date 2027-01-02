// battle_system_gauntlet.cpp -- game_gauntlet.cpp's code, part of cBattleSystem (see battle_system.h).
#include "battle_system.h"

#include "actor_cast.h"

#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "game_art.h"
#include "game_content.h"
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "gauntlet_state.h"
#include "localization.h"
#include "render_iface.h"
#include "text_keys.h"   // toms::<GROUP>_TEXT: every line of text by its key
#include "ui_state.h"

#include <json.hpp>
#include <glm/glm.hpp>

#include <algorithm>
#include <string>
#include <vector>

void toms::cBattleSystem::f_StartGauntlet(const sEnemyInst& l_oBoss, const std::vector<sEnemyInst>& l_vGuards, bool l_bRounds) {
    m_oGauntlet = sGauntlet{};
    m_oGauntlet.m_bOn = true;
    // the rounds (the owner, 2026-11-28; docs/gameplay/27 §3.3): battle.json "gauntlet" "rounds" [1, 2, 4]: one monster, then
    // two together, then four, taken from the guards' kinds in turn. No "rounds", or a map's boss with "rounds": false: each guard alone, once (doc 25).
    const nlohmann::json l_jRounds = m_oTuning.m_jBattleJson.value(toms::field::g_pszGauntlet, nlohmann::json::object()).value(toms::field::g_pszRounds, nlohmann::json());
    if (l_bRounds && l_jRounds.is_array() && !l_jRounds.empty() && !l_vGuards.empty()) {
        size_t l_nNext = 0;
        for (const auto& l_jN : l_jRounds) {
            const int l_iN = std::clamp(l_jN.is_number() ? l_jN.get<int>() : 1, 1, toms::g_iMaxFoes);
            m_oGauntlet.m_vSteps.push_back(l_vGuards[l_nNext++ % l_vGuards.size()]);
            std::vector<sEnemyInst> l_vParty;
            for (int l_iK = 1; l_iK < l_iN; l_iK++) l_vParty.push_back(l_vGuards[l_nNext++ % l_vGuards.size()]);
            m_oGauntlet.m_vParties.push_back(l_vParty);
        }
    } else {
        m_oGauntlet.m_vSteps = l_vGuards;
        m_oGauntlet.m_vParties.assign(l_vGuards.size(), std::vector<sEnemyInst>{});
    }
    m_oGauntlet.m_vSteps.push_back(l_oBoss);   // the last: the boss (on the map: winning it clears its tile)
    m_oGauntlet.m_vParties.push_back(std::vector<sEnemyInst>{});
    f_BeginGauntlet();
}

void toms::cBattleSystem::f_StartPacks(const std::vector<sEnemyInst>& l_vLeads, const std::vector<std::vector<sEnemyInst>>& l_vParties) {
    if (l_vLeads.empty() || l_vLeads.size() != l_vParties.size()) return;
    m_oGauntlet = sGauntlet{};
    m_oGauntlet.m_bOn = m_oGauntlet.m_bPacks = true;
    m_oGauntlet.m_vSteps = l_vLeads;
    m_oGauntlet.m_vParties = l_vParties;
    f_BeginGauntlet();
}

void toms::cBattleSystem::f_BeginGauntlet() {
    m_oBView.m_v3BattleTravel = glm::vec3(0.0f);
    f_BattleEvent(toms::battle_event::g_pszGauntlet, -1, -1, (int)m_oGauntlet.m_vSteps.size());
    f_StartCombat(m_oGauntlet.m_vSteps[0], m_oGauntlet.m_vParties[0]);
}

// The result screen closed: a sequence goes on to its next monster -- the stage travels there (everything waits), then it
// fights; after the boss, or with no sequence, back to the map.
void toms::cBattleSystem::f_DismissVictory() {
    m_oCs.m_bWon = false;
    m_oCs.m_strLog.clear();
    if (!m_oGauntlet.m_bOn) return;
    if (m_oGauntlet.m_iStep + 1 >= (int)m_oGauntlet.m_vSteps.size()) { f_EndGauntlet(); return; }
    m_oBView.m_v3HeroCarry = f_HeroGround() - f_Battle3DHeroHome();   // (before the next fight: he runs from where he stands)
    m_oGauntlet.m_iStep++;
    const nlohmann::json l_jG = m_oTuning.m_jBattleJson.value(toms::field::g_pszGauntlet, nlohmann::json::object());
    m_oBView.m_v3TravelFrom = m_oBView.m_v3BattleTravel;
    m_oBView.m_v3TravelTo = f_GauntletStepVec() * (float)m_oGauntlet.m_iStep;
    const int l_iSuper = m_oCs.m_iSuperCharge;   // the charge points go on to the next fight (the owner, 2026-11-23)
    f_StartCombat(m_oGauntlet.m_vSteps[(size_t)m_oGauntlet.m_iStep], m_oGauntlet.m_vParties[(size_t)m_oGauntlet.m_iStep]);
    m_oCs.m_iSuperCharge = l_iSuper;
    m_oBView.m_iRunPuffStep = -1;
    // the hero back to his idle pose (the last fight's win pose holds only while its result shows)
    m_oBView.m_strBattleRigState.clear();
    f_SetBattleRigState(toms::state::g_pszIdle, true);
    m_oCs.m_iTravelMs = m_oCs.m_iTravelMsMax = std::max(0, l_jG.value(toms::field::g_pszTravelMs, 1500));
    if (m_oCs.m_iTravelMs <= 0) m_oBView.m_v3BattleTravel = m_oBView.m_v3TravelTo;
    f_BattleEvent(toms::battle_event::g_pszTravel, m_oGauntlet.m_iStep, -1, (int)m_oGauntlet.m_vSteps.size());
}

void toms::cBattleSystem::f_EndGauntlet() {
    m_oGauntlet = sGauntlet{};
    m_oBView.m_v3BattleTravel = m_oBView.m_v3TravelFrom = m_oBView.m_v3TravelTo = glm::vec3(0.0f);
}

// Each battle step while travelling: the stage's offset eases from the last monster's place to the next one's.
void toms::cBattleSystem::f_StepGauntletTravel(int l_iDtMs) {
    m_oCs.m_iTravelMs = std::max(0, m_oCs.m_iTravelMs - l_iDtMs);
    const float l_fP = 1.0f - (float)m_oCs.m_iTravelMs / (float)std::max(1, m_oCs.m_iTravelMsMax);
    const float l_fK = l_fP * l_fP * (3.0f - 2.0f * l_fP);
    m_oBView.m_v3BattleTravel = glm::mix(m_oBView.m_v3TravelFrom, m_oBView.m_v3TravelTo, l_fK);
}

// The ladder (battle.rml #gauntlet): one block a fight, top to bottom; the boss's last.
void toms::cBattleSystem::f_FillGauntletUi(toms::sUiBattle& l_oB) const {
    l_oB.m_vSteps.clear();
    if (!m_oGauntlet.m_bOn) return;
    for (size_t l_nI = 0; l_nI < m_oGauntlet.m_vSteps.size(); l_nI++) {
        const sEnemyInst& l_oE = m_oGauntlet.m_vSteps[l_nI];
        toms::sUiGauntletStep l_oS;
        l_oS.m_bBoss = !m_oGauntlet.m_bPacks && l_nI + 1 == m_oGauntlet.m_vSteps.size();
        l_oS.m_strSprite = m_oArt.f_UiSprite(l_oE.m_bBoss ? std::string("boss_demonlord") : m_oArt.f_TypeSprite("monster", l_oE.m_strId));
        const int l_iI = (int)l_nI;
        l_oS.m_strState = l_iI < m_oGauntlet.m_iStep ? toms::gauntlet_step::g_pszDone : l_iI == m_oGauntlet.m_iStep ? toms::gauntlet_step::g_pszNow : toms::gauntlet_step::g_pszNext;
        l_oS.m_strName = l_oS.m_strState == toms::gauntlet_step::g_pszNext && !m_oGauntlet.m_bPacks ? (l_oS.m_bBoss ? m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszGauntletBoss) : std::string("?")) : l_oE.m_strName;
        if (l_nI < m_oGauntlet.m_vParties.size() && !m_oGauntlet.m_vParties[l_nI].empty())   // a round of several: how many
            l_oS.m_strName += " x" + std::to_string(m_oGauntlet.m_vParties[l_nI].size() + 1);
        l_oB.m_vSteps.push_back(l_oS);
    }
}

glm::vec3 toms::cBattleSystem::f_GauntletStepVec() const {
    const nlohmann::json l_jStep = m_oTuning.m_jBattleJson.value(toms::field::g_pszGauntlet, nlohmann::json::object()).value(toms::field::g_pszStep, nlohmann::json::array({0.0, 0.0, -3.5}));
    return l_jStep.is_array() && l_jStep.size() >= 3 ? glm::vec3(l_jStep[0].get<float>(), l_jStep[1].get<float>(), l_jStep[2].get<float>())
                                                     : glm::vec3(0.0f, 0.0f, -3.5f);
}

// The monsters still to come (the owner, 2026-11-22, Q126: "show them in the distance"): each its own figure at its own place
// further on, dark -- who it is shows when it is reached (the ladder keeps it black too).
void toms::cBattleSystem::f_DrawGauntletWaiting() {
    if (!m_oGauntlet.m_bOn || !f_SceneOn() || m_oCs.m_vFoes.empty()) return;
    const glm::vec3 l_v3Base = f_Battle3DMark(0) - m_oBView.m_v3TravelTo;   // the first monster's place
    const nlohmann::json l_jG = m_oTuning.m_jBattleJson.value(toms::field::g_pszGauntlet, nlohmann::json::object());
    const float l_fShade = l_jG.value(toms::field::g_pszWaitingShade, 0.0f);
    const glm::vec4 l_v4Tint(l_fShade, l_fShade * 0.9f, l_fShade * 1.2f, l_jG.value(toms::field::g_pszWaitingAlpha, 0.85f));
    std::vector<std::unique_ptr<toms::cActor3D>>& l_vWaiting = m_oBView.m_vWaiting;
    l_vWaiting.resize(m_oGauntlet.m_vSteps.size());
    for (size_t l_nK = 0; l_nK < l_vWaiting.size(); l_nK++) {
        if (l_nK <= (size_t)m_oGauntlet.m_iStep) { l_vWaiting[l_nK].reset(); continue; }   // (reached: it is in the fight)
        const sEnemyInst& l_oE = m_oGauntlet.m_vSteps[l_nK];
        if (f_DropsIn(l_oE.m_strId)) continue;   // it will fall from the sky: not seen before, or it would seem to jump up there (the owner, 2027-01-02)
        const toms::sActorDef* l_pDef = m_oCast.f_Monster(l_oE.m_strId);
        if (!l_vWaiting[l_nK] && m_oCast.f_Ready(l_pDef)) {
            l_vWaiting[l_nK] = m_oCast.f_Make(*l_pDef);
            if (l_vWaiting[l_nK]) { l_vWaiting[l_nK]->f_Play(toms::state::g_pszIdle, true); l_vWaiting[l_nK]->f_SkipTo((float)(l_nK * 370)); }   // (not in step)
        }
        toms::cActor3D* l_pA = l_vWaiting[l_nK].get();
        if (!l_pA) continue;
        // each a little to the side of the line, left and right in turn: the one behind is not hidden by the one in front
        const float l_fSide = l_jG.value(toms::field::g_pszWaitingSide, 0.9f) * (((l_nK - (size_t)m_oGauntlet.m_iStep) % 2 == 1) ? 1.0f : -1.0f);
        const glm::vec3 l_v3At = l_v3Base + f_GauntletStepVec() * (float)l_nK + glm::vec3(l_fSide, 0.0f, 0.0f), l_v3To = f_Battle3DHeroFeet() - l_v3At;
        l_pA->f_Stand(l_v3At, std::atan2(l_v3To.x, l_v3To.z), f_FoeHeight(l_oE));
        l_pA->f_Draw(m_pRen, l_v4Tint);
    }
}

void toms::cBattleSystem::f_StepGauntletWaiting(int l_iDtMs) {
    for (const std::unique_ptr<toms::cActor3D>& l_upA : m_oBView.m_vWaiting) if (l_upA) l_upA->f_Update((float)l_iDtMs);
}
