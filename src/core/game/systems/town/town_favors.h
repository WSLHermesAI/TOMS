// town_favors.h -- what the town's people give and ask for (docs/gameplay/40_TOWN_PEOPLE.md §6; assets/data/town_people.json): a small gift, once,
// at the first talk after the rescue, and requests, one at a time in the whole town. Both are pages put before the
// person's own talk; their actions are a dialogue's (story_actions.h), so the game's talk gives and takes. What was
// given, asked and done is the run's flags. Rules only (unit.town_folk_test).
#pragma once

#include "town_people.h"

#include <json.hpp>

#include <map>
#include <string>
#include <vector>

namespace toms {

struct sTownRequest {
    std::string m_strId, m_strWho, m_strItem;     // who: a person's id
    int m_iCount = 1;
    nlohmann::json m_jAsk, m_jThanks;             // {language: text}
    nlohmann::json m_jReward;                     // a dialogue's actions
};

struct sTownGift { nlohmann::json m_jWords, m_jActions; };

struct sTownFavorLabels { std::string m_strThanks, m_strGive, m_strLater, m_strOk; };   // the choices' words, in the player's language

class cTownFavors {
public:
    void f_Load(const nlohmann::json& l_jFile);   // data/town_people.json: each person's "gift", "requests"
    const std::vector<sTownRequest>& f_Requests() const { return m_vRequests; }
    const std::map<std::string, sTownGift>& f_Gifts() const { return m_mapGifts; }

    // The one open now, or null: the one already asked; else the first not done of somebody home the hero has talked to
    // (none between one done and the next climb)
    const sTownRequest* f_Open(const sTownPeople& l_oPeople, const cRescueBook& l_oBook, const cRescueBook::tFlag& l_fnFlag) const;
    static bool f_Asked(const sTownRequest& l_oR, const cRescueBook::tFlag& l_fnFlag) { return l_fnFlag(f_Flag(m_pszAsk, l_oR.m_strId)); }

    // A person's own talk with their gift, or their request, before it; false: neither, as it was
    bool f_Dress(nlohmann::json& l_jTalk, const std::string& l_strWho, bool l_bRescued, const sTownRequest* l_pOpen, const cRescueBook::tFlag& l_fnFlag, const sTownFavorLabels& l_oLabels) const;

private:
    static const char* const m_pszAsk;
    static std::string f_Flag(const char* l_pszPrefix, const std::string& l_strId) { return l_pszPrefix + l_strId; }
    std::map<std::string, sTownGift> m_mapGifts;   // by the person's id
    std::vector<sTownRequest> m_vRequests;         // in the order they come
};

}  // namespace toms
