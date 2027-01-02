// battle_system_rig.cpp -- game_combat_rig.cpp's code, part of cBattleSystem (see battle_system.h).
#include "battle_system.h"

#include "dodge_game.h"
#include "actor_cast.h"
#include "localization.h"

#include "Audio.h"
#include "actor3d.h"
#include "attack_moment.h"
#include "battle_cells.h"
#include "battle_node.h"
#include "battle_rules.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "game_art.h"
#include "gauntlet_state.h"
#include "game_content.h"
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "owned_gear.h"
#include "particle_fx.h"
#include "render_iface.h"
#include "res_keys.h"
#include "resource.h"
#include "resource_types.h"
#include "sprite_sheet.h"
#include "title_screen.h"

#include <json.hpp>
#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>
#include <string>
#include <utility>

void toms::cBattleSystem::f_FoeLook(int l_iFoe, const std::string& l_strState) {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    if (m_bUltimateLands && l_strState == toms::state::g_pszAttack) return;   // in its ultimate's clip already
    if (const toms::sLookState* l_pLs = m_oTuning.m_oLooks.f_Find(m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strLook, l_strState)) {
        f_PlayFoeSound(l_iFoe, l_pLs->m_strSound);   // (bound to it, as its particles)
        if (!l_pLs->m_strFx.empty()) f_PlayBattleFx(l_pLs->m_strFx, l_iFoe);
    }
    // an attack in its beat with its own clip (enemies.json "attacks" "clip": a boss's three attacks, each its animation)
    std::string l_strRig = l_strState == toms::state::g_pszAttack && !m_oCs.m_strMomentClip.empty() ? m_oCs.m_strMomentClip : l_strState;
    if (l_strState == toms::state::g_pszAttack && f_BeatClipOn(l_iFoe, l_strRig)) return;   // a 3D one is in its attack's clip already
    if (l_strState != toms::state::g_pszIdle && l_iFoe < (int)m_oBView.m_vFoeRigs.size()) m_oBView.m_vFoeRigs[(size_t)l_iFoe].m_strRequest = l_strRig;
}

void toms::cBattleSystem::f_PlayerLook(const std::string& l_strState) {
    if (const toms::sLookState* l_pLs = m_oTuning.m_oLooks.f_Find("player", l_strState, "player")) {
        if (!l_pLs->m_strSound.empty()) m_oAudio.f_Play(l_pLs->m_strSound);
        if (!l_pLs->m_strFx.empty()) f_PlayBattleFx(l_pLs->m_strFx, -1);
    }
}

// The hero's 3D figure for the weapon he wears. Its files still on their way: nobody stands there until they are read
void toms::cBattleSystem::f_LoadBattleRig() {
    const toms::sActorDef* l_pDef = f_CastDefOf(-1);   // (his weapon's figure, in this story)
    const std::string l_strWeapon = m_oGear.f_Equipped().m_strWeaponId + (l_pDef ? "|" + l_pDef->m_strName : std::string());   // name-ok
    if (m_oBView.m_strBattleRigWeapon == l_strWeapon && !f_ActorChanged(-1)) return;
    // (its files just came or went: between two clips, never in one)
    const bool l_bIdle = m_oBView.m_strBattleRigState.empty() || m_oBView.m_strBattleRigState == toms::state::g_pszIdle || m_oBView.m_strBattleRigState == toms::state::g_pszCharge;
    if (m_oBView.m_strBattleRigWeapon == l_strWeapon && !l_bIdle) return;
    m_oBView.m_strBattleRigWeapon = l_strWeapon;
    m_oBView.m_strBattleRigState.clear();
    m_oBView.m_upHero = f_MakeActor(-1);
}

bool toms::cBattleSystem::f_BattleRigReady() const { return m_oBView.m_upHero != nullptr; }

void toms::cBattleSystem::f_SetBattleRigState(const std::string& l_strState, bool l_bRestart, const std::string& l_strClip, float l_fSpeed) {
    if (l_strState == m_oBView.m_strBattleRigState && !l_bRestart) return;
    m_oBView.m_strBattleRigState = l_strState;
    m_oBView.m_fBattleRigSpeed = std::max(0.1f, l_fSpeed);
    const std::string& l_strClipName = !l_strClip.empty() ? l_strClip : l_strState;   // the move's own clip, else the status's name
    const bool l_bFound = m_oBView.m_upHero && m_oBView.m_upHero->f_Play(l_strClipName, true);
    if (!l_bFound && m_oBView.m_upHero) m_oBView.m_upHero->f_Stop();
    m_oBView.m_strBattleRigClip = l_bFound ? l_strClipName : std::string();   // what plays (a test scenario checks it)
    f_HeroClipStarted();
}

void toms::cBattleSystem::f_UpdateBattleRig(int l_iDtMs) {
    const bool l_bShown = m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_iResultPauseMs > 0;
    if (!l_bShown) {
        if (!m_oBView.m_strBattleRigState.empty()) {
            if (m_oBView.m_upHero) m_oBView.m_upHero->f_Stop();
            m_oBView.m_strBattleRigState.clear();
            m_oBView.m_strBattleRigClip.clear();
        }
        return;
    }
    f_LoadBattleRig();
    m_oFriend.f_Step(l_iDtMs);
    if (m_oFriend.f_CallNow(!f_CellIntroOn())) f_ShowBanner(m_oLocale.f_Tr(m_oFriend.f_Word()), toms::banner::g_pszLine, 1400);
    if (!f_BattleRigReady()) { m_oCs.m_bEndClipDone = m_oCs.m_bWinPending && !m_bFixedTimes; return; }   // no figure: nothing to wait for
    if (m_oBView.m_strBattleRigState == toms::state::g_pszWin || m_oBView.m_strBattleRigState == toms::state::g_pszLose) {   // the end clip: it stays on its last pose
        m_oBView.m_upHero->f_Update((float)l_iDtMs);
        if (m_oCs.m_bWinPending && m_oBView.m_upHero->f_Finished() && !m_bFixedTimes) m_oCs.m_bEndClipDone = true;
        return;
    }
    // An attack or a miss plays to its end; then his turn decides: Attack chosen and waiting for the play = charge (the bow is
    // pulled once and held), else idle (the command menu, recovering).
    const bool l_bShooting = f_HeroClipOn();
    // the end: a win lets the last attack finish first; a fall starts at once
    const bool l_bPart = f_PartWon();
    if (!l_bPart && m_oCs.m_bWinPending && m_oCs.m_iSlowMs <= 0 && (!l_bShooting || m_oCs.m_bLosePending)) {
        const std::string l_strClip = f_EndClip();
        if (m_oBView.m_upHero->f_Has(l_strClip)) f_SetBattleRigState(m_oCs.m_bLosePending ? toms::state::g_pszLose : toms::state::g_pszWin, true, l_strClip);
        else m_oCs.m_bEndClipDone = !m_bFixedTimes;
        m_oBView.m_upHero->f_Update((float)l_iDtMs);
        return;
    }
    if (const std::string l_strJump = f_JumpClip(); !l_strJump.empty()) f_SetBattleRigState(l_strJump);   // to the monster and back (41 §4)
    else if (!l_bShooting && m_upDodge->f_Moving() != 0) {   // from rock to rock (docs/gameplay/57)
        f_SetBattleRigState(toms::state::g_pszRun);
        m_oBView.m_upHero->f_PaceTo(m_upDodge->f_RunSpeed(), 0.6f, 2.0f);
    }
    else if (m_oCs.m_iTravelMs > 0) {   // a sequence goes on: he runs to the next monster, his steps as fast as the ground goes by
        f_SetBattleRigState(toms::state::g_pszRun);
        const float l_fP = 1.0f - (float)m_oCs.m_iTravelMs / (float)std::max(1, m_oCs.m_iTravelMsMax);
        const float l_fWay = glm::length(m_oBView.m_v3TravelTo - m_oBView.m_v3TravelFrom - m_oBView.m_v3HeroCarry);
        m_oBView.m_upHero->f_PaceTo(l_fWay * 6.0f * l_fP * (1.0f - l_fP) * 1000.0f / (float)std::max(1, m_oCs.m_iTravelMsMax), 0.7f, 2.0f);
    }
    else if (!l_bShooting) f_SetBattleRigState(m_oCs.m_bActive && m_oCommands.f_Turn() == toms::eHeroTurn::Act ? toms::state::g_pszCharge : toms::state::g_pszIdle);
    m_oBView.m_upHero->f_Update((float)f_ClipDt(-1, l_iDtMs) * m_oBView.m_fBattleRigSpeed);   // (its events: the battle's own timers place the numbers)
    if (l_bPart) f_StepPartWon();
}

bool toms::cBattleSystem::f_HeroClipOn() const {
    const std::string& l_strS = m_oBView.m_strBattleRigState;
    return m_oBView.m_upHero && (l_strS == toms::state::g_pszAttack || l_strS == toms::state::g_pszMiss || l_strS == toms::state::g_pszHurtBig || l_strS == toms::state::g_pszHurt ||
                                 l_strS == toms::state::g_pszLand || l_strS == toms::state::g_pszJumpBack) && !m_oBView.m_upHero->f_Finished();
}

// One fight of a sequence is not the victory (the owner, 2027-01-01): his blow ends, he jumps back to his spot (f_StepApproach) and
// stands idle; the next fight comes when he is there and the fallen lie still (at the latest after feel "endMaxMs")
bool toms::cBattleSystem::f_PartWon() const { return m_oCs.m_bWinPending && !m_oCs.m_bLosePending && m_oGauntlet.f_MoreToCome(); }

void toms::cBattleSystem::f_StepPartWon() {
    if (m_bFixedTimes || m_oCs.m_iSlowMs > 0 || m_oApproach.f_On() || f_HeroClipOn()) return;
    for (const sFoeRig& l_oFr : m_oBView.m_vFoeRigs)
        if (l_oFr.m_upActor && (l_oFr.m_strState != toms::state::g_pszDie || !l_oFr.m_upActor->f_Finished())) return;
    m_oCs.m_bEndClipDone = true;
}

void toms::cBattleSystem::f_DrawBattleRig() {
    // The 3D stage is the picture (the host drew it, edge to edge; a break dims it as light). While it is still loading, or
    // where none can be drawn, the floor under the fight is dark.
    if (m_pRen && !m_oBView.m_bBattle3DOn) {
        sQuad l_oDark;
        l_oDark.m_arrRect[0] = -4096.0f; l_oDark.m_arrRect[1] = -4096.0f; l_oDark.m_arrRect[2] = 16384.0f; l_oDark.m_arrRect[3] = 16384.0f;
        l_oDark.m_arrUv[0] = 0; l_oDark.m_arrUv[1] = 0; l_oDark.m_arrUv[2] = 1; l_oDark.m_arrUv[3] = 1;
        l_oDark.m_bSolid = true;
        l_oDark.m_arrTint[0] = l_oDark.m_arrTint[1] = l_oDark.m_arrTint[2] = 0.0f;
        l_oDark.m_arrTint[3] = 0xcc / 255.0f;
        m_pRen->f_DrawSprite(l_oDark);
    }
    if (m_oBView.m_bBattle3DOn) f_DrawBattle3DStageFx();
    const bool l_bFocus = f_CellIntroOn() && m_oCs.m_iIntroFoeFire < 0 && m_oCs.m_iTravelMs <= 0 && !m_oCs.m_bCellsShown;   // the first danger's moment: only the monster
    if (f_SceneOn()) {
        if (!l_bFocus && !m_oBView.m_strBattleRigState.empty()) f_DrawActor(-1);
        if (!l_bFocus && !m_oBView.m_strBattleRigState.empty() && f_CloseupFoe() < 0) m_oFriend.f_Draw(m_oCast, m_pRen, {f_Battle3DMark(-1), f_Battle3DMark(0), f_Battle3DHeight(-1), m_oCs.m_bWinPending && !m_oCs.m_bLosePending && !f_PartWon()});
        for (size_t l_nI = 0; l_nI < m_oBView.m_vFoeRigs.size() && l_nI < m_oCs.m_vFoes.size(); l_nI++)
            if (!m_oBView.m_vFoeRigs[l_nI].m_strState.empty()) f_DrawActor((int)l_nI);
        f_DrawDodgeRocks();
        if (!l_bFocus) f_DrawGauntletWaiting();   // a boss's sequence: the monsters still to come, further on
    }
    if (m_spBattleFxFile) {
        const glm::mat3 l_mat3At(1.0f);
        for (sBattleFx& l_oB : m_oBView.m_vBattleFx)
            if (l_oB.m_oPlace.m_bWorld) f_DrawWorldFx(l_oB.m_oFx, l_oB.m_oPlace);
            else if (!l_oB.m_bOverUi) l_oB.m_oFx.f_Draw(m_pRen, m_spBattleFxFile->f_Atlases(), l_mat3At, nullptr);
        for (sCombatState::sFoe& l_oF : m_oCs.m_vFoes)   // each foe's own (f_PlayBattleFx on it)
            for (sCombatState::sFoe::sOwnedFx& l_oO : l_oF.m_vFx) {
                if (l_oO.m_oPlace.m_bWorld) f_DrawWorldFx(l_oO.m_oFx, l_oO.m_oPlace);
                else l_oO.m_oFx.f_Draw(m_pRen, m_spBattleFxFile->f_Atlases(), l_mat3At, nullptr);
            }
        m_pRen->f_SetLayer(1);   // the track's hints: over the battle screen's UI
        for (sBattleFx& l_oB : m_oBView.m_vBattleFx)
            if (l_oB.m_bOverUi) l_oB.m_oFx.f_Draw(m_pRen, m_spBattleFxFile->f_Atlases(), l_mat3At, nullptr);
        m_pRen->f_SetLayer(0);
    }
}

// The fight's place, what floats in its air, its music; and the hero's step between the cells
void toms::cBattleSystem::f_UpdatePlace(int l_iDtMs) {
    if (!(m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_iResultPauseMs > 0)) {
        // no battle: walking on a stage plays the stage's music (battle.json "music" "stage", the owner, 2026-11-14);
        // anywhere else (the title, a preview) the battle's music fades out
        // (read in place, every update: a copy of battle.json's "music" each time was a fifth of a replay's jump, docs/gameplay/34 §6.7)
        static const nlohmann::json l_jNone = nlohmann::json::object();
        const auto l_itMusic = m_oTuning.m_jBattleJson.find(toms::field::g_pszMusic);
        const nlohmann::json& l_jMusic = l_itMusic != m_oTuning.m_jBattleJson.end() && l_itMusic->is_object() ? *l_itMusic : l_jNone;
        const auto l_itStage = l_jMusic.find(toms::field::g_pszStage);
        const bool l_bStageMusic = l_itStage != l_jMusic.end() && l_itStage->is_string() && !l_itStage->get_ref<const std::string&>().empty();
        if (!m_strCurStage.empty() && !m_oTitle.f_IsOpen() && l_bStageMusic) {
            const std::string& l_strStageMusic = l_itStage->get_ref<const std::string&>();
            if (m_oAudio.f_MusicKey() != l_strStageMusic)
                m_oAudio.f_PlayMusic(l_strStageMusic, l_jMusic.value(toms::field::g_pszStageVolume, 0.35f), l_jMusic.value(toms::field::g_pszStageFadeInMs, 1200));
        } else if (!m_oAudio.f_MusicKey().empty() && !m_oAudio.f_SongOn()) {   // (the title's song plays on)
            m_oAudio.f_StopMusic(l_jMusic.value(toms::field::g_pszFadeOutMs, 800));
        }
        m_oBView.m_bPlacePicked = m_oBView.m_bStageAsked = false;
        m_oBView.m_vAirFx.clear();
        m_oBView.m_vWaiting.clear();
        if (!m_oBView.m_jBattle3DStage.is_null()) m_oBView.m_jBattle3DStage = nullptr;
        m_oBView.m_iBattle3DTimeMs = 0;
        return;
    }
    if (m_bNoVisuals) return;   // nothing shown: the place is made when it is (its row, its effects, the battle's music)
    if (m_oBView.m_bPlacePicked) f_StepBattleMusic(l_iDtMs);   // (battle_system_scene.cpp)
    m_oBView.m_iBattle3DTimeMs += l_iDtMs;
    for (toms::fx::cEffectInstance& l_oFx : m_oBView.m_vStageFireFx) l_oFx.f_Update(l_iDtMs / 1000.0f);
    for (sBattle3DFlash& l_oF : m_oBView.m_vBattle3DFlashes) {
        if (l_oF.m_iDelayMs > 0) l_oF.m_iDelayMs -= l_iDtMs;
        else l_oF.m_iMs -= l_iDtMs;
    }
    m_oBView.m_vBattle3DFlashes.erase(std::remove_if(m_oBView.m_vBattle3DFlashes.begin(), m_oBView.m_vBattle3DFlashes.end(),
                                            [](const sBattle3DFlash& l_oF) { return l_oF.m_iDelayMs <= 0 && l_oF.m_iMs <= 0; }),
                             m_oBView.m_vBattle3DFlashes.end());
    if (!m_oBView.m_bPlacePicked && m_upRes) {
        m_oBView.m_bPlacePicked = true;
        const nlohmann::json* l_pPlace = f_FightPlace();   // the place of this fight (docs/gameplay/42 §4): battle_places.h
        m_oBView.m_jBattle3DStage = l_pPlace ? *l_pPlace : nlohmann::json();
        m_oBView.m_vStageFireFx.clear();
        m_oBView.m_vBattle3DFlashes.clear();
        if (m_oBView.m_jBattle3DStage.is_object()) {   // the braziers' fire: already burning when the battle opens
            f_LoadBattleFxFile();
            for (const auto& l_jF : m_oBView.m_jBattle3DStage.value(toms::field::g_pszFires, nlohmann::json::array()))
                if (const toms::fx::sEffect* l_pE = m_spBattleFxFile ? m_spBattleFxFile->f_Find(l_jF.value(toms::field::g_pszFx, std::string("stage_fire"))) : nullptr) {
                    m_oBView.m_vStageFireFx.emplace_back();
                    m_oBView.m_vStageFireFx.back().f_Play(l_pE, (uint32_t)(m_oBView.m_vStageFireFx.size() * 7919));
                    for (int l_iK = 0; l_iK < 30; l_iK++) m_oBView.m_vStageFireFx.back().f_Update(0.1f);
                }
        }
        m_oMusic.f_Start();
        f_StepBattleMusic(0);
        f_LoadBattleFxFile();
        m_oBView.m_vAirFx.clear();
        const nlohmann::json l_jAir = m_oBView.m_jBattle3DStage.is_object() ? m_oBView.m_jBattle3DStage.value(toms::field::g_pszAir, nlohmann::json::array()) : nlohmann::json::array();
        if (m_spBattleFxFile)
            for (const auto& l_jFx : l_jAir)
                if (const toms::fx::sEffect* l_pE = m_spBattleFxFile->f_Find(l_jFx.get<std::string>())) {
                    m_oBView.m_vAirFx.emplace_back();
                    m_oBView.m_vAirFx.back().f_Play(l_pE, (uint32_t)m_oBView.m_vAirFx.size());
                    for (int l_iK = 0; l_iK < 60; l_iK++) m_oBView.m_vAirFx.back().f_Update(0.1f);   // already in the air when the battle opens
                }
    }
    m_oBView.m_bStageAsked = true;
    if (m_oCs.m_bCellsOn) {   // the hero's picture eases toward its cell
        const int l_iCol = m_oCs.m_iHeroCell % m_oCs.m_iCellCols, l_iRow = m_oCs.m_iHeroCell / m_oCs.m_iCellCols;
        const float l_fNear = m_oCs.m_iCellRows > 1 ? 1.0f - (float)l_iRow / (float)(m_oCs.m_iCellRows - 1) : 0.0f;   // 1 in the row near the monster, 0 in the far one
        const glm::vec2 l_v2Want(((float)l_iCol - (float)(m_oCs.m_iCellCols - 1) * 0.5f) * m_oCellRules.m_fShiftX + l_fNear * m_oCellRules.m_fShiftNear, -l_fNear * m_oCellRules.m_fShiftY);
        m_oBView.m_v2HeroShift += (l_v2Want - m_oBView.m_v2HeroShift) * std::min(1.0f, (float)l_iDtMs * 0.015f);
    } else {   // a beat's dodge (docs/gameplay/27 §2.3): a quick step its way, then back
        m_oBView.m_v2HeroShift += (m_oAttackMoment.f_HeroStep() - m_oBView.m_v2HeroShift) * std::min(1.0f, (float)l_iDtMs * 0.03f);
    }
    for (toms::fx::cEffectInstance& l_oFx : m_oBView.m_vAirFx) l_oFx.f_Update(l_iDtMs / 1000.0f);
}

void toms::cBattleSystem::f_SetFoeRigState(int l_iFoe, const std::string& l_strState) {
    sFoeRig& l_oFr = m_oBView.m_vFoeRigs[(size_t)l_iFoe];
    if (l_strState == toms::state::g_pszDie && l_oFr.m_strState != l_strState) f_PlayFoeVoice(l_iFoe, toms::foe_voice::g_pszDie);   // its last cry, as it falls
    l_oFr.m_strState = l_strState;
    const std::string& l_strId = m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strId;
    if (l_oFr.m_strFor != l_strId || f_ActorChanged(l_iFoe)) {   // its figure, made again when the monster changed (transformInto)
        l_oFr.m_strFor = l_strId;
        l_oFr.m_upActor = f_MakeActor(l_iFoe);
        l_oFr.m_v4Tint = glm::vec4(1.0f);
        // a monster made from another's look carries its own colour (enemies.json "tint" [r, g, b(, a)])
        const auto l_itT = m_oData.m_mapEnemyTpl.find(l_strId);
        if (l_itT != m_oData.m_mapEnemyTpl.end() && l_itT->second.contains(toms::field::g_pszTint) && l_itT->second[toms::field::g_pszTint].is_array()) {
            const nlohmann::json& l_jT = l_itT->second[toms::field::g_pszTint];
            for (int l_iI = 0; l_iI < 4 && l_iI < (int)l_jT.size(); l_iI++) if (l_jT[(size_t)l_iI].is_number()) l_oFr.m_v4Tint[l_iI] = l_jT[(size_t)l_iI].get<float>();
        }
    }
    l_oFr.m_strClip.clear();
    if (!l_oFr.m_upActor) return;
    // the look's clip for this status (data/looks.json), else the status's own name
    const toms::sLookState* l_pLs = m_oTuning.m_oLooks.f_Find(m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strLook, l_strState);
    const std::string l_strClip = l_pLs && !l_pLs->m_strClip.empty() ? l_pLs->m_strClip : l_strState;
    // a figure without the special attack's clips: "power" plays its "special", "charge" its idle; without an attack's own
    // clip ("attack_slash"): its "attack"
    const bool l_bOwnAttack = l_strState != toms::state::g_pszAttack && l_strState.rfind(toms::state::g_pszAttack, 0) == 0;
    const std::string l_strFallback = l_strState == toms::state::g_pszPower ? toms::state::g_pszSpecial : l_strState == toms::state::g_pszCharge ? toms::state::g_pszIdle
                                    : l_bOwnAttack ? toms::state::g_pszAttack : std::string();
    if (l_oFr.m_upActor->f_Play(l_strClip, true) || (!l_bOwnAttack && l_oFr.m_upActor->f_Play(l_strState, true)) || (!l_strFallback.empty() && l_oFr.m_upActor->f_Play(l_strFallback, true)))
        l_oFr.m_strClip = l_oFr.m_upActor->f_Clip();
    else
        l_oFr.m_upActor->f_Stop();
    if (const int l_iStartAt = std::exchange(l_oFr.m_iStartAtMs, 0); l_iStartAt > 0) l_oFr.m_upActor->f_SkipTo((float)l_iStartAt);
    else if (l_strState == toms::state::g_pszIdle && l_iFoe > 0) l_oFr.m_upActor->f_SkipTo((float)(l_iFoe * 370));   // (several: not in step)
}

void toms::cBattleSystem::f_UpdateMonsterRig(int l_iDtMs) {
    const bool l_bShown = m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_iResultPauseMs > 0;
    if (!l_bShown) {
        for (sFoeRig& l_oFr : m_oBView.m_vFoeRigs) {
            if (l_oFr.m_upActor) l_oFr.m_upActor->f_Stop();
            l_oFr.m_strState.clear(); l_oFr.m_strClip.clear(); l_oFr.m_strRequest.clear();
        }
        return;
    }
    f_StepGauntletWaiting(l_iDtMs);
    if (m_oBView.m_vFoeRigs.size() != m_oCs.m_vFoes.size()) m_oBView.m_vFoeRigs.resize(m_oCs.m_vFoes.size());
    m_oBView.m_iBlowInMs = std::max(0, m_oBView.m_iBlowInMs - l_iDtMs);
    for (size_t l_nI = 0; l_nI < m_oBView.m_vFoeRigs.size(); l_nI++) {
        sFoeRig& l_oFr = m_oBView.m_vFoeRigs[l_nI];
        const int l_iFoe = (int)l_nI;
        l_oFr.m_iFlashMs = std::max(0, l_oFr.m_iFlashMs - l_iDtMs);
        const bool l_bWait = m_oBView.m_iBlowInMs > 0 && (m_oCs.m_vFoes[l_nI].f_Down() || l_oFr.m_strRequest == toms::state::g_pszDie);   // the 3D hero's blow is on its way
        if (l_bWait) {
        } else if (!l_oFr.m_strRequest.empty() && l_oFr.m_strState != toms::state::g_pszDie) {   // an attack, a hit or its fall: from the start
            const std::string l_strReq = l_oFr.m_strRequest;
            l_oFr.m_strRequest.clear();
            f_SetFoeRigState(l_iFoe, l_strReq);
            if (l_strReq == toms::state::g_pszHurt && f_ActorOf(l_iFoe)) f_ActorOf(l_iFoe)->f_JumpIn(50.0f);   // it gives way in the hit's own frame
        } else {
            l_oFr.m_strRequest.clear();
            // every status but idle plays to its end; then the fight decides: down or won = die (it stays gone), else idle
            const bool l_bOneShot = !l_oFr.m_strState.empty() && l_oFr.m_strState != toms::state::g_pszIdle && l_oFr.m_strState != toms::state::g_pszCharge;
            if (l_oFr.m_strState != toms::state::g_pszDie && !(l_bOneShot && l_oFr.m_upActor && !l_oFr.m_upActor->f_Finished())) {
                // a special attack powering up or charging holds "charge" (a hurt plays and comes back to it)
                const std::string l_strNext = m_oCs.m_bWon || m_oCs.m_vFoes[l_nI].f_Down() ? toms::state::g_pszDie : f_FoeCharging(l_iFoe) ? toms::state::g_pszCharge : toms::state::g_pszIdle;
                if (l_strNext != l_oFr.m_strState || f_ActorChanged(l_iFoe)) f_SetFoeRigState(l_iFoe, l_strNext);
            }
        }
        if (l_oFr.m_upActor) l_oFr.m_upActor->f_Update((float)f_ClipDt(l_iFoe, l_iDtMs));   // (its events: the battle's own timers place the numbers)
    }
}

// A boss before its banner (the owner, 2026-11-23: "half black, then turn to colored, then the Mega Man effect"): dark
// while its introduction waits to start (bossIntro "dark"), then its colours come in over revealMs, then the banner.
float toms::cBattleSystem::f_FoeDarkness(int l_iFoe) const {
    const float l_fDark = std::clamp(f_FeelFx().value(toms::field::g_pszBossIntro, nlohmann::json::object()).value(toms::field::g_pszDark, 0.85f), 0.0f, 1.0f);
    if (m_oCs.m_iBossIntroFoe == l_iFoe) return l_fDark;
    if (m_oCs.m_iRevealFoe == l_iFoe && m_oCs.m_iRevealMsMax > 0) {
        const float l_fLeft = (float)m_oCs.m_iRevealMs / (float)m_oCs.m_iRevealMsMax;   // 1 .. 0
        const float l_fK = std::clamp(l_fLeft / 0.7f, 0.0f, 1.0f);                       // dark a moment, then the colours come
        return l_fDark * l_fK * l_fK;
    }
    return 0.0f;
}
