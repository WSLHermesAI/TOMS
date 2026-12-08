// game_ui_system_tower.cpp -- game_tower.cpp's code, part of cGameUi (see game_ui_system.h).
#include "game_ui_system.h"
#include "perf.h"   // toms::perf: the performance checker (F4)
#include "text_keys.h"     // toms::<GROUP>_TEXT: every line of text by its key
#include "field_keys.h"    // toms::field: every data field by its constant
#include "node.h"   // 2D scene-graph Node (parent/child + local/world transform)
#include "scene.h"  // render binding: GameObject / SpriteNode / TextNode / FullScreenSplash
#include "game_helpers.h"
#include "game_condition.h"   // GameConditionContext (condition.h adapter)
#include "renderer.h"   // Renderer = the bgfx renderer (src/game/compat/renderer.h), desktop and web
#include "event_bus.h"   // toms::EventBus — see Game::resolveCombatRound / Game::movePlayer
#include "condition.h"   // toms::evaluate / toms::ConditionContext — see GameConditionContext below
#include "story_controller.h" // toms::advanceStoryBeat / setStoryFlag / hasStoryFlag
#include "encounter.h"   // toms::resolveEncounterKind / toms::EncounterKind — see Game::movePlayer
#include "imgui.h"       // core ImGui API only -- the bgfx backend is src/engine/src/imgui_bgfx.*
#include <json.hpp>
#include <fstream>
#include <sstream>
#include <cstdio>
#include <ctime>
#include "ui_names.h"     // toms::ui: the names the .rml / .rcss files use
#include "res_keys.h"
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "game_internal.h"
#include "player_menu_rules.h"   // stacking, the grid cursor, dropping (unit-tested)
#include <algorithm>
#include "stair_links.h"   // toms::fillText
#include "story_actions.h"
#include "talk_system.h"
#include <functional>
#include "fog_seen.h"       // the floors' fog: their seen tiles in the save (docs/gameplay/28)
#include "game_names.h"    // toms::tower_state, toms::key_prefix, ... (no hard-coded name)
#include "ui_names.h"      // toms::ui: the main screen's events
#include "res_keys.h"      // toms::key, toms::pattern
#include <chrono>
#include <cmath>

// ---- from game_tower.cpp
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

   // name-ok: the stamina file in the save folder

// ---- the main screen ----

// ---- the main screen's buttons ----

// ---- the main screen as a node (docs/project/14_GAME_NODES.md) ----

// ---- the smith (docs/gameplay/30) ----

// ---- the main screen, drawn ----

void toms::cGameUi::f_MainEvent(const std::string& l_strName, int l_iArg) {
    if (l_strName == toms::ui::g_pszTallyContinue) { if (m_oTower.m_oTally.m_bOpen && !m_oTower.m_oTally.m_bCleared && !m_oTower.m_oTally.m_bGaveUp) m_oStory.f_TallyContinue(); return; }
    if (l_strName == toms::ui::g_pszTallyHome) { if (m_oTower.m_oTally.m_bOpen) m_oStory.f_TallyHome(); return; }
    if (l_strName == toms::ui::g_pszStaminaWait) { m_oTower.m_bNoStamina = false; return; }
    if (l_strName == toms::ui::g_pszStaminaHome) { if (m_oTower.m_oClimb.m_bOn) m_oStory.f_TallyHome(); m_oTower.m_bNoStamina = false; return; }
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
    l_oF.m_bSmithOn = m_oStory.f_SmithOpen();
    l_oF.m_bShopOn = m_oShop.m_bStoreUnlocked;
    l_oF.m_iLv = m_oPl.m_iLv;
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

void toms::cGameUi::f_OnMainAction(const toms::sMainAction& l_oA) {
    switch (l_oA.m_eKind) {
        case toms::eMainAction::StartClimb: m_oStory.f_StartClimb(l_oA.m_strId); break;
        case toms::eMainAction::OpenBag:    f_OpenPlayerMenu((int)eMenuTab::Items); break;
        case toms::eMainAction::OpenQuests: f_OpenPlayerMenu((int)eMenuTab::Events); break;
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
        case toms::eMainAction::Sound:  if (l_oA.m_pszKey) m_oAudio.f_Play(l_oA.m_pszKey); break;
    }
}

void toms::cGameUi::f_FillMainUi(toms::sUiMain& l_oM) const {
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

