// glyph_atlas_test.cpp -- the web's text textures (glyph_atlas.h; docs/gameplay/01_RMLUI.md "Fonts"): a character takes
// room once, no two overlap, nothing moves when pages are added, and the pages are only given up between two frames.
#include "glyph_atlas.h"

#include <cstdio>
#include <string>
#include <vector>

using namespace toms;

namespace {
int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s  (line %d)\n", msg, __LINE__); ++g_iFail; } } while (0)

sGlyphSpot f_Size(int l_iW, int l_iH) { sGlyphSpot l_oS; l_oS.m_iW = l_iW; l_oS.m_iH = l_iH; return l_oS; }

bool f_Apart(const sGlyphSpot& l_oA, const sGlyphSpot& l_oB) {   // not touching either
    return l_oA.m_iPage != l_oB.m_iPage || l_oA.m_iX + l_oA.m_iW < l_oB.m_iX || l_oB.m_iX + l_oB.m_iW < l_oA.m_iX ||
           l_oA.m_iY + l_oA.m_iH < l_oB.m_iY || l_oB.m_iY + l_oB.m_iH < l_oA.m_iY;
}
}  // namespace

int main() {
    {   // the same character is not added again
        cGlyphAtlas l_oA(256, 1 << 20);
        CHECK(!l_oA.f_Find("32px|A"), "nothing yet");
        l_oA.f_Add("32px|A", f_Size(20, 30));
        const sGlyphSpot* l_pS = l_oA.f_Find("32px|A");
        CHECK(l_pS && l_pS->m_iPage == 0 && l_pS->m_iW == 20, "found where it was put");
        CHECK(!l_oA.f_Find("18px|A"), "another size is another character");
        l_oA.f_Add("32px| ", f_Size(0, 0));
        CHECK(l_oA.f_Find("32px| ") && l_oA.f_Find("32px| ")->m_iPage == -1 && l_oA.f_Count() == 2, "a space takes no room");
    }
    {   // many sizes over several pages: inside their page, apart, and the first ones where they were
        cGlyphAtlas l_oA(256, 1 << 20);
        std::vector<sGlyphSpot> l_vGot;
        for (int l_iI = 0; l_iI < 400; l_iI++) l_vGot.push_back(l_oA.f_Add(std::to_string(l_iI), f_Size(8 + l_iI * 7 % 33, 10 + l_iI * 5 % 41)));
        CHECK(l_oA.f_Pages().size() > 1, "more than one page");
        bool l_bIn = true, l_bApart = true, l_bSame = true;
        for (size_t l_nI = 0; l_nI < l_vGot.size(); l_nI++) {
            const sGlyphSpot& l_oS = l_vGot[l_nI];
            const cGlyphAtlas::sPage& l_oP = l_oA.f_Pages()[(size_t)l_oS.m_iPage];
            l_bIn = l_bIn && l_oS.m_iX >= 0 && l_oS.m_iY >= 0 && l_oS.m_iX + l_oS.m_iW <= l_oP.m_iW && l_oS.m_iY + l_oS.m_iH <= l_oP.m_iH;
            for (size_t l_nK = 0; l_nK < l_nI; l_nK++) l_bApart = l_bApart && f_Apart(l_oS, l_vGot[l_nK]);
            const sGlyphSpot* l_pNow = l_oA.f_Find(std::to_string(l_nI));
            l_bSame = l_bSame && l_pNow && l_pNow->m_iPage == l_oS.m_iPage && l_pNow->m_iX == l_oS.m_iX && l_pNow->m_iY == l_oS.m_iY;
        }
        CHECK(l_bIn, "inside their pages");
        CHECK(l_bApart, "none over another, a gap between them");
        CHECK(l_bSame, "none moved");
    }
    {   // bigger than a page: a page of its own, and the others go on
        cGlyphAtlas l_oA(128, 1 << 20);
        const sGlyphSpot l_oBig = l_oA.f_Add("line", f_Size(900, 40));
        CHECK(l_oBig.m_iPage == 0 && l_oA.f_Pages()[0].m_iW > 900 && l_oA.f_Pages()[0].m_iH == 41, "a wide low page");
        const sGlyphSpot l_oTall = l_oA.f_Add("tall", f_Size(50, 300));
        CHECK(l_oA.f_Pages()[(size_t)l_oTall.m_iPage].m_iH > 300, "a tall one fits its page");
    }
    {   // given up only when asked, between frames (the "Script error" of 2026-12-21)
        cGlyphAtlas l_oA(100, 25000);   // 2.5 pages
        CHECK(!l_oA.f_ShouldClear(), "empty: kept");
        for (int l_iI = 0; l_iI < 4; l_iI++) l_oA.f_Add(std::to_string(l_iI), f_Size(90, 90));
        CHECK(l_oA.f_Pages().size() == 4 && l_oA.f_Find("0"), "over the limit in the middle of a frame: all still there");
        CHECK(l_oA.f_ShouldClear(), "between two frames: time to clear");
        l_oA.f_Clear();
        CHECK(l_oA.f_Count() == 0 && l_oA.f_Bytes() == 0, "cleared");
        for (int l_iI = 0; l_iI < 4; l_iI++) l_oA.f_Add(std::to_string(l_iI), f_Size(90, 90));   // the screen needs them all
        CHECK(!l_oA.f_ShouldClear() && !l_oA.f_ShouldClear(), "a screen over the limit by itself is not cleared every frame");
        for (int l_iI = 4; l_iI < 9; l_iI++) l_oA.f_Add(std::to_string(l_iI), f_Size(90, 90));
        CHECK(l_oA.f_ShouldClear(), "twice what it needs: cleared again");
    }
    CHECK(!cGlyphAtlas::f_NeedsWholeRun("HP 500 \xE9\xAD\x94\xE6\xB3\x95\xE5\xA1\x94 \xED\x95\x9C\xEA\xB8\x80 \xE3\x81\x82 ni\xC3\xB1o"), "Latin, Chinese, Korean, Japanese, Spanish: by character");
    CHECK(cGlyphAtlas::f_NeedsWholeRun("abc \xD9\x85\xD8\xB1"), "Arabic: whole");
    CHECK(cGlyphAtlas::f_NeedsWholeRun("\xE0\xB9\x84\xE0\xB8\x97\xE0\xB8\xA2"), "Thai: whole");
    CHECK(!cGlyphAtlas::f_NeedsWholeRun("\xF0\x9F\x98\x80"), "an emoji: a character");

    if (g_iFail) { std::printf("glyph_atlas_test: %d failure(s)\n", g_iFail); return 1; }
    std::printf("glyph_atlas_test: all passed\n");
    return 0;
}
