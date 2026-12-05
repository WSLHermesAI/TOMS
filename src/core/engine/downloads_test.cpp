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
    // 6. Settings > Download format (§4.6): the page's ASTC copy is needed, downloaded and read in place of its .png;
    //    the next start in WebP drops the copy from the cache
    {
        const std::string l_strCopy = "ASTC-COPY";
        f_Write(l_oServer / "assets" / "atlas" / "p.astc6x6.ktxz", l_strCopy);
        const std::string l_strJson = std::string("{\"version\": 4, \"files\": {") +
            "\"atlas/p.webp\": {\"md5\": \"" + toms::f_Md5Hex(std::string("WEBP!")) + "\", \"bytes\": 5}," +
            "\"atlas/p.astc6x6.ktxz\": {\"md5\": \"" + toms::f_Md5Hex(l_strCopy) + "\", \"bytes\": 9}}," +
            "\"needs\": {\"foe/slime\": [\"atlas/p.webp\"]}," +
            "\"variants\": {\"astc6x6\": {\"atlas/p.webp\": \"atlas/p.astc6x6.ktxz\"}}}";
        const fs::path l_oCache3 = l_oRoot / "cache3", l_oMedia3 = l_oRoot / "media3";
        {
            toms::dl::sFileList l_oL;
            CHECK(l_oL.f_Parse(l_strJson) && l_oL.m_mapVariants["astc6x6"].size() == 1, "the variants parse");
            toms::dl::cDownloads l_oD;
            l_oD.f_Start(l_oL, f_Utf8(l_oMedia3), f_Utf8(l_oCache3), std::make_unique<toms::dl::cFolderSource>(f_Utf8(l_oServer), 0, 0.0), true);
            l_oD.f_SetFormat("astc6x6");
            l_oD.f_LoadCache();
            const auto l_vNeed = l_oD.f_Need({"foe/slime"});
            CHECK(l_vNeed.size() == 1 && l_vNeed[0] == "atlas/p.astc6x6.ktxz", "the part needs the page's copy");
            CHECK(l_oD.f_RelOf(f_Utf8(l_oMedia3 / "atlas" / "p.png")) == "atlas/p.astc6x6.ktxz", "the .png is the copy");
            l_oD.f_Request(l_oD.f_Missing(l_vNeed));
            f_Run(l_oD, 4);
            std::string l_strOut;
            CHECK(toms::f_VfsReadAll(f_Utf8(l_oMedia3 / "atlas" / "p.png"), l_strOut) && l_strOut == l_strCopy, "the .png reads the copy");
            CHECK(toms::f_VfsExists(f_Utf8(l_oMedia3 / "atlas" / "p.png")), "and exists as the copy");
            l_oD.f_Stop();
        }
        {
            toms::dl::sFileList l_oL;
            l_oL.f_Parse(l_strJson);
            toms::dl::cDownloads l_oD;
            l_oD.f_Start(l_oL, f_Utf8(l_oMedia3), f_Utf8(l_oCache3), std::make_unique<toms::dl::cFolderSource>(f_Utf8(l_oServer), 0, 0.0), true);
            l_oD.f_SetFormat("webp");
            l_oD.f_LoadCache();
            CHECK(!fs::exists(l_oCache3 / "atlas" / "p.astc6x6.ktxz"), "back to WebP: the copy leaves the cache");
            CHECK(l_oD.f_Need({"foe/slime"}).front() == "atlas/p.webp", "and the part needs the WebP page");
            l_oD.f_SetFormat("bc7");
            CHECK(l_oD.f_Format().empty(), "an unknown format is WebP");
            l_oD.f_Stop();
        }
    }
    fs::remove_all(l_oRoot, l_oEc);
    std::printf(g_iFail ? "downloads_test: %d failed\n" : "downloads_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
