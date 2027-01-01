// battle_system_play.cpp -- the weapon's play (touch_play.h): its area, the pointer, what each answer does, part of cBattleSystem (battle_system.h).
#include "battle_system.h"

#include "dodge_game.h"
#include "Audio.h"
#include "attack_moment.h"
#include "battle_party.h"
#include "battle_rules.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "combo_play.h"
#include "damage_formula.h"
#include "equipment_system.h"
#include "field_keys.h"
#include "game_content.h"
#include "game_helpers.h"
#include "game_names.h"
#include "game_settings.h"
#include "hero_progress.h"
#include "localization.h"
#include "owned_gear.h"
#include "play_type.h"
#include "power_bar.h"
#include "render_iface.h"
#include "res_keys.h"
#include "save_slots.h"
#include "scenario_state.h"
#include "screen_size.h"
#include "special_moves.h"
#include "text_keys.h"
#include "touch_play.h"
#include "weapon_levels.h"
#include "weapon_play.h"

#include <json.hpp>
#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

using namespace toms::game_detail;

toms::ePlayType toms::cBattleSystem::f_BattlePlayType() const {
    if (!m_oScenario.m_strPlayOverride.empty() && m_oScenario.m_strPlayOverride != "weapon") return toms::f_PlayTypeFromString(m_oScenario.m_strPlayOverride);
    return toms::f_PlayTypeFromString(m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).m_strPlay);
}

glm::vec4 toms::cBattleSystem::f_TouchArea() const {
    // Never over a monster (the owner, 2026-11-12), and on the player's head (2026-11-13: "the command to attack monster
    // please show on player's head"): one area for every play -- the bow's target, the sword's prompts
    // (TouchPlay::promptAt: the area's bottom middle), the staff's circles, a mash -- centred over the hero, its bottom a
    // quarter of his height over his box (his painted head reaches about a fifth above it: his face stays clear); kept on the screen. The monsters' names and HP sit on their own heads.
    const glm::vec2 l_v2Screen = toms::f_ScreenSize(m_pRen);
    const float l_fW = l_v2Screen.x, l_fH = l_v2Screen.y;
    const float l_fMargin = 12.0f, l_fTop = 8.0f;
    const bool l_bBar = f_BattlePlayType() == toms::ePlayType::eHINT_BAR && !m_oCs.m_oSkill.m_bOn;   // (room for a row of hints)
    const float l_fAreaW = std::min(l_bBar ? 600.0f : 420.0f, l_fW - 2.0f * l_fMargin), l_fAreaH = l_fH > l_fW ? 160.0f : 120.0f;   // portrait: a little taller
    const glm::vec4 l_v4Hero = f_FighterBox(-1);
    // the weapon's "around" (weapon_play.json): "between": halfway between the hero and the monster he aims at, over their
    // heads (the bow, the owner 2026-11-23: "around the center"); "monster": round the monster aimed at (the staff, the
    // owner 2026-11-23: "show around the monster, not above the player"); else over the hero's head
    const std::string l_strAround = m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).m_strAround;
    if (l_strAround == toms::around::g_pszCenter) {   // the middle of the screen, as wide as fits (the staff, the owner, 2026-11-27)
        const float l_fAw = std::min(560.0f, l_fW - 2.0f * l_fMargin);
        const float l_fAh = std::min(340.0f, std::max(120.0f, l_fH - 170.0f - 2.0f * l_fTop));
        const float l_fCy = std::clamp(l_fH * 0.45f - l_fAh * 0.5f, l_fTop, std::max(l_fTop, l_fH - 170.0f - l_fAh));
        return glm::vec4((l_fW - l_fAw) * 0.5f, l_fCy, l_fAw, l_fAh);
    }
    // (the camera behind him, the monster in the middle of the picture: "between" is on the monster then, 41 §5)
    const bool l_bShot = l_strAround == toms::around::g_pszBetween && m_oShots.f_On();
    if ((l_strAround == "monster" || l_bShot) && !m_oCs.m_vFoes.empty()) {
        const glm::vec4 l_v4Foe = f_FighterBox(std::clamp(m_oCs.m_iTarget, 0, (int)m_oCs.m_vFoes.size() - 1));
        // as wide and tall as the monster's picture and a little more, at least 360 x 240 (room for the circles round it)
        const float l_fAw = std::min(l_fW - 2.0f * l_fMargin, l_bShot ? std::max(130.0f, l_v4Foe.z) : std::max(360.0f, l_v4Foe.z * 1.6f));
        const float l_fAh = std::min(l_fH - 2.0f * l_fTop, l_bShot ? std::max(110.0f, l_v4Foe.w) : std::max(240.0f, l_v4Foe.w * 1.2f));
        const float l_fCx = std::clamp(l_v4Foe.x + l_v4Foe.z * 0.5f - l_fAw * 0.5f, l_fMargin, std::max(l_fMargin, l_fW - l_fMargin - l_fAw));
        const float l_fCy = std::clamp(l_v4Foe.y + l_v4Foe.w * 0.5f - l_fAh * 0.5f, l_fTop, std::max(l_fTop, l_fH - 170.0f - l_fAh));
        return glm::vec4(l_fCx, l_fCy, l_fAw, l_fAh);
    }
    if (l_strAround == toms::around::g_pszBetween && !m_oCs.m_vFoes.empty()) {
        const glm::vec4 l_v4Foe = f_FighterBox(std::clamp(m_oCs.m_iTarget, 0, (int)m_oCs.m_vFoes.size() - 1));
        const float l_fMid = (l_v4Hero.x + l_v4Hero.z * 0.5f + l_v4Foe.x + l_v4Foe.z * 0.5f) * 0.5f;
        const float l_fHeads = std::min(l_v4Hero.y, l_v4Foe.y);
        const float l_fCx = std::clamp(l_fMid - l_fAreaW * 0.5f, l_fMargin, std::max(l_fMargin, l_fW - l_fMargin - l_fAreaW));
        const float l_fCy = std::clamp(std::min(l_fH * 0.5f - l_fAreaH, l_fHeads - l_fAreaH * 0.5f), l_fTop, std::max(l_fTop, l_fH - 170.0f - l_fAreaH));
        return glm::vec4(l_fCx, l_fCy, l_fAreaW, l_fAreaH);
    }
    const float l_fX = std::clamp(l_v4Hero.x + l_v4Hero.z * 0.5f - l_fAreaW * 0.5f, l_fMargin, std::max(l_fMargin, l_fW - l_fMargin - l_fAreaW));
    const float l_fY = std::clamp(l_v4Hero.y - (l_bBar ? 4.0f : l_v4Hero.w * 0.25f) - l_fAreaH, l_fTop, std::max(l_fTop, l_fH - 170.0f - l_fAreaH));
    return glm::vec4(l_fX, l_fY, l_fAreaW, l_fAreaH);
}

toms::sTouchPlaySettings toms::cBattleSystem::f_TouchSettingsFor(toms::ePlayType l_eType) const {
    toms::sTouchPlaySettings l_oS = m_oTouchSettings;
    // DEX widens every play's tolerance (17 §4.4), each with its own limit
    const int l_iDex = std::max(0, m_oProgress.f_AttrValue("dex"));
    const float l_fDexDeg = (float)l_iDex * l_oS.m_fDexWayDeg;
    l_oS.m_fSliceTolerance = std::max(l_oS.m_fSliceTolerance, std::min(l_oS.m_fSliceTolerance + l_fDexDeg / 57.29578f, l_oS.m_fDexWayMaxDeg / 57.29578f));
    l_oS.m_fGestureExtraDeg = std::min(l_fDexDeg, l_oS.m_fDexGestureMaxDeg);
    l_oS.m_fShapeTolerance = std::min(0.35f, l_oS.m_fShapeTolerance + (float)l_iDex * l_oS.m_fDexCornerPct / 100.0f);
    l_oS.m_fCornerBonus = std::min(0.5f, (float)l_iDex * l_oS.m_fDexCornerPct / 100.0f);
    l_oS.m_oSliceCue.m_iInputMs = std::max(l_oS.m_oSliceCue.m_iInputMs, std::min(l_oS.m_oSliceCue.m_iInputMs + l_iDex * l_oS.m_iDexWindowMs, l_oS.m_oSliceCue.m_iCueMs - 100));
    l_oS.m_iCircleTapMs += l_iDex * l_oS.m_iDexWindowMs;
    l_oS.m_iRecallAnswerMs += l_iDex * l_oS.m_iDexWindowMs;   // the memory blade's answer time and a chain's (22 §2, §3)
    l_oS.m_iChainTimeMs += l_iDex * l_oS.m_iDexWindowMs;
    l_oS.m_iSpinTimeMs += l_iDex * l_oS.m_iDexWindowMs;     // a spin's time (22 §4)
    if (l_eType == toms::ePlayType::ePULL_RELEASE) {   // the long bow (docs/gameplay/26): its line's growth by level, DEX and STR into its rings
        const std::string l_strKey = m_oGear.f_WeaponKey();
        l_oS.m_fBowGrowPerSec = m_oTuning.m_oWeaponPlay.f_Get(l_strKey).f_AimGrowAt(m_oWeaponLevels.f_Level(l_strKey));
        if (l_oS.m_fBowGrowPerSec > 0.0f) {
            const float l_fDex = (float)std::max(0, m_oProgress.f_AttrValue("dex")), l_fStr = (float)std::max(0, m_oProgress.f_AttrValue("str"));
            l_oS.m_fBowRingScale = 1.0f + l_oS.m_v2BowDex.x * l_fDex / (l_fDex + l_oS.m_v2BowDex.y);
            l_oS.m_fBowStrBonus = 1.0f + l_oS.m_v2BowStr.x * l_fStr / (l_fStr + l_oS.m_v2BowStr.y);
            l_oS.m_v2BowOrigin = f_WeaponPoint();
        }
    }
    if (l_eType == toms::ePlayType::ePULL_RELEASE) {   // STR holds the pull longer, DEX keeps the aim still (16 §3.2)
        l_oS.m_iBowHoldMs += std::max(0, m_oProgress.f_AttrValue("str")) * l_oS.m_iBowHoldPerStr;
        l_oS.m_fBowShakePx /= 1.0f + (float)std::max(0, m_oProgress.f_AttrValue("dex")) * l_oS.m_fBowShakePerDex;
    }
    return l_oS;
}

void toms::cBattleSystem::f_ArmTouchPlay(bool l_bUltimate, int l_iPoints) {
    const toms::ePlayType l_eType = f_BattlePlayType();
    if (l_eType == toms::ePlayType::ePULL_RELEASE && !l_bUltimate) l_iPoints = 1;   // a normal attack is one arrow (16 §3.2)
    toms::sTouchPlaySettings l_oS = f_TouchSettingsFor(l_eType);
    if (toms::f_IsSwipePlay(l_eType)) {   // the level's gesture prompts take the last places (17 §4.2)
        const std::string l_strKey = m_oGear.f_WeaponKey();
        const std::vector<std::string> l_vShapes = m_oTuning.m_oWeaponPlay.f_Get(l_strKey).f_SwipeCuesAt(m_oWeaponLevels.f_Level(l_strKey));
        l_oS.m_vSliceCues.assign((size_t)l_iPoints, l_eType == toms::ePlayType::eSWIPE_GESTURE ? toms::gesture::g_pszV : toms::gesture::g_pszWay);
        for (size_t l_nK = 0; l_nK < l_vShapes.size() && l_nK < l_oS.m_vSliceCues.size(); l_nK++) l_oS.m_vSliceCues[l_oS.m_vSliceCues.size() - l_vShapes.size() + l_nK] = l_vShapes[l_nK];
        if (l_eType == toms::ePlayType::eSWIPE_CHAIN)   // all shown at once (the memory blade): each shape adds its drawing time
            for (const std::string& l_strCue : l_oS.m_vSliceCues) {
                const auto l_it = l_oS.m_mapCueExtraMs.find(l_strCue);
                if (l_it != l_oS.m_mapCueExtraMs.end()) l_oS.m_iChainTimeMs += l_it->second;
            }
        if (l_eType == toms::ePlayType::eSWIPE_RECALL) {   // the memory blade's timing by its level (weapon_play.json "recall", 22 §2)
            const toms::sWeaponPlay::sRecall l_oR = m_oTuning.m_oWeaponPlay.f_Get(l_strKey).f_RecallAt(m_oWeaponLevels.f_Level(l_strKey));
            const int l_iDexMs = l_oS.m_iRecallAnswerMs - m_oTouchSettings.m_iRecallAnswerMs;   // (what DEX added above)
            if (l_oR.m_iShowMs >= 0) l_oS.m_iRecallShowMs = l_oR.m_iShowMs;
            if (l_oR.m_iAnswerMs >= 0) l_oS.m_iRecallAnswerMs = l_oR.m_iAnswerMs + l_iDexMs;
            if (l_oR.m_iPerCueMs >= 0) l_oS.m_iRecallPerCueMs = l_oR.m_iPerCueMs;
            if (l_oR.m_fReverse >= 0.0f) l_oS.m_fRecallReverse = l_oR.m_fReverse;
        }
    }
    if (l_eType == toms::ePlayType::eHINT_BAR) {   // the daggers' bar; DEX widens its windows and its ways as every play's
        l_oS.m_oHintBar = m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).m_oHintBar;
        l_oS.m_oHintBar.m_iWindowMs += std::max(0, m_oProgress.f_AttrValue("dex")) * l_oS.m_iDexWindowMs / 4;
        l_oS.m_oHintBar.m_fTolerance = l_oS.m_fSliceTolerance;
    }
    if (l_eType == toms::ePlayType::eSEQUENCE_CLICK) {   // the circles as a symbol, by the weapon's level (data/circle_symbols.json)
        const std::string l_strKey = m_oGear.f_WeaponKey();
        const int l_iLv = m_oWeaponLevels.f_Level(l_strKey);
        l_oS.m_vCircleSymbol = m_oTuning.m_oCircleSymbols.f_Pick(l_strKey, l_iLv, l_iPoints, m_oPlayRng, nullptr, &l_oS.m_vCircleTimesMs);
        if (!m_vDebugSymbolPoints.empty()) {   // the battle editor's Try: its symbol, with as many circles as it has
            l_iPoints = (int)m_vDebugSymbolPoints.size();
            l_oS.m_vCircleSymbol = m_vDebugSymbolPoints;
            l_oS.m_vCircleTimesMs = m_vDebugSymbolTimesMs.size() == m_vDebugSymbolPoints.size() ? m_vDebugSymbolTimesMs : std::vector<int>();
        }
    }
    m_oBView.m_v4TouchArmedArea = f_TouchArea();
    m_oCs.m_oTouch.f_Start(l_eType, l_iPoints, l_bUltimate, m_oBView.m_v4TouchArmedArea, (uint32_t)m_oPlayRng(), l_oS);   // new places and order each attack
    m_oCs.m_iPlayDealt = 0;
    if (!m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).m_bComboKeep) m_oCs.m_iComboCount = 0;   // a new attack, a new combo (the bow's goes on)
    m_oCs.m_bTouchPaid = l_bUltimate;   // the ultimate costs no stamina and runs at once with a full charge
    m_oCs.m_fTouchCharge = l_bUltimate ? 1.0f : 0.0f;
    if (!l_bUltimate && m_oCs.m_oTouch.f_Started()) {   // the sword and the staff start by themselves: the attack starts now
        m_oCs.m_bTouchPaid = true;
        m_oCs.m_fTouchCharge = m_oProgress.f_ComboCharge();
        if (m_oCs.m_ePace == toms::ePace::Stamina) m_oCs.m_fStamina = std::max(0.0f, m_oCs.m_fStamina - (float)m_oTuning.m_oPaceSettings.m_iAttackCost);
    }
    m_oBView.m_bTouchHeld = false;
}

void toms::cBattleSystem::f_BattlePointer(int l_iPhase, float l_fX, float l_fY) {
    if (f_DodgeOn()) { m_oBView.m_bTouchHeld = false; m_upDodge->f_Pointer(l_iPhase, l_fX, l_fY); return; }
    if (f_MomentOn()) { m_oBView.m_bTouchHeld = false; m_oAttackMoment.f_Pointer(l_iPhase, l_fX, l_fY); return; }   // a monster attack's beat: the finger answers it, no attack (27 §2.2)
    if (m_oCs.m_iIntroFoeFire >= 0) { m_oBView.m_bTouchHeld = false; return; }   // a monster is about to attack: no attack now (the owner, 2026-11-27)
    if (l_iPhase == 0) f_SkipBossIntro();
    if (l_iPhase == 0 && f_CellIntroOn()) return;   // no new press while everything waits; a pull already held can still let go
    if (f_HeroDown()) { m_oBView.m_bTouchHeld = false; return; }   // knocked down (f_KnockDownHero): his play was stopped, nothing new
    // a wand, daggers, a hammer: only the timing counts, so a press anywhere on the screen is the tap (the owner, 2026-12-28)
    if (l_iPhase == 0 && m_oCs.m_bActive && !m_oCs.m_bWinPending && !m_oCs.m_oSkill.m_bOn && m_oCs.m_oCombo.f_Running()) { f_BattleTapAttack(); return; }
    if (!m_oCs.m_bActive || m_oCs.m_bWinPending || !m_oCs.m_oTouch.f_Running()) { m_oBView.m_bTouchHeld = false; return; }
    if (m_oCs.m_oSkill.m_bOn && m_oCs.m_oSkill.m_ePhase != sCombatState::sSkillRun::ePhase::Play) return;   // a move's show: watch it
    if (l_iPhase == 0 && !m_oCs.m_oTouch.f_Started() && m_oCs.m_ePace == toms::ePace::Stamina && m_oCs.m_fStamina < (float)m_oTuning.m_oPaceSettings.m_iAttackCost) {
        m_oCs.m_strLog = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszNoStamina);   // the stamina pace: starting an attack costs it (13 §6.3)
        m_oAudio.f_Play(toms::key::g_pszSfxDeny);
        return;
    }
    if (l_iPhase == 0) m_oBView.m_bTouchHeld = true;
    else if (!m_oBView.m_bTouchHeld) return;   // a press that began on a button, or before the play
    if (l_iPhase == 2) m_oBView.m_bTouchHeld = false;
    const int l_iIndex = m_oCs.m_oTouch.f_Index(), l_iHits = m_oCs.m_oTouch.f_Result().m_iHits;
    const bool l_bWasStarted = m_oCs.m_oTouch.f_Started();
    m_oCs.m_oTouch.f_Pointer(l_iPhase, l_fX, l_fY);
    if (m_oCs.m_oTouch.f_Started() && !l_bWasStarted && !m_oCs.m_bTouchPaid) {   // the bow's first pull: the attack starts (07 §4)
        m_oCs.m_bTouchPaid = true;
        m_oCs.m_fTouchCharge = m_oProgress.f_ComboCharge();
        if (m_oCs.m_ePace == toms::ePace::Stamina) m_oCs.m_fStamina = std::max(0.0f, m_oCs.m_fStamina - (float)m_oTuning.m_oPaceSettings.m_iAttackCost);
    }
    f_TouchPlayed(l_iIndex, l_iHits);
}

// Every frame, the fight waiting or not: a bow's target follows its area round the monster, the long bow's line starts at
// the hero's hand, wherever the camera has put them (a monster's special attack comes close on it and pans; the owner,
// 2026-11-27: "the red target and the aim line become weird ... make the aim line to the red target still attackable").
void toms::cBattleSystem::f_FollowBowPlay() {
    toms::cTouchPlay& l_oP = m_oCs.m_oTouch;
    if (!m_oCs.m_bActive || !l_oP.f_Running() || l_oP.f_Type() != toms::ePlayType::ePULL_RELEASE || m_oCs.m_oSkill.m_bOn || !m_oBView.m_bBattleBoxesKnown) return;
    const glm::vec4 l_v4A = f_TouchArea();
    if (std::fabs(l_v4A.x - m_oBView.m_v4TouchArmedArea.x) + std::fabs(l_v4A.y - m_oBView.m_v4TouchArmedArea.y) + std::fabs(l_v4A.z - m_oBView.m_v4TouchArmedArea.z) + std::fabs(l_v4A.w - m_oBView.m_v4TouchArmedArea.w) > 0.5f) {
        l_oP.f_FollowArea(l_v4A);
        m_oBView.m_v4TouchArmedArea = l_v4A;
    }
    if (l_oP.f_GrowMode()) l_oP.f_SetBowOrigin(f_WeaponPoint());
}

void toms::cBattleSystem::f_StepTouchPlay(int l_iDtMs) {
    const int l_iIndex = m_oCs.m_oTouch.f_Index(), l_iHits = m_oCs.m_oTouch.f_Result().m_iHits;
    if (m_oCs.m_oTouch.f_GrowMode()) m_oCs.m_oTouch.f_SetBowOrigin(f_WeaponPoint());   // the long bow's line starts at his bow hand
    m_oCs.m_oTouch.f_Update(l_iDtMs);
    {   // the long bow's line has reached the target's distance: a click, steer now (26 §4)
        const bool l_bStopped = m_oCs.m_oTouch.f_GrowMode() && m_oCs.m_oTouch.f_Aiming() && m_oCs.m_oTouch.f_AimStopped();
        if (l_bStopped && !m_oBView.m_bBowStopHeard) m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick, 1.4f, 0.6f);
        m_oBView.m_bBowStopHeard = l_bStopped;
    }
    f_BowGather(l_iDtMs);
    f_TouchPlayed(l_iIndex, l_iHits);
}

// The staff's hints (docs/gameplay/20 §2): each one counted is bigger and higher than the one before; all go at once with a
// pop; then they come back one by one, each with a soft note.
void toms::cBattleSystem::f_WandCues() {
    const toms::cTouchPlay& l_oP = m_oCs.m_oTouch;
    if (l_oP.f_Type() != toms::ePlayType::eSEQUENCE_CLICK || !l_oP.f_Running() || m_oCs.m_oSkill.m_bOn) { m_oBView.m_oWandSeen = sWandSeen{}; return; }
    if (l_oP.f_ClockMs() < m_oBView.m_oWandSeen.m_iClockMs) m_oBView.m_oWandSeen = sWandSeen{};   // a new play
    m_oBView.m_oWandSeen.m_iClockMs = l_oP.f_ClockMs();
    const auto& l_vC = l_oP.f_Circles();
    const int l_iN = (int)l_vC.size();
    const nlohmann::json l_jW = f_FeelFx().value(toms::field::g_pszWand, nlohmann::json::object());
    const float l_fStep = l_jW.value(toms::field::g_pszPitchStep, 2.0f);   // semitones up per hint
    const int l_iTiers = std::max(1, l_jW.value(toms::field::g_pszTiers, 4));
    auto l_fnPitch = [l_fStep](int l_iK) { return std::pow(2.0f, (float)l_iK * l_fStep / 12.0f); };
    const int l_iPhase = (int)l_oP.f_CirclePhase();
    if (l_oP.f_CirclePhase() == toms::cTouchPlay::eCirclePhase::Count) {
        const int l_iLit = l_oP.f_CirclesLit();
        for (int l_iK = m_oBView.m_oWandSeen.m_iLit; l_iK < l_iLit && l_iK < l_iN; l_iK++) {
            const int l_iTier = 1 + (l_iN > 1 ? l_iK * (l_iTiers - 1) / (l_iN - 1) : 0);
            f_PlayBattleFxAt("wand_hint_" + std::to_string(l_iTier), l_vC[(size_t)l_iK].m_fX, l_vC[(size_t)l_iK].m_fY, true, 0, 1.0f + 0.08f * (float)l_iK);
            m_oAudio.f_Play(l_jW.value(toms::field::g_pszHintSound, std::string(toms::key::g_pszSfxWandHint)), l_fnPitch(l_iK), 0.8f);
        }
        m_oBView.m_oWandSeen.m_iLit = std::max(m_oBView.m_oWandSeen.m_iLit, l_iLit);
    } else if (m_oBView.m_oWandSeen.m_iPhase == (int)toms::cTouchPlay::eCirclePhase::Count) {   // the count is over: all go at once
        for (const toms::cTouchPlay::sCircle& l_oC : l_vC) f_PlayBattleFxAt("wand_vanish", l_oC.m_fX, l_oC.m_fY, true);
        m_oAudio.f_Play(l_jW.value(toms::field::g_pszVanishSound, std::string(toms::key::g_pszSfxWandVanish)));
    }
    if (l_oP.f_CirclePhase() == toms::cTouchPlay::eCirclePhase::Tap) {
        const int l_iShown = l_oP.f_CirclesShown();
        for (int l_iK = m_oBView.m_oWandSeen.m_iShown; l_iK < l_iShown && l_iK < l_iN; l_iK++) {
            f_PlayBattleFxAt("wand_return", l_vC[(size_t)l_iK].m_fX, l_vC[(size_t)l_iK].m_fY, true);
            m_oAudio.f_Play(l_jW.value(toms::field::g_pszHintSound, std::string(toms::key::g_pszSfxWandHint)), l_fnPitch(l_iK) * 2.0f, 0.35f);
        }
        m_oBView.m_oWandSeen.m_iShown = std::max(m_oBView.m_oWandSeen.m_iShown, l_iShown);
    }
    m_oBView.m_oWandSeen.m_iPhase = l_iPhase;
}

// The bow's pull (docs/gameplay/20 §4): particles drawn into the arrow, more and faster as the charge grows, with a rising hum.
void toms::cBattleSystem::f_BowGather(int l_iDtMs) {
    const toms::cTouchPlay& l_oP = m_oCs.m_oTouch;
    if (l_oP.f_Type() != toms::ePlayType::ePULL_RELEASE || !l_oP.f_Aiming() || m_oCs.m_oSkill.m_bOn) { m_oBView.m_iBowGatherMs = 0; m_oBView.m_iBowGatherBeats = 0; return; }
    const nlohmann::json l_jB = f_FeelFx().value(toms::field::g_pszBow, nlohmann::json::object());
    const int l_iEvery = std::max(30, l_jB.value(toms::field::g_pszGatherEveryMs, 90));
    m_oBView.m_iBowGatherMs += l_iDtMs;
    while (m_oBView.m_iBowGatherMs >= l_iEvery) {
        m_oBView.m_iBowGatherMs -= l_iEvery;
        const float l_fCh = l_oP.f_Charge();
        const int l_iTier = l_fCh < 0.34f ? 1 : l_fCh < 0.67f ? 2 : 3;
        const glm::vec2 l_v2W = f_WeaponPoint();
        f_PlayBattleFxAt("bow_gather_" + std::to_string(l_iTier), l_v2W.x, l_v2W.y, false, 0, 0.8f + 0.6f * l_fCh);
        if (m_oBView.m_iBowGatherBeats++ % 3 == 0) m_oAudio.f_Play(l_jB.value(toms::field::g_pszChargeSound, std::string(toms::key::g_pszSfxBowCharge)), 0.8f + 0.9f * l_fCh, 0.5f);
    }
}

// A hit's particles (docs/gameplay/20 §3): a spray on the monster, a bigger one the longer the combo; the staff's more. The
// sword leaves its slash: streaks along the cut, growing and shrinking, one after another (afterimages).
// Its swing is heard now; its spray and its cut show as it touches (l_oB)
void toms::cBattleSystem::f_HitSpray(const toms::cTouchPlay::sHit& l_oH, toms::sHeroBlow& l_oB) {
    const nlohmann::json l_jF = f_FeelFx();
    const int l_iCombo = std::max(1, m_oCs.m_iComboCount);
    const std::string& l_strSlash = m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).m_strSlash;
    if (m_oCs.m_oCombo.f_Running() || m_oCs.m_oCombo.f_Done()) {   // the bar's cut (f_TrackCut)
        l_oB.m_strSlash = l_strSlash;
        l_oB.m_fSlashScale = 1.0f + 0.05f * (float)std::min(l_iCombo, 8);
        l_oB.m_fSlashDeg = l_oH.m_fAngle;
        m_oAudio.f_Play(l_jF.value(toms::field::g_pszSwordSound, std::string(toms::key::g_pszSfxSwordSlash)), 1.1f + 0.05f * (float)std::min(l_iCombo, 8));
        return;
    }
    if (m_oCs.m_oTouch.f_Type() == toms::ePlayType::eHINT_BAR) {   // the daggers: quick and light, higher with each cut
        l_oB.m_strSlash = l_strSlash;
        l_oB.m_fSlashScale = 0.9f + 0.09f * (float)std::min(l_iCombo, 8);
        l_oB.m_fSlashDeg = l_oH.m_fAngle;
        m_oAudio.f_Play(l_jF.value(toms::field::g_pszSwordSound, std::string(toms::key::g_pszSfxSwordSlash)), 1.15f + 0.07f * (float)std::min(l_iCombo, 8));
        return;
    }
    const bool l_bStaff = m_oCs.m_oTouch.f_Type() == toms::ePlayType::eSEQUENCE_CLICK;
    const int l_iTiers = std::max(1, l_jF.value(toms::field::g_pszSprayTiers, 5));
    const int l_iTier = std::clamp(1 + (l_iCombo - 1) / std::max(1, l_jF.value(toms::field::g_pszSprayComboStep, 2)) + (l_bStaff ? 1 : 0), 1, l_iTiers);
    l_oB.m_strSpray = "combo_spray_" + std::to_string(l_iTier);
    l_oB.m_fSprayScale = 1.0f + 0.04f * (float)std::min(l_iCombo, 12);
    if (toms::f_IsSwipePlay(m_oCs.m_oTouch.f_Type())) {
        l_oB.m_strSlash = toms::weapon_fx::g_pszSwordSlash;
        l_oB.m_fSlashScale = 1.0f + 0.03f * (float)std::min(l_iCombo, 10);
        l_oB.m_fSlashDeg = l_oH.m_fAngle;
        m_oAudio.f_Play(l_jF.value(toms::field::g_pszSwordSound, std::string(toms::key::g_pszSfxSwordSlash)), 0.95f + 0.04f * (float)std::min(l_iCombo, 8));
    }
    if (l_bStaff) m_oAudio.f_Play(l_jF.value(toms::field::g_pszWand, nlohmann::json::object()).value(toms::field::g_pszCastSound, std::string(toms::key::g_pszSfxWandCast)),
                                std::pow(2.0f, (float)l_oH.m_iOrder * 2.0f / 12.0f), 0.8f);
}

void toms::cBattleSystem::f_TouchPlayed(int l_iIndexBefore, int l_iHitsBefore) {
    const toms::ePlayType l_eType = m_oCs.m_oTouch.f_Type();
    const bool l_bSkillPlay = m_oCs.m_oSkill.m_bOn && m_oCs.m_oSkill.m_ePhase == sCombatState::sSkillRun::ePhase::Play;
    f_WandCues();
    for (const toms::cTouchPlay::sHit& l_oH : m_oCs.m_oTouch.f_TakeHits()) {
        if (l_bSkillPlay) {   // a move's step: its burst, "2/5", the next part of its name (the skill's "step" show)
            if (!l_oH.m_bOk) { m_oAudio.f_Play(toms::key::g_pszSfxDeny); continue; }
            m_oCs.m_oSkill.m_iSteps++;
            for (const toms::sShowBeat& l_oB : m_oCs.m_oSkill.m_pDef->m_vStep) f_SkillBeat(l_oB, {l_oH.m_fX, l_oH.m_fY});
            m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
            if (m_oCs.m_oSkill.m_iOwner < 0) {   // the player's move: an attack clip per answer, growing with the combo (17 I1, §19)
                m_oCs.m_iComboCount++;
                if (l_eType != toms::ePlayType::eSPIN_CIRCLE) f_PlayAnswerClip();   // (a spin gathers its power: the shots come in the finish)
                f_ComboWord();
            }
            if (toms::f_IsFreePlay(l_eType) && f_FreeHit(l_oH)) return;   // the last monster fell: the move is over
        } else if (toms::f_HitsAtOnce(l_eType)) {
            f_PlayHit(l_oH);   // each cut, each spell hits at once (16 §3.1, §3.3)
        } else if (l_eType == toms::ePlayType::ePULL_RELEASE && l_oH.m_bOk) {   // the arrow bursts where it hits (20 §4)
            m_oBView.m_fArrowBurst = 0.8f + 0.8f * m_oCs.m_oTouch.f_ShotCharge();   // (f_ResolveCombo: with the rest of the hit)
        }
    }
    if (!l_bSkillPlay && !toms::f_HitsAtOnce(l_eType) && m_oCs.m_oTouch.f_Index() > l_iIndexBefore)
        m_oAudio.f_Play(m_oCs.m_oTouch.f_Result().m_iHits > l_iHitsBefore ? toms::key::g_pszSfxConfirmClick : toms::key::g_pszSfxDeny);
    if (l_eType == toms::ePlayType::ePULL_RELEASE && m_oCs.m_oTouch.f_Index() > l_iIndexBefore && !m_oSettings.m_bBowTutorialDone) {
        m_oSettings.m_bBowTutorialDone = true;   // the first shot: the tutorial has done its job
        toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
        toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
    }
    if (m_oCs.m_oSkill.m_bOn) return;   // a move's play ends in updateSkill
    if (!m_oCs.m_bTouchPaid) return;
    const bool l_bTargetFell = m_oCs.m_iTarget < (int)m_oCs.m_vFoes.size() && m_oCs.m_vFoes[(size_t)m_oCs.m_iTarget].f_Down();
    if (!m_oCs.m_oTouch.f_Done() && !l_bTargetFell) return;
    m_oCs.m_bTouchPaid = false;   // resolved once (the done play stays, its marks fading, until the next is armed)
    m_oCs.m_oTouch.f_Stop();
    toms::sComboResult l_oR = m_oCs.m_oTouch.f_Result();
    l_oR.m_fCharge = l_eType == toms::ePlayType::ePULL_RELEASE ? m_oCs.m_oTouch.f_ShotCharge() : m_oCs.m_fTouchCharge;   // the bow: its pull's charge
    if (l_eType == toms::ePlayType::ePULL_RELEASE) l_oR.m_fShotMul = m_oCs.m_oTouch.f_ShotMul();   // the long bow: how close to the middle
    if (toms::f_IsSwipePlay(l_eType)) {   // the commands cut: their kinds' worth on average (the memory blade's circles and squares)
        const toms::sWeaponPlay& l_oWp = m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey());
        const auto& l_vMarks = m_oCs.m_oTouch.f_Marks();
        float l_fSum = 0.0f;
        int l_iCut = 0;
        for (int l_iK = 0; l_iK < (int)l_vMarks.size() && l_iK < m_oCs.m_oTouch.f_Points(); l_iK++)
            if (l_vMarks[(size_t)l_iK].m_bOk) { l_fSum += l_oWp.f_CueDamage(m_oCs.m_oTouch.f_CueKind(l_iK)); l_iCut++; }
        if (l_iCut > 0) l_oR.m_fCueMul = l_fSum / (float)l_iCut;
    }
    f_ResolveCombo(&l_oR);
}

int toms::cBattleSystem::f_NormalHitDamage(int l_iFoe) const {
    const sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)std::clamp(l_iFoe, 0, (int)m_oCs.m_vFoes.size() - 1)];
    // the expected base, no rolls (damage_formula.h): the unit the plays' many small hits share
    const int l_iBaseHit = m_oDamage.f_ExpectedBase(m_oProgress.f_EffectiveAtk(), (int)std::lround(l_oF.m_oEnemy.m_iDef * l_oF.m_fDefMul));
    return m_oDamage.f_WeaponHit(toms::f_ComputeAttackDamage(l_iBaseHit, 100.0f, toms::f_EffectiveMaxMult(m_oGear.f_Equipped(), m_oData.m_mapEquipmentDefs)));   // x weaponScale
}

// An answer's attack clip, started again each time, so every cut and every spell shows (17 I1); the play's end keeps its big clip.
void toms::cBattleSystem::f_PlayAnswerClip() {
    if (!f_BattleRigReady()) return;
    const toms::sComboTier* l_pTier = f_ComboTier();
    const bool l_bHas = l_pTier && m_oBView.m_upHero && !l_pTier->m_strClip.empty() && m_oBView.m_upHero->f_Has(l_pTier->m_strClip);
    m_oBView.m_iBlowMostMs = f_BlowRules().value(toms::field::g_pszAnswerMs, 100);
    f_SetBattleRigState(toms::state::g_pszAttack, true, l_bHas ? l_pTier->m_strClip : std::string());
}

const toms::sComboTier* toms::cBattleSystem::f_ComboTier() const { return m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).f_ComboTierAt(m_oCs.m_iComboCount); }

void toms::cBattleSystem::f_ComboWord() {
    if (m_oCs.m_iComboCount >= 2) f_PopWord(f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordCombo), toms::field::g_pszN, std::to_string(m_oCs.m_iComboCount)), -1, toms::pop_style::g_pszChain);
}

// One swipe or tap of a free mode (17 §5): a hit at once, of the move's hitDamage times a normal attack. True: the fight is won.
bool toms::cBattleSystem::f_FreeHit(const toms::cTouchPlay::sHit& l_oH) {
    const int l_iT = m_oCs.m_iTarget;
    if (l_iT < 0 || l_iT >= (int)m_oCs.m_vFoes.size() || m_oCs.m_vFoes[(size_t)l_iT].f_Down() || !m_oCs.m_oSkill.m_pDef) return false;
    const int l_iDmg = f_MetalCap(l_iT, f_MemoryHit(l_iT, std::max(1, (int)std::lround((float)f_NormalHitDamage(l_iT) * m_oCs.m_oSkill.m_pDef->m_oPlay.m_fHitDamage * m_oCs.m_vFoes[(size_t)l_iT].m_fStaggerDamage))), false);
    f_BattleEvent(toms::battle_event::g_pszHit, -1, l_iT, l_iDmg, "free");
    const toms::sComboTier* l_pTier = f_ComboTier();
    toms::sHeroBlow l_oB;
    l_oB.m_iFoe = l_iT;
    l_oB.m_iDamage = l_iDmg;
    l_oB.m_strStyle = toms::pop_style::g_pszHit;
    if (l_pTier && !l_pTier->m_strFx.empty()) l_oB.m_strFx = l_pTier->m_strFx;
    else if (const toms::sWeaponFx* l_pFx = f_BattleWeaponFx(true)) l_oB.m_strFx = l_pFx->m_strHit;
    l_oB.m_strFeel = l_pTier && !l_pTier->m_strFeel.empty() ? l_pTier->m_strFeel : std::string(toms::moment::g_pszHit);
    f_StartBlow(l_oB, f_ContactMs());   // (its clip was started with the answer)
    f_DamageFoe(l_iT, l_iDmg);
    if (!m_oCs.m_bActive) return true;
    if (!m_oCs.m_vFoes[(size_t)l_iT].f_Down()) return false;
    const std::string l_strWin = f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCritWin), toms::field::g_pszDmg, std::to_string(l_iDmg));
    if (!toms::f_AllDown(m_oCs.f_FoeHp())) {   // another stands: the target moves on and the move goes on
        f_AfterPlayerHit(std::string(), l_strWin);
        return false;
    }
    m_oCs.m_oSkill.m_fShare = 1.0f;
    f_EndSkill();
    f_AfterPlayerHit(std::string(), l_strWin);
    return true;
}

void toms::cBattleSystem::f_PlayHit(const toms::cTouchPlay::sHit& l_oH) {
    if (!l_oH.m_bOk) { m_oCs.m_iComboCount = 0; m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }   // a miss ends the combo
    const int l_iT = m_oCs.m_iTarget;
    if (l_iT < 0 || l_iT >= (int)m_oCs.m_vFoes.size() || m_oCs.m_vFoes[(size_t)l_iT].f_Down()) return;
    // half a normal hit (the weapon's "answerShare") shared over the answers; the play's end deals the rest of the attack (resolveCombo). The staff's
    // share grows along the chain (docs/gameplay/20 §3): the k-th spell's is k^ramp of the whole, so the first are weak and
    // the last strong, and the play's total stays the same.
    const sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iT];
    const bool l_bTrack = m_oCs.m_oCombo.f_Running() || m_oCs.m_oCombo.f_Done();   // a point of the bar (f_TrackCut)
    const toms::ePlayType l_eType = l_bTrack ? toms::ePlayType::eTRACK : m_oCs.m_oTouch.f_Type();
    const int l_iPoints = std::max(1, l_bTrack ? (int)m_oCs.m_oCombo.f_PointsHit().size() : m_oCs.m_oTouch.f_Points());
    float l_fShare = 1.0f / (float)l_iPoints;
    if (l_eType == toms::ePlayType::eSEQUENCE_CLICK) {
        const float l_fRamp = std::max(0.0f, f_FeelFx().value(toms::field::g_pszWand, nlohmann::json::object()).value(toms::field::g_pszDamageRamp, 1.6f));
        float l_fSum = 0.0f;
        for (int l_iK = 1; l_iK <= l_iPoints; l_iK++) l_fSum += std::pow((float)l_iK, l_fRamp);
        l_fShare = std::pow((float)std::clamp(l_oH.m_iOrder + 1, 1, l_iPoints), l_fRamp) / std::max(l_fSum, 1e-6f);
    }
    const toms::sWeaponPlay& l_oWp = m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey());
    if (l_oWp.m_fComboDamage > 0.0f && !l_bTrack) {   // the daggers: each cut in a row harder than the one before
        const float l_fN = (float)l_iPoints, l_fSum = l_fN + l_oWp.m_fComboDamage * l_fN * (l_fN - 1.0f) * 0.5f;
        l_fShare = (1.0f + l_oWp.m_fComboDamage * (float)std::clamp(l_oH.m_iOrder, 0, l_iPoints - 1)) / l_fSum;
    }
    float l_fWhole = l_oWp.m_fAnswerShare;
    if (l_eType == toms::ePlayType::eHINT_BAR) {   // a miss deals no more than its cuts: the charge and a monster's guard count in each
        l_fWhole *= 1.0f + l_oWp.m_fChargeDamage * m_oCs.m_fTouchCharge;
        const toms::sMoveDef& l_oFm = m_oTuning.m_oMoves.f_Get(l_oF.m_strMove);
        if (l_oFm.m_eKind == toms::eMoveKind::Guard && l_oF.m_iStaggerMs <= 0 && m_oCs.m_fTouchCharge < 0.99f) l_fWhole *= l_oFm.m_fReduce;
    }
    float l_fCueX = 1.0f;   // a harder command hits harder (weapon_play.json cueDamage)
    if (toms::f_IsSwipePlay(l_eType) && l_oH.m_iOrder >= 0 && l_oH.m_iOrder < m_oCs.m_oTouch.f_Points())
        l_fCueX = m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).f_CueDamage(m_oCs.m_oTouch.f_CueKind(l_oH.m_iOrder));
    int l_iDmg = (int)std::lround((float)f_NormalHitDamage(l_iT) * l_fWhole * l_fShare * l_fCueX * (l_oH.m_bPerfect ? 1.3f : 1.0f) * l_oF.m_fStaggerDamage);
    l_iDmg = f_MetalCap(l_iT, f_MemoryHit(l_iT, std::max(1, l_iDmg)), false);   // a metal body: 0 or 1
    m_oCs.m_iPlayDealt += l_iDmg;
    f_BattleEvent(toms::battle_event::g_pszHit, -1, l_iT, l_iDmg, "answer");
    toms::sHeroBlow l_oB;   // what shows as it touches (docs/gameplay/42 §6.1)
    l_oB.m_iFoe = l_iT;
    l_oB.m_iDamage = l_iDmg;
    l_oB.m_strStyle = l_oH.m_bPerfect ? toms::pop_style::g_pszGreat : toms::pop_style::g_pszHit;
    if (const toms::sWeaponFx* l_pFx = f_BattleWeaponFx()) {
        if (l_eType == toms::ePlayType::eSEQUENCE_CLICK) f_PlayBattleFxAt(l_pFx->m_strRelease, l_oH.m_fX, l_oH.m_fY, true);   // the spell leaves the circle
        const toms::sComboTier* l_pHitTier = m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).f_ComboTierAt(m_oCs.m_iComboCount + 1);
        l_oB.m_strFx = l_pHitTier && !l_pHitTier->m_strFx.empty() ? l_pHitTier->m_strFx : l_pFx->m_strHit;
    }
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    f_AttackCry();   // with the first cut or spell that lands
    m_oCs.m_iComboCount++;
    {   // the feel grows with the combo too; a perfect answer is at least "great"
        const toms::sComboTier* l_pTier = f_ComboTier();
        const std::string l_strFeel = l_pTier && !l_pTier->m_strFeel.empty() ? l_pTier->m_strFeel : std::string(toms::moment::g_pszHit);
        l_oB.m_strFeel = l_oH.m_bPerfect && l_strFeel == toms::moment::g_pszHit ? std::string(toms::moment::g_pszGreat) : l_strFeel;
    }
    f_PlayAnswerClip();
    f_HitSpray(l_oH, l_oB);
    if (l_eType != toms::ePlayType::eHINT_BAR || m_oCs.m_oTouch.f_Done()) f_ComboWord();   // (the bar shows the count itself)
    f_StartBlow(l_oB, f_ContactMs());
    f_DamageFoe(l_iT, l_iDmg);
}

// The track with "tapHits" (docs/gameplay/47): a point matched cuts at once, as a swipe does; the bar's end deals the rest.
// True: the monster fell to it and the attack is over.
bool toms::cBattleSystem::f_TrackCut() {
    if (!m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).m_bTapHits || m_oCs.m_bUltimate) return false;
    toms::cTouchPlay::sHit l_oH;
    l_oH.m_bOk = true;
    l_oH.m_iOrder = m_oCs.m_oCombo.f_Hits() - 1;
    l_oH.m_fAngle = (l_oH.m_iOrder % 2 == 0 ? -38.0f : 34.0f) + 9.0f * (float)l_oH.m_iOrder;   // down, up, down ...
    f_PlayHit(l_oH);
    if (!m_oCs.m_bActive) return true;
    if (!m_oCs.m_vFoes[(size_t)m_oCs.m_iTarget].f_Down() || m_oCs.m_oCombo.f_Done()) return false;
    toms::sComboResult l_oR;   // fallen before the last point: what was matched is the attack
    l_oR.m_iHits = m_oCs.m_oCombo.f_Hits();
    l_oR.m_iPoints = (int)m_oCs.m_oCombo.f_PointsHit().size();
    l_oR.m_fCharge = m_oCs.m_oCombo.f_Result().m_fCharge;
    f_ResolveCombo(&l_oR);
    return true;
}

void toms::cBattleSystem::f_StopOwnAttack() {
    if (!f_AttackRunning()) return;
    m_oCs.m_oCombo = toms::cComboPlay{};
    m_oCs.m_oTouch.f_Stop();
    m_oCs.m_bTouchPaid = false;
    m_oCs.m_iPlayDealt = 0;
    m_oCs.m_iChargeMs = 0;
    if (m_oCs.m_ePace == toms::ePace::Cooldown) { m_oCs.m_oAtkBar.m_bCooling = true; m_oCs.m_oAtkBar.m_iCooldownMs = m_oProgress.f_BarCooldownMs(); }
    f_BattleEvent(toms::battle_event::g_pszInterrupt, -1, -1, 0, toms::battle_event::g_pszGuard);
}

int toms::cBattleSystem::f_MoveWarnMs(const toms::sMoveDef& l_oM) const { return l_oM.m_iWarnMs >= 0 ? l_oM.m_iWarnMs : m_oTuning.m_oGuard.m_iWarnMs; }

bool toms::cBattleSystem::f_FoeWarning(int l_iFoe) const {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return false;
    const sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iFoe];
    if (!m_oCs.m_bActive || l_oF.f_Down() || l_oF.m_iStaggerMs > 0) return false;
    if (l_oF.m_iVolleyHit == 0 && (f_FoesHeld() || l_oF.m_bStruck)) return false;   // held: it does not strike yet (docs/gameplay/41)
    const toms::sMoveDef& l_oM = m_oTuning.m_oMoves.f_Get(l_oF.m_strMove);
    if (l_oM.m_eKind == toms::eMoveKind::Guard) return false;
    const int l_iWarn = f_MoveWarnMs(l_oM);
    if (l_oF.m_iVolleyHit > 0) return l_oF.m_iVolleyMs <= l_iWarn;
    return l_oF.m_iMoveMs - l_oF.m_iClockMs <= l_iWarn;
}
