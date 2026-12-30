// town_work_test.cpp -- unit tests of the town's jobs and quests (job_play.h, town_work_book.h; docs/gameplay/50): the three plays
// played well and badly, the pay, the finds, a quest from open to done, and the shipped data/town_work.json + data/town.json.
#include "job_play.h"
#include "town_plan.h"
#include "town_work_book.h"
#include "work_names.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

namespace {

using namespace toms;

nlohmann::json f_Read(const std::string& l_strPath) {
    std::ifstream l_oF(l_strPath, std::ios::binary);
    return l_oF ? nlohmann::json::parse(l_oF, nullptr, false) : nlohmann::json();
}

const sJobSprite* f_Find(const std::vector<sJobSprite>& l_vS, const char* l_pszArt) {
    for (const sJobSprite& l_oS : l_vS) if (std::string(l_oS.m_pszArt) == l_pszArt) return &l_oS;
    return nullptr;
}

// Played to its end by what it draws, as a player would: well, or not touched at all
int f_Play(const sTownJob& l_oJ, unsigned l_uSeed, bool l_bWell, int& l_iMs, std::map<eJobCue, int>& l_mapCues, std::set<std::string>& l_setArt) {
    const auto l_upP = cJobPlay::f_Make(l_oJ.m_strPlay, l_oJ.m_jRules, l_uSeed);
    CHECK(l_upP != nullptr, "a play called " + l_oJ.m_strPlay);
    if (!l_upP) return 0;
    for (l_iMs = 0; !l_upP->f_Over() && l_iMs < 120000; l_iMs += 16) {
        std::vector<sJobSprite> l_vS;
        l_upP->f_Draw(l_vS);
        if (l_bWell && l_oJ.m_strPlay == town_job::g_pszChop) {
            const sJobSprite* l_pMark = f_Find(l_vS, work_art::g_pszMark), * l_pBest = f_Find(l_vS, work_art::g_pszPerfect);
            if (l_pMark && l_pBest && std::fabs(l_pMark->m_fX - l_pBest->m_fX) < l_pBest->m_fW * 0.5f) l_upP->f_Press();
        } else if (l_bWell && l_oJ.m_strPlay == town_job::g_pszWater) {
            const sJobSprite* l_pMark = f_Find(l_vS, work_art::g_pszMark);
            l_upP->f_Steer(l_pMark && l_pMark->m_fX > 356.0f ? -1 : l_pMark && l_pMark->m_fX < 344.0f ? 1 : 0);
        } else if (l_bWell) {   // the lowest good fruit still over the basket (those in it are drawn smaller)
            const sJobSprite* l_pNext = nullptr;
            for (const sJobSprite& l_oS : l_vS)
                if ((std::string(l_oS.m_pszArt) == work_art::g_pszApple || std::string(l_oS.m_pszArt) == work_art::g_pszGoldenApple) && l_oS.m_fW > 42.0f && l_oS.m_fY < 330.0f && (!l_pNext || l_oS.m_fY > l_pNext->m_fY)) l_pNext = &l_oS;
            l_upP->f_Finger(l_pNext != nullptr, l_pNext ? l_pNext->m_fX : 0.0f);
        }
        l_upP->f_Update(16);
        for (const sJobSprite& l_oS : l_vS) { l_setArt.insert(l_oS.m_pszArt); CHECK(std::isfinite(l_oS.m_fX) && std::isfinite(l_oS.m_fY) && std::isfinite(l_oS.m_fTurn) && l_oS.m_fW > 0.0f && l_oS.m_fAlpha >= 0.0f && l_oS.m_fAlpha <= 1.01f, "a picture with a place"); }
        for (const sJobCue& l_oC : l_upP->f_TakeCues()) { l_mapCues[l_oC.m_eKind]++; CHECK(l_oC.m_fX > -60.0f && l_oC.m_fX < cJobPlay::m_fFieldW + 60.0f && l_oC.m_fY > -60.0f && l_oC.m_fY < cJobPlay::m_fFieldH + 60.0f, "a cue on the field"); }
    }
    return l_upP->f_Score();
}

}  // namespace

int main() {   // (run in assets/)
    const nlohmann::json l_jWork = f_Read("data/town_work.json"), l_jTown = f_Read("data/town.json");
    const nlohmann::json l_jItems = f_Read("data/items.json"), l_jStore = f_Read("data/store.json");
    CHECK(l_jWork.is_object() && l_jTown.is_object() && l_jItems.is_object() && l_jStore.is_object(), "the data files");

    std::map<std::string, bool> l_mapFlags;
    std::map<std::string, int> l_mapVars, l_mapBag;
    std::set<std::string> l_setCleared;
    cTownWorkBook l_oB;
    l_oB.f_Load(l_jWork);
    l_oB.f_SetRecord({[&](const std::string& l_s) { return l_mapFlags[l_s]; }, [&](const std::string& l_s, bool l_b) { l_mapFlags[l_s] = l_b; }, [&](const std::string& l_s) { return l_mapVars[l_s]; },
                      [&](const std::string& l_s, int l_i) { l_mapVars[l_s] = l_i; }, [&](const std::string& l_s) { return l_mapBag[l_s]; }, [&](const std::string& l_s) { return l_setCleared.count(l_s) > 0; }});

    // ---- the plays: a careful player passes every time, nobody at them fails
    CHECK(l_oB.f_Jobs().size() == 3, "three jobs");
    std::map<eJobCue, int> l_mapCues;   // what the effects and sounds follow (job_view.cpp, town_work.cpp)
    std::set<std::string> l_setArt;
    for (const sTownJob& l_oJ : l_oB.f_Jobs()) {
        int l_iWorst = 100, l_iBestIdle = 0, l_iMs = 0;
        for (unsigned l_uSeed = 1; l_uSeed <= 20; l_uSeed++) {
            l_iWorst = std::min(l_iWorst, f_Play(l_oJ, l_uSeed, true, l_iMs, l_mapCues, l_setArt));
            CHECK(l_iMs < 60000, l_oJ.m_strId + " is over in a minute");
            l_iBestIdle = std::max(l_iBestIdle, f_Play(l_oJ, l_uSeed, false, l_iMs, l_mapCues, l_setArt));
            CHECK(l_iMs < 60000, l_oJ.m_strId + " is over in a minute, not touched");
        }
        std::printf("%s: played well at least %d, not touched at most %d\n", l_oJ.m_strId.c_str(), l_iWorst, l_iBestIdle);
        CHECK(l_iWorst >= 75, l_oJ.m_strId + ": played well passes");
        CHECK(l_iBestIdle < l_oB.f_PassScore(), l_oJ.m_strId + ": not touched fails");
        CHECK(l_oB.f_Pay(l_oJ, l_oB.f_PassScore() - 1, 0) == 0 && l_oB.f_Pay(l_oJ, l_oB.f_PassScore(), 0) == l_oJ.m_iGoldLow && l_oB.f_Pay(l_oJ, 100, 0) == l_oJ.m_iGoldHigh, "the pay by the score");
        CHECK(l_oB.f_Pay(l_oJ, 100, 4) > l_oJ.m_iGoldHigh, "the pay grows with the chapters");
        std::mt19937 l_oRng(7);
        std::set<std::string> l_setLow, l_setHigh;
        for (int l_i = 0; l_i < 400; l_i++) { l_setLow.insert(l_oB.f_Find(l_oJ, 60, l_oRng)->m_strItem); l_setHigh.insert(l_oB.f_Find(l_oJ, 100, l_oRng)->m_strItem); }
        CHECK(l_oB.f_Find(l_oJ, 10, l_oRng) == nullptr && l_setLow.size() >= 3 && l_setHigh.size() > l_setLow.size(), "the best finds only for a fine score");
        for (const sWorkFind& l_oF : l_oJ.m_vFinds) CHECK(l_jItems.contains(l_oF.m_strItem), "an item found: " + l_oF.m_strItem);
    }
    for (const auto l_upP = cJobPlay::f_Make(town_job::g_pszChop, l_oB.f_Job(town_job::g_pszChop)->m_jRules, 3); !l_upP->f_Over(); l_upP->f_Update(16)) {   // tapped at the green part's edge: good, not perfect
        std::vector<sJobSprite> l_vS;
        l_upP->f_Draw(l_vS);
        const float l_fOff = std::fabs(f_Find(l_vS, work_art::g_pszMark)->m_fX - f_Find(l_vS, work_art::g_pszGood)->m_fX);
        if (l_fOff < f_Find(l_vS, work_art::g_pszGood)->m_fW * 0.5f && l_fOff > f_Find(l_vS, work_art::g_pszPerfect)->m_fW * 0.5f) l_upP->f_Press();
        for (const sJobCue& l_oC : l_upP->f_TakeCues()) l_mapCues[l_oC.m_eKind]++;
    }
    for (const eJobCue l_eC : {eJobCue::Good, eJobCue::Perfect, eJobCue::Miss, eJobCue::Get, eJobCue::Golden, eJobCue::Bad, eJobCue::Drop, eJobCue::Swing, eJobCue::LogIn, eJobCue::Land, eJobCue::Step, eJobCue::Push,
                               eJobCue::Gust, eJobCue::Spill, eJobCue::Splash, eJobCue::Fall, eJobCue::Trail, eJobCue::Ground, eJobCue::Run})
        CHECK(l_mapCues[l_eC] > 0, "a cue that comes: " + std::to_string((int)l_eC));
    // what is drawn is on the page, every effect in its file (tools/art/make_work_art.py, make_work_fx.py)
    std::ifstream l_oPage("media/atlas/work.atlas", std::ios::binary);
    std::set<std::string> l_setOnPage, l_setFx;
    for (std::string l_strLine; std::getline(l_oPage, l_strLine);) l_setOnPage.insert(l_strLine);
    for (const char* l_pszBar : {work_art::g_pszTrack, work_art::g_pszGood, work_art::g_pszPerfect, work_art::g_pszMark}) l_setArt.erase(l_pszBar);
    for (const char* l_pszA : {work_art::g_pszBar, work_art::g_pszShade}) l_setArt.insert(l_pszA);
    for (const std::string& l_strA : l_setArt) CHECK(l_setOnPage.count(l_strA) > 0, "on work.atlas: " + l_strA);
    const nlohmann::json l_jFx = f_Read("media/fx/town_work.particle");
    for (const nlohmann::json& l_jE : l_jFx["effects"]) l_setFx.insert(l_jE["name"].get<std::string>());
    for (const char* l_pszF : {work_fx::g_pszTap, work_fx::g_pszChopGood, work_fx::g_pszChopPerfect, work_fx::g_pszChopMiss, work_fx::g_pszLogIn, work_fx::g_pszLand, work_fx::g_pszStep, work_fx::g_pszPushL, work_fx::g_pszPushR, work_fx::g_pszSpillL,
                               work_fx::g_pszSpillR, work_fx::g_pszSplash, work_fx::g_pszGustL, work_fx::g_pszGustR, work_fx::g_pszFall, work_fx::g_pszTrail, work_fx::g_pszCatch, work_fx::g_pszGoldenCatch, work_fx::g_pszRottenCatch, work_fx::g_pszGround, work_fx::g_pszFinish})
        CHECK(l_setFx.count(l_pszF) > 0, std::string("in town_work.particle: ") + l_pszF);
    for (const sTownJob& l_oJ : l_oB.f_Jobs()) CHECK(l_setFx.count(work_fx::g_pszAir + l_oJ.m_strPlay) > 0, "what floats in the air: " + l_oJ.m_strPlay);
    CHECK(cJobPlay::f_Make("dance", nlohmann::json::object(), 1) == nullptr, "no such play");

    // ---- paid so often, then not; badly done it uses up none
    const sTownJob& l_oChop = *l_oB.f_Job(town_job::g_pszChop);
    const int l_iPaid = l_oB.f_PaidLeft();
    l_oB.f_NoteJob(l_oChop, 10);
    CHECK(l_oB.f_PaidLeft() == l_iPaid, "badly done: not counted");
    for (int l_i = 0; l_i < l_iPaid + 2; l_i++) l_oB.f_NoteJob(l_oChop, 80);
    CHECK(l_oB.f_PaidLeft() == 0 && l_mapVars[std::string(key_prefix::g_pszWorkPass) + "chop"] == l_iPaid + 2, "paid no more, but still counted");

    // ---- a quest: only jobs after it was taken count; an afterQuest one waits
    auto l_fnQuest = [&](const std::string& l_strId) -> const sTownQuest& { return *std::find_if(l_oB.f_Quests().begin(), l_oB.f_Quests().end(), [&](const sTownQuest& l_oQ) { return l_oQ.m_strId == l_strId; }); };
    const sTownQuest& l_oBench = l_fnQuest("benches"), & l_oStall = l_fnQuest("stall"), & l_oSword = l_fnQuest("w_sword");
    CHECK(l_oB.f_State(l_oBench) == eQuestState::Open && l_oB.f_State(l_oStall) == eQuestState::Locked, "open, and one that waits for it");
    l_oB.f_Take(l_oBench);
    CHECK(l_oB.f_State(l_oBench) == eQuestState::Taken && l_oB.f_Have(l_oBench, l_oBench.m_vGoals[0]) == 0, "taken: the work before it does not count");
    l_oB.f_NoteJob(l_oChop, 80);
    l_oB.f_NoteJob(l_oChop, 80);
    CHECK(l_oB.f_State(l_oBench) == eQuestState::Ready, "ready");
    CHECK(cTownWorkBook::f_BuiltKey(l_jTown, [&](const std::string& l_s) { return l_mapFlags[l_s]; }).empty(), "nothing built yet");
    l_oB.f_Finish(l_oBench);
    CHECK(l_oB.f_State(l_oBench) == eQuestState::Done && l_oB.f_State(l_oStall) == eQuestState::Open, "done, and the next one opens");
    CHECK(l_oB.f_State(l_oSword) == eQuestState::Locked, "a weapon's waits for its chapter");
    l_setCleared.insert(l_oSword.m_strAfter);
    l_oB.f_Take(l_oSword);
    for (const sQuestGoal& l_oG : l_oSword.m_vGoals) { if (l_oG.m_strItem.empty()) for (int l_i = 0; l_i < l_oG.m_iCount; l_i++) l_oB.f_NoteJob(*l_oB.f_Job(l_oG.m_strJob), 90); else l_mapBag[l_oG.m_strItem] = l_oG.m_iCount; }
    CHECK(l_oB.f_State(l_oSword) == eQuestState::Ready, "the weapon's quest is ready");
    l_mapBag[l_oSword.m_strMaterial] = 1;
    CHECK(l_oB.f_State(l_oSword) == eQuestState::Taken, "its material in the bag already: it waits");

    // ---- the shipped data: each quest's names, items, weapon; and the town with nothing, one, all of them built
    std::set<std::string> l_setQuests, l_setBuilt;
    for (const sTownQuest& l_oQ : l_oB.f_Quests()) {
        CHECK(l_setQuests.insert(l_oQ.m_strId).second, "one quest an id: " + l_oQ.m_strId);
        CHECK(!l_oQ.m_vGoals.empty() && l_oQ.m_jTitle.contains("zh_TW") && l_oQ.m_jTitle.contains("en") && l_oQ.m_jDesc.contains("zh_TW") && l_oQ.m_jDesc.contains("en"), l_oQ.m_strId + ": its goals and words");
        for (const sQuestGoal& l_oG : l_oQ.m_vGoals) CHECK(l_oG.m_strItem.empty() ? l_oB.f_Job(l_oG.m_strJob) != nullptr : l_jItems.contains(l_oG.m_strItem), l_oQ.m_strId + ": a goal");
        for (const sWorkFind& l_oF : l_oQ.m_vItems) CHECK(l_jItems.contains(l_oF.m_strItem), l_oQ.m_strId + ": its reward " + l_oF.m_strItem);
        if (!l_oQ.m_strAfterQuest.empty()) CHECK(l_setQuests.count(l_oQ.m_strAfterQuest) > 0, l_oQ.m_strId + ": the quest before it stands before it");
        if (l_oQ.m_strKind == quest_kind::g_pszWeapon) {
            bool l_bSame = false;
            for (const nlohmann::json& l_jI : l_jStore["items"]) l_bSame = l_bSame || (l_jI["item"] == l_oQ.m_strWeapon && l_jI.contains("build") && l_jI["build"]["material"] == l_oQ.m_strMaterial);
            CHECK(l_bSame, l_oQ.m_strId + ": the store builds it from that material");
        }
    }
    for (const char* l_pszList : {"props", "trees"}) for (const nlohmann::json& l_jP : l_jTown[l_pszList]) if (l_jP.contains("quest")) l_setBuilt.insert(l_jP["quest"].get<std::string>());
    for (const sTownQuest& l_oQ : l_oB.f_Quests()) CHECK((l_oQ.m_strKind == quest_kind::g_pszBuild) == (l_setBuilt.count(l_oQ.m_strId) > 0), l_oQ.m_strId + ": what helps the town grow stands in town.json");
    const nlohmann::json l_jNone = cTownWorkBook::f_BuiltTown(l_jTown, [](const std::string&) { return false; }), l_jAll = cTownWorkBook::f_BuiltTown(l_jTown, [](const std::string&) { return true; });
    CHECK(l_jNone["props"].size() < l_jAll["props"].size() && l_jAll["props"].size() == l_jTown["props"].size() && l_jAll["trees"].size() == l_jTown["trees"].size(), "nothing, and all of it");
    CHECK(cTownWorkBook::f_BuiltKey(l_jTown, [](const std::string& l_s) { return l_s == std::string(key_prefix::g_pszQuestDone) + "stall"; }) == ",stall,", "the key of what stands");
    for (const int l_iPeople : {0, 4, 10}) {   // every door still to be walked to, the jobs' signs too
        cTownPlan l_oPlan;
        CHECK(l_oPlan.f_Load(l_jAll, l_iPeople), "the town with everything built");
        for (const sTownPlot& l_oP : l_oPlan.f_Plots()) CHECK(!l_oPlan.f_Way(l_oPlan.f_Start(), l_oP.m_v2Door).empty(), "a way to " + l_oP.m_strId + " with " + std::to_string(l_iPeople) + " people");
    }
    std::printf(g_iFail ? "%d checks FAILED\n" : "town_work_test: all checks passed\n", g_iFail);
    return g_iFail ? 1 : 0;
}
