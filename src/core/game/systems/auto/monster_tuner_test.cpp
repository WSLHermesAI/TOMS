// monster_tuner_test.cpp -- the tuning pause's file edits without the game (monster_tuner.h; docs/gameplay/34 §6.3): a
// monster's numbers set in enemies.json's text with its layout kept (a field on a shared line, one it lacks, its magic's
// INT and resistances), only that monster touched, the changes listed; the tuning log's entry appended in the layout
// tools/balance/apply_dq3_curve.py writes. Exits 0 on success.
#include "field_keys.h"
#include "monster_tuner.h"

#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    const std::string l_strText =
        "{\r\n"
        "  \"slime\": {\r\n"
        "    \"attacks\": [{\"pose\": \"lunge\", \"answer\": \"tap\", \"hp\": 3}],\r\n"
        "    \"sprite\": \"slime.png\",\r\n"
        "    \"magic\": {\"resist\": {\"poison\": 0.5}},\r\n"
        "    \"hp\": 54, \"body\": 1,\r\n"
        "    \"atk\": 68,\r\n"
        "    \"def\": 75,\r\n"
        "    \"exp\": 92,\r\n"
        "    \"drops\": [{\"item\": \"junk\", \"chance\": 0.35}],\r\n"
        "    \"gold\": 1\r\n"
        "  },\r\n"
        "  \"bat\": {\r\n"
        "    \"hp\": 8, \"body\": 1,\r\n"
        "    \"atk\": 9\r\n"
        "  }\r\n"
        "}\r\n";
    {   // the slime's HP (on the line it shares), ATK the same, its attack interval (not there yet), its INT and poison
        std::string l_strT = l_strText;
        std::vector<toms::sTuneChange> l_vCh;
        std::string l_strErr;
        const toms::tTuneValues l_mapNew = {{"hp", 60}, {"atk", 68}, {"atk_interval_ms", 2500}, {"magic.int", 12}, {"magic.resist.poison", 0.25}, {"magic.resist.dark", 1.0}};
        CHECK(toms::cMonsterTuner::f_SetFields(l_strT, "slime", l_mapNew, l_vCh, l_strErr), "the edit: " + l_strErr);
        CHECK(l_strT.find("    \"hp\": 60, \"body\": 1,\r\n") != std::string::npos, "HP on its shared line, the rest of it kept");
        CHECK(l_strT.find("\"answer\": \"tap\", \"hp\": 3}") != std::string::npos, "an \"hp\" inside its attacks untouched");
        CHECK(l_strT.find("    \"atk_interval_ms\": 2500,\r\n") != std::string::npos, "a field it lacked: its own line");
        CHECK(l_strT.find("    \"magic\": {\"resist\": {\"poison\": 0.25}, \"int\": 12},\r\n") != std::string::npos, "its magic, in its order");
        CHECK(l_strT.find("  \"bat\": {\r\n    \"hp\": 8, \"body\": 1,") != std::string::npos, "the bat untouched");
        CHECK(l_strT.find("\r\n") != std::string::npos && l_strT.find("\n    \"atk_interval_ms\"") != std::string::npos, "the file's line ends kept");
        CHECK(l_vCh.size() == 4, "4 changes (ATK and dark the same as before): " + std::to_string(l_vCh.size()));
        bool l_bHp = false, l_bNew = false;
        for (const auto& l_oC : l_vCh) {
            if (l_oC.m_strField == "hp") l_bHp = l_oC.m_jOld == 54 && l_oC.m_jNew == 60;
            if (l_oC.m_strField == "atk_interval_ms") l_bNew = l_oC.m_jOld.is_null() && l_oC.m_jNew == 2500;
        }
        CHECK(l_bHp && l_bNew, "each change: old -> new");
        CHECK(!nlohmann::json::parse(l_strT, nullptr, false).is_discarded(), "still JSON");
    }
    {   // no magic line yet: one is made
        std::string l_strT = l_strText;
        std::vector<toms::sTuneChange> l_vCh;
        std::string l_strErr;
        CHECK(toms::cMonsterTuner::f_SetFields(l_strT, "bat", {{"magic.int", 5}}, l_vCh, l_strErr), "bat: " + l_strErr);
        CHECK(l_strT.find("    \"hp\": 8, \"body\": 1,\r\n    \"magic\": {\"int\": 5},\r\n") != std::string::npos, "its magic after its HP line");
    }
    {   // no such monster
        std::string l_strT = l_strText;
        std::vector<toms::sTuneChange> l_vCh;
        std::string l_strErr;
        CHECK(!toms::cMonsterTuner::f_SetFields(l_strT, "dragon", {{"hp", 1}}, l_vCh, l_strErr) && l_strT == l_strText, "no dragon: nothing changed");
    }
    {   // the values as the file has them
        const nlohmann::json l_jM = nlohmann::json::parse("{\"hp\": 54, \"magic\": {\"resist\": {\"poison\": 0.5}}}");
        const toms::tTuneValues l_mapV = toms::cMonsterTuner::f_ValuesOf(l_jM, {"poison", "dark"});
        CHECK(l_mapV.at("hp") == 54 && l_mapV.at("atk_interval_ms") == 4000 && l_mapV.at("magic.resist.poison") == 0.5 && l_mapV.at("magic.resist.dark") == 1.0,
              "defaults for what it lacks");
    }
    {   // the tuning log
        std::vector<toms::sTuneChange> l_vCh = {{"slime", "hp", 54, 60}};
        const std::string l_strLog = toms::cMonsterTuner::f_AppendLog("", "2026-12-14", "test", "a test", l_vCh, "too easy");
        const nlohmann::json l_jL = nlohmann::json::parse(l_strLog, nullptr, false);
        CHECK(l_jL.is_object() && l_jL["entries"].size() == 1, "a new log with one entry");
        CHECK(l_strLog.find("        {\"file\": \"assets/data/enemies.json\", \"id\": \"slime\", \"field\": \"hp\", \"old\": 54, \"new\": 60, \"why\": \"too easy\"}") != std::string::npos,
              "one change a line, as apply_dq3_curve.py writes them");
        const std::string l_strTwo = toms::cMonsterTuner::f_AppendLog(l_strLog, "2026-12-15", "test", "again", l_vCh, "x");
        CHECK(nlohmann::json::parse(l_strTwo)["entries"].size() == 2, "the next entry after it");
    }
    if (g_iFail == 0) std::printf("monster_tuner_test: OK\n");
    return g_iFail == 0 ? 0 : 1;
}
