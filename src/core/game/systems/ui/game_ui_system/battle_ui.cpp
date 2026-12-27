// battle_ui.cpp -- see battle_ui.h: the fighters, the numbers over them, the attack's panel, a banner that introduces.
#include "battle_ui.h"

#include "arena_state.h"
#include "battle_rules.h"
#include "battle_state.h"
#include "battle_system.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "equipment_actives.h"
#include "equipment_system.h"
#include "field_keys.h"
#include "game_art.h"
#include "game_content.h"
#include "game_helpers.h"
#include "game_names.h"
#include "hero_progress.h"
#include "item_book.h"
#include "localization.h"
#include "owned_gear.h"
#include "play_type.h"
#include "power_bar.h"
#include "render_iface.h"
#include "text_keys.h"
#include "touch_play_ui.h"
#include "ui_names.h"
#include "ui_parts.h"
#include "ui_state.h"
#include "weapon_levels.h"
#include "weapon_play.h"

#include <json.hpp>
#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

using namespace toms::game_detail;

namespace {

toms::sUiPowerBar f_PowerBar(const toms::sPowerBarParams& l_oP, const sCombatState::sAutoBar& l_oBar,
                          const std::string& l_strPrompt, const std::string& l_strLabel) {
    toms::sUiPowerBar l_oOut;
    l_oOut.m_strPrompt = l_strPrompt;
    l_oOut.m_strButtonLabel = l_strLabel;
    l_oOut.m_bCooling = l_oBar.m_bCooling;
    const float l_fSpan = 2.0f * l_oP.m_fRedOuter;
    if (l_fSpan <= 0.0f) return l_oOut;
    l_oOut.m_fRedL = l_oOut.m_fRedR = toms::f_Pct(l_oP.m_fRedOuter - l_oP.m_fBlueOuter, l_fSpan);
    l_oOut.m_fBlueL = l_oOut.m_fBlueR = toms::f_Pct(l_oP.m_fBlueOuter - l_oP.m_fGreenHalf, l_fSpan);
    l_oOut.m_fGreen = toms::f_Pct(2.0f * l_oP.m_fGreenHalf, l_fSpan);
    l_oOut.m_fMarker = toms::f_Pct(l_oBar.m_fPos, l_fSpan);
    return l_oOut;
}

// The first l_iCount letters of a name being typed in (UTF-8: a letter is one to four bytes).
std::string f_FirstLetters(const std::string& l_strText, int l_iCount) {
    size_t l_nAt = 0;
    for (int l_iK = 0; l_iK < l_iCount && l_nAt < l_strText.size(); l_iK++) {
        const unsigned char l_u8C = (unsigned char)l_strText[l_nAt];
        l_nAt += l_u8C < 0x80 ? 1 : l_u8C < 0xE0 ? 2 : l_u8C < 0xF0 ? 3 : 4;
    }
    return l_strText.substr(0, std::min(l_nAt, l_strText.size()));
}

}  // namespace

void toms::cBattleUi::f_Build(toms::sUiBattle& l_oB) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oB.m_bVisible = true;
    l_oB.m_bActive = m_oCs.m_bActive;
    // "Slime", or "Slime +2" with a party (each name is under its monster)
    l_oB.m_strTitle = l_oL.f_Tr(toms::BATTLE_TEXT::g_pszTitle) + " " + (m_oCs.m_vFoes.empty() ? std::string() : m_oCs.m_vFoes[0].m_oEnemy.m_strName) +
              (m_oCs.m_vFoes.size() > 1 ? " +" + std::to_string(m_oCs.m_vFoes.size() - 1) : std::string());
    l_oB.m_strPlayerSprite = m_oArt.f_UiSprite(m_oArt.f_PlayerSprite());
    // drawBattleRig draws the player instead of battle.rml's pixel picture. The picture is only a fallback for a weapon
    // whose clips could not load: while they are still to load (a battle's first frame) nothing shows, never the
    // old picture for a moment (it flashed before the animated hero and the 3D stage, the owner 2026-11-11).
    const bool l_bRigTried = m_oBView.m_strBattleRigWeapon == m_oGear.f_Equipped().m_strWeaponId;
    l_oB.m_bPlayerAnim = !(l_bRigTried && !m_oBattleSys.f_BattleRigReady());
    m_oBattleSys.f_FillGauntletUi(l_oB);   // a boss's sequence: the ladder (battle.rml #gauntlet)
    f_Foes(l_oB);
    l_oB.m_strEnemySprite = l_oB.m_vFoes.empty() ? std::string() : l_oB.m_vFoes[0].m_strSprite;
    l_oB.m_bEnemyAnim = !l_oB.m_vFoes.empty() && l_oB.m_vFoes[0].m_bAnim;
    l_oB.m_fPlayerHpPct = f_Pct((float)m_oCs.m_iPlayerHP, (float)m_oProgress.f_EffectiveMaxHp());
    l_oB.m_fEnemyHpPct = l_oB.m_vFoes.empty() ? 0.0f : l_oB.m_vFoes[0].m_fHpPct;
    l_oB.m_strPlayerHpText = l_oL.f_Tr(toms::BATTLE_TEXT::g_pszYou) + " HP " + std::to_string(m_oCs.m_iPlayerHP);
    l_oB.m_strEnemyHpText = l_oB.m_vFoes.empty() ? std::string() : l_oB.m_vFoes[0].m_strHpText;
    l_oB.m_strLog = m_oCs.m_strLog;
    l_oB.m_strContinueHint = l_oL.f_Tr(toms::BATTLE_TEXT::g_pszContinueHint);
    f_Popups(l_oB);
    if (m_oCs.m_bActive) f_Fight(l_oB);
    f_Moments(l_oB);
    if (m_oCs.m_bWon && m_oCs.m_oResult.m_bValid) f_Result(l_oB);
}

void toms::cBattleUi::f_Foes(toms::sUiBattle& l_oB) const {
    const toms::cLocale& l_oL = m_oLocale;
    for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size(); l_nI++) {   // the monsters (battle.rml .foe)
        const sCombatState::sFoe& l_oF = m_oCs.m_vFoes[l_nI];
        toms::sUiFoe l_oUf;
        l_oUf.m_strSprite = m_oArt.f_UiSprite(m_oBattleSys.f_MonsterSprite((int)l_nI));
        // drawBattleRig draws it; the pixel picture only when its clips were tried (a state) and could not load
        const bool l_bFoeTried = l_nI < m_oBView.m_vFoeRigs.size() && !m_oBView.m_vFoeRigs[l_nI].m_strState.empty();
        l_oUf.m_bAnim = !(l_bFoeTried && !m_oBView.m_vFoeRigs[l_nI].m_upView);
        l_oUf.m_fHpPct = f_Pct((float)m_oBattleSys.f_FoeHpShown((int)l_nI), (float)l_oF.m_oEnemy.m_iHp);
        l_oUf.m_strName = l_oF.m_oEnemy.m_strName;
        l_oUf.m_bAway = m_oBattleSys.f_CloseupFoe() >= 0 && m_oBattleSys.f_CloseupFoe() != (int)l_nI;
        l_oUf.m_strHpLine = "HP " + std::to_string(m_oBattleSys.f_FoeHpShown((int)l_nI));
        l_oUf.m_strHpText = l_oUf.m_strName + " " + l_oUf.m_strHpLine;
        l_oUf.m_bTarget = m_oCs.m_bActive && m_oCs.m_vFoes.size() > 1 && (int)l_nI == m_oCs.m_iTarget && !l_oF.f_Down();
        l_oUf.m_bDown = m_oBattleSys.f_FoeHpShown((int)l_nI) <= 0;   // (as its last blow lands)
        {   // its head: where its name and HP go (kept on the screen, under the attack's band at the top)
            const glm::vec4 l_v4Box = m_oBattleSys.f_FighterBox((int)l_nI);
            const float l_fW = m_pRen ? (float)m_pRen->f_Width() : 1024.0f, l_fH = m_pRen ? (float)m_pRen->f_Height() : 768.0f;
            l_oUf.m_fPickX = l_v4Box.x; l_oUf.m_fPickY = l_v4Box.y; l_oUf.m_fPickW = l_v4Box.z; l_oUf.m_fPickH = l_v4Box.w;
            l_oUf.m_fHeadX = std::clamp(l_v4Box.x + l_v4Box.z * 0.5f, 90.0f, std::max(90.0f, l_fW - 90.0f));
            const float l_fMinY = 130.0f;   // its block (about 66 px high) stays under the title
            l_oUf.m_fHeadY = std::clamp(l_v4Box.y, l_fMinY, std::max(l_fMinY, l_fH - 120.0f));
        }
        if (m_oCs.m_bActive && !l_oF.f_Down()) {   // its intent (docs/gameplay/13 §6.1)
            const toms::sMoveDef& l_oM = m_oTuning.m_oMoves.f_Get(l_oF.m_strMove);
            if (l_oF.m_iStaggerMs > 0) {
                l_oUf.m_strIntentKind = l_oF.m_bBroken ? toms::state::g_pszBroken : toms::battle_event::g_pszStagger;
                l_oUf.m_strIntent = l_oL.f_Tr(l_oF.m_bBroken ? toms::BATTLE_TEXT::g_pszIntentBroken : toms::BATTLE_TEXT::g_pszIntentStagger);
                l_oUf.m_fIntentPct = 0.0f;
            } else {
                l_oUf.m_strIntentKind = toms::f_MoveKindName(l_oM.m_eKind);
                const int l_iLeft = std::max(0, l_oF.m_iMoveMs - std::max(0, l_oF.m_iClockMs));
                char l_pszSecs[16];
                std::snprintf(l_pszSecs, sizeof l_pszSecs, " %.1fs", l_iLeft / 1000.0);
                l_oUf.m_strIntent = (l_oL.f_Has(l_oM.m_strText) ? l_oL.f_Tr(l_oM.m_strText) : l_oM.m_strText) + l_pszSecs;
                l_oUf.m_fIntentPct = f_Pct((float)std::max(0, l_oF.m_iClockMs), (float)std::max(1, l_oF.m_iMoveMs));
            }
            if (const toms::sTutorialStep* l_pStep = m_oBattleSys.f_TutorialStepNow(); l_pStep && l_pStep->m_bHold) { l_oUf.m_strIntent.clear(); l_oUf.m_fIntentPct = 0.0f; }   // it waits: no clock to read
            l_oUf.m_fBreakPct = f_Pct(l_oF.m_fBreakGauge, (float)m_oBattleSys.f_FoeBreakPoints((int)l_nI));
            {   // its MP (the owner, 2026-11-25): shown when a move of its costs MP; bright when its dearest can come
                int l_iDearest = 0;
                for (const toms::sMoveChoice& l_oC : l_oF.m_oEnemy.m_vMoves) l_iDearest = std::max(l_iDearest, m_oBattleSys.f_FoeMoveMp((int)l_nI, l_oC.m_strId));
                l_oUf.m_bMpOn = l_iDearest > 0 && l_oF.m_oMp.m_iMax > 0;
                l_oUf.m_fMpPct = f_Pct(l_oF.m_fMp, (float)std::max(1, l_oF.m_oMp.m_iMax));
                l_oUf.m_bMpReady = l_oUf.m_bMpOn && l_oF.m_fMp + 0.001f >= (float)l_iDearest;
            }
            l_oUf.m_bWarn = m_oBattleSys.f_FoeWarning((int)l_nI) && !m_oCs.m_oSkill.m_bOn;   // the "!" before its hit (docs/gameplay/16 §4)
        }
        l_oB.m_vFoes.push_back(l_oUf);
    }
}

void toms::cBattleUi::f_Popups(toms::sUiBattle& l_oB) const {
    for (const auto& l_oP : m_oCs.m_vPopups) {   // over the fighter's box (battle.rcss #player / .foe .fbox: fighterBox)
        toms::sUiPopup l_oQ;
        l_oQ.m_strText = l_oP.m_strText;
        l_oQ.m_strStyle = l_oP.m_strStyle;
        const float l_fR = l_oP.m_oRise.f_Value();            // 0 -> 1 as it rises
        const glm::vec4 l_v4Box = m_oBattleSys.f_FighterBox(l_oP.m_iWho);
        l_oQ.m_fX = l_v4Box.x + l_v4Box.z * 0.5f - 150.0f;       // the 300 px box (a word is wider than a number), centred over it
        l_oQ.m_fY = l_v4Box.y + 26.0f - (float)l_oP.m_iLift - 70.0f * l_fR;
        l_oQ.m_fOpacity = l_fR < 0.6f ? 1.0f : std::max(0.0f, 1.0f - (l_fR - 0.6f) / 0.4f);
        l_oB.m_vPopups.push_back(l_oQ);
    }
}

void toms::cBattleUi::f_Fight(toms::sUiBattle& l_oB) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oB.m_strClockLabel = l_oL.f_Tr(toms::BATTLE_TEXT::g_pszEnemyClock);
    // the clock of the monster that attacks next (the nearest to its move); the stamina pace shows the stamina
    float l_fBest = 0.0f;
    for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes)
        if (!l_oF.f_Down()) l_fBest = std::max(l_fBest, f_Pct((float)std::max(0, l_oF.m_iClockMs), (float)std::max(1, l_oF.m_iMoveMs)));
    l_oB.m_fClockPct = l_fBest;
    l_oB.m_bStaminaPace = m_oCs.m_ePace == toms::ePace::Stamina;
    if (l_oB.m_bStaminaPace) {
        l_oB.m_strClockLabel = l_oL.f_Tr(toms::BATTLE_TEXT::g_pszStamina);
        l_oB.m_fClockPct = f_Pct(m_oCs.m_fStamina, (float)m_oTuning.m_oPaceSettings.m_iStaminaMax);
        l_oB.m_bAttackShort = !m_oBattleSys.f_AttackRunning() && m_oCs.m_fStamina < (float)m_oTuning.m_oPaceSettings.m_iAttackCost;
        l_oB.m_bGuardShort = m_oCs.m_fStamina < (float)m_oTuning.m_oPaceSettings.m_iGuardCost;
    }
    f_Combo(l_oB);
    l_oB.m_oDefense = f_PowerBar(toms::f_EffectiveDefenseBar(m_oGear.f_Equipped(), m_oData.m_mapEquipmentDefs), m_oCs.m_oDefBar, l_oL.f_Tr(toms::BATTLE_TEXT::g_pszDefensePrompt),
                         l_oL.f_Tr(m_oCs.m_oDefBar.m_bCooling ? toms::BATTLE_TEXT::g_pszBtnCharging : toms::BATTLE_TEXT::g_pszBtnHoldDefense));
    l_oB.m_bShieldArmed = m_oCs.m_bShieldBanked;
    l_oB.m_strShieldText = m_oCs.m_bShieldBanked
        ? f_TrParam(l_oL.f_Tr(toms::BATTLE_TEXT::g_pszShieldArmed), toms::field::g_pszPct, std::to_string((int)std::lround(m_oCs.m_fShieldPower)))
        : l_oL.f_Tr(toms::BATTLE_TEXT::g_pszShieldNone);
    l_oB.m_bCritArmed = m_oCs.m_bNextAttackGuaranteedCrit;
    l_oB.m_strCritHint = l_oL.f_Tr(toms::BATTLE_TEXT::g_pszActiveArmedHint);
    l_oB.m_bFocus = m_oCs.m_iHeroIntroMs > 0 || (m_oBattleSys.f_CellIntroOn() && m_oCs.m_iTravelMs <= 0 && !m_oCs.m_bCellsShown);
    f_Introduction(l_oB);
    f_Cells(l_oB);
    f_Buttons(l_oB);
    f_Attack(l_oB);
    if (const toms::sTutorialStep* l_pStep = m_oBattleSys.f_TutorialStepNow()) { // the new game's tutorial (docs/gameplay/19 B6)
        const bool l_bMenuWords = l_oB.m_bCmdShown && !l_pStep->m_strMenuText.empty();   // what to choose: it stays while the menu is open
        l_oB.m_strTutorial = m_oUi.f_TutorialText(*l_pStep);
        l_oB.m_strTutorialMark = l_pStep->m_strMark;
        l_oB.m_fTutorialScale = f_PopScale(m_oArena.m_iTutorialPopMs);
        // a step with hideMs: its box goes away that long after it popped up (the owner, 2026-11-13: the red cells'
        // hint "should auto disappear after 3 seconds"); its words stay set, so nothing else takes its place
        l_oB.m_bTutorialHidden = !l_bMenuWords && l_pStep->m_iHideMs > 0 && m_oArena.m_iTutorialPopMs >= l_pStep->m_iHideMs;
        if (!l_bMenuWords && l_pStep->m_strMark == toms::ui::g_pszCells && !m_oBattleSys.f_BattleCellsVisible()) l_oB.m_strTutorial.clear();   // it comes with the cells
    }
    if (m_oBattleSys.f_MomentOn()) {   // a monster attack's beat: its answer; the player's play waits, unseen (27 §2)
        l_oB.m_strTouchKind = toms::f_PlayTypeName(m_oBattleSys.f_BattlePlayType());   // (so the old combo bar stays hidden)
        m_oBattleSys.f_MomentUi(l_oB);
    }
    else if (m_oBattleSys.f_BattlePlayType() != toms::ePlayType::eTRACK || m_oCs.m_oSkill.m_bOn) m_oTouchUi.f_Draw(l_oB);
    if (m_oCs.m_iChain > 1) l_oB.m_strChainText = f_TrParam(l_oL.f_Tr(toms::BATTLE_TEXT::g_pszWordChain), toms::field::g_pszN, std::to_string(m_oCs.m_iChain));
}

void toms::cBattleUi::f_Combo(toms::sUiBattle& l_oB) const {
    const toms::cLocale& l_oL = m_oLocale;
    toms::sUiCombo& l_oC = l_oB.m_oCombo;
    const std::string l_strKey = m_oGear.f_WeaponKey();
    const int l_iLv = m_oWeaponLevels.f_Level(l_strKey);
    const toms::sWeaponPlay& l_oWp = m_oTuning.m_oWeaponPlay.f_Get(l_strKey);
    l_oC.m_bRunning = m_oCs.m_oCombo.f_Running();
    l_oC.m_bCooling = m_oCs.m_oAtkBar.m_bCooling;
    l_oC.m_bWaiting = m_oCs.m_oCombo.f_Waiting();
    l_oC.m_fChargePct = l_oC.m_bRunning ? 100.0f * m_oCs.m_oCombo.f_Result().m_fCharge : 100.0f * m_oProgress.f_ComboCharge();
    if (l_oC.m_bRunning) {
        l_oC.m_fChargePct = 0;   // spent on this combo
        l_oC.m_fMarker = 100.0f * m_oCs.m_oCombo.f_Marker();
        const int l_iNear = m_oCs.m_oCombo.f_NearPoint();
        for (size_t l_nI = 0; l_nI < m_oCs.m_oCombo.f_PointsAt().size(); l_nI++)
            l_oC.m_vPoints.push_back({100.0f * m_oCs.m_oCombo.f_PointsAt()[l_nI], (bool)m_oCs.m_oCombo.f_PointsHit()[l_nI], (int)l_nI == l_iNear});
    } else {   // the points this combo will have, before it starts
        const int l_iN = toms::f_WeaponLevelEntry(l_oWp, l_iLv).m_iPoints;
        for (int l_iI = 0; l_iI < l_iN; l_iI++) l_oC.m_vPoints.push_back({100.0f * float(l_iI + 1) / float(l_iN + 1), false});
    }
    const std::string l_strName = m_oData.m_mapEquipmentDefs.count(l_strKey) ? m_oItems.f_Name(l_strKey, m_oLocale) : l_oL.f_Tr(toms::BATTLE_TEXT::g_pszUnarmed);
    const int l_iNext = toms::f_ExpToNextLevel(l_oWp, l_iLv);
    int l_iDone = 0;
    if (auto l_itU = m_oWeaponLevels.f_Exp().find(l_strKey); l_itU != m_oWeaponLevels.f_Exp().end()) {
        l_iDone = l_itU->second - toms::f_WeaponExpForLevel(l_oWp, l_iLv);
    }
    l_oC.m_strLevelText = f_TrParam(f_TrParam(l_oL.f_Tr(toms::BATTLE_TEXT::g_pszWeaponLevel), toms::field::g_pszName, l_strName), toms::field::g_pszLv, std::to_string(l_iLv)) +
                   (l_iNext > 0 ? "  " + std::to_string(std::max(0, l_iDone)) + "/" + std::to_string(l_iNext) : std::string());
    l_oC.m_strPrompt = l_oL.f_Tr(l_oC.m_bRunning ? toms::BATTLE_TEXT::g_pszComboPromptRun : toms::BATTLE_TEXT::g_pszComboPrompt);
    l_oC.m_strButtonLabel = l_oL.f_Tr(l_oC.m_bCooling ? toms::BATTLE_TEXT::g_pszBtnCharging : l_oC.m_bRunning ? toms::BATTLE_TEXT::g_pszComboTap : toms::BATTLE_TEXT::g_pszComboStart);
}

void toms::cBattleUi::f_Introduction(toms::sUiBattle& l_oB) const {
    const toms::cLocale& l_oL = m_oLocale;
    if (m_oCs.m_iBossIntroMs > 0 && !m_oCs.m_vFoes.empty()) {   // a boss's introduction: the banner slides in, the name types in
        const nlohmann::json l_jC = m_oBattleSys.f_FeelFx().value(toms::field::g_pszBossIntro, nlohmann::json::object());
        const int l_iT = m_oCs.m_iBossIntroMsMax - m_oCs.m_iBossIntroMs;
        l_oB.m_bBossIntro = true;
        const std::string l_strTitle = m_oBattleSys.f_FoeWord(0, toms::field::g_pszTitle);   // its title ("the war machine at the gate"), else "BOSS!"
        l_oB.m_strBossIntroLabel = l_oL.f_Tr(l_strTitle.empty() ? toms::BATTLE_TEXT::g_pszBossLabel : l_strTitle);
        const float l_fIn = std::min(1.0f, (float)l_iT / 280.0f);
        l_oB.m_fBossIntroX = -1100.0f * (1.0f - l_fIn) * (1.0f - l_fIn);
        const std::string& l_strName = m_oCs.m_vFoes[0].m_oEnemy.m_strName;
        const int l_iChars = std::max(0, (l_iT - l_jC.value(toms::field::g_pszNameAtMs, 600)) / std::max(1, l_jC.value(toms::field::g_pszTypeMsPerChar, 110)) + 1);
        l_oB.m_strBossIntroName = l_iT < l_jC.value(toms::field::g_pszNameAtMs, 600) ? std::string() : f_FirstLetters(l_strName, l_iChars);
    } else if (m_oCs.m_iHeroIntroMs > 0) {   // a special attack's introduction (22 §4.2): the hero's from the right, a monster's from the left
        const nlohmann::json l_jC = m_oBattleSys.f_FeelFx().value(toms::field::g_pszHeroIntro, nlohmann::json::object());
        const int l_iT = m_oCs.m_iHeroIntroMsMax - m_oCs.m_iHeroIntroMs, l_iNameAt = l_jC.value(toms::field::g_pszNameAtMs, 350);
        l_oB.m_bBossIntro = true;
        l_oB.m_bHeroIntro = m_oCs.m_iIntroOwner < 0;
        l_oB.m_strBossIntroLabel = l_oL.f_Tr(m_oCs.m_strHeroIntroLabel);
        const float l_fIn = std::min(1.0f, (float)l_iT / 240.0f);
        l_oB.m_fBossIntroX = (m_oCs.m_iIntroOwner < 0 ? 1100.0f : -1100.0f) * (1.0f - l_fIn) * (1.0f - l_fIn);
        const std::string l_strName = m_oCs.m_strIntroName;
        const int l_iChars = std::max(0, (l_iT - l_iNameAt) / std::max(1, l_jC.value(toms::field::g_pszTypeMsPerChar, 90)) + 1);
        l_oB.m_strBossIntroName = l_iT < l_iNameAt ? std::string() : f_FirstLetters(l_strName, l_iChars);
    }
}
