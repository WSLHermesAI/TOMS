// climb_start_test.cpp -- climb_start.h: the first floor until the quest is done, then the highest reached too; old saves. Run in assets/.
#include "climb_start.h"

#include "work_names.h"
#include "run_state.h"
#include "tower_run.h"

#include <json.hpp>

#include <cstdio>
#include <fstream>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

int main() {
    std::ifstream l_oIn("data/tower_run.json"), l_oInQ("data/town_work.json");
    const toms::sTowerRunRules l_oRules = toms::f_TowerRunFromJson(nlohmann::json::parse(l_oIn));
    CHECK(!l_oRules.m_strHighQuest.empty() && !l_oRules.m_strHighHint.empty(), "tower_run.json names a quest and a hint");
    CHECK(nlohmann::json::parse(l_oInQ).dump().find("\"id\":\"" + l_oRules.m_strHighQuest + "\"") != std::string::npos, "the quest is one of town_work.json");
    toms::cRunStoryState l_oRun;
    toms::cClimbStart l_oS(l_oRules, l_oRun);
    const std::vector<std::string> l_vF = {"F01", "F02", "F03", "F04", "F05"};
    const auto l_fnNone = [](const std::string&) { return false; };
    l_oS.f_Reached("ch_01", l_vF, "F01");
    toms::sClimbChoice l_oC = l_oS.f_Choice("ch_01", l_vF, false, l_fnNone);
    CHECK(l_oC.m_strFirst == "F01" && l_oC.m_strHigh.empty() && l_oC.m_strHint.empty(), "only the first floor seen: nothing to choose, nothing to say");
    l_oS.f_Reached("ch_01", l_vF, "F03");
    l_oS.f_Reached("ch_01", l_vF, "F02");
    l_oS.f_Reached("ch_01", l_vF, "F09");
    l_oC = l_oS.f_Choice("ch_01", l_vF, false, l_fnNone);
    CHECK(l_oC.m_strHigh.empty() && l_oC.m_strHint == l_oRules.m_strHighHint, "the third reached, the quest not done: the hint");
    l_oRun.f_SetFlag(toms::key_prefix::g_pszQuestDone + l_oRules.m_strHighQuest, true);
    l_oC = l_oS.f_Choice("ch_01", l_vF, false, l_fnNone);
    CHECK(l_oC.m_strHigh == "F03" && l_oC.m_strHint.empty(), "done: from the third");
    CHECK(l_oS.f_Choice("ch_02", l_vF, false, l_fnNone).m_strHigh.empty(), "another chapter: its own");
    CHECK(l_oS.f_Choice("ch_02", l_vF, true, l_fnNone).m_strHigh == "F05", "cleared: the last");
    CHECK(l_oS.f_Choice("ch_02", l_vF, false, [](const std::string& l_strF) { return l_strF == "F04"; }).m_strHigh == "F04", "an old save: the highest walked on");
    CHECK(l_oS.f_Choice("d_01", {}, true, l_fnNone).m_strFirst.empty(), "no floors: nothing");
    if (g_iFail == 0) std::printf("climb_start_test: ok\n");
    return g_iFail ? 1 : 0;
}
