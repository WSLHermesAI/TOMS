// town_bonds_test.cpp -- unit tests of the villagers' affinity (town_bonds.h; docs/gameplay/51_TOWN_BONDS.md): the points, one errand at a time,
// the steps in order and only for who is home, and the shipped data: every villager can reach 100, every reward is an item
// there is, every step has its scene, and where the scenes stand is free in the small and the grown town.
#include "town_bonds.h"
#include "bond_names.h"
#include "town_plan.h"
#include "work_names.h"

#include <cstdio>
#include <fstream>
#include <map>
#include <set>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

namespace {

nlohmann::json f_Read(const std::string& l_strPath) {
    std::ifstream l_oF(l_strPath, std::ios::binary);
    return l_oF ? nlohmann::json::parse(l_oF, nullptr, false) : nlohmann::json();
}

bool f_Words(const nlohmann::json& l_jText) { return l_jText.is_object() && !l_jText.value("zh_TW", std::string()).empty() && !l_jText.value("en", std::string()).empty(); }

}  // namespace

int main() {   // (run in assets/)
    using namespace toms;
    const nlohmann::json l_jBonds = f_Read("data/town_bonds.json"), l_jPeople = f_Read("data/town_people.json"), l_jWork = f_Read("data/town_work.json");
    const nlohmann::json l_jItems = f_Read("data/items.json"), l_jTown = f_Read("data/town.json");
    CHECK(l_jBonds.is_object() && l_jPeople.is_object() && l_jWork.is_object() && l_jItems.is_object() && l_jTown.is_object(), "the data files");

    std::map<std::string, bool> l_mapFlags;
    std::map<std::string, int> l_mapVars;
    std::set<std::string> l_setAway;
    const sWorkRecord l_oRec{[&](const std::string& l_s) { return l_mapFlags[l_s]; }, [&](const std::string& l_s, bool l_b) { l_mapFlags[l_s] = l_b; }, [&](const std::string& l_s) { return l_mapVars[l_s]; },
                             [&](const std::string& l_s, int l_i) { l_mapVars[l_s] = l_i; }, [](const std::string&) { return 0; }, [](const std::string&) { return true; }};
    cTownWorkBook l_oBook;
    l_oBook.f_Load(l_jWork);
    l_oBook.f_SetRecord(l_oRec);
    cTownBonds l_oBonds;
    l_oBonds.f_Load(l_jBonds, l_jPeople, l_oBook.f_Quests());
    l_oBonds.f_SetRecord(l_oRec, [&](const std::string& l_s) { return l_setAway.count(l_s) == 0; });

    // ---- the points: a quest, a request, errands; never over 100
    const sTownBond* l_pBaker = l_oBonds.f_Of("baker"), * l_pElder = l_oBonds.f_Of("villager");
    CHECK(l_pBaker && l_pElder && !l_oBonds.f_Of("nobody"), "found by id");
    if (!l_pBaker || !l_pElder) return 1;
    CHECK(l_oBonds.f_Points(*l_pBaker) == 0 && l_oBonds.f_Next(*l_pBaker) == 10 && l_oBonds.f_Pending().m_iWho < 0, "nothing yet");
    l_mapFlags[std::string(key_prefix::g_pszQuestDone) + "baker_water"] = true;
    CHECK(l_oBonds.f_Points(*l_pBaker) == 20 && l_oBonds.f_Next(*l_pBaker) == 30 && l_oBonds.f_Points(*l_pElder) == 0, "a quest for the baker, not for another");

    // ---- an errand: one at a time, counted from its taking, the next one after it
    const sTownQuest* l_pFirst = l_oBonds.f_Errand(*l_pBaker);
    l_oBonds.f_TakeErrand(l_oBook, *l_pElder);
    const sTownQuest* l_pElders = l_oBonds.f_Errand(*l_pElder);
    CHECK(l_oBook.f_State(*l_pElders) == eQuestState::Taken, "the elder's is taken");
    l_oBonds.f_TakeErrand(l_oBook, *l_pBaker);
    CHECK(l_oBook.f_State(*l_pFirst) == eQuestState::Taken && l_oBook.f_State(*l_pElders) == eQuestState::Open, "the baker's taken, the elder's dropped");
    l_oBook.f_NoteJob(*l_oBook.f_Job(l_pFirst->m_vGoals[0].m_strJob), 1, 0);
    CHECK(l_oBook.f_State(*l_pFirst) == eQuestState::Taken, "badly done does not count");
    for (int l_i = 0; l_i < l_pFirst->m_vGoals[0].m_iCount; l_i++) l_oBook.f_NoteJob(*l_oBook.f_Job(l_pFirst->m_vGoals[0].m_strJob), 1, 90);
    CHECK(l_oBook.f_State(*l_pFirst) == eQuestState::Ready, "ready to hand in");
    l_oBonds.f_FinishErrand(*l_pBaker);
    CHECK(l_oBonds.f_Points(*l_pBaker) == 20 + l_oBonds.f_ErrandPoints() && l_oBonds.f_Errand(*l_pBaker) != l_pFirst, "its points, and the other errand");
    CHECK(l_oBook.f_State(*l_oBonds.f_Errand(*l_pBaker)) == eQuestState::Open, "which is not taken yet");

    // ---- the steps: 10 and then 30, only while they are home, each once
    l_setAway.insert(l_pBaker->m_strPlace);
    CHECK(l_oBonds.f_Pending().m_iWho < 0, "not home: it waits");
    l_setAway.clear();
    for (const char* l_pszScene : {"bonds/baker_10", "bonds/baker_30"}) {
        const sBondStep l_oS = l_oBonds.f_Pending();
        CHECK(l_oS.m_iWho >= 0 && l_oBonds.f_Scene(l_oS) == l_pszScene, l_pszScene);
        if (l_oS.m_iWho >= 0) l_oBonds.f_Given(l_oS);
    }
    CHECK(l_oBonds.f_Pending().m_iWho < 0, "each once");

    // ---- the shipped data
    const std::vector<int> l_vSteps = {10, 30, 50, 70, 100};
    CHECK(l_oBonds.f_Steps() == l_vSteps, "the owner's steps");
    CHECK(l_oBonds.f_People().size() == l_jPeople["people"].size(), "every villager of the town");
    for (const sTownQuest& l_oQ : l_oBook.f_Quests()) CHECK(l_oBonds.f_Of(l_oQ.m_strFriend) && l_oQ.m_iAffinity > 0, l_oQ.m_strId + ": for a villager");
    cTownPlan l_oPlans[3];
    const int l_iPeople[3] = {0, 4, 10};
    const nlohmann::json l_jAll = cTownWorkBook::f_BuiltTown(l_jTown, [](const std::string&) { return true; }), l_jRuins = cTownWorkBook::f_BuiltTown(l_jTown, [](const std::string&) { return false; });
    for (int l_i = 0; l_i < 3; l_i++) CHECK(l_oPlans[l_i].f_Load(l_i == 1 ? l_jRuins : l_jAll, l_iPeople[l_i]), "the town");   // (the middle one still in ruins)
    for (const sTownBond& l_oB : l_oBonds.f_People()) {
        CHECK(!l_oB.m_vErrands.empty() && l_oB.m_vRewards.size() == l_vSteps.size(), l_oB.m_strWho + ": errands and a reward a step");
        for (const sTownQuest& l_oE : l_oB.m_vErrands) CHECK(l_oBook.f_Job(l_oE.m_vGoals[0].m_strJob) && f_Words(l_oE.m_jDesc), l_oE.m_strId + ": its job and words");
        for (const nlohmann::json& l_jR : l_oB.m_vRewards) {
            CHECK(l_jR.is_array() && !l_jR.empty(), l_oB.m_strWho + ": a reward");
            for (const nlohmann::json& l_jA : l_jR) CHECK(l_jA["type"] == "addStat" ? l_jA["delta"].get<int>() > 0 : l_jA["type"] == "give" && l_jItems.contains(l_jA["itemId"].get<std::string>()), l_oB.m_strWho + ": " + l_jA.dump());
        }
        for (const int l_iStep : l_vSteps) {
            const std::string l_strId = l_oB.m_strWho + "_" + std::to_string(l_iStep);
            const nlohmann::json l_jS = f_Read("data/cinematics/bonds/" + l_strId + ".json");
            CHECK(l_jS.is_object() && l_jS.value("place", std::string()) == "town" && l_jS.contains("spots") && l_jS["cast"].contains(l_oB.m_strWho), l_strId + ": its scene");
            if (!l_jS.is_object() || !l_jS.contains("spots")) continue;
            for (int l_i = 0; l_i < 3; l_i++) {   // the first spot that stands, as the game takes it
                const nlohmann::json* l_pSpot = nullptr;
                for (const nlohmann::json& l_jP : l_jS["spots"]) if (!l_pSpot && cTownPlan::f_Stands(l_jP, l_iPeople[l_i])) l_pSpot = &l_jP;
                CHECK(l_pSpot != nullptr, l_strId + ": somewhere to stand");
                if (!l_pSpot) continue;
                const glm::vec2 l_v2At((*l_pSpot)["at"][0].get<float>(), (*l_pSpot)["at"][1].get<float>());
                const std::string l_strWhere = l_strId + " at " + (*l_pSpot)["at"].dump() + " with " + std::to_string(l_iPeople[l_i]) + " people";
                for (const auto& [l_strMark, l_jM] : l_jS["marks"].items()) CHECK(l_oPlans[l_i].f_Free(l_v2At + glm::vec2(l_jM[0].get<float>(), l_jM[2].get<float>())), l_strWhere + ": free at " + l_strMark);
                for (const float l_fX : {-1.6f, 0.0f, 1.6f}) CHECK(l_oPlans[l_i].f_Clear({l_v2At.x, 1.2f, l_v2At.y}, {l_v2At.x + l_fX, 1.7f, l_v2At.y + 5.0f}) >= 1.0f, l_strWhere + ": seen from the south");
            }
        }
        l_mapVars[std::string(key_prefix::g_pszErrandsDone) + l_oB.m_strWho] = 50;
        CHECK(l_oBonds.f_Points(l_oB) == cTownBonds::m_iMost && l_oBonds.f_Next(l_oB) == 0 && !l_oBonds.f_Errand(l_oB), l_oB.m_strWho + ": 100 and no more");
    }
    std::printf(g_iFail ? "%d checks FAILED\n" : "town_bonds_test: all checks passed\n", g_iFail);
    return g_iFail ? 1 : 0;
}
