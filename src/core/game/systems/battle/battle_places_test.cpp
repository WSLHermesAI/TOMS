// battle_places_test.cpp -- battle_places.h: a fight's place by its boss, its floor's look, then its floor's number; a row made
// from another. Plain data, no game. Exits 0 on success.
#include "battle_places.h"

#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    toms::cBattlePlaces l_oP;
    CHECK(!l_oP.f_Pick("wood", 1, ""), "no rows: no place");
    l_oP.f_SetRows(nlohmann::json::parse(R"([
        {"id": "ruins", "from": 1, "to": 40, "looks": ["castle"], "exposure": 0.25, "light": {"intensity": 4, "ambient": 0.3}, "props": [{"model": "a"}]},
        {"id": "village", "looks": ["wood"], "exposure": 0.5},
        {"id": "storm", "base": "ruins", "light": {"intensity": 9}, "moreProps": [{"model": "b"}]}])"));
    auto l_fnId = [&](const char* l_pszLook, int l_iFloor, const char* l_pszOwn) {
        const nlohmann::json* l_pR = l_oP.f_Pick(l_pszLook, l_iFloor, l_pszOwn);
        return l_pR ? l_pR->value("id", std::string()) : std::string("none");
    };
    CHECK(l_fnId("wood", 30, "") == "village", "by the floor's look, whatever its number");
    CHECK(l_fnId("castle", 99, "") == "ruins", "another look");
    CHECK(l_fnId("sand", 12, "") == "ruins", "a look without a place: by the floor's number");
    CHECK(l_fnId("sand", 50, "") == "none", "nothing fits");
    CHECK(l_fnId("wood", 1, "storm") == "storm", "a boss's own place first");
    CHECK(l_fnId("wood", 1, "typo") == "village", "a place that is not there: the floor's");
    const nlohmann::json& l_jS = *l_oP.f_Pick("", 1, "storm");
    CHECK(l_jS["exposure"] == 0.25 && l_jS["light"]["intensity"] == 9 && l_jS["light"]["ambient"] == 0.3, "its base's fields under its own");
    CHECK(l_jS["props"].size() == 2 && !l_jS.contains("moreProps") && !l_jS.contains("looks") && !l_jS.contains("from"), "the base's things and its own; where the base is used stays the base's");
    // the realistic look (docs/engine/34): a row's "real" fields, and a boss's place made from it; its own fields stay on top
    bool l_bReal = false;
    l_oP.f_SetReal([&] { return l_bReal; });
    l_oP.f_SetRows(nlohmann::json::parse(R"([
        {"id": "village", "looks": ["wood"], "exposure": 0.5, "light": {"intensity": 4}, "real": {"exposure": 0.7, "sky": "real.jpg"}},
        {"id": "bossVillage", "base": "village", "light": {"intensity": 9}}])"));
    const nlohmann::json l_jToday = *l_oP.f_Pick("wood", 1, "");
    CHECK(l_jToday["exposure"] == 0.5 && !l_jToday.contains("sky") && !l_jToday.contains("real"), "off: the row as it was");
    l_bReal = true;
    CHECK((*l_oP.f_Pick("wood", 1, ""))["exposure"] == 0.7 && (*l_oP.f_Pick("wood", 1, ""))["sky"] == "real.jpg", "on: its realistic fields");
    const nlohmann::json& l_jBoss = *l_oP.f_Pick("", 1, "bossVillage");
    CHECK(l_jBoss["sky"] == "real.jpg" && l_jBoss["light"]["intensity"] == 9, "a place made from it has them too, under its own");
    if (g_iFail == 0) std::printf("battle_places_test: ok\n");
    return g_iFail ? 1 : 0;
}
