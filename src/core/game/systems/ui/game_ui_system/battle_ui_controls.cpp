// battle_ui_controls.cpp -- see battle_ui.h: the cells, the buttons, the magic, and the fight's result.
#include "battle_ui.h"

#include "battle_cells.h"
#include "battle_rules.h"
#include "battle_state.h"
#include "battle_system.h"
#include "battle_tuning.h"
#include "field_keys.h"
#include "game_content.h"
#include "game_helpers.h"
#include "game_names.h"
#include "game_settings.h"
#include "hero_progress.h"
#include "item_book.h"
#include "localization.h"
#include "magic_book.h"
#include "play_type.h"
#include "player.h"
#include "run_state.h"
#include "special_moves.h"
#include "text_keys.h"
#include "ui_names.h"
#include "ui_parts.h"
#include "ui_state.h"
#include "weapon_play.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace toms::game_detail;

float toms::cBattleUi::f_PopScale(int l_iAgeMs) const {
    if (m_oSettings.m_bReduceEffects) return 1.0f;
    const float l_fK = std::clamp((float)l_iAgeMs / (float)m_oCellRules.m_iPopMs, 0.0f, 1.0f) - 1.0f;
    return std::max(0.01f, 1.0f + 2.70158f * l_fK * l_fK * l_fK + 1.70158f * l_fK * l_fK);
}

void toms::cBattleUi::f_Cells(toms::sUiBattle& l_oB) const {
    const toms::cLocale& l_oL = m_oLocale;
    if (!m_oBattleSys.f_BattleCellsVisible()) return;   // where the hero stands, what is in danger and how soon
    l_oB.m_bCellsOn = true;
    l_oB.m_fCellsScale = f_PopScale(m_oCs.m_iCellsPopMs);
    const int l_iGoneMs = m_oCs.m_iCellsIdleMs - m_oCellRules.m_iHideAfterMs;   // no danger for a while: they shrink away
    if (l_iGoneMs > 0) {
        const float l_fK = 1.0f - std::clamp((float)l_iGoneMs / (float)m_oCellRules.m_iPopMs, 0.0f, 1.0f);
        l_oB.m_fCellsScale = m_oSettings.m_bReduceEffects ? 1.0f : std::max(0.01f, l_fK * l_fK);
    }
    if (m_oCs.m_iCellRows <= 2) l_oB.m_strCellHint = l_oL.f_Tr(toms::BATTLE_TEXT::g_pszCellHint);   // (a tall grid fills that place)
    // any grid: the width is shared out, the rows grow upward from the bottom of #cells and shrink past maxH
    const int l_iCols = m_oCs.m_iCellCols, l_iRows = m_oCs.m_iCellRows;
    const float l_fGap = m_oCellRules.m_fGap;
    const float l_fCw = (m_oCellRules.m_fAreaW - l_fGap * (float)(l_iCols - 1)) / (float)l_iCols;
    const float l_fCh = std::min(m_oCellRules.m_fRowH, (m_oCellRules.m_fMaxH - l_fGap * (float)(l_iRows - 1)) / (float)l_iRows);
    const float l_fTotal = l_fCh * (float)l_iRows + l_fGap * (float)(l_iRows - 1);
    const float l_fBase = m_oCellRules.m_fRowH * 2.0f + l_fGap - l_fTotal;   // (#cells is two default rows high)
    l_oB.m_fCellHintY = l_fBase - 24.0f;
    for (int l_iC = 0; l_iC < l_iCols * l_iRows; l_iC++) {
        toms::sUiBattleCell l_oCell;
        // the floor in perspective: the near rows (toward the monster) narrower, each column leaning toward the middle
        const int l_iCellRow = l_iC / l_iCols;
        const float l_fStep = l_iRows > 1 ? m_oCellRules.m_fPerspective / (float)(l_iRows - 1) : 0.0f;
        const float l_fRowK = 1.0f - l_fStep * (float)(l_iRows - 1 - l_iCellRow);
        const float l_fFromMid = (float)(l_iC % l_iCols) - (float)(l_iCols - 1) * 0.5f;
        const float l_fPitch = l_fCw + l_fGap;
        l_oCell.m_fW = l_fCw * l_fRowK; l_oCell.m_fH = l_fCh;
        l_oCell.m_fX = m_oCellRules.m_fAreaW * 0.5f + l_fFromMid * l_fPitch * l_fRowK - l_oCell.m_fW * 0.5f;
        l_oCell.m_fY = l_fBase + (l_fCh + l_fGap) * (float)l_iCellRow;
        l_oCell.m_fSkew = -std::atan2(l_fFromMid * l_fPitch * l_fStep, l_fCh + l_fGap) * 57.29578f;
        l_oCell.m_bHere = l_iC == m_oCs.m_iHeroCell;
        for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes)
            if (!l_oF.f_Down() && (l_oF.m_uDanger & (1u << l_iC))) {
                l_oCell.m_bDanger = true;
                l_oCell.m_fFill = std::max(l_oCell.m_fFill, std::clamp(100.0f * (1.0f - (float)(l_oF.m_iMoveMs - l_oF.m_iClockMs) / (float)m_oCellRules.m_iWarnMs), 0.0f, 100.0f));
            }
        l_oB.m_vCells.push_back(l_oCell);
    }
}

void toms::cBattleUi::f_Buttons(toms::sUiBattle& l_oB) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oB.m_strSuperLabel = l_oL.f_Tr(toms::BATTLE_TEXT::g_pszSuperLabel);
    for (int l_iI = 0; l_iI < m_oRun.f_SuperMax(); l_iI++) l_oB.m_vSuperDots.push_back(l_iI < m_oCs.m_iSuperCharge ? 1 : 0);
    l_oB.m_bSuperReady = m_oCs.m_iSuperCharge >= m_oRun.f_SuperMax() && !m_oCs.m_oSkill.m_bOn && !m_oCs.m_bWinPending;
    l_oB.m_bSuperOff = l_oB.m_bSuperReady && !m_oBattleSys.f_SuperUsable();   // the hero may not attack now: gray
    l_oB.m_strSuperButton = l_oL.f_Tr(toms::BATTLE_TEXT::g_pszSuperReady);
    f_Magic(l_oB);   // the MP, the Magic button, the spellbook (docs/gameplay/33)
    f_Skills(l_oB);  // the Skills button and its picker (Q37)
    // the revamp (docs/gameplay/15): the attack is the play, its panel only says how it is; one guard button
    l_oB.m_bShowClock = m_oCs.m_ePace == toms::ePace::Stamina;
    l_oB.m_bGuardTiming = m_oTuning.m_oGuard.m_strMode != toms::guard_mode::g_pszBar;   // the one GUARD button ("timing" and "warn"); "bar": the five zones
    l_oB.m_bGuardLit = m_oCs.m_iGuardAtMs >= 0 && m_oCs.m_iClockMs - m_oCs.m_iGuardAtMs <= m_oTuning.m_oGuard.m_iBlockMs;
    l_oB.m_bGuardCooling = m_oCs.m_iGuardCdMs > 0 || l_oB.m_bGuardShort;
    if (m_oTuning.m_oGuard.m_strMode == toms::guard_mode::g_pszWarn) {   // lit while an "!" shows: now (16 §4.2)
        l_oB.m_bGuardLit = false;
        for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size(); l_nI++) l_oB.m_bGuardLit = l_oB.m_bGuardLit || m_oBattleSys.f_FoeWarning((int)l_nI);
        l_oB.m_bGuardCooling = m_oCs.m_iGuardLockMs > 0 || l_oB.m_bGuardShort || m_oCs.m_oSkill.m_bOn;
    }
    l_oB.m_strGuardLabel = l_oL.f_Tr(toms::BATTLE_TEXT::g_pszGuardButton);
    l_oB.m_strGuardHint = l_oL.f_Tr(m_oTuning.m_oGuard.m_strMode == toms::guard_mode::g_pszWarn ? toms::BATTLE_TEXT::g_pszGuardHintWarn : toms::BATTLE_TEXT::g_pszGuardHint);
    if (m_oCs.m_oSkill.m_bOn && m_oCs.m_oSkill.m_ePhase == sCombatState::sSkillRun::ePhase::Play && m_oCs.m_oSkill.m_pDef) {   // a move's play (16 §6)
        const toms::sSpecialMove& l_oD = *m_oCs.m_oSkill.m_pDef;
        l_oB.m_strSkillPrompt = l_oL.f_Has(l_oD.m_strPrompt) ? l_oL.f_Tr(l_oD.m_strPrompt) : l_oD.m_strPrompt;
        if (l_oD.m_oPlay.m_eType == toms::ePlayType::eDRAW_SHAPE || l_oD.m_oPlay.m_eType == toms::ePlayType::eMASH || l_oD.m_oPlay.m_eType == toms::ePlayType::eSWIPE_CHAIN || l_oD.m_oPlay.m_eType == toms::ePlayType::eSPIN_CIRCLE || toms::f_IsFreePlay(l_oD.m_oPlay.m_eType)) {
            char l_pszT[16];
            std::snprintf(l_pszT, sizeof l_pszT, "%.1f", m_oCs.m_oTouch.f_TimeLeft() * (float)l_oD.m_oPlay.m_iTimeMs / 1000.0f);
            l_oB.m_strSkillTime = l_pszT;
        }
    }
}

void toms::cBattleUi::f_Attack(toms::sUiBattle& l_oB) const {
    const toms::cLocale& l_oL = m_oLocale;
    const toms::ePlayType l_ePlayType = m_oBattleSys.f_BattlePlayType();
    if (m_oBattleSys.f_HeroDown()) {   // knocked down by a special attack: no attack until he is up
        l_oB.m_strAttackState = toms::ui::g_pszRecovering;
        l_oB.m_strAttackLabel = l_oL.f_Tr(toms::BATTLE_TEXT::g_pszAttackDown);
        const int l_iDownMs = std::max(1, m_oBattleSys.f_FeelFx().value(toms::field::g_pszSpecialAttack, nlohmann::json::object()).value(toms::field::g_pszDownMs, 1600));
        l_oB.m_fAttackPct = 100.0f * (1.0f - (float)m_oCs.m_iHeroDownMs / (float)l_iDownMs);
    } else if (m_oBattleSys.f_AttackRunning() || (m_oCs.m_oSkill.m_bOn && m_oCs.m_oSkill.m_iOwner < 0)) { l_oB.m_strAttackState = toms::ui::g_pszRunning; /* (the hero's move: its whole show) */ l_oB.m_strAttackLabel = l_oL.f_Tr(toms::BATTLE_TEXT::g_pszAttackRunning); }
    else if (m_oCs.m_ePace == toms::ePace::Cooldown && m_oCs.m_oAtkBar.m_bCooling) {
        l_oB.m_strAttackState = toms::ui::g_pszRecovering;
        l_oB.m_strAttackLabel = l_oL.f_Tr(toms::BATTLE_TEXT::g_pszAttackRecovering);
        l_oB.m_fAttackPct = 100.0f * (1.0f - (float)m_oCs.m_oAtkBar.m_iCooldownMs / (float)std::max(1, m_oProgress.f_BarCooldownMs()));
    } else if (l_oB.m_bAttackShort) { l_oB.m_strAttackState = toms::ui::g_pszShort; l_oB.m_strAttackLabel = l_oL.f_Tr(toms::BATTLE_TEXT::g_pszNoStamina); }
    else {
        l_oB.m_strAttackState = toms::ui::g_pszReady;
        l_oB.m_strAttackLabel = l_oL.f_Tr(toms::BATTLE_TEXT::g_pszAttackReady);
        l_oB.m_strAttackHint = m_oUi.f_PlayHint();
    }
}

void toms::cBattleUi::f_Moments(toms::sUiBattle& l_oB) const {
    if (m_oCs.m_iBannerMs > 0 && !m_oCs.m_strBanner.empty()) {   // across the screen: slides in, holds, slides out
        const float l_fT = 1.0f - (float)m_oCs.m_iBannerMs / (float)m_oCs.m_iBannerMsMax;
        l_oB.m_strBanner = m_oCs.m_strBanner;
        l_oB.m_strBannerKind = m_oCs.m_strBannerKind;
        l_oB.m_fBannerOpacity = l_fT < 0.12f ? l_fT / 0.12f : l_fT > 0.85f ? (1.0f - l_fT) / 0.15f : 1.0f;
        l_oB.m_fBannerShift = l_fT < 0.12f ? (1.0f - l_fT / 0.12f) * 500.0f : l_fT > 0.85f ? -(l_fT - 0.85f) / 0.15f * 500.0f : 0.0f;
    }
}

void toms::cBattleUi::f_Result(toms::sUiBattle& l_oB) const {
    const toms::cLocale& l_oL = m_oLocale;
    const sCombatState::sResult& l_oR = m_oCs.m_oResult;
    l_oB.m_bResultShown = true;
    l_oB.m_strGrade = l_oR.m_strGrade;
    l_oB.m_bGradeS = l_oR.m_strGrade == "S";
    l_oB.m_strResultTitle = l_oL.f_Tr(toms::BATTLE_TEXT::g_pszResultTitle);
    char l_pszSecs[16];
    std::snprintf(l_pszSecs, sizeof l_pszSecs, "%.1f", l_oR.m_fSeconds);
    l_oB.m_strResultStats = f_TrParam(f_TrParam(f_TrParam(l_oL.f_Tr(toms::BATTLE_TEXT::g_pszResultStats), toms::field::g_pszT, l_pszSecs), toms::field::g_pszC, std::to_string(m_oCs.m_iBestChain)),
                             "p", std::to_string(m_oCs.m_iPerfects));
    const toms::sWeaponPlay& l_oWp = m_oTuning.m_oWeaponPlay.f_Get(l_oR.m_strWeapon);
    const std::string l_strName = m_oData.m_mapEquipmentDefs.count(l_oR.m_strWeapon) ? m_oItems.f_Name(l_oR.m_strWeapon, m_oLocale) : l_oL.f_Tr(toms::BATTLE_TEXT::g_pszUnarmed);
    l_oB.m_strResultWeapon = f_TrParam(f_TrParam(l_oL.f_Tr(toms::BATTLE_TEXT::g_pszResultWeapon), toms::field::g_pszName, l_strName), toms::field::g_pszLv, std::to_string(l_oR.m_iLvAfter));
    const int l_iNeed = toms::f_ExpToNextLevel(l_oWp, l_oR.m_iLvAfter);
    const int l_iDone = l_oR.m_iWeaponExp - toms::f_WeaponExpForLevel(l_oWp, l_oR.m_iLvAfter);
    if (l_iNeed > 0) {   // the EXP to the next level, and what that level adds (07 pillar 2: the reason to go on)
        l_oB.m_fResultPct = f_Pct((float)std::max(0, l_iDone), (float)l_iNeed);
        l_oB.m_strResultProgress = f_TrParam(f_TrParam(f_TrParam(l_oL.f_Tr(toms::BATTLE_TEXT::g_pszResultProgress), toms::field::g_pszN, std::to_string(std::max(0, l_iDone))), toms::field::g_pszM,
                                    std::to_string(l_iNeed)), "g", std::to_string(l_oR.m_iWeaponExpGained));
        const toms::sWeaponLevel& l_oCur = toms::f_WeaponLevelEntry(l_oWp, l_oR.m_iLvAfter);
        const toms::sWeaponLevel& l_oNxt = toms::f_WeaponLevelEntry(l_oWp, l_oR.m_iLvAfter + 1);
        std::string l_strWhat;
        if (l_oNxt.m_iPoints > l_oCur.m_iPoints) l_strWhat = f_TrParam(l_oL.f_Tr(toms::BATTLE_TEXT::g_pszResultPoints), toms::field::g_pszN, std::to_string(l_oNxt.m_iPoints));
        for (const auto& [l_strStat, l_iV] : l_oNxt.m_mapStats) {
            const int l_iWas = l_oCur.m_mapStats.count(l_strStat) ? l_oCur.m_mapStats.at(l_strStat) : 0;
            if (l_iV > l_iWas) {
                std::string l_strUp = l_strStat;
                for (char& l_cCh : l_strUp) l_cCh = (char)std::toupper((unsigned char)l_cCh);
                l_strWhat += (l_strWhat.empty() ? "" : ", ") + l_strUp + " +" + std::to_string(l_iV - l_iWas);
            }
        }
        if (!l_strWhat.empty()) l_oB.m_strResultNext = f_TrParam(l_oL.f_Tr(toms::BATTLE_TEXT::g_pszResultNext), toms::field::g_pszWhat, l_strWhat);
    } else {
        l_oB.m_fResultPct = 100.0f;
        l_oB.m_strResultProgress = l_oL.f_Tr(toms::BATTLE_TEXT::g_pszResultTop);
    }
    if (l_oR.m_iLvAfter > l_oR.m_iLvBefore)
        l_oB.m_strResultLevelup = f_TrParam(f_TrParam(l_oL.f_Tr(toms::BATTLE_TEXT::g_pszResultLevelup), toms::field::g_pszName, l_strName), toms::field::g_pszLv, std::to_string(l_oR.m_iLvAfter));
    l_oB.m_strResultGold = f_TrParam(f_TrParam(l_oL.f_Tr(toms::BATTLE_TEXT::g_pszResultGold), toms::field::g_pszGold, std::to_string(l_oR.m_iGold)), toms::field::g_pszExp, std::to_string(l_oR.m_iExp));
    l_oB.m_strResultCard = l_oR.m_strCard;
    if (l_oR.m_bReady)   // the EXP is enough: the smith raises it (docs/gameplay/30)
        l_oB.m_strResultLevelup = f_TrParam(f_TrParam(l_oL.f_Tr(toms::BATTLE_TEXT::g_pszResultReady), toms::field::g_pszName, l_strName), toms::field::g_pszN,
                                            std::to_string(l_oR.m_iLvAfter + 1));
    if (!l_oR.m_vDrops.empty()) {
        std::string l_strWhat;
        for (const std::string& l_strId : l_oR.m_vDrops) l_strWhat += (l_strWhat.empty() ? "" : ", ") + m_oItems.f_Name(l_strId, m_oLocale);
        l_oB.m_strResultDrops = f_TrParam(l_oL.f_Tr(toms::BATTLE_TEXT::g_pszResultDrops), toms::field::g_pszWhat, l_strWhat);
    }
}

// The magic (docs/gameplay/33_MAGIC.md): the hero's MP under his HP, the Magic button, and the spellbook: its elements, then the
// element's five spells, each with its MP (a spell not learned yet says the level it comes at; one he cannot pay for is gray).
void toms::cBattleUi::f_Magic(toms::sUiBattle& l_oB) const {
    const toms::cLocale& l_oL = m_oLocale;
    const toms::cMagicBook& l_oBook = m_oTuning.m_oMagic;
    l_oB.m_bMagicShown = m_oBattleSys.f_MagicShown();
    if (!l_oB.m_bMagicShown) return;
    const int l_iMp = m_oProgress.f_Mp(), l_iMaxMp = m_oProgress.f_MaxMp();
    l_oB.m_fPlayerMpPct = l_iMaxMp > 0 ? 100.0f * (float)l_iMp / (float)l_iMaxMp : 0.0f;
    l_oB.m_strPlayerMpText = l_oL.f_Tr(toms::MAGIC_TEXT::g_pszMp) + " " + std::to_string(l_iMp) + "/" + std::to_string(l_iMaxMp);
    l_oB.m_strMagicButton = l_oL.f_Tr(toms::MAGIC_TEXT::g_pszButton);
    l_oB.m_bMagicOpen = m_oCs.m_bMagicOpen;
    l_oB.m_bMagicOff = !m_oCs.m_bMagicOpen && !m_oBattleSys.f_MagicUsable();
    if (!m_oCs.m_bMagicOpen) return;
    l_oB.m_strMagicBack = l_oL.f_Tr(toms::MAGIC_TEXT::g_pszClose);
    l_oB.m_strMagicHint = l_oB.m_strPlayerMpText;
    const toms::sElementDef* l_pEl = l_oBook.f_Element(m_oCs.m_strMagicElement);
    if (!l_pEl) {   // the first page: the elements, each with how many of its spells are learned
        l_oB.m_strMagicTitle = l_oL.f_Tr(toms::MAGIC_TEXT::g_pszTitle);
        for (const toms::sElementDef& l_oE : l_oBook.f_Elements()) {
            toms::sUiRow l_oR;
            l_oR.m_strLabel = l_oL.f_Tr(l_oE.m_strNameKey);
            int l_iKnown = 0, l_iFirst = 0;
            const std::vector<const toms::sSpellDef*> l_vS = l_oBook.f_SpellsOf(l_oE.m_strId);
            for (const toms::sSpellDef* l_pS : l_vS) {
                if (l_oBook.f_Learned(*l_pS, m_oPl.m_iLv)) l_iKnown++;
                else if (l_iFirst == 0) l_iFirst = l_pS->m_iLearnLv;
            }
            l_oR.m_strSub = l_iKnown > 0 ? std::to_string(l_iKnown) + "/" + std::to_string((int)l_vS.size())
                                         : f_TrParam(l_oL.f_Tr(toms::MAGIC_TEXT::g_pszLearnAt), toms::field::g_pszN, std::to_string(l_iFirst));
            l_oR.m_bEnabled = l_iKnown > 0;
            l_oB.m_vMagicRows.push_back(l_oR);
        }
        return;
    }
    l_oB.m_strMagicTitle = l_oL.f_Tr(toms::MAGIC_TEXT::g_pszTitle) + " - " + l_oL.f_Tr(l_pEl->m_strNameKey);
    for (const toms::sSpellDef* l_pS : l_oBook.f_SpellsOf(l_pEl->m_strId)) {   // its spells, by level
        toms::sUiRow l_oR;
        l_oR.m_strLabel = l_oL.f_Tr(l_pS->m_strNameKey);
        const std::string l_strCost = f_TrParam(l_oL.f_Tr(toms::MAGIC_TEXT::g_pszMpCost), toms::field::g_pszN, std::to_string(l_pS->m_iMp));
        if (!l_oBook.f_Learned(*l_pS, m_oPl.m_iLv)) {
            l_oR.m_strSub = f_TrParam(l_oL.f_Tr(toms::MAGIC_TEXT::g_pszLearnAt), toms::field::g_pszN, std::to_string(l_pS->m_iLearnLv));
            l_oR.m_bEnabled = false;
        } else if (l_iMp < l_pS->m_iMp) {
            l_oR.m_strSub = l_strCost + "  " + l_oL.f_Tr(toms::MAGIC_TEXT::g_pszNotEnough);
            l_oR.m_bEnabled = false;
        } else {
            l_oR.m_strSub = l_strCost;
            l_oR.m_bEnabled = true;
        }
        l_oB.m_vMagicRows.push_back(l_oR);
    }
}

// The skill picker (Q37, the owner 2026-12-18; skill_picker.h): the Skills button, and its list: the weapon's moves, each with
// its damage; gray until the super gauge is full (the hint says how full).
void toms::cBattleUi::f_Skills(toms::sUiBattle& l_oB) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oB.m_bSkillShown = m_oBattleSys.f_SkillPickShown();
    if (!l_oB.m_bSkillShown) return;
    l_oB.m_strSkillButton = l_oL.f_Tr(toms::SKILLPICK_TEXT::g_pszButton);
    l_oB.m_bSkillOpen = m_oCs.m_bSkillPickOpen;
    l_oB.m_bSkillOff = !m_oCs.m_bSkillPickOpen && (!m_oBattleSys.f_SkillPickUsable() || m_oBattleSys.f_FoeReadyToFire());
    if (!m_oCs.m_bSkillPickOpen) return;
    const bool l_bFull = m_oCs.m_iSuperCharge >= m_oRun.f_SuperMax();
    l_oB.m_strSkillTitle = l_oL.f_Tr(toms::SKILLPICK_TEXT::g_pszTitle);
    l_oB.m_strSkillBack = l_oL.f_Tr(toms::SKILLPICK_TEXT::g_pszClose);
    l_oB.m_strSkillHint = l_bFull ? l_oL.f_Tr(toms::SKILLPICK_TEXT::g_pszHintReady)
        : f_TrParam(f_TrParam(l_oL.f_Tr(toms::SKILLPICK_TEXT::g_pszHintCharge), toms::field::g_pszN, std::to_string(m_oCs.m_iSuperCharge)),
                    toms::field::g_pszM, std::to_string(m_oRun.f_SuperMax()));
    for (const toms::sSpecialMove* l_pM : m_oBattleSys.f_SkillPickMoves()) {
        toms::sUiRow l_oR;
        l_oR.m_strLabel = l_oL.f_Tr(l_pM->m_strName);
        char l_szN[16];
        std::snprintf(l_szN, sizeof(l_szN), "%g", (double)l_pM->m_fDamage);
        l_oR.m_strSub = f_TrParam(l_oL.f_Tr(toms::SKILLPICK_TEXT::g_pszDamage), toms::field::g_pszN, l_szN);
        l_oR.m_bEnabled = l_bFull;
        l_oB.m_vSkillRows.push_back(l_oR);
    }
}
