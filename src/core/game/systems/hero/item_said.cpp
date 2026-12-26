// item_said.cpp -- see item_said.h.
#include "item_said.h"

#include "field_keys.h"
#include "item_book.h"
#include "localization.h"
#include "text_keys.h"

namespace toms {

std::string f_ItemSaid(const std::string& l_strName, const sStatChange& l_oFor, const sHeroNumbers& l_oWas, const sHeroNumbers& l_oNow, const cLocale& l_oLocale) {
    std::string l_strAll;
    auto l_fnAdd = [&](const std::string& l_strWhat, int l_iWas, int l_iNow, int l_iMost) {   // l_iMost: of how many (0: no most)
        if (!l_strAll.empty()) l_strAll += "  ";
        l_strAll += l_strWhat + " " + std::to_string(l_iNow);
        if (l_iMost > 0) l_strAll += "/" + std::to_string(l_iMost);
        if (l_iNow != l_iWas) l_strAll += std::string(" (") + (l_iNow > l_iWas ? "+" : "") + std::to_string(l_iNow - l_iWas) + ")";
    };
    if (l_oFor.m_bHasHp || l_oFor.m_bHasMaxhp) l_fnAdd("HP", l_oWas.m_iHp, l_oNow.m_iHp, l_oNow.m_iMaxHp);
    if (l_oFor.m_bHasMp) l_fnAdd("MP", l_oWas.m_iMp, l_oNow.m_iMp, l_oNow.m_iMaxMp);
    if (l_oFor.m_iAtk != 0) l_fnAdd(l_oLocale.f_Tr(STAT_TEXT::g_pszEffectAtk), l_oWas.m_iAtk, l_oNow.m_iAtk, 0);
    if (l_oFor.m_iDef != 0) l_fnAdd(l_oLocale.f_Tr(STAT_TEXT::g_pszEffectDef), l_oWas.m_iDef, l_oNow.m_iDef, 0);
    for (const auto& [l_strId, l_iN] : l_oFor.m_mapAttrs) {
        const auto l_itWas = l_oWas.m_mapAttrs.find(l_strId), l_itNow = l_oNow.m_mapAttrs.find(l_strId);
        if (l_iN != 0) l_fnAdd(l_oLocale.f_Tr("stat." + l_strId + ".name"), l_itWas != l_oWas.m_mapAttrs.end() ? l_itWas->second : 0, l_itNow != l_oNow.m_mapAttrs.end() ? l_itNow->second : 0, 0);   // name-ok: a text key made from the attribute's id
    }
    if (l_oFor.m_iGold != 0) l_fnAdd(l_oLocale.f_Tr(STATUS_TEXT::g_pszGold), l_oWas.m_iGold, l_oNow.m_iGold, 0);
    if (l_oFor.m_bHasExp) l_strAll += (l_strAll.empty() ? "" : "  ") + std::string("EXP +") + std::to_string(l_oFor.m_iExp);   // (a level up starts the count again)
    return l_strAll.empty() ? l_strAll : l_strName + "  " + l_strAll;
}

}  // namespace toms
