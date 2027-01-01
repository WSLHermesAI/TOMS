// item_book.cpp -- data/items.json (item_book.h)
#include "item_book.h"

#include "field_keys.h"   // toms::field
#include "game_helpers.h"   // f_TrParam
#include "game_names.h"   // toms::item_type, toms::key_prefix
#include "guard_names.h"
#include "text_keys.h"

namespace toms {

const nlohmann::json* cItemBook::f_Def(const std::string& l_strId) const {
    const auto l_itIt = m_mapDefs.find(l_strId);
    return l_itIt == m_mapDefs.end() ? nullptr : &l_itIt->second;
}

std::string cItemBook::f_Type(const std::string& l_strId) const {
    const nlohmann::json* l_pD = f_Def(l_strId);
    if (!l_pD) return std::string();
    return l_pD->value(field::g_pszType, l_strId.rfind(key_prefix::g_pszKeyItem, 0) == 0 ? std::string(item_type::g_pszKey) : std::string(item_type::g_pszConsumable));
}

bool cItemBook::f_Important(const std::string& l_strId) const {
    const nlohmann::json* l_pD = f_Def(l_strId);
    return l_pD && l_pD->value(field::g_pszImportant, false);
}

int cItemBook::f_Price(const std::string& l_strId) const {
    const nlohmann::json* l_pD = f_Def(l_strId);
    return l_pD ? l_pD->value(field::g_pszPrice, -1) : -1;
}

const nlohmann::json& cItemBook::f_Stats(const std::string& l_strId) const {
    static const nlohmann::json l_jNone = nlohmann::json::object();
    const nlohmann::json* l_pD = f_Def(l_strId);
    if (!l_pD) return l_jNone;
    if (l_pD->contains(field::g_pszStats) && (*l_pD)[field::g_pszStats].is_object()) return (*l_pD)[field::g_pszStats];
    if (l_pD->contains(field::g_pszEffect) && (*l_pD)[field::g_pszEffect].is_object()) return (*l_pD)[field::g_pszEffect];   // the pre-2026-10 shape
    return l_jNone;
}

bool cItemBook::f_AutoUse(const std::string& l_strId) const {
    const nlohmann::json* l_pD = f_Def(l_strId);
    return l_pD && l_pD->value(field::g_pszAutoUse, false);
}

std::string cItemBook::f_WarpTo(const std::string& l_strId) const {
    const nlohmann::json* l_pD = f_Def(l_strId);
    return l_pD ? l_pD->value(field::g_pszWarpTo, std::string()) : std::string();
}

std::string cItemBook::f_Text(const nlohmann::json& l_jJ, const cLocale& l_oLocale) {
    if (l_jJ.is_string()) return l_oLocale.f_Tr(l_jJ.get<std::string>());   // a text.json key (an unknown key reads as itself)
    return l_oLocale.f_Field(l_jJ);
}

std::string cItemBook::f_Name(const std::string& l_strId, const cLocale& l_oLocale) const {
    const nlohmann::json* l_pD = f_Def(l_strId);
    if (!l_pD || !l_pD->contains(field::g_pszName)) return l_strId;
    const std::string l_strS = f_Text((*l_pD)[field::g_pszName], l_oLocale);
    return l_strS.empty() ? l_strId : l_strS;
}

std::string cItemBook::f_Desc(const std::string& l_strId, const cLocale& l_oLocale) const {
    const nlohmann::json* l_pD = f_Def(l_strId);
    if (!l_pD || !l_pD->contains(field::g_pszDesc)) return "";
    std::string l_strOut = f_Text((*l_pD)[field::g_pszDesc], l_oLocale);
    if (const int l_iGuard = l_pD->value(field::g_pszDefendSeconds, 0); l_iGuard > 0)   // what it adds to Defend (docs/gameplay/41 §3)
        l_strOut += " " + game_detail::f_TrParam(l_oLocale.f_Tr(ITEM_TEXT::g_pszDefendSeconds), field::g_pszN, std::to_string(l_iGuard));
    return l_strOut;
}

sStatChange cItemBook::f_StatChange(const nlohmann::json& l_jStats, const std::vector<std::string>& l_vAttrIds) {
    auto l_fnNum = [&](const char* l_pszK) { return l_jStats.contains(l_pszK) && l_jStats[l_pszK].is_number() ? l_jStats[l_pszK].get<int>() : 0; };
    sStatChange l_oC;
    l_oC.m_bHasHp = l_jStats.contains(field::g_pszHp);
    l_oC.m_bHasMaxhp = l_jStats.contains(field::g_pszMaxhp);
    l_oC.m_bHasExp = l_jStats.contains(field::g_pszExp);
    l_oC.m_bWarp = l_jStats.contains(field::g_pszWarp);
    l_oC.m_iHp = l_fnNum(field::g_pszHp);
    l_oC.m_bHasMp = l_jStats.contains(field::g_pszMp);
    l_oC.m_iMp = l_fnNum(field::g_pszMp);
    l_oC.m_iMaxhp = l_fnNum(field::g_pszMaxhp);
    l_oC.m_iAtk = l_fnNum(field::g_pszAtk);
    l_oC.m_iDef = l_fnNum(field::g_pszDef);
    l_oC.m_iGold = l_fnNum(field::g_pszGold);
    l_oC.m_iExp = l_fnNum(field::g_pszExp);
    l_oC.m_iKeyYellow = l_fnNum(field::g_pszKeyYellow);
    l_oC.m_iKeyBlue = l_fnNum(field::g_pszKeyBlue);
    l_oC.m_iKeyRed = l_fnNum(field::g_pszKeyRed);
    for (const std::string& l_strA : l_vAttrIds) l_oC.m_mapAttrs[l_strA] = l_fnNum(l_strA.c_str());
    return l_oC;
}

}  // namespace toms
