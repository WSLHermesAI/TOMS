// main_screen.cpp -- the main screen (docs/gameplay/27 §6), part of cGameUi (game_ui_system.h).
#include "game_ui_system.h"

#include "Audio.h"
#include "dungeon_run.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "game_content.h"
#include "game_helpers.h"
#include "hero_progress.h"
#include "localization.h"
#include "main_screen_node.h"
#include "menu_state.h"
#include "overlays.h"
#include "player.h"
#include "player_stats.h"
#include "shop_state.h"
#include "story_system.h"
#include "town_view.h"
#include "event_bus.h"
#include "game_events.h"
#include "res_keys.h"
#include "work_names.h"
#include "town_work.h"
#include "text_keys.h"   // toms::<GROUP>_TEXT: every line of text by its key
#include "time_text.h"   // toms::f_MinSec
#include "tower_run.h"
#include "tower_state.h"
#include "ui_names.h"   // toms::ui: the names the .rml / .rcss files use
#include "ui_state.h"

#include <json.hpp>

#include <ctime>
#include <string>
#include <vector>

using namespace toms::game_detail;

namespace {
long long f_WallSeconds() { return (long long)std::time(nullptr); }
}  // namespace

// ---- the main screen, drawn ----

void toms::cGameUi::f_MainEvent(const std::string& l_strName, int l_iArg) {
    if (l_strName == toms::ui::g_pszTallyContinue) { if (m_oTower.m_oTally.m_bOpen && !m_oTower.m_oTally.m_bCleared && !m_oTower.m_oTally.m_bGaveUp) m_oStory.f_TallyContinue(); return; }
    if (l_strName == toms::ui::g_pszTallyHome) { if (m_oTower.m_oTally.m_bOpen) m_oStory.f_TallyHome(); return; }
    if (l_strName == toms::ui::g_pszStaminaWait) { m_oTower.m_bNoStamina = false; return; }
    if (l_strName == toms::ui::g_pszStaminaHome) { if (m_oTower.m_oClimb.m_bOn) m_oStory.f_TallyHome(); m_oTower.m_bNoStamina = false; return; }
    if (m_oOverlays.f_MainOpen() && m_oMain.f_Confirm().empty() && m_oMain.f_Panel() == toms::eMainPanel::None && m_oTown.f_Event(l_strName, l_iArg)) return;   // the 3D town (docs/gameplay/39)
    m_oMain.f_Event(l_strName, l_iArg, f_MainFrame());
}

toms::sMainFrame toms::cGameUi::f_MainFrame() const {
    toms::sMainFrame l_oF;
    l_oF.m_pRules = &m_oData.m_oTowerRules;
    l_oF.m_fnTr = [this](const char* l_pszKey) { return m_oLocale.f_Tr(l_pszKey); };
    l_oF.m_fnFloors = [this](const std::string& l_strOf) { return m_oStory.f_ChapterFloors(l_strOf); };
    l_oF.m_fnCleared = [this](const std::string& l_strId) { return m_oStory.f_ChapterCleared(l_strId); };
    l_oF.m_fnOpen = [this](const toms::sTowerChapter& l_oC) { return m_oStory.f_ChapterOpen(l_oC); };
    l_oF.m_fnChapterName = [this](const toms::sTowerChapter& l_oC) { return m_oStory.f_ChapterName(l_oC); };
    l_oF.m_fnStart = [this](const toms::sTowerChapter& l_oC) { return m_oStory.f_ClimbChoice(l_oC); };
    l_oF.m_fnRuin = [this](const std::string& l_strAct) { return m_oTown.f_RuinOf(l_strAct) != nullptr; };
    l_oF.m_bSmithOn = m_oStory.f_SmithOpen();
    l_oF.m_bShopOn = m_oShop.m_bStoreUnlocked;
    l_oF.m_iDungeonBest = m_oDungeon.f_Best();
    l_oF.m_iLv = m_oPl.m_iLv;
    l_oF.m_iMaxLv = m_oStats.f_LevelUp().m_iMaxLevel;
    l_oF.m_iHp = m_oPl.m_iHp;
    l_oF.m_iMaxHp = m_oProgress.f_EffectiveMaxHp();
    l_oF.m_iAtk = m_oProgress.f_EffectiveAtk();
    l_oF.m_iDef = m_oProgress.f_EffectiveDef();
    l_oF.m_iGold = m_oPl.m_iGold;
    l_oF.m_iCrystals = m_oPl.m_iCrystals;
    l_oF.m_iStamina = m_oTower.m_oStamina.m_iNow;
    l_oF.m_iStaminaMax = m_oData.m_oTowerRules.m_oStamina.m_iMax;
    l_oF.m_iStaminaNextSec = m_oTower.m_oStamina.f_SecondsToNext(f_WallSeconds());
    if (m_oMain.f_Panel() == toms::eMainPanel::Village) l_oF.m_vVillageRows = m_oStory.f_VillageRows();   // only the panel shown
    if (m_oMain.f_Panel() == toms::eMainPanel::Smith) l_oF.m_vSmithRows = m_oStory.f_SmithRows();
    return l_oF;
}

bool toms::cGameUi::f_SayRuin(const std::string& l_strAct) {
    const nlohmann::json* l_pPlot = m_oTown.f_RuinOf(l_strAct);
    if (!l_pPlot) return false;
    m_oAudio.f_Play(toms::key::g_pszSfxDeny);
    m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::WORK_TEXT::g_pszRuinTitle),
                                     m_oWork.f_RuinText(m_oLocale.f_Tr(l_pPlot->value(toms::field::g_pszName, std::string()).c_str()), l_pPlot->value(toms::field::g_pszBuildQuest, std::string()))});
    return true;
}

void toms::cGameUi::f_OpenSmith() {
    const bool l_bOpen = m_oStory.f_SmithOpen();
    if (l_bOpen && f_SayRuin(toms::ui::g_pszMainSmith)) return;
    if (m_oOverlays.f_MainOpen() && l_bOpen) { m_oMain.f_ShowPanel(toms::eMainPanel::Smith); m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick); }
    else m_vNotifications.push_back({m_oLocale.f_Tr(l_bOpen ? toms::TOWER_TEXT::g_pszSmithGoMain : toms::TOWER_TEXT::g_pszSmithLocked), 2500});
}

void toms::cGameUi::f_OnMainAction(const toms::sMainAction& l_oA) {
    switch (l_oA.m_eKind) {
        case toms::eMainAction::StartClimb: m_oStory.f_StartClimb(l_oA.m_strId, 0, l_oA.m_iIndex == 1); break;
        case toms::eMainAction::OpenBag:    f_OpenPlayerMenu((int)eMenuTab::Items); break;
        case toms::eMainAction::OpenQuests: m_oWork.f_Open(m_oTown.f_IsOpen() ? 0 : 1); break;   // the board: the town's tab in the town, else the first tower's
        case toms::eMainAction::OpenShop:   f_OpenStore(); break;
        case toms::eMainAction::Village: {
            const std::vector<std::string> l_vIds = m_oStory.f_VillagePlaces();
            if (l_oA.m_iIndex >= 0 && l_oA.m_iIndex < (int)l_vIds.size()) m_oStory.f_ActivateHubLocation(l_vIds[(size_t)l_oA.m_iIndex]);
            break;
        }
        case toms::eMainAction::Upgrade: {
            const std::vector<std::string> l_vW = m_oStory.f_SmithWeapons();
            if (l_oA.m_iIndex >= 0 && l_oA.m_iIndex < (int)l_vW.size()) m_oStory.f_UpgradeWeapon(l_vW[(size_t)l_oA.m_iIndex]);
            break;
        }
        case toms::eMainAction::Notice: if (l_oA.m_pszKey) m_vNotifications.push_back({m_oLocale.f_Tr(l_oA.m_pszKey), l_oA.m_iMs}); break;
        case toms::eMainAction::Ruin:   f_SayRuin(l_oA.m_strId); break;
        case toms::eMainAction::Sound:  if (l_oA.m_pszKey) m_oAudio.f_Play(l_oA.m_pszKey); break;
    }
}

void toms::cGameUi::f_FillMainUi(toms::sUiMain& l_oM) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oM.m_bTally = m_oTower.m_oTally.m_bOpen;
    l_oM.m_bNoStamina = m_oTower.m_bNoStamina && !m_oTower.m_oTally.m_bOpen;
    l_oM.m_bVisible = l_oM.m_bTally || l_oM.m_bNoStamina;
    m_oMain.f_BuildUi(f_MainFrame(), l_oM);   // the main screen itself: its node
    if (l_oM.m_bHome) m_oTown.f_FillUi(l_oM);
    if (!l_oM.m_bVisible) return;
    const long long l_llNow = f_WallSeconds();
    const int l_iNext = m_oTower.m_oStamina.f_SecondsToNext(l_llNow);
    l_oM.m_strHomeLabel = l_oL.f_Tr(m_oTower.m_oTally.m_bGaveUp && m_oTown.f_Has() && !m_oTown.f_Locked() ? toms::MENU_TEXT::g_pszGiveUp : toms::TOWER_TEXT::g_pszHome);
    if (l_oM.m_bNoStamina) {
        l_oM.m_strNoStaminaText = f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszNoStamina), toms::field::g_pszTime, toms::f_MinSec(l_iNext));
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
        l_fnRow(toms::TOWER_TEXT::g_pszTallyTime, toms::f_MinSec(l_oT.m_oStats.m_iSeconds));
        l_fnRow(toms::TOWER_TEXT::g_pszTallyGold, std::to_string(l_oT.m_iGold));
        l_fnRow(toms::TOWER_TEXT::g_pszTallyCrystals, std::to_string(l_oT.m_iCrystals));
        if (!l_oT.m_bCleared && !l_oT.m_bGaveUp)   // (given up: nothing lost)
            l_oM.m_strTallyNote = f_TrParam(f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszTallyLost), toms::field::g_pszGold, std::to_string(l_oT.m_iLostGold)),
                                            toms::field::g_pszCrystals, std::to_string(l_oT.m_iLostCrystals));
        else if (l_oT.m_iBonus > 0) l_oM.m_strTallyNote = f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszTallyBonus), toms::field::g_pszN, std::to_string(l_oT.m_iBonus));
        l_oM.m_strContinueLabel = l_oL.f_Tr(toms::TOWER_TEXT::g_pszContinue);
    }
}
