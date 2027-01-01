// main_screen_node.cpp -- see main_screen_node.h (docs/project/14_GAME_NODES.md; docs/gameplay/27 §6, 30 §4).
#include "main_screen_node.h"

#include "text_keys.h"    // toms::<GROUP>_TEXT
#include "field_keys.h"   // toms::field
#include "game_names.h"   // toms::tower_state, toms::node
#include "ui_names.h"     // toms::ui: the main screen's events
#include "res_keys.h"     // toms::key: its sounds
#include "time_text.h"    // toms::f_MinSec
#include "monster_level.h"

#include <algorithm>
#include <cstdio>

namespace toms {

namespace {
// "{key}" in a line of text replaced by a value (as game_helpers.h's, without the game)
std::string f_Param(std::string l_strS, const char* l_pszKey, const std::string& l_strVal) {
    const std::string l_strToken = std::string("{") + l_pszKey + "}";
    const size_t l_nP = l_strS.find(l_strToken);
    if (l_nP != std::string::npos) l_strS.replace(l_nP, l_strToken.size(), l_strVal);
    return l_strS;
}
}  // namespace

cMainScreenNode::cMainScreenNode() : cGameNode(node::g_pszMain, eNodeKeep::Discard) {}

void cMainScreenNode::f_OnEnter() { f_Reset(); }
void cMainScreenNode::f_OnLeave() { f_Reset(); }

void cMainScreenNode::f_Act(eMainAction l_eKind, const char* l_pszKey, int l_iIndex, const std::string& l_strId, int l_iMs) {
    if (!m_fnOnAction) return;
    sMainAction l_oA;
    l_oA.m_eKind = l_eKind;
    l_oA.m_pszKey = l_pszKey;
    l_oA.m_iIndex = l_iIndex;
    l_oA.m_strId = l_strId;
    l_oA.m_iMs = l_iMs;
    m_fnOnAction(l_oA);
}

const sTowerStory* cMainScreenNode::f_Story(const sTowerRunRules& l_oRules) const {
    for (const sTowerStory& l_oSt : l_oRules.m_vStories) if (l_oSt.m_strId == m_strStory) return &l_oSt;
    return l_oRules.m_vStories.empty() ? nullptr : &l_oRules.m_vStories.front();
}

// An open chapter asks first; a locked one says no
void cMainScreenNode::f_Ask(const std::string& l_strChapter, const sMainFrame& l_oF) {
    const sTowerChapter* l_pC = f_FindChapter(*l_oF.m_pRules, l_strChapter);
    if (!l_pC || !l_oF.m_fnOpen(*l_pC)) { f_Act(eMainAction::Sound, key::g_pszSfxDeny); return; }
    m_strConfirm = l_strChapter;
    f_Act(eMainAction::Sound, key::g_pszSfxConfirmClick);
}

bool cMainScreenNode::f_Event(const std::string& l_strName, int l_iArg, const sMainFrame& l_oF) {
    if (!f_Active() || !l_oF.m_pRules) return false;
    // a chapter picked: "challenge it?" (docs/gameplay/30 §4); nothing else while it asks
    if (!m_strConfirm.empty()) {
        if (l_strName == ui::g_pszMainConfirmYes) {
            const std::string l_strCh = m_strConfirm;
            m_strConfirm.clear();
            f_Act(eMainAction::StartClimb, nullptr, l_iArg == 1 ? 1 : 0, l_strCh);
        } else if (l_strName == ui::g_pszMainConfirmNo || l_strName == ui::g_pszMainBack) {
            m_strConfirm.clear();
            f_Act(eMainAction::Sound, key::g_pszSfxCloseUi);
        }
        return true;
    }
    const sTowerStory* l_pSt = f_Story(*l_oF.m_pRules);
    const bool l_bPlace = l_strName == ui::g_pszMainShop || l_strName == ui::g_pszMainVillage || (l_strName == ui::g_pszMainSmith && l_oF.m_bSmithOn);
    if (l_bPlace && l_oF.m_fnRuin && l_oF.m_fnRuin(l_strName)) { f_Act(eMainAction::Ruin, nullptr, -1, l_strName); return true; }   // not built yet
    if (l_strName == ui::g_pszMainSmith) {   // the smith's panel (docs/gameplay/30): once the blacksmith is rescued
        if (l_oF.m_bSmithOn) { m_ePanel = eMainPanel::Smith; f_Act(eMainAction::Sound, key::g_pszSfxConfirmClick); }
        else { f_Act(eMainAction::Notice, TOWER_TEXT::g_pszSmithLocked, -1, std::string(), 2500); f_Act(eMainAction::Sound, key::g_pszSfxDeny); }
        return true;
    }
    if (l_strName == ui::g_pszMainClimb) { m_ePanel = eMainPanel::Stories; f_Act(eMainAction::Sound, key::g_pszSfxConfirmClick); return true; }
    if (l_strName == ui::g_pszMainBack) {
        m_ePanel = m_ePanel == eMainPanel::Chapters ? eMainPanel::Stories : eMainPanel::None;
        f_Act(eMainAction::Sound, key::g_pszSfxCloseUi);
        return true;
    }
    if (l_strName == ui::g_pszMainVillage) { m_ePanel = eMainPanel::Village; f_Act(eMainAction::Sound, key::g_pszSfxConfirmClick); return true; }
    if (l_strName == ui::g_pszMainBag) { f_Act(eMainAction::OpenBag); return true; }
    if (l_strName == ui::g_pszMainQuests) { f_Act(eMainAction::OpenQuests); return true; }
    if (l_strName == ui::g_pszMainShop) {
        if (l_oF.m_bShopOn) f_Act(eMainAction::OpenShop);
        else { f_Act(eMainAction::Notice, TOWER_TEXT::g_pszSoon, -1, std::string(), 2000); f_Act(eMainAction::Sound, key::g_pszSfxDeny); }
        return true;
    }
    if (l_strName == ui::g_pszMainSoon) { f_Act(eMainAction::Notice, TOWER_TEXT::g_pszSoon, -1, std::string(), 2000); return true; }
    if (l_strName == ui::g_pszMainChapter) {   // a band of the tower: that chapter of the story shown
        if (l_pSt && l_iArg >= 0 && l_iArg < (int)l_pSt->m_vChapters.size()) f_Ask(l_pSt->m_vChapters[(size_t)l_iArg].m_strId, l_oF);
        return true;
    }
    if (l_strName == ui::g_pszMainPick) {
        const std::vector<sTowerStory>& l_vStories = l_oF.m_pRules->m_vStories;
        if (m_ePanel == eMainPanel::Stories && l_iArg >= 0 && l_iArg < (int)l_vStories.size()) {   // a story: its chapters
            m_strStory = l_vStories[(size_t)l_iArg].m_strId;
            m_ePanel = eMainPanel::Chapters;
            f_Act(eMainAction::Sound, key::g_pszSfxConfirmClick);
        } else if (m_ePanel == eMainPanel::Chapters && l_pSt && l_iArg >= 0 && l_iArg < (int)l_pSt->m_vChapters.size()) {
            f_Ask(l_pSt->m_vChapters[(size_t)l_iArg].m_strId, l_oF);
        } else if (m_ePanel == eMainPanel::Village && l_iArg >= 0 && l_iArg < (int)l_oF.m_vVillageRows.size()) {
            f_Act(eMainAction::Village, nullptr, l_iArg);
        } else if (m_ePanel == eMainPanel::Smith && l_iArg >= 0 && l_iArg < (int)l_oF.m_vSmithRows.size()) {
            f_Act(eMainAction::Upgrade, nullptr, l_iArg);
        }
        return true;
    }
    return false;
}

// A chapter's row: its name, its floors, its state
sUiTowerRow cMainScreenNode::f_ChapterRow(const sTowerChapter& l_oC, int l_iN, const sMainFrame& l_oF) const {
    sUiTowerRow l_oR;
    const std::vector<std::string> l_vF = l_oF.m_fnFloors(l_oC.m_strFloorsOf);
    const bool l_bChallenge = !l_oC.m_strTitle.empty();
    l_oR.m_strLabel = (l_bChallenge ? std::string() : f_Param(l_oF.m_fnTr(TOWER_TEXT::g_pszChapterN), field::g_pszN, std::to_string(l_iN)) + "  ") +
                      l_oF.m_fnChapterName(l_oC);
    const std::string l_strFloors = l_vF.empty() ? std::string() :
        l_vF.size() == 1 ? std::string() :
        f_Param(f_Param(l_oF.m_fnTr(TOWER_TEXT::g_pszFloors), field::g_pszFrom, l_oC.m_iFromFloor > 0 ? std::to_string(l_oC.m_iFromFloor) : l_vF.front()),
                field::g_pszTo, l_oC.m_iFromFloor > 0 ? std::to_string(l_oC.m_iFromFloor + (int)l_vF.size() - 1) : l_vF.back());
    const bool l_bOpen = l_oF.m_fnOpen(l_oC), l_bDone = l_oF.m_fnCleared(l_oC.m_strId);
    l_oR.m_strState = l_bDone ? tower_state::g_pszCleared : l_bOpen ? tower_state::g_pszNext : tower_state::g_pszLocked;
    l_oR.m_bEnabled = l_bOpen;
    std::string l_strWhy;
    if (l_bDone) l_strWhy = l_oF.m_fnTr(TOWER_TEXT::g_pszCleared);
    else if (!l_bOpen) {
        const sTowerChapter* l_pA = f_FindChapter(*l_oF.m_pRules, l_oC.m_strAfter);
        l_strWhy = l_oC.m_iFromFloor > 1 ? f_Param(l_oF.m_fnTr(TOWER_TEXT::g_pszLockedBoss), field::g_pszN, std::to_string(l_oC.m_iFromFloor - 1))
                 : l_pA && l_bChallenge ? f_Param(l_oF.m_fnTr(TOWER_TEXT::g_pszLockedAfter), field::g_pszName, l_oF.m_fnChapterName(*l_pA))
                                        : l_oF.m_fnTr(TOWER_TEXT::g_pszLocked);
    } else l_strWhy = l_oF.m_fnTr(TOWER_TEXT::g_pszNext);
    if (l_oC.m_iFromFloor == 1 && l_oF.m_iDungeonBest > 0)   // the dungeon tower's record, on its first row
        l_strWhy += "  ·  " + f_Param(l_oF.m_fnTr(TOWER_TEXT::g_pszRecord), field::g_pszN, std::to_string(l_oF.m_iDungeonBest));
    if (l_oC.m_iLevel > 0) {   // a chapter with a level: the one it is made for, and its monsters' for this hero (docs/gameplay/49 §6.2)
        l_strWhy += "  ·  " + f_Param(l_oF.m_fnTr(TOWER_TEXT::g_pszRecommended), field::g_pszN, std::to_string(l_oC.m_iLevel));
        const int l_iFoes = f_MonsterLevel(l_oC.m_iLevel, l_oF.m_iLv, l_oF.m_pRules->m_fMonsterFollow, l_oF.m_iMaxLv);
        if (l_iFoes > l_oC.m_iLevel) l_strWhy += "  ·  " + f_Param(l_oF.m_fnTr(TOWER_TEXT::g_pszMonstersLevel), field::g_pszN, std::to_string(l_iFoes));
    }
    l_oR.m_strSub = l_strFloors + (l_strFloors.empty() ? "" : "  ·  ") + l_strWhy;
    return l_oR;
}

void cMainScreenNode::f_BuildUi(const sMainFrame& l_oF, sUiMain& l_oM) const {
    l_oM.m_bHome = f_Active() && l_oF.m_pRules;
    if (!l_oM.m_bHome) return;
    l_oM.m_bVisible = true;
    const auto& l_fnTr = l_oF.m_fnTr;
    l_oM.m_strTitle = l_fnTr(TOWER_TEXT::g_pszTitle);
    l_oM.m_strSubtitle = l_fnTr(TOWER_TEXT::g_pszSubtitle);
    l_oM.m_strHeroLevel = f_Param(l_fnTr(TOWER_TEXT::g_pszLevel), field::g_pszN, std::to_string(l_oF.m_iLv));
    const int l_iMax = std::max(1, l_oF.m_iMaxHp);
    l_oM.m_strHeroHp = "HP " + std::to_string(l_oF.m_iHp) + " / " + std::to_string(l_iMax);
    l_oM.m_fHeroHpPct = 100.0f * (float)std::clamp(l_oF.m_iHp, 0, l_iMax) / (float)l_iMax;
    l_oM.m_strAtkLabel = l_fnTr(TOWER_TEXT::g_pszAtk);
    l_oM.m_strDefLabel = l_fnTr(TOWER_TEXT::g_pszDef);
    l_oM.m_strHpLabel = l_fnTr(TOWER_TEXT::g_pszHp);
    l_oM.m_strHeroAtk = std::to_string(l_oF.m_iAtk);
    l_oM.m_strHeroDef = std::to_string(l_oF.m_iDef);
    l_oM.m_strGoldText = std::to_string(l_oF.m_iGold);
    l_oM.m_strCrystalsText = std::to_string(l_oF.m_iCrystals);
    l_oM.m_strStaminaText = std::to_string(l_oF.m_iStamina) + " / " + std::to_string(l_oF.m_iStaminaMax);
    l_oM.m_strStaminaNext = l_oF.m_iStaminaNextSec > 0 ? f_Param(l_fnTr(TOWER_TEXT::g_pszStaminaNext), field::g_pszTime, f_MinSec(l_oF.m_iStaminaNextSec))
                                                       : l_fnTr(TOWER_TEXT::g_pszStaminaFull);
    l_oM.m_strClimbLabel = l_fnTr(TOWER_TEXT::g_pszClimb);
    l_oM.m_strVillageLabel = l_fnTr(TOWER_TEXT::g_pszVillage);
    l_oM.m_strBagLabel = l_fnTr(TOWER_TEXT::g_pszBag);
    l_oM.m_strShopLabel = l_fnTr(TOWER_TEXT::g_pszShop);
    l_oM.m_strQuestsLabel = l_fnTr(TOWER_TEXT::g_pszQuests);
    l_oM.m_strRankLabel = l_fnTr(TOWER_TEXT::g_pszRanking);
    l_oM.m_strHeroesLabel = l_fnTr(TOWER_TEXT::g_pszHeroes);
    l_oM.m_strBackLabel = l_fnTr(TOWER_TEXT::g_pszBack);
    l_oM.m_bSmithOn = l_oF.m_bSmithOn;
    l_oM.m_strSmithLabel = l_fnTr(TOWER_TEXT::g_pszSmith);
    l_oM.m_strYesLabel = l_fnTr(MENU_TEXT::g_pszYes);
    l_oM.m_strNoLabel = l_fnTr(MENU_TEXT::g_pszNo);
    if (!m_strConfirm.empty()) {   // "challenge it?" (docs/gameplay/30 §4)
        const sTowerChapter* l_pC = f_FindChapter(*l_oF.m_pRules, m_strConfirm);
        l_oM.m_bConfirm = true;
        l_oM.m_strConfirmText = f_Param(l_fnTr(TOWER_TEXT::g_pszConfirmChapter), field::g_pszName, l_pC ? l_oF.m_fnChapterName(*l_pC) : m_strConfirm);
        const sClimbChoice l_oC = l_pC && l_oF.m_fnStart ? l_oF.m_fnStart(*l_pC) : sClimbChoice{};
        if (!l_oC.m_strHigh.empty()) {   // the first floor, or the highest reached
            l_oM.m_strConfirmHigh = f_Param(l_fnTr(TOWER_TEXT::g_pszStartHigh), field::g_pszFloor, l_oC.m_strHigh);
            l_oM.m_strYesLabel = f_Param(l_fnTr(TOWER_TEXT::g_pszStartFirst), field::g_pszFloor, l_oC.m_strFirst);
            l_oM.m_strNoLabel = l_fnTr(TOWER_TEXT::g_pszBack);
        } else if (!l_oC.m_strHint.empty()) l_oM.m_strConfirmHint = l_fnTr(l_oC.m_strHint.c_str());
    }
    const sTowerStory* l_pSt = f_Story(*l_oF.m_pRules);
    if (l_pSt)   // the tower: the story's chapters, the last on top
        for (int l_iK = (int)l_pSt->m_vChapters.size() - 1; l_iK >= 0; l_iK--) l_oM.m_vTower.push_back(f_ChapterRow(l_pSt->m_vChapters[(size_t)l_iK], l_iK + 1, l_oF));
    l_oM.m_iPanel = (int)m_ePanel;
    if (m_ePanel == eMainPanel::Stories) {
        l_oM.m_strPanelTitle = l_fnTr(TOWER_TEXT::g_pszPickStory);
        for (const sTowerStory& l_oSt : l_oF.m_pRules->m_vStories) {
            sUiTowerRow l_oR;
            l_oR.m_strLabel = l_fnTr(l_oSt.m_strTitle.c_str());
            int l_iDone = 0;
            for (const sTowerChapter& l_oC : l_oSt.m_vChapters) l_iDone += l_oF.m_fnCleared(l_oC.m_strId) ? 1 : 0;
            l_oR.m_strSub = std::to_string(l_iDone) + " / " + std::to_string(l_oSt.m_vChapters.size());
            l_oM.m_vRows.push_back(l_oR);
        }
    } else if (m_ePanel == eMainPanel::Chapters && l_pSt) {
        l_oM.m_strPanelTitle = l_fnTr(l_pSt->m_strTitle.c_str()) + " — " + l_fnTr(TOWER_TEXT::g_pszPickChapter);
        for (size_t l_nK = 0; l_nK < l_pSt->m_vChapters.size(); l_nK++) l_oM.m_vRows.push_back(f_ChapterRow(l_pSt->m_vChapters[l_nK], (int)l_nK + 1, l_oF));
    } else if (m_ePanel == eMainPanel::Village) {
        l_oM.m_strPanelTitle = l_fnTr(TOWER_TEXT::g_pszVillage);
        l_oM.m_vRows = l_oF.m_vVillageRows;
        if (l_oM.m_vRows.empty()) { sUiTowerRow l_oR; l_oR.m_strLabel = l_fnTr(TOWER_TEXT::g_pszNoPlaces); l_oR.m_bEnabled = false; l_oM.m_vRows.push_back(l_oR); }
    } else if (m_ePanel == eMainPanel::Smith) {
        l_oM.m_strPanelTitle = l_fnTr(TOWER_TEXT::g_pszSmithTitle);
        l_oM.m_vRows = l_oF.m_vSmithRows;
    }
}

}  // namespace toms
