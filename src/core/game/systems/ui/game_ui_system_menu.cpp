// game_ui_system_menu.cpp -- game_player_menu.cpp's code, part of cGameUi (see game_ui_system.h).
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

// ---- from game_player_menu.cpp
using namespace toms::game_detail;

namespace {

int f_ClampSel(int l_iSel, int l_iN) { return l_iN <= 0 ? 0 : std::max(0, std::min(l_iSel, l_iN - 1)); }

}  // namespace
using toms::f_GridMove;

// ---------- opening, closing, tabs ----------

// ---------- the Items and Equipment grids ----------

static bool f_Worn(const toms::sEquippedSet& l_oEq, const std::string& l_strId) {
    return !l_strId.empty() && (l_strId == l_oEq.m_strWeaponId || l_strId == l_oEq.m_strArmorId || l_strId == l_oEq.m_strTalentId);
}

// ---------- the Events tab ----------

// The event ids a `requires` waits for: runFlagSet "event_<id>" (set when an event fires) or eventDone "<id>".
static void f_EventsWaitedFor(const nlohmann::json& l_jJ, std::vector<std::string>& l_vOut) {
    if (l_jJ.is_array()) { for (const auto& l_jX : l_jJ) f_EventsWaitedFor(l_jX, l_vOut); return; }
    if (!l_jJ.is_object()) return;
    for (const char* l_pszGroup : {toms::field::g_pszAll, toms::field::g_pszAny, toms::field::g_pszNot})
        if (l_jJ.contains(l_pszGroup)) f_EventsWaitedFor(l_jJ[l_pszGroup], l_vOut);
    const std::string l_strFlag = l_jJ.value(toms::field::g_pszFlag, std::string());
    if (l_jJ.value(toms::field::g_pszType, std::string()) == "runFlagSet" && l_strFlag.rfind(toms::key_prefix::g_pszEvent, 0) == 0) l_vOut.push_back(l_strFlag.substr(6));
    if (l_jJ.contains(toms::field::g_pszEventDone) && l_jJ[toms::field::g_pszEventDone].is_string()) l_vOut.push_back(l_jJ[toms::field::g_pszEventDone].get<std::string>());
}

// ---------- keyboard ----------

// ---------- mouse / touch (the pm_* buttons of player.rml) ----------

// ---------- the UI ----------

// ---------- Save / Load (saveload.rml) ----------
// Its own screen over the menu: a Save tab and a Load tab over the same slot cards. Choosing a slot only
// opens a confirmation; nothing is written or loaded until the player says yes. Saving into a slot makes
// it the run's slot (autosave writes there from then on), as loading one does.

void toms::cGameUi::f_OpenPlayerMenu(int l_iTab) {
    if (!m_oMenuState.m_bInGameMenuOpen) {
        m_oMenuState.m_bInGameMenuOpen = true;
        m_oMenuState.m_eInGameMenuPage = eInGameMenuPage::Main;
        m_oMenuState.m_iInGameMenuSel = 0;
        m_oMenuState.m_bInGameLangConfirmOpen = false;
        m_oMenuState.m_bDropConfirmOpen = false;
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    }
    if (l_iTab >= 0 && l_iTab < m_iMenuTabs) { m_oMenuState.m_eMenuTab = (eMenuTab)l_iTab; m_oMenuState.m_bSaveLoadOpen = m_oMenuState.m_bSaveLoadConfirm = false; }
    f_PlayerMenuTab(0);   // marks the tab's news as seen
}

void toms::cGameUi::f_ClosePlayerMenu() {
    if (!m_oMenuState.m_bInGameMenuOpen) return;
    m_oMenuState.m_bInGameMenuOpen = false;
    m_oMenuState.m_bSaveLoadOpen = m_oMenuState.m_bSaveLoadConfirm = false;
    m_oMenuState.m_eInGameMenuPage = eInGameMenuPage::Main;
    m_oMenuState.m_bInGameLangConfirmOpen = false;
    m_oMenuState.m_bDropConfirmOpen = false;
    m_oStats.f_Draft().clear();   // points not confirmed are not kept
    m_oAudio.f_Play(toms::key::g_pszSfxCloseUi);
}

void toms::cGameUi::f_ToggleInventory() {
    if (m_oMenuState.m_bInGameMenuOpen && m_oMenuState.m_eMenuTab == eMenuTab::Items) { f_ClosePlayerMenu(); return; }
    if (m_oMenuState.m_bInGameMenuOpen) { m_oMenuState.m_eMenuTab = eMenuTab::Items; m_oMenuState.m_bSaveLoadOpen = m_oMenuState.m_bSaveLoadConfirm = false; f_PlayerMenuTab(0); return; }
    if (m_oOverlays.f_ModalActive()) return;
    m_oMover.f_Cancel();
    f_OpenPlayerMenu((int)eMenuTab::Items);
}

void toms::cGameUi::f_PlayerMenuTab(int l_iDelta) {
    if (!m_oMenuState.m_bInGameMenuOpen) return;
    if (m_oMenuState.m_bSaveLoadOpen) {   // Q / E / Tab: Save <-> Load
        const int l_iModes = m_oFileGate.f_DebugOn(toms::field::g_pszSaveDebugTab) ? 3 : 2;   // Save, Load (, Debug: debug.json)
        if (l_iDelta != 0 && !m_oMenuState.m_bSaveLoadConfirm) {
            m_oMenuState.m_iSaveLoadMode = ((m_oMenuState.m_iSaveLoadMode + l_iDelta) % l_iModes + l_iModes) % l_iModes;
            m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        }
        return;
    }
    if (l_iDelta != 0) {
        m_oMenuState.m_eMenuTab = (eMenuTab)((((int)m_oMenuState.m_eMenuTab + l_iDelta) % m_iMenuTabs + m_iMenuTabs) % m_iMenuTabs);
        m_oMenuState.m_bDropConfirmOpen = false;
        m_oMenuState.m_bInGameLangConfirmOpen = false;
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    }
    if (m_oMenuState.m_eMenuTab == eMenuTab::Gear) m_oMenuState.m_bNewsGear = false;
    if (m_oMenuState.m_eMenuTab == eMenuTab::Events) m_oMenuState.m_bNewsEvents = false;
    if (m_oMenuState.m_eMenuTab == eMenuTab::Cards) m_oMenuState.m_bNewsCards = false;
}

std::vector<cGame::sItemCell> toms::cGameUi::f_ItemCells() const {
    std::vector<sItemCell> l_vOut;
    const bool l_bAll = m_oMenuState.m_iItemFilter == 0;
    if (l_bAll || m_oMenuState.m_iItemFilter == 1)                       // the backpack, copies stacked
        for (const toms::sStackedItem& l_oS : toms::f_StackItems(m_oPl.m_vInv)) l_vOut.push_back({sItemCell::Inv, l_oS.m_strId, l_oS.m_iCount});
    if (l_bAll || m_oMenuState.m_iItemFilter == 3) {                     // keys are counters on the player, not backpack items
        const std::pair<const char*, int> l_arrKeys[] = {{toms::field::g_pszKeyYellow, m_oPl.m_iKeyYellow}, {toms::field::g_pszKeyBlue, m_oPl.m_iKeyBlue}, {toms::field::g_pszKeyRed, m_oPl.m_iKeyRed}};
        for (const auto& l_pairK : l_arrKeys)
            if (l_pairK.second > 0) l_vOut.push_back({sItemCell::Key, l_pairK.first, l_pairK.second});
    }
    if (l_bAll || m_oMenuState.m_iItemFilter == 2)                       // owned weapons, armor, talents
        for (const std::string& l_strId : m_oGear.f_Owned()) l_vOut.push_back({sItemCell::Gear, l_strId, 1});
    return l_vOut;
}

std::vector<std::string> toms::cGameUi::f_GearCells() const {
    const toms::eEquipmentSlot l_eWant = m_oMenuState.m_iGearSlot == 0 ? toms::eEquipmentSlot::Weapon : m_oMenuState.m_iGearSlot == 1 ? toms::eEquipmentSlot::Armor : toms::eEquipmentSlot::Talent;
    std::vector<std::string> l_vOut;
    for (const std::string& l_strId : m_oGear.f_Owned()) {
        auto l_itIt = m_oData.m_mapEquipmentDefs.find(l_strId);
        if (l_itIt != m_oData.m_mapEquipmentDefs.end() && l_itIt->second.m_eSlot == l_eWant) l_vOut.push_back(l_strId);
    }
    return l_vOut;
}

std::vector<cGame::sItemButton> toms::cGameUi::f_ItemButtons(const sItemCell& l_oC) const {
    std::vector<sItemButton> l_vOut;
    const bool l_bImportant = m_oItems.f_Important(l_oC.m_strId) || l_oC.m_eKind == sItemCell::Key;
    if (l_oC.m_eKind == sItemCell::Inv) {
        // a story item (a gate's key) has nothing to use: using it would only lose it
        // (a material or junk neither: the smith or the store takes it; docs/gameplay/30)
        const std::string l_strType = m_oItems.f_Type(l_oC.m_strId);
        l_vOut.push_back({eItemAction::Use, l_strType != toms::item_type::g_pszStory && l_strType != toms::item_type::g_pszMaterial && l_strType != toms::item_type::g_pszJunk});
        l_vOut.push_back({eItemAction::Drop, toms::f_CanDrop(l_bImportant, false)});
    } else if (l_oC.m_eKind == sItemCell::Key) {
        l_vOut.push_back({eItemAction::Drop, false});
    } else {
        const bool l_bIsWorn = f_Worn(m_oGear.f_Equipped(), l_oC.m_strId);
        auto l_itIt = m_oData.m_mapEquipmentDefs.find(l_oC.m_strId);
        const bool l_bWeapon = l_itIt != m_oData.m_mapEquipmentDefs.end() && l_itIt->second.m_eSlot == toms::eEquipmentSlot::Weapon;
        if (!l_bIsWorn) l_vOut.push_back({eItemAction::Equip, true});
        else if (!l_bWeapon) l_vOut.push_back({eItemAction::Unequip, true});   // a weapon is swapped, never taken off
        l_vOut.push_back({eItemAction::Drop, toms::f_CanDrop(l_bImportant, l_bIsWorn)});
    }
    return l_vOut;
}

void toms::cGameUi::f_RunItemAction(const sItemCell& l_oC, eItemAction l_eA) {
    switch (l_eA) {
        case eItemAction::Use: {
            // The last copy goes, so the stack keeps its place in the grid (cells follow first pickups).
            auto l_itIt = std::find(m_oPl.m_vInv.rbegin(), m_oPl.m_vInv.rend(), l_oC.m_strId);
            if (l_itIt == m_oPl.m_vInv.rend()) return;
            m_oPl.m_vInv.erase(std::next(l_itIt).base());
            const std::string l_strStage = m_strCurStage;
            m_oStory.f_ApplyItem(l_oC.m_strId);
            m_oBus.f_Publish(toms::sProgressChanged{});
            if (m_strCurStage != l_strStage) f_ClosePlayerMenu();   // a scroll took the player to another floor
            break;
        }
        case eItemAction::Equip:
            m_oProgress.f_EquipGear(l_oC.m_strId);
            m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
            break;
        case eItemAction::Unequip: {
            if (m_oGear.f_Equipped().m_strArmorId == l_oC.m_strId) m_oGear.f_Equipped().m_strArmorId.clear();
            if (m_oGear.f_Equipped().m_strTalentId == l_oC.m_strId) m_oGear.f_Equipped().m_strTalentId.clear();
            m_oBus.f_Publish(toms::sProgressChanged{});
            m_oAudio.f_Play(toms::key::g_pszSfxCloseUi);
            break;
        }
        case eItemAction::Drop: {
            if (l_oC.m_eKind == sItemCell::Inv) {
                auto l_itIt = std::find(m_oPl.m_vInv.rbegin(), m_oPl.m_vInv.rend(), l_oC.m_strId);
                if (l_itIt != m_oPl.m_vInv.rend()) m_oPl.m_vInv.erase(std::next(l_itIt).base());
            } else if (l_oC.m_eKind == sItemCell::Gear && !f_Worn(m_oGear.f_Equipped(), l_oC.m_strId)) {
                m_oGear.f_Owned().erase(std::remove(m_oGear.f_Owned().begin(), m_oGear.f_Owned().end(), l_oC.m_strId), m_oGear.f_Owned().end());
            }
            m_oBus.f_Publish(toms::sProgressChanged{});
            m_oAudio.f_Play(toms::key::g_pszSfxCloseUi);
            break;
        }
    }
}

std::vector<cGame::sLogEntry> toms::cGameUi::f_EventLog(bool l_bAll) const {
    std::vector<sLogEntry> l_vOpen, l_vDone;
    auto l_fnText = [&](const std::string& l_strKey) {
        const std::string l_strT = m_oLocale.f_Tr(l_strKey);
        return l_strT == l_strKey ? std::string() : l_strT;
    };
    // Chapters: listed once the player has set foot in one of their floors; finished when their last
    // floor (the boss floor) is cleared -- the chapters' exitConditions, `stageCleared <boss floor>`.
    if (f_FloorMode()) {
        const std::string l_strHere = m_oTravel.m_strCurFloorId.empty() ? m_oRun.f_Floor() : m_oTravel.m_strCurFloorId;
        std::vector<std::string> l_vActs;
        for (const toms::sFloorInfo& l_oF : m_oFloors.f_All())
            if (std::find(l_vActs.begin(), l_vActs.end(), l_oF.m_strAct) == l_vActs.end()) l_vActs.push_back(l_oF.m_strAct);
        for (const std::string& l_strAct : l_vActs) {
            bool l_bReached = false;
            std::string l_strLast, l_strKey;
            for (const toms::sFloorInfo& l_oF : m_oFloors.f_All()) {
                if (l_oF.m_strAct != l_strAct) continue;
                l_strLast = l_oF.m_strId; l_strKey = l_oF.m_strActKey;
                if (l_oF.m_strId == l_strHere || m_oRun.f_FloorCleared(l_oF.m_strId)) l_bReached = true;
            }
            if (!l_bReached) continue;
            sLogEntry l_oE;
            l_oE.m_iKind = 0;
            l_oE.m_strId = l_strAct;
            l_oE.m_strTitle = l_fnText(toms::key_prefix::g_pszStory + l_strKey + ".title");
            if (l_oE.m_strTitle.empty()) l_oE.m_strTitle = l_strAct;
            l_oE.m_strDesc = l_fnText(toms::key_prefix::g_pszStory + l_strKey + ".desc");
            l_oE.m_bDone = m_oRun.f_FloorCleared(l_strLast);
            (l_oE.m_bDone ? l_vDone : l_vOpen).push_back(l_oE);
        }
        std::reverse(l_vDone.begin(), l_vDone.end());   // the newest finished chapter first
    }
    // Story events: listed once started (met), finished once fired; only those whose kind (or own record)
    // is "inLog" and that have a pool record.
    auto l_fnEventName = [&](const std::string& l_strId) {
        auto l_itD = m_oData.m_mapEventDefs.find(l_strId);
        if (l_itD != m_oData.m_mapEventDefs.end() && !l_itD->second.m_strStairsFrom.empty())   // Q7: "Go to the stairs on floor 3"
            return toms::f_FillText(m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszGoTitle), {{toms::field::g_pszFrom, toms::f_FloorLabel(l_itD->second.m_strStairsFrom)},
                                                                  {toms::field::g_pszTo, toms::f_FloorLabel(l_itD->second.m_strStairsTo)}});
        std::string l_strT = l_itD == m_oData.m_mapEventDefs.end() ? std::string() : l_fnText(l_itD->second.m_strTitleKey);
        return l_strT.empty() ? l_strId : l_strT;
    };
    auto l_fnConnectedNames = [&](const std::vector<std::string>& l_vIds) {
        std::vector<std::string> l_vOut;
        for (const std::string& l_strC : l_vIds) {
            if (!m_oRun.f_EventStarted(l_strC)) l_vOut.push_back(m_oLocale.f_Tr(toms::EVENTS_TEXT::g_pszUnknown));   // not met yet: no spoilers
            else l_vOut.push_back(l_fnEventName(l_strC) + (m_oRun.f_EventFinished(l_strC) ? "  ✓" : ""));
        }
        return l_vOut;
    };
    for (sLogEntry& l_oE : l_vOpen) if (l_oE.m_iKind == 0) l_oE.m_vConnected = l_fnConnectedNames(m_oData.m_mapChapterEvents.count(l_oE.m_strId) ? m_oData.m_mapChapterEvents.at(l_oE.m_strId) : std::vector<std::string>{});
    for (sLogEntry& l_oE : l_vDone) if (l_oE.m_iKind == 0) l_oE.m_vConnected = l_fnConnectedNames(m_oData.m_mapChapterEvents.count(l_oE.m_strId) ? m_oData.m_mapChapterEvents.at(l_oE.m_strId) : std::vector<std::string>{});
    std::vector<sLogEntry> l_vEventsDone;
    auto l_fnEventEntry = [&](const std::string& l_strId, bool l_bIsDone) {
        sLogEntry l_oE;
        l_oE.m_iKind = 2;
        l_oE.m_strId = l_strId;
        l_oE.m_strTitle = l_fnEventName(l_strId);
        const sEventDef& l_oDef = m_oData.m_mapEventDefs.at(l_strId);
        if (!l_oDef.m_strStairsFrom.empty()) {
            l_oE.m_strDesc = toms::f_FillText(m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszGoDesc), {{toms::field::g_pszFrom, toms::f_FloorLabel(l_oDef.m_strStairsFrom)},
                                                                   {toms::field::g_pszTo, toms::f_FloorLabel(l_oDef.m_strStairsTo)}});
            // W38: where they are -- on this floor the arrow marks them; elsewhere, the floor and the spot
            if (!l_bIsDone) {
                const auto l_itSpot = m_oTravel.m_mapStairSpots.find(l_oDef.m_strStairsFrom + ">" + l_oDef.m_strStairsTo);
                if (l_oDef.m_strStairsFrom == m_oSt.m_strId) l_oE.m_strDesc += " " + m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszGoHere);
                else if (l_itSpot != m_oTravel.m_mapStairSpots.end())
                    l_oE.m_strDesc += " " + toms::f_FillText(m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszGoWhere), {{toms::field::g_pszFrom, toms::f_FloorLabel(l_oDef.m_strStairsFrom)},
                                                                                {toms::field::g_pszX, std::to_string(l_itSpot->second.first)},
                                                                                {toms::field::g_pszY, std::to_string(l_itSpot->second.second)}});
                else
                    l_oE.m_strDesc += " " + toms::f_FillText(m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszGoFloor), {{toms::field::g_pszFrom, toms::f_FloorLabel(l_oDef.m_strStairsFrom)}});
            }
        } else
            l_oE.m_strDesc = l_fnText(l_oDef.m_strDescKey);
        // Q7: an event that opens stairs says so in its description.
        if (auto l_itU = m_oData.m_mapStairUnlocks.find(l_strId); l_itU != m_oData.m_mapStairUnlocks.end())
            for (const sStairUnlock& l_oS : l_itU->second)
            {
                l_oE.m_strDesc += (l_oE.m_strDesc.empty() ? "" : " ") +
                          toms::f_FillText(m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszUnlocks), {{toms::field::g_pszFrom, toms::f_FloorLabel(l_oS.m_strFloor)}, {toms::field::g_pszTo, toms::f_FloorLabel(l_oS.m_strTo)}});
                // W38: a stair that waits for several events says how many are done
                if (const toms::sStairLink* l_pLink = m_oFloorRules.f_FindStair(l_oS.m_strFloor, l_oS.m_strTo); l_pLink && l_pLink->m_vUnlockEvents.size() > 1) {
                    int l_iDone = 0;
                    for (const std::string& l_strEv : l_pLink->m_vUnlockEvents) if (m_oRun.f_EventFinished(l_strEv)) l_iDone++;
                    l_oE.m_strDesc += " " + toms::f_FillText(m_oLocale.f_Tr(toms::STAIRS_TEXT::g_pszUnlocksCount), {{toms::field::g_pszDone, std::to_string(l_iDone)},
                                                                                       {toms::field::g_pszAll, std::to_string(l_pLink->m_vUnlockEvents.size())}});
                }
            }
        l_oE.m_bDone = l_bIsDone;
        l_oE.m_vConnected = l_fnConnectedNames(f_ConnectedEvents(l_strId));
        return l_oE;
    };
    for (const std::string& l_strId : m_oRun.f_EventsStarted()) {
        auto l_itD = m_oData.m_mapEventDefs.find(l_strId);
        if (l_itD == m_oData.m_mapEventDefs.end() || !l_itD->second.m_bInLog || m_oRun.f_EventFinished(l_strId)) continue;
        l_vOpen.push_back(l_fnEventEntry(l_strId, false));
    }
    const auto& l_vFin = m_oRun.f_EventsFinished();
    for (auto l_itIt = l_vFin.rbegin(); l_itIt != l_vFin.rend(); ++l_itIt) {   // the newest first
        auto l_itD = m_oData.m_mapEventDefs.find(*l_itIt);
        if (l_itD != m_oData.m_mapEventDefs.end() && l_itD->second.m_bInLog) l_vEventsDone.push_back(l_fnEventEntry(*l_itIt, true));
    }
    // Missions: listed once accepted; finished once the reward is claimed.
    for (const auto& [l_strId, l_oT] : m_mapMissionTrackers) {
        if (l_oT.m_eState != toms::eMissionState::Active && l_oT.m_eState != toms::eMissionState::Completed &&
            l_oT.m_eState != toms::eMissionState::Claimed) continue;
        sLogEntry l_oE;
        l_oE.m_iKind = 1;
        l_oE.m_strId = l_strId;
        l_oE.m_strTitle = l_fnText(toms::key_prefix::g_pszMission + l_strId + ".title");
        if (l_oE.m_strTitle.empty()) l_oE.m_strTitle = l_strId;
        l_oE.m_strDesc = l_fnText(toms::key_prefix::g_pszMission + l_strId + ".desc");
        l_oE.m_bDone = l_oT.m_eState == toms::eMissionState::Claimed;
        (l_oE.m_bDone ? l_vDone : l_vOpen).push_back(l_oE);
    }
    l_vDone.insert(l_vDone.end(), l_vEventsDone.begin(), l_vEventsDone.end());
    if (l_bAll) l_vOpen.insert(l_vOpen.end(), l_vDone.begin(), l_vDone.end());
    return l_vOpen;
}

// f_EventLog's entries counted, the same ones by the same rules, with none of their texts made.
size_t toms::cGameUi::f_EventLogSignature() const {
    size_t l_nSig = 0;
    if (f_FloorMode()) {   // the chapters reached; finished when their last floor is cleared
        const std::string l_strHere = m_oTravel.m_strCurFloorId.empty() ? m_oRun.f_Floor() : m_oTravel.m_strCurFloorId;
        std::vector<std::string> l_vActs;
        for (const toms::sFloorInfo& l_oF : m_oFloors.f_All())
            if (std::find(l_vActs.begin(), l_vActs.end(), l_oF.m_strAct) == l_vActs.end()) l_vActs.push_back(l_oF.m_strAct);
        for (const std::string& l_strAct : l_vActs) {
            bool l_bReached = false;
            std::string l_strLast;
            for (const toms::sFloorInfo& l_oF : m_oFloors.f_All()) {
                if (l_oF.m_strAct != l_strAct) continue;
                l_strLast = l_oF.m_strId;
                if (l_oF.m_strId == l_strHere || m_oRun.f_FloorCleared(l_oF.m_strId)) l_bReached = true;
            }
            if (l_bReached) l_nSig += m_oRun.f_FloorCleared(l_strLast) ? 1000 : 1;
        }
    }
    for (const std::string& l_strId : m_oRun.f_EventsStarted()) {   // the story events in the log, open
        auto l_itD = m_oData.m_mapEventDefs.find(l_strId);
        if (l_itD != m_oData.m_mapEventDefs.end() && l_itD->second.m_bInLog && !m_oRun.f_EventFinished(l_strId)) l_nSig += 1;
    }
    for (const std::string& l_strId : m_oRun.f_EventsFinished()) {   // ... and finished
        auto l_itD = m_oData.m_mapEventDefs.find(l_strId);
        if (l_itD != m_oData.m_mapEventDefs.end() && l_itD->second.m_bInLog) l_nSig += 1000;
    }
    for (const auto& [l_strId, l_oT] : m_mapMissionTrackers) {   // the missions taken, finished once claimed
        if (l_oT.m_eState == toms::eMissionState::Claimed) l_nSig += 1000;
        else if (l_oT.m_eState == toms::eMissionState::Active || l_oT.m_eState == toms::eMissionState::Completed) l_nSig += 1;
    }
    return l_nSig;
}

std::vector<std::string> toms::cGameUi::f_ConnectedEvents(const std::string& l_strEventId) const {
    std::vector<std::string> l_vOut;
    auto l_fnAdd = [&](const std::string& l_strId) {
        if (!l_strId.empty() && l_strId != l_strEventId && m_oData.m_mapEventDefs.count(l_strId) && std::find(l_vOut.begin(), l_vOut.end(), l_strId) == l_vOut.end()) l_vOut.push_back(l_strId);
    };
    auto l_itSelf = m_oData.m_mapEventDefs.find(l_strEventId);
    if (l_itSelf != m_oData.m_mapEventDefs.end()) {
        for (const std::string& l_strN : l_itSelf->second.m_vNext) l_fnAdd(l_strN);              // what it leads to
        std::vector<std::string> l_vWaits;
        f_EventsWaitedFor(l_itSelf->second.m_jRequires, l_vWaits);                      // what it waits for
        for (const std::string& l_strW : l_vWaits) l_fnAdd(l_strW);
    }
    for (const auto& [l_strEv, l_vList] : m_oData.m_mapStairUnlocks)                            // Q7: the stairs an event opens
        for (const sStairUnlock& l_oS : l_vList) {
            const std::string l_strGo = toms::f_GoStairsEventId(l_oS.m_strFloor, l_oS.m_strTo);
            if (l_strEv == l_strEventId) l_fnAdd(l_strGo);
            if (l_strGo == l_strEventId) l_fnAdd(l_strEv);
        }
    for (const auto& [l_strId, l_oD] : m_oData.m_mapEventDefs) {                                // what leads here, or waits for it
        if (std::find(l_oD.m_vNext.begin(), l_oD.m_vNext.end(), l_strEventId) != l_oD.m_vNext.end()) l_fnAdd(l_strId);
        std::vector<std::string> l_vWaits;
        f_EventsWaitedFor(l_oD.m_jRequires, l_vWaits);
        if (std::find(l_vWaits.begin(), l_vWaits.end(), l_strEventId) != l_vWaits.end()) l_fnAdd(l_strId);
    }
    return l_vOut;
}

void toms::cGameUi::f_LoadEventDefs() {
    const std::string l_strDir = m_oArt.f_PathOf(toms::key::g_pszFolderEvents) + "/";
    // kinds.json (written by the event editor's Kinds tab): "inLog": false keeps a kind out of the log.
    std::map<std::string, bool> l_mapKindInLog;
    nlohmann::json l_jKinds = f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataEventKinds));
    if (l_jKinds.is_object())
        for (auto& [l_strK, l_jV] : l_jKinds.items())
            if (l_jV.is_object() && l_jV.contains(toms::field::g_pszInLog)) l_mapKindInLog[l_strK] = l_jV.value(toms::field::g_pszInLog, true);
    std::vector<std::string> l_vPoolNames = toms::f_VfsListDir(l_strDir);
    std::sort(l_vPoolNames.begin(), l_vPoolNames.end());   // pool order = file-name order (the NPC topic menu's order)
    std::vector<nlohmann::json> l_vPoolEvents;
    for (const std::string& l_strName : l_vPoolNames) {
        if (l_strName.rfind(toms::key_prefix::g_pszPool, 0) != 0 || l_strName.size() < 5 || l_strName.compare(l_strName.size() - 5, 5, ".json") != 0) continue;
        nlohmann::json l_jPool = f_ReadJsonFile(l_strDir + l_strName);
        if (!l_jPool.contains(toms::field::g_pszEvents) || !l_jPool[toms::field::g_pszEvents].is_array()) continue;
        l_vPoolEvents.push_back(l_jPool[toms::field::g_pszEvents]);
        for (const auto& l_jE : l_jPool[toms::field::g_pszEvents]) {
            const std::string l_strId = l_jE.value(toms::field::g_pszEventId, std::string());
            if (l_strId.empty()) continue;
            sEventDef l_oD;
            l_oD.m_strKind = l_jE.value(toms::field::g_pszKind, std::string());
            l_oD.m_strTitleKey = l_jE.value(toms::field::g_pszTitle, l_strId + ".title");
            l_oD.m_strDescKey = l_jE.value(toms::field::g_pszDesc, l_strId + ".desc");
            if (l_jE.contains(toms::field::g_pszNext) && l_jE[toms::field::g_pszNext].is_array())
                for (const auto& l_jN : l_jE[toms::field::g_pszNext]) if (l_jN.is_string()) l_oD.m_vNext.push_back(l_jN.get<std::string>());
            if (l_jE.contains(toms::field::g_pszRequires)) l_oD.m_jRequires = l_jE[toms::field::g_pszRequires];
            if (l_jE.contains(toms::field::g_pszActions) && l_jE[toms::field::g_pszActions].is_array()) l_oD.m_jActions = l_jE[toms::field::g_pszActions];
            if (l_jE.contains(toms::field::g_pszTrigger) && l_jE[toms::field::g_pszTrigger].is_object()) {
                l_oD.m_strTrigger = l_jE[toms::field::g_pszTrigger].value(toms::field::g_pszOn, std::string(toms::event_trigger::g_pszStep));
                l_oD.m_strTriggerVar = l_jE[toms::field::g_pszTrigger].value(toms::field::g_pszVar, std::string());
            }
            l_oD.m_bOnce = l_jE.value(toms::field::g_pszOnce, true);
            l_oD.m_iMaxTimes = std::max(0, l_jE.value(toms::field::g_pszMaxTimes, 0));
            l_oD.m_strTextKey = l_jE.value(toms::field::g_pszText, l_strId + ".text");
            auto l_itK = l_mapKindInLog.find(l_oD.m_strKind);
            l_oD.m_bInLog = l_jE.value(toms::field::g_pszInLog, l_itK == l_mapKindInLog.end() ? true : l_itK->second);
            m_oData.m_mapEventDefs[l_strId] = l_oD;
        }
    }
    // The events bound to NPCs (trigger "talk"), in menu order (docs/gameplay/event_editor/08_NPC_DIALOGUE.md).
    m_oData.m_mapNpcTopics = toms::talk::f_CollectTopics(l_vPoolEvents);
    // The chapters' story events (beats of kind "event"): a chapter's connected events in the log.
    const std::string l_strChDir = m_oArt.f_PathOf(toms::key::g_pszFolderChapters) + "/";
    for (const std::string& l_strName : toms::f_VfsListDir(l_strChDir)) {
        if (l_strName.size() < 5 || l_strName.compare(l_strName.size() - 5, 5, ".json") != 0) continue;
        nlohmann::json l_jCh = f_ReadJsonFile(l_strChDir + l_strName);
        const std::string l_strId = l_jCh.value(toms::field::g_pszId, std::string());
        if (l_strId.empty() || !l_jCh.contains(toms::field::g_pszBeats) || !l_jCh[toms::field::g_pszBeats].is_array()) continue;
        for (const auto& l_jB : l_jCh[toms::field::g_pszBeats])
            if (l_jB.value(toms::field::g_pszKind, std::string()) == toms::story_beat::g_pszEvent && l_jB.contains(toms::field::g_pszEventId)) m_oData.m_mapChapterEvents[l_strId].push_back(l_jB.value(toms::field::g_pszEventId, std::string()));
    }
    fprintf(stderr, "[assets] events: %zu in the pools, %zu chapters with story events\n", m_oData.m_mapEventDefs.size(), m_oData.m_mapChapterEvents.size());
}

void toms::cGameUi::f_PlayerMenuMove(int l_iDx, int l_iDy) {
    if (!m_oMenuState.m_bInGameMenuOpen) return;
    if (m_oMenuState.m_bSaveLoadOpen) {
        if (m_oMenuState.m_bSaveLoadConfirm) { if (l_iDx != 0 || l_iDy != 0) m_oMenuState.m_bSaveLoadConfirmYes = !m_oMenuState.m_bSaveLoadConfirmYes; return; }
        const int l_iN = (int)m_oMenuState.m_vSaveLoadSlots.size();
        if (l_iDy != 0 && l_iN > 0) m_oMenuState.m_iSaveLoadSel = ((m_oMenuState.m_iSaveLoadSel + l_iDy) % l_iN + l_iN) % l_iN;
        if (l_iDx != 0) f_PlayerMenuTab(l_iDx);
        return;
    }
    if (m_oMenuState.m_bDropConfirmOpen) { if (l_iDx != 0 || l_iDy != 0) m_oMenuState.m_bDropConfirmYes = !m_oMenuState.m_bDropConfirmYes; return; }
    switch (m_oMenuState.m_eMenuTab) {
        case eMenuTab::Status: {
            // the attributes, then (with a draft) Confirm and Reset as two more stops, so a keyboard can reach them
            const int l_iN = (int)m_oStats.f_Defs().size() + (m_oStats.f_Draft().empty() ? 0 : 2);
            if (l_iDy != 0 && l_iN > 0) m_oMenuState.m_iAttrSel = m_oMenuState.m_iAttrSel < 0 ? 0 : ((m_oMenuState.m_iAttrSel + l_iDy) % l_iN + l_iN) % l_iN;
            break;
        }
        case eMenuTab::Gear: {
            const int l_iN = (int)f_GearCells().size();
            m_oMenuState.m_iGearSel = f_ClampSel(m_oMenuState.m_iGearSel, l_iN);
            if (!f_GridMove(m_oMenuState.m_iGearSel, l_iN, l_iDx, l_iDy)) { m_oMenuState.m_iGearSlot = (m_oMenuState.m_iGearSlot + (l_iDx > 0 || l_iDy > 0 ? 1 : 2)) % 3; m_oMenuState.m_iGearSel = 0; }
            break;
        }
        case eMenuTab::Items: {
            const int l_iN = (int)f_ItemCells().size();
            m_oMenuState.m_iItemSel = f_ClampSel(m_oMenuState.m_iItemSel, l_iN);
            if (!f_GridMove(m_oMenuState.m_iItemSel, l_iN, l_iDx, l_iDy)) { m_oMenuState.m_iItemFilter = ((m_oMenuState.m_iItemFilter + (l_iDx > 0 ? 1 : -1)) % 4 + 4) % 4; m_oMenuState.m_iItemSel = 0; }
            break;
        }
        case eMenuTab::Cards: {
            const int l_iN = (int)f_CardCells().size();
            m_oMenuState.m_iCardSel = f_ClampSel(m_oMenuState.m_iCardSel, l_iN);
            f_GridMove(m_oMenuState.m_iCardSel, l_iN, l_iDx, l_iDy);
            break;
        }
        case eMenuTab::Events: {
            if (l_iDx != 0) { m_oMenuState.m_iEventFilter = 1 - m_oMenuState.m_iEventFilter; m_oMenuState.m_iEventSel = 0; break; }
            const int l_iN = (int)f_EventLog(m_oMenuState.m_iEventFilter == 1).size();
            if (l_iN > 0) m_oMenuState.m_iEventSel = ((f_ClampSel(m_oMenuState.m_iEventSel, l_iN) + l_iDy) % l_iN + l_iN) % l_iN;
            break;
        }
        case eMenuTab::System:
            if (l_iDy != 0) f_InGameMenuMove(l_iDy);
            else if (l_iDx != 0 && m_oMenuState.m_bInGameLangConfirmOpen) f_InGameMenuMove(l_iDx);
            break;
    }
}

void toms::cGameUi::f_PlayerMenuActivate() {
    if (!m_oMenuState.m_bInGameMenuOpen) return;
    if (m_oMenuState.m_bSaveLoadOpen) { if (m_oMenuState.m_bSaveLoadConfirm) f_SaveLoadAnswer(m_oMenuState.m_bSaveLoadConfirmYes); else f_SaveLoadAsk(m_oMenuState.m_iSaveLoadSel); return; }
    if (m_oMenuState.m_bDropConfirmOpen) { f_PlayerMenuEvent(toms::ui::g_pszPmConfirm, m_oMenuState.m_bDropConfirmYes ? 1 : 0); return; }
    switch (m_oMenuState.m_eMenuTab) {
        case eMenuTab::Status:   // Enter places a point on the selected attribute (in the draft: Confirm keeps it)
            if (m_oMenuState.m_iAttrSel == (int)m_oStats.f_Defs().size() && !m_oStats.f_Draft().empty()) m_oStory.f_ConfirmAttrPoints();
            else if (m_oMenuState.m_iAttrSel == (int)m_oStats.f_Defs().size() + 1 && !m_oStats.f_Draft().empty()) m_oStory.f_ResetAttrDraft();
            else if (m_oPl.m_iAttrPoints - m_oStats.f_DraftTotal() > 0 && m_oMenuState.m_iAttrSel >= 0) m_oStory.f_SpendAttrPoint(m_oMenuState.m_iAttrSel);
            if (m_oMenuState.m_iAttrSel >= (int)m_oStats.f_Defs().size() && m_oStats.f_Draft().empty()) m_oMenuState.m_iAttrSel = (int)m_oStats.f_Defs().size() - 1;   // the stops went
            return;
        case eMenuTab::Gear: {
            const auto l_vCells = f_GearCells();
            if (l_vCells.empty()) return;
            const sItemCell l_oC{sItemCell::Gear, l_vCells[f_ClampSel(m_oMenuState.m_iGearSel, (int)l_vCells.size())], 1};
            for (const sItemButton& l_oB : f_ItemButtons(l_oC))
                if (l_oB.m_bEnabled && l_oB.m_eAction != eItemAction::Drop) { f_RunItemAction(l_oC, l_oB.m_eAction); return; }
            return;
        }
        case eMenuTab::Items: {
            const auto l_vCells = f_ItemCells();
            if (l_vCells.empty()) return;
            const sItemCell l_oC = l_vCells[f_ClampSel(m_oMenuState.m_iItemSel, (int)l_vCells.size())];
            const auto l_vButtons = f_ItemButtons(l_oC);
            for (size_t l_nI = 0; l_nI < l_vButtons.size(); l_nI++)
                if (l_vButtons[l_nI].m_bEnabled) { f_PlayerMenuEvent(toms::ui::g_pszPmBtn, (int)l_nI); return; }
            return;
        }
        case eMenuTab::Cards:   // Enter: Train with the selected card (docs/gameplay/16 §5)
            f_PlayerMenuEvent(toms::ui::g_pszPmBtn, 0);
            return;
        case eMenuTab::System:
            f_InGameMenuActivate();
            return;
        default:
            return;
    }
}

void toms::cGameUi::f_PlayerMenuBack() {
    if (!m_oMenuState.m_bInGameMenuOpen) return;
    if (m_oMenuState.m_bSaveLoadOpen) {
        if (m_oMenuState.m_bSaveLoadConfirm) m_oMenuState.m_bSaveLoadConfirm = false;
        else m_oMenuState.m_bSaveLoadOpen = false;
        m_oAudio.f_Play(toms::key::g_pszSfxCloseUi);
        return;
    }
    if (m_oMenuState.m_bDropConfirmOpen) { m_oMenuState.m_bDropConfirmOpen = false; m_oAudio.f_Play(toms::key::g_pszSfxCloseUi); return; }
    if (m_oMenuState.m_eMenuTab == eMenuTab::System) { f_InGameMenuBack(); return; }   // confirm -> page -> close
    f_ClosePlayerMenu();
}

void toms::cGameUi::f_PlayerMenuEvent(const std::string& l_strName, int l_iArg) {
    if (!m_oMenuState.m_bInGameMenuOpen) return;
    if (l_strName == toms::ui::g_pszPmClose) { f_ClosePlayerMenu(); return; }
    // ---- Save / Load ----
    if (l_strName == toms::ui::g_pszPmSlClose) { if (m_oMenuState.m_bSaveLoadOpen) { m_oMenuState.m_bSaveLoadOpen = m_oMenuState.m_bSaveLoadConfirm = false; m_oAudio.f_Play(toms::key::g_pszSfxCloseUi); } return; }
    if (l_strName == toms::ui::g_pszPmSlConfirm) { f_SaveLoadAnswer(l_iArg != 0); return; }
    if (m_oMenuState.m_bSaveLoadOpen) {   // the screen is modal over the menu
        if (m_oMenuState.m_bSaveLoadConfirm) return;
        const int l_iModes = m_oFileGate.f_DebugOn(toms::field::g_pszSaveDebugTab) ? 3 : 2;   // Save, Load (, Debug: debug.json)
        if (l_strName == toms::ui::g_pszPmSlMode && l_iArg >= 0 && l_iArg < l_iModes && l_iArg != m_oMenuState.m_iSaveLoadMode) { m_oMenuState.m_iSaveLoadMode = l_iArg; m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick); }
        if (l_strName == toms::ui::g_pszPmSlSlot) f_SaveLoadAsk(l_iArg);
        if (l_strName == toms::ui::g_pszPmSlHover && l_iArg >= 0 && l_iArg < (int)m_oMenuState.m_vSaveLoadSlots.size()) m_oMenuState.m_iSaveLoadSel = l_iArg;
        return;
    }
    if (l_strName == toms::ui::g_pszPmConfirm) {
        if (!m_oMenuState.m_bDropConfirmOpen) return;
        m_oMenuState.m_bDropConfirmOpen = false;
        if (l_iArg && m_oMenuState.m_eMenuTab == eMenuTab::Items) {
            const auto l_vCells = f_ItemCells();
            if (!l_vCells.empty()) {
                const sItemCell l_oC = l_vCells[f_ClampSel(m_oMenuState.m_iItemSel, (int)l_vCells.size())];
                for (const sItemButton& l_oB : f_ItemButtons(l_oC))
                    if (l_oB.m_eAction == eItemAction::Drop && l_oB.m_bEnabled) { f_RunItemAction(l_oC, eItemAction::Drop); break; }
                m_oMenuState.m_iItemSel = f_ClampSel(m_oMenuState.m_iItemSel, (int)f_ItemCells().size());
            }
        } else {
            m_oAudio.f_Play(toms::key::g_pszSfxCloseUi);
        }
        return;
    }
    if (m_oMenuState.m_bDropConfirmOpen) return;   // the dialog is modal
    if (l_strName == toms::ui::g_pszPmTab) {
        if (l_iArg >= 0 && l_iArg < m_iMenuTabs && l_iArg != (int)m_oMenuState.m_eMenuTab) { m_oMenuState.m_eMenuTab = (eMenuTab)l_iArg; f_PlayerMenuTab(0); m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick); }
        return;
    }
    if (l_strName == toms::ui::g_pszPmAttr) { if (l_iArg >= 0 && l_iArg < (int)m_oStats.f_Defs().size()) m_oMenuState.m_iAttrSel = l_iArg; return; }
    if (l_strName == toms::ui::g_pszPmAttrAdd) { if (l_iArg >= 0 && l_iArg < (int)m_oStats.f_Defs().size()) { m_oMenuState.m_iAttrSel = l_iArg; m_oStory.f_SpendAttrPoint(l_iArg); } return; }
    if (l_strName == toms::ui::g_pszPmAttrSub) { if (l_iArg >= 0 && l_iArg < (int)m_oStats.f_Defs().size()) { m_oMenuState.m_iAttrSel = l_iArg; m_oStory.f_UnspendAttrPoint(l_iArg); } return; }
    if (l_strName == toms::ui::g_pszPmAttrConfirm) { m_oStory.f_ConfirmAttrPoints(); return; }
    if (l_strName == toms::ui::g_pszPmAttrReset) { m_oStory.f_ResetAttrDraft(); return; }
    if (l_strName == toms::ui::g_pszPmSlot) { if (l_iArg >= 0 && l_iArg <= 2 && l_iArg != m_oMenuState.m_iGearSlot) { m_oMenuState.m_iGearSlot = l_iArg; m_oMenuState.m_iGearSel = 0; } return; }
    if (l_strName == toms::ui::g_pszPmFilter) {
        if (m_oMenuState.m_eMenuTab == eMenuTab::Items && l_iArg >= 0 && l_iArg < 4 && l_iArg != m_oMenuState.m_iItemFilter) { m_oMenuState.m_iItemFilter = l_iArg; m_oMenuState.m_iItemSel = 0; }
        if (m_oMenuState.m_eMenuTab == eMenuTab::Gear && l_iArg >= 0 && l_iArg <= 2 && l_iArg != m_oMenuState.m_iGearSlot) { m_oMenuState.m_iGearSlot = l_iArg; m_oMenuState.m_iGearSel = 0; }
        if (m_oMenuState.m_eMenuTab == eMenuTab::Events && (l_iArg == 0 || l_iArg == 1) && l_iArg != m_oMenuState.m_iEventFilter) { m_oMenuState.m_iEventFilter = l_iArg; m_oMenuState.m_iEventSel = 0; }
        return;
    }
    if (l_strName == toms::ui::g_pszPmCell) {
        if (m_oMenuState.m_eMenuTab == eMenuTab::Items) m_oMenuState.m_iItemSel = f_ClampSel(l_iArg, (int)f_ItemCells().size());
        if (m_oMenuState.m_eMenuTab == eMenuTab::Gear) m_oMenuState.m_iGearSel = f_ClampSel(l_iArg, (int)f_GearCells().size());
        if (m_oMenuState.m_eMenuTab == eMenuTab::Cards) m_oMenuState.m_iCardSel = f_ClampSel(l_iArg, (int)f_CardCells().size());
        return;
    }
    if (l_strName == toms::ui::g_pszPmBtn) {
        sItemCell l_oC;
        if (m_oMenuState.m_eMenuTab == eMenuTab::Items) {
            const auto l_vCells = f_ItemCells();
            if (l_vCells.empty()) return;
            l_oC = l_vCells[f_ClampSel(m_oMenuState.m_iItemSel, (int)l_vCells.size())];
        } else if (m_oMenuState.m_eMenuTab == eMenuTab::Gear) {
            const auto l_vCells = f_GearCells();
            if (l_vCells.empty()) return;
            l_oC = {sItemCell::Gear, l_vCells[f_ClampSel(m_oMenuState.m_iGearSel, (int)l_vCells.size())], 1};
        } else if (m_oMenuState.m_eMenuTab == eMenuTab::Cards) {   // Train: the training ground with the selected monster (16 §5)
            const auto l_vCells = f_CardCells();
            if (!l_vCells.empty() && l_iArg == 0) m_oBattleSys.f_StartTraining(l_vCells[(size_t)f_ClampSel(m_oMenuState.m_iCardSel, (int)l_vCells.size())]);
            return;
        } else {
            return;
        }
        const auto l_vButtons = f_ItemButtons(l_oC);
        if (l_iArg < 0 || l_iArg >= (int)l_vButtons.size() || !l_vButtons[l_iArg].m_bEnabled) { m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }
        if (l_vButtons[l_iArg].m_eAction == eItemAction::Drop) { m_oMenuState.m_bDropConfirmOpen = true; m_oMenuState.m_bDropConfirmYes = false; return; }
        f_RunItemAction(l_oC, l_vButtons[l_iArg].m_eAction);
        if (m_oMenuState.m_eMenuTab == eMenuTab::Items) m_oMenuState.m_iItemSel = f_ClampSel(m_oMenuState.m_iItemSel, (int)f_ItemCells().size());
        return;
    }
    if (l_strName == toms::ui::g_pszPmEvent) { m_oMenuState.m_iEventSel = f_ClampSel(l_iArg, (int)f_EventLog(m_oMenuState.m_iEventFilter == 1).size()); return; }
    if (l_strName == toms::ui::g_pszPmSys) {   // a row of the System tab's left list (a page may be open on the right)
        if (m_oMenuState.m_bInGameLangConfirmOpen) return;
        m_oMenuState.m_eInGameMenuPage = eInGameMenuPage::Main;
        m_oMenuState.m_iInGameMenuSel = l_iArg;
        f_InGameMenuActivate();
        return;
    }
    if (l_strName == toms::ui::g_pszPmSysHover) { if (m_oMenuState.m_eInGameMenuPage == eInGameMenuPage::Main && !m_oMenuState.m_bInGameLangConfirmOpen) m_oMenuState.m_iInGameMenuSel = l_iArg; return; }
}

void toms::cGameUi::f_BuildPlayerUi(toms::sUiState& l_oU) const {
    const toms::cLocale& l_oL = m_oLocale;
    toms::sUiPlayer& l_oP = l_oU.m_oPlayer;
    l_oP.m_bVisible = true;
    l_oP.m_iTab = (int)m_oMenuState.m_eMenuTab;
    l_oP.m_strHint = l_oL.f_Tr(toms::PLAYER_TEXT::g_pszHint);
    l_oP.m_strCloseLabel = l_oL.f_Tr(toms::INVENTORY_TEXT::g_pszClose);
    static const char* l_arrTabKeys[m_iMenuTabs] = {toms::PLAYER_TEXT::g_pszTabStatus, toms::PLAYER_TEXT::g_pszTabGear, toms::PLAYER_TEXT::g_pszTabItems, toms::PLAYER_TEXT::g_pszTabEvents,
                                              toms::PLAYER_TEXT::g_pszTabCards, toms::PLAYER_TEXT::g_pszTabSystem};
    const bool l_arrTabNews[m_iMenuTabs] = {false, m_oMenuState.m_bNewsGear, false, m_oMenuState.m_bNewsEvents, m_oMenuState.m_bNewsCards, m_oMenuState.m_bNewsStore || m_oRun.f_SkillPoints() > 0};
    for (int l_iI = 0; l_iI < m_iMenuTabs; l_iI++) l_oP.m_vTabs.push_back({l_oL.f_Tr(l_arrTabKeys[l_iI]), l_iI == (int)m_oMenuState.m_eMenuTab, l_arrTabNews[l_iI] && l_iI != (int)m_oMenuState.m_eMenuTab});
    const std::string l_strNone = l_oL.f_Tr(toms::GEAR_TEXT::g_pszNone);
    auto l_fnSignedNum = [](int l_iV) { return (l_iV >= 0 ? "+" : "") + std::to_string(l_iV); };

    // The gear comparison: a piece against what its slot wears now.
    auto l_fnCompare = [&](const std::string& l_strId) {
        auto l_itIt = m_oData.m_mapEquipmentDefs.find(l_strId);
        if (l_itIt == m_oData.m_mapEquipmentDefs.end() || l_itIt->second.m_eSlot == toms::eEquipmentSlot::Talent) return;
        const toms::sEquipmentDefinition& l_oD = l_itIt->second;
        const bool l_bWeapon = l_oD.m_eSlot == toms::eEquipmentSlot::Weapon;
        const std::string& l_strWornId = l_bWeapon ? m_oGear.f_Equipped().m_strWeaponId : m_oGear.f_Equipped().m_strArmorId;
        const toms::sEquipmentDefinition* l_pCur = nullptr;
        if (auto l_itW = m_oData.m_mapEquipmentDefs.find(l_strWornId); l_itW != m_oData.m_mapEquipmentDefs.end()) l_pCur = &l_itW->second;
        l_oP.m_bDCompare = true;
        l_oP.m_strDNowLabel = l_oL.f_Tr(toms::GEAR_TEXT::g_pszNow);
        l_oP.m_strDWithLabel = l_oL.f_Tr(toms::GEAR_TEXT::g_pszWith);
        auto l_fnLine = [&](const std::string& l_strLabel, double l_dNow, double l_dWith, bool l_bHigherBetter, int l_iDecimals, const std::string& l_strUnit) {
            char l_pszA[32], l_pszB[32];
            std::snprintf(l_pszA, sizeof l_pszA, "%.*f%s", l_iDecimals, l_dNow, l_strUnit.c_str());
            std::snprintf(l_pszB, sizeof l_pszB, "%.*f%s", l_iDecimals, l_dWith, l_strUnit.c_str());
            int l_iTone = 0;
            if (l_dWith > l_dNow + 1e-6) l_iTone = l_bHigherBetter ? 1 : -1;
            if (l_dWith < l_dNow - 1e-6) l_iTone = l_bHigherBetter ? -1 : 1;
            l_oP.m_vDCompareLines.push_back({l_strLabel, l_pszA, l_pszB, l_iTone});
        };
        if (l_bWeapon) {
            const int l_iBase = m_oProgress.f_EffectiveAtk() - (l_pCur ? l_pCur->m_iStatAtk : 0);
            l_fnLine("ATK", m_oProgress.f_EffectiveAtk(), l_iBase + l_oD.m_iStatAtk, true, 0, "");
        } else {
            const int l_iBase = m_oProgress.f_EffectiveDef() - (l_pCur ? l_pCur->m_iStatDef : 0);
            l_fnLine("DEF", m_oProgress.f_EffectiveDef(), l_iBase + l_oD.m_iStatDef, true, 0, "");
        }
        const toms::sPowerBarParams l_oNowBar = l_pCur ? l_pCur->m_oBar : toms::sPowerBarParams{};
        l_fnLine(l_oL.f_Tr(toms::GEAR_TEXT::g_pszRamp), l_oNowBar.m_fRampTime, l_oD.m_oBar.m_fRampTime, false, 1, "s");
        l_fnLine(l_oL.f_Tr(toms::GEAR_TEXT::g_pszZone), l_oNowBar.m_fGreenHalf, l_oD.m_oBar.m_fGreenHalf, true, 0, "");
        if (l_bWeapon) l_fnLine(l_oL.f_Tr(toms::GEAR_TEXT::g_pszMult), l_pCur ? l_pCur->m_fMaxMult : 2.0f, l_oD.m_fMaxMult, true, 1, "x");   // name-ok ("x3": shown text)
        for (const sAttrDef& l_oA : m_oStats.f_Defs()) {
            const int l_iNowBonus = l_pCur && l_pCur->m_mapStats.count(l_oA.m_strId) ? l_pCur->m_mapStats.at(l_oA.m_strId) : 0;
            const int l_iNewBonus = l_oD.m_mapStats.count(l_oA.m_strId) ? l_oD.m_mapStats.at(l_oA.m_strId) : 0;
            if (l_iNowBonus == 0 && l_iNewBonus == 0) continue;
            const int l_iV = m_oProgress.f_AttrValue(l_oA.m_strId);
            l_fnLine(l_oA.m_strShortName, l_iV, l_iV - l_iNowBonus + l_iNewBonus, true, 0, "");
        }
        auto l_fnActiveNames = [&](const toms::sEquipmentDefinition* l_pE) {
            std::string l_strS;
            if (l_pE) for (const std::string& l_strA : l_pE->m_vActives) l_strS += (l_strS.empty() ? "" : ", ") + l_strA;
            return l_strS.empty() ? l_strNone : l_strS;
        };
        const std::string l_strNa = l_fnActiveNames(l_pCur), l_strNb = l_fnActiveNames(&l_oD);
        if (l_strNa != l_strNone || l_strNb != l_strNone) l_oP.m_vDCompareLines.push_back({l_oL.f_Tr(toms::GEAR_TEXT::g_pszSkill), l_strNa, l_strNb, 0});
    };
    // A weapon's detail (docs/gameplay/17 I6): its level, its combo, the EXP to the next level, how it plays.
    auto l_fnWeaponLines = [&](const std::string& l_strId) {
        auto l_itIt = m_oData.m_mapEquipmentDefs.find(l_strId);
        if (l_itIt == m_oData.m_mapEquipmentDefs.end() || l_itIt->second.m_eSlot != toms::eEquipmentSlot::Weapon) return;
        const toms::sWeaponPlay& l_oWp = m_oTuning.m_oWeaponPlay.f_Get(l_strId);
        const int l_iLv = m_oWeaponLevels.f_Level(l_strId), l_iNext = toms::f_ExpToNextLevel(l_oWp, l_iLv);
        auto l_itExp = m_oWeaponLevels.f_Exp().find(l_strId);
        const int l_iLeft = std::max(0, toms::f_WeaponExpForLevel(l_oWp, l_iLv + 1) - (l_itExp == m_oWeaponLevels.f_Exp().end() ? 0 : l_itExp->second));
        l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::GEAR_TEXT::g_pszWeaponLevel), "Lv " + std::to_string(l_iLv) + " / " + std::to_string(toms::f_WeaponMaxLevel(l_oWp)), "", 0});
        l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::GEAR_TEXT::g_pszCombo), std::to_string(toms::f_WeaponLevelEntry(l_oWp, l_iLv).m_iPoints), "", 0});
        const std::string l_strToNext = l_iNext <= 0 ? l_oL.f_Tr(toms::GEAR_TEXT::g_pszMaxLevel)   // ready: the smith raises it (docs/gameplay/30)
            : m_oWeaponLevels.f_Ready(l_strId, m_oTuning.m_oWeaponPlay.f_Get(l_strId)) ? f_TrParam(l_oL.f_Tr(toms::GEAR_TEXT::g_pszWeaponReady), toms::field::g_pszN, std::to_string(l_iLv + 1))
            : f_TrParam(l_oL.f_Tr(toms::GEAR_TEXT::g_pszWins), toms::field::g_pszN, std::to_string(l_iLeft));
        l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::GEAR_TEXT::g_pszToNext), l_strToNext, "", 0});
        // every level (docs/gameplay/30 §1b): the weapon EXP and the smith's gold and materials it needs, and what it gives
        l_oP.m_strDLevelsTitle = l_oL.f_Tr(toms::GEAR_TEXT::g_pszLevelsTitle);
        const int l_iMax = toms::f_WeaponMaxLevel(l_oWp);
        for (int l_iK = 1; l_iK <= l_iMax; l_iK++) {
            toms::sUiLine l_oLine;
            l_oLine.m_strLabel = f_TrParam(l_oL.f_Tr(l_iK == l_iLv ? toms::GEAR_TEXT::g_pszLevelNow : toms::GEAR_TEXT::g_pszLevelRow), toms::field::g_pszN, std::to_string(l_iK));
            l_oLine.m_iTone = l_iK == l_iLv ? 2 : l_iK < l_iLv ? 1 : 0;
            if (l_iK == 1) l_oLine.m_strValue = l_oL.f_Tr(toms::GEAR_TEXT::g_pszLevelStart);
            else {
                const toms::sUpgradeCost l_oC = toms::f_UpgradeCost(m_oData.m_oUpgrade, l_strId, l_iK);
                l_oLine.m_strValue = f_TrParam(l_oL.f_Tr(toms::GEAR_TEXT::g_pszLevelNeed), toms::field::g_pszN, std::to_string(toms::f_WeaponExpForLevel(l_oWp, l_iK))) +
                                     "  ·  " + f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithCost), toms::field::g_pszGold, std::to_string(l_oC.m_iGold));
                for (const auto& [l_strMat, l_iN] : l_oC.m_vItems)
                    l_oLine.m_strValue += "  ·  " + f_TrParam(f_TrParam(l_oL.f_Tr(toms::GEAR_TEXT::g_pszLevelItem), toms::field::g_pszName, m_oItems.f_Name(l_strMat, m_oLocale)),
                                                              toms::field::g_pszN, std::to_string(l_iN));
            }
            const toms::sWeaponLevel& l_oE = toms::f_WeaponLevelEntry(l_oWp, l_iK);
            std::string l_strGives = f_TrParam(l_oL.f_Tr(toms::GEAR_TEXT::g_pszLevelPoints), toms::field::g_pszN, std::to_string(l_oE.m_iPoints));
            for (const auto& [l_strStat, l_iV] : l_oE.m_mapStats) {
                std::string l_strUp = l_strStat;
                for (char& l_cCh : l_strUp) l_cCh = (char)std::toupper((unsigned char)l_cCh);
                l_strGives += "  ·  " + l_strUp + " +" + std::to_string(l_iV);
            }
            const float l_fAim = l_oWp.f_AimGrowAt(l_iK);   // the long bow
            if (l_fAim > 0.0f) l_strGives += "  ·  " + f_TrParam(l_oL.f_Tr(toms::GEAR_TEXT::g_pszLevelAim), toms::field::g_pszN, std::to_string((int)std::lround(l_fAim * 100.0f)));
            const size_t l_nCues = l_oWp.f_SwipeCuesAt(l_iK).size();   // the memory blade's commands
            if (l_nCues > 0) l_strGives += "  ·  " + f_TrParam(l_oL.f_Tr(toms::GEAR_TEXT::g_pszLevelCues), toms::field::g_pszN, std::to_string(l_nCues));
            l_oLine.m_strExtra = l_strGives;
            l_oP.m_vDLevels.push_back(l_oLine);
        }
        const toms::ePlayType l_eType = toms::f_PlayTypeFromString(l_oWp.m_strPlay);
        const std::string l_strHint = l_oL.f_Tr(l_eType == toms::ePlayType::eTRACK ? std::string(toms::BATTLE_TEXT::g_pszAttackReadyHint) : std::string(toms::key_prefix::g_pszBattlePlayHint) + toms::f_PlayTypeName(l_eType));
        l_oP.m_strDNote = (l_oP.m_strDNote.empty() ? std::string() : l_oP.m_strDNote + "  ·  ") + l_oL.f_Tr(toms::GEAR_TEXT::g_pszPlay) + l_strHint;
    };
    auto l_fnButtonsUi = [&](const std::vector<sItemButton>& l_vBs) {
        for (const sItemButton& l_oB : l_vBs) {
            const char* l_pszKey = l_oB.m_eAction == eItemAction::Use ? toms::INVENTORY_TEXT::g_pszUse : l_oB.m_eAction == eItemAction::Equip ? toms::GEAR_TEXT::g_pszEquip
                            : l_oB.m_eAction == eItemAction::Unequip ? toms::GEAR_TEXT::g_pszUnequip : toms::INVENTORY_TEXT::g_pszDrop;
            l_oP.m_vDButtons.push_back({l_oL.f_Tr(l_pszKey), l_oB.m_bEnabled});
        }
    };
    auto l_fnItemDetail = [&](const sItemCell& l_oC) {
        l_oP.m_bDetail = true;
        l_oP.m_strDIcon = f_ItemSprite(l_oC.m_strId);
        l_oP.m_strDName = m_oItems.f_Name(l_oC.m_strId, m_oLocale);
        l_oP.m_strDDesc = m_oItems.f_Desc(l_oC.m_strId, m_oLocale);
        l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::STORE_TEXT::g_pszEffectLabel), f_ItemEffectSummary(l_oC.m_strId), "", 0});
        const int l_iPrice = m_oItems.f_Price(l_oC.m_strId);
        l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::STORE_TEXT::g_pszPriceLabel),
                             l_iPrice >= 0 ? f_TrParam(l_oL.f_Tr(toms::ITEMS_TEXT::g_pszPriceValue), toms::field::g_pszN, std::to_string(l_iPrice)) : l_oL.f_Tr(toms::ITEMS_TEXT::g_pszNotSold), "", 0});
        l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::ITEMS_TEXT::g_pszHave), std::to_string(l_oC.m_iCount), "", 0});
        if (l_oC.m_eKind == sItemCell::Gear && !f_Worn(m_oGear.f_Equipped(), l_oC.m_strId)) l_fnCompare(l_oC.m_strId);
        l_fnButtonsUi(f_ItemButtons(l_oC));
        if (l_oC.m_eKind == sItemCell::Key || m_oItems.f_Important(l_oC.m_strId)) l_oP.m_strDNote = l_oL.f_Tr(toms::ITEMS_TEXT::g_pszImportant);
        else if (l_oC.m_eKind == sItemCell::Gear && f_Worn(m_oGear.f_Equipped(), l_oC.m_strId)) l_oP.m_strDNote = l_oL.f_Tr(toms::ITEMS_TEXT::g_pszWorn);
        if (l_oC.m_eKind == sItemCell::Gear) l_fnWeaponLines(l_oC.m_strId);
    };

    // Status, Events and System are filled every frame whichever tab shows: their lists sit in
    // documents that stay bound while hidden. Equipment and Items share one block, filled for the tab shown.
    {
        {
            const int l_iNeed = m_oPl.m_iLv * std::max(1, m_oStats.f_LevelUp().m_iExpPerLevel);
            l_oP.m_strLevel = "Lv " + std::to_string(m_oPl.m_iLv);
            const int l_iMaxHp = m_oProgress.f_EffectiveMaxHp();
            l_oP.m_strHpText = "HP " + std::to_string(m_oPl.m_iHp) + " / " + std::to_string(l_iMaxHp);
            l_oP.m_fHpPct = std::max(0.0f, std::min(100.0f, 100.0f * m_oPl.m_iHp / l_iMaxHp));
            l_oP.m_strExpText = "EXP " + std::to_string(m_oPl.m_iExp) + " / " + std::to_string(l_iNeed);
            l_oP.m_fExpPct = std::max(0.0f, std::min(100.0f, 100.0f * m_oPl.m_iExp / l_iNeed));
            l_oP.m_strCombatTitle = l_oL.f_Tr(toms::STATUS_TEXT::g_pszCombat);
            auto l_fnWithBonus = [&](int l_iEff, int l_iBase) { return std::to_string(l_iEff) + (l_iEff != l_iBase ? "  (" + l_fnSignedNum(l_iEff - l_iBase) + ")" : ""); };
            l_oP.m_vCombat.push_back({toms::field::g_pszATK, l_fnWithBonus(m_oProgress.f_EffectiveAtk(), m_oPl.m_iAtk), "", 0});
            l_oP.m_vCombat.push_back({toms::field::g_pszDEF, l_fnWithBonus(m_oProgress.f_EffectiveDef(), m_oPl.m_iDef), "", 0});
            l_oP.m_vCombat.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszGold), std::to_string(m_oPl.m_iGold), "", 0});
            l_oP.m_vCombat.push_back({l_oL.f_Tr(toms::HUD_TEXT::g_pszKeys), "Y " + std::to_string(m_oPl.m_iKeyYellow) + "   B " + std::to_string(m_oPl.m_iKeyBlue) +
                                "   R " + std::to_string(m_oPl.m_iKeyRed), "", 0});
            l_oP.m_vCombat.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszFloor), m_oSt.m_strName + " (" + std::to_string(m_oSt.m_iIndex) + "/" + std::to_string(m_iTotalStages) + ")", "", 0});
            for (const sLogEntry& l_oE : f_EventLog(false))
                if (l_oE.m_iKind == 0) { l_oP.m_vCombat.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszChapter), l_oE.m_strTitle, "", 0}); break; }
            auto l_fnGearName = [&](const std::string& l_strId) { return l_strId.empty() ? l_strNone : m_oItems.f_Name(l_strId, m_oLocale); };
            l_oP.m_vMore.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszWeapon), l_fnGearName(m_oGear.f_Equipped().m_strWeaponId), "", 0});
            l_oP.m_vMore.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszArmor), l_fnGearName(m_oGear.f_Equipped().m_strArmorId), "", 0});
            std::string l_strSkills;
            for (const std::string& l_strId : m_oRun.f_SkillsOwned()) {
                auto l_itIt = m_oData.m_mapSkillDefs.find(l_strId);
                l_strSkills += (l_strSkills.empty() ? "" : " · ") + (l_itIt == m_oData.m_mapSkillDefs.end() ? l_strId : l_oL.f_Field(l_itIt->second.m_jName));
            }
            l_oP.m_vMore.push_back({l_oL.f_Tr(toms::INGAME_MENU_TEXT::g_pszSkills), l_strSkills.empty() ? l_strNone : l_strSkills, "", 0});
            l_oP.m_vMore.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszShards), std::to_string(m_oRun.f_ShardCount()), "", 0});
            std::string l_strMind;
            for (const auto& [l_strName, l_jLabel] : m_oData.m_mapCounterLabels)
                if (m_oRun.f_CounterVisible(l_strName)) l_strMind += (l_strMind.empty() ? "" : " · ") + l_oL.f_Field(l_jLabel);
            if (!l_strMind.empty()) l_oP.m_vMore.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszStory), l_strMind, "", 0});
            l_oP.m_strAttrTitle = l_oL.f_Tr(toms::STATUS_TEXT::g_pszAttributes);
            for (size_t l_nI = 0; l_nI < m_oStats.f_Defs().size(); l_nI++) {
                const sAttrDef& l_oA = m_oStats.f_Defs()[l_nI];
                const int l_iBase = m_oPl.m_mapAttrs.count(l_oA.m_strId) ? m_oPl.m_mapAttrs.at(l_oA.m_strId) : 0, l_iV = m_oProgress.f_AttrValue(l_oA.m_strId);
                const int l_iDraft = m_oStats.f_Draft().count(l_oA.m_strId) ? m_oStats.f_Draft().at(l_oA.m_strId) : 0;
                toms::sUiRow l_oR;
                l_oR.m_strLabel = l_oA.m_strShortName + "   " + l_oL.f_Tr(l_oA.m_strNameKey);
                l_oR.m_strSub = std::to_string(l_iV) + (l_iV != l_iBase ? "  (" + l_fnSignedNum(l_iV - l_iBase) + ")" : "") +
                        (l_iDraft > 0 ? "  → " + std::to_string(l_iV + l_iDraft) : "");   // what Confirm makes it
                l_oR.m_bExtra = l_iDraft > 0;   // its - button
                l_oR.m_bSelected = (int)l_nI == m_oMenuState.m_iAttrSel;
                l_oP.m_vAttrs.push_back(l_oR);
            }
            l_oP.m_strAttrDesc = (m_oMenuState.m_iAttrSel >= 0 && m_oMenuState.m_iAttrSel < (int)m_oStats.f_Defs().size()) ? l_oL.f_Tr(m_oStats.f_Defs()[m_oMenuState.m_iAttrSel].m_strDescKey) : l_oL.f_Tr(toms::STATUS_TEXT::g_pszAttrHint);
            if (m_oMenuState.m_iAttrSel >= 0 && m_oMenuState.m_iAttrSel < (int)m_oStats.f_Defs().size()) {   // what it does: per point, and in total now
                const sAttrDef& l_oA = m_oStats.f_Defs()[m_oMenuState.m_iAttrSel];
                auto l_fnFmt = [&](const std::string& l_strStat, float l_fV, bool l_bTotal) {
                    char l_pszB[32];
                    const bool l_bPct = l_strStat == "skillPower" || l_strStat == "goldGain" || l_strStat == toms::stat_effect::g_pszMagicPower;
                    if (l_bTotal && (l_strStat == "atk" || l_strStat == "def" || l_strStat == "maxhp")) l_fV = std::floor(l_fV);
                    if (std::fabs(l_fV - std::round(l_fV)) < 0.001f) std::snprintf(l_pszB, sizeof l_pszB, "%+d", (int)std::lround(l_fV));
                    else std::snprintf(l_pszB, sizeof l_pszB, "%+.1f", l_fV);
                    return std::string(l_pszB) + (l_bPct ? "% " : " ") + l_oL.f_Tr(toms::key_prefix::g_pszStatEffect + l_strStat);
                };
                std::string l_strPer, l_strNow;
                for (const auto& [l_strStat, l_fK] : l_oA.m_vEffects) {
                    if (l_fK == 0.0f) continue;
                    l_strPer += (l_strPer.empty() ? "" : " · ") + l_fnFmt(l_strStat, l_fK, false);
                    const int l_iDraft = m_oStats.f_Draft().count(l_oA.m_strId) ? m_oStats.f_Draft().at(l_oA.m_strId) : 0;   // as it will be after Confirm
                    l_strNow += (l_strNow.empty() ? "" : " · ") + l_fnFmt(l_strStat, (float)(m_oProgress.f_AttrValue(l_oA.m_strId) + l_iDraft - l_oA.m_iBase) * l_fK, true);
                }
                l_oP.m_strAttrPer = l_strPer.empty() ? l_oL.f_Tr(toms::STATUS_TEXT::g_pszAttrNone) : f_TrParam(l_oL.f_Tr(toms::STATUS_TEXT::g_pszAttrPer), toms::field::g_pszX, l_strPer);
                l_oP.m_strAttrNow = l_strPer.empty() ? "" : f_TrParam(l_oL.f_Tr(toms::STATUS_TEXT::g_pszAttrNow), toms::field::g_pszX, l_strNow);
            }
            const int l_iLeft = m_oPl.m_iAttrPoints - m_oStats.f_DraftTotal();
            if (m_oPl.m_iAttrPoints > 0) {
                l_oP.m_bAttrCanAdd = l_iLeft > 0;
                l_oP.m_strAttrPoints = f_TrParam(l_oL.f_Tr(toms::STATUS_TEXT::g_pszPoints), toms::field::g_pszN, std::to_string(l_iLeft));
                l_oP.m_strAttrPointsHint = l_oL.f_Tr(m_oStats.f_Draft().empty() ? toms::STATUS_TEXT::g_pszPointsHint : toms::STATUS_TEXT::g_pszPointsConfirmHint);
            }
            l_oP.m_bAttrDraft = !m_oStats.f_Draft().empty();
            l_oP.m_bAttrConfirmSel = l_oP.m_bAttrDraft && m_oMenuState.m_iAttrSel == (int)m_oStats.f_Defs().size();
            l_oP.m_bAttrResetSel = l_oP.m_bAttrDraft && m_oMenuState.m_iAttrSel == (int)m_oStats.f_Defs().size() + 1;
            l_oP.m_strAttrConfirm = l_oL.f_Tr(toms::STATUS_TEXT::g_pszConfirm);
            l_oP.m_strAttrReset = l_oL.f_Tr(toms::STATUS_TEXT::g_pszReset);
        }
        {
            auto l_fnKindKey = [](int l_iK) { return l_iK == 0 ? toms::EVENTS_TEXT::g_pszKindChapter : l_iK == 1 ? toms::EVENTS_TEXT::g_pszKindMission : toms::EVENTS_TEXT::g_pszKindEvent; };
            const auto l_vUnfinished = f_EventLog(false), l_vAll = f_EventLog(true);
            l_oP.m_vEvFilters.push_back({l_oL.f_Tr(toms::EVENTS_TEXT::g_pszUnfinished) + " (" + std::to_string(l_vUnfinished.size()) + ")", m_oMenuState.m_iEventFilter == 0, false});
            l_oP.m_vEvFilters.push_back({l_oL.f_Tr(toms::EVENTS_TEXT::g_pszAll) + " (" + std::to_string(l_vAll.size()) + ")", m_oMenuState.m_iEventFilter == 1, false});
            const auto& l_vLog = m_oMenuState.m_iEventFilter == 1 ? l_vAll : l_vUnfinished;
            const int l_iSel = f_ClampSel(m_oMenuState.m_iEventSel, (int)l_vLog.size());
            for (size_t l_nI = 0; l_nI < l_vLog.size(); l_nI++) {
                const sLogEntry& l_oE = l_vLog[l_nI];
                toms::sUiRow l_oR;
                l_oR.m_strLabel = std::string(l_oE.m_bDone ? "✓ " : (l_oE.m_iKind == 0 ? "★ " : l_oE.m_iKind == 1 ? "◆ " : "● ")) + l_oE.m_strTitle;
                l_oR.m_strSub = l_oE.m_bDone ? l_oL.f_Tr(toms::EVENTS_TEXT::g_pszDone) : l_oL.f_Tr(l_fnKindKey(l_oE.m_iKind));
                l_oR.m_bEnabled = !l_oE.m_bDone;
                l_oR.m_bSelected = (int)l_nI == l_iSel;
                l_oP.m_vEvRows.push_back(l_oR);
            }
            l_oP.m_strEvEmpty = l_oL.f_Tr(m_oMenuState.m_iEventFilter == 1 ? toms::EVENTS_TEXT::g_pszEmptyAll : toms::EVENTS_TEXT::g_pszEmptyUnfinished);
            l_oP.m_strEvHint = l_oL.f_Tr(toms::EVENTS_TEXT::g_pszSelect);
            if (!l_vLog.empty()) {
                const sLogEntry& l_oE = l_vLog[l_iSel];
                l_oP.m_bEvDetail = true;
                l_oP.m_strEvKind = l_oL.f_Tr(l_fnKindKey(l_oE.m_iKind)) + (l_oE.m_bDone ? "  ·  " + l_oL.f_Tr(toms::EVENTS_TEXT::g_pszDone) : "");
                l_oP.m_strEvTitle = l_oE.m_strTitle;
                l_oP.m_strEvDesc = l_oE.m_strDesc;
                l_oP.m_strEvConnectedTitle = l_oL.f_Tr(toms::EVENTS_TEXT::g_pszConnected);   // shown only when there are connected events
                l_oP.m_vEvConnected = l_oE.m_vConnected;
            }
        }
        f_BuildMenuUi(l_oU.m_oMenu);
        l_oP.m_strSysHint = l_oL.f_Tr(toms::SYSTEM_TEXT::g_pszSelect);
        if (m_oMenuState.m_bSaveLoadOpen) f_BuildSaveLoadUi(l_oU.m_oSaveload);
    }
    switch (m_oMenuState.m_eMenuTab) {
        case eMenuTab::Gear: {
            l_oP.m_vFilters.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszWeapon), m_oMenuState.m_iGearSlot == 0, false});
            l_oP.m_vFilters.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszArmor), m_oMenuState.m_iGearSlot == 1, false});
            l_oP.m_vFilters.push_back({l_oL.f_Tr(toms::STORE_TEXT::g_pszTabTalent), m_oMenuState.m_iGearSlot == 2, false});
            l_oP.m_strWornTitle = l_oL.f_Tr(toms::GEAR_TEXT::g_pszWorn);
            l_oP.m_vWorn.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszWeapon), m_oGear.f_Equipped().m_strWeaponId.empty() ? l_strNone : m_oItems.f_Name(m_oGear.f_Equipped().m_strWeaponId, m_oLocale), "", m_oMenuState.m_iGearSlot == 0 ? 1 : 0});
            l_oP.m_vWorn.push_back({l_oL.f_Tr(toms::STATUS_TEXT::g_pszArmor), m_oGear.f_Equipped().m_strArmorId.empty() ? l_strNone : m_oItems.f_Name(m_oGear.f_Equipped().m_strArmorId, m_oLocale), "", m_oMenuState.m_iGearSlot == 1 ? 1 : 0});
            l_oP.m_vWorn.push_back({l_oL.f_Tr(toms::STORE_TEXT::g_pszTabTalent), m_oGear.f_Equipped().m_strTalentId.empty() ? l_strNone : m_oItems.f_Name(m_oGear.f_Equipped().m_strTalentId, m_oLocale), "", m_oMenuState.m_iGearSlot == 2 ? 1 : 0});
            const auto l_vCells = f_GearCells();
            const int l_iSel = f_ClampSel(m_oMenuState.m_iGearSel, (int)l_vCells.size());
            for (size_t l_nI = 0; l_nI < l_vCells.size(); l_nI++)
                l_oP.m_vCells.push_back({f_ItemSprite(l_vCells[l_nI]), m_oItems.f_Name(l_vCells[l_nI], m_oLocale), "", (int)l_nI == l_iSel, f_Worn(m_oGear.f_Equipped(), l_vCells[l_nI]), false});
            if (l_vCells.empty()) l_oP.m_strEmptyText = f_TrParam(l_oL.f_Tr(toms::GEAR_TEXT::g_pszEmpty), toms::field::g_pszSlot, l_oL.f_Tr(m_oMenuState.m_iGearSlot == 0 ? toms::STATUS_TEXT::g_pszWeapon : m_oMenuState.m_iGearSlot == 1 ? toms::STATUS_TEXT::g_pszArmor : toms::STORE_TEXT::g_pszTabTalent));
            l_oP.m_strSelectHint = l_oL.f_Tr(toms::GEAR_TEXT::g_pszSelect);
            if (!l_vCells.empty()) {
                const sItemCell l_oC{sItemCell::Gear, l_vCells[l_iSel], 1};
                l_oP.m_bDetail = true;
                l_oP.m_strDIcon = f_ItemSprite(l_oC.m_strId);
                l_oP.m_strDName = m_oItems.f_Name(l_oC.m_strId, m_oLocale);
                l_oP.m_strDDesc = m_oItems.f_Desc(l_oC.m_strId, m_oLocale);
                if (!f_Worn(m_oGear.f_Equipped(), l_oC.m_strId)) l_fnCompare(l_oC.m_strId);
                else l_oP.m_strDNote = l_oL.f_Tr(toms::GEAR_TEXT::g_pszWorn);
                l_fnWeaponLines(l_oC.m_strId);
                std::vector<sItemButton> l_vBs;
                for (const sItemButton& l_oB : f_ItemButtons(l_oC)) if (l_oB.m_eAction != eItemAction::Drop) l_vBs.push_back(l_oB);
                l_fnButtonsUi(l_vBs);
            }
            break;
        }
        case eMenuTab::Items: {
            static const char* l_arrFilters[4] = {toms::ITEMS_TEXT::g_pszAll, toms::ITEMS_TEXT::g_pszUse, toms::PLAYER_TEXT::g_pszTabGear, toms::HUD_TEXT::g_pszKeys};
            for (int l_iI = 0; l_iI < 4; l_iI++) l_oP.m_vFilters.push_back({l_oL.f_Tr(l_arrFilters[l_iI]), l_iI == m_oMenuState.m_iItemFilter, false});
            const auto l_vCells = f_ItemCells();
            const int l_iSel = f_ClampSel(m_oMenuState.m_iItemSel, (int)l_vCells.size());
            for (size_t l_nI = 0; l_nI < l_vCells.size(); l_nI++) {
                const sItemCell& l_oC = l_vCells[l_nI];
                l_oP.m_vCells.push_back({f_ItemSprite(l_oC.m_strId), m_oItems.f_Name(l_oC.m_strId, m_oLocale), l_oC.m_iCount > 1 ? "x" + std::to_string(l_oC.m_iCount) : "", (int)l_nI == l_iSel,   // name-ok ("x3": shown text)
                                   l_oC.m_eKind == sItemCell::Gear && f_Worn(m_oGear.f_Equipped(), l_oC.m_strId), l_oC.m_eKind == sItemCell::Key || m_oItems.f_Important(l_oC.m_strId)});
            }
            if (l_vCells.empty()) l_oP.m_strEmptyText = l_oL.f_Tr(toms::INVENTORY_TEXT::g_pszEmptyTitle);
            l_oP.m_strSelectHint = l_oL.f_Tr(toms::ITEMS_TEXT::g_pszSelect);
            if (!l_vCells.empty()) l_fnItemDetail(l_vCells[l_iSel]);
            if (m_oMenuState.m_bDropConfirmOpen && !l_vCells.empty()) {
                l_oP.m_bConfirmOpen = true;
                l_oP.m_strConfirmQuestion = f_TrParam(l_oL.f_Tr(toms::ITEMS_TEXT::g_pszDropConfirm), toms::field::g_pszName, m_oItems.f_Name(l_vCells[l_iSel].m_strId, m_oLocale));
                l_oP.m_strYesLabel = l_oL.f_Tr(toms::INVENTORY_TEXT::g_pszDrop);
                l_oP.m_strNoLabel = l_oL.f_Tr(toms::MENU_TEXT::g_pszBack);
                l_oP.m_bConfirmYes = m_oMenuState.m_bDropConfirmYes;
            }
            break;
        }
        case eMenuTab::Cards: {   // monster cards (docs/gameplay/07_GAMEPLAY_PLAN.md §3): a grid of the monsters met | the record
            const auto l_vCells = f_CardCells();
            const int l_iSel = f_ClampSel(m_oMenuState.m_iCardSel, (int)l_vCells.size());
            int l_iHeld = 0;
            for (const auto& [l_strId, l_oR] : m_oMeta.m_mapCards) if (l_oR.m_iCopies > 0 && m_oData.m_mapEnemyTpl.count(l_strId)) l_iHeld++;
            l_oP.m_strWornTitle = f_TrParam(f_TrParam(l_oL.f_Tr(toms::CARDS_TEXT::g_pszCount), toms::field::g_pszN, std::to_string(l_iHeld)), toms::field::g_pszAll, std::to_string(m_oData.m_mapEnemyTpl.size()));
            for (size_t l_nI = 0; l_nI < l_vCells.size(); l_nI++) {
                const toms::sCardRecord& l_oR = m_oMeta.m_mapCards.at(l_vCells[l_nI]);
                const auto& l_jT = m_oData.m_mapEnemyTpl.at(l_vCells[l_nI]);
                l_oP.m_vCells.push_back({m_oArt.f_UiSprite(m_oArt.f_TypeSprite("monster", l_vCells[l_nI])), m_oLocale.f_Field(l_jT[toms::field::g_pszName]),
                                   l_oR.m_iCopies > 1 ? "x" + std::to_string(l_oR.m_iCopies) : "", (int)l_nI == l_iSel, false, l_oR.m_iCopies == 0});   // name-ok ("x3": shown text)
            }
            if (l_vCells.empty()) l_oP.m_strEmptyText = l_oL.f_Tr(toms::CARDS_TEXT::g_pszEmpty);
            l_oP.m_strSelectHint = l_oL.f_Tr(toms::CARDS_TEXT::g_pszSelect);
            if (!l_vCells.empty()) {
                const std::string& l_strId = l_vCells[l_iSel];
                const toms::sCardRecord& l_oR = m_oMeta.m_mapCards.at(l_strId);
                const auto& l_jT = m_oData.m_mapEnemyTpl.at(l_strId);
                l_oP.m_bDetail = true;
                l_oP.m_strDIcon = m_oArt.f_UiSprite(m_oArt.f_TypeSprite("monster", l_strId));
                l_oP.m_strDName = m_oLocale.f_Field(l_jT[toms::field::g_pszName]);
                l_oP.m_strDDesc = l_oR.m_iCopies > 0 ? l_oL.f_Tr(toms::CARDS_TEXT::g_pszHave) : l_oL.f_Tr(toms::CARDS_TEXT::g_pszNotYet);
                l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::CARDS_TEXT::g_pszCopies), std::to_string(l_oR.m_iCopies), "", 0});
                l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::CARDS_TEXT::g_pszDefeated), std::to_string(l_oR.m_iDefeated), "", 0});
                l_oP.m_vDLines.push_back({l_oL.f_Tr(toms::CARDS_TEXT::g_pszDefeatedBy), std::to_string(l_oR.m_iDefeatedBy), "", 0});
                l_oP.m_vDLines.push_back({toms::field::g_pszHP, std::to_string(l_jT.value(toms::field::g_pszHp, 0)), "", 0});
                l_oP.m_vDLines.push_back({toms::field::g_pszATK, std::to_string(l_jT.value(toms::field::g_pszAtk, 0)), "", 0});
                l_oP.m_vDLines.push_back({toms::field::g_pszDEF, std::to_string(l_jT.value(toms::field::g_pszDef, 0)), "", 0});
                // the training ground (docs/gameplay/16 §5): spend its card for fights in a row, a few runs a day
                const int l_iLeft = m_oBattleSys.f_TrainingRunsLeft();
                l_oP.m_vDButtons.push_back({f_TrParam(l_oL.f_Tr(l_iLeft > 0 ? toms::CARDS_TEXT::g_pszTrain : toms::CARDS_TEXT::g_pszTrainNone), toms::field::g_pszN, std::to_string(l_iLeft)),
                                       l_oR.m_iCopies > 0 && l_iLeft > 0});
            }
            break;
        }
        default:
            break;
    }
}

// The Cards tab's monsters: those with a record (met in a battle), the easiest first (HP, then attack, then id).
std::vector<std::string> toms::cGameUi::f_CardCells() const {
    std::vector<std::string> l_vOut;
    for (const auto& [l_strId, l_oR] : m_oMeta.m_mapCards) if (m_oData.m_mapEnemyTpl.count(l_strId)) l_vOut.push_back(l_strId);
    auto l_fnKey = [&](const std::string& l_strId) {
        const auto& l_jT = m_oData.m_mapEnemyTpl.at(l_strId);
        return std::make_tuple(l_jT.value(toms::field::g_pszHp, 0), l_jT.value(toms::field::g_pszAtk, 0), l_strId);
    };
    std::sort(l_vOut.begin(), l_vOut.end(), [&](const std::string& l_strA, const std::string& l_strB) { return l_fnKey(l_strA) < l_fnKey(l_strB); });
    return l_vOut;
}

void toms::cGameUi::f_OpenSaveLoad(int l_iMode) {
    m_oMenuState.m_bSaveLoadOpen = true;
    m_oMenuState.m_iSaveLoadMode = (l_iMode == 2 && m_oFileGate.f_DebugOn(toms::field::g_pszSaveDebugTab)) ? 2 : l_iMode == 1 ? 1 : 0;   // 2: Debug (debug.json)
    m_oMenuState.m_bSaveLoadConfirm = false;
    m_oMenuState.m_vSaveLoadSlots.clear();
    const std::string l_strDir = toms::f_DefaultSaveDir();
    for (int l_iI = 1; l_iI <= m_oTitle.f_SlotCount(); l_iI++) m_oMenuState.m_vSaveLoadSlots.push_back(toms::f_SummarizeSlot(l_strDir, l_iI));
    m_oMenuState.m_iSaveLoadSel = std::max(0, std::min(m_oSave.m_iActiveSlot - 1, (int)m_oMenuState.m_vSaveLoadSlots.size() - 1));
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
}

void toms::cGameUi::f_SaveLoadAsk(int l_iIndex) {
    if (l_iIndex < 0 || l_iIndex >= (int)m_oMenuState.m_vSaveLoadSlots.size()) return;
    m_oMenuState.m_iSaveLoadSel = l_iIndex;
    const bool l_bExists = m_oMenuState.m_vSaveLoadSlots[l_iIndex].m_bExists;
    if (m_oMenuState.m_iSaveLoadMode == 2) {   // Debug: "Clear" (a damaged save too); "No" preselected, as nothing comes back
        if (!l_bExists && !m_oMenuState.m_vSaveLoadSlots[l_iIndex].m_bDamaged) { m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }
        m_oMenuState.m_bSaveLoadConfirm = true;
        m_oMenuState.m_bSaveLoadConfirmYes = false;
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        return;
    }
    if (m_oMenuState.m_iSaveLoadMode == 1 && !l_bExists) { m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }   // nothing to load
    if (m_oMenuState.m_iSaveLoadMode == 0 && m_oMenuState.m_vSaveLoadSlots[l_iIndex].m_bNewer) { m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }   // a newer game's save stays
    m_oMenuState.m_bSaveLoadConfirm = true;
    // The safe answer is preselected wherever something is lost: overwriting a save, leaving the run.
    m_oMenuState.m_bSaveLoadConfirmYes = m_oMenuState.m_iSaveLoadMode == 0 && !l_bExists;
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
}

void toms::cGameUi::f_SaveLoadAnswer(bool l_bYes) {
    if (!m_oMenuState.m_bSaveLoadConfirm) return;
    m_oMenuState.m_bSaveLoadConfirm = false;
    if (!l_bYes) { m_oAudio.f_Play(toms::key::g_pszSfxCloseUi); return; }
    const int l_iSlot = m_oMenuState.m_iSaveLoadSel + 1;
    if (m_oMenuState.m_iSaveLoadMode == 2) {   // Debug: the slot's save and its backup deleted (docs/engine/26 §4.5)
        toms::f_DeleteSlot(toms::f_DefaultSaveDir(), l_iSlot);
        m_oMenuState.m_vSaveLoadSlots[m_oMenuState.m_iSaveLoadSel] = toms::f_SummarizeSlot(toms::f_DefaultSaveDir(), l_iSlot);
        f_RefreshSlots();   // the title's Continue list
        m_oShop.m_strToastMsg = f_TrParam(m_oLocale.f_Tr(toms::SAVELOAD_TEXT::g_pszCleared), toms::field::g_pszSlot, std::to_string(l_iSlot));
        m_oShop.m_iToastTimer = 1600;
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        return;
    }
    if (m_oMenuState.m_iSaveLoadMode == 0) {
        m_oSave.m_iActiveSlot = l_iSlot;
        m_oSave.m_bSlotReadOnly = false;   // the Save tab never offers a newer game's slot (saveLoadAsk)
        f_SaveCurrentRun();
        m_oMenuState.m_vSaveLoadSlots[m_oMenuState.m_iSaveLoadSel] = toms::f_SummarizeSlot(toms::f_DefaultSaveDir(), l_iSlot);
        m_oShop.m_strToastMsg = f_TrParam(m_oLocale.f_Tr(toms::SAVELOAD_TEXT::g_pszSaved), toms::field::g_pszSlot, std::to_string(l_iSlot));
        m_oShop.m_iToastTimer = 1600;
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    } else if (!f_ContinueFromSlot(l_iSlot)) {   // loading closes the menu (applyLoadedRun)
        m_oAudio.f_Play(toms::key::g_pszSfxDeny);
    }
}

void toms::cGameUi::f_BuildSaveLoadUi(toms::sUiSaveLoad& l_oV) const {
    const toms::cLocale& l_oL = m_oLocale;
    l_oV.m_bVisible = true;
    l_oV.m_strTitle = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszTitle);
    l_oV.m_strHint = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszHint);
    l_oV.m_strCloseLabel = l_oL.f_Tr(toms::MENU_TEXT::g_pszBack);
    l_oV.m_vModes.push_back({l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszSave), m_oMenuState.m_iSaveLoadMode == 0, false});
    l_oV.m_vModes.push_back({l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszLoad), m_oMenuState.m_iSaveLoadMode == 1, false});
    const bool l_bDebug = m_oMenuState.m_iSaveLoadMode == 2;
    if (m_oFileGate.f_DebugOn(toms::field::g_pszSaveDebugTab)) l_oV.m_vModes.push_back({l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszDebug), l_bDebug, false});
    if (l_bDebug) l_oV.m_strHint = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszDebugHint);
    for (size_t l_nI = 0; l_nI < m_oMenuState.m_vSaveLoadSlots.size(); l_nI++) {
        const toms::sSlotSummary& l_oS = m_oMenuState.m_vSaveLoadSlots[l_nI];
        toms::sUiSlot l_oC;
        l_oC.m_strTitle = l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszSlot) + " " + std::to_string(l_nI + 1);
        l_oC.m_bEmpty = !l_oS.m_bExists;
        if (l_oS.m_bExists) {
            const int l_iSec = std::max(0, l_oS.m_iPlayTimeSec);
            char l_pszT[32];
            std::snprintf(l_pszT, sizeof l_pszT, "%02d:%02d:%02d", l_iSec / 3600, (l_iSec / 60) % 60, l_iSec % 60);
            l_oC.m_strLine1 = (l_oS.m_strStageName.empty() ? l_oS.m_strStageId : l_oS.m_strStageName) + "   " + l_oL.f_Tr(toms::HUD_TEXT::g_pszLevel) + " " + std::to_string(l_oS.m_iLv) +
                      "   HP " + std::to_string(l_oS.m_iHp) + "/" + std::to_string(l_oS.m_iMaxhp) + "   " + std::to_string(l_oS.m_iGold) + "G";
            l_oC.m_strLine2 = l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszSavedAt) + " " + l_oS.m_strSavedAt + "    " + l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszPlayTime) + " " + l_pszT;
            if (l_oS.m_bFromBackup) l_oC.m_strLine2 += "    [" + l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszFromBackup) + "]";
            if (l_oS.m_bNewer) l_oC.m_strLine2 += "    [" + l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszNewer) + "]";
        } else if (l_oS.m_bDamaged) {
            l_oC.m_strLine1 = "[" + l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszDamaged) + "]";
        } else {
            l_oC.m_strLine1 = m_oMenuState.m_iSaveLoadMode == 1 ? l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszLoadEmpty) : "[" + l_oL.f_Tr(toms::CONTINUE_TEXT::g_pszEmpty) + "]";
        }
        if ((int)l_nI + 1 == m_oSave.m_iActiveSlot) l_oC.m_strTag = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszCurrent);
        l_oC.m_bSelected = (int)l_nI == m_oMenuState.m_iSaveLoadSel;
        l_oC.m_bEnabled = l_bDebug ? (l_oS.m_bExists || l_oS.m_bDamaged) : m_oMenuState.m_iSaveLoadMode == 0 ? !l_oS.m_bNewer : l_oS.m_bExists;
        if (l_bDebug && l_oC.m_bEnabled) l_oC.m_strAction = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszClear);
        l_oV.m_vCards.push_back(l_oC);
    }
    if (m_oMenuState.m_bSaveLoadConfirm && m_oMenuState.m_iSaveLoadSel < (int)m_oMenuState.m_vSaveLoadSlots.size()) {
        const std::string l_strSlot = std::to_string(m_oMenuState.m_iSaveLoadSel + 1);
        const bool l_bExists = m_oMenuState.m_vSaveLoadSlots[m_oMenuState.m_iSaveLoadSel].m_bExists;
        l_oV.m_bConfirmOpen = true;
        if (l_bDebug) {   // "Clear the data of slot 2?" -- Yes / No
            l_oV.m_strConfirmQuestion = f_TrParam(l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszClearConfirm), toms::field::g_pszSlot, l_strSlot);
            l_oV.m_strConfirmBody = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszClearBody);
            l_oV.m_strYesLabel = l_oL.f_Tr(toms::MENU_TEXT::g_pszYes);
        } else if (m_oMenuState.m_iSaveLoadMode == 1) {
            l_oV.m_strConfirmQuestion = f_TrParam(l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszLoadConfirm), toms::field::g_pszSlot, l_strSlot);
            l_oV.m_strConfirmBody = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszLoadBody);
            l_oV.m_strYesLabel = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszLoad);
        } else {
            l_oV.m_strConfirmQuestion = f_TrParam(l_oL.f_Tr(l_bExists ? toms::SAVELOAD_TEXT::g_pszOverwriteConfirm : toms::SAVELOAD_TEXT::g_pszSaveConfirm), toms::field::g_pszSlot, l_strSlot);
            l_oV.m_strConfirmBody = l_bExists ? l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszOverwriteBody) : "";
            l_oV.m_strYesLabel = l_oL.f_Tr(toms::SAVELOAD_TEXT::g_pszSave);
        }
        l_oV.m_strNoLabel = l_oL.f_Tr(l_bDebug ? toms::MENU_TEXT::g_pszNo : toms::SAVELOAD_TEXT::g_pszCancel);
        l_oV.m_bConfirmYes = m_oMenuState.m_bSaveLoadConfirmYes;
    }
}

