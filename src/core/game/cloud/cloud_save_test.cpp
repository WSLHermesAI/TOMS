// cloud_save_test.cpp -- the cloud saves (docs/gameplay/59) against a Google made up in memory: the sign-in and what it checks, 5
// minutes after the first change, a save by hand at once, a second device, two saves that went on apart, no network, a key that
// ended. Works in a folder of its own; exits 0 on success.
#include "cloud_platform.h"
#include "cloud_save.h"
#include "field_keys.h"
#include "names/cloud_names.h"
#include "save_names.h"
#include "sha256.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <map>
#include <mutex>
#include <string>
#include <thread>

using namespace toms;

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

namespace {

struct sDriveFile { std::string m_strName, m_strPrint, m_strVersion, m_strText; int m_iWhen = 0; };

struct sGoogle {   // one account, whatever device asks
    std::map<std::string, sDriveFile> m_mapFiles;
    int m_iNext = 1, m_iWhen = 1, m_iPuts = 0, m_iLists = 0;
    bool m_bNet = true, m_bKeyGood = true, m_bAgrees = true, m_bFull = false, m_bForged = false;
    std::string m_strToken = "t1", m_strChallenge, m_strAuthUrl;
};

class cFakePlatform final : public cCloudPlatform {
public:
    explicit cFakePlatform(sGoogle& l_oG) : m_oG(l_oG) {}
    sCloudAnswer f_Ask(const sCloudAsk& l_oA) override {
        if (!m_oG.m_bNet) return {};
        if (l_oA.m_strUrl == "token") return f_Token("/?" + l_oA.m_strBody);
        if (l_oA.m_strUrl == "revoke") { m_oG.m_bKeyGood = false; return {200, ""}; }
        bool l_bMay = false;
        for (const auto& [l_strName, l_strValue] : l_oA.m_vHeaders) l_bMay = l_bMay || (l_strName == "Authorization" && l_strValue == "Bearer " + m_oG.m_strToken);
        if (!l_bMay) return {401, "{}"};
        if (l_oA.m_strMethod == "GET" && l_oA.m_strUrl.find("/drive/v3/files?") != std::string::npos) return f_List();
        if (l_oA.m_strMethod == "GET") {
            const size_t l_nAt = l_oA.m_strUrl.rfind('/') + 1;
            return {200, m_oG.m_mapFiles[l_oA.m_strUrl.substr(l_nAt, l_oA.m_strUrl.find('?') - l_nAt)].m_strText};
        }
        return f_Put(l_oA);
    }
    bool f_OpenPage(const std::string& l_strUrl) override {
        m_oG.m_strAuthUrl = l_strUrl;
        m_oG.m_strChallenge = f_UrlValue(l_strUrl, "code_challenge");
        m_strState = f_UrlValue(l_strUrl, "state");
        return true;
    }
    int f_Listen() override { return 4711; }
    std::string f_WaitPage(const std::string& l_strHas, const std::string&, int) override {
        if (m_oG.m_bForged) return "/?code=evil&not_" + l_strHas;   // another program's page, which does not know the state
        return m_oG.m_bAgrees ? "/?state=" + m_strState + "&code=4%2Fabc" : "/?state=" + m_strState + "&error=access_denied";
    }
    std::string f_Random(size_t l_nBytes) override { std::string l_strOut; for (size_t l_nI = 0; l_nI < l_nBytes; l_nI++) l_strOut += (char)(l_nI * 7 + m_iSeed); m_iSeed++; return l_strOut; }
    std::string f_Seal(const std::string& l_strB) override { return "sealed:" + l_strB; }
    std::string f_Unseal(const std::string& l_strB) override { return l_strB.rfind("sealed:", 0) == 0 ? l_strB.substr(7) : std::string(); }
    void f_Cancel() override {}
    void f_Resume() override {}

private:
    sCloudAnswer f_Token(const std::string& l_strForm) {
        if (f_UrlValue(l_strForm, "grant_type") == "authorization_code") {
            const bool l_bRight = f_Base64Url(f_Sha256(f_UrlValue(l_strForm, "code_verifier"))) == m_oG.m_strChallenge && f_UrlValue(l_strForm, "code") == "4/abc" &&
                                  f_UrlValue(l_strForm, "redirect_uri") == "http://127.0.0.1:4711" && f_UrlValue(l_strForm, "client_id") == "game-id";
            if (!l_bRight) return {400, R"({"error":"invalid_grant"})"};
            m_oG.m_bKeyGood = true;
            return {200, R"({"access_token":")" + m_oG.m_strToken + R"(","refresh_token":"r/1","expires_in":3599})"};
        }
        if (!m_oG.m_bKeyGood || f_UrlValue(l_strForm, "refresh_token") != "r/1") return {400, R"({"error":"invalid_grant"})"};
        return {200, R"({"access_token":")" + m_oG.m_strToken + R"(","expires_in":3599})"};
    }
    sCloudAnswer f_List() {
        m_oG.m_iLists++;
        nlohmann::json l_jOut = {{"files", nlohmann::json::array()}};
        for (const auto& [l_strId, l_oF] : m_oG.m_mapFiles)
            l_jOut["files"].push_back({{"id", l_strId}, {"name", l_oF.m_strName}, {"appProperties", {{"print", l_oF.m_strPrint}, {"saveVersion", l_oF.m_strVersion}}}});
        return {200, l_jOut.dump()};
    }
    sCloudAnswer f_Put(const sCloudAsk& l_oA) {
        if (m_oG.m_bFull) return {403, R"({"error":{"errors":[{"reason":"storageQuotaExceeded"}]}})"};
        m_oG.m_iPuts++;
        std::vector<std::string> l_vParts;   // multipart/related: what was agreed on, then what the file holds
        for (size_t l_nAt = l_oA.m_strBody.find("\r\n\r\n"); l_nAt != std::string::npos; l_nAt = l_oA.m_strBody.find("\r\n\r\n", l_nAt + 4))
            l_vParts.push_back(l_oA.m_strBody.substr(l_nAt + 4, l_oA.m_strBody.find("\r\n--", l_nAt + 4) - l_nAt - 4));
        if (l_vParts.size() != 2) return {400, "{}"};
        const nlohmann::json l_jMeta = nlohmann::json::parse(l_vParts[0]);
        const size_t l_nId = l_oA.m_strUrl.find("/files/");
        const bool l_bNew = l_nId == std::string::npos;
        if (l_bNew != (l_oA.m_strMethod == "POST")) return {400, "{}"};
        const std::string l_strId = l_bNew ? "f" + std::to_string(m_oG.m_iNext++) : l_oA.m_strUrl.substr(l_nId + 7, l_oA.m_strUrl.find('?') - l_nId - 7);
        if (l_bNew && l_jMeta["parents"][0] != "appDataFolder") return {400, "{}"};
        sDriveFile& l_oF = m_oG.m_mapFiles[l_strId];
        if (l_bNew) l_oF.m_strName = l_jMeta["name"].get<std::string>();
        l_oF.m_strPrint = l_jMeta["appProperties"]["print"].get<std::string>();
        l_oF.m_strVersion = l_jMeta["appProperties"]["saveVersion"].get<std::string>();
        l_oF.m_strText = l_vParts[1];
        return {200, R"({"id":"x"})"};
    }
    sGoogle& m_oG;
    std::string m_strState;
    int m_iSeed = 1;
};

sStoredSave f_Save(int l_iGold, int l_iPlaySec) {
    sStoredSave l_oS;
    l_oS.m_bFound = true;
    l_oS.m_jIndex = {{field::g_pszSaveVersion, g_iSlotSaveVersion}, {field::g_pszPlayTimeSec, l_iPlaySec}, {field::g_pszSavedAt, "2027-01-02 09:03:00"}, {field::g_pszStageName, "\xE7\xAC\xAC 1 \xE5\xB1\xA4"}};
    l_oS.m_mapParts[save_file::g_pszHero] = {{"gold", l_iGold}};
    l_oS.m_mapParts["SlotMeta"] = {{"cards", nlohmann::json::array({1, 2})}};
    return l_oS;
}
int f_Gold(const sStoredSave& l_oS) { return l_oS.m_bFound ? l_oS.m_mapParts.at(save_file::g_pszHero).at("gold").get<int>() : -1; }

struct sDevice {   // one computer: its slots, its cloud saves
    std::map<int, sStoredSave> m_mapSlots, m_mapKept;
    int m_iInUse = 0, m_iTaken = 0;
    std::string m_strDir;
    int64_t m_i64Now = 1000;
    std::unique_ptr<cCloudSave> m_upCloud;

    void f_Begin(sGoogle& l_oG, const std::string& l_strDir, const char* l_pszClient = "game-id") {
        m_strDir = l_strDir;
        m_upCloud = std::make_unique<cCloudSave>();
        sCloudHooks l_oH;
        l_oH.m_fnRead = [this](int l_iS) { return m_mapSlots.count(l_iS) ? m_mapSlots[l_iS] : sStoredSave{}; };
        l_oH.m_fnWrite = [this](int l_iS, const sStoredSave& l_oS) { m_mapSlots[l_iS] = l_oS; return true; };
        l_oH.m_fnKeep = [this](int l_iS, const sStoredSave& l_oS) { m_mapKept[l_iS] = l_oS; };
        l_oH.m_fnInUse = [this](int l_iS) { return m_iInUse == l_iS; };
        l_oH.m_fnTaken = [this](int) { m_iTaken++; };
        const nlohmann::json l_jRules = {{field::g_pszSyncMinutes, 5}, {field::g_pszCloudClientId, l_pszClient}, {field::g_pszCloudTokenUrl, "token"}, {field::g_pszCloudRevokeUrl, "revoke"},
                                         {field::g_pszCloudAuthUrl, "auth"}, {field::g_pszCloudDriveUrl, "drive"}};
        m_upCloud->f_Start(l_jRules, "ok", 3, m_strDir, std::make_unique<cFakePlatform>(l_oG), std::move(l_oH));
    }
    void f_Settle() {   // the network's thread has its say
        for (int l_iI = 0; l_iI < 2000; l_iI++) {
            m_upCloud->f_Update(m_i64Now);
            if (m_upCloud->f_State() != eCloudState::Syncing && m_upCloud->f_State() != eCloudState::SigningIn) return;
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        CHECK(false, "the cloud never came to rest");
    }
    void f_After(double l_dMinutes) { m_i64Now += (int64_t)(l_dMinutes * 60000); f_Settle(); }
    void f_Change(const sStoredSave& l_oS, bool l_bByHand = false) { m_mapSlots[1] = l_oS; m_upCloud->f_SlotSaved(m_i64Now, l_bByHand); f_Settle(); }
    void f_In() { m_upCloud->f_SignIn(); f_Settle(); f_Settle(); }
};
int f_CloudGold(sGoogle& l_oG) { sStoredSave l_oS; return l_oG.m_mapFiles.empty() || !f_UnpackSave(l_oG.m_mapFiles.begin()->second.m_strText, l_oS) ? -1 : f_Gold(l_oS); }

void f_TestPure() {
    cCloudClock l_oC;
    l_oC.f_Set(5);
    l_oC.f_Changed(3 * 60000);   // 9:03
    l_oC.f_Changed(4 * 60000);   // 9:04, and it waits no longer for that
    CHECK(!l_oC.f_Take(8 * 60000 - 1) && l_oC.f_Take(8 * 60000), "changed at 9:03 and 9:04: sent at 9:08");
    CHECK(!l_oC.f_Take(99 * 60000), "once");
    l_oC.f_Changed(9 * 60000);
    l_oC.f_AtOnce(10 * 60000);
    CHECK(l_oC.f_Take(10 * 60000) && !l_oC.f_Take(14 * 60000), "by hand: at once, and the wait before it is over too");

    CHECK(f_CloudStep("a", "a", "") == eCloudStep::Nothing && f_CloudStep("b", "a", "a") == eCloudStep::Upload && f_CloudStep("a", "b", "a") == eCloudStep::Download &&
          f_CloudStep("b", "c", "a") == eCloudStep::Ask && f_CloudStep("b", "c", "") == eCloudStep::Ask && f_CloudStep("a", "", "") == eCloudStep::Upload &&
          f_CloudStep("", "a", "") == eCloudStep::Download && f_CloudStep("", "a", "a") == eCloudStep::Nothing && f_CloudStep("", "", "") == eCloudStep::Nothing, "who goes where");
    const sStoredSave l_oS = f_Save(5, 60);
    sStoredSave l_oBack;
    CHECK(f_UnpackSave(f_PackSave(l_oS), l_oBack) && f_PrintOf(l_oBack) == f_PrintOf(l_oS) && l_oBack.m_jIndex[field::g_pszSavedAt] == l_oS.m_jIndex[field::g_pszSavedAt], "packed and back: the same");
    CHECK(f_PrintOf(f_Save(6, 60)) != f_PrintOf(l_oS) && f_PrintOf(f_Save(5, 61)) != f_PrintOf(l_oS), "another save, another print");
    sStoredSave l_oBad = l_oS;
    l_oBad.m_mapParts["Slot/../../x"] = 1;
    CHECK(!f_UnpackSave(f_PackSave(l_oBad), l_oBack) && !f_UnpackSave("{", l_oBack) && !f_UnpackSave("[]", l_oBack), "a file name that leaves the folder, half a file: refused");
}

void f_TestSignIn(const std::string& l_strDir) {
    sGoogle l_oG;
    sDevice l_oA;
    l_oA.f_Begin(l_oG, l_strDir + "/none", "");
    CHECK(l_oA.m_upCloud->f_State() == eCloudState::Off, "no ID from Google yet: no cloud saves");
    l_oA.f_Begin(l_oG, l_strDir + "/in");
    CHECK(l_oA.m_upCloud->f_State() == eCloudState::SignedOut, "with one: signed out at first");
    l_oG.m_bAgrees = false;
    l_oA.f_In();
    CHECK(l_oA.m_upCloud->f_State() == eCloudState::SignedOut, "not agreed: signed out");
    l_oG.m_bAgrees = true;
    l_oG.m_bForged = true;
    l_oA.f_In();
    CHECK(l_oA.m_upCloud->f_State() == eCloudState::SignedOut, "an answer without this sign-in's state does not count");
    l_oG.m_bForged = false;
    l_oA.f_In();
    CHECK(l_oA.m_upCloud->f_State() == eCloudState::Ready && l_oG.m_iPuts == 0, "signed in; nothing to send");
    CHECK(f_UrlValue(l_oG.m_strAuthUrl, "scope") == google::g_pszScope && f_UrlValue(l_oG.m_strAuthUrl, "code_challenge_method") == "S256", "only the game's own folder is asked for");
    FILE* l_pF = std::fopen((l_strDir + "/in/cloud.json").c_str(), "rb");
    char l_pszText[2048] = {};
    if (l_pF) { (void)!std::fread(l_pszText, 1, sizeof l_pszText - 1, l_pF); std::fclose(l_pF); }
    CHECK(l_pF && std::string(l_pszText).find("r/1") == std::string::npos, "the key to the account is not on the disk as it is");
}

void f_TestSync(const std::string& l_strDir) {
    sGoogle l_oG;
    sDevice l_oA;
    l_oA.f_Begin(l_oG, l_strDir + "/a");
    l_oA.m_mapSlots[1] = f_Save(10, 100);
    l_oA.m_iInUse = 1;
    l_oA.f_In();
    CHECK(f_CloudGold(l_oG) == 10, "signed in: the save goes up");
    l_oA.f_Change(f_Save(11, 110));
    l_oA.f_After(1);
    l_oA.f_Change(f_Save(12, 120));
    l_oA.f_After(3.9);
    CHECK(f_CloudGold(l_oG) == 10, "4.9 minutes after the first change: not yet");
    l_oA.f_After(0.1);
    CHECK(f_CloudGold(l_oG) == 12 && l_oG.m_iPuts == 2, "5 minutes after it: once, with the latest");
    l_oA.f_After(10);
    CHECK(l_oG.m_iPuts == 2, "nothing changed: nothing sent");
    l_oA.f_Change(f_Save(13, 130), true);
    CHECK(f_CloudGold(l_oG) == 13 && l_oG.m_mapFiles.size() == 1, "saved by hand: at once, over the same file");

    sDevice l_oB;   // another computer
    l_oB.f_Begin(l_oG, l_strDir + "/b");
    l_oB.f_In();
    CHECK(f_Gold(l_oB.m_mapSlots[1]) == 13 && l_oB.m_iTaken == 1 && !l_oB.m_upCloud->f_Choice(), "a new device has the save, unasked");
    l_oB.f_Change(f_Save(20, 300), true);
    CHECK(f_CloudGold(l_oG) == 20, "it plays on");

    // the first one went on too, without looking: both apart, asked; nothing is written over meanwhile
    l_oA.f_Change(f_Save(14, 140), true);
    const sCloudChoice* l_pC = l_oA.m_upCloud->f_Choice();
    CHECK(l_pC && l_pC->m_iSlot == 1 && f_Gold(l_pC->m_oHere) == 14 && f_Gold(l_pC->m_oCloud) == 20 && l_pC->f_CloudLonger(), "both went on: the player is shown the two, the cloud's played longer");
    l_oA.f_Change(f_Save(15, 150), true);
    CHECK(f_CloudGold(l_oG) == 20 && f_Gold(l_oA.m_mapSlots[1]) == 15 && l_oA.m_upCloud->f_Choice(), "not decided: both stay as they are, asked once");
    l_oA.m_upCloud->f_Choose(l_oA.m_i64Now, true);
    l_oA.f_Settle();
    CHECK(f_Gold(l_oA.m_mapSlots[1]) == 20 && f_Gold(l_oA.m_mapKept[1]) == 15 && !l_oA.m_upCloud->f_Choice(), "the cloud's: taken, the latest from here put aside");

    l_oA.f_Change(f_Save(21, 310), true);
    l_oB.f_Change(f_Save(30, 305), true);
    CHECK(l_oB.m_upCloud->f_Choice() && l_oB.m_upCloud->f_Choice()->f_CloudLonger(), "apart again: the cloud's 310 s are longer than 305 s");
    l_oB.m_upCloud->f_Choose(l_oB.m_i64Now, false);
    l_oB.f_Settle();
    CHECK(f_CloudGold(l_oG) == 30 && f_Gold(l_oB.m_mapKept[1]) == 21, "this device's: sent at once, the cloud's put aside");

    // only the cloud went on, while this run is played here: never replaced under his hands
    l_oA.f_Change(f_Save(21, 310), true);
    CHECK(l_oA.m_upCloud->f_Choice() && f_Gold(l_oA.m_mapSlots[1]) == 21, "the run in play: asked first");
    l_oA.m_upCloud->f_Later();
    l_oA.f_After(0);
    CHECK(!l_oA.m_upCloud->f_Choice() && f_CloudGold(l_oG) == 30, "later: nothing happens");

    // the next start remembers the sign-in, and looks at once
    l_oA.m_iInUse = 0;
    l_oA.f_Begin(l_oG, l_strDir + "/a");
    l_oA.f_Settle();
    CHECK(f_Gold(l_oA.m_mapSlots[1]) == 30 && !l_oA.m_upCloud->f_Choice(), "started again, on the title: the cloud's newer save is here");
    l_oA.m_mapSlots.erase(1);
    l_oA.f_After(0);
    l_oA.m_upCloud->f_SlotSaved(l_oA.m_i64Now, true);
    l_oA.f_Settle();
    CHECK(!l_oA.m_mapSlots.count(1) || !l_oA.m_mapSlots[1].m_bFound, "deleted here: it does not come back by itself");
}

void f_TestTrouble(const std::string& l_strDir) {
    sGoogle l_oG;
    sDevice l_oA;
    l_oA.f_Begin(l_oG, l_strDir + "/t");
    l_oA.m_mapSlots[1] = f_Save(1, 1);
    l_oA.f_In();
    l_oG.m_bNet = false;
    l_oA.f_Change(f_Save(2, 2), true);
    CHECK(l_oA.m_upCloud->f_LastError() == eCloudError::Network && l_oA.m_upCloud->f_State() == eCloudState::Ready && f_Gold(l_oA.m_mapSlots[1]) == 2, "no network: said, the save here is as it was");
    l_oG.m_bNet = true;
    l_oA.f_After(5);
    CHECK(f_CloudGold(l_oG) == 2 && l_oA.m_upCloud->f_LastError() == eCloudError::None, "tried again 5 minutes later");
    l_oG.m_strToken = "t2";
    l_oA.f_Change(f_Save(3, 3), true);
    CHECK(f_CloudGold(l_oG) == 3, "the access ended early: renewed by itself");
    l_oG.m_bFull = true;
    l_oA.f_Change(f_Save(4, 4), true);
    CHECK(l_oA.m_upCloud->f_LastError() == eCloudError::Full, "the player's Drive is full");
    l_oG.m_bFull = false;
    l_oG.m_mapFiles.begin()->second.m_strVersion = std::to_string(g_iSlotSaveVersion + 1);
    l_oA.f_After(5);
    CHECK(f_CloudGold(l_oG) == 3 && l_oA.m_upCloud->f_NewerThere(), "a newer game's save in the cloud is left alone");
    l_oG.m_mapFiles.begin()->second.m_strVersion = std::to_string(g_iSlotSaveVersion);
    l_oA.f_Change(f_Save(5, 5));
    l_oA.m_upCloud->f_Close(3000);
    CHECK(f_CloudGold(l_oG) == 5, "the game ends: what waited is sent");
    l_oG.m_mapFiles.begin()->second.m_strText = "{\"half";
    l_oG.m_mapFiles.begin()->second.m_strPrint = "other";
    l_oA.f_Change(f_Save(5, 5), true);
    CHECK(f_Gold(l_oA.m_mapSlots[1]) == 5 && !l_oA.m_upCloud->f_Choice() && l_oA.m_upCloud->f_LastError() == eCloudError::Refused, "a damaged file in the cloud replaces nothing");
    l_oG.m_bKeyGood = false;
    l_oG.m_strToken = "t3";
    l_oA.f_Change(f_Save(6, 6), true);
    CHECK(l_oA.m_upCloud->f_State() == eCloudState::SignedOut && l_oA.m_upCloud->f_LastError() == eCloudError::SignedOut, "the account was disconnected at Google: signed out, and said");
}

}  // namespace

int main() {
    const std::string l_strDir = "../Build/tmp/cloud_save_test";   // (the tests run in assets/)
    std::error_code l_oEc;
    std::filesystem::remove_all(l_strDir, l_oEc);
    f_TestPure();
    f_TestSignIn(l_strDir);
    f_TestSync(l_strDir);
    f_TestTrouble(l_strDir);
    std::filesystem::remove_all(l_strDir, l_oEc);
    std::printf(g_iFail ? "cloud_save_test: %d failed\n" : "cloud_save_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
