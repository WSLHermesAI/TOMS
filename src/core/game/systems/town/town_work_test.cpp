// town_work_test.cpp -- unit tests of the town's jobs and quests (job_play.h, town_work_book.h; docs/gameplay/50): the three plays
// played well and badly, the pay, the finds, a quest from open to done, and the shipped data/town_work.json + data/town.json.
#include "job_play.h"
#include "tilt_sense.h"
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

bool f_Is(const sJobSprite& l_oS, std::initializer_list<const char*> l_vArt) {
    return std::any_of(l_vArt.begin(), l_vArt.end(), [&](const char* l_psz) { return std::string(l_oS.m_pszArt) == l_psz; });
}

struct sPlayer {               // who plays: by what is drawn, as a person would
    bool m_bWell = true;       // false: nothing is touched
    bool m_bLean = false;      // water: with the phone tilted
    int m_iLateMs = 0;         // sees everything so long after it happens (water, hunt)
    bool m_bStubborn = false;  // mine: never leaves a rock
};

int f_Play(const sTownJob& l_oJ, int l_iLevel, const sPlayer& l_oWho, unsigned l_uSeed, int& l_iMs, std::map<eJobCue, int>& l_mapCues, std::set<std::string>& l_setArt) {
    const auto l_upP = cJobPlay::f_Make(l_oJ.m_strPlay, l_oJ.f_Level(l_iLevel).m_jRules, l_uSeed);
    CHECK(l_upP != nullptr, "a play called " + l_oJ.m_strPlay);
    if (!l_upP) return 0;
    const nlohmann::json& l_jRules = l_oJ.f_Level(l_iLevel).m_jRules;
    const bool l_bHoldsBlow = l_jRules.value("hold", false), l_bHoldsMoment = l_jRules.contains("moment") && l_jRules["moment"].value("hold", false);
    bool l_bHeld = false;
    std::vector<float> l_vMarks;      // water: where the mark was, a frame each
    float l_fRockX = -1.0f, l_fRockY = 0.0f;   // mine: the ring tapped now
    int l_iSeen = 0, l_iNextTap = 0;  // hunt, mine
    for (l_iMs = 0; !l_upP->f_Over() && l_iMs < 120000; l_iMs += 16) {
        std::vector<sJobSprite> l_vS;
        l_upP->f_Draw(l_vS);
        if (!l_oWho.m_bWell) {
        } else if (l_oJ.m_strPlay == town_job::g_pszChop) {
            const sJobSprite* l_pMark = f_Find(l_vS, work_art::g_pszMark), * l_pBest = f_Find(l_vS, work_art::g_pszPerfect);
            if (l_bHoldsBlow && !l_bHeld) { l_upP->f_Press(); l_bHeld = true; }
            else if (l_pMark && l_pBest && std::fabs(l_pMark->m_fX - l_pBest->m_fX) < l_pBest->m_fW * 0.5f) { if (l_bHeld) l_upP->f_Release(); else l_upP->f_Press(); l_bHeld = false; }
            else if (l_bHeld && l_pMark && l_pMark->m_fX < 72.0f && l_iMs % 400 == 0) { l_upP->f_Release(); l_bHeld = false; }   // (pressed while a log fell: once more)
        } else if (l_oJ.m_strPlay == town_job::g_pszMine) {   // six taps a second; a rock half red is left for the coolest one; a keg at once
            const auto l_fnHeat = [&](const sJobSprite& l_oRing) { float l_fW = 0.0f, l_fNear = 110.0f; for (const sJobSprite& l_oS : l_vS) if (f_Is(l_oS, {work_art::g_pszHot}) && l_oS.m_fY > l_oRing.m_fY && std::hypot(l_oS.m_fX - l_oRing.m_fX, l_oS.m_fY - l_oRing.m_fY) < l_fNear) { l_fNear = std::hypot(l_oS.m_fX - l_oRing.m_fX, l_oS.m_fY - l_oRing.m_fY); l_fW = l_oS.m_fW; } return l_fW; };
            const sJobSprite* l_pKeg = f_Find(l_vS, work_art::g_pszKeg), * l_pNow = nullptr, * l_pCool = nullptr;
            float l_fCool = 1e9f, l_fNear = 75.0f;
            for (const sJobSprite& l_oS : l_vS) if (f_Is(l_oS, {work_art::g_pszRing})) {
                if (const float l_fD = std::hypot(l_oS.m_fX - l_fRockX, l_oS.m_fY - l_fRockY); l_fD < l_fNear) { l_fNear = l_fD; l_pNow = &l_oS; }
                if (const float l_fH = l_fnHeat(l_oS); l_fH < l_fCool) { l_fCool = l_fH; l_pCool = &l_oS; }
            }
            if (l_iMs >= l_iNextTap) {
                l_iNextTap = l_iMs + (l_oWho.m_bStubborn ? 130 : 165);
                if (l_pKeg && !l_oWho.m_bStubborn) l_upP->f_Tap(l_pKeg->m_fX, l_pKeg->m_fY);
                else {
                    if (!l_oWho.m_bStubborn && (!l_pNow || l_fnHeat(*l_pNow) > 55.0f)) { l_pNow = l_pCool; l_iNextTap += 120; }   // (the way there)
                    if (l_oWho.m_bStubborn && !l_pNow) l_pNow = l_pCool;
                    if (l_pNow) { l_fRockX = l_pNow->m_fX; l_fRockY = l_pNow->m_fY; if (l_oWho.m_bStubborn || l_fnHeat(*l_pNow) < 60.0f) l_upP->f_Tap(l_fRockX, l_fRockY); }
                }
            }
        } else if (l_oJ.m_strPlay == town_job::g_pszHunt) {
            const sJobSprite* l_pOut = nullptr;
            for (const sJobSprite& l_oS : l_vS) if (!l_pOut && f_Is(l_oS, {work_art::g_pszRabbit, work_art::g_pszPheasant, work_art::g_pszDeer, work_art::g_pszFox, work_art::g_pszBoar, work_art::g_pszWolf}) && l_oS.m_fX > 0.0f && l_oS.m_fX < 700.0f && std::fabs(l_oS.m_fTurn) < 6.0f) l_pOut = &l_oS;
            l_iSeen = l_pOut ? l_iSeen + 16 : 0;
            if (!l_pOut) l_vMarks.clear(); else l_vMarks.push_back(l_pOut->m_fX);
            if (!l_bHeld && !l_upP->f_Over()) { l_upP->f_Tap(350.0f, 290.0f); l_bHeld = true; l_iNextTap = l_iMs + 1200; }   // drawn, and waiting
            const bool l_bStops = l_jRules.contains("standMs");
            if (l_pOut && l_vMarks.size() > 6) {   // as it ran in the last tenth of a second, so it goes on while the arrow flies
                const float l_fV = (l_vMarks.back() - l_vMarks[l_vMarks.size() - 7]) / 0.096f, l_fAhead = l_pOut->m_fX + l_fV * l_jRules["flyMs"][0].get<float>() / 1000.0f;
                l_upP->f_Finger(true, l_fAhead, l_pOut->m_fY);
                if (l_iSeen > 200 + l_oWho.m_iLateMs && l_iMs >= l_iNextTap && l_fAhead > 20.0f && l_fAhead < 680.0f && (!l_bStops || l_fV == 0.0f || l_iSeen > 1700)) { l_upP->f_Finger(false, l_fAhead, l_pOut->m_fY); l_upP->f_Release(); l_bHeld = false; l_iSeen = 0; }
            }
        } else if (l_oJ.m_strPlay == town_job::g_pszWater) {
            const sJobSprite* l_pMark = f_Find(l_vS, work_art::g_pszMark);
            l_vMarks.push_back(l_pMark ? l_pMark->m_fX : 350.0f);
            const float l_fSees = l_vMarks[(size_t)std::max(0, (int)l_vMarks.size() - 1 - l_oWho.m_iLateMs / 16)];
            if (l_oWho.m_bLean) l_upP->f_Lean(std::clamp((350.0f - l_fSees) / 30.0f, -1.0f, 1.0f));
            else l_upP->f_Steer(l_fSees > 362.0f ? -1 : l_fSees < 338.0f ? 1 : 0);
        } else {   // the lowest good fruit still over the basket (those in it are drawn smaller)
            const sJobSprite* l_pNext = nullptr;
            for (const sJobSprite& l_oS : l_vS)
                if (f_Is(l_oS, {work_art::g_pszApple, work_art::g_pszGoldenApple}) && l_oS.m_fW > 42.0f && l_oS.m_fY < 330.0f && (!l_pNext || l_oS.m_fY > l_pNext->m_fY)) l_pNext = &l_oS;
            l_upP->f_Finger(l_pNext != nullptr, l_pNext ? l_pNext->m_fX : 0.0f, 0.0f);
        }
        if (l_oWho.m_bWell && l_jRules.contains("moment")) {   // the bar over the tree: tapped, or let go, as its mark is in the middle
            const sJobSprite* l_pMark = f_Find(l_vS, work_art::g_pszMark), * l_pBest = f_Find(l_vS, work_art::g_pszPerfect);
            const bool l_bNow = l_pMark && l_pBest && std::fabs(l_pMark->m_fX - l_pBest->m_fX) < l_pBest->m_fW * 0.5f;
            if (l_bHoldsMoment && l_pMark && !l_bHeld && !l_bNow) { l_upP->f_Press(); l_bHeld = true; }
            else if (l_bNow) { if (l_bHoldsMoment) l_upP->f_Release(); else l_upP->f_Press(); l_bHeld = false; }
        }
        l_upP->f_Update(16);
        for (const sJobSprite& l_oS : l_vS) { l_setArt.insert(l_oS.m_pszArt); CHECK(std::isfinite(l_oS.m_fX) && std::isfinite(l_oS.m_fY) && std::isfinite(l_oS.m_fTurn) && l_oS.m_fW != 0.0f && l_oS.m_fH > 0.0f && l_oS.m_fAlpha >= 0.0f && l_oS.m_fAlpha <= 1.01f, l_oJ.m_strId + ": a picture as it should be: " + l_oS.m_pszArt); }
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
    std::set<std::string> l_setCleared, l_setHome = {"villager", "chest_peddler"};
    cTownWorkBook l_oB;
    l_oB.f_Load(l_jWork);
    l_oB.f_SetRecord({[&](const std::string& l_s) { return l_mapFlags[l_s]; }, [&](const std::string& l_s, bool l_b) { l_mapFlags[l_s] = l_b; }, [&](const std::string& l_s) { return l_mapVars[l_s]; },
                      [&](const std::string& l_s, int l_i) { l_mapVars[l_s] = l_i; }, [&](const std::string& l_s) { return l_mapBag[l_s]; }, [&](const std::string& l_s) { return l_setCleared.count(l_s) > 0; }, [&](const std::string& l_s) { return l_setHome.count(l_s) > 0; }});

    // ---- the plays: a careful player passes every time, nobody at them fails
    CHECK(l_oB.f_Jobs().size() == 5, "five jobs");
    std::map<eJobCue, int> l_mapCues;   // what the effects and sounds follow (job_view.cpp, town_work.cpp)
    std::set<std::string> l_setArt;
    for (const sTownJob& l_oJ : l_oB.f_Jobs()) CHECK(l_oJ.m_vLevels.size() == 3, l_oJ.m_strId + ": three levels");
    for (const sTownJob& l_oJ : l_oB.f_Jobs()) for (int l_iLevel = 1; l_iLevel <= 3; l_iLevel++) {
        const sJobLevel& l_oL = l_oJ.f_Level(l_iLevel);
        const std::string l_strName = l_oJ.m_strId + " " + std::to_string(l_iLevel);
        int l_iWorst = 100, l_iBestIdle = 0, l_iWorstLean = 100, l_iWorstLate = 100, l_iMs = 0;
        for (unsigned l_uSeed = 1; l_uSeed <= 20; l_uSeed++) {
            l_iWorst = std::min(l_iWorst, f_Play(l_oJ, l_iLevel, {}, l_uSeed, l_iMs, l_mapCues, l_setArt));
            CHECK(l_iMs < 60000, l_oJ.m_strId + " is over in a minute");
            l_iBestIdle = std::max(l_iBestIdle, f_Play(l_oJ, l_iLevel, {false}, l_uSeed, l_iMs, l_mapCues, l_setArt));
            CHECK(l_iMs < 100000, l_strName + " is over soon, not touched");
            if (l_oJ.m_strPlay == town_job::g_pszWater) l_iWorstLean = std::min(l_iWorstLean, f_Play(l_oJ, l_iLevel, {true, true}, l_uSeed, l_iMs, l_mapCues, l_setArt));
            if (l_oJ.m_strPlay == town_job::g_pszWater || l_oJ.m_strPlay == town_job::g_pszHunt) l_iWorstLate = std::min(l_iWorstLate, f_Play(l_oJ, l_iLevel, {true, false, 250}, l_uSeed, l_iMs, l_mapCues, l_setArt));
            if (l_oJ.m_strPlay == town_job::g_pszMine) { sPlayer l_oS; l_oS.m_bStubborn = true; const int l_iS = f_Play(l_oJ, l_iLevel, l_oS, l_uSeed, l_iMs, l_mapCues, l_setArt); CHECK(l_iS < l_oB.f_PassScore(), l_strName + ": a rock never left alone blows up, " + std::to_string(l_iS)); }
        }
        std::printf("%s: played well at least %d, by tilting %d, 250 ms late %d, not touched at most %d\n", l_strName.c_str(), l_iWorst, l_iWorstLean, l_iWorstLate, l_iBestIdle);
        CHECK(l_iWorstLate >= (l_iLevel == 1 ? l_oB.f_LevelScore() : l_oB.f_PassScore()), l_strName + ": a slow player passes, and does level 1 well");
        CHECK(l_iWorst > l_oB.f_LevelScore() && l_iWorstLean > l_oB.f_LevelScore(), l_strName + ": played well it is over the score that opens the next level");
        CHECK(l_iBestIdle < l_oB.f_PassScore(), l_oJ.m_strId + ": not touched fails");
        CHECK(l_oB.f_Pay(l_oL, l_oB.f_PassScore() - 1, 0) == 0 && l_oB.f_Pay(l_oL, l_oB.f_PassScore(), 0) == l_oL.m_iGoldLow && l_oB.f_Pay(l_oL, 100, 0) == l_oL.m_iGoldHigh, "the pay by the score");
        CHECK(l_oB.f_Pay(l_oL, 100, 4) > l_oL.m_iGoldHigh, "the pay grows with the chapters");
        CHECK(l_iLevel == 1 || (l_oL.m_iGoldLow > l_oJ.f_Level(l_iLevel - 1).m_iGoldLow && l_oL.m_iGoldHigh > l_oJ.f_Level(l_iLevel - 1).m_iGoldHigh && l_oL.m_iFindCount > l_oJ.f_Level(l_iLevel - 1).m_iFindCount), l_strName + ": more gold and more things than the level before");
        CHECK(l_oL.m_jHow.contains("zh_TW") && l_oL.m_jHow.contains("en"), l_strName + ": how it is played");
        std::mt19937 l_oRng(7);
        std::set<std::string> l_setLow, l_setHigh;
        for (int l_i = 0; l_i < 400; l_i++) { l_setLow.insert(l_oB.f_Find(l_oL, 60, l_oRng)->m_strItem); l_setHigh.insert(l_oB.f_Find(l_oL, 100, l_oRng)->m_strItem); }
        CHECK(l_oB.f_Find(l_oL, 10, l_oRng) == nullptr && l_setLow.size() >= 3 && l_setHigh.size() > l_setLow.size(), "the best finds only for a fine score");
        for (const sWorkFind& l_oF : l_oL.m_vFinds) CHECK(l_jItems.contains(l_oF.m_strItem), "an item found: " + l_oF.m_strItem);
    }
    for (const auto l_upP = cJobPlay::f_Make(town_job::g_pszChop, l_oB.f_Job(town_job::g_pszChop)->f_Level(2).m_jRules, 3); !l_upP->f_Over(); l_upP->f_Update(16)) {   // tapped at the green part's edge: good, not perfect
        std::vector<sJobSprite> l_vS;
        l_upP->f_Draw(l_vS);
        const float l_fOff = std::fabs(f_Find(l_vS, work_art::g_pszMark)->m_fX - f_Find(l_vS, work_art::g_pszGood)->m_fX);
        if (l_fOff < f_Find(l_vS, work_art::g_pszGood)->m_fW * 0.5f && l_fOff > f_Find(l_vS, work_art::g_pszPerfect)->m_fW * 0.5f) l_upP->f_Press();
        for (const sJobCue& l_oC : l_upP->f_TakeCues()) l_mapCues[l_oC.m_eKind]++;
    }
    {
        const auto l_upP = cJobPlay::f_Make(town_job::g_pszHunt, l_oB.f_Job(town_job::g_pszHunt)->f_Level(1).m_jRules, 3);
        const auto l_fnShoots = [&](int l_iHoldMs, int l_iThenMs, glm::vec2& l_v2Fell) {   // the bow held so long, let go: how many arrows
            l_upP->f_Tap(350.0f, 60.0f);
            l_upP->f_Update(16);
            for (int l_i = 0; l_i < l_iHoldMs; l_i += 16) l_upP->f_Update(16);
            l_upP->f_Finger(false, 350.0f, 60.0f);
            l_upP->f_Release();
            for (int l_i = 0; l_i < l_iThenMs; l_i += 16) l_upP->f_Update(16);
            int l_iN = 0;
            for (const sJobCue& l_oC : l_upP->f_TakeCues()) { l_mapCues[l_oC.m_eKind]++; l_iN += l_oC.m_eKind == eJobCue::Shoot; if (l_oC.m_eKind == eJobCue::Stray) l_v2Fell = {l_oC.m_fX, l_oC.m_fY}; }
            return l_iN;
        };
        glm::vec2 l_v2Fell(0.0f);
        CHECK(l_fnShoots(32, 900, l_v2Fell) == 1 && l_v2Fell.y > 200.0f, "hardly drawn: it falls short");
        CHECK(l_fnShoots(800, 100, l_v2Fell) == 1 && l_v2Fell.y > 200.0f, "fully drawn: still on its way");
        CHECK(l_fnShoots(16, 300, l_v2Fell) == 0 && l_v2Fell.y == 60.0f, "the next arrow is not on the bow yet; the one before came down where it was aimed");
    }
    for (const eJobCue l_eC : {eJobCue::Good, eJobCue::Perfect, eJobCue::Miss, eJobCue::Get, eJobCue::Golden, eJobCue::Bad, eJobCue::Drop, eJobCue::Swing, eJobCue::LogIn, eJobCue::Land, eJobCue::Step, eJobCue::Push,
                               eJobCue::Gust, eJobCue::Spill, eJobCue::Splash, eJobCue::Fall, eJobCue::Trail, eJobCue::Ground, eJobCue::Run, eJobCue::Shake, eJobCue::Slip, eJobCue::Charge,
                               eJobCue::Hit, eJobCue::Hot, eJobCue::Boom, eJobCue::Keg, eJobCue::Blast, eJobCue::Rustle, eJobCue::Shoot, eJobCue::Stray, eJobCue::Flee})
        CHECK(l_mapCues[l_eC] > 0, "a cue that comes: " + std::to_string((int)l_eC));
    // what is drawn is on the page, every effect in its file (tools/art/make_work_art.py, make_work_fx.py)
    std::ifstream l_oPage("media/atlas/work.atlas", std::ios::binary);
    std::set<std::string> l_setOnPage, l_setFx;
    for (std::string l_strLine; std::getline(l_oPage, l_strLine);) l_setOnPage.insert(l_strLine);
    for (const char* l_pszBar : {work_art::g_pszTrack, work_art::g_pszGood, work_art::g_pszPerfect, work_art::g_pszMark, work_art::g_pszHot}) l_setArt.erase(l_pszBar);
    for (const char* l_pszA : {work_art::g_pszBar, work_art::g_pszShade}) l_setArt.insert(l_pszA);
    for (const std::string& l_strA : l_setArt) CHECK(l_setOnPage.count(l_strA) > 0, "on work.atlas: " + l_strA);
    const nlohmann::json l_jFx = f_Read("media/fx/town_work.particle");
    for (const nlohmann::json& l_jE : l_jFx["effects"]) l_setFx.insert(l_jE["name"].get<std::string>());
    for (const char* l_pszF : {work_fx::g_pszTap, work_fx::g_pszHit, work_fx::g_pszSteam, work_fx::g_pszBoom, work_fx::g_pszBlast, work_fx::g_pszRustle, work_fx::g_pszChopGood, work_fx::g_pszChopPerfect, work_fx::g_pszChopMiss, work_fx::g_pszLogIn, work_fx::g_pszLand, work_fx::g_pszStep, work_fx::g_pszPushL, work_fx::g_pszPushR, work_fx::g_pszSpillL,
                               work_fx::g_pszSpillR, work_fx::g_pszSplash, work_fx::g_pszGustL, work_fx::g_pszGustR, work_fx::g_pszFall, work_fx::g_pszTrail, work_fx::g_pszCatch, work_fx::g_pszGoldenCatch, work_fx::g_pszRottenCatch, work_fx::g_pszGround, work_fx::g_pszFinish})
        CHECK(l_setFx.count(l_pszF) > 0, std::string("in town_work.particle: ") + l_pszF);
    for (const sTownJob& l_oJ : l_oB.f_Jobs()) CHECK(l_setFx.count(work_fx::g_pszAir + l_oJ.m_strPlay) > 0, "what floats in the air: " + l_oJ.m_strPlay);
    CHECK(cJobPlay::f_Make("dance", nlohmann::json::object(), 1) == nullptr, "no such play");

    // ---- paid so often, then not; badly done it uses up none
    const sTownJob& l_oChop = *l_oB.f_Job(town_job::g_pszChop);
    const int l_iPaid = l_oB.f_PaidLeft();
    l_oB.f_NoteJob(l_oChop, 1, 10);
    CHECK(l_oB.f_PaidLeft() == l_iPaid, "badly done: not counted");
    for (int l_i = 0; l_i < l_iPaid + 2; l_i++) l_oB.f_NoteJob(l_oChop, 1, 80);
    CHECK(l_oB.f_PaidLeft() == 0 && l_mapVars[std::string(key_prefix::g_pszWorkPass) + "chop"] == l_iPaid + 2, "paid no more, but still counted");

    // ---- the levels: three goes over 80 open the next one, or thirty goes, good or bad
    const sTownJob& l_oWater = *l_oB.f_Job(town_job::g_pszWater), & l_oFruit = *l_oB.f_Job(town_job::g_pszFruit);
    CHECK(l_oB.f_LevelsOpen(l_oWater) == 1 && l_oB.f_LevelNow(l_oWater) == 1 && !l_oB.f_ChooseLevel(l_oWater, 2), "one level at first");
    CHECK(!l_oB.f_NoteJob(l_oWater, 1, 81) && !l_oB.f_NoteJob(l_oWater, 1, 80) && !l_oB.f_NoteJob(l_oWater, 1, 95) && l_oB.f_HighsLeft(l_oWater, 1) == 1, "80 is not over 80");
    CHECK(l_oB.f_NoteJob(l_oWater, 1, 100) && l_oB.f_LevelsOpen(l_oWater) == 2 && l_oB.f_LevelNow(l_oWater) == 1, "the third one opens level 2; the player chooses it");
    CHECK(!l_oB.f_NoteJob(l_oWater, 1, 100) && l_oB.f_LevelsOpen(l_oWater) == 2, "more at level 1 open no level 3");
    CHECK(l_oB.f_ChooseLevel(l_oWater, 2) && l_oB.f_LevelNow(l_oWater) == 2, "chosen");
    for (int l_i = 0; l_i < 3; l_i++) l_oB.f_NoteJob(l_oWater, 2, 90);
    CHECK(l_oB.f_LevelsOpen(l_oWater) == 3 && l_oB.f_LevelsOpen(l_oFruit) == 1, "level 3, and the other jobs keep theirs");
    for (int l_i = 0; l_i < 29; l_i++) CHECK(!l_oB.f_NoteJob(l_oFruit, 1, 5), "not yet");
    CHECK(l_oB.f_NoteJob(l_oFruit, 1, 5) && l_oB.f_LevelsOpen(l_oFruit) == 2, "the thirtieth go opens it too");

    // ---- a phone tilted (tilt_sense.h): upright or flat, its screen turned or not; the gyroscope alone for a moment
    {
        const float l_fA = 0.3f, l_fG = 9.81f;
        cTiltSense l_oUp, l_oFlat, l_oSide;
        l_oUp.f_Accel({-l_fG * std::sin(l_fA), l_fG * std::cos(l_fA), 0.0f}, 0.016f);
        l_oFlat.f_Accel({-l_fG * std::sin(l_fA), 0.0f, l_fG * std::cos(l_fA)}, 0.016f);
        l_oSide.f_Accel({l_fG * std::cos(l_fA), l_fG * std::sin(l_fA), 0.0f}, 0.016f);   // its natural right side up, the screen's right side down
        CHECK(std::fabs(l_oUp.f_Angle(0) - l_fA) < 0.01f && std::fabs(l_oFlat.f_Angle(0) - l_fA) < 0.01f && std::fabs(l_oSide.f_Angle(1) - l_fA) < 0.01f, "right side down: +, however it is held");
        cTiltSense l_oTurn;
        CHECK(!l_oTurn.f_Known(), "nothing known yet");
        l_oTurn.f_Accel({0.0f, l_fG, 0.0f}, 0.016f);
        for (int l_i = 0; l_i < 60; l_i++) l_oTurn.f_Gyro({0.0f, 0.0f, -l_fA}, 1.0f / 60.0f);   // clockwise, as the player sees it
        CHECK(std::fabs(l_oTurn.f_Angle(0) - l_fA) < 0.02f, "the gyroscope turns it the same way");
        for (int l_i = 0; l_i < 180; l_i++) l_oTurn.f_Accel({0.0f, l_fG, 0.0f}, 1.0f / 60.0f);
        CHECK(std::fabs(l_oTurn.f_Angle(0)) < 0.01f, "the accelerometer brings it back");
        l_oTurn.f_Accel({NAN, NAN, NAN}, 0.016f);
        CHECK(std::isfinite(l_oTurn.f_Angle(0)), "not a number: left out");
        CHECK(cTiltSense::f_Way(0.5f, 0.5f) == 0.0f && cTiltSense::f_Way(0.9f, 0.5f) == 1.0f && cTiltSense::f_Way(0.1f, 0.5f) == -1.0f && cTiltSense::f_Way(0.6f, 0.5f) > 0.1f, "from how it was held");
    }

    // ---- a quest: only jobs after it was taken count; an afterQuest one waits
    auto l_fnQuest = [&](const std::string& l_strId) -> const sTownQuest& { return *std::find_if(l_oB.f_Quests().begin(), l_oB.f_Quests().end(), [&](const sTownQuest& l_oQ) { return l_oQ.m_strId == l_strId; }); };
    const sTownQuest& l_oBench = l_fnQuest("benches"), & l_oStall = l_fnQuest("stall"), & l_oSword = l_fnQuest("w_sword");
    CHECK(l_oB.f_State(l_oBench) == eQuestState::Open && l_oB.f_State(l_oStall) == eQuestState::Locked, "open, and one that waits for it");
    l_oB.f_Take(l_oBench);
    CHECK(l_oB.f_State(l_oBench) == eQuestState::Taken && l_oB.f_Have(l_oBench, l_oBench.m_vGoals[0]) == 0, "taken: the work before it does not count");
    l_oB.f_NoteJob(l_oChop, 1, 80);
    l_oB.f_NoteJob(l_oChop, 1, 80);
    CHECK(l_oB.f_State(l_oBench) == eQuestState::Ready, "ready");
    CHECK(cTownWorkBook::f_BuiltKey(l_jTown, [&](const std::string& l_s) { return l_mapFlags[l_s]; }).empty(), "nothing built yet");
    l_oB.f_Finish(l_oBench);
    CHECK(l_oB.f_State(l_oBench) == eQuestState::Done && l_oB.f_State(l_oStall) == eQuestState::Open, "done, and the next one opens");
    CHECK(l_oB.f_State(l_oSword) == eQuestState::Locked, "a weapon's waits for its chapter");
    l_setCleared.insert(l_oSword.m_strAfter);
    l_oB.f_Take(l_oSword);
    for (const sQuestGoal& l_oG : l_oSword.m_vGoals) { if (l_oG.m_strItem.empty()) for (int l_i = 0; l_i < l_oG.m_iCount; l_i++) l_oB.f_NoteJob(*l_oB.f_Job(l_oG.m_strJob), 1, 90); else l_mapBag[l_oG.m_strItem] = l_oG.m_iCount; }
    CHECK(l_oB.f_State(l_oSword) == eQuestState::Ready, "the weapon's quest is ready");
    l_mapBag[l_oSword.m_strMaterial] = 1;
    CHECK(l_oB.f_State(l_oSword) == eQuestState::Taken, "its material in the bag already: it waits");

    // ---- a house built again: its villager home first, then monsters beaten and jobs since it was taken (docs/gameplay/53)
    const sTownQuest& l_oClinic = l_fnQuest("rebuild_clinic");
    CHECK(l_oB.f_State(l_fnQuest("rebuild_elder_house")) == eQuestState::Open && l_oB.f_State(l_oClinic) == eQuestState::Locked, "the elder's from the start, the healer's once they are home");
    l_setHome.insert("healer");
    CHECK(l_oB.f_State(l_oClinic) == eQuestState::Open, "home: open");
    l_oB.f_NoteDefeat();
    l_oB.f_Take(l_oClinic);
    CHECK(l_oB.f_Beaten(l_oClinic) == 0, "a monster before it does not count");
    for (const sQuestGoal& l_oG : l_oClinic.m_vGoals) for (int l_i = 0; l_i < l_oG.m_iCount; l_i++) { CHECK(l_oB.f_State(l_oClinic) == eQuestState::Taken, "not yet"); if (l_oG.m_strJob == town_job::g_pszDefeat) l_oB.f_NoteDefeat(); else l_oB.f_NoteJob(*l_oB.f_Job(l_oG.m_strJob), 1, 90); }
    CHECK(l_oB.f_State(l_oClinic) == eQuestState::Ready, "all of it done");
    const auto l_fnClinic = [&](const std::string& l_strFlag) -> nlohmann::json {
        const nlohmann::json l_jNow = cTownWorkBook::f_BuiltTown(l_jTown, [&](const std::string& l_s) { return l_s == l_strFlag + "rebuild_clinic"; });
        for (const nlohmann::json& l_jP : l_jNow["plots"]) if (l_jP["id"] == "clinic") return l_jP;
        return nlohmann::json();
    };
    CHECK(l_fnClinic("none")["model"] == "ruin_low" && l_fnClinic(key_prefix::g_pszQuestOn)["model"] == "site" && l_fnClinic(key_prefix::g_pszQuestDone)["model"] == "clinic", "a ruin, a building site, the house");

    const auto l_fnRuin = [&](const char* l_pszAct, const std::string& l_strDone) { return cTownWorkBook::f_RuinOf(l_jTown, l_pszAct, [&](const std::string& l_s) { return l_s == key_prefix::g_pszQuestDone + l_strDone; }); };
    CHECK(l_fnRuin("main_shop", "") && (*l_fnRuin("main_shop", ""))["build"] == "rebuild_shop" && l_fnRuin("main_smith", "") && l_fnRuin("main_village", ""), "at the start the shop, the smithy and the village house are ruins: closed");
    CHECK(!l_fnRuin("main_shop", "rebuild_shop") && l_fnRuin("main_smith", "rebuild_shop"), "the shop built: it opens, the smithy does not");
    CHECK(!l_fnRuin("main_quests", "") && !l_fnRuin("main_climb", "") && !l_fnRuin("work_job_chop", ""), "the board, the tower and the jobs are never closed: they build the rest");

    // ---- a developer's button: all open and paid, nothing written down as reached
    const auto l_fnLocked = [&] { return std::count_if(l_oB.f_Quests().begin(), l_oB.f_Quests().end(), [&](const sTownQuest& l_oQ) { return l_oB.f_State(l_oQ) == eQuestState::Locked; }); };
    const int l_iWasOpen = l_oB.f_LevelsOpen(l_oFruit), l_iWasPaid = l_oB.f_PaidLeft(), l_iWasLocked = (int)l_fnLocked();
    CHECK(l_iWasLocked > 0, "some quests are still closed");
    l_oB.f_OpenAll(true);
    CHECK(l_oB.f_LevelsOpen(l_oFruit) == 3 && l_oB.f_PaidLeft() > 0 && l_fnLocked() == 0, "all of it open");
    CHECK(!l_oB.f_NoteJob(l_oFruit, 3, 90) && l_oB.f_PaidLeft() > 0, "a go at level 3 opens nothing and uses no paid go");
    l_oB.f_OpenAll(false);
    CHECK(l_oB.f_LevelsOpen(l_oFruit) == l_iWasOpen && l_oB.f_PaidLeft() == l_iWasPaid && (int)l_fnLocked() == l_iWasLocked, "switched off: as it was");

    // ---- the shipped data: each quest's names, items, weapon; and the town with nothing, one, all of them built
    std::set<std::string> l_setQuests, l_setBuilt;
    for (const sTownQuest& l_oQ : l_oB.f_Quests()) {
        CHECK(l_setQuests.insert(l_oQ.m_strId).second, "one quest an id: " + l_oQ.m_strId);
        CHECK(!l_oQ.m_vGoals.empty() && l_oQ.m_jTitle.contains("zh_TW") && l_oQ.m_jTitle.contains("en") && l_oQ.m_jDesc.contains("zh_TW") && l_oQ.m_jDesc.contains("en"), l_oQ.m_strId + ": its goals and words");
        for (const sQuestGoal& l_oG : l_oQ.m_vGoals) CHECK(l_oG.m_strItem.empty() ? l_oG.m_strJob == town_job::g_pszDefeat || l_oB.f_Job(l_oG.m_strJob) != nullptr : l_jItems.contains(l_oG.m_strItem), l_oQ.m_strId + ": a goal");
        for (const sWorkFind& l_oF : l_oQ.m_vItems) CHECK(l_jItems.contains(l_oF.m_strItem), l_oQ.m_strId + ": its reward " + l_oF.m_strItem);
        if (!l_oQ.m_strAfterQuest.empty()) CHECK(l_setQuests.count(l_oQ.m_strAfterQuest) > 0, l_oQ.m_strId + ": the quest before it stands before it");
        if (l_oQ.m_strKind == quest_kind::g_pszWeapon) {
            bool l_bSame = false;
            for (const nlohmann::json& l_jI : l_jStore["items"]) l_bSame = l_bSame || (l_jI["item"] == l_oQ.m_strWeapon && l_jI.contains("build") && l_jI["build"]["material"] == l_oQ.m_strMaterial);
            CHECK(l_bSame, l_oQ.m_strId + ": the store builds it from that material");
        }
    }
    std::set<std::string> l_setHouses, l_setSold;
    for (const char* l_pszList : {"props", "trees"}) for (const nlohmann::json& l_jP : l_jTown[l_pszList]) for (const char* l_pszKey : {"quest", "untilQuest"}) if (l_jP.contains(l_pszKey)) { const std::string l_strQ = l_jP[l_pszKey].get<std::string>(); CHECK(l_setQuests.count(l_strQ) > 0, "town.json names a quest there is: " + l_strQ); if (l_strQ.rfind("rebuild_", 0) != 0) l_setBuilt.insert(l_strQ); }
    for (const nlohmann::json& l_jP : l_jTown["plots"]) if (l_jP.contains("build")) { l_setHouses.insert(l_jP["build"].get<std::string>()); CHECK(l_jTown["models"].contains(l_jP["ruin"]["model"].get<std::string>()), "its ruin"); }
    for (const nlohmann::json& l_jI : l_jStore["items"]) { CHECK(l_jItems.contains(l_jI["item"].get<std::string>()), "sold: " + l_jI["item"].dump()); if (l_jI.contains("town")) l_setSold.insert(l_jI["town"].get<std::string>()); }
    for (const sTownQuest& l_oQ : l_oB.f_Quests()) CHECK((l_oQ.m_strKind == quest_kind::g_pszRebuild) == (l_setHouses.count(l_oQ.m_strId) > 0) && (l_oQ.m_strKind == quest_kind::g_pszRebuild) == (l_setSold.count(l_oQ.m_strId) > 0), l_oQ.m_strId + ": a house in town.json, and something new in the shop");
    for (const sTownQuest& l_oQ : l_oB.f_Quests()) CHECK((l_oQ.m_strKind == quest_kind::g_pszBuild) == (l_setBuilt.count(l_oQ.m_strId) > 0), l_oQ.m_strId + ": what helps the town grow stands in town.json");
    const nlohmann::json l_jNone = cTownWorkBook::f_BuiltTown(l_jTown, [](const std::string&) { return false; }), l_jAll = cTownWorkBook::f_BuiltTown(l_jTown, [](const std::string&) { return true; });
    CHECK(l_jNone["props"].size() < l_jAll["props"].size() && l_jAll["props"].size() + 15 == l_jTown["props"].size() && l_jAll["trees"].size() == l_jTown["trees"].size(), "nothing, and all of it (its fifteen heaps of rubble gone)");
    CHECK(cTownWorkBook::f_BuiltKey(l_jTown, [](const std::string& l_s) { return l_s == std::string(key_prefix::g_pszQuestDone) + "stall"; }) == ",stall,", "the key of what stands");
    for (const int l_iPeople : {0, 4, 10}) {   // every door still to be walked to, the jobs' signs too
        cTownPlan l_oPlan;
        CHECK(l_oPlan.f_Load(l_jAll, l_iPeople), "the town with everything built");
        for (const sTownPlot& l_oP : l_oPlan.f_Plots()) CHECK(!l_oPlan.f_Way(l_oPlan.f_Start(), l_oP.m_v2Door).empty(), "a way to " + l_oP.m_strId + " with " + std::to_string(l_iPeople) + " people");
    }
    std::printf(g_iFail ? "%d checks FAILED\n" : "town_work_test: all checks passed\n", g_iFail);
    return g_iFail ? 1 : 0;
}
