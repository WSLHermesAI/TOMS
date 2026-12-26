// item_said_test.cpp -- item_said.h: the words of a used item. No game. Exits 0 on success.
#include "item_book.h"
#include "item_said.h"
#include "localization.h"

#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    const toms::cLocale l_oLocale;   // (no texts: a key reads as itself)
    toms::sHeroNumbers l_oWas, l_oNow;
    l_oWas.m_iHp = 96; l_oWas.m_iMaxHp = 144; l_oWas.m_iMp = 5; l_oWas.m_iMaxMp = 30; l_oWas.m_iAtk = 43;
    l_oNow = l_oWas;
    toms::sStatChange l_oHp;
    l_oHp.m_bHasHp = true; l_oHp.m_iHp = 40;
    l_oNow.m_iHp = 136;
    std::string l_strSaid = toms::f_ItemSaid("Potion", l_oHp, l_oWas, l_oNow, l_oLocale);
    CHECK(l_strSaid == "Potion  HP 136/144 (+40)", l_strSaid);
    l_strSaid = toms::f_ItemSaid("Potion", l_oHp, l_oNow, l_oNow, l_oLocale);
    CHECK(l_strSaid == "Potion  HP 136/144", "nothing changed: the number alone: " + l_strSaid);
    toms::sStatChange l_oTwo;
    l_oTwo.m_bHasMp = true; l_oTwo.m_iAtk = 6;
    l_oNow = l_oWas; l_oNow.m_iMp = 30; l_oNow.m_iAtk = 49;
    l_strSaid = toms::f_ItemSaid("Gem", l_oTwo, l_oWas, l_oNow, l_oLocale);
    CHECK(l_strSaid.find("MP 30/30 (+25)") != std::string::npos && l_strSaid.find("49 (+6)") != std::string::npos, "two numbers: " + l_strSaid);
    toms::sStatChange l_oWarp;
    l_oWarp.m_bWarp = true;
    CHECK(toms::f_ItemSaid("Scroll", l_oWarp, l_oWas, l_oWas, l_oLocale).empty(), "a scroll: no numbers, no words");
    std::printf(g_iFail ? "item_said_test: %d failed\n" : "item_said_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
