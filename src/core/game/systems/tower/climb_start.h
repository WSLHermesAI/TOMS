// climb_start.h -- where a climb starts (the owner, 2026-12-31; docs/gameplay/27 §3.6): always a chapter's first floor, until the map
// maker (saved in chapter 2) has their cottage again; from then on the player may start at the highest floor reached.
// tower_run.json "startHigh": { "quest": the town quest that opens it ("": open from the start), "hint": a text key: what to do for it }.
//
// Made once by the story; it keeps the highest floor of each chapter in the run's variables. No Game: climb_start_test.cpp.
#pragma once

#include <functional>
#include <string>
#include <vector>

namespace toms {

class cRunStoryState;
struct sTowerRunRules;

struct sClimbChoice {
    std::string m_strFirst;   // the chapter's first floor
    std::string m_strHigh;    // the highest reached, when a climb may start there ("": no choice)
    std::string m_strHint;    // a text key: there is a higher floor, and how to start there ("": nothing to say)
};

class cClimbStart {
public:
    cClimbStart(const sTowerRunRules& l_oRules, cRunStoryState& l_oRun) : m_oRules(l_oRules), m_oRun(l_oRun) {}

    bool f_Open() const;   // the quest is done
    void f_Reached(const std::string& l_strChapter, const std::vector<std::string>& l_vFloors, const std::string& l_strFloor);
    // l_bCleared: the chapter was cleared; l_fnSeen: a floor the hero has walked on (a save from before the variable existed)
    sClimbChoice f_Choice(const std::string& l_strChapter, const std::vector<std::string>& l_vFloors, bool l_bCleared, const std::function<bool(const std::string&)>& l_fnSeen) const;

private:
    const sTowerRunRules& m_oRules;
    cRunStoryState& m_oRun;
};

}  // namespace toms
