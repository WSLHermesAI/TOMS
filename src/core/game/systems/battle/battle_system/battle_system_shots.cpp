// battle_system_shots.cpp -- when the camera goes behind the hero (docs/gameplay/41 §5; battle_shots.h), part of cBattleSystem:
// which commands are a shot and at whom, when it is over, and the shot laid over the stage's own view.
#include "battle_system.h"

#include "dodge_game.h"
#include "attack_moment.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "game_names.h"
#include "game_settings.h"
#include "magic_book.h"
#include "owned_gear.h"
#include "render_iface.h"
#include "scene_view.h"
#include "touch_play.h"
#include "weapon_play.h"

#include <glm/glm.hpp>

#include <algorithm>
#include <vector>

// A shooting weapon's attack or ultimate, and any spell; only a 3D stage has a camera to move
bool toms::cBattleSystem::f_ShotFor(const toms::sCommandChoice& l_oC, std::vector<int>& l_vTargets) const {
    if (!m_oBView.m_bBattle3DOn || m_bFixedTimes || m_oCs.m_vFoes.empty()) return false;   // (an auto-play run waits for no camera)
    const bool l_bSpell = l_oC.m_eDo == toms::eHeroCommand::Spell;
    const bool l_bAttack = l_oC.m_eDo == toms::eHeroCommand::Attack || l_oC.m_eDo == toms::eHeroCommand::Ultimate || l_oC.m_eDo == toms::eHeroCommand::Move;
    if (!l_bSpell && !(l_bAttack && m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).m_strApproach == toms::approach::g_pszShoot)) return false;
    const toms::sSpellDef* l_pS = l_bSpell ? m_oTuning.m_oMagic.f_Find(l_oC.m_strId) : nullptr;
    l_vTargets.clear();
    if (l_pS && l_pS->m_bAll)   // the whole group: its middle
        for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size(); l_nI++) if (!m_oCs.m_vFoes[l_nI].f_Down()) l_vTargets.push_back((int)l_nI);
    if (l_vTargets.empty()) l_vTargets.push_back(std::clamp(m_oCs.m_iTarget, 0, (int)m_oCs.m_vFoes.size() - 1));
    return true;
}

// Close on the monster picked in the menu, and on a monster that attacks until its hit lands (the owner, 2026-12-26)
void toms::cBattleSystem::f_StepCloseup(int l_iDtMs) {
    int l_iFoe = -1;
    glm::vec2 l_v2At(0.0f);
    if (m_oBView.m_bBattle3DOn && m_oCs.m_bActive && !m_oCs.m_bWinPending) {
        const toms::eCommandPage l_eP = m_oCommands.f_Page();
        if (f_MomentOn()) { if (m_oAttackMoment.f_State().m_iPhase < 2) l_iFoe = m_oAttackMoment.f_State().m_iFoe; }
        else if (f_DodgeOn()) { if (!m_upDodge->f_Hiding()) l_iFoe = m_upDodge->f_Foe(); }
        else if (m_oCommands.f_Choosing() && (l_eP == toms::eCommandPage::Target || l_eP == toms::eCommandPage::Attack)) {
            l_iFoe = l_eP == toms::eCommandPage::Target ? m_oCommands.f_Foe() : m_oCs.m_iTarget;
            l_v2At = m_oCloseup.f_BesideMenu(m_pRen && m_pRen->f_Height() > m_pRen->f_Width());
        }
    }
    m_oCloseup.f_Want(l_iFoe < (int)m_oCs.m_vFoes.size() ? l_iFoe : -1, l_v2At);
    m_oCloseup.f_Update(l_iDtMs);
}

void toms::cBattleSystem::f_ApplyCloseup(sBattle3DCamera& l_oC, const glm::vec2& l_v2Tan) const {
    const float l_fK = m_oCloseup.f_Weight(m_oSettings.m_bReduceEffects);
    if (l_fK <= 0.0f || m_oCloseup.f_Foe() >= (int)m_oCs.m_vFoes.size() || l_v2Tan.x <= 0.0f || l_v2Tan.y <= 0.0f) return;
    std::vector<toms::sShotSubject> l_vFoes;
    for (int l_iI = 0; l_iI < (int)m_oCs.m_vFoes.size(); l_iI++) l_vFoes.push_back({f_Battle3DMark(l_iI), f_Battle3DHeight(l_iI)});
    const toms::sShotView l_oV = m_oCloseup.f_View(l_vFoes, l_oC.m_v3Eye, l_v2Tan);
    l_oC.m_v3Eye = glm::mix(l_oC.m_v3Eye, l_oV.m_v3Eye, l_fK);
    l_oC.m_v3Look = glm::mix(l_oC.m_v3Look, l_oV.m_v3Look, l_fK);
}

// The shot stays until the action is over and its hit has landed, then goes back
void toms::cBattleSystem::f_StepShots(int l_iDtMs) {
    f_StepCloseup(l_iDtMs);
    if (m_oShots.f_Kind() == toms::eShotKind::Beside) {   // beside him: until he jumps back (f_StepApproach); his victory in the stage's own view
        if (m_oShots.f_On() && (!m_oApproach.f_On() || m_oCs.m_iTravelMs > 0 || (m_oCs.m_iSlowMs <= 0 && (m_oCs.m_bWinPending || !m_oCs.m_bActive)))) m_oShots.f_Release(true);
    } else if (m_oShots.f_On()) {
        const bool l_bActing = m_oCs.m_bActive && !m_oCs.m_bWinPending && m_oCommands.f_Turn() == toms::eHeroTurn::Act;
        const bool l_bLanding = m_oCs.m_iAttackPauseMs > 0 || m_oCs.m_iHitStopMs > 0 || m_oCs.m_iSlowMs > 0 || m_oBView.m_iBlowInMs > 0;
        if (f_MomentOn() || f_DodgeOn() || m_oCs.m_iIntroFoeFire >= 0 || m_oCs.m_iTravelMs > 0) m_oShots.f_Release(true);   // a monster attacks: the camera is its
        else if (!l_bActing && !l_bLanding) m_oShots.f_Release();
        // his move goes on at another monster (the first one fell)
        else if (l_bActing && m_oCs.m_oSkill.m_bOn && m_oShots.f_Targets().size() == 1 && m_oCs.m_iTarget != m_oShots.f_Targets()[0]) m_oShots.f_Turn({m_oCs.m_iTarget});
    }
    const toms::cTouchPlay& l_oP = m_oCs.m_oTouch;
    const float l_fPull = l_oP.f_Running() && l_oP.f_Aiming() ? l_oP.f_Charge() : 0.0f;
    m_oShots.f_Update(l_iDtMs, l_fPull);
}

void toms::cBattleSystem::f_ApplyShot(sBattle3DCamera& l_oC, const glm::vec2& l_v2Tan, const glm::vec3& l_v3Sway) const {
    const float l_fK = m_oShots.f_Weight(m_oSettings.m_bReduceEffects);
    if (l_fK <= 0.0f || m_oCs.m_vFoes.empty() || l_v2Tan.x <= 0.0f || l_v2Tan.y <= 0.0f) return;
    auto l_fnStand = [this](const std::vector<int>& l_vWho) {
        std::vector<toms::sShotSubject> l_vOut;
        for (int l_iI : l_vWho) if (l_iI >= 0 && l_iI < (int)m_oCs.m_vFoes.size()) l_vOut.push_back({f_Battle3DMark(l_iI), f_Battle3DHeight(l_iI)});
        return l_vOut;
    };
    const std::vector<toms::sShotSubject> l_vOn = l_fnStand(m_oShots.f_Targets());
    if (l_vOn.empty()) return;
    const float l_fHeroH = f_Battle3DHeight(-1);
    toms::sShotView l_oV = m_oShots.f_Kind() == toms::eShotKind::Beside
        ? m_oShots.f_ViewBeside({f_ApproachSpot(m_oApproach.f_Phase() == toms::eApproachPhase::Back ? -1 : m_oApproach.f_From()), l_fHeroH}, {f_ApproachSpot(m_oShots.f_Targets()[0]), l_fHeroH}, l_vOn[0],
                                m_oApproach.f_On() ? m_oApproach.f_CameraWay() : 1.0f, l_v2Tan)
        : m_oShots.f_View({f_Battle3DHeroFeet(), l_fHeroH}, l_vOn, l_fnStand(m_oShots.f_TargetsBefore()), l_v2Tan);
    const glm::vec3 l_v3Rise = (f_Battle3DHeroFeet() - f_HeroGround()) * 0.7f;   // up with his jump
    l_oV.m_v3Eye += l_v3Rise;
    l_oV.m_v3Look += l_v3Rise;
    l_oC.m_v3Eye = glm::mix(l_oC.m_v3Eye, l_oV.m_v3Eye + l_v3Sway, l_fK);
    l_oC.m_v3Look = glm::mix(l_oC.m_v3Look, l_oV.m_v3Look, l_fK);
}

bool toms::cBattleSystem::f_ShotShown() const {
    if (!m_pRen || !m_oBView.m_bBattle3DOn || m_oShots.f_Weight(false) < 1.0f || m_oShots.f_Targets().empty()) return false;
    glm::vec2 l_v2Low(1e9f), l_v2High(-1e9f);
    for (int l_iI : m_oShots.f_Targets()) {
        const glm::vec4 l_v4B = f_FighterBox(l_iI);
        l_v2Low = glm::min(l_v2Low, glm::vec2(l_v4B.x, l_v4B.y));
        l_v2High = glm::max(l_v2High, glm::vec2(l_v4B.x + l_v4B.z, l_v4B.y + l_v4B.w));
    }
    const glm::vec2 l_v2Size((float)m_pRen->f_Width(), (float)m_pRen->f_Height()), l_v2Off = glm::abs((l_v2Low + l_v2High) * 0.5f - l_v2Size * 0.5f);
    const glm::vec4 l_v4Hero = f_FighterBox(-1);
    if (m_oShots.f_Kind() == toms::eShotKind::Beside)   // both of them whole, he at the left of it
        return l_v2Low.x >= 0.0f && l_v2High.x <= l_v2Size.x && l_v4Hero.x >= 0.0f && l_v4Hero.x + l_v4Hero.z * 0.5f < (l_v2Low.x + l_v2High.x) * 0.5f && l_v4Hero.y >= 0.0f && l_v4Hero.y + l_v4Hero.w <= l_v2Size.y;
    return l_v2Low.x >= 0.0f && l_v2High.x <= l_v2Size.x && l_v2Off.x < l_v2Size.x * 0.12f && l_v2Off.y < l_v2Size.y * 0.12f && l_v4Hero.x + l_v4Hero.z * 0.5f < l_v2Size.x * 0.5f;
}
