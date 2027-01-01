// memory_keeper_test.cpp -- memory_keeper.h: when unused things go (docs/engine/33_MEMORY.md). Exits 0 on success.
#include "memory_keeper.h"

#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    using namespace toms;
    const sMemoryUse l_oLow{10, 100}, l_oFull{88, 100}, l_oOver{97, 100}, l_oUnknown{97, 0};
    {   // the timer, once a second
        cMemoryKeeper l_oK;
        sMemoryOrder l_oO = l_oK.f_Update(0.0, l_oLow, l_oLow, "F01", true);
        CHECK(l_oO.m_bCheck && l_oO.m_dIdleS == 300.0 && !l_oO.m_bSceneChanged, "the first scene: five minutes, no change");
        CHECK(!l_oK.f_Update(0.5, l_oLow, l_oLow, "F01", true).m_bCheck, "once a second");
    }
    {   // another scene: when it is loaded and has settled, what was not used since the change
        cMemoryKeeper l_oK;
        l_oK.f_Update(0.0, l_oLow, l_oLow, "F01", true);
        CHECK(!l_oK.f_Update(10.0, l_oLow, l_oLow, "F02", false).m_bSceneChanged, "it is still loading");
        CHECK(!l_oK.f_Update(15.0, l_oLow, l_oLow, "F02", false).m_bSceneChanged, "still loading: the timer's rule");
        sMemoryOrder l_oO = l_oK.f_Update(16.0, l_oLow, l_oLow, "F02", true);
        CHECK(l_oO.m_bSceneChanged && l_oO.m_dIdleS == 6.0, "there: all not used since the change goes, no five minutes");
        l_oO = l_oK.f_Update(17.0, l_oLow, l_oLow, "F02", true);
        CHECK(!l_oO.m_bSceneChanged && l_oO.m_dIdleS == 300.0, "then the timer again");
        l_oK.f_Update(20.0, l_oLow, l_oLow, "F03", true);
        CHECK(!l_oK.f_Update(21.0, l_oLow, l_oLow, "F03", true).m_bSceneChanged, "ready at once: it still settles");
        CHECK(l_oK.f_Update(23.0, l_oLow, l_oLow, "F03", true).m_bSceneChanged, "then the change");
    }
    // l_iSeconds of looks; the share of each by its second. How many releases because it was full, and questions
    struct sCount { int m_iFull = 0, m_iAsked = 0; };
    const auto l_fnRun = [](cMemoryKeeper& l_oK, int l_iFrom, int l_iSeconds, auto l_fnShare) {
        sCount l_oC;
        for (int l_iS = l_iFrom; l_iS < l_iFrom + l_iSeconds; l_iS++) {
            const sMemoryOrder l_oO = l_oK.f_Update(l_iS, {(uint64_t)l_fnShare(l_iS), 100}, {10, 100}, "F01", true);
            l_oC.m_iFull += l_oO.m_bFull;
            l_oC.m_iAsked += l_oO.m_eAsk == eMemoryKind::Video;
        }
        return l_oC;
    };
    {   // nearly full: within seconds, what was not used just now; then later and later; nobody asked under the second line
        cMemoryKeeper l_oK;
        CHECK(!l_oK.f_Update(0.0, l_oFull, l_oLow, "F01", true).m_bFull, "one high reading is not enough");
        l_oK.f_Update(1.0, l_oFull, l_oLow, "F01", true);
        const sMemoryOrder l_oO = l_oK.f_Update(2.0, l_oFull, l_oLow, "F01", true);
        CHECK(l_oO.m_bFull && l_oO.m_dIdleS == 10.0, "full three times in a row: everything unused");
        const sCount l_oC = l_fnRun(l_oK, 3, 597, [](int) { return 88; });
        CHECK(l_oC.m_iFull == 4 && l_oC.m_iAsked == 0, "ten minutes at 88%: after 30, 60, 120, 240 s, no question");
    }
    {   // up and down around a line
        cMemoryKeeper l_oK, l_oK2, l_oK3;
        CHECK(l_fnRun(l_oK, 0, 600, [](int l_iS) { return l_iS % 2 ? 86 : 84; }).m_iFull == 0, "peaks of a second: nothing");
        CHECK(l_fnRun(l_oK2, 0, 600, [](int l_iS) { return l_iS % 20 < 10 ? 86 : 70; }).m_iFull <= 5, "freed and filled again: later and later too");
        const sCount l_oC = l_fnRun(l_oK3, 0, 600, [](int l_iS) { return l_iS % 20 < 10 ? 97 : 70; });
        CHECK(l_oC.m_iFull <= 6 && l_oC.m_iAsked == 1, "over the question's line and back: asked once in ten minutes");
    }
    {   // it did not help: asked once; again only when it was calm and ten minutes went by
        cMemoryKeeper l_oK;
        CHECK(l_fnRun(l_oK, 0, 3600, [](int) { return 97; }).m_iAsked == 1, "an hour at 97%: asked once");
        l_fnRun(l_oK, 3600, 400, [](int) { return 20; });
        const sCount l_oC = l_fnRun(l_oK, 4000, 20, [](int) { return 97; });
        CHECK(l_oC.m_iFull == 1 && l_oC.m_iAsked == 1, "calm for long, then full: as the first time");
    }
    {   // a jump over the question's line does not wait for a long pause to end, once
        cMemoryKeeper l_oK;
        l_fnRun(l_oK, 0, 300, [](int) { return 88; });
        const sCount l_oC = l_fnRun(l_oK, 300, 10, [](int) { return 97; });
        CHECK(l_oC.m_iFull == 1 && l_oC.m_iAsked == 1, "from 88% to 97%: a release, then the question");
    }
    {   // the RAM alike
        cMemoryKeeper l_oK;
        int l_iAsked = 0;
        for (int l_iS = 0; l_iS < 60; l_iS++) l_iAsked += l_oK.f_Update(l_iS, l_oLow, l_oOver, "F01", true).m_eAsk == eMemoryKind::Ram;
        CHECK(l_iAsked == 1, "the RAM: asked once");
    }
    {   // not known (the web): never full
        cMemoryKeeper l_oK;
        CHECK(!l_oK.f_Update(0.0, l_oUnknown, l_oUnknown, "F01", true).m_bFull, "no numbers: only the timer");
    }
    std::printf(g_iFail ? "memory_keeper_test: %d failed\n" : "memory_keeper_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
