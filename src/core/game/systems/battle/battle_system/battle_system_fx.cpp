// battle_system_fx.cpp -- game_combat_fx.cpp's code, part of cBattleSystem (see battle_system.h).
#include "battle_system.h"

#include "Audio.h"
#include "actor3d.h"
#include "anim_player.h"
#include "attack_moment.h"
#include "battle_node.h"
#include "battle_rules.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "game_content.h"
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "game_settings.h"
#include "localization.h"
#include "magic_book.h"
#include "owned_gear.h"
#include "particle_fx.h"
#include "render_iface.h"
#include "res_keys.h"
#include "resource.h"
#include "resource_types.h"
#include "safe_timer.h"
#include "text_keys.h"   // toms::<GROUP>_TEXT: every line of text by its key
#include "tween.h"
#include "weapon_levels.h"
#include "weapon_play.h"

#include <json.hpp>
#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <random>
#include <string>
#include <utility>
#include <vector>

void toms::cBattleSystem::f_FeelMoment(const std::string& l_strM) {
    const bool l_bReduced = m_oSettings.m_bReduceEffects;
    m_oCs.m_iHitStopMs = std::max(m_oCs.m_iHitStopMs, m_oTuning.m_oFeel.f_Stop(l_strM, l_bReduced));
    const float l_fPx = m_oTuning.m_oFeel.f_Shake(l_strM, l_bReduced);
    const float l_fNow = m_oCs.m_iShakeMs > 0 ? m_oCs.m_fShakePx * (float)m_oCs.m_iShakeMs / (float)m_oCs.m_iShakeMsMax : 0.0f;
    if (l_fPx > l_fNow) { m_oCs.m_fShakePx = l_fPx; m_oCs.m_iShakeMs = m_oCs.m_iShakeMsMax = std::max(1, m_oTuning.m_oFeel.m_iShakeMs); }
    const std::string l_strS = m_oTuning.m_oFeel.f_Sound(l_strM);
    if (!l_strS.empty()) m_oAudio.f_Play(l_strS);
}

void toms::cBattleSystem::f_PopWord(const std::string& l_strText, int l_iWho, const std::string& l_strStyle) {
    sCombatState::sPopup l_oP;
    l_oP.m_strText = l_strText; l_oP.m_iWho = l_iWho; l_oP.m_strStyle = l_strStyle; l_oP.m_iLift = 46;
    l_oP.m_oRise = toms::cTween(0.0f, 1.0f, 1100, toms::eEase::OutCubic);
    m_oCs.m_vPopups.push_back(l_oP);
}

void toms::cBattleSystem::f_ShowBanner(const std::string& l_strText, const std::string& l_strKind, int l_iMs) {
    m_oCs.m_strBanner = l_strText; m_oCs.m_strBannerKind = l_strKind;
    m_oCs.m_iBannerMs = m_oCs.m_iBannerMsMax = std::max(1, l_iMs);
}

void toms::cBattleSystem::f_LoadBattleFxFile() {
    if (m_upRes) m_oBattle.f_LoadFx(*m_upRes, toms::key::g_pszFxBattle);   // the battle node holds it (once; docs/project/14)
}

const toms::sWeaponFx* toms::cBattleSystem::f_BattleWeaponFx(bool l_bTop) const {
    const std::string l_strKey = m_oGear.f_WeaponKey();
    const int l_iLv = l_bTop ? std::numeric_limits<int>::max() : m_oWeaponLevels.f_Level(l_strKey);
    if (const toms::sWeaponFx* l_pF = toms::f_WeaponFxEntry(m_oTuning.m_oWeaponPlay.f_Get(l_strKey), l_iLv)) return l_pF;
    return toms::f_WeaponFxEntry(m_oTuning.m_oWeaponPlay.f_Get("default"), l_iLv);   // a weapon without its own: the default's
}

// One-shot, at the player's weapon (a little ahead of the character, in its box) or a monster's middle.
void toms::cBattleSystem::f_PlayBattleFx(const std::string& l_strEffect, int l_iWho, int l_iDelayMs) {
    if (f_ActorOf(l_iWho)) {   // a 3D fighter: at its real place when it starts
        if (m_oBView.m_bBattle3DOn) f_AddBattle3DFlash(l_iWho, l_iDelayMs);
        if (l_iDelayMs <= 0) { f_PlayActorFx(l_strEffect, l_iWho); return; }
        m_oTimers.f_After(m_oBattleTimers, l_iDelayMs, [this, l_strEffect, l_iWho] { f_PlayActorFx(l_strEffect, l_iWho); });
        return;
    }
    const glm::vec4 l_v4B = f_FighterBox(l_iWho);
    if (l_iWho < 0) { f_PlayBattleFxAt(l_strEffect, l_v4B.x + l_v4B.z * 0.731f, l_v4B.y + l_v4B.w * 0.493f, false, l_iDelayMs); return; }
    // a foe's: into its own emitters (CombatState::Foe::m_vFx), which go when it falls
    if (l_strEffect.empty() || l_iWho >= (int)m_oCs.m_vFoes.size()) return;
    f_LoadBattleFxFile();
    if (!m_spBattleFxFile) return;
    const toms::fx::sEffect* l_pE = m_spBattleFxFile->f_Find(l_strEffect);
    if (!l_pE) { std::fprintf(stderr, "[battle] %s has no effect '%s'\n", toms::key::g_pszFxBattle, l_strEffect.c_str()); return; }
    if (m_oBView.m_bBattle3DOn) f_AddBattle3DFlash(l_iWho, l_iDelayMs);   // on a 3D stage it lights the stage at the foe
    const float l_fX = l_v4B.x + l_v4B.z * 0.5f, l_fY = l_v4B.y + l_v4B.w * 0.5f;
    auto l_fnStart = [this, l_pE, l_iWho, l_fX, l_fY] {
        if (l_iWho >= (int)m_oCs.m_vFoes.size() || m_oCs.m_vFoes[(size_t)l_iWho].f_Down()) return;   // (fell before it started)
        toms::fx::cEffectInstance l_oFx;
        l_oFx.f_SetTransform(toms::anim::f_Placement(l_fX, l_fY, 1.0f, 0.0f));
        l_oFx.f_SetGpuSimulation(m_pRen, f_ParticleGpuThreshold());
        l_oFx.f_Play(l_pE, ++m_oBView.m_uBattleFxSeed);
        m_oCs.m_vFoes[(size_t)l_iWho].m_vFx.push_back({l_pE->m_strName, std::move(l_oFx), {}});
    };
    if (l_iDelayMs > 0) m_oTimers.f_After(m_oBattleTimers, l_iDelayMs, l_fnStart);
    else l_fnStart();
}

// What a fallen foe started (CLAUDE.md "Battle effects belong to their monster"): each of its effects and sounds by
// battle.json "onFoeDeath" ("fxRules" / "soundRules": its name -> "stop" at once, "fade": no more particles and those out finish /
// the sound fades out, "keep": it plays to its end, no longer the foe's; "default" for the rest). Its power-up and
// charge stop: no more charge particles, no release, no knock-down.
void toms::cBattleSystem::f_FoeEffectsOnDeath(int l_iFoe) {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    auto l_fnRule = [this](const char* l_pszKind, const std::string& l_strName) {
        const nlohmann::json l_jK = m_oTuning.m_jOnFoeDeath.value(l_pszKind, nlohmann::json::object());
        return l_jK.value(l_strName, l_jK.value(toms::field::g_pszDefault, std::string("stop")));
    };
    for (sCombatState::sFoe::sOwnedFx& l_oO : l_oF.m_vFx) {
        const std::string l_strRule = l_fnRule("fxRules", l_oO.m_strName);
        if (l_strRule == "stop") continue;   // goes with the list
        if (l_strRule == "fade") l_oO.m_oFx.f_Stop(false);
        sBattleFx l_oB;   // no longer the foe's: the battle's, to its end
        l_oB.m_oFx = std::move(l_oO.m_oFx);
        l_oB.m_oPlace = l_oO.m_oPlace;
        l_oB.m_oPlace.m_strFollow.clear();   // (it stays where the monster fell)
        m_oBView.m_vBattleFx.push_back(std::move(l_oB));
    }
    l_oF.m_vFx.clear();
    for (const sCombatState::sFoe::sOwnedSound& l_oS : l_oF.m_vSounds) {
        const std::string l_strRule = l_fnRule("soundRules", l_oS.m_strKey);
        if (l_strRule == "stop") m_oAudio.f_StopOwned(l_oS.m_uId, 60);
        else if (l_strRule == "fade") m_oAudio.f_StopOwned(l_oS.m_uId, std::max(60, m_oTuning.m_jOnFoeDeath.value(toms::field::g_pszFadeMs, 400)));
    }
    l_oF.m_vSounds.clear();
    l_oF.m_bPowered = false;
    l_oF.m_iPowerMs = 0;
}

void toms::cBattleSystem::f_PlayFoeSound(int l_iFoe, const std::string& l_strKey, float l_fPitch) {
    if (l_strKey.empty()) return;
    const uint32_t l_uId = m_oAudio.f_PlayOwned(l_strKey, l_fPitch);
    if (l_uId && l_iFoe >= 0 && l_iFoe < (int)m_oCs.m_vFoes.size()) m_oCs.m_vFoes[(size_t)l_iFoe].m_vSounds.push_back({l_uId, l_strKey});
}

void toms::cBattleSystem::f_PlayBattleFxAt(const std::string& l_strEffect, float l_fX, float l_fY, bool l_bOverUi, int l_iDelayMs, float l_fScale, float l_fRotationDeg) {
    if (l_strEffect.empty()) return;
    f_LoadBattleFxFile();
    if (!m_spBattleFxFile) return;
    const toms::fx::sEffect* l_pE = m_spBattleFxFile->f_Find(l_strEffect);
    if (!l_pE) { std::fprintf(stderr, "[battle] %s has no effect '%s'\n", toms::key::g_pszFxBattle, l_strEffect.c_str()); return; }
    if (m_oBView.m_bBattle3DOn && !l_bOverUi) {   // on a 3D stage an effect in the scene also lights it, at the fighter nearest to it
        int l_iNear = -1;
        float l_fBest = 1e30f;
        for (int l_iW = -1; l_iW < (int)m_oCs.m_vFoes.size(); l_iW++) {
            const glm::vec4 l_v4B = f_FighterBox(l_iW);
            const float l_fDx = l_fX - (l_v4B.x + l_v4B.z * 0.5f), l_fDy = l_fY - (l_v4B.y + l_v4B.w * 0.5f);
            if (l_fDx * l_fDx + l_fDy * l_fDy < l_fBest) { l_fBest = l_fDx * l_fDx + l_fDy * l_fDy; l_iNear = l_iW; }
        }
        f_AddBattle3DFlash(l_iNear, l_iDelayMs);
    }
    auto l_fnStart = [this, l_pE, l_fX, l_fY, l_bOverUi, l_fScale, l_fRotationDeg] {
        sBattleFx l_oB;
        l_oB.m_bOverUi = l_bOverUi;
        l_oB.m_oFx.f_SetTransform(toms::anim::f_Placement(l_fX, l_fY, l_fScale, l_fRotationDeg));
        if (!l_bOverUi) l_oB.m_oFx.f_SetGpuSimulation(m_pRen, f_ParticleGpuThreshold());   // the top layer draws quads only
        l_oB.m_oFx.f_Play(l_pE, ++m_oBView.m_uBattleFxSeed);
        m_oBView.m_vBattleFx.push_back(std::move(l_oB));
    };
    if (l_iDelayMs > 0) m_oTimers.f_After(m_oBattleTimers, l_iDelayMs, l_fnStart);   // dies with the battle, as the damage numbers
    else l_fnStart();
}

void toms::cBattleSystem::f_LaunchBattleFx(const std::string& l_strEffect, glm::vec2 l_v2From, glm::vec2 l_v2To, int l_iFlightMs, const std::string& l_strImpact,
                            const std::string& l_strImpactSound) {
    f_LoadBattleFxFile();
    if (!m_spBattleFxFile) return;
    const toms::fx::sEffect* l_pE = m_spBattleFxFile->f_Find(l_strEffect);
    if (!l_pE) { std::fprintf(stderr, "[battle] %s has no effect '%s'\n", toms::key::g_pszFxBattle, l_strEffect.c_str()); return; }
    sBattleFx l_oB;
    l_oB.m_bFlying = true;
    l_oB.m_v2From = l_v2From;
    l_oB.m_v2To = l_v2To;
    l_oB.m_iFlightMs = std::max(1, l_iFlightMs);
    l_oB.m_strImpact = l_strImpact;
    l_oB.m_strImpactSound = l_strImpactSound;
    const float l_fAngle = std::atan2(l_v2To.y - l_v2From.y, l_v2To.x - l_v2From.x) * 57.29578f;   // its trail points back along the flight
    l_oB.m_oFx.f_SetTransform(toms::anim::f_Placement(l_v2From.x, l_v2From.y, 1.0f, l_fAngle));
    l_oB.m_oFx.f_SetGpuSimulation(m_pRen, f_ParticleGpuThreshold());
    l_oB.m_oFx.f_Play(l_pE, ++m_oBView.m_uBattleFxSeed);
    m_oBView.m_vBattleFx.push_back(std::move(l_oB));
}

bool toms::cBattleSystem::f_FoeIsBig(int l_iFoe) const {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return false;
    const sEnemyInst& l_oE = m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy;
    if (l_oE.m_bBoss) return true;
    const auto l_itT = m_oData.m_mapEnemyTpl.find(l_oE.m_strId);
    return l_itT != m_oData.m_mapEnemyTpl.end() && l_itT->second.value(toms::field::g_pszBig, false);
}

// A monster's attack (docs/gameplay/20 §5): data/battle.json "feelFx" "foeAttack", by kind. A spell, and any attack of a big
// monster, flies at the hero; a heavy blow or a special guard's attack is "special"; the rest strike where the hero stands.
// reaches: false when the hero stood clear (the projectile flies on and fades; no impact).
std::string toms::cBattleSystem::f_FoeAttackKind(int l_iFoe, const toms::sMoveDef& l_oMove) const {
    const bool l_bBig = f_FoeIsBig(l_iFoe);
    if (l_oMove.m_eKind == toms::eMoveKind::Spell) return toms::foe_attack::g_pszSpell;
    if (l_oMove.m_eKind == toms::eMoveKind::Heavy || !l_oMove.m_strGuardPlay.empty()) return l_bBig ? toms::foe_attack::g_pszBigSpecial : toms::foe_attack::g_pszSpecial;
    return l_bBig ? toms::foe_attack::g_pszBig : toms::foe_attack::g_pszStrike;
}

// A 3D monster's beat clip lands with the hit itself (0), or starts just before its blow; the rest: a flight, or the lunge's time
int toms::cBattleSystem::f_FoeContactMs(int l_iFoe, const toms::sMoveDef& l_oMove) const {
    if (m_bNoVisuals || m_bUltimateLands) return 0;
    const nlohmann::json l_jAll = f_FeelFx().value(toms::field::g_pszFoeAttack, nlohmann::json::object());
    const bool l_bBeat = f_ActorOf(l_iFoe) && m_oAttackMoment.f_State().m_iFoe == l_iFoe;
    if (m_oTuning.m_oMagic.f_ForFoeMove(l_oMove.m_strId)) return m_oTuning.m_iHitNumberDelayMs;
    if (!f_FoeStrikes(l_iFoe) && !l_jAll.value(f_FoeAttackKind(l_iFoe, l_oMove), nlohmann::json::object()).value(toms::field::g_pszProjectile, std::string()).empty())
        return l_jAll.value(toms::field::g_pszFlightMs, 180);
    if (!l_bBeat) return m_oTuning.m_iHitNumberDelayMs;
    return m_oBView.m_vFoeRigs[(size_t)l_iFoe].m_strBeatClip.empty() ? toms::g_iBeatStartMs : 0;
}

// Its attack is a blow with its body (a lunge, a sweep, a slam) that a 3D monster steps up to him for: nothing flies
bool toms::cBattleSystem::f_FoeStrikes(int l_iFoe) const {
    const toms::sAttackMomentState& l_oMo = m_oAttackMoment.f_State();
    return f_ActorOf(l_iFoe) && l_oMo.m_iFoe == l_iFoe && l_oMo.m_strPose != toms::pose::g_pszCast;
}

void toms::cBattleSystem::f_FoeAttackFx(int l_iFoe, const toms::sMoveDef& l_oMove, bool l_bReaches) {
    if (m_bUltimateLands) return;   // (its show's)
    if (const toms::sSpellDef* l_pS = m_oTuning.m_oMagic.f_ForFoeMove(l_oMove.m_strId)) { f_FoeSpellFx(l_iFoe, *l_pS, l_bReaches); return; }   // its spell's own looks (33 §6)
    const nlohmann::json l_jAll = f_FeelFx().value(toms::field::g_pszFoeAttack, nlohmann::json::object());
    std::string l_strKind = f_FoeAttackKind(l_iFoe, l_oMove);
    if (f_FoeStrikes(l_iFoe)) l_strKind = l_strKind == toms::foe_attack::g_pszBigSpecial || l_strKind == toms::foe_attack::g_pszBig ? toms::foe_attack::g_pszSpecial : l_strKind;
    const nlohmann::json l_jK = l_jAll.value(l_strKind, nlohmann::json::object());
    // the hero's chest: a third down the box (the box reaches below the drawn feet, so its middle is at the hips)
    const glm::vec4 l_v4Hero = f_FighterBox(-1);
    const glm::vec2 l_v2Foe = f_FighterCentre(l_iFoe);
    glm::vec2 l_v2Hero(l_v4Hero.x + l_v4Hero.z * 0.55f, l_v4Hero.y + l_v4Hero.w * 0.3f);
    f_ActorOnScreen(-1, false, l_v2Hero);   // (a 3D hero: his own chest)
    std::uniform_real_distribution<float> l_oPitch(0.92f, 1.08f);
    if (!l_jK.value(toms::field::g_pszCast, std::string()).empty()) f_PlayBattleFx(l_jK.value(toms::field::g_pszCast, std::string()), l_iFoe);
    if (!l_jK.value(toms::field::g_pszSound, std::string()).empty()) f_PlayFoeSound(l_iFoe, l_jK.value(toms::field::g_pszSound, std::string()), l_oPitch(m_oShakeRng));
    const std::string l_strImpact = l_bReaches ? l_jK.value(toms::field::g_pszImpact, std::string()) : std::string();
    const std::string l_strImpactSound = l_bReaches ? l_jK.value(toms::field::g_pszImpactSound, std::string()) : std::string();
    const std::string l_strProjectile = l_jK.value(toms::field::g_pszProjectile, std::string());
    if (!l_strProjectile.empty()) {
        f_LaunchBattleFx(l_strProjectile, l_v2Foe, l_v2Hero, l_jAll.value(toms::field::g_pszFlightMs, 180), l_strImpact, l_strImpactSound);
        return;
    }
    const int l_iDelay = f_FoeContactMs(l_iFoe, l_oMove);   // with the number, the freeze and the shake
    if (!l_strImpact.empty()) f_PlayBattleFxAt(l_strImpact, l_v2Hero.x, l_v2Hero.y, false, l_iDelay, 1.0f, l_oPitch(m_oShakeRng) * 40.0f - 40.0f);
    if (!l_strImpactSound.empty()) {
        const float l_fPitch = l_oPitch(m_oShakeRng);
        m_oTimers.f_After(m_oBattleTimers, l_iDelay, [this, l_strImpactSound, l_fPitch] { m_oAudio.f_Play(l_strImpactSound, l_fPitch); });
    }
}

void toms::cBattleSystem::f_UpdateBattleFx(int l_iDtMs) {
    if (!(m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_iResultPauseMs > 0)) { m_oBView.m_vBattleFx.clear(); return; }
    std::vector<std::pair<glm::vec2, std::pair<std::string, std::string>>> l_vLanded;   // (played after: a push_back moves the list)
    for (sBattleFx& l_oB : m_oBView.m_vBattleFx) {
        if (!l_oB.m_bFlying) continue;
        l_oB.m_iAgeMs += l_iDtMs;
        const float l_fT = std::min(1.0f, (float)l_oB.m_iAgeMs / (float)l_oB.m_iFlightMs);
        glm::vec2 l_v2P = l_oB.m_v2From + (l_oB.m_v2To - l_oB.m_v2From) * l_fT;
        l_v2P.y -= std::sin(l_fT * 3.14159f) * 40.0f;   // a low arc
        const float l_fAngle = std::atan2(l_oB.m_v2To.y - l_oB.m_v2From.y, l_oB.m_v2To.x - l_oB.m_v2From.x) * 57.29578f;
        l_oB.m_oFx.f_SetTransform(toms::anim::f_Placement(l_v2P.x, l_v2P.y, 1.0f, l_fAngle));
        if (l_fT >= 1.0f) {
            l_oB.m_bFlying = false;
            l_oB.m_oFx.f_Stop(false);   // its trail fades where it is
            l_vLanded.push_back({l_oB.m_v2To, {l_oB.m_strImpact, l_oB.m_strImpactSound}});
        }
    }
    for (const auto& l_pairLanded : l_vLanded) {
        f_PlayBattleFxAt(l_pairLanded.second.first, l_pairLanded.first.x, l_pairLanded.first.y, false);
        if (!l_pairLanded.second.second.empty()) m_oAudio.f_Play(l_pairLanded.second.second);
    }
    for (sBattleFx& l_oB : m_oBView.m_vBattleFx) { f_FollowActorFx(l_oB.m_oPlace, -1); l_oB.m_oFx.f_Update(l_iDtMs / 1000.0f); }
    for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size(); l_nI++) {
        sCombatState::sFoe& l_oF = m_oCs.m_vFoes[l_nI];
        if (l_oF.f_Down()) { if (!l_oF.m_vFx.empty() || !l_oF.m_vSounds.empty()) f_FoeEffectsOnDeath((int)l_nI); continue; }
        // its effects follow it (the camera moves, a close-up, a step): new particles come from where it stands now
        const glm::vec4 l_v4Box = f_FighterBox((int)l_nI);
        for (sCombatState::sFoe::sOwnedFx& l_oO : l_oF.m_vFx) {
            if (l_oO.m_oPlace.m_bWorld) f_FollowActorFx(l_oO.m_oPlace, (int)l_nI);
            else l_oO.m_oFx.f_SetTransform(toms::anim::f_Placement(l_v4Box.x + l_v4Box.z * 0.5f, l_v4Box.y + l_v4Box.w * 0.5f, 1.0f, 0.0f));
            l_oO.m_oFx.f_Update(l_iDtMs / 1000.0f);
        }
        l_oF.m_vFx.erase(std::remove_if(l_oF.m_vFx.begin(), l_oF.m_vFx.end(), [](const sCombatState::sFoe::sOwnedFx& l_oO) { return l_oO.m_oFx.f_Finished(); }),
                         l_oF.m_vFx.end());
        l_oF.m_vSounds.erase(std::remove_if(l_oF.m_vSounds.begin(), l_oF.m_vSounds.end(),
                                            [this](const sCombatState::sFoe::sOwnedSound& l_oS) { return !m_oAudio.f_OwnedPlaying(l_oS.m_uId); }),
                             l_oF.m_vSounds.end());
    }
    m_oBView.m_vBattleFx.erase(std::remove_if(m_oBView.m_vBattleFx.begin(), m_oBView.m_vBattleFx.end(), [](const sBattleFx& l_oB) { return l_oB.m_oFx.f_Finished(); }),
                    m_oBView.m_vBattleFx.end());
}

// The marker came into a point's window (hit = false): a sound and a flash on the point, "tap now". A point hit: a
// burst on it. On the track's points as the UI laid them out (setComboPointsOnScreen).
void toms::cBattleSystem::f_ComboHint(int l_iPoint, bool l_bHit) {
    if (!l_bHit) m_oAudio.f_Play(toms::key::g_pszSfxComboReady);
    if (l_iPoint < 0 || l_iPoint >= (int)m_oBView.m_vComboPointsOnScreen.size()) return;
    const glm::vec2 l_v2P = m_oBView.m_vComboPointsOnScreen[(size_t)l_iPoint];
    f_PlayBattleFxAt(l_bHit ? "combo_point_hit" : "combo_ready", l_v2P.x, l_v2P.y, /*overUi=*/true);
}

// The number appears when the swing lands, not when the button is pressed: a safe timer owned by this battle.
void toms::cBattleSystem::f_PopDamage(int l_iDmg, int l_iWho, const std::string& l_strStyle, int l_iDelayMs) {
    if (l_iDelayMs == 0) { f_ShowDamage(l_iDmg, l_iWho, l_strStyle); return; }
    m_oTimers.f_After(m_oBattleTimers, l_iDelayMs > 0 ? l_iDelayMs : m_oTuning.m_iHitNumberDelayMs, [this, l_iDmg, l_iWho, l_strStyle] { f_ShowDamage(l_iDmg, l_iWho, l_strStyle); });
}

void toms::cBattleSystem::f_ShowDamage(int l_iDmg, int l_iWho, const std::string& l_strStyle) {
    sCombatState::sPopup l_oP;
    l_oP.m_strText = l_iDmg > 0 ? std::to_string(l_iDmg) : m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszPopupGuard);
    l_oP.m_iWho = l_iWho;
    l_oP.m_strStyle = l_iDmg > 0 ? l_strStyle : toms::pop_style::g_pszGuard;
    l_oP.m_oRise = toms::cTween(0.0f, 1.0f, 900, toms::eEase::OutCubic);
    m_oCs.m_vPopups.push_back(l_oP);
    if (toms::cActor3D* l_pHero = l_iWho < 0 && l_iDmg > 0 && l_strStyle != toms::pop_style::g_pszPoison ? f_ActorOf(-1) : nullptr) {   // the hero gives way to it
        const glm::vec3 l_v3Way = f_HeroGround() - f_Battle3DMark(std::clamp(m_oCs.m_iTarget, 0, std::max(0, (int)m_oCs.m_vFoes.size() - 1)));
        const nlohmann::json l_jR = f_BlowRules().value(toms::field::g_pszHeroRecoil, nlohmann::json::object());
        l_pHero->f_Knock(glm::normalize(glm::vec3(l_v3Way.x, 0.0f, l_v3Way.z + 0.001f)) * l_jR.value(toms::field::g_pszPushM, 0.0f), l_jR.value(toms::field::g_pszLeanDeg, 0.0f), (float)l_jR.value(toms::field::g_pszMs, 0));
        // standing, he shows it with his body too; his own attack, his aim, a jump and a fall go on
        const bool l_bStands = m_oBView.m_strBattleRigState == toms::state::g_pszIdle || m_oBView.m_strBattleRigState == toms::state::g_pszHurt;
        if (l_bStands && !m_oCs.m_bLosePending && m_oCs.m_iPlayerHP > 0 && l_pHero->f_Has(toms::state::g_pszHurt)) f_SetBattleRigState(toms::state::g_pszHurt, true);
    }
    // the monster flinches as the number appears (a fallen one keeps falling)
    if (l_iWho >= 0 && l_iWho < (int)m_oBView.m_vFoeRigs.size() && l_iWho < (int)m_oCs.m_vFoes.size() && l_iDmg > 0 &&
        m_oBView.m_vFoeRigs[(size_t)l_iWho].m_strRequest != toms::state::g_pszDie && !m_oCs.m_vFoes[(size_t)l_iWho].f_Down())
        f_FoeLook(l_iWho, toms::state::g_pszHurt);
}
