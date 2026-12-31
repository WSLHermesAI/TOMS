// town_trial.h -- a developer's test of the town (docs/gameplay/53_TOWN_REBUILD.md §6): rows on the notice board that say who is home and which
// houses stand, and that opens the jobs' levels, to look at the town and try its quests without playing the story. Flags of the run laid over the real ones
// (cRunStoryState::f_SetTrial): never saved, and not seen in the tower.
#pragma once

#include <functional>
#include <string>
#include <vector>

namespace toms {

class cLocale;
class cRunStoryState;
class cTownBonds;
class cTownWorkBook;
struct sTownBond;
struct sTownQuest;
struct sUiWorkRow;

struct sTownTrialData {
    cRunStoryState& m_oRun;
    cTownWorkBook& m_oBook;
    const cTownBonds& m_oBonds;
    cLocale& m_oLocale;
};

class cTownTrial : private sTownTrialData {
public:
    using sData = sTownTrialData;
    explicit cTownTrial(const sData& l_oD) : sTownTrialData(l_oD) {}

    void f_Read(const std::function<std::string(const std::string&)>& l_fnPlaceFlag);   // its rows: a village place -> its flag
    int f_Rows() const { return m_iFirst + (int)(m_vHomes.size() + m_vHouses.size()); }
    std::string f_Section(int l_iRow) const;                           // "": the same as the row before
    void f_Fill(int l_iRow, sUiWorkRow& l_oOut) const;
    void f_Do(int l_iRow, int l_iPick);                                // a choice of the row, from 1; 0: its next one

private:
    static constexpr int m_iFirst = 3;                                 // everything at once; the jobs' levels; monsters beaten
    struct sHome { std::string m_strFlag; std::vector<const sTownBond*> m_vWho; };   // who comes home together
    int f_HouseNow(const sTownQuest& l_oQ) const;                      // 1 a ruin, 2 being built, 3 it stands
    void f_SetHouse(const sTownQuest& l_oQ, int l_iPick);
    std::vector<sHome> m_vHomes;
    std::vector<const sTownQuest*> m_vHouses;
};

}  // namespace toms
