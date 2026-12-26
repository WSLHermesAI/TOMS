// story_system_items.cpp -- game_inventory.cpp's code, part of cStorySystem (see story_system.h).
#include "story_system.h"

#include "Audio.h"
#include "battle_signals.h"
#include "event_bus.h"
#include "game_art.h"
#include "game_events.h"
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "hero_progress.h"
#include "item_book.h"
#include "item_said.h"
#include "localization.h"
#include "player.h"
#include "player_stats.h"
#include "res_keys.h"
#include "text_keys.h"   // toms::<GROUP>_TEXT: every line of text by its key
#include "vfs.h"

#include <json.hpp>

#include <algorithm>
#include <cstdlib>
#include <string>

// ---------- weapons and gear (toms::cWeaponLevels, toms::cOwnedGear) ----------

void toms::cStorySystem::f_ApplyStats(const std::string& l_strId, const nlohmann::json& l_jEff) {
    const toms::sStatChange l_oC = toms::cItemBook::f_StatChange(l_jEff, m_oStats.f_AttrIds());
    if (l_oC.m_bHasHp)    m_oPl.m_iHp = std::min(m_oProgress.f_EffectiveMaxHp(), m_oPl.m_iHp + l_oC.m_iHp);
    if (l_oC.m_bHasMp)    m_oProgress.f_GainMp(l_oC.m_iMp);
    if (l_oC.m_bHasMaxhp) { m_oPl.m_iMaxhp += l_oC.m_iMaxhp; m_oPl.m_iHp += l_oC.m_iMaxhp; }
    m_oPl.m_iAtk += l_oC.m_iAtk;
    m_oPl.m_iDef += l_oC.m_iDef;
    m_oPl.m_iGold += l_oC.m_iGold;
    m_oPl.m_iKeyYellow += l_oC.m_iKeyYellow;
    m_oPl.m_iKeyBlue   += l_oC.m_iKeyBlue;
    m_oPl.m_iKeyRed    += l_oC.m_iKeyRed;
    for (const auto& [l_strA, l_iN] : l_oC.m_mapAttrs) m_oPl.m_mapAttrs[l_strA] += l_iN;
    if (l_oC.m_bHasExp) m_oProgress.f_GainExp(l_oC.m_iExp);
    if (l_oC.m_bWarp) {
        const std::string l_strDst = m_oItems.f_WarpTo(l_strId);
        if (!l_strDst.empty() && toms::f_VfsExists(m_oArt.f_PathFor(toms::pattern::g_pszStage, l_strDst))) m_oBus.f_Publish(sFloorAsked{l_strDst});
    }
}

void toms::cStorySystem::f_ApplyItem(const std::string& l_strId) {
    if (!m_oItems.f_Def(l_strId)) return;
    f_ApplyStats(l_strId, m_oItems.f_Stats(l_strId));
    m_oAudio.f_Play(toms::key::g_pszSfxGetItem);
}

void toms::cStorySystem::f_UseItem(const std::string& l_strId) {
    if (!m_oItems.f_Def(l_strId)) return;
    const toms::sHeroNumbers l_oWas = m_oProgress.f_Numbers();
    f_ApplyItem(l_strId);
    const std::string l_strSaid = toms::f_ItemSaid(m_oItems.f_Name(l_strId, m_oLocale), toms::cItemBook::f_StatChange(m_oItems.f_Stats(l_strId), m_oStats.f_AttrIds()), l_oWas, m_oProgress.f_Numbers(), m_oLocale);
    if (!l_strSaid.empty()) m_oBus.f_Publish(toms::sToast{l_strSaid, 2400, true});
}

void toms::cStorySystem::f_ReceiveItem(const std::string& l_strId) {
    if (!m_oItems.f_Def(l_strId)) { m_oPl.m_vInv.push_back(l_strId); return; }
    const std::string l_strType = m_oItems.f_Type(l_strId);
    if (l_strType == toms::item_type::g_pszKey || m_oItems.f_AutoUse(l_strId)) f_ApplyItem(l_strId);
    else if (m_oProgress.f_IsGearType(l_strType)) { m_oProgress.f_OwnGear(l_strId, false); m_oAudio.f_Play(toms::key::g_pszSfxGetItem); }
    else m_oPl.m_vInv.push_back(l_strId);
}

void toms::cStorySystem::f_DebugGive(const std::string& l_strId) {
    if (l_strId.rfind("gold:", 0) == 0) { m_oPl.m_iGold += std::atoi(l_strId.c_str() + 5); return; }
    if (l_strId.rfind("crystals:", 0) == 0) { m_oPl.m_iCrystals += std::max(0, std::atoi(l_strId.c_str() + 9)); return; }
    if (l_strId.rfind("exp:", 0) == 0) { m_oProgress.f_GainExp(std::atoi(l_strId.c_str() + 4)); return; }
    if (l_strId.rfind("points:", 0) == 0) { m_oPl.m_iAttrPoints += std::max(0, std::atoi(l_strId.c_str() + 7)); return; }
    f_ReceiveItem(l_strId);
}

void toms::cStorySystem::f_ResetAttrs() { m_oStats.f_ResetAttrs(m_oPl.m_mapAttrs, m_oPl.m_iLv); }

// The Status tab's points (the owner 2026-10-24): + and - only move points in a draft, which the screen shows; Confirm
// makes them the attributes and saves the run at once, Reset (or closing the menu) drops them.
void toms::cStorySystem::f_SpendAttrPoint(int l_iIndex) {
    m_oAudio.f_Play(m_oStats.f_Spend(l_iIndex, m_oPl.m_iAttrPoints) ? toms::key::g_pszSfxConfirmClick : toms::key::g_pszSfxDeny);
}

void toms::cStorySystem::f_UnspendAttrPoint(int l_iIndex) {
    if (l_iIndex < 0 || l_iIndex >= (int)m_oStats.f_Defs().size()) return;
    m_oAudio.f_Play(m_oStats.f_Unspend(l_iIndex) ? toms::key::g_pszSfxConfirmClick : toms::key::g_pszSfxDeny);
}

void toms::cStorySystem::f_ConfirmAttrPoints() {
    if (m_oStats.f_Confirm(m_oPl.m_mapAttrs, m_oPl.m_iAttrPoints) <= 0) { m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }
    m_oBus.f_Publish(toms::sProgressChanged{});
    m_oBus.f_Publish(sSaveAsked{});   // kept now, not at the next autosave
    m_oBus.f_Publish(toms::sNotify{m_oLocale.f_Tr(toms::STATUS_TEXT::g_pszPointsSaved)});
    m_oAudio.f_Play(toms::key::g_pszSfxGetItem);
}

void toms::cStorySystem::f_ResetAttrDraft() {
    if (m_oStats.f_ResetDraft()) m_oAudio.f_Play(toms::key::g_pszSfxCloseUi);
}
