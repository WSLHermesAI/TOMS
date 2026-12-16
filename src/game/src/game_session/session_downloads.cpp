// session_downloads.cpp -- see game_session.h: the files downloaded when needed (the web; docs/engine/26).
#include "game_session.h"

#include "bgfx_host.h"
#include "bgfx_renderer.h"
#include "downloads.h"
#include "game.h"
#include "log.h"
#include "res_keys.h"   // toms::key (the web's file list)
#include "vfs.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace toms::next {

void cGameSession::f_StartDownloads(const sSessionOptions& l_oOpts) {
#if defined(__EMSCRIPTEN__)
    // the web package's list (the core holds it); IndexedDB at /dlcache (main_sdl.cpp) keeps what was downloaded
    const std::string l_strListPath = m_upGame ? m_upGame->f_PathOf(toms::key::g_pszWebFiles) : std::string();
    const std::string l_strCache = "/dlcache";
    auto l_upSource = std::make_unique<toms::dl::cWebSource>();
    const bool l_bMaterialize = true;
    (void)l_oOpts;
#else
    if (l_oOpts.m_strStreamTest.empty()) return;   // the desktop reads every file from disk
    const std::string l_strListPath = l_oOpts.m_strStreamTest + "/web_files.json";
    // a scratch cache beside the saves, emptied at each start (every run starts from the core only): the pages' ASTC
    // copies are read from there, the rest from the repository's own files
    const std::string l_strCache = toms::f_DefaultSaveDir() + "/stream_cache";
    { std::error_code l_oEc; std::filesystem::remove_all(toms::f_VfsPath(l_strCache), l_oEc); }
    // a slow line, so the boxes show: 40 ms a file plus 2 MB a second (--stream-speed)
    const double l_dMbps = l_oOpts.m_dStreamMbPerSec > 0.0 ? l_oOpts.m_dStreamMbPerSec : 2.0;
    auto l_upSource = std::make_unique<toms::dl::cFolderSource>(l_oOpts.m_strStreamTest, l_dMbps >= 50.0 ? 0 : 40, l_dMbps * 1024 * 1024);
    const bool l_bMaterialize = false;   // the files are on disk already: only their arrival is waited for
#endif
    std::string l_strText;
    if (l_strListPath.empty() || !toms::f_VfsReadAll(l_strListPath, l_strText)) {
        std::fprintf(stderr, "[download] no file list at %s: every file is read from the package\n", l_strListPath.c_str());
        return;
    }
    toms::dl::sFileList l_oList;
    std::string l_strWhy;
    if (!l_oList.f_Parse(l_strText, &l_strWhy)) {
        std::fprintf(stderr, "[download] %s: %s\n", l_strListPath.c_str(), l_strWhy.c_str());
        return;
    }
    m_upDownloads = std::make_unique<toms::dl::cDownloads>();
    m_upDownloads->f_Start(std::move(l_oList), m_strAssetDir, l_strCache, std::move(l_upSource), l_bMaterialize);
    // Settings > Download format (docs/engine/26 §4.6): the pages in the saved format, when this GPU can use it
    const std::string& l_strFormat = m_upGame->f_Settings().m_strDownloadFormat;
#if !defined(__EMSCRIPTEN__)
    m_upGame->f_SetEmulatedFormatsAllowed(l_oOpts.m_bStreamAstc);   // the stream test: ASTC on Windows, unpacked by bgfx
#endif
    const bool l_bUsable = l_strFormat == toms::download_format::g_pszWebp ||
                           (m_pRenderer && m_pRenderer->f_SupportsTextureFormat(l_strFormat, m_upGame->f_EmulatedFormatsAllowed()));
    if (!l_bUsable) std::fprintf(stderr, "[download] this GPU cannot use %s: the pages come as WebP\n", l_strFormat.c_str());
    m_upDownloads->f_SetFormat(l_bUsable ? l_strFormat : std::string(toms::download_format::g_pszWebp));
#if defined(__EMSCRIPTEN__)
    if (m_bDlCacheReady) m_upDownloads->f_LoadCache();   // IndexedDB was read before the session started
#else
    m_upDownloads->f_LoadCache();
#endif
    m_upGame->f_SetDownloads(m_upDownloads.get());
}

void cGameSession::f_DownloadsCacheReady() {
    m_bDlCacheReady = true;
    if (m_upDownloads && !m_upDownloads->f_Ready()) m_upDownloads->f_LoadCache();
}

}  // namespace toms::next
