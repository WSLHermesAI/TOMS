// player_menu.cpp -- the player menu, part of cGameUi (game_ui_system.h): opened and closed, its cursor, what its buttons do, the cells of its grids.
#include "game_ui_system.h"

#include "game_helpers.h"
#include "Audio.h"
#include "battle_system.h"
#include "equipment_system.h"
#include "event_bus.h"
#include "field_keys.h"
#include "file_gate.h"
#include "game.h"
#include "game_content.h"
#include "game_events.h"
#include "game_names.h"
#include "hero_mover.h"
#include "hero_progress.h"
#include "item_book.h"
#include "menu_rows.h"
#include "menu_state.h"
#include "overlays.h"
#include "owned_gear.h"
#include "player.h"
#include "player_menu_rules.h"
#include "player_stats.h"
#include "res_keys.h"
#include "save_system.h"
#include "story_system.h"
#include "ui_names.h"
#include "ui_parts.h"

#include <algorithm>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

using namespace toms::game_detail;

void toms::cGameUi::f_OpenPlayerMenu(int l_iTab) {
    if (!m_oMenuState.m_bInGameMenuOpen) {
        m_oMenuState.m_bInGameMenuOpen = true;
        m_oMenuState.m_eInGameMenuPage = eInGameMenuPage::Main;
        m_oMenuState.m_iInGameMenuSel = 0;
        m_oMenuState.m_bInGameLangConfirmOpen = false;
        m_oMenuState.m_bDropConfirmOpen = false;
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    }
    m_oMenuState.m_bWeaponInfoOpen = false;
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
    m_oMenuState.m_bWeaponInfoOpen = false;
    m_oStats.f_Draft().clear();   // points not confirmed are not kept
    m_oAudio.f_Play(toms::key::g_pszSfxCloseUi);
}

void toms::cGameUi::f_ToggleInventory() {
    if (m_oMenuState.m_bInGameMenuOpen && m_oMenuState.m_eMenuTab == eMenuTab::Items) { f_ClosePlayerMenu(); return; }
    m_oMenuState.m_bWeaponInfoOpen = false;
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
        m_oMenuState.m_bWeaponInfoOpen = false;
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
        if (l_bWeapon) l_vOut.push_back({eItemAction::Info, true});   // its details (weapon_info.h)
        l_vOut.push_back({eItemAction::Drop, toms::f_CanDrop(l_bImportant, l_bIsWorn)});
    }
    return l_vOut;
}

std::string toms::cGameUi::f_MarkedWeapon() const {
    std::string l_strId;
    if (m_oMenuState.m_eMenuTab == eMenuTab::Gear) {
        const auto l_vCells = f_GearCells();
        if (!l_vCells.empty()) l_strId = l_vCells[(size_t)f_ClampSel(m_oMenuState.m_iGearSel, (int)l_vCells.size())];
    } else if (m_oMenuState.m_eMenuTab == eMenuTab::Items) {
        const auto l_vCells = f_ItemCells();
        if (!l_vCells.empty()) l_strId = l_vCells[(size_t)f_ClampSel(m_oMenuState.m_iItemSel, (int)l_vCells.size())].m_strId;
    }
    const auto l_itDef = m_oData.m_mapEquipmentDefs.find(l_strId);
    return l_itDef != m_oData.m_mapEquipmentDefs.end() && l_itDef->second.m_eSlot == toms::eEquipmentSlot::Weapon ? l_strId : std::string();
}

void toms::cGameUi::f_RunItemAction(const sItemCell& l_oC, eItemAction l_eA) {
    switch (l_eA) {
        case eItemAction::Use: {
            // The last copy goes, so the stack keeps its place in the grid (cells follow first pickups).
            auto l_itIt = std::find(m_oPl.m_vInv.rbegin(), m_oPl.m_vInv.rend(), l_oC.m_strId);
            if (l_itIt == m_oPl.m_vInv.rend()) return;
            m_oPl.m_vInv.erase(std::next(l_itIt).base());
            const std::string l_strStage = m_strCurStage;
            m_oStory.f_UseItem(l_oC.m_strId);
            m_oBus.f_Publish(toms::sProgressChanged{});
            if (m_strCurStage != l_strStage) f_ClosePlayerMenu();   // a scroll took the player to another floor
            break;
        }
        case eItemAction::Equip:
            m_oProgress.f_EquipGear(l_oC.m_strId);
            m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
            break;
        case eItemAction::Info:
            m_oMenuState.m_bWeaponInfoOpen = true;
            m_oMenuState.m_iWeaponInfoScroll = 0;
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

void toms::cGameUi::f_PlayerMenuMove(int l_iDx, int l_iDy) {
    if (!m_oMenuState.m_bInGameMenuOpen) return;
    if (m_oMenuState.m_bSaveLoadOpen) {
        if (m_oMenuState.m_bSaveLoadConfirm) { if (l_iDx != 0 || l_iDy != 0) m_oMenuState.m_bSaveLoadConfirmYes = !m_oMenuState.m_bSaveLoadConfirmYes; return; }
        const int l_iN = (int)m_oMenuState.m_vSaveLoadSlots.size();
        if (l_iDy != 0 && l_iN > 0) m_oMenuState.m_iSaveLoadSel = ((m_oMenuState.m_iSaveLoadSel + l_iDy) % l_iN + l_iN) % l_iN;
        if (l_iDx != 0) f_PlayerMenuTab(l_iDx);
        return;
    }
    if (m_oMenuState.m_bWeaponInfoOpen) { m_oMenuState.m_iWeaponInfoScroll += l_iDy; return; }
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
    if (m_oMenuState.m_bWeaponInfoOpen) { f_PlayerMenuEvent(toms::ui::g_pszPmInfoClose, 0); return; }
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
    if (m_oMenuState.m_bWeaponInfoOpen) { f_PlayerMenuEvent(toms::ui::g_pszPmInfoClose, 0); return; }
    if (m_oMenuState.m_bDropConfirmOpen) { m_oMenuState.m_bDropConfirmOpen = false; m_oAudio.f_Play(toms::key::g_pszSfxCloseUi); return; }
    if (m_oMenuState.m_eMenuTab == eMenuTab::System) { f_InGameMenuBack(); return; }   // confirm -> page -> close
    f_ClosePlayerMenu();
}

void toms::cGameUi::f_PlayerMenuEvent(const std::string& l_strName, int l_iArg) {
    if (!m_oMenuState.m_bInGameMenuOpen) return;
    if (m_oMenuState.m_bWeaponInfoOpen) {   // a weapon's details: modal over the menu; its key closes it too
        if (l_strName != toms::ui::g_pszPmInfoClose && l_strName != toms::ui::g_pszPmInfo) return;
        m_oMenuState.m_bWeaponInfoOpen = false;
        m_oAudio.f_Play(toms::key::g_pszSfxCloseUi);
        return;
    }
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
    if (l_strName == toms::ui::g_pszPmInfo) {
        if (const std::string l_strWeapon = f_MarkedWeapon(); !l_strWeapon.empty()) f_RunItemAction({sItemCell::Gear, l_strWeapon, 1}, eItemAction::Info);
        return;
    }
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
