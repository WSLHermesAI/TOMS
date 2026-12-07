// game_tower.cpp -- the tower in climbs (the owner, 2026-11-28; docs/gameplay/27_ATTACK_MOMENT_AND_TOWER_RUN.md §3, §6).
//
// After the title comes the main screen: the hero, the money, the stamina, the tower of the story's chapters. "Challenge
// the tower" picks a story, then a chapter; a climb starts on the chapter's first floor with full HP. Every fight costs
// stamina (perFight); a point comes back every everySec of real time, also while the game is closed (stamina.json in the
// save folder: the points now and the next point's time; no timer when full). A climb ends:
//   - cleared: the stairs up from the chapter's last floor (its boss beaten): the tally, the rank's crystals (and a
//     challenge's), the chapter marked cleared (the next one opens), back to the main screen;
//   - a death: half the gold and crystals found in this climb are lost; the tally, then continue (the chapter's first
//     floor again, full HP) or the main screen.
// The shop is outside: no store while climbing. A challenge chapter climbs a story chapter's floors with stronger monsters.
// A chapter picked asks "challenge it?" first; the menu's "give up" ends a climb at any time, all found kept (the tally
// says so); the smith's panel raises the weapons whose EXP is enough (docs/gameplay/30_WEAPON_UPGRADES.md).
#include "text_keys.h"     // toms::<GROUP>_TEXT: every line of text by its key
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_names.h"    // toms::tower_state, toms::key_prefix, ... (no hard-coded name)
#include "ui_names.h"      // toms::ui: the main screen's events
#include "res_keys.h"      // toms::key, toms::pattern
#include "game_internal.h"

#include <chrono>
#include <ctime>
#include <fstream>

using namespace toms::game_detail;

namespace {
long long f_WallSeconds() { return (long long)std::time(nullptr); }
std::string f_MinSec(int l_iSec) {
    l_iSec = std::max(0, l_iSec);
    char l_arrB[16];
    std::snprintf(l_arrB, sizeof(l_arrB), "%d:%02d", l_iSec / 60, l_iSec % 60);
    return l_arrB;
}
}  // namespace

// ---- the rules, the chapters' floors, the stamina file ----

void cGame::f_LoadTowerRules() {
    m_oData.m_oTowerRules = toms::f_TowerRunFromJson(f_ReadJsonFile(f_PathOf(toms::key::g_pszDataTowerRun)));
    m_oData.m_mapChapterFloors.clear();
    for (const toms::sTowerStory& l_oSt : m_oData.m_oTowerRules.m_vStories)
        for (const toms::sTowerChapter& l_oC : l_oSt.m_vChapters) {
            if (m_oData.m_mapChapterFloors.count(l_oC.m_strFloorsOf)) continue;
            const nlohmann::json l_jCh = f_ReadJsonFile(f_PathFor(toms::pattern::g_pszChapter, l_oC.m_strFloorsOf));
            std::vector<std::string> l_vF;
            for (const auto& l_jF : l_jCh.value(toms::field::g_pszFloors, nlohmann::json::array())) if (l_jF.is_string()) l_vF.push_back(l_jF.get<std::string>());
            m_oData.m_mapChapterFloors[l_oC.m_strFloorsOf] = l_vF;
            m_oData.m_mapChapterTitle[l_oC.m_strFloorsOf] = l_jCh.value(toms::field::g_pszTitle, std::string());
        }
    m_oTower.m_oStamina = toms::f_StaminaFromJson(f_ReadJsonFile(f_StaminaPath()), m_oData.m_oTowerRules.m_oStamina);
    if (m_oTower.m_oStamina.f_Catch(m_oData.m_oTowerRules.m_oStamina, f_WallSeconds())) f_SaveStamina();   // the time the game was closed
}

std::string cGame::f_StaminaPath() const { return toms::f_DefaultSaveDir() + "/stamina.json"; }   // name-ok: the stamina file in the save folder

void cGame::f_SaveStamina() {
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    std::ofstream l_oOut(f_StaminaPath(), std::ios::binary);
    if (l_oOut) l_oOut << toms::f_StaminaToJson(m_oTower.m_oStamina).dump(2) << "\n";
}

// Every frame (a look once a second): the timer's point when its time comes, then the next timer; none when full.
void cGame::f_StepStamina(int l_iDtMs) {
    m_oTower.m_iStaminaLookMs += l_iDtMs;
    if (m_oTower.m_iStaminaLookMs < 1000) return;
    m_oTower.m_iStaminaLookMs = 0;
    if (m_oTower.m_oStamina.f_Catch(m_oData.m_oTowerRules.m_oStamina, f_WallSeconds())) f_SaveStamina();
    if (m_oTower.m_bNoStamina && m_oTower.m_oStamina.m_iNow >= m_oData.m_oTowerRules.m_oStamina.m_iPerFight) m_oTower.m_bNoStamina = false;   // it came back while waiting
}

// A fight starts on the map: during a climb it costs stamina. False: not enough (the box says when the next point comes).
bool cGame::f_PayFight() {
    if (!m_oTower.m_oClimb.m_bOn) return true;
    if (m_oTower.m_oStamina.f_Spend(m_oData.m_oTowerRules.m_oStamina, f_WallSeconds(), m_oData.m_oTowerRules.m_oStamina.m_iPerFight)) { f_SaveStamina(); return true; }
    m_oTower.m_bNoStamina = true;
    m_oAudio.f_Play(toms::key::g_pszSfxDeny);
    return false;
}

std::vector<std::string> cGame::f_ChapterFloors(const std::string& l_strOf) const {
    const auto l_it = m_oData.m_mapChapterFloors.find(l_strOf);
    return l_it == m_oData.m_mapChapterFloors.end() ? std::vector<std::string>{} : l_it->second;
}

bool cGame::f_ChapterCleared(const std::string& l_strId) const { return m_oRun.f_Flag(std::string(toms::key_prefix::g_pszTowerCleared) + l_strId); }

bool cGame::f_ChapterOpen(const toms::sTowerChapter& l_oC) const {
    return !f_ChapterFloors(l_oC.m_strFloorsOf).empty() && (l_oC.m_strAfter.empty() || f_ChapterCleared(l_oC.m_strAfter));
}

std::string cGame::f_ChapterName(const toms::sTowerChapter& l_oC) const {
    if (!l_oC.m_strTitle.empty()) return m_oLocale.f_Tr(l_oC.m_strTitle);
    const auto l_it = m_oData.m_mapChapterTitle.find(l_oC.m_strFloorsOf);
    return l_it == m_oData.m_mapChapterTitle.end() || l_it->second.empty() ? l_oC.m_strId : m_oLocale.f_Tr(l_it->second);
}

// ---- the main screen ----

void cGame::f_OpenMainScreen() {
    if (m_oDlg.m_bInDialogue) m_oDlg.m_bInDialogue = false;
    if (m_oMenuState.m_bInGameMenuOpen) f_ClosePlayerMenu();
    m_oShop.m_bStoreOpen = false;
    m_oNodes.f_Switch(m_oMain);   // the floor's stage (and a battle) closed
    m_oMain.f_Reset();            // its panels start closed
}

void cGame::f_CloseMainScreen() { m_oNodes.f_Close(m_oMain); }

void cGame::f_StartClimb(const std::string& l_strChapter) {
    const toms::sTowerStory* l_pSt = nullptr;
    const toms::sTowerChapter* l_pC = toms::f_FindChapter(m_oData.m_oTowerRules, l_strChapter, &l_pSt);
    if (!l_pC || !f_ChapterOpen(*l_pC)) { m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }
    const std::vector<std::string> l_vFloors = f_ChapterFloors(l_pC->m_strFloorsOf);
    m_oTower.m_oClimb = sClimb{};
    m_oTower.m_oClimb.m_bOn = true;
    m_oTower.m_oClimb.m_strChapter = l_pC->m_strId;
    m_oTower.m_oClimb.m_vFloors = l_vFloors;
    m_oTower.m_oClimb.m_bChallenge = l_pSt && l_pSt->m_bChallenge;
    m_oTower.m_oClimb.m_fHpX = l_pC->m_fHpX; m_oTower.m_oClimb.m_fAtkX = l_pC->m_fAtkX; m_oTower.m_oClimb.m_fGoldX = l_pC->m_fGoldX;
    m_oTower.m_oClimb.m_iGold0 = m_oPl.m_iGold;
    m_oTower.m_oClimb.m_iCrystals0 = m_oPl.m_iCrystals;
    m_oTower.m_oClimb.m_llStart = f_WallSeconds();
    m_oTower.m_oTally = sTally{};
    m_oTower.m_bNoStamina = false;
    f_CloseMainScreen();
    m_oPl.m_iHp = f_EffectiveMaxHp();   // a climb starts with full HP
    f_LoadStage(l_vFloors.front());
    m_oTower.m_oClimb.m_setFloors.insert(l_vFloors.front());
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    // the tutorial is chapter 1 (the owner, 2026-11-28): the start story (the morning, the weapon master's trial) on the story's
    // first chapter's first climb of a real game (a scenario has no slot)
    if (l_pSt && !l_pSt->m_bChallenge && !l_pSt->m_vChapters.empty() && l_pSt->m_vChapters.front().m_strId == l_pC->m_strId &&
        !m_bSkipStartStory && m_oSave.m_iActiveSlot > 0 && !m_oRun.f_Flag(toms::key_prefix::g_pszTowerPrologue)) {
        m_oRun.f_SetFlag(toms::key_prefix::g_pszTowerPrologue);
        f_StartWeaponTrial();
    }
    f_MarkProgressDirty();
    f_SaveCurrentRun();
}

// The tally's numbers: the climb's stats, its score and rank.
void cGame::f_FillTally(bool l_bCleared) {
    m_oTower.m_oTally = sTally{};
    m_oTower.m_oTally.m_bOpen = true;
    m_oTower.m_oTally.m_bCleared = l_bCleared;
    toms::sClimbStats& l_oS = m_oTower.m_oTally.m_oStats;
    l_oS.m_iFloors = (int)m_oTower.m_oClimb.m_setFloors.size();
    l_oS.m_iMonsters = m_oTower.m_oClimb.m_iMonsters;
    l_oS.m_iBestCombo = m_oTower.m_oClimb.m_iBestCombo;
    l_oS.m_iPerfects = m_oTower.m_oClimb.m_iPerfects;
    l_oS.m_iDamageTaken = m_oTower.m_oClimb.m_iDamage;
    l_oS.m_iSeconds = (int)std::max(0LL, f_WallSeconds() - m_oTower.m_oClimb.m_llStart);
    m_oTower.m_oTally.m_iScore = toms::f_ClimbScore(l_oS, m_oData.m_oTowerRules);
    const toms::sRankRule* l_pRk = toms::f_RankFor(m_oTower.m_oTally.m_iScore, m_oData.m_oTowerRules);
    m_oTower.m_oTally.m_strRank = l_pRk ? l_pRk->m_strRank : std::string();
    m_oTower.m_oTally.m_iGold = std::max(0, m_oPl.m_iGold - m_oTower.m_oClimb.m_iGold0);
    m_oTower.m_oTally.m_iCrystals = std::max(0, m_oPl.m_iCrystals - m_oTower.m_oClimb.m_iCrystals0);
}

void cGame::f_ClimbDied() {
    f_FillTally(false);
    // half of what this climb found is lost (Q134, Q143)
    m_oTower.m_oTally.m_iLostGold = m_oTower.m_oTally.m_iGold - (int)std::lround(m_oTower.m_oTally.m_iGold * m_oData.m_oTowerRules.m_fKeepGoldOnDeath);
    m_oTower.m_oTally.m_iLostCrystals = m_oTower.m_oTally.m_iCrystals - (int)std::lround(m_oTower.m_oTally.m_iCrystals * m_oData.m_oTowerRules.m_fKeepCrystalsOnDeath);
    m_oPl.m_iGold = std::max(0, m_oPl.m_iGold - m_oTower.m_oTally.m_iLostGold);
    m_oPl.m_iCrystals = std::max(0, m_oPl.m_iCrystals - m_oTower.m_oTally.m_iLostCrystals);
    m_oTower.m_oTally.m_iGold -= m_oTower.m_oTally.m_iLostGold;
    m_oTower.m_oTally.m_iCrystals -= m_oTower.m_oTally.m_iLostCrystals;
    m_oPl.m_iHp = f_EffectiveMaxHp();
    f_BattleEvent(toms::battle_event::g_pszClimbEnd, -1, -1, 0, m_oTower.m_oClimb.m_strChapter);
    f_MarkProgressDirty();
}

void cGame::f_ClimbCleared() {
    f_FillTally(true);
    const toms::sTowerChapter* l_pC = toms::f_FindChapter(m_oData.m_oTowerRules, m_oTower.m_oClimb.m_strChapter);
    const toms::sRankRule* l_pRk = toms::f_RankFor(m_oTower.m_oTally.m_iScore, m_oData.m_oTowerRules);
    m_oTower.m_oTally.m_iBonus = (l_pRk ? l_pRk->m_iCrystals : 0) + (l_pC ? l_pC->m_iCrystals : 0);
    m_oPl.m_iCrystals += m_oTower.m_oTally.m_iBonus;
    m_oTower.m_oTally.m_iCrystals += m_oTower.m_oTally.m_iBonus;
    m_oRun.f_SetFlag(std::string(toms::key_prefix::g_pszTowerCleared) + m_oTower.m_oClimb.m_strChapter);
    m_oPl.m_iHp = f_EffectiveMaxHp();
    f_BattleEvent(toms::battle_event::g_pszClimbEnd, -1, -1, 1, m_oTower.m_oClimb.m_strChapter);
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    f_MarkProgressDirty();
    f_SaveCurrentRun();
}

// The menu's "give up" (docs/gameplay/30 §5): the climb ends where it is, everything found kept, full HP; the tally
// (marked given up), then the main screen.
void cGame::f_ClimbGiveUp() {
    if (!m_oTower.m_oClimb.m_bOn) return;
    if (m_oMenuState.m_bInGameMenuOpen) f_ClosePlayerMenu();
    if (m_oDlg.m_bInDialogue) m_oDlg.m_bInDialogue = false;
    f_FillTally(false);
    m_oTower.m_oTally.m_bGaveUp = true;
    m_oPl.m_iHp = f_EffectiveMaxHp();
    m_oTower.m_bNoStamina = false;
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    f_MarkProgressDirty();
    f_SaveCurrentRun();
}

void cGame::f_TallyContinue() {   // a death: the chapter's first floor again
    const std::string l_strCh = m_oTower.m_oClimb.m_strChapter;
    m_oTower.m_oTally = sTally{};
    f_StartClimb(l_strCh);
}

void cGame::f_TallyHome() {
    m_oTower.m_oTally = sTally{};
    m_oTower.m_oClimb = sClimb{};
    m_oTower.m_bNoStamina = false;
    f_OpenMainScreen();
    f_SaveCurrentRun();
}

// The stairs during a climb: up from the chapter's last floor clears it; never out of the chapter's floors.
bool cGame::f_ClimbStairs(const std::string& l_strTarget, bool l_bIsUp) {
    if (!m_oTower.m_oClimb.m_bOn || m_oTower.m_oClimb.m_vFloors.empty()) return false;
    if (l_bIsUp && m_strCurStage == m_oTower.m_oClimb.m_vFloors.back()) { f_ClimbCleared(); return true; }
    if (std::find(m_oTower.m_oClimb.m_vFloors.begin(), m_oTower.m_oClimb.m_vFloors.end(), l_strTarget) == m_oTower.m_oClimb.m_vFloors.end()) {
        m_vNotifications.push_back({m_oLocale.f_Tr(toms::TOWER_TEXT::g_pszChapterStart), 2500});
        m_oAudio.f_Play(toms::key::g_pszSfxDeny);
        return true;
    }
    return false;
}

void cGame::f_ClimbFightOver(bool l_bWon) {   // its numbers for the tally
    if (!m_oTower.m_oClimb.m_bOn) return;
    if (l_bWon) for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) if (!l_oF.m_bFled) m_oTower.m_oClimb.m_iMonsters++;
    m_oTower.m_oClimb.m_iBestCombo = std::max(m_oTower.m_oClimb.m_iBestCombo, m_oCs.m_iBestChain);
    m_oTower.m_oClimb.m_iDamage += m_oCs.m_iDamageTaken;
}

// ---- the main screen's buttons ----

void cGame::f_MainEvent(const std::string& l_strName, int l_iArg) {
    if (l_strName == toms::ui::g_pszTallyContinue) { if (m_oTower.m_oTally.m_bOpen && !m_oTower.m_oTally.m_bCleared && !m_oTower.m_oTally.m_bGaveUp) f_TallyContinue(); return; }
    if (l_strName == toms::ui::g_pszTallyHome) { if (m_oTower.m_oTally.m_bOpen) f_TallyHome(); return; }
    if (l_strName == toms::ui::g_pszStaminaWait) { m_oTower.m_bNoStamina = false; return; }
    if (l_strName == toms::ui::g_pszStaminaHome) { if (m_oTower.m_oClimb.m_bOn) f_TallyHome(); m_oTower.m_bNoStamina = false; return; }
    m_oMain.f_Event(l_strName, l_iArg, f_MainFrame());
}

// ---- the main screen as a node (docs/project/14_GAME_NODES.md) ----

void cGame::f_SetUpNodes() {
    m_oNodes.f_SetOnRelease([this] { if (m_upRes) m_upRes->f_ReleaseUnused(); });   // what no node holds any more
    m_oMain.f_SetOnAction([this](const toms::sMainAction& l_oA) { f_OnMainAction(l_oA); });
    m_oNodes.f_Open(m_oNodes.f_Root());
}

// Title, stage and battle are named in the tree; until their code moves into their nodes they follow the game's state.
void cGame::f_SyncNodes() {
    const bool l_bTitle = m_oTitle.f_IsOpen();
    if (l_bTitle != m_oTitleNode.f_Active()) { if (l_bTitle) m_oNodes.f_Open(m_oTitleNode); else m_oNodes.f_Close(m_oTitleNode); }
    const bool l_bStage = !l_bTitle && !f_MainOpen() && !m_oSt.m_strId.empty();
    const bool l_bBattle = l_bStage && m_oCs.m_bActive;
    if (l_bBattle && !m_oBattle.f_Active()) m_oNodes.f_Open(m_oBattle);
    else if (!l_bBattle && m_oBattle.f_Active()) m_oNodes.f_Close(m_oBattle);
    if (l_bStage && !m_oStage.f_Active()) m_oNodes.f_Open(m_oStage);
    else if (!l_bStage && m_oStage.f_Active()) m_oNodes.f_Close(m_oStage);
}

toms::sMainFrame cGame::f_MainFrame() const {
    toms::sMainFrame l_oF;
    l_oF.m_pRules = &m_oData.m_oTowerRules;
    l_oF.m_fnTr = [this](const char* l_pszKey) { return m_oLocale.f_Tr(l_pszKey); };
    l_oF.m_fnFloors = [this](const std::string& l_strOf) { return f_ChapterFloors(l_strOf); };
    l_oF.m_fnCleared = [this](const std::string& l_strId) { return f_ChapterCleared(l_strId); };
    l_oF.m_fnOpen = [this](const toms::sTowerChapter& l_oC) { return f_ChapterOpen(l_oC); };
    l_oF.m_fnChapterName = [this](const toms::sTowerChapter& l_oC) { return f_ChapterName(l_oC); };
    l_oF.m_bSmithOn = f_SmithOpen();
    l_oF.m_bShopOn = m_oShop.m_bStoreUnlocked;
    l_oF.m_iLv = m_oPl.m_iLv;
    l_oF.m_iHp = m_oPl.m_iHp;
    l_oF.m_iMaxHp = f_EffectiveMaxHp();
    l_oF.m_iAtk = f_EffectiveAtk();
    l_oF.m_iDef = f_EffectiveDef();
    l_oF.m_iGold = m_oPl.m_iGold;
    l_oF.m_iCrystals = m_oPl.m_iCrystals;
    l_oF.m_iStamina = m_oTower.m_oStamina.m_iNow;
    l_oF.m_iStaminaMax = m_oData.m_oTowerRules.m_oStamina.m_iMax;
    l_oF.m_iStaminaNextSec = m_oTower.m_oStamina.f_SecondsToNext(f_WallSeconds());
    if (m_oMain.f_Panel() == toms::eMainPanel::Village) l_oF.m_vVillageRows = f_VillageRows();   // only the panel shown
    if (m_oMain.f_Panel() == toms::eMainPanel::Smith) l_oF.m_vSmithRows = f_SmithRows();
    return l_oF;
}

void cGame::f_OnMainAction(const toms::sMainAction& l_oA) {
    switch (l_oA.m_eKind) {
        case toms::eMainAction::StartClimb: f_StartClimb(l_oA.m_strId); break;
        case toms::eMainAction::OpenBag:    f_OpenPlayerMenu((int)eMenuTab::Items); break;
        case toms::eMainAction::OpenQuests: f_OpenPlayerMenu((int)eMenuTab::Events); break;
        case toms::eMainAction::OpenShop:   f_OpenStore(); break;
        case toms::eMainAction::Village: {
            const std::vector<std::string> l_vIds = f_VillagePlaces();
            if (l_oA.m_iIndex >= 0 && l_oA.m_iIndex < (int)l_vIds.size()) f_ActivateHubLocation(l_vIds[(size_t)l_oA.m_iIndex]);
            break;
        }
        case toms::eMainAction::Upgrade: {
            const std::vector<std::string> l_vW = f_SmithWeapons();
            if (l_oA.m_iIndex >= 0 && l_oA.m_iIndex < (int)l_vW.size()) f_UpgradeWeapon(l_vW[(size_t)l_oA.m_iIndex]);
            break;
        }
        case toms::eMainAction::Notice: if (l_oA.m_pszKey) m_vNotifications.push_back({m_oLocale.f_Tr(l_oA.m_pszKey), l_oA.m_iMs}); break;
        case toms::eMainAction::Sound:  if (l_oA.m_pszKey) m_oAudio.f_Play(l_oA.m_pszKey); break;
    }
}

// ---- the smith (docs/gameplay/30) ----

bool cGame::f_SmithOpen() const { return m_oRun.f_Flag(toms::flag::g_pszSmithHome); }

std::vector<std::string> cGame::f_SmithWeapons() const {   // the weapon worn first, then the others owned
    std::vector<std::string> l_vOut;
    const std::string l_strWorn = m_oGear.f_WeaponKey();
    if (m_oData.m_mapEquipmentDefs.count(l_strWorn)) l_vOut.push_back(l_strWorn);
    for (const std::string& l_strId : m_oGear.f_Owned()) {
        const auto l_itE = m_oData.m_mapEquipmentDefs.find(l_strId);
        if (l_itE == m_oData.m_mapEquipmentDefs.end() || l_itE->second.m_eSlot != toms::eEquipmentSlot::Weapon) continue;
        if (std::find(l_vOut.begin(), l_vOut.end(), l_strId) == l_vOut.end()) l_vOut.push_back(l_strId);
    }
    return l_vOut;
}

std::string cGame::f_WeaponDisplayName(const std::string& l_strKey) const {
    return m_oData.m_mapEquipmentDefs.count(l_strKey) ? m_oItems.f_Name(l_strKey, m_oLocale) : m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszUnarmed);
}

// Raises the weapon one level: it must be ready (its EXP), and the gold and its family's materials are paid.
void cGame::f_UpgradeWeapon(const std::string& l_strKey) {
    const toms::cLocale& l_oL = m_oLocale;
    auto l_fnSay = [&](const std::string& l_strText) { m_vNotifications.push_back({l_strText, 2500}); };
    if (!f_SmithOpen()) { l_fnSay(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithLocked)); m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }
    const toms::sWeaponPlay& l_oWp = m_oTuning.m_oWeaponPlay.f_Get(l_strKey);
    const int l_iLv = m_oWeaponLevels.f_Level(l_strKey);
    if (toms::f_ExpToNextLevel(l_oWp, l_iLv) <= 0) { m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }   // the top level
    if (!m_oWeaponLevels.f_Ready(l_strKey, m_oTuning.m_oWeaponPlay.f_Get(l_strKey))) {
        const auto l_itE = m_oWeaponLevels.f_Exp().find(l_strKey);
        const int l_iDone = (l_itE == m_oWeaponLevels.f_Exp().end() ? 0 : l_itE->second) - toms::f_WeaponExpForLevel(l_oWp, l_iLv);
        l_fnSay(f_TrParam(f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithNeedExp), toms::field::g_pszN, std::to_string(std::max(0, l_iDone))),
                          toms::field::g_pszM, std::to_string(toms::f_ExpToNextLevel(l_oWp, l_iLv))));
        m_oAudio.f_Play(toms::key::g_pszSfxDeny);
        return;
    }
    const toms::sUpgradeCost l_oC = toms::f_UpgradeCost(m_oData.m_oUpgrade, l_strKey, l_iLv + 1);
    const toms::sUpgradeShort l_oS = toms::f_UpgradeShort(l_oC, m_oPl.m_iGold, m_oPl.m_vInv);
    if (l_oS.m_iGold > 0) {
        l_fnSay(f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithNoGold), toms::field::g_pszN, std::to_string(l_oS.m_iGold)));
        m_oAudio.f_Play(toms::key::g_pszSfxDeny);
        return;
    }
    if (!l_oS.m_vItems.empty()) {
        std::string l_strWhat;
        for (const auto& [l_strId, l_iN] : l_oS.m_vItems) l_strWhat += (l_strWhat.empty() ? "" : ", ") + m_oItems.f_Name(l_strId, m_oLocale) + " x" + std::to_string(l_iN);
        l_fnSay(f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithNoItems), toms::field::g_pszWhat, l_strWhat));
        m_oAudio.f_Play(toms::key::g_pszSfxDeny);
        return;
    }
    toms::f_PayUpgrade(l_oC, m_oPl.m_iGold, m_oPl.m_vInv);
    m_oWeaponLevels.f_Levels()[l_strKey] = l_iLv + 1;
    l_fnSay(f_TrParam(f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithDone), toms::field::g_pszName, f_WeaponDisplayName(l_strKey)), toms::field::g_pszN,
                      std::to_string(l_iLv + 1)));
    m_oAudio.f_Play(toms::key::g_pszSfxGetItem);
    f_MarkProgressDirty();
    f_SaveCurrentRun();
}

std::vector<std::string> cGame::f_VillagePlaces() const {
    std::vector<std::string> l_vIds;
    for (const auto& [l_strId, l_oD] : m_oData.m_mapHubDefs) if (l_oD.m_strUnlockFlag.empty() || m_oRun.f_Flag(l_oD.m_strUnlockFlag)) l_vIds.push_back(l_strId);
    return l_vIds;
}

// ---- the main screen, drawn ----

void cGame::f_FillMainUi(toms::sUiMain& l_oM) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oM.m_bTally = m_oTower.m_oTally.m_bOpen;
    l_oM.m_bNoStamina = m_oTower.m_bNoStamina && !m_oTower.m_oTally.m_bOpen;
    l_oM.m_bVisible = l_oM.m_bTally || l_oM.m_bNoStamina;
    m_oMain.f_BuildUi(f_MainFrame(), l_oM);   // the main screen itself: its node
    if (!l_oM.m_bVisible) return;
    const long long l_llNow = f_WallSeconds();
    const int l_iNext = m_oTower.m_oStamina.f_SecondsToNext(l_llNow);
    l_oM.m_strHomeLabel = l_oL.f_Tr(toms::TOWER_TEXT::g_pszHome);
    if (l_oM.m_bNoStamina) {
        l_oM.m_strNoStaminaText = f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszNoStamina), toms::field::g_pszTime, f_MinSec(l_iNext));
        l_oM.m_strWaitLabel = l_oL.f_Tr(toms::TOWER_TEXT::g_pszWait);
    }
    if (l_oM.m_bTally) {
        const sTally& l_oT = m_oTower.m_oTally;
        l_oM.m_bTallyCleared = l_oT.m_bCleared;
        l_oM.m_bTallyGaveUp = l_oT.m_bGaveUp;
        l_oM.m_strTallyTitle = l_oL.f_Tr(l_oT.m_bCleared ? toms::TOWER_TEXT::g_pszTallyCleared : l_oT.m_bGaveUp ? toms::TOWER_TEXT::g_pszTallyGaveUp
                                                                                                             : toms::TOWER_TEXT::g_pszTallyDied);
        l_oM.m_strTallyRank = l_oT.m_strRank;
        l_oM.m_strTallyScore = f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszTallyScore), toms::field::g_pszN, std::to_string(l_oT.m_iScore));
        auto l_fnRow = [&](const char* l_pszKey, const std::string& l_strV) { toms::sUiTowerRow l_oR; l_oR.m_strLabel = l_oL.f_Tr(l_pszKey); l_oR.m_strValue = l_strV; l_oM.m_vTallyRows.push_back(l_oR); };
        l_fnRow(toms::TOWER_TEXT::g_pszTallyFloors, std::to_string(l_oT.m_oStats.m_iFloors));
        l_fnRow(toms::TOWER_TEXT::g_pszTallyMonsters, std::to_string(l_oT.m_oStats.m_iMonsters));
        l_fnRow(toms::TOWER_TEXT::g_pszTallyCombo, std::to_string(l_oT.m_oStats.m_iBestCombo));
        l_fnRow(toms::TOWER_TEXT::g_pszTallyPerfects, std::to_string(l_oT.m_oStats.m_iPerfects));
        l_fnRow(toms::TOWER_TEXT::g_pszTallyDamage, std::to_string(l_oT.m_oStats.m_iDamageTaken));
        l_fnRow(toms::TOWER_TEXT::g_pszTallyTime, f_MinSec(l_oT.m_oStats.m_iSeconds));
        l_fnRow(toms::TOWER_TEXT::g_pszTallyGold, std::to_string(l_oT.m_iGold));
        l_fnRow(toms::TOWER_TEXT::g_pszTallyCrystals, std::to_string(l_oT.m_iCrystals));
        if (!l_oT.m_bCleared && !l_oT.m_bGaveUp)   // (given up: nothing lost)
            l_oM.m_strTallyNote = f_TrParam(f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszTallyLost), toms::field::g_pszGold, std::to_string(l_oT.m_iLostGold)),
                                            toms::field::g_pszCrystals, std::to_string(l_oT.m_iLostCrystals));
        else if (l_oT.m_iBonus > 0) l_oM.m_strTallyNote = f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszTallyBonus), toms::field::g_pszN, std::to_string(l_oT.m_iBonus));
        l_oM.m_strContinueLabel = l_oL.f_Tr(toms::TOWER_TEXT::g_pszContinue);
    }
}

// The village's places (the main screen's panel 3): their names, what they are
std::vector<toms::sUiTowerRow> cGame::f_VillageRows() const {
    const toms::cLocale& l_oL = m_oLocale;
    std::vector<toms::sUiTowerRow> l_vOut;
    for (const std::string& l_strId : f_VillagePlaces()) {
        const auto l_it = m_oData.m_mapHubDefs.find(l_strId);
        toms::sUiTowerRow l_oR;
        l_oR.m_strLabel = l_oL.f_Field(l_it->second.m_jName);
        l_oR.m_strSub = l_oL.f_Field(l_it->second.m_jDesc);
        l_vOut.push_back(l_oR);
    }
    return l_vOut;
}

// The smith's panel (docs/gameplay/30): each weapon, its next level's cost, or the EXP still missing
std::vector<toms::sUiTowerRow> cGame::f_SmithRows() const {
    const toms::cLocale& l_oL = m_oLocale;
    std::vector<toms::sUiTowerRow> l_vOut;
    for (const std::string& l_strKey : f_SmithWeapons()) {
        const toms::sWeaponPlay& l_oWp = m_oTuning.m_oWeaponPlay.f_Get(l_strKey);
        const int l_iLv = m_oWeaponLevels.f_Level(l_strKey), l_iNeed = toms::f_ExpToNextLevel(l_oWp, l_iLv);
        const std::string l_strName = f_WeaponDisplayName(l_strKey);
        toms::sUiTowerRow l_oR;
        if (l_iNeed <= 0) {
            l_oR.m_strLabel = f_TrParam(f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithMax), toms::field::g_pszName, l_strName), toms::field::g_pszN, std::to_string(l_iLv));
            l_oR.m_bEnabled = false;
            l_vOut.push_back(l_oR);
            continue;
        }
        l_oR.m_strLabel = f_TrParam(f_TrParam(f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithRow), toms::field::g_pszName, l_strName), toms::field::g_pszN,
                                              std::to_string(l_iLv)), toms::field::g_pszM, std::to_string(l_iLv + 1));
        if (!m_oWeaponLevels.f_Ready(l_strKey, m_oTuning.m_oWeaponPlay.f_Get(l_strKey))) {
            const auto l_itE = m_oWeaponLevels.f_Exp().find(l_strKey);
            const int l_iDone = (l_itE == m_oWeaponLevels.f_Exp().end() ? 0 : l_itE->second) - toms::f_WeaponExpForLevel(l_oWp, l_iLv);
            l_oR.m_strSub = f_TrParam(f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithNeedExp), toms::field::g_pszN, std::to_string(std::max(0, l_iDone))),
                                      toms::field::g_pszM, std::to_string(l_iNeed));
            l_oR.m_bEnabled = false;
        } else {
            const toms::sUpgradeCost l_oC = toms::f_UpgradeCost(m_oData.m_oUpgrade, l_strKey, l_iLv + 1);
            l_oR.m_strSub = f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithCost), toms::field::g_pszGold, std::to_string(l_oC.m_iGold));
            for (const auto& [l_strId, l_iN] : l_oC.m_vItems)
                l_oR.m_strSub += "  ·  " + f_TrParam(f_TrParam(f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithItem), toms::field::g_pszName, m_oItems.f_Name(l_strId, m_oLocale)),
                                                               toms::field::g_pszN, std::to_string(l_iN)), toms::field::g_pszM, std::to_string(toms::f_CountItem(m_oPl.m_vInv, l_strId)));
            l_oR.m_strState = toms::f_UpgradeShort(l_oC, m_oPl.m_iGold, m_oPl.m_vInv).f_None() ? toms::tower_state::g_pszNext : std::string();
        }
        l_vOut.push_back(l_oR);
    }
    return l_vOut;
}
