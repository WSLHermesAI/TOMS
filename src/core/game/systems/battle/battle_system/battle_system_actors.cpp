// battle_system_actors.cpp -- the fight's 3D fighters (docs/engine/29_3D_HERO.md §4; part of cBattleSystem, see battle_system.h):
// which of them are 3D, where each stands and whom it faces, what its clips' events do, and the effects at their real places.
// An actor itself (its clips, weapon, arrow) is systems/actors/actor3d.h; the 2D fighters are battle_system_rig.cpp's.
#include "battle_system.h"

#include "Audio.h"
#include "actor_cast.h"
#include "actor_view.h"
#include "attack_moment.h"
#include "battle_node.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "field_keys.h"
#include "fx_place.h"
#include "game_content.h"
#include "game_names.h"
#include "game_settings.h"
#include "owned_gear.h"
#include "particle_fx.h"
#include "render_iface.h"
#include "resource_types.h"

#include <glm/glm.hpp>
#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>

// ---- who is 3D ----

const toms::sActorDef* toms::cBattleSystem::f_ActorDefOf(int l_iWho) const {
    return f_Battle3DSpritesOn() ? f_CastDefOf(l_iWho) : nullptr;
}

const toms::sActorDef* toms::cBattleSystem::f_CastDefOf(int l_iWho) const {
    if (l_iWho < 0) return m_oCast.f_Hero(m_oGear.f_Equipped().m_strWeaponId, false);
    return l_iWho < (int)m_oCs.m_vFoes.size() ? m_oCast.f_Monster(m_oCs.m_vFoes[(size_t)l_iWho].m_oEnemy.m_strId) : nullptr;
}

toms::cActor3D* toms::cBattleSystem::f_ActorOf(int l_iWho) const {
    const toms::cFighterView* l_pView = l_iWho < 0 ? m_oBView.m_upPlayerView.get()
                                      : l_iWho < (int)m_oBView.m_vFoeRigs.size() ? m_oBView.m_vFoeRigs[(size_t)l_iWho].m_upView.get() : nullptr;
    return l_pView ? l_pView->f_Actor() : nullptr;
}

bool toms::cBattleSystem::f_FightersIn3D() const {
    const toms::cActor3D *l_pHero = f_ActorOf(-1), *l_pFoe = f_ActorOf(0);
    return l_pHero && l_pFoe && std::cos(l_pHero->f_Yaw() - l_pFoe->f_Yaw()) < -0.95f;   // (they look opposite ways)
}

bool toms::cBattleSystem::f_StageSoon() const {
    if (!m_oBView.m_bBattle3DAllowed || m_oSettings.m_iBattle3D == 2) return false;
    return !m_oBView.m_bStageAsked || m_oBView.m_bBattle3DOn || m_oBView.m_bBattle3DComing;
}

bool toms::cBattleSystem::f_ActorSoon(int l_iWho) const {
    if (m_bNoVisuals || !f_CastDefOf(l_iWho) || !f_StageSoon()) return false;
    return !m_oBView.m_bBattle3DOn || m_oCast.f_Coming(f_ActorDefOf(l_iWho));
}

// The view it has is not the one it should have: its 3D files came, 3D was switched on or off, the stage's picture came or went
bool toms::cBattleSystem::f_ActorChanged(int l_iWho) const {
    const bool l_bWant = m_oCast.f_Ready(f_ActorDefOf(l_iWho));
    return l_bWant != (f_ActorOf(l_iWho) != nullptr);
}

std::unique_ptr<toms::cFighterView> toms::cBattleSystem::f_MakeActorView(int l_iWho) {
    const toms::sActorDef* l_pDef = f_ActorDefOf(l_iWho);
    if (!m_oCast.f_Ready(l_pDef)) return nullptr;
    std::unique_ptr<toms::cActor3D> l_upA = m_oCast.f_Make(*l_pDef);
    if (!l_upA) return nullptr;
    l_upA->f_SetOnEvent([this, l_iWho](const toms::sActorCue& l_oC) { f_OnActorCue(l_iWho, l_oC); });
    f_StandActor(l_iWho, *l_upA);
    return std::make_unique<toms::cActorFighterView>(std::move(l_upA));
}

// ---- its place: on its mark, facing its enemy (the owner, 2026-12-23: "make hero face to monster not camera") ----

void toms::cBattleSystem::f_StandActor(int l_iWho, toms::cActor3D& l_oA) const {
    const int l_iTo = m_oBlows.f_Any() ? m_oBlows.f_Foe() : m_oCs.m_iTarget;   // (his blow on its way: still at the one it goes to)
    const int l_iTarget = std::clamp(l_iTo, 0, std::max(0, (int)m_oCs.m_vFoes.size() - 1));
    const float l_fTall = f_Battle3DHeight(l_iWho);
    const glm::vec3 l_v3Feet = l_iWho < 0 ? f_Battle3DHeroFeet() : f_Battle3DMark(l_iWho) + f_EntranceNow(l_iWho).m_v3Off * l_fTall;   // (a boss arriving)
    const glm::vec3 l_v3To = l_iWho < 0 ? f_Battle3DMark(l_iTarget) : f_Battle3DHeroFeet();
    const float l_fYaw = std::atan2(l_v3To.x - l_v3Feet.x, l_v3To.z - l_v3Feet.z);
    if (l_iWho < 0) l_oA.f_LimitStep(m_oApproach.f_On() ? m_oApproach.f_Rules().m_fStepM : 100.0f);   // (he is at the monster already)
    l_oA.f_Stand(l_v3Feet, l_fYaw, l_fTall);
    if (l_iWho < 0) { l_oA.f_SetTarget(f_TouchPoint(l_iTarget)); return; }
    const toms::cActor3D* l_pHero = f_ActorOf(-1);
    l_oA.f_SetTarget(l_pHero ? l_pHero->f_FxPoint() : l_v3To + glm::vec3(0.0f, f_Battle3DHeight(-1) * 0.55f, 0.0f));
}

void toms::cBattleSystem::f_DrawActor(int l_iWho) {
    toms::cActor3D* l_pA = f_ActorOf(l_iWho);
    if (!l_pA || !m_pRen) return;
    f_StandActor(l_iWho, *l_pA);
    glm::vec4 l_v4Tint(1.0f);
    if (l_iWho >= 0) {
        const float l_fLit = 1.0f - f_FoeDarkness(l_iWho);   // a boss before its banner: out of the dark
        l_v4Tint = m_oBView.m_vFoeRigs[(size_t)l_iWho].m_upView->f_Tint() * glm::vec4(glm::vec3(l_fLit), 1.0f);
        if (const int l_iFlash = m_oBView.m_vFoeRigs[(size_t)l_iWho].m_iFlashMs; l_iFlash > 0) {   // just hit
            const nlohmann::json l_jB = f_BlowRules();
            l_v4Tint *= glm::vec4(glm::vec3(1.0f + l_jB.value(toms::field::g_pszFlash, 0.0f) * (float)l_iFlash / (float)std::max(1, l_jB.value(toms::field::g_pszFlashMs, 1))), 1.0f);
        }
    }
    l_pA->f_Draw(m_pRen, l_v4Tint);
}

// ---- the blow's moment ----

// The hero's clip starts near its blow, so it touches soon after the tap (battle.json "blow": a cut within answerMs, a big one within
// blowMs; an arrow leaves within looseMs): that is when the hit shows (f_ContactMs), and the monster falls no sooner
void toms::cBattleSystem::f_HeroClipStarted() {
    toms::cActor3D* l_pA = f_ActorOf(-1);
    if (!l_pA) return;
    const nlohmann::json l_jB = f_BlowRules();
    const int l_iAsked = std::exchange(m_oBView.m_iBlowMostMs, 0);
    l_pA->f_MissNext(m_oBView.m_strBattleRigState == toms::state::g_pszMiss);
    const int l_iHit = l_pA->f_HurryToBlow(l_iAsked > 0 ? l_iAsked : l_jB.value(toms::field::g_pszBlowMs, 450), l_jB.value(toms::field::g_pszLooseMs, 50));
    if (l_iHit >= 0 && m_oBView.m_strBattleRigState == toms::state::g_pszAttack) m_oBView.m_iBlowInMs = (int)std::lround((float)l_iHit / m_oBView.m_fBattleRigSpeed);
    if (!m_oBView.m_strReleaseFx.empty() && !l_pA->f_Def().f_HasEvent(l_pA->f_Playing(), toms::actor_fx::g_pszWeaponRelease)) {
        const std::string l_strFx = std::exchange(m_oBView.m_strReleaseFx, std::string());
        f_PlayBattleFx(l_strFx, -1);
    }
}

// The weapon's effect as an attack goes off: a 3D hero's clip says when and where ("@release"), else now
void toms::cBattleSystem::f_PlayReleaseFx(const std::string& l_strFx) {
    if (f_ActorOf(-1)) m_oBView.m_strReleaseFx = l_strFx;
    else f_PlayBattleFx(l_strFx, -1);
}

// A monster attack's beat (docs/gameplay/27 §2): its clip starts so that its blow lands with the hit
void toms::cBattleSystem::f_StepBeatActor() {
    const toms::sAttackMomentState& l_oMo = m_oAttackMoment.f_State();
    for (size_t l_nI = 0; l_nI < m_oBView.m_vFoeRigs.size(); l_nI++)
        if (l_oMo.m_iFoe != (int)l_nI) m_oBView.m_vFoeRigs[l_nI].m_strBeatClip.clear();
    if (l_oMo.m_iFoe < 0 || l_oMo.m_iPhase != 1) return;
    const toms::cActor3D* l_pA = f_ActorOf(l_oMo.m_iFoe);
    if (!l_pA) return;
    sFoeRig& l_oFr = m_oBView.m_vFoeRigs[(size_t)l_oMo.m_iFoe];
    const std::string l_strClip = f_BeatClip(*l_pA);
    if (!l_oFr.m_strBeatClip.empty() || l_oMo.m_iAnswerMs - l_oMo.m_iMs > std::max(0, l_pA->f_Def().f_HitMs(l_pA->f_ClipName(l_strClip)))) return;
    l_oFr.m_strBeatClip = l_oFr.m_strRequest = l_strClip;
}

int toms::cBattleSystem::f_ClipDt(int l_iWho, int l_iDtMs) const { return f_ActorOf(l_iWho) ? std::max(l_iDtMs, m_oBView.m_iActorDt) : l_iDtMs; }

std::string toms::cBattleSystem::f_BeatClip(const toms::cActor3D& l_oA) const {
    const toms::sAttackMomentState& l_oMo = m_oAttackMoment.f_State();
    const std::string l_strPose = std::string(toms::state::g_pszAttack) + "_" + l_oMo.m_strPose;
    return !l_oMo.m_strClip.empty() && l_oA.f_Has(l_oMo.m_strClip) ? l_oMo.m_strClip : l_oA.f_Has(l_strPose) ? l_strPose : std::string(toms::state::g_pszAttack);
}

// The beat's hit lands: its clip is on its way (true: ask for none), or it came early and starts just before its blow
bool toms::cBattleSystem::f_BeatClipOn(int l_iFoe, std::string& l_strClip) {
    const toms::cActor3D* l_pA = f_ActorOf(l_iFoe);
    if (!l_pA || m_oAttackMoment.f_State().m_iFoe != l_iFoe) return false;
    sFoeRig& l_oFr = m_oBView.m_vFoeRigs[(size_t)l_iFoe];
    if (!l_oFr.m_strBeatClip.empty()) return true;
    l_oFr.m_strBeatClip = l_strClip = f_BeatClip(*l_pA);
    l_oFr.m_iStartAtMs = std::max(0, l_pA->f_Def().f_HitMs(l_pA->f_ClipName(l_strClip)) - toms::g_iBeatStartMs);
    return false;
}

// ---- effects ----

void toms::cBattleSystem::f_OnActorCue(int l_iWho, const toms::sActorCue& l_oC) {
    if (m_bNoVisuals) return;
    if (l_oC.m_eKind == toms::sActorCue::eKind::Sound) {
        if (l_iWho < 0) m_oAudio.f_Play(l_oC.m_strName);
        else f_PlayFoeSound(l_iWho, l_oC.m_strName);   // (bound to it)
        return;
    }
    if (l_oC.m_bOnTarget && l_iWho < 0) m_oBView.m_iArrowsLanded++;
    std::string l_strFx = l_oC.m_strName;
    if (l_strFx == toms::actor_fx::g_pszWeaponRelease) l_strFx = std::exchange(m_oBView.m_strReleaseFx, std::string());
    toms::sFxPlace l_oP;
    l_oP.m_bWorld = true;
    l_oP.m_v3At = l_oC.m_v3At;
    l_oP.m_strFollow = l_oC.m_strFollow;
    l_oP.m_v3Offset = l_oC.m_v3Offset;
    l_oP.m_fScale = l_oC.m_fScale;
    l_oP.m_fTurn = l_oC.m_fTurn;
    f_StartWorldFx(l_strFx, l_iWho, l_oP);
}

// A fighter's effect at its real place in the scene; false: it is no 3D fighter (the effect goes on the screen, in its box)
bool toms::cBattleSystem::f_PlayActorFx(const std::string& l_strEffect, int l_iWho) {
    const toms::cActor3D* l_pA = f_ActorOf(l_iWho);
    if (!l_pA || !f_Battle3DSpritesOn()) return false;
    toms::sFxPlace l_oP;
    l_oP.m_bWorld = true;
    l_oP.m_v3At = l_pA->f_FxPoint();
    l_oP.m_strFollow = l_pA->f_Def().m_strFxAt;
    f_StartWorldFx(l_strEffect, l_iWho, l_oP);
    return true;
}

void toms::cBattleSystem::f_StartWorldFx(const std::string& l_strEffect, int l_iWho, toms::sFxPlace l_oP) {
    if (l_strEffect.empty()) return;
    f_LoadBattleFxFile();
    const toms::fx::sEffect* l_pE = m_spBattleFxFile ? m_spBattleFxFile->f_Find(l_strEffect) : nullptr;
    if (!l_pE) { std::fprintf(stderr, "[battle] no effect '%s'\n", l_strEffect.c_str()); return; }
    bool l_bOk = false;
    float l_fPx = 0.0f;
    f_Battle3DToDesign(l_oP.m_v3At, l_bOk, &l_fPx);
    if (l_bOk && l_fPx > 1.0f) l_oP.m_fMetresPerPx = 1.0f / l_fPx;   // as big on the screen as an effect of the 2D fighters
    toms::fx::cEffectInstance l_oFx;   // about its own middle: f_DrawWorldFx places it (no GPU simulation: a world group draws quads)
    l_oFx.f_Play(l_pE, ++m_oBView.m_uBattleFxSeed);
    if (l_iWho >= 0) {   // into its monster's own record: it goes with it (CLAUDE.md "Battle effects belong to their monster")
        if (l_iWho >= (int)m_oCs.m_vFoes.size() || m_oCs.m_vFoes[(size_t)l_iWho].f_Down()) return;
        m_oCs.m_vFoes[(size_t)l_iWho].m_vFx.push_back({l_pE->m_strName, std::move(l_oFx), l_oP});
        return;
    }
    sBattleFx l_oB;
    l_oB.m_oFx = std::move(l_oFx);
    l_oB.m_oPlace = l_oP;
    m_oBView.m_vBattleFx.push_back(std::move(l_oB));
}

void toms::cBattleSystem::f_FollowActorFx(toms::sFxPlace& l_oP, int l_iWho) const {
    if (!l_oP.m_bWorld || l_oP.m_strFollow.empty()) return;
    if (const toms::cActor3D* l_pA = f_ActorOf(l_iWho)) l_pA->f_Point(l_oP.m_strFollow, l_oP.m_v3Offset, l_oP.m_v3At);
}

void toms::cBattleSystem::f_DrawWorldFx(toms::fx::cEffectInstance& l_oFx, const toms::sFxPlace& l_oP) {
    if (!f_Battle3DSpritesOn() || !m_spBattleFxFile) return;
    const glm::mat4 l_mat4M = toms::f_FxPlaceMatrix(m_oBView.m_mat4Battle3DViewProj, l_oP);
    m_pRen->f_BeginWorld(&l_mat4M[0][0], false);
    l_oFx.f_Draw(m_pRen, m_spBattleFxFile->f_Atlases(), toms::anim::f_Placement(0.0f, 0.0f, 1.0f, l_oP.m_fTurn), nullptr);
    m_pRen->f_EndWorld();
}

// A fighter's aim point on the screen (design pixels): what flies at a 3D fighter, or strikes it, goes there
bool toms::cBattleSystem::f_ActorOnScreen(int l_iWho, bool l_bWeapon, glm::vec2& l_v2Out) const {
    const toms::cActor3D* l_pA = f_ActorOf(l_iWho);
    if (!l_pA) return false;
    glm::vec3 l_v3P = l_pA->f_FxPoint();
    if (!l_bWeapon) l_pA->f_Point(toms::actor_place::g_pszAim, glm::vec3(0.0f), l_v3P);
    bool l_bOk = false;
    const glm::vec2 l_v2P = f_Battle3DToDesign(l_v3P, l_bOk);
    if (l_bOk) l_v2Out = l_v2P;
    return l_bOk;
}
