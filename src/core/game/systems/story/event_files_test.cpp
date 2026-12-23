// event_files_test -- one JSON file an event (event_files.h; docs/gameplay/event_editor/09_STORY_LINES.md §4): the loader
// with files of its own, then the shipped events: every file on disk is read, in a folder categories.json lists, with
// real categories and its words in Chinese and English.
// Run in assets/ (tests/CMakeLists.txt).
#include "event_files.h"
#include "talk_system.h"
#include "vfs.h"

#include <json.hpp>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>

namespace {

int g_iChecks = 0, g_iFailed = 0;
#define CHECK(cond, ...) do { ++g_iChecks; if (!(cond)) { ++g_iFailed; \
    std::printf("  FAIL: %s:%d  ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

namespace fs = std::filesystem;

void f_Put(const fs::path& l_oPath, const std::string& l_strText) {
    fs::create_directories(l_oPath.parent_path());
    std::ofstream(l_oPath, std::ios::binary) << l_strText;
}

void f_TestLoader() {
    const fs::path l_oDir = fs::temp_directory_path() / "toms_event_files_test";
    std::error_code l_oEc;
    fs::remove_all(l_oDir, l_oEc);
    f_Put(l_oDir / "categories.json", R"({"folders": [{"id": "b"}, {"id": "a"}, {"id": "empty"}]})");
    f_Put(l_oDir / "a" / "ev_2.json", R"({"eventId": "ev_2", "kind": "cache", "title": {"en": "Two", "zh_TW": "二"}, "desc": "shared.desc",
        "pickup": {"hp": 10, "gold": 12}})");
    f_Put(l_oDir / "a" / "ev_1.json", R"({"eventId": "ev_1", "kind": "trap", "text": {"en": "Ouch"}, "pickup": {"hp": -8, "shard": true}})");
    f_Put(l_oDir / "b" / "ev_3.json", R"({"eventId": "ev_3", "kind": "whisper"})");
    f_Put(l_oDir / "b" / "ev_wrong_name.json", R"({"eventId": "ev_4"})");
    f_Put(l_oDir / "b" / "broken.json", "{");
    f_Put(l_oDir / "b" / "note.txt", "not an event");
    toms::cEventFiles l_oF;
    CHECK(l_oF.f_Load(l_oDir.string(), (l_oDir / "categories.json").string()), "the events load");
    CHECK(l_oF.f_All().size() == 3, "three events (%zu)", l_oF.f_All().size());
    if (l_oF.f_All().size() == 3)
        CHECK(l_oF.f_All()[0].m_strId == "ev_3" && l_oF.f_All()[1].m_strId == "ev_1" && l_oF.f_All()[2].m_strId == "ev_2",
              "the folders' order, then the files' names");
    CHECK(l_oF.f_Problems().size() == 2, "a file named for another id and a broken file are named (%zu)", l_oF.f_Problems().size());
    const toms::sEventFile* l_pE = l_oF.f_Find("ev_2");
    CHECK(l_pE && l_pE->m_strFolder == "a" && l_pE->m_jRec["title"] == "ev_2.title" && l_pE->m_jRec["desc"] == "shared.desc",
          "own words become the event's key, a shared line keeps its own");
    CHECK(l_oF.f_Words().count("ev_2.title") && l_oF.f_Words().at("ev_2.title")["en"] == "Two" && !l_oF.f_Words().count("shared.desc"),
          "the words, by that key");
    CHECK(l_oF.f_Records().size() == 3 && !l_oF.f_Find("ev_4"), "the records as one list");
    if (l_pE) {
        const toms::sEventPickup l_oP = toms::f_EventPickup(l_pE->m_jRec);
        CHECK(l_oP.m_iHp == 10 && l_oP.m_iGold == 12 && !l_oP.m_bShard && l_oP.f_Any(), "a cache's pickup");
    }
    if (const toms::sEventFile* l_pT = l_oF.f_Find("ev_1")) CHECK(toms::f_EventPickup(l_pT->m_jRec).m_iHp == -8 && toms::f_EventPickup(l_pT->m_jRec).m_bShard, "a trap's pickup");
    CHECK(!toms::f_EventPickup(nlohmann::json()).f_Any(), "no pickup");
    CHECK(!l_oF.f_Load(l_oDir.string(), (l_oDir / "none.json").string()) && l_oF.f_All().empty() && !l_oF.f_Problems().empty(), "no list of folders: nothing, and it says so");
    fs::remove_all(l_oDir, l_oEc);
}

void f_TestShipped() {
    toms::cEventFiles l_oF;
    CHECK(l_oF.f_Load("data/events", "data/events/categories.json"), "the shipped events load");
    for (const std::string& l_strP : l_oF.f_Problems()) CHECK(false, "%s", l_strP.c_str());
    size_t l_nFiles = 0;
    std::set<std::string> l_setFolders(l_oF.f_Folders().begin(), l_oF.f_Folders().end());
    for (const auto& l_oE : fs::directory_iterator("data/events")) {
        if (!l_oE.is_directory()) continue;
        const std::string l_strFolder = l_oE.path().filename().string();
        CHECK(l_setFolders.count(l_strFolder), "events/%s is not in categories.json's folders: its events are never read", l_strFolder.c_str());
        l_nFiles += toms::f_VfsListDir("data/events/" + l_strFolder).size();
    }
    CHECK(l_oF.f_All().size() == l_nFiles && l_nFiles >= 100, "every file is an event (%zu of %zu)", l_oF.f_All().size(), l_nFiles);

    std::string l_strCat;
    toms::f_VfsReadAll("data/events/categories.json", l_strCat);
    const nlohmann::json l_jCat = nlohmann::json::parse(l_strCat, nullptr, false);
    std::set<std::string> l_setHand;   // the categories an event may write; the others are worked out from the data
    for (const auto& l_jG : l_jCat["groups"])
        for (const auto& l_jC : l_jG["categories"])
            if (l_jC.value("set", l_jG.value("set", std::string())) == "hand") l_setHand.insert(l_jC.value("id", std::string()));
    CHECK(l_setHand.count("main") && l_setHand.count("side") && !l_setHand.count("weapon"), "the categories set by hand");
    for (const toms::sEventFile& l_oE : l_oF.f_All()) {
        const char* l_pszId = l_oE.m_strId.c_str();
        CHECK(l_oE.m_jRec.contains("categories") && l_oE.m_jRec["categories"].is_array(), "%s: a list of categories", l_pszId);
        for (const auto& l_jC : l_oE.m_jRec.value("categories", nlohmann::json::array()))
            CHECK(l_jC.is_string() && l_setHand.count(l_jC.get<std::string>()), "%s: category %s is not one set by hand", l_pszId, l_jC.dump().c_str());
    }
    for (const auto& [l_strKey, l_jWords] : l_oF.f_Words())
        for (const char* l_pszLang : {"zh_TW", "en"})
            CHECK(!l_jWords.value(l_pszLang, std::string()).empty(), "%s has no %s", l_strKey.c_str(), l_pszLang);

    // the village elder's topics keep their order (they were read in the order of one file)
    const auto l_mapTopics = toms::talk::f_CollectTopics({l_oF.f_Records()});
    auto l_itV = l_mapTopics.find("villager");
    CHECK(l_itV != l_mapTopics.end() && l_itV->second.size() >= 6 && l_itV->second[0].m_strEventId == "ev_elder_north_road" &&
              l_itV->second[1].m_strEventId == "ev_elder_well_night" && l_itV->second[5].m_strEventId == "ev_elder_potion",
          "the elder's topics in their order");
}

}  // namespace

int main() {
    f_TestLoader();
    f_TestShipped();
    std::printf("event_files_test: %d checks, %d failed\n", g_iChecks, g_iFailed);
    return g_iFailed == 0 ? 0 : 1;
}
