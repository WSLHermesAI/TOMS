// town_favors.cpp -- see town_favors.h.
#include "town_favors.h"

#include "field_keys.h"
#include "game_names.h"

#include <algorithm>

namespace toms {
namespace {

nlohmann::json f_FlagOn(const std::string& l_strFlag) { return {{field::g_pszType, story_action::g_pszSetFlag}, {field::g_pszFlag, l_strFlag}}; }

nlohmann::json f_Choice(const std::string& l_strLabel, const std::string& l_strNext, nlohmann::json l_jActions) {
    nlohmann::json l_jC = {{field::g_pszLabel, l_strLabel}, {field::g_pszNext, nullptr}, {field::g_pszActions, std::move(l_jActions)}};
    if (!l_strNext.empty()) l_jC[field::g_pszNext] = l_strNext;
    return l_jC;
}

nlohmann::json f_Page(const nlohmann::json& l_jText, nlohmann::json l_jChoices) { return {{field::g_pszText, l_jText}, {field::g_pszChoices, std::move(l_jChoices)}}; }

}  // namespace

const char* const cTownFavors::m_pszAsk = key_prefix::g_pszTownAsk;

void cTownFavors::f_Load(const nlohmann::json& l_jFile) {
    m_mapGifts.clear();
    m_vRequests.clear();
    if (!l_jFile.is_object()) return;
    const nlohmann::json l_jPeople = l_jFile.value(field::g_pszPeople, nlohmann::json::array()), l_jAsks = l_jFile.value(field::g_pszRequests, nlohmann::json::array());
    for (const nlohmann::json& l_jP : l_jPeople) {
        const auto l_itG = l_jP.find(field::g_pszGift);
        if (l_itG != l_jP.end()) m_mapGifts[l_jP.value(field::g_pszId, std::string())] = {l_itG->value(field::g_pszText, nlohmann::json::object()), l_itG->value(field::g_pszActions, nlohmann::json::array())};
    }
    for (const nlohmann::json& l_jR : l_jAsks)
        m_vRequests.push_back({l_jR.value(field::g_pszId, std::string()), l_jR.value(field::g_pszWho, std::string()), l_jR.value(field::g_pszItem, std::string()), std::max(1, l_jR.value(field::g_pszCount, 1)),
                               l_jR.value(field::g_pszAsk, nlohmann::json::object()), l_jR.value(field::g_pszThanks, nlohmann::json::object()), l_jR.value(field::g_pszActions, nlohmann::json::array())});
}

const sTownRequest* cTownFavors::f_Open(const sTownPeople& l_oPeople, const cRescueBook& l_oBook, const cRescueBook::tFlag& l_fnFlag) const {
    if (l_oBook.f_Rows().size() != l_oPeople.m_vPeople.size()) return nullptr;
    const bool l_bRest = l_fnFlag(run_flag::g_pszTownRest);
    const sTownRequest* l_pFirst = nullptr;
    for (const sTownRequest& l_oR : m_vRequests) {
        if (l_fnFlag(f_Flag(key_prefix::g_pszTownDone, l_oR.m_strId))) continue;
        bool l_bHere = false;
        for (size_t l_nI = 0; l_nI < l_oPeople.m_vPeople.size(); l_nI++) l_bHere |= l_oPeople.m_vPeople[l_nI].m_strId == l_oR.m_strWho && l_oBook.f_Rows()[l_nI].m_bHome && l_oBook.f_Rows()[l_nI].m_bMet;
        if (!l_bHere) continue;
        if (f_Asked(l_oR, l_fnFlag)) return &l_oR;   // (somebody rescued since, earlier in the list, waits)
        if (!l_pFirst && !l_bRest) l_pFirst = &l_oR;
    }
    return l_pFirst;
}

bool cTownFavors::f_Dress(nlohmann::json& l_jTalk, const std::string& l_strWho, bool l_bRescued, const sTownRequest* l_pOpen, const cRescueBook::tFlag& l_fnFlag, const sTownFavorLabels& l_oLabels) const {
    if (!l_jTalk.is_object()) return false;
    const auto l_itS = l_jTalk.find(field::g_pszStart);
    const std::string l_strOwn = l_itS != l_jTalk.end() && l_itS->is_string() ? l_itS->get<std::string>() : std::string();   // ("": the talk ends after the page)
    nlohmann::json& l_jNodes = l_jTalk[field::g_pszNodes];
    const auto l_itG = m_mapGifts.find(l_strWho);
    const std::string l_strGiven = f_Flag(key_prefix::g_pszTownGift, l_strWho);
    if (l_bRescued && l_itG != m_mapGifts.end() && !l_fnFlag(l_strGiven)) {
        nlohmann::json l_jDo = nlohmann::json::array({f_FlagOn(l_strGiven)});
        for (const nlohmann::json& l_jA : l_itG->second.m_jActions) l_jDo.push_back(l_jA);
        l_jNodes[town_node::g_pszGift] = f_Page(l_itG->second.m_jWords, nlohmann::json::array({f_Choice(l_oLabels.m_strThanks, l_strOwn, std::move(l_jDo))}));
        l_jTalk[field::g_pszStart] = town_node::g_pszGift;
        return true;
    }
    if (!l_pOpen || l_pOpen->m_strWho != l_strWho) return false;
    const nlohmann::json l_jItem = {{field::g_pszItemId, l_pOpen->m_strItem}, {field::g_pszCount, l_pOpen->m_iCount}};
    nlohmann::json l_jTake = l_jItem, l_jHeld = l_jItem;
    l_jTake[field::g_pszType] = story_action::g_pszTake;
    l_jHeld[field::g_pszType] = condition_type::g_pszItemHeld;
    nlohmann::json l_jDo = nlohmann::json::array({std::move(l_jTake), f_FlagOn(f_Flag(key_prefix::g_pszTownDone, l_pOpen->m_strId)), f_FlagOn(run_flag::g_pszTownRest)});
    for (const nlohmann::json& l_jA : l_pOpen->m_jReward) l_jDo.push_back(l_jA);
    nlohmann::json l_jGive = f_Choice(l_oLabels.m_strGive, town_node::g_pszThanks, std::move(l_jDo));
    l_jGive[field::g_pszRequires] = std::move(l_jHeld);
    l_jNodes[town_node::g_pszAsk] = f_Page(l_pOpen->m_jAsk, nlohmann::json::array({std::move(l_jGive), f_Choice(l_oLabels.m_strLater, l_strOwn, nlohmann::json::array({f_FlagOn(f_Flag(m_pszAsk, l_pOpen->m_strId))}))}));
    l_jNodes[town_node::g_pszThanks] = f_Page(l_pOpen->m_jThanks, nlohmann::json::array({f_Choice(l_oLabels.m_strOk, l_strOwn, nlohmann::json::array())}));
    l_jTalk[field::g_pszStart] = town_node::g_pszAsk;
    return true;
}

}  // namespace toms
