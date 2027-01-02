// cloud_platform_test.cpp -- the computer's own part of the cloud saves (docs/gameplay/59) for real, without leaving this computer: the
// page a browser comes back to and the network's request meet on 127.0.0.1; the key sealed for this user and opened again. No browser
// is opened. Exits 0 on success (where the platform has no cloud saves there is nothing to try).
#include "cloud_platform.h"

#include <chrono>
#include <cstdio>
#include <string>
#include <thread>

using namespace toms;

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

int main() {
    const std::unique_ptr<cCloudPlatform> l_upPage = f_MakeCloudPlatform(), l_upNet = f_MakeCloudPlatform();
    if (!l_upPage) { std::printf("cloud_platform_test: no cloud saves on this platform\n"); return 0; }

    const int l_iPort = l_upPage->f_Listen();
    CHECK(l_iPort > 0, "a free port on this computer");
    std::string l_strPage;
    const std::string l_strHtml = "<p>\xE5\xAE\x8C\xE6\x88\x90</p>";
    std::thread l_oWait([&] { l_strPage = l_upPage->f_WaitPage("state=abc", l_strHtml, 10000); });
    const std::string l_strAt = "http://127.0.0.1:" + std::to_string(l_iPort);
    CHECK(l_upNet->f_Ask({"GET", l_strAt + "/favicon.ico", "", {}}).m_iStatus == 404, "a browser's other questions are turned away");
    CHECK(l_upNet->f_Ask({"GET", l_strAt + "/?state=other&code=x", "", {}}).m_iStatus == 404, "a page with another state too");
    const sCloudAnswer l_oA = l_upNet->f_Ask({"GET", l_strAt + "/?state=abc&code=4%2Fxyz", "", {{"Authorization", "Bearer t"}}});
    l_oWait.join();
    CHECK(l_oA.m_iStatus == 200 && l_oA.m_strBody == l_strHtml, "the right one sees the closing words");
    CHECK(l_strPage == "/?state=abc&code=4%2Fxyz", "and the sign-in has its answer, as it was sent");
    CHECK(l_upNet->f_Ask({"GET", l_strAt + "/", "", {}}).m_iStatus == 0, "closed again after it: no answer");

    l_upPage->f_Listen();
    std::thread l_oStop([&] { std::this_thread::sleep_for(std::chrono::milliseconds(100)); l_upPage->f_Cancel(); });
    const auto l_oStart = std::chrono::steady_clock::now();
    CHECK(l_upPage->f_WaitPage("state=abc", l_strHtml, 10000).empty() && std::chrono::steady_clock::now() - l_oStart < std::chrono::seconds(3), "the player stops the sign-in: it does not wait on");
    l_oStop.join();

    const std::string l_strKey = "1//the key", l_strSealed = l_upNet->f_Seal(l_strKey);
    CHECK(!l_strSealed.empty() && l_strSealed.find("the key") == std::string::npos && l_upNet->f_Unseal(l_strSealed) == l_strKey, "sealed, and opened by the same user");
    CHECK(l_upNet->f_Unseal("not a sealed key").empty(), "anything else opens nothing");
    CHECK(l_upNet->f_Random(32).size() == 32 && l_upNet->f_Random(32) != l_upNet->f_Random(32), "random bytes");
    std::printf(g_iFail ? "cloud_platform_test: %d failed\n" : "cloud_platform_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
