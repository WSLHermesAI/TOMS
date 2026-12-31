// hero_voice_test.cpp -- hero_voice.h, with battle.json's own shouts: 3 to 5 a voice, every weapon has one, once an attack, never the same
// twice in a row. Run in assets/. Exits 0 on success.
#include "hero_voice.h"

#include <json.hpp>

#include <cstdio>
#include <fstream>
#include <set>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

static nlohmann::json f_Read(const char* l_pszPath) { std::ifstream l_oIn(l_pszPath); return nlohmann::json::parse(l_oIn, nullptr, false, true); }

int main() {
    toms::cHeroVoice l_oNone;
    CHECK(l_oNone.f_Attack("sword").empty(), "no rules: silent");
    const nlohmann::json l_jBattle = f_Read("data/battle.json"), l_jPlay = f_Read("data/weapon_play.json"), l_jRes = f_Read("media/resources.json"), l_jMoves = f_Read("data/special_moves.json");
    const nlohmann::json l_jV = l_jBattle["heroVoice"];
    const std::string l_strRes = l_jRes.dump();
    for (const auto& [l_strVoice, l_jKeys] : l_jV["attack"].items()) {
        CHECK(l_jKeys.size() >= 3 && l_jKeys.size() <= 5, l_strVoice + ": 3 to 5 shouts");
        for (const auto& l_jK : l_jKeys) CHECK(l_strRes.find(l_jK.dump()) != std::string::npos, "a sound of resources.json: " + l_jK.dump());
    }
    toms::cHeroVoice l_oV;
    l_oV.f_SetRules(l_jV);
    int l_iWeapons = 0;
    const nlohmann::json l_jWeapons = l_jPlay.contains("weapons") ? l_jPlay["weapons"] : l_jPlay;
    for (const auto& [l_strW, l_jW] : l_jWeapons.items()) {
        if (l_strW == "default" || l_strW[0] == '_' || !l_jW.is_object() || !l_jV["weapons"].contains(l_strW)) continue;
        l_iWeapons++;
        std::set<std::string> l_setHeard;
        std::string l_strLast;
        for (int l_iK = 0; l_iK < 200; l_iK++) {
            const std::string l_strNow = l_oV.f_Attack(l_strW);
            CHECK(!l_strNow.empty() && l_strNow != l_strLast, l_strW + ": another each time");
            CHECK(l_oV.f_Attack(l_strW).empty(), "once an attack");
            l_oV.f_AttackOver();
            l_setHeard.insert(l_strLast = l_strNow);
        }
        CHECK(l_setHeard.size() == l_jV["attack"][l_jV["weapons"][l_strW].get<std::string>()].size(), l_strW + ": all of them heard");
    }
    CHECK(l_iWeapons >= 10, "the weapons have a voice: " + std::to_string(l_iWeapons));
    // every ultimate: its own call and its own sound
    std::set<std::string> l_setCall, l_setSound;
    int l_iMoves = 0;
    for (const auto& [l_strId, l_jM] : l_jMoves.items()) {
        if (!l_jM.is_object() || !l_jM.contains("shout")) continue;
        l_iMoves++;
        l_setCall.insert(l_jM["shout"].get<std::string>());
        CHECK(l_strRes.find(l_jM["shout"].dump()) != std::string::npos, "a sound of resources.json: " + l_jM["shout"].dump());
        for (const auto& l_jB : l_jM["finish"]) if (l_jB.value("fx", std::string()) == "sfx.ult_" + l_strId) l_setSound.insert(l_strId);
    }
    CHECK(l_iMoves >= 11 && (int)l_setCall.size() == l_iMoves && (int)l_setSound.size() == l_iMoves, "each ultimate has a call and a sound of its own: " + std::to_string(l_iMoves));
    if (g_iFail == 0) std::printf("hero_voice_test: ok\n");
    return g_iFail ? 1 : 0;
}
