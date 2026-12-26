// battle_system_approach.cpp -- a close weapon jumps to its monster (docs/gameplay/41 §4; hero_approach.h), part of cBattleSystem:
// which attacks jump in, when he goes back, where he is meanwhile (on the 3D stage and on the 2D screen), his clips and dust.
#include "battle_system.h"

#include "Audio.h"
#include "actor3d.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "field_keys.h"
#include "fighter_view.h"
#include "fx_place.h"
#include "game_names.h"
#include "owned_gear.h"
#include "special_moves.h"
#include "weapon_play.h"

#include <json.hpp>
#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <string>

namespace {
const glm::vec3 g_v3Front(0.0f, 0.0f, 1.0f);   // the way the monsters look: to the stage's camera

nlohmann::json f_JumpRules(const nlohmann::json& l_jBattle) {   // battle.json "commands" "jump"
    return l_jBattle.value(toms::field::g_pszCommands, nlohmann::json::object()).value(toms::field::g_pszJump, nlohmann::json::object());
}
}  // namespace

void toms::cBattleSystem::f_SetUpApproach() { m_oApproach.f_SetRules(toms::f_ApproachRulesFromJson(f_JumpRules(m_oTuning.m_jBattleJson))); }

bool toms::cBattleSystem::f_JumpsIn() const { return m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).m_strApproach != toms::approach::g_pszShoot; }

// At once for a normal attack and an ultimate that is only a harder play; a move jumps after its introduction (f_SkillJumpsIn)
bool toms::cBattleSystem::f_ApproachFor(const toms::sCommandChoice& l_oC) const {
    if (m_oCs.m_vFoes.empty() || !f_JumpsIn()) return false;
    return l_oC.m_eDo == toms::eHeroCommand::Attack || (l_oC.m_eDo == toms::eHeroCommand::Ultimate && !f_UltimateMove());
}

void toms::cBattleSystem::f_StartApproach() {
    m_oApproach.f_Start(m_oCs.m_iTarget);
    if (m_oBView.m_bBattle3DOn) m_oShots.f_Start({m_oCs.m_iTarget}, toms::eShotKind::Beside);
}

// A move with a close weapon: its introduction on his own spot, then the jump; its attack waits for the landing
bool toms::cBattleSystem::f_SkillJumpsIn(int l_iDtMs) {
    const sCombatState::sSkillRun& l_oS = m_oCs.m_oSkill;
    if (l_oS.m_iOwner >= 0 || l_oS.m_pSpell || l_oS.m_fShare <= 0.0f || !f_JumpsIn()) return false;
    if (m_oApproach.f_There()) return m_oShots.f_On() && !m_oShots.f_Still();
    int l_iIntroMs = 0;
    for (const toms::sShowBeat& l_oB : l_oS.m_pDef->m_vFinish)
        if (l_oB.m_strWhat == toms::field::g_pszIntro) l_iIntroMs = std::max(l_iIntroMs, l_oB.m_iAtMs + l_oB.m_iMs);
    if (l_oS.m_iPhaseMs + l_iDtMs < l_iIntroMs) return false;
    if (!m_oApproach.f_On()) f_StartApproach();
    return true;
}

// Each frame (the fight waiting or not): he stays until the action is over and its hit has landed, then jumps back. The last
// monster down: he stays there for the slow motion and his victory
void toms::cBattleSystem::f_StepApproach(int l_iDtMs) {
    if (!m_oApproach.f_On()) return;
    if (m_oCs.m_bActive && !m_oCs.m_bWinPending) {
        const bool l_bActing = m_oCommands.f_Turn() == toms::eHeroTurn::Act;
        const bool l_bLanding = m_oCs.m_iAttackPauseMs > 0 || m_oCs.m_iHitStopMs > 0 || m_oCs.m_iSlowMs > 0 || m_oBView.m_iBlowInMs > 0;
        if (!l_bActing && !l_bLanding) m_oApproach.f_Leave();
        else if (l_bActing && !m_oBlows.f_Any() && m_oApproach.f_There() && m_oApproach.f_Foe() != m_oCs.m_iTarget && m_oCs.m_iTarget < (int)m_oCs.m_vFoes.size() && !m_oCs.m_vFoes[(size_t)m_oCs.m_iTarget].f_Down())
            f_StartApproach();   // (it fell and his move goes on: to the next one)
    }
    const toms::eApproachPhase l_eWas = m_oApproach.f_Phase();
    m_oApproach.f_Update((int)std::lround((float)l_iDtMs * f_BattleSpeed()));
    const toms::eApproachPhase l_eIs = m_oApproach.f_Phase();
    if (l_eIs == l_eWas) return;
    if (l_eIs == toms::eApproachPhase::Back && m_oShots.f_Kind() == toms::eShotKind::Beside) m_oShots.f_Release(true);
    if (l_eIs != toms::eApproachPhase::There) f_JumpDust();
}

// Off the ground and on it again: dust at his feet, his step's sound
void toms::cBattleSystem::f_JumpDust() {
    if (m_oApproach.f_Phase() == toms::eApproachPhase::Crouch) return;
    const nlohmann::json l_jJ = f_JumpRules(m_oTuning.m_jBattleJson);
    const std::string l_strSound = l_jJ.value(toms::field::g_pszSound, std::string()), l_strDust = l_jJ.value(toms::field::g_pszDust, std::string());
    if (!l_strSound.empty()) m_oAudio.f_Play(l_strSound);
    if (l_strDust.empty() || m_bNoVisuals) return;
    const float l_fScale = l_jJ.value(toms::field::g_pszDustScale, 1.0f);
    if (f_Battle3DSpritesOn()) {
        toms::sFxPlace l_oP;
        l_oP.m_bWorld = true;
        l_oP.m_v3At = f_HeroGround();
        l_oP.m_fScale = l_fScale;
        f_StartWorldFx(l_strDust, -1, l_oP);
    } else {
        const glm::vec4 l_v4B = f_FighterBox(-1);
        f_PlayBattleFxAt(l_strDust, l_v4B.x + l_v4B.z * 0.5f, l_v4B.y + l_v4B.w, false, 0, l_fScale);
    }
}

// ---- where he is ----

glm::vec3 toms::cBattleSystem::f_ApproachSpot(int l_iPlace) const {
    const glm::vec3 l_v3Home = f_Battle3DHeroHome();
    return l_iPlace < 0 ? l_v3Home : m_oApproach.f_Spot(l_v3Home, f_Battle3DMark(l_iPlace), f_Battle3DHeight(l_iPlace), g_v3Front);
}

// The ground under him: his spot, on the way, in front of the monster
glm::vec3 toms::cBattleSystem::f_HeroGround() const {
    if (m_oApproach.f_On()) return glm::mix(f_ApproachSpot(m_oApproach.f_From()), f_ApproachSpot(m_oApproach.f_To()), m_oApproach.f_Way());
    glm::vec3 l_v3At = f_Battle3DHeroHome();
    if (m_oCs.m_iTravelMs > 0) {   // a sequence goes on: he runs from where he won
        const float l_fT = (float)m_oCs.m_iTravelMs / (float)std::max(1, m_oCs.m_iTravelMsMax);
        l_v3At += m_oBView.m_v3HeroCarry * (l_fT * l_fT * (3.0f - 2.0f * l_fT));
    }
    return l_v3At;
}

glm::vec3 toms::cBattleSystem::f_Battle3DHeroFeet() const { return f_HeroGround() + glm::vec3(0.0f, m_oApproach.f_Rules().m_fArc * m_oApproach.f_Up(), 0.0f); }

glm::vec3 toms::cBattleSystem::f_FighterGround(int l_iWho) const { return l_iWho < 0 ? f_HeroGround() : f_Battle3DMark(l_iWho); }

// Without a 3D stage: across the screen to the monster's side and back, how far from his box (design pixels)
glm::vec2 toms::cBattleSystem::f_HeroAwayPx() const {
    if (!m_oApproach.f_On() || m_oBView.m_bBattle3DOn) return glm::vec2(0.0f);
    const glm::vec4 l_v4H = m_oBView.m_v4PlayerBox;
    auto l_fnAt = [&](int l_iPlace) {
        if (l_iPlace < 0) return glm::vec2(0.0f);
        const glm::vec4 l_v4F = f_FighterBox(l_iPlace);
        const float l_fSide = l_v4F.x + l_v4F.z * 0.5f >= l_v4H.x + l_v4H.z * 0.5f ? -1.0f : 1.0f;
        return glm::vec2(l_v4F.x + l_v4F.z * 0.5f + l_fSide * (l_v4F.z * 0.3f + l_v4H.z * 0.4f) - (l_v4H.x + l_v4H.z * 0.5f), l_v4F.y + l_v4F.w - (l_v4H.y + l_v4H.w));
    };
    glm::vec2 l_v2Off = glm::mix(l_fnAt(m_oApproach.f_From()), l_fnAt(m_oApproach.f_To()), m_oApproach.f_Way()) - glm::vec2(0.0f, l_v4H.w * 0.2f * m_oApproach.f_Up());
    l_v2Off.y = std::max(l_v2Off.y, std::min(0.0f, l_v4H.w * 0.2f - l_v4H.y));   // (his painted head reaches a fifth over his box: it stays on the screen)
    return l_v2Off;
}

bool toms::cBattleSystem::f_HeroAtFoe() const { return m_oApproach.f_There(); }
bool toms::cBattleSystem::f_HeroAtHome() const { return !m_oApproach.f_On(); }

// The clip of his jump now, if he has one (the 2D heroes jump in the pose they have); "" when he is not on his way
std::string toms::cBattleSystem::f_JumpClip() const {
    std::string l_strClip;
    switch (m_oApproach.f_Phase()) {
        case toms::eApproachPhase::Crouch:
        case toms::eApproachPhase::Jump: l_strClip = toms::state::g_pszJumpIn; break;
        case toms::eApproachPhase::Land: l_strClip = toms::state::g_pszLand; break;
        case toms::eApproachPhase::Back: l_strClip = toms::state::g_pszJumpBack; break;
        default: break;
    }
    return !l_strClip.empty() && m_oBView.m_upPlayerView && m_oBView.m_upPlayerView->f_Has(l_strClip) ? l_strClip : std::string();
}
