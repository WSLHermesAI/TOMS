// magic_book_test.cpp -- magic_book.h: the magic's rules (docs/gameplay/33): spells by level, MP, the damage against a
// target's resistance and INT, poison, a monster's spells among its moves. Plain numbers, no game. Exits 0 on success.
#include "magic_book.h"

#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    toms::cMagicBook l_oBook;
    l_oBook.f_Load(nlohmann::json::parse(R"({
        "hero": { "startMaxMp": 10, "perLevel": 3, "walkRegen": { "steps": 8, "mp": 2, "weapons": ["staff", "wand"] }, "levelUpRefill": true },
        "intGuard": { "from": 10, "per": 0.01, "max": 0.5 },
        "poison": { "tickMs": 1000, "bossMul": 0.5, "heroMul": 0.5 },
        "elements": [ { "id": "thunder", "name": "magic.el.thunder", "sign": "bolt" }, { "id": "poison", "name": "magic.el.poison", "sign": "snake" } ],
        "spells": {
            "thunder_2": { "element": "thunder", "level": 2, "learnLv": 8, "mp": 8, "power": [30, 30], "foePower": [20, 24], "foeMove": "magic_thunder_2" },
            "thunder_1": { "element": "thunder", "level": 1, "learnLv": 2, "mp": 4, "power": [10, 20], "foePower": [8, 12], "show": "spell_thunder_1",
                           "fx": { "cast": "c", "projectile": "p", "impact": "i", "sky": true } },
            "poison_1": { "element": "poison", "level": 1, "learnLv": 3, "mp": 3, "power": [8, 8], "all": true, "poison": { "pct": 5, "ticks": 4 } }
        },
        "shows": { "spell_thunder_1": { "name": "magic.thunder_1" } },
        "foeMoves": { "magic_thunder_2": { "kind": "spell" } }
    })"));
    // ---- the data ----
    CHECK(l_oBook.f_Rules().m_iWalkSteps == 8 && l_oBook.f_Rules().m_iWalkMp == 2 && l_oBook.f_Rules().m_fIntMax == 0.5f, "the rules read");
    CHECK(l_oBook.f_Rules().m_vWalkWeapons == std::vector<std::string>({"staff", "wand"}), "walking gives MP only with these weapons (Q181a)");
    CHECK(l_oBook.f_Elements().size() == 2 && l_oBook.f_Element("poison") && l_oBook.f_Element("poison")->m_strSign == "snake", "the elements read");
    {
        const auto l_vT = l_oBook.f_SpellsOf("thunder");
        CHECK(l_vT.size() == 2 && l_vT[0]->m_iLevel == 1 && l_vT[1]->m_iLevel == 2, "an element's spells by level");
        const toms::sSpellDef* l_pT1 = l_oBook.f_Find("thunder_1");
        CHECK(l_pT1 && l_pT1->m_oFx.m_bSky && l_pT1->m_oFx.m_strProjectile == "p" && l_pT1->m_strShow == "spell_thunder_1", "a spell's show and effects");
        CHECK(l_oBook.f_ForFoeMove("magic_thunder_2") == l_oBook.f_Find("thunder_2") && !l_oBook.f_ForFoeMove("strike"), "a monster move's spell");
        CHECK(l_oBook.f_Shows().contains("spell_thunder_1") && l_oBook.f_FoeMoves().contains("magic_thunder_2"), "the shows and monster moves handed on");
    }
    // ---- learning by level ----
    {
        const toms::sSpellDef& l_oT1 = *l_oBook.f_Find("thunder_1");
        CHECK(!l_oBook.f_Learned(l_oT1, 1) && l_oBook.f_Learned(l_oT1, 2), "learned at its level");
        CHECK(!l_oBook.f_AnyLearned(1) && l_oBook.f_AnyLearned(2), "nothing at Lv 1, a spell at Lv 2");
        CHECK(l_oBook.f_NewAt(3).size() == 1 && l_oBook.f_NewAt(3)[0]->m_strId == "poison_1" && l_oBook.f_NewAt(4).empty(), "the spells new at a level");
    }
    // ---- MP ----
    CHECK(l_oBook.f_MaxMp(1, 0.0f) == 10 && l_oBook.f_MaxMp(5, 0.0f) == 22 && l_oBook.f_MaxMp(5, 4.5f) == 26, "top MP: start + per level + INT");
    // ---- the hero's damage ----
    {
        const toms::sSpellDef& l_oT1 = *l_oBook.f_Find("thunder_1");
        CHECK(l_oBook.f_HeroRaw(l_oT1, 0.0f, 0.0f) == 10 && l_oBook.f_HeroRaw(l_oT1, 0.9999f, 0.0f) == 20, "its power range, low to high");
        CHECK(l_oBook.f_HeroRaw(*l_oBook.f_Find("thunder_2"), 0.5f, 20.0f) == 36, "INT's magic power: +20 %");
        toms::sMagicResist l_oNone;
        CHECK(l_oBook.f_VsTarget(30, l_oNone, "thunder") == 30, "no resistance: all of it");
        const toms::sMagicResist l_oR = toms::f_MagicResistFromJson(nlohmann::json::parse(R"({"resist": {"thunder": 1.5, "poison": 0, "dark": 0.5}, "int": 30})"));
        CHECK(l_oR.m_iInt == 30 && l_oR.m_mapMul.at("thunder") == 1.5f, "a monster's magic read");
        CHECK(l_oBook.f_VsTarget(30, l_oR, "poison") == 0, "immune: nothing");
        // INT 30: 20 above 10, 1 % each: 20 % off
        CHECK(l_oBook.f_VsTarget(100, l_oR, "thunder") == 120, "a weakness 1.5, less its INT's 20 %");
        CHECK(l_oBook.f_VsTarget(100, l_oR, "dark") == 40, "half, less 20 %");
        CHECK(l_oBook.f_VsTarget(100, l_oR, "light") == 80, "no word for light: only its INT");
        toms::sMagicResist l_oBrute; l_oBrute.m_iInt = 0;
        CHECK(l_oBook.f_VsTarget(100, l_oBrute, "light") == 150, "INT 0: it fears magic, 5 % more a point below 10");
        CHECK(toms::f_MagicResistFromJson(nlohmann::json::parse(R"({"resist": {}})")).m_iInt == toms::g_iPlainInt, "no INT given: a plain one");
        toms::sMagicResist l_oSage; l_oSage.m_iInt = 200;
        CHECK(l_oBook.f_VsTarget(100, l_oSage, "light") == 50, "INT takes off at most intGuard.max");
        CHECK(l_oBook.f_VsTarget(1, l_oR, "dark") == 1, "a hit that gets through does at least 1");
    }
    // ---- a monster's spell, poison ----
    {
        const toms::sSpellDef& l_oT2 = *l_oBook.f_Find("thunder_2");
        CHECK(l_oBook.f_FoeRaw(l_oT2, 0.0f) == 20 && l_oBook.f_FoeRaw(l_oT2, 0.99f) == 24, "a monster's spell: its own range");
        const toms::sSpellDef& l_oP = *l_oBook.f_Find("poison_1");
        CHECK(l_oP.m_bAll && l_oP.m_iPoisonTicks == 4, "poison read");
        CHECK(l_oBook.f_PoisonTick(l_oP, 200, 1.0f) == 10 && l_oBook.f_PoisonTick(l_oP, 200, 0.5f) == 5 && l_oBook.f_PoisonTick(l_oP, 4, 1.0f) == 1, "a tick: 5 % of the top HP, at least 1");
    }
    // ---- a monster's spells among its moves ----
    {
        std::vector<toms::sMoveChoice> l_vM = toms::f_MoveChoicesFromJson(nlohmann::json::parse(R"([{"id": "strike", "weight": 2}, "heavy"])"));
        toms::f_AddSpellChoices(l_vM, nlohmann::json::parse(R"({"spells": [{"id": "magic_dark_1", "chance": 25}]})"));
        int l_iTotal = 0;
        for (const auto& l_oC : l_vM) l_iTotal += l_oC.m_iWeight;
        CHECK(l_vM.size() == 3 && l_vM[2].m_strId == "magic_dark_1", "the spell added after its moves");
        CHECK(l_vM[2].m_iWeight * 4 == l_iTotal && l_vM[0].m_iWeight == 2 * l_vM[1].m_iWeight, "the spell 25 % of all; its moves keep their 2 : 1");
        std::vector<toms::sMoveChoice> l_vNone;
        toms::f_AddSpellChoices(l_vNone, nlohmann::json::parse(R"({"spells": [{"id": "magic_thunder_1", "chance": 30}]})"));
        CHECK(l_vNone.size() == 2 && l_vNone[0].m_strId == "strike" && l_vNone[1].m_iWeight * 10 == (l_vNone[0].m_iWeight + l_vNone[1].m_iWeight) * 3,
              "no moves: a plain strike 70 %, the spell 30 %");
        std::vector<toms::sMoveChoice> l_vSame = l_vNone;
        toms::f_AddSpellChoices(l_vSame, nlohmann::json::object());
        CHECK(l_vSame.size() == 2, "no spells: nothing changes");
    }
    if (g_iFail == 0) std::printf("magic_book_test: all passed\n");
    return g_iFail == 0 ? 0 : 1;
}
