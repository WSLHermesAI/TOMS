// downloads_test.cpp -- toms::dl::Downloads (downloads.h, docs/engine/26_WEB_DOWNLOAD_ON_DEMAND.md §4) with a made-up
// server folder (FolderSource): the file list, a download into the media root and the cache, the vfs hook, a wrong md5
// tried again then reported, Retry, and the cache dropping a file the next release changed. Exits 0 on success.
#include "downloads.h"
#include "md5.h"
#include "vfs.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

namespace fs = std::filesystem;

namespace {

int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

void f_Write(const fs::path& l_oP, const std::string& l_strText) {
    fs::create_directories(l_oP.parent_path());
    std::ofstream l_oF(l_oP, std::ios::binary);
    l_oF << l_strText;
}

std::string f_Utf8(const fs::path& l_oP) { return toms::f_VfsUtf8(l_oP); }

std::string f_ListJson(const std::string& l_strXMd5) {
    return std::string("{\"version\": 3, \"files\": {") +
           "\"anim/x.anim\": {\"md5\": \"" + l_strXMd5 + "\", \"bytes\": 5}," +
           "\"atlas/p.webp\": {\"md5\": \"" + toms::f_Md5Hex(std::string("WEBP!")) + "\", \"bytes\": 5}," +
           "\"sfx/bad.ogg\": {\"md5\": \"" + toms::f_Md5Hex(std::string("right")) + "\", \"bytes\": 5}}," +
           "\"needs\": {\"walk\": [\"anim/x.anim\"], \"foe/slime\": [\"anim/x.anim\", \"atlas/p.webp\"]}}";
}

void f_Run(toms::dl::cDownloads& l_oD, int l_iFrames, int l_iDtMs = 16) {
    for (int l_iI = 0; l_iI < l_iFrames; l_iI++) l_oD.f_Update(l_iDtMs);
}

}  // namespace

int main() {
    const fs::path l_oRoot = fs::temp_directory_path() / "toms_downloads_test";
    std::error_code l_oEc;
    fs::remove_all(l_oRoot, l_oEc);
    const fs::path l_oServer = l_oRoot / "server", l_oMedia = l_oRoot / "media", l_oCache = l_oRoot / "cache";
    f_Write(l_oServer / "assets" / "anim" / "x.anim", "hello");
    f_Write(l_oServer / "assets" / "atlas" / "p.webp", "WEBP!");
    f_Write(l_oServer / "assets" / "sfx" / "bad.ogg", "wrong");   // not what the list's md5 says
    f_Write(l_oMedia / "core.json", "{}");
    const std::string l_strHelloMd5 = toms::f_Md5Hex(std::string("hello"));

    // 1. the list
    toms::dl::sFileList l_oList;
    CHECK(l_oList.f_Parse(f_ListJson(l_strHelloMd5)), "the list parses");
    CHECK(l_oList.m_iVersion == 3 && l_oList.m_mapFiles.size() == 3, "its version and files");
    {
        toms::dl::cDownloads l_oD;
        l_oD.f_Start(l_oList, f_Utf8(l_oMedia), f_Utf8(l_oCache), std::make_unique<toms::dl::cFolderSource>(f_Utf8(l_oServer), 0, 0.0), true);
        CHECK(toms::dl::f_Current() == &l_oD && toms::g_pfnVfsAllow != nullptr, "the vfs hook is in");
        const auto l_vNeed = l_oD.f_Need({"walk", "foe/slime", "no/such/part"});
        CHECK(l_vNeed.size() == 2, "a part's files, each once");
        CHECK(l_oD.f_Missing(l_vNeed).size() == 2, "before the cache is read: all missing");
        l_oD.f_LoadCache();
        CHECK(l_oD.f_Ready(), "ready after the cache");

        // 2. the vfs hook: the core reads as ever; a listed file not here yet fails and is asked for
        std::string l_strOut;
        CHECK(toms::f_VfsReadAll(f_Utf8(l_oMedia / "core.json"), l_strOut), "a core file reads");
        CHECK(!toms::f_VfsReadAll(f_Utf8(l_oMedia / "anim" / "x.anim"), l_strOut), "a listed file not here: no read");
        const auto l_vUnlisted = l_oD.f_TakeUnlisted();
        CHECK(l_vUnlisted.size() == 1 && l_vUnlisted[0] == "anim/x.anim", "a read nothing asked for is reported");
        CHECK(l_oD.f_Busy(), "and it is on its way");
        CHECK(l_oD.f_RelOf(f_Utf8(l_oMedia / "atlas" / "p.png")) == "atlas/p.webp", "a page's .png is its .webp");

        // 3. asked for by its part: downloaded, written under the media root and kept
        l_oD.f_Request(l_oD.f_Missing(l_vNeed));
        CHECK(l_oD.f_TakeUnlisted().empty(), "asked for: not reported");
        const toms::dl::sProgress l_oP0 = l_oD.f_Progress();
        CHECK(l_oP0.m_iFiles == 2 && l_oP0.m_u64Bytes == 10, "the batch: 2 files, 10 bytes");
        f_Run(l_oD, 4);
        CHECK(!l_oD.f_Busy(), "both arrived");
        CHECK(l_oD.f_TakeArrived() == 2, "2 arrivals told");
        CHECK(toms::f_VfsReadAll(f_Utf8(l_oMedia / "anim" / "x.anim"), l_strOut) && l_strOut == "hello", "now it reads, at its own path");
        CHECK(toms::f_VfsReadAll(f_Utf8(l_oMedia / "atlas" / "p.png"), l_strOut) && l_strOut == "WEBP!", "the .png reads as its .webp");
        CHECK(fs::exists(l_oCache / "anim" / "x.anim") && fs::exists(l_oCache / "index.json"), "kept in the cache, with its index");
        CHECK(l_oD.f_Missing(l_vNeed).empty(), "nothing missing");

        // 4. a wrong md5: tried 3 times (1 s, then 2 s apart), then reported; Retry after the server is fixed
        l_oD.f_Request({"sfx/bad.ogg"});
        f_Run(l_oD, 2);
        f_Run(l_oD, 8, 1000);
        const toms::dl::sProgress l_oP1 = l_oD.f_Progress();
        CHECK(l_oP1.m_bFailed && l_oP1.m_strFailedFile == "sfx/bad.ogg", "a wrong file fails after its tries");
        CHECK(!l_oD.f_Has("sfx/bad.ogg"), "and is not kept");
        f_Write(l_oServer / "assets" / "sfx" / "bad.ogg", "right");
        l_oD.f_Retry();
        f_Run(l_oD, 3);
        CHECK(l_oD.f_Has("sfx/bad.ogg") && !l_oD.f_Progress().m_bFailed, "Retry gets it");
        l_oD.f_Stop();
        CHECK(toms::g_pfnVfsAllow == nullptr, "the hook is out after f_Stop");
    }

    // 5. the next release: x.anim changed (another md5) -> dropped from the cache; p.webp kept
    {
        toms::dl::sFileList l_oNext;
        l_oNext.f_Parse(f_ListJson(toms::f_Md5Hex(std::string("HELLO"))));
        toms::dl::cDownloads l_oD;
        l_oD.f_Start(l_oNext, f_Utf8(l_oRoot / "media2"), f_Utf8(l_oCache), std::make_unique<toms::dl::cFolderSource>(f_Utf8(l_oServer), 0, 0.0), true);
        l_oD.f_LoadCache();
        CHECK(!l_oD.f_Has("anim/x.anim"), "a changed file is not used from the cache");
        CHECK(!fs::exists(l_oCache / "anim" / "x.anim"), "and is deleted from it");
        CHECK(l_oD.f_Has("atlas/p.webp"), "an unchanged one is");
        std::string l_strOut;
        CHECK(toms::f_VfsReadAll(f_Utf8(l_oRoot / "media2" / "atlas" / "p.webp"), l_strOut) && l_strOut == "WEBP!",
              "and appears under the new media root");
        l_oD.f_Stop();
    }
    // 6. two qualities (docs/engine/32 §7): the copy of the chosen one is needed, read and kept; a choice made again finds
    //    its files in the cache, and only a file that is missing for it comes
    {
        const std::string l_strPage = "WEBP!", l_strSmall = "SMAL", l_strAstc = "AST";
        f_Write(l_oServer / "assets" / "atlas" / "p.webp", l_strPage);
        f_Write(l_oServer / "assets" / "atlas" / "p.small.webp", l_strSmall);
        f_Write(l_oServer / "assets" / "atlas" / "p.small-astc.ktxz", l_strAstc);
        const std::string l_strJson = std::string("{\"version\": 4, \"files\": {") +
            "\"atlas/p.webp\": {\"md5\": \"" + toms::f_Md5Hex(l_strPage) + "\", \"bytes\": 5}," +
            "\"atlas/p.small.webp\": {\"md5\": \"" + toms::f_Md5Hex(l_strSmall) + "\", \"bytes\": 4}," +
            "\"atlas/p.small-astc.ktxz\": {\"md5\": \"" + toms::f_Md5Hex(l_strAstc) + "\", \"bytes\": 3}}," +
            "\"needs\": {\"foe/slime\": [\"atlas/p.webp\"]}," +
            "\"variants\": {\"small.webp\": {\"atlas/p.webp\": \"atlas/p.small.webp\"}," +
            " \"small.astc\": {\"atlas/p.webp\": \"atlas/p.small-astc.ktxz\"}}}";
        const fs::path l_oCache3 = l_oRoot / "cache3", l_oMedia3 = l_oRoot / "media3";
        const std::string l_strPng = f_Utf8(l_oMedia3 / "atlas" / "p.png");
        struct sTry { const char* m_pszQuality; bool m_bAstc; const char* m_pszFile; std::string m_strText; bool m_bHere; };
        const std::vector<sTry> l_vTries = {{"small", true, "atlas/p.small-astc.ktxz", l_strAstc, false}, {"small", false, "atlas/p.small.webp", l_strSmall, false},
                                            {"high", true, "atlas/p.webp", l_strPage, false}, {"small", true, "atlas/p.small-astc.ktxz", l_strAstc, true},
                                            {"high", false, "atlas/p.webp", l_strPage, true}, {"huge", false, "atlas/p.webp", l_strPage, true}};
        for (const sTry& l_oT : l_vTries) {   // each a new start of the game
            toms::dl::sFileList l_oL;
            CHECK(l_oL.f_Parse(l_strJson) && l_oL.m_mapVariants.size() == 2, "the variants parse");
            toms::dl::cDownloads l_oD;
            l_oD.f_Start(l_oL, f_Utf8(l_oMedia3), f_Utf8(l_oCache3), std::make_unique<toms::dl::cFolderSource>(f_Utf8(l_oServer), 0, 0.0), true);
            l_oD.f_SetQuality(l_oT.m_pszQuality, l_oT.m_bAstc);
            l_oD.f_LoadCache();
            const auto l_vNeed = l_oD.f_Need({"foe/slime"});
            CHECK(l_vNeed.size() == 1 && l_vNeed[0] == l_oT.m_pszFile, "the part needs this quality's copy");
            CHECK(l_oD.f_RelOf(l_strPng) == l_oT.m_pszFile, "the .png is the copy");
            CHECK(l_oD.f_Missing(l_vNeed).empty() == l_oT.m_bHere, "downloaded once, then here for good");
            const auto l_oBefore = l_oD.f_SizeOf(l_oT.m_pszQuality);
            CHECK(l_oBefore.m_u64Bytes == l_oT.m_strText.size() && l_oBefore.m_u64Here == (l_oT.m_bHere ? l_oT.m_strText.size() : 0), "its size, and what is here of it");
            l_oD.f_Request(l_oD.f_Missing(l_vNeed));
            f_Run(l_oD, 4);
            std::string l_strOut;
            CHECK(toms::f_VfsExists(l_strPng) && toms::f_VfsReadAll(l_strPng, l_strOut) && l_strOut == l_oT.m_strText, "the .png reads the copy");
            CHECK(l_oD.f_SizeOf(l_oT.m_pszQuality).m_u64Here == l_oT.m_strText.size(), "all of it is here");
            l_oD.f_Stop();
        }
        // 7. held until the quality is chosen: nothing starts, and what was asked for in the other quality never comes
        toms::dl::sFileList l_oL;
        CHECK(l_oL.f_Parse(l_strJson), "the variants parse");
        toms::dl::cDownloads l_oD;
        l_oD.f_Start(l_oL, f_Utf8(l_oRoot / "media4"), f_Utf8(l_oRoot / "cache4"), std::make_unique<toms::dl::cFolderSource>(f_Utf8(l_oServer), 0, 0.0), true);
        l_oD.f_SetQuality("high", false);
        l_oD.f_LoadCache();
        l_oD.f_Hold(true);
        l_oD.f_Request(l_oD.f_Need({"foe/slime"}));
        f_Run(l_oD, 4);
        CHECK(!l_oD.f_Has("atlas/p.webp") && l_oD.f_Busy(), "held: asked for, not started");
        l_oD.f_SetQuality("small", false);
        CHECK(!l_oD.f_Busy() && l_oD.f_Progress().m_iFiles == 0, "the other quality's files are no longer asked for");
        l_oD.f_Hold(false);
        l_oD.f_Request(l_oD.f_Need({"foe/slime"}));
        f_Run(l_oD, 4);
        CHECK(l_oD.f_Has("atlas/p.small.webp") && !l_oD.f_Has("atlas/p.webp") && l_oD.f_OtherQualityFiles() == 0, "only the chosen quality came");
        l_oD.f_SetQuality("high", false);
        CHECK(l_oD.f_OtherQualityFiles() == 1, "the small copy is of the other quality now");
        l_oD.f_Stop();
    }
    fs::remove_all(l_oRoot, l_oEc);
    std::printf(g_iFail ? "downloads_test: %d failed\n" : "downloads_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
