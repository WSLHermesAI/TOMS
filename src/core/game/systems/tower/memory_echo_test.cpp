// memory_echo_test.cpp -- remembered monsters (memory_echo.h; docs/gameplay/49 §6.4), with the shipped floors N01-N05.
// Exits 0 on success. Runs in assets/ (tests/CMakeLists.txt).
#include "memory_echo.h"

#include <json.hpp>
#include <cstdio>
#include <fstream>
#include <string>

using namespace toms;

static int g_iFail = 0;
static void f_Check(bool l_bOk, const std::string& l_strWhat) { if (!l_bOk) { std::printf("FAIL: %s\n", l_strWhat.c_str()); g_iFail++; } }
static nlohmann::json f_Read(const std::string& l_strPath) { std::ifstream l_oIn(l_strPath); return nlohmann::json::parse(l_oIn, nullptr, false); }

int main() {
    // the numbers: another monster's, or its own here
    const nlohmann::json l_jAs = {{"hp", 230}, {"atk", 108}, {"def", 217}, {"exp", 655}, {"gold", 3}, {"weaponExp", 4}};   // name-ok
    const tEchoes l_mapE = f_EchoesFromJson({{"slime", {{"as", "ghost_maiden"}, {"hp", 300}, {"atk_interval_ms", 2400}}}, {"bad", 3}});   // name-ok
    f_Check(l_mapE.size() == 1 && l_mapE.at("slime").m_strAs == "ghost_maiden", "read, a wrong one left out");
    const nlohmann::json l_jN = f_EchoNumbers(l_mapE.at("slime"), &l_jAs);
    f_Check(l_jN["hp"] == 300 && l_jN["atk"] == 108 && l_jN["exp"] == 655 && l_jN["weaponExp"] == 4 && l_jN["atk_interval_ms"] == 2400, "as the other, with its own HP");   // name-ok
    f_Check(f_EchoNumbers(sEcho{}, nullptr).empty(), "nothing said: nothing changed");

    // the same command again and again
    cMemoryGuard l_oG;
    l_oG.f_SetRules({3, 0.5f});
    l_oG.f_Start(true);
    for (int l_iK = 0; l_iK < 3; l_iK++) {
        f_Check(!l_oG.f_Warn(), "no warning before the third");
        l_oG.f_Command("attack");
        f_Check(l_oG.f_Damage(100) == 100, "the first three hit in full");
    }
    f_Check(l_oG.f_Warn() && !l_oG.f_Warn(), "warned once, before the fourth");
    l_oG.f_Command("attack");
    f_Check(l_oG.f_SeenThrough() && l_oG.f_Damage(100) == 50 && l_oG.f_Damage(1) == 1 && l_oG.f_Damage(0) == 0, "the fourth is seen through");
    l_oG.f_Command("spell:magic_thunder_1");
    f_Check(l_oG.f_Damage(100) == 100, "something else: in full");
    l_oG.f_Command("attack");
    f_Check(l_oG.f_Damage(100) == 100, "and the attack is new again");
    l_oG.f_Command("attack"); l_oG.f_Command("attack"); l_oG.f_Command(""); l_oG.f_Command("attack");
    f_Check(!l_oG.f_SeenThrough(), "a guard or a potion breaks the row");
    l_oG.f_Start(false);
    for (int l_iK = 0; l_iK < 6; l_iK++) l_oG.f_Command("attack");
    f_Check(!l_oG.f_Warn() && l_oG.f_Damage(100) == 100, "nobody remembers: nothing changes");

    // the shipped floors: every echo names a monster of enemies.json, and every monster on them is an echo
    const nlohmann::json l_jFoes = f_Read("data/enemies.json");
    for (const char* l_pszF : {"N01", "N02", "N03", "N04", "N05"}) {
        const nlohmann::json l_jS = f_Read(std::string("data/stages/") + l_pszF + ".json");
        f_Check(l_jS.is_object(), std::string(l_pszF) + " is there");
        if (!l_jS.is_object()) continue;
        const tEchoes l_mapS = f_EchoesFromJson(l_jS.value("echoes", nlohmann::json::object()));   // name-ok
        f_Check(!l_mapS.empty(), std::string(l_pszF) + " has echoes");
        for (const auto& [l_strId, l_oE] : l_mapS)
            f_Check(l_jFoes.contains(l_strId) && (l_oE.m_strAs.empty() || l_jFoes.contains(l_oE.m_strAs)), std::string(l_pszF) + ": " + l_strId + " as " + l_oE.m_strAs);
        const auto l_fnEcho = [&](const std::string& l_strId) { f_Check(l_mapS.count(l_strId) == 1, std::string(l_pszF) + ": " + l_strId + " has the old story's numbers"); };
        for (const auto& [l_strK, l_jV] : l_jS["legend"].items())   // name-ok
            if (const std::string l_strV = l_jV.get<std::string>(); l_strV.rfind("monster:", 0) == 0) l_fnEcho(l_strV.substr(8));   // name-ok
        for (const auto& [l_strK, l_jO] : l_jS["objects"].items())   // name-ok
            for (const char* l_pszList : {"party", "gauntlet"})   // name-ok
                for (const auto& l_jId : l_jO.value(l_pszList, nlohmann::json::array())) l_fnEcho(l_jId.get<std::string>());
    }
    std::printf(g_iFail ? "%d failed\n" : "memory_echo_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
