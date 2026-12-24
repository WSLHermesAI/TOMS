// battle_system_rig.cpp -- game_combat_rig.cpp's code, part of cBattleSystem (see battle_system.h).
#include "battle_system.h"

#include "Audio.h"
#include "actor3d.h"
#include "anim_clip.h"
#include "anim_player.h"
#include "atlas_file.h"
#include "attack_moment.h"
#include "battle_cells.h"
#include "battle_node.h"
#include "battle_rules.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "fighter_view.h"
#include "game_art.h"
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

void toms::cBattleSystem::f_LoadBattleRig() {
    if (f_ActorSoon(-1)) {   // his 3D figure in a moment: the 2D pictures are not read for it
        m_oBView.m_upPlayerView.reset();
        m_oBView.m_strBattleRigWeapon.clear();
        m_oBView.m_strBattleRigState.clear();
        return;
    }
    // (its 3D files just came, or 3D went: between two clips, never in one)
    const bool l_bSwap = f_ActorChanged(-1) && (m_oBView.m_strBattleRigState.empty() || m_oBView.m_strBattleRigState == toms::state::g_pszIdle || m_oBView.m_strBattleRigState == toms::state::g_pszCharge);
    if (!l_bSwap && m_oBView.m_strBattleRigWeapon == m_oGear.f_Equipped().m_strWeaponId && (m_oBView.m_upPlayerView || m_oBView.m_strBattleRigWeapon.empty())) return;
    m_oBView.m_strBattleRigWeapon = m_oGear.f_Equipped().m_strWeaponId;
    m_oBView.m_upPlayerView.reset();
    m_oBView.m_strBattleRigState.clear();
    m_oBView.m_upPlayerView = f_MakeActorView(-1);
    if (m_oBView.m_upPlayerView) return;
    auto l_itIt = m_oData.m_mapEquipmentDefs.find(m_oGear.f_Equipped().m_strWeaponId);
    if (l_itIt == m_oData.m_mapEquipmentDefs.end() || !m_upRes) return;
    toms::sFighterLook l_oLook;
    l_oLook.m_strRender = l_itIt->second.m_strBattleRender;
    l_oLook.m_strCharacter = l_itIt->second.m_strBattleCharacterAnim;
    l_oLook.m_strHeld = l_itIt->second.m_strBattleHeldAnim;
    l_oLook.m_strHeldFar = l_itIt->second.m_strBattleHeldFarAnim;
    l_oLook.m_strSet = l_itIt->second.m_strBattleSetAnim;
    l_oLook.m_strModel = l_itIt->second.m_strBattleModel;
    m_oBView.m_upPlayerView = m_oArt.f_MakeFighterView(l_oLook, [this](const toms::anim::sClip& l_oC) { return m_oArt.f_FitClipToCharacter(l_oC, m_oArt.f_PlayerSprite()); },
                                  32.0f, false);
}

bool toms::cBattleSystem::f_BattleRigReady() const { return m_oBView.m_upPlayerView != nullptr; }

void toms::cBattleSystem::f_SetBattleRigState(const std::string& l_strState, bool l_bRestart, const std::string& l_strClip, float l_fSpeed) {
    if (l_strState == m_oBView.m_strBattleRigState && !l_bRestart) return;
    m_oBView.m_strBattleRigState = l_strState;
    m_oBView.m_fBattleRigSpeed = std::max(0.1f, l_fSpeed);
    // The weapon's clip for this status (items.json "battleAnim" "clips"; docs/gameplay/07 phase 2), else the status's own name.
    auto l_itDef = m_oData.m_mapEquipmentDefs.find(m_oGear.f_Equipped().m_strWeaponId);
    const std::string l_strClipName = !l_strClip.empty() ? l_strClip : l_itDef != m_oData.m_mapEquipmentDefs.end() ? l_itDef->second.f_BattleClip(l_strState) : l_strState;
    const bool l_bFound = m_oBView.m_upPlayerView && m_oBView.m_upPlayerView->f_Play(l_strClipName, true);
    if (!l_bFound && m_oBView.m_upPlayerView) m_oBView.m_upPlayerView->f_Stop();
    m_oBView.m_strBattleRigClip = l_bFound ? l_strClipName : std::string();   // what plays (a test scenario checks it)
    f_HeroClipStarted();
}

void toms::cBattleSystem::f_UpdateBattleRig(int l_iDtMs) {
    const bool l_bShown = m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_iResultPauseMs > 0;
    if (!l_bShown) {
        if (!m_oBView.m_strBattleRigState.empty()) {
            if (m_oBView.m_upPlayerView) m_oBView.m_upPlayerView->f_Stop();
            m_oBView.m_strBattleRigState.clear();
            m_oBView.m_strBattleRigClip.clear();
        }
        return;
    }
    f_LoadBattleRig();
    if (!f_BattleRigReady()) { m_oCs.m_bEndClipDone = m_oCs.m_bWinPending; return; }   // no picture: nothing to wait for
    if (m_oBView.m_strBattleRigState == toms::state::g_pszWin || m_oBView.m_strBattleRigState == toms::state::g_pszLose) {   // the end clip: it stays on its last pose
        m_oBView.m_upPlayerView->f_Update(l_iDtMs);
        if (m_oCs.m_bWinPending && m_oBView.m_upPlayerView->f_Finished()) m_oCs.m_bEndClipDone = true;
        return;
    }
    // An attack or a miss plays to its end; then his turn decides: Attack chosen and waiting for the play = charge (the bow is
    // pulled once and held), else idle (the command menu, recovering).
    const bool l_bShooting = (m_oBView.m_strBattleRigState == toms::state::g_pszAttack || m_oBView.m_strBattleRigState == toms::state::g_pszMiss || m_oBView.m_strBattleRigState == toms::state::g_pszHurtBig ||
                              m_oBView.m_strBattleRigState == toms::state::g_pszLand || m_oBView.m_strBattleRigState == toms::state::g_pszJumpBack) && !m_oBView.m_upPlayerView->f_Finished();
    // the end: a win lets the last attack finish first; a fall starts at once
    if (m_oCs.m_bWinPending && m_oCs.m_iSlowMs <= 0 && (!l_bShooting || m_oCs.m_bLosePending)) {
        const std::string l_strClip = f_EndClip();
        if (m_oBView.m_upPlayerView->f_Has(l_strClip)) f_SetBattleRigState(m_oCs.m_bLosePending ? toms::state::g_pszLose : toms::state::g_pszWin, true, l_strClip);
        else m_oCs.m_bEndClipDone = true;
        m_oBView.m_upPlayerView->f_Update(l_iDtMs);
        return;
    }
    if (const std::string l_strJump = f_JumpClip(); !l_strJump.empty()) f_SetBattleRigState(l_strJump);   // to the monster and back (41 §4)
    else if (!l_bShooting && m_oCs.m_iTravelMs > 0 && f_ActorOf(-1)) f_SetBattleRigState(toms::state::g_pszRun);   // a 3D hero runs on with his own legs
    else if (!l_bShooting) f_SetBattleRigState(m_oCs.m_bActive && m_oCommands.f_Turn() == toms::eHeroTurn::Act ? toms::state::g_pszCharge : toms::state::g_pszIdle);
    m_oBView.m_upPlayerView->f_Update((int)std::lround((float)f_ClipDt(-1, l_iDtMs) * m_oBView.m_fBattleRigSpeed));   // (its events: the battle's own timers place the numbers)
}

void toms::cBattleSystem::f_DrawBattleRig() {
    // The battle screen's backdrop (common.rcss .focus: black at 80%). The UI draws over the game, so with the backdrop
    // in battle.rml the player and the monster would sit under it, drawn at a fifth of their brightness; it is drawn
    // here instead, under them (battle.rml has none).
    // a 3D stage is the backdrop (the host drew it); while it is still loading, darkness, not the painted one
    const bool l_bBackdrop = m_oBView.m_bBattle3DOn || (!m_oBView.m_bBattle3DComing && f_DrawBattleBackdrop());
    sQuad l_oBackdrop;
    l_oBackdrop.m_arrRect[0] = -4096.0f; l_oBackdrop.m_arrRect[1] = -4096.0f; l_oBackdrop.m_arrRect[2] = 16384.0f; l_oBackdrop.m_arrRect[3] = 16384.0f;
    l_oBackdrop.m_arrUv[0] = 0; l_oBackdrop.m_arrUv[1] = 0; l_oBackdrop.m_arrUv[2] = 1; l_oBackdrop.m_arrUv[3] = 1;
    l_oBackdrop.m_bSolid = true;
    l_oBackdrop.m_arrTint[0] = l_oBackdrop.m_arrTint[1] = l_oBackdrop.m_arrTint[2] = 0.0f;
    l_oBackdrop.m_arrTint[3] = std::min(1.0f, (l_bBackdrop ? 0.0f : 0xcc / 255.0f) + (l_bBackdrop ? 0.45f : 0.15f) * (float)m_oCs.m_iDimMs / 700.0f);   // a break dims it a moment
    if (m_oBView.m_bBattle3DOn) l_oBackdrop.m_arrTint[3] = 0.0f;   // a 3D stage dims as light (Battle3DCamera::m_fDim), edge to edge
    if (m_pRen && l_oBackdrop.m_arrTint[3] > 0.0f) m_pRen->f_DrawSprite(l_oBackdrop);
    // the screen shake (docs/gameplay/15 §3.8): the fighters and their effects move together, fading out
    float l_fOx = 0.0f, l_fOy = 0.0f;
    if (m_oCs.m_iShakeMs > 0 && m_oCs.m_fShakePx > 0.0f && !m_oBView.m_bBattle3DOn) {   // (on a 3D stage the camera shakes: f_Battle3DCamera)
        const float l_fAmp = m_oCs.m_fShakePx * (float)m_oCs.m_iShakeMs / (float)m_oCs.m_iShakeMsMax;
        std::uniform_real_distribution<float> l_oU(-l_fAmp, l_fAmp);
        l_fOx = l_oU(m_oShakeRng); l_fOy = l_oU(m_oShakeRng);
    }
    // the camera's close-up (docs/gameplay/16 §6.1): the fighters and their effects scaled about the one it is on
    float l_fZoom = 1.0f;
    glm::vec2 l_v2Focus(0.0f);
    if (m_oCs.m_iCamMs > 0 && m_oCs.m_fCamZoom > 1.0f && !m_oBView.m_bBattle3DOn) {   // (on a 3D stage the camera moves in)
        const float l_fIn = std::min(1.0f, (float)(m_oCs.m_iCamMsMax - m_oCs.m_iCamMs) / 200.0f), l_fOut = std::min(1.0f, (float)m_oCs.m_iCamMs / 300.0f);
        const float l_fK = std::min(l_fIn, l_fOut);
        l_fZoom = 1.0f + (m_oCs.m_fCamZoom - 1.0f) * l_fK * (2.0f - l_fK);
        const glm::vec4 l_v4Fb = f_FighterBox(m_oCs.m_iCamOn);
        l_v2Focus = {l_v4Fb.x + l_v4Fb.z * 0.5f, l_v4Fb.y + l_v4Fb.w * 0.5f};
        if (m_oCs.m_fCamPan > 0.0f && m_pRen) {   // ...and moved toward the middle of the screen (a move's focus on the hero)
            const glm::vec2 l_v2Mid((float)m_pRen->f_Width() * 0.5f, (float)m_pRen->f_Height() * 0.62f);   // (a little low: a tall fighter's head stays in view)
            const glm::vec2 l_v2Pan = (l_v2Mid - l_v2Focus) * m_oCs.m_fCamPan * l_fK * (2.0f - l_fK);
            l_fOx += l_v2Pan.x; l_fOy += l_v2Pan.y;
        }
    }
    auto l_fnZoomed = [&](glm::vec4 l_v4B) {
        return glm::vec4(l_v2Focus.x + (l_v4B.x - l_v2Focus.x) * l_fZoom + l_fOx, l_v2Focus.y + (l_v4B.y - l_v2Focus.y) * l_fZoom + l_fOy, l_v4B.z * l_fZoom, l_v4B.w * l_fZoom);
    };
    if (m_oBView.m_bBattle3DOn) f_DrawBattle3DStageFx();
    // The player's place on the battle screen (battle.rcss #player, wherever the layout put it: playerBox_) and each
    // monster's (battle.rcss .foe .fbox: foeBox_): the view fills its box, the feet at the bottom centre.
    const bool l_bFocus = f_CellIntroOn() && m_oCs.m_iTravelMs <= 0 && !m_oCs.m_bCellsShown;   // the first danger's moment: only the monster
    if (f_Battle3DSpritesOn()) {   // on the 3D stage: their sprites placed in the scene (the host draws them there, lit)
        if (!l_bFocus && f_BattleRigReady() && !m_oBView.m_strBattleRigState.empty()) f_DrawBattle3DFighter(-1);
        for (size_t l_nI = 0; l_nI < m_oBView.m_vFoeRigs.size() && l_nI < m_oCs.m_vFoes.size(); l_nI++)
            if (m_oBView.m_vFoeRigs[l_nI].m_upView && !m_oBView.m_vFoeRigs[l_nI].m_strState.empty()) f_DrawBattle3DFighter((int)l_nI);
        if (!l_bFocus) f_DrawGauntletWaiting();   // a boss's sequence: the monsters still to come, further on
    } else {
        if (!l_bFocus && f_BattleRigReady() && !m_oBView.m_strBattleRigState.empty()) m_oBView.m_upPlayerView->f_Draw(m_pRen, l_fnZoomed(f_FighterBox(-1) + glm::vec4(m_oBView.m_v2HeroShift.x, m_oBView.m_v2HeroShift.y, 0.0f, 0.0f)));
        for (size_t l_nI = 0; l_nI < m_oBView.m_vFoeRigs.size() && l_nI < m_oCs.m_vFoes.size(); l_nI++) {
            const sFoeRig& l_oFr = m_oBView.m_vFoeRigs[l_nI];
            if (!l_oFr.m_upView || l_oFr.m_strState.empty()) continue;
            glm::vec4 l_v4Box = f_FighterBox((int)l_nI);
            const glm::vec4 l_v4Pose = m_oAttackMoment.f_Pose((int)l_nI);   // its attack beat's pose (docs/gameplay/27 §2.6): feet kept on the ground
            l_v4Box = glm::vec4(l_v4Box.x + l_v4Pose.x - l_v4Box.z * (l_v4Pose.z - 1.0f) * 0.5f, l_v4Box.y + l_v4Pose.y - l_v4Box.w * (l_v4Pose.w - 1.0f), l_v4Box.z * l_v4Pose.z, l_v4Box.w * l_v4Pose.w);
            l_oFr.m_upView->f_Draw(m_pRen, l_fnZoomed(l_v4Box));
        }
    }
    if (m_spBattleFxFile) {
        glm::mat3 l_mat3Shake(1.0f);   // (and the close-up's scale)
        l_mat3Shake[0][0] = l_mat3Shake[1][1] = l_fZoom;
        l_mat3Shake[2][0] = l_v2Focus.x * (1.0f - l_fZoom) + l_fOx; l_mat3Shake[2][1] = l_v2Focus.y * (1.0f - l_fZoom) + l_fOy;
        for (sBattleFx& l_oB : m_oBView.m_vBattleFx)
            if (l_oB.m_oPlace.m_bWorld) f_DrawWorldFx(l_oB.m_oFx, l_oB.m_oPlace);
            else if (!l_oB.m_bOverUi) l_oB.m_oFx.f_Draw(m_pRen, m_spBattleFxFile->f_Atlases(), l_mat3Shake, nullptr);
        for (sCombatState::sFoe& l_oF : m_oCs.m_vFoes)   // each foe's own (f_PlayBattleFx on it)
            for (sCombatState::sFoe::sOwnedFx& l_oO : l_oF.m_vFx) {
                if (l_oO.m_oPlace.m_bWorld) f_DrawWorldFx(l_oO.m_oFx, l_oO.m_oPlace);
                else l_oO.m_oFx.f_Draw(m_pRen, m_spBattleFxFile->f_Atlases(), l_mat3Shake, nullptr);
            }
        m_pRen->f_SetLayer(1);   // the track's hints: over the battle screen's UI
        for (sBattleFx& l_oB : m_oBView.m_vBattleFx)
            if (l_oB.m_bOverUi) l_oB.m_oFx.f_Draw(m_pRen, m_spBattleFxFile->f_Atlases(), glm::mat3(1.0f), nullptr);
        m_pRen->f_SetLayer(0);
    }
}

void toms::cBattleSystem::f_UpdateBattleBackdrop(int l_iDtMs) {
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
        } else if (!m_oAudio.f_MusicKey().empty()) {
            m_oAudio.f_StopMusic(l_jMusic.value(toms::field::g_pszFadeOutMs, 800));
        }
        m_oBView.m_strBackdropAnim.clear();
        m_oBView.m_strPaintedClip.clear();
        m_oBView.m_bStageAsked = false;
        m_oBView.m_oBackdrop.f_Stop();
        m_oBView.m_vBackdropFx.clear();
        if (!m_oBView.m_jBattle3DStage.is_null()) m_oBView.m_jBattle3DStage = nullptr;
        m_oBView.m_iBattle3DTimeMs = 0;
        return;
    }
    if (m_bNoVisuals) return;   // nothing shown: the backdrop is made when it is (its row, its effects, the battle's music)
    m_oBView.m_iBattle3DTimeMs += l_iDtMs;
    for (toms::fx::cEffectInstance& l_oFx : m_oBView.m_vStageFireFx) l_oFx.f_Update(l_iDtMs / 1000.0f);
    for (sBattle3DFlash& l_oF : m_oBView.m_vBattle3DFlashes) {
        if (l_oF.m_iDelayMs > 0) l_oF.m_iDelayMs -= l_iDtMs;
        else l_oF.m_iMs -= l_iDtMs;
    }
    m_oBView.m_vBattle3DFlashes.erase(std::remove_if(m_oBView.m_vBattle3DFlashes.begin(), m_oBView.m_vBattle3DFlashes.end(),
                                            [](const sBattle3DFlash& l_oF) { return l_oF.m_iDelayMs <= 0 && l_oF.m_iMs <= 0; }),
                             m_oBView.m_vBattle3DFlashes.end());
    if (m_oBView.m_strBackdropAnim.empty() && m_upRes) {   // this floor's row: the first whose floors hold it, else the first
        const nlohmann::json l_jRows = m_oTuning.m_jBattleJson.value(toms::field::g_pszBackdrops, nlohmann::json::array());
        const int l_iFloor = f_BattleFloorNumber();
        m_oBView.m_jBattle3DStage = nullptr;   // the 3D stage of this floor (docs/gameplay/21): the first row whose floors hold it
        for (const auto& l_jR : m_oTuning.m_jBattleJson.value(toms::field::g_pszStages3d, nlohmann::json::array()))
            if (l_iFloor >= l_jR.value(toms::field::g_pszFrom, 1) && l_iFloor <= l_jR.value(toms::field::g_pszTo, 9999)) { m_oBView.m_jBattle3DStage = l_jR; break; }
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
        nlohmann::json l_jRow = l_jRows.empty() ? nlohmann::json::object() : l_jRows[0];
        for (const auto& l_jR : l_jRows)
            if (l_iFloor >= l_jR.value(toms::field::g_pszFrom, 1) && l_iFloor <= l_jR.value(toms::field::g_pszTo, 9999)) { l_jRow = l_jR; break; }
        // the battle's music, by key: a boss's tier (enemies.json "bossTier": mini / stage / final; the highest among the
        // monsters), else this floor's row, else battle.json "music" "normal"
        const nlohmann::json l_jMusic = m_oTuning.m_jBattleJson.value(toms::field::g_pszMusic, nlohmann::json::object());
        std::string l_strMusic;
        int l_iTierRank = 0;
        for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) {
            const auto l_itT = m_oData.m_mapEnemyTpl.find(l_oF.m_oEnemy.m_strId);
            const std::string l_strTier = l_itT != m_oData.m_mapEnemyTpl.end() ? l_itT->second.value(toms::field::g_pszBossTier, std::string()) : std::string();
            const int l_iRank = l_strTier == toms::boss_tier::g_pszFinal ? 3 : l_strTier == toms::boss_tier::g_pszStage ? 2 : l_strTier == toms::boss_tier::g_pszMini ? 1 : 0;
            const std::string l_strKey = l_jMusic.value(toms::field::g_pszBoss, nlohmann::json::object()).value(l_strTier, std::string());
            if (l_iRank > l_iTierRank && !l_strKey.empty()) { l_iTierRank = l_iRank; l_strMusic = l_strKey; }
        }
        if (l_strMusic.empty()) l_strMusic = l_jRow.value(toms::field::g_pszMusic, l_jMusic.value(toms::field::g_pszNormal, std::string()));
        if (!l_strMusic.empty()) m_oAudio.f_PlayMusic(l_strMusic, l_jMusic.value(toms::field::g_pszVolume, 0.5f), l_jMusic.value(toms::field::g_pszFadeInMs, 400));
        const std::string l_strAnim = l_jRow.value(toms::field::g_pszAnim, std::string());
        if (l_strAnim.empty()) { m_oBView.m_bStageAsked = true; return; }
        m_oBView.m_strBackdropAnim = l_strAnim;
        m_oBView.m_strPaintedClip = l_jRow.value(toms::field::g_pszClip, std::string(toms::state::g_pszIdle));
        const nlohmann::json l_jSize = l_jRow.value(toms::field::g_pszSize, nlohmann::json::array({1, 1}));
        m_oBView.m_fBackdropW = l_jSize[0].get<float>();
        m_oBView.m_fBackdropH = l_jSize[1].get<float>();
        f_LoadBattleFxFile();
        m_oBView.m_vBackdropFx.clear();
        if (m_spBattleFxFile)
            for (const auto& l_jFx : l_jRow.value(toms::field::g_pszFx, nlohmann::json::array()))
                if (const toms::fx::sEffect* l_pE = m_spBattleFxFile->f_Find(l_jFx.get<std::string>())) {
                    m_oBView.m_vBackdropFx.emplace_back();
                    m_oBView.m_vBackdropFx.back().f_Play(l_pE, (uint32_t)m_oBView.m_vBackdropFx.size());
                    for (int l_iK = 0; l_iK < 60; l_iK++) m_oBView.m_vBackdropFx.back().f_Update(0.1f);   // already in the air when the battle opens
                }
    }
    if (!m_oBView.m_strPaintedClip.empty() && !(m_oBView.m_jBattle3DStage.is_object() && f_StageSoon())) f_LoadPaintedBackdrop();
    m_oBView.m_bStageAsked = true;
    if (m_oCs.m_bCellsOn) {   // the hero's picture eases toward its cell
        const int l_iCol = m_oCs.m_iHeroCell % m_oCs.m_iCellCols, l_iRow = m_oCs.m_iHeroCell / m_oCs.m_iCellCols;
        const float l_fNear = m_oCs.m_iCellRows > 1 ? 1.0f - (float)l_iRow / (float)(m_oCs.m_iCellRows - 1) : 0.0f;   // 1 in the row near the monster, 0 in the far one
        const glm::vec2 l_v2Want(((float)l_iCol - (float)(m_oCs.m_iCellCols - 1) * 0.5f) * m_oCellRules.m_fShiftX + l_fNear * m_oCellRules.m_fShiftNear, -l_fNear * m_oCellRules.m_fShiftY);
        m_oBView.m_v2HeroShift += (l_v2Want - m_oBView.m_v2HeroShift) * std::min(1.0f, (float)l_iDtMs * 0.015f);
    } else {   // a beat's dodge (docs/gameplay/27 §2.3): a quick step its way, then back
        m_oBView.m_v2HeroShift += (m_oAttackMoment.f_HeroStep() - m_oBView.m_v2HeroShift) * std::min(1.0f, (float)l_iDtMs * 0.03f);
    }
    m_oBView.m_oBackdrop.f_Update(l_iDtMs);
    for (toms::fx::cEffectInstance& l_oFx : m_oBView.m_vBackdropFx) l_oFx.f_Update(l_iDtMs / 1000.0f);
}

void toms::cBattleSystem::f_LoadPaintedBackdrop() {
    const std::string l_strClip = std::exchange(m_oBView.m_strPaintedClip, std::string());
    auto l_spA = m_upRes->f_Get<toms::res::cAnimRes>(m_oBView.m_strBackdropAnim);
    if (!l_spA->f_Ok()) { std::fprintf(stderr, "[battle] %s: %s\n", m_oBView.m_strBackdropAnim.c_str(), l_spA->f_Error().c_str()); return; }
    m_oBattle.f_SetBackdrop(l_spA);   // held by the battle node
    m_oBView.m_oBackdrop.f_Play(l_spA->f_Find(l_strClip));
}

bool toms::cBattleSystem::f_DrawBattleBackdrop() {
    if (!m_pRen || !m_spBackdrop || !m_oBView.m_oBackdrop.f_Clip()) return false;
    const float l_fW = (float)m_pRen->f_Width(), l_fH = (float)m_pRen->f_Height();
    const float l_fScale = std::max(l_fW / m_oBView.m_fBackdropW, l_fH / m_oBView.m_fBackdropH);   // it covers the screen, any shape, cut at the sides or top and bottom
    const glm::mat3 l_mat3At = toms::anim::f_Placement(l_fW * 0.5f, l_fH * 0.5f, l_fScale);
    m_oBView.m_oBackdrop.f_Draw(m_pRen, m_spBackdrop->f_Atlases(), l_mat3At);
    if (m_spBattleFxFile)
        for (toms::fx::cEffectInstance& l_oFx : m_oBView.m_vBackdropFx) l_oFx.f_Draw(m_pRen, m_spBattleFxFile->f_Atlases(), l_mat3At, nullptr);
    return true;
}

std::string toms::cBattleSystem::f_MonsterSprite(int l_iFoe) const {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return std::string();
    const sEnemyInst& l_oE = m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy;
    return l_oE.m_bBoss ? std::string("boss_demonlord") : m_oArt.f_TypeSprite("monster", l_oE.m_strId);
}

toms::sFighterLook toms::cBattleSystem::f_MonsterLook(int l_iFoe) const {
    // The look's (looks.json "render" / "character" / "model", following "base"), else the shared monster clips.
    toms::sFighterLook l_oLook;
    l_oLook.m_strCharacter = toms::key::g_pszAnimMonsterBattle;
    const std::string& l_strOwn = m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strLook;
    std::string l_strName = l_strOwn.empty() ? std::string("monster") : l_strOwn;
    bool l_bCharacter = false, l_bRender = false, l_bModel = false;
    for (int l_iStep = 0; l_iStep < 6 && !l_strName.empty(); l_iStep++) {
        auto l_itIt = m_oTuning.m_oLooks.m_mapLooks.find(l_strName);
        if (l_itIt == m_oTuning.m_oLooks.m_mapLooks.end()) break;
        const toms::sLook& l_oL = l_itIt->second;
        if (!l_bCharacter && !l_oL.m_strCharacter.empty()) { l_oLook.m_strCharacter = l_oL.m_strCharacter; l_bCharacter = true; }
        if (!l_bRender && !l_oL.m_strRender.empty()) { l_oLook.m_strRender = l_oL.m_strRender; l_bRender = true; }
        if (!l_bModel && !l_oL.m_strModel.empty()) { l_oLook.m_strModel = l_oL.m_strModel; l_bModel = true; }
        l_strName = l_oL.m_strBase;
    }
    return l_oLook;
}

void toms::cBattleSystem::f_SetFoeRigState(int l_iFoe, const std::string& l_strState) {
    sFoeRig& l_oFr = m_oBView.m_vFoeRigs[(size_t)l_iFoe];
    if (f_ActorSoon(l_iFoe)) {   // its 3D figure in a moment (f_LoadBattleRig)
        l_oFr.m_upView.reset();
        l_oFr.m_strState.clear();
        return;
    }
    l_oFr.m_strState = l_strState;
    // the view, made again when the monster changed (transformInto): its sprite's longer side fills the box (a 2-wide
    // golem as wide as the box), as the picture it replaces
    const std::string l_strSprite = f_MonsterSprite(l_iFoe);
    if (!l_oFr.m_upView || l_oFr.m_strSprite != l_strSprite || f_ActorChanged(l_iFoe)) {
        l_oFr.m_strSprite = l_strSprite;
        const toms::sAtlasRegion* l_pR = m_oSprites.m_oSpriteAtlas.f_Find(l_strSprite);
        const float l_fLonger = l_pR ? (float)std::max({l_pR->m_iOrigW, l_pR->m_iOrigH, 1}) : 32.0f;
        l_oFr.m_upView = f_MakeActorView(l_iFoe);
        if (!l_oFr.m_upView) l_oFr.m_upView = m_oArt.f_MakeFighterView(f_MonsterLook(l_iFoe),
                                  [this, l_strSprite](const toms::anim::sClip& l_oC) { return m_oArt.f_FitClipToCharacter(l_oC, l_strSprite); },
                                  l_fLonger, true);
        // a monster made from another's look carries its own colour (enemies.json "tint" [r, g, b(, a)])
        const auto l_itT = m_oData.m_mapEnemyTpl.find(m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strId);
        if (l_oFr.m_upView && l_itT != m_oData.m_mapEnemyTpl.end() && l_itT->second.contains(toms::field::g_pszTint) && l_itT->second[toms::field::g_pszTint].is_array()) {
            const nlohmann::json& l_jT = l_itT->second[toms::field::g_pszTint];
            glm::vec4 l_v4T(1.0f);
            for (int l_iI = 0; l_iI < 4 && l_iI < (int)l_jT.size(); l_iI++) if (l_jT[(size_t)l_iI].is_number()) l_v4T[l_iI] = l_jT[(size_t)l_iI].get<float>();
            l_oFr.m_upView->f_SetTint(l_v4T);
        }
    }
    l_oFr.m_strClip.clear();
    if (!l_oFr.m_upView) return;
    // the look's clip for this status (data/looks.json), the monster's own version of it first, else the shared one
    const std::string& l_strId = m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strId;
    const toms::sLookState* l_pLs = m_oTuning.m_oLooks.f_Find(m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strLook, l_strState);
    const std::string l_strClip = l_pLs && !l_pLs->m_strClip.empty() ? l_pLs->m_strClip : l_strState;
    // a look without the special attack's clips: "power" plays its "special", "charge" its idle
    // ...and an attack's own clip ("attack_slash") its shared "attack"
    const bool l_bOwnAttack = l_strState != toms::state::g_pszAttack && l_strState.rfind(toms::state::g_pszAttack, 0) == 0;
    const std::string l_strFallback = l_strState == toms::state::g_pszPower ? toms::state::g_pszSpecial : l_strState == toms::state::g_pszCharge ? toms::state::g_pszIdle
                                    : l_bOwnAttack ? toms::state::g_pszAttack : std::string();
    // A monster borrowing another's look (enemies.json "look": "astrowl" on the sanctum_warden) finds the look's own
    // clips ("idle_astrowl"): without that it played nothing and stood invisible.
    const std::string& l_strLook = m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_strLook;
    auto l_fnPlay = [&](const std::string& l_strName) {
        return l_oFr.m_upView->f_Play(l_strName + "_" + l_strId, true) ||
               (!l_strLook.empty() && l_strLook != l_strId && l_oFr.m_upView->f_Play(l_strName + "_" + l_strLook, true)) ||
               l_oFr.m_upView->f_Play(l_strName, true);
    };
    if (l_fnPlay(l_strClip) || (!l_bOwnAttack && l_oFr.m_upView->f_Play(l_strState, true)) || (!l_strFallback.empty() && l_fnPlay(l_strFallback)))
        l_oFr.m_strClip = l_oFr.m_upView->f_Clip();
    else
        l_oFr.m_upView->f_Stop();
    const int l_iStartAt = std::exchange(l_oFr.m_iStartAtMs, 0);
    if (toms::cActor3D* l_pA = l_iStartAt > 0 ? l_oFr.m_upView->f_Actor() : nullptr) l_pA->f_SkipTo((float)l_iStartAt);
}

void toms::cBattleSystem::f_UpdateMonsterRig(int l_iDtMs) {
    const bool l_bShown = m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_iResultPauseMs > 0;
    if (!l_bShown) {
        for (sFoeRig& l_oFr : m_oBView.m_vFoeRigs) {
            if (l_oFr.m_upView) l_oFr.m_upView->f_Stop();
            l_oFr.m_strState.clear(); l_oFr.m_strClip.clear(); l_oFr.m_strRequest.clear();
        }
        return;
    }
    if (m_oBView.m_vFoeRigs.size() != m_oCs.m_vFoes.size()) m_oBView.m_vFoeRigs.resize(m_oCs.m_vFoes.size());
    m_oBView.m_iBlowInMs = std::max(0, m_oBView.m_iBlowInMs - l_iDtMs);
    for (size_t l_nI = 0; l_nI < m_oBView.m_vFoeRigs.size(); l_nI++) {
        sFoeRig& l_oFr = m_oBView.m_vFoeRigs[l_nI];
        const int l_iFoe = (int)l_nI;
        const bool l_bWait = m_oBView.m_iBlowInMs > 0 && (m_oCs.m_vFoes[l_nI].f_Down() || l_oFr.m_strRequest == toms::state::g_pszDie);   // the 3D hero's blow is on its way
        if (l_bWait) {
        } else if (!l_oFr.m_strRequest.empty() && l_oFr.m_strState != toms::state::g_pszDie) {   // an attack, a hit or its fall: from the start
            const std::string l_strReq = l_oFr.m_strRequest;
            l_oFr.m_strRequest.clear();
            f_SetFoeRigState(l_iFoe, l_strReq);
        } else {
            l_oFr.m_strRequest.clear();
            // every status but idle plays to its end; then the fight decides: down or won = die (it stays gone), else idle
            const bool l_bOneShot = !l_oFr.m_strState.empty() && l_oFr.m_strState != toms::state::g_pszIdle && l_oFr.m_strState != toms::state::g_pszCharge;
            if (l_oFr.m_strState != toms::state::g_pszDie && !(l_bOneShot && l_oFr.m_upView && !l_oFr.m_upView->f_Finished())) {
                // a special attack powering up or charging holds "charge" (a hurt plays and comes back to it)
                const std::string l_strNext = m_oCs.m_bWon || m_oCs.m_vFoes[l_nI].f_Down() ? toms::state::g_pszDie : f_FoeCharging(l_iFoe) ? toms::state::g_pszCharge : toms::state::g_pszIdle;
                if (l_strNext != l_oFr.m_strState || f_ActorChanged(l_iFoe)) f_SetFoeRigState(l_iFoe, l_strNext);
            }
        }
        if (l_oFr.m_upView) l_oFr.m_upView->f_Update(f_ClipDt(l_iFoe, l_iDtMs));   // (its events: the battle's own timers place the numbers)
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
