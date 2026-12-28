// attribute_guide_test.cpp -- attribute_guide.h: a weapon's own line before its play's before "all", the words of a point,
// and the real data: every attribute says something for every weapon. Exits 0 on success.
#include "attribute_guide.h"

#include "localization.h"
#include "player_stats.h"

#include <json.hpp>

#include <cstdio>
#include <fstream>

static int g_iFail = 0;
#define CHECK(cond, ...) do { if (!(cond)) { std::printf("FAIL: " __VA_ARGS__); std::printf("\n"); g_iFail++; } } while (0)

using namespace toms;

static nlohmann::json f_ReadJson(const std::string& l_strPath) {
    for (const char* l_pszRoot : {"assets/", "../assets/", "../../assets/", "../../../assets/"}) {
        std::ifstream l_oIn(l_pszRoot + l_strPath, std::ios::binary);
        if (l_oIn) return nlohmann::json::parse(l_oIn, nullptr, false);
    }
    return {};
}

int main() {
    cLocale l_oL;   // no file: a key is its own text
    cAttributeGuide l_oGuide;
    l_oGuide.f_Load(nlohmann::json::parse(R"({"hide": ["old"], "uses": {"dex": {"all": {"rank": 1, "text": "any"},
        "track": {"rank": 2, "text": "crit"}, "bow": {"rank": 3, "text": "still {n} ms", "n": "hold"}}}})"));
    CHECK(l_oGuide.f_Use("dex", "bow", "pullRelease").m_iRank == 3, "a weapon's own line");
    CHECK(l_oGuide.f_Use("dex", "wand", "track").m_iRank == 2, "else its play's");
    CHECK(l_oGuide.f_Use("dex", "staff", "sequenceClick").m_iRank == 1, "else everybody's");
    CHECK(l_oGuide.f_Use("luk", "bow", "track").m_iRank == 0, "nothing known");
    l_oGuide.f_SetNumber("hold", 40.0f);
    CHECK(l_oGuide.f_Why(l_oGuide.f_Use("dex", "bow", ""), l_oL) == "still 40 ms", "the setting's number in the words");

    sAttrDef l_oDex;
    l_oDex.m_strId = "dex";
    l_oDex.m_vEffects = {{"old", 0.4f}, {"maxhp", 1.5f}};
    const std::vector<sAttrFact> l_vFacts = {{"dex", "critChance", 1.0f, 8.1f}, {"str", "critChance", 5.0f, 5.0f}};
    CHECK(l_oGuide.f_PerPoint(l_oDex, l_vFacts, l_oL) == "+1.5 stat.effect.maxhp · +1% stat.effect.critChance", "a point: %s", l_oGuide.f_PerPoint(l_oDex, l_vFacts, l_oL).c_str());
    CHECK(l_oGuide.f_Total(l_oDex, 3, l_vFacts, l_oL) == "+4 stat.effect.maxhp · +8.1% stat.effect.critChance", "in total: %s", l_oGuide.f_Total(l_oDex, 3, l_vFacts, l_oL).c_str());

    // which attributes a weapon hits by (the owner, 2026-12-28, Q310)
    cPlayerStats l_oS;
    l_oS.f_Defs() = {{"str", "", "", "", 5, 1, {{"atk", 1.0f}}}, {"dex", "", "", "", 5, 1, {}}, {"agi", "", "", "", 5, 1, {}}, {"int", "", "", "", 5, 1, {{"maxmp", 1.0f}}}};
    l_oS.f_LoadWeaponAtk(f_ReadJson("data/stats.json").value("weaponAtk", nlohmann::json::object()));
    auto l_fnAtk = [&](const std::string& l_strUp, const char* l_pszWeapon) { return l_oS.f_Effect("atk", [&](const std::string& l_strId) { return l_strId == l_strUp ? 25 : 5; }, l_pszWeapon); };
    for (const char* l_pszStaff : {"staff", "wand"}) CHECK(l_fnAtk("int", l_pszStaff) == 20.0f && l_fnAtk("str", l_pszStaff) == 0.0f, "%s: by INT alone", l_pszStaff);
    CHECK(l_fnAtk("str", "twin_daggers") == 10.0f && l_fnAtk("agi", "twin_daggers") == 10.0f, "daggers: half STR, half AGI");
    for (const char* l_pszBow : {"bow", "long_bow"}) CHECK(l_fnAtk("str", l_pszBow) == 10.0f && l_fnAtk("dex", l_pszBow) == 10.0f, "%s: half STR, half DEX", l_pszBow);
    CHECK(l_fnAtk("str", "sword") == 20.0f && l_fnAtk("int", "sword") == 0.0f, "any other: STR");
    const auto l_vStaff = l_oS.f_DamageFrom("staff"), l_vDaggers = l_oS.f_DamageFrom("twin_daggers"), l_vSword = l_oS.f_DamageFrom("sword");
    CHECK(l_vStaff.size() == 1 && l_vStaff[0].first->m_strId == "int", "the staff's description names INT alone");
    CHECK(l_vDaggers.size() == 2 && l_vDaggers[0].first->m_strId == "str" && l_vDaggers[1].first->m_strId == "agi" && l_vDaggers[0].second == l_vDaggers[1].second, "the daggers' names both, in equal parts");
    CHECK(l_vSword.size() == 1 && l_vSword[0].first->m_strId == "str", "the sword's names STR");
    CHECK(l_oS.f_Effect("maxmp", [](const std::string&) { return 9; }, "staff") == 4.0f, "the other effects stay");

    // the game's data: each attribute for each weapon, its words written
    const nlohmann::json l_jStats = f_ReadJson("data/stats.json"), l_jPlay = f_ReadJson("data/weapon_play.json"), l_jText = f_ReadJson("data/text.json");
    CHECK(l_jStats.is_object() && l_jPlay.is_object() && l_jText.is_object(), "the data files are found");
    if (g_iFail == 0) {
        l_oGuide.f_Load(l_jStats.value("guide", nlohmann::json::object()));
        for (const auto& l_jA : l_jStats["attributes"])
            for (const auto& [l_strWeapon, l_jW] : l_jPlay.items()) {
                if (!l_jW.is_object() || l_strWeapon == "default" || l_strWeapon[0] == '_') continue;
                const sAttrUse l_oUse = l_oGuide.f_Use(l_jA.value("id", ""), l_strWeapon, l_jW.value("play", "track"));
                CHECK(l_oUse.m_iRank > 0 && l_jText["strings"].contains(l_oUse.m_strTextKey), "%s says what it does for %s", l_jA.value("id", "").c_str(), l_strWeapon.c_str());
            }
    }
    if (g_iFail == 0) std::printf("attribute_guide_test: ok\n");
    return g_iFail == 0 ? 0 : 1;
}
