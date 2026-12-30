// town_bonds.h -- the villagers' affinity (docs/gameplay/51_TOWN_BONDS.md; assets/data/town_bonds.json): what was done for each of them, the
// errands they ask for again and again, and the steps (10, 30, ...) at which a scene and a reward come. The affinity is not
// kept: it is counted from the quests, requests and errands done (the run's record), so an older save has it at once.
// Rules only: no game, no window (unit.town_bonds_test).
#pragma once

#include "town_work_book.h"

#include <json.hpp>

#include <functional>
#include <string>
#include <vector>

namespace toms {

struct sTownBond {
    std::string m_strWho, m_strNameKey, m_strPlace;   // the villager's id, name (a line of text's key), village place (whose flag brings them home)
    std::vector<sTownQuest> m_vErrands;               // in turn
    std::vector<nlohmann::json> m_vRewards;           // one a step
    std::vector<std::string> m_vRequests;             // the requests they make in the town, by id
    std::vector<std::pair<std::string, int>> m_vQuests;   // the board's quests for them, by id, and their points
};

struct sBondStep { int m_iWho = -1, m_iStep = -1; };   // who: f_People's; step: f_Steps'

class cTownBonds {
public:
    static constexpr int m_iMost = 100;
    void f_Load(const nlohmann::json& l_jFile, const nlohmann::json& l_jPeople, const std::vector<sTownQuest>& l_vQuests);
    void f_SetRecord(sWorkRecord l_oR, std::function<bool(const std::string&)> l_fnHome) { m_oRec = std::move(l_oR); m_fnHome = std::move(l_fnHome); }

    const std::vector<sTownBond>& f_People() const { return m_vPeople; }
    const std::vector<int>& f_Steps() const { return m_vSteps; }
    int f_ErrandPoints() const { return m_iErrand; }
    const sTownBond* f_Of(const std::string& l_strWho) const;
    bool f_Home(const sTownBond& l_oB) const { return !m_fnHome || m_fnHome(l_oB.m_strPlace); }
    int f_Points(const sTownBond& l_oB) const;                          // 0..100
    int f_Next(const sTownBond& l_oB) const;                            // the next step's points; 0: all reached

    const sTownQuest* f_Errand(const sTownBond& l_oB) const;            // theirs now; null: they are at 100
    void f_TakeErrand(const cTownWorkBook& l_oBook, const sTownBond& l_oB) const;   // another one taken before is dropped: one at a time
    void f_FinishErrand(const sTownBond& l_oB) const;

    sBondStep f_Pending() const;                                        // a step reached whose scene and reward are still to come
    std::string f_Scene(const sBondStep& l_oS) const;
    void f_Given(const sBondStep& l_oS) const;

private:
    std::string f_Seen(const sTownBond& l_oB, size_t l_nStep) const;
    std::vector<sTownBond> m_vPeople;
    std::vector<int> m_vSteps;
    int m_iErrand = 10, m_iRequest = 10;
    sWorkRecord m_oRec;
    std::function<bool(const std::string&)> m_fnHome;                   // a village place: is it open
};

}  // namespace toms
