// town_folk_test.cpp -- the people in the 3D town with the shipped data (docs/gameplay/40_TOWN_PEOPLE.md): the rescue book, the town
// growing with it, the walk map made again, and minutes of the people's life. No game, no window. Exits 0 on success.
#include "town_favors.h"
#include "town_folk.h"
#include "town_people.h"
#include "town_plan.h"
#include "town_walk_map.h"
#include "town_names.h"
#include "town_work_book.h"

#include "game_names.h"
#include "vfs.h"

#include <json.hpp>

#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

namespace {

std::set<std::string> g_setFlags;
nlohmann::json g_jHub;
bool f_Flag(const std::string& l_strF) { return g_setFlags.count(l_strF) > 0; }
std::string f_PlaceFlag(const std::string& l_strP) { return g_jHub.contains(l_strP) ? g_jHub[l_strP]["unlockFlag"].get<std::string>() : std::string(); }

nlohmann::json f_Read(const char* l_pszPath) {
    std::string l_strText;
    return toms::f_VfsReadAll(l_pszPath, l_strText) ? nlohmann::json::parse(l_strText, nullptr, false, true) : nlohmann::json();
}

// Every way of every person in this town can be walked: home to each area and work place that is there
void f_TestMap(const toms::sTownPeople& l_oPeople, const toms::cRescueBook& l_oBook, const toms::cTownPlan& l_oPlan, const std::string& l_strWhen) {
    toms::cTownWalkMap l_oMap;
    l_oMap.f_Build(l_oPlan);
    std::mt19937 l_oRng(7);
    glm::vec2 l_v2At;
    CHECK(l_oMap.f_Spot(toms::town_area::g_pszRoads, l_oRng, l_v2At) && l_oMap.f_OnRoad(l_v2At), "roads, " + l_strWhen);
    CHECK(!l_oMap.f_Spot("no such area", l_oRng, l_v2At), "an area that is not there");
    for (const toms::sTownPlot& l_oP : l_oPlan.f_Plots()) CHECK(!l_oMap.f_Free(l_oP.m_v2At) && l_oMap.f_Free(l_oP.m_v2Door), "a wall, and free ground at the door of " + l_oP.m_strId + ", " + l_strWhen);
    for (size_t l_nI = 0; l_nI < l_oPeople.m_vPeople.size(); l_nI++) {
        const toms::sTownPerson& l_oP = l_oPeople.m_vPeople[l_nI];
        if (!l_oBook.f_Rows()[l_nI].m_bHome) continue;
        const toms::sTownPlot* l_pHome = nullptr;
        for (const std::string& l_strH : l_oP.m_vHomes) for (const toms::sTownPlot& l_oPlot : l_oPlan.f_Plots()) if (!l_pHome && l_oPlot.m_bBuilt && l_oPlot.m_strId == l_strH) l_pHome = &l_oPlot;
        for (const toms::sTownPlot& l_oPlot : l_oPlan.f_Plots()) if (!l_pHome && l_oPlot.m_strId == toms::town_plot::g_pszCastle) l_pHome = &l_oPlot;
        CHECK(l_pHome, l_oP.m_strId + " has a home, " + l_strWhen);
        if (!l_pHome) continue;
        std::vector<std::string> l_vTo = l_oP.m_vAreas;
        for (const toms::sTownWork& l_oW : l_oP.m_vWork) l_vTo.push_back(l_oW.m_strArea);
        int l_iThere = 0;
        for (const std::string& l_strTo : l_vTo) {
            if (!l_oMap.f_Spot(l_strTo, l_oRng, l_v2At)) continue;
            l_iThere++;
            const std::vector<glm::vec2> l_vWay = l_oMap.f_Way(l_pHome->m_v2Door, l_v2At, 3u);
            CHECK(!l_vWay.empty() && glm::length(l_vWay.back() - l_v2At) < 0.6f, l_oP.m_strId + " finds the way to " + l_strTo + ", " + l_strWhen);
            glm::vec2 l_v2Prev = l_pHome->m_v2Door;
            for (const glm::vec2& l_v2C : l_vWay) {
                for (int l_iK = 0; l_iK <= 20; l_iK++) CHECK(l_oMap.f_Free(glm::mix(l_v2Prev, l_v2C, (float)l_iK / 20.0f)), l_oP.m_strId + " walks through nothing to " + l_strTo + ", " + l_strWhen + " at " + std::to_string(l_v2C.x) + " " + std::to_string(l_v2C.y));
                l_v2Prev = l_v2C;
            }
        }
        CHECK(l_iThere > 0, l_oP.m_strId + " has somewhere to go, " + l_strWhen);
    }
}

// Minutes of the town's life, a hero standing far off, then beside somebody
void f_TestLife(const toms::sTownPeople& l_oPeople, const toms::cRescueBook& l_oBook, const toms::cTownPlan& l_oPlan) {
    toms::cTownWalkMap l_oMap;
    l_oMap.f_Build(l_oPlan);
    toms::cTownFolk l_oFolk;
    l_oFolk.f_SetFlag(f_Flag);
    l_oFolk.f_Seed(11);
    const glm::vec2 l_v2Meet = l_oPlan.f_Start() - glm::vec2(0.0f, 4.0f);
    l_oFolk.f_Enter(l_oPeople, l_oBook, l_oPlan, l_oMap, true, l_v2Meet);
    int l_iWaiting = 0;
    for (const toms::sTownWalker& l_oW : l_oFolk.f_Walkers()) l_iWaiting += l_oW.m_bNew && l_oW.f_Out() && glm::length(l_oW.m_v2At - l_v2Meet) < 4.0f ? 1 : 0;
    CHECK(l_iWaiting >= 3, "the new ones wait before the hero: " + std::to_string(l_iWaiting));
    CHECK(l_oFolk.f_Out() >= 3, "people are about already when the hero comes");
    const glm::vec2 l_v2Away(-500.0f);
    std::map<toms::eTownDoing, int> l_mapSeen;
    std::set<const toms::sTownLine*> l_setSaid;
    std::vector<int> l_vWentIn(l_oPeople.m_vPeople.size(), 0), l_vMidway(l_oPeople.m_vPeople.size(), 0);
    float l_fRoad = 0.0f, l_fAll = 0.0f;
    std::vector<toms::sTownWalker> l_vOld = l_oFolk.f_Walkers();
    for (int l_iF = 0; l_iF < 30 * 600; l_iF++) {   // ten minutes
        l_oFolk.f_Update(1.0f / 30.0f, l_v2Away);
        CHECK(l_oFolk.f_Out() <= l_oPeople.m_iMostOut, "not more than mostOut");
        for (size_t l_nI = 0; l_nI < l_vOld.size(); l_nI++) {
            const toms::sTownWalker& l_oW = l_oFolk.f_Walkers()[l_nI];
            l_mapSeen[l_oW.m_eDoing]++;
            if (l_oW.m_pSay) l_setSaid.insert(l_oW.m_pSay);
            if (!l_oBook.f_Rows()[l_nI].m_bHome) { CHECK(l_oW.m_eDoing == toms::eTownDoing::Away, "nobody not rescued is there"); continue; }
            if (l_oW.f_Out() && !l_oMap.f_Free(l_oW.m_v2At)) CHECK(false, l_oPeople.m_vPeople[l_nI].m_strId + " stands in a wall");
            if (l_oW.f_Out() && l_vOld[l_nI].f_Out()) {
                const float l_fStep = glm::length(l_oW.m_v2At - l_vOld[l_nI].m_v2At);
                CHECK(l_fStep < 0.12f, l_oPeople.m_vPeople[l_nI].m_strId + " walks, never jumps");
                l_fAll += l_fStep;
                if (l_oMap.f_OnRoad(l_oW.m_v2At)) l_fRoad += l_fStep;
            }
            if (l_vOld[l_nI].m_eDoing == toms::eTownDoing::GoIn && l_oW.m_eDoing == toms::eTownDoing::Inside) { l_vWentIn[l_nI]++; CHECK(glm::length(l_oW.m_v2At - l_oW.m_v2Door) < 0.7f, "in by their own door"); }
            if (l_oW.m_eDoing == toms::eTownDoing::Pause && !l_oW.m_vWay.empty() && l_vOld[l_nI].m_eDoing == toms::eTownDoing::Walk) l_vMidway[l_nI]++;
        }
        l_vOld = l_oFolk.f_Walkers();
    }
    for (toms::eTownDoing l_eD : {toms::eTownDoing::Inside, toms::eTownDoing::Walk, toms::eTownDoing::Pause, toms::eTownDoing::Work, toms::eTownDoing::Chat, toms::eTownDoing::GoIn})
        CHECK(l_mapSeen[l_eD] > 0, "in ten minutes everything is seen: " + std::to_string((int)l_eD));
    int l_iIn = 0, l_iMid = 0;
    for (size_t l_nI = 0; l_nI < l_vWentIn.size(); l_nI++) { l_iIn += l_vWentIn[l_nI] > 0 ? 1 : 0; l_iMid += l_vMidway[l_nI]; }
    CHECK(l_iIn >= 4, "people go home and in: " + std::to_string(l_iIn));   // (4 to 16 by the seed)
    CHECK(l_iMid >= 8, "...and stop on the way: " + std::to_string(l_iMid));
    CHECK(l_setSaid.size() >= 25, "they say many things: " + std::to_string(l_setSaid.size()));
    CHECK(l_fRoad > l_fAll * 0.5f, "mostly along the roads: " + std::to_string(l_fRoad / l_fAll));
    std::printf("ten minutes: %d went in, %d stops on the way, %d lines, %.0f%% on roads\n", l_iIn, l_iMid, (int)l_setSaid.size(), 100.0f * l_fRoad / l_fAll);

    int l_iWho = -1;   // the hero beside one who walks: they stop, look at him, greet; he leaves, they go on
    for (size_t l_nI = 0; l_nI < l_vOld.size(); l_nI++) if (l_vOld[l_nI].m_eDoing == toms::eTownDoing::Walk && l_vOld[l_nI].m_iTrips >= 0) l_iWho = (int)l_nI;
    CHECK(l_iWho >= 0, "somebody walks");
    if (l_iWho < 0) return;
    const glm::vec2 l_v2Hero = l_vOld[(size_t)l_iWho].m_v2At + glm::vec2(1.2f, 0.0f);
    for (int l_iF = 0; l_iF < 45; l_iF++) l_oFolk.f_Update(1.0f / 30.0f, l_v2Hero);
    const toms::sTownWalker& l_oW = l_oFolk.f_Walkers()[(size_t)l_iWho];
    CHECK(l_oW.m_eDoing == toms::eTownDoing::Hero && l_oW.m_pSay && l_oFolk.f_Near(l_v2Hero) >= 0, "they stop for the hero and greet");
    CHECK(std::sin(l_oW.m_fFace) > 0.9f, "...looking at him (he stands to the east)");
    l_oFolk.f_Hold(l_iWho);
    for (int l_iF = 0; l_iF < 90; l_iF++) l_oFolk.f_Update(1.0f / 30.0f, l_v2Away);
    CHECK(l_oFolk.f_Walkers()[(size_t)l_iWho].m_eDoing == toms::eTownDoing::Hero, "held: they wait for a hero on his way");
    l_oFolk.f_Met(l_iWho);
    for (int l_iF = 0; l_iF < 90; l_iF++) l_oFolk.f_Update(1.0f / 30.0f, l_v2Away);
    CHECK(l_oFolk.f_Walkers()[(size_t)l_iWho].m_eDoing != toms::eTownDoing::Hero, "after the talk they go on");
}

// What they give and ask for (docs/gameplay/40 §6): the shipped data is whole, and the flags lead from one request to the next
void f_TestFavors(const nlohmann::json& l_jFile, const toms::sTownPeople& l_oPeople) {
    toms::cTownFavors l_oFavors;
    l_oFavors.f_Load(l_jFile);
    const nlohmann::json l_jItems = f_Read("data/items.json");
    const toms::sTownFavorLabels l_oLabels = {"thanks", "give", "later", "ok"};
    toms::cRescueBook l_oBook;
    auto l_fnRead = [&] { l_oBook.f_Read(l_oPeople, f_PlaceFlag, f_Flag); return l_oFavors.f_Open(l_oPeople, l_oBook, f_Flag); };
    auto l_fnActs = [&](const nlohmann::json& l_jActs, const std::string& l_strFor) {
        CHECK(l_jActs.is_array() && !l_jActs.empty(), l_strFor + " gives something");
        for (const nlohmann::json& l_jA : l_jActs) CHECK((l_jA.value("type", std::string()) == "give" && l_jItems.contains(l_jA.value("itemId", std::string()))) || (l_jA.value("type", std::string()) == "addStat" && l_jA.value("delta", 0) > 0), l_strFor + ": " + l_jA.dump());
    };
    auto l_fnDo = [](const nlohmann::json& l_jChoice) { for (const nlohmann::json& l_jA : l_jChoice["actions"]) if (l_jA["type"] == "setFlag") g_setFlags.insert(l_jA["flag"].get<std::string>()); };
    const nlohmann::json l_jOwn = {{"start", "root"}, {"nodes", {{"root", {{"text", "hello"}}}}}};

    g_setFlags = {"hub.village"};
    l_fnRead();
    for (size_t l_nI = 0; l_nI < l_oPeople.m_vPeople.size(); l_nI++) {
        const toms::sTownPerson& l_oP = l_oPeople.m_vPeople[l_nI];
        const bool l_bRescued = f_PlaceFlag(l_oP.m_strPlace).rfind("home.", 0) == 0;
        CHECK(l_bRescued == (l_oFavors.f_Gifts().count(l_oP.m_strId) > 0), l_oP.m_strId + ": everybody rescued has a gift, nobody else");
        const nlohmann::json l_jTalk = f_Read(("data/dialogue/" + g_jHub[l_oP.m_strPlace]["action"]["npc"].get<std::string>() + ".json").c_str());
        CHECK(l_jTalk.contains("start") && l_jTalk["start"].is_string() && l_jTalk["nodes"].contains(l_jTalk["start"].get<std::string>()), l_oP.m_strId + "'s own talk can follow the page put before it");
        if (!l_bRescued) continue;
        l_fnActs(l_oFavors.f_Gifts().at(l_oP.m_strId).m_jActions, l_oP.m_strId);
    }
    CHECK(!l_oFavors.f_Open(l_oPeople, l_oBook, f_Flag), "nobody rescued: no request");

    g_setFlags.insert("home.baker");
    CHECK(!l_fnRead(), "not talked to yet: no request");
    nlohmann::json l_jTalk = l_jOwn;
    CHECK(l_oFavors.f_Dress(l_jTalk, "baker", true, nullptr, f_Flag, l_oLabels) && l_jTalk["start"] == "town_gift", "the first talk opens with the gift");
    CHECK(l_jTalk["nodes"]["town_gift"]["choices"][0]["next"] == "root", "...then the baker's own talk");
    l_fnDo(l_jTalk["nodes"]["town_gift"]["choices"][0]);
    l_jTalk = l_jOwn;
    CHECK(!l_oFavors.f_Dress(l_jTalk, "baker", true, nullptr, f_Flag, l_oLabels) && l_jTalk == l_jOwn, "the gift is given once");

    std::vector<std::string> l_vFlags;   // everybody home and talked to: every request, one after the other
    for (const toms::sTownPerson& l_oP : l_oPeople.m_vPeople) { l_vFlags.push_back(f_PlaceFlag(l_oP.m_strPlace)); l_vFlags.push_back(toms::cRescueBook::f_MetFlag(l_oP.m_strId)); }
    g_setFlags.insert("town.met.baker");
    const toms::sTownRequest* l_pR = l_fnRead();
    CHECK(l_pR && l_pR->m_strWho == "baker", "the baker asks first");
    size_t l_nDone = 0;
    for (; l_pR && l_nDone < 100; l_nDone++) {
        CHECK(l_jItems.contains(l_pR->m_strItem), l_pR->m_strId + " asks for an item there is");
        l_fnActs(l_pR->m_jReward, l_pR->m_strId);
        l_jTalk = l_jOwn;
        CHECK(l_oFavors.f_Dress(l_jTalk, l_pR->m_strWho, true, l_pR, f_Flag, l_oLabels) || l_nDone == 0, l_pR->m_strWho + "'s talk");
        if (l_jTalk["start"] == "town_gift") { l_fnDo(l_jTalk["nodes"]["town_gift"]["choices"][0]); l_jTalk = l_jOwn; l_oFavors.f_Dress(l_jTalk, l_pR->m_strWho, true, l_pR, f_Flag, l_oLabels); }
        CHECK(l_jTalk["start"] == "town_ask", l_pR->m_strId + " is asked");
        const nlohmann::json& l_jChoices = l_jTalk["nodes"]["town_ask"]["choices"];
        CHECK(l_jChoices[0]["requires"]["itemId"] == l_pR->m_strItem && l_jChoices[0]["requires"]["count"] == l_pR->m_iCount && l_jChoices[0]["actions"][0]["type"] == "take", "handed over only when he has them");
        l_fnDo(l_jChoices[1]);
        for (const std::string& l_strF : l_vFlags) g_setFlags.insert(l_strF);   // (all the others come home meanwhile)
        CHECK(l_fnRead() == l_pR, "the one heard stays the one open");
        l_fnDo(l_jChoices[0]);
        CHECK(!l_fnRead(), "done: no other before the next climb");
        g_setFlags.erase("town.rest");
        l_pR = l_fnRead();
    }
    CHECK(l_nDone == l_oFavors.f_Requests().size() && l_nDone >= 10, "every request came once: " + std::to_string(l_nDone));
}

}  // namespace

int main() {
    const nlohmann::json l_jWhole = f_Read("data/town.json");
    const nlohmann::json l_jTown = toms::cTownWorkBook::f_BuiltTown(l_jWhole, [](const std::string&) { return false; });   // before any of the town's quests
    const nlohmann::json l_jBuilt = toms::cTownWorkBook::f_BuiltTown(l_jWhole, [](const std::string&) { return true; });    // after all of them
    g_jHub = f_Read("data/hub.json");
    toms::sTownPeople l_oPeople;
    CHECK(l_oPeople.f_Load(f_Read("data/town_people.json")), "data/town_people.json");
    toms::cRescueBook l_oBook;
    toms::cTownPlan l_oPlan;
    float l_fWas = 0.0f;
    std::vector<std::string> l_vFlags = {"hub.village"};   // the story's order; every size of the town on the way
    for (const char* l_pszF : {"baker", "healer", "village_boy", "chest_peddler", "blacksmith", "cartographer", "innkeeper", "scholar", "dwarf", "archer_scout", "miller", "mira", "bran", "parents", "children"}) l_vFlags.push_back(std::string("home.") + l_pszF);
    for (const std::string& l_strF : l_vFlags) {
        g_setFlags.insert(l_strF);
        l_oBook.f_Read(l_oPeople, f_PlaceFlag, f_Flag);
        CHECK(l_oPlan.f_Load(l_jTown, l_oBook.f_Rescued()), "data/town.json");
        const float l_fArea = l_oPlan.f_Size().x * l_oPlan.f_Size().y;
        CHECK(l_fArea >= l_fWas, "the town only grows");
        l_fWas = l_fArea;
        f_TestMap(l_oPeople, l_oBook, l_oPlan, std::to_string(l_oBook.f_Rescued()) + " rescued");
        // the same with everything the town's quests build
        toms::cTownPlan l_oFull;
        CHECK(l_oFull.f_Load(l_jBuilt, l_oBook.f_Rescued()), "data/town.json, all built");
        f_TestMap(l_oPeople, l_oBook, l_oFull, std::to_string(l_oBook.f_Rescued()) + " rescued, all built");
    }
    for (size_t l_nI = 0; l_nI < l_oPeople.m_vPeople.size(); l_nI++) CHECK(l_oBook.f_Rows()[l_nI].m_bHome && !l_oBook.f_Rows()[l_nI].m_bMet, l_oPeople.m_vPeople[l_nI].m_strId + " is home in the end");
    CHECK(l_oBook.f_Rescued() == (int)l_oPeople.m_vPeople.size() - 2, "all but the elder and the weapon master were rescued");
    g_setFlags.insert(toms::cRescueBook::f_MetFlag("baker"));
    l_oBook.f_Read(l_oPeople, f_PlaceFlag, f_Flag);
    int l_iMet = 0;
    for (const toms::sRescued& l_oR : l_oBook.f_Rows()) l_iMet += l_oR.m_bMet ? 1 : 0;
    CHECK(l_iMet == 1, "one was talked to");
    f_TestLife(l_oPeople, l_oBook, l_oPlan);
    CHECK(l_oPlan.f_Load(l_jBuilt, l_oBook.f_Rescued()), "data/town.json, all built");
    f_TestLife(l_oPeople, l_oBook, l_oPlan);
    f_TestFavors(f_Read("data/town_people.json"), l_oPeople);
    if (g_iFail) { std::printf("%d check(s) failed\n", g_iFail); return 1; }
    std::printf("town_folk_test: ok\n");
    return 0;
}
