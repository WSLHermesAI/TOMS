// game_downloads.cpp -- the web's files downloaded when the game first needs them (docs/engine/26_WEB_DOWNLOAD_ON_DEMAND.md
// §4.2-4.5): the gate every floor change and a battle wait behind, the download box, the next floor asked for ahead, and
// debug.json's switches.
//
// The game's own loading stays as it was (synchronous, f_LoadStage / f_StartCombat): a file of the server's list that is
// not here yet reads as missing. So the gate freezes the game (no update, no input, nothing of the world drawn) until
// the files are here, then loads again what failed without them (f_AfterFilesArrived).
#include "game_internal.h"   // game.h, game_helpers.h (f_TrParam)
#include "downloads.h"
#include "resource.h"
#include "ui_names.h"

#include <cstdio>

using namespace toms::game_detail;

namespace {

std::string f_Size(uint64_t l_u64Bytes) {
    char l_pszBuf[32];
    if (l_u64Bytes >= 1024ull * 1024ull) std::snprintf(l_pszBuf, sizeof l_pszBuf, "%.1f MB", l_u64Bytes / (1024.0 * 1024.0));
    else std::snprintf(l_pszBuf, sizeof l_pszBuf, "%d KB", (int)((l_u64Bytes + 1023) / 1024));
    return l_pszBuf;
}

std::string f_FileName(const std::string& l_strRel) {
    const size_t l_nSlash = l_strRel.find_last_of('/');
    return l_nSlash == std::string::npos ? l_strRel : l_strRel.substr(l_nSlash + 1);
}

constexpr int g_iDefaultCheckMs = 300;   // stage3d.json "fileCheckMs" missing

}  // namespace



void cGame::f_SetDownloads(toms::dl::cDownloads* l_pDl) {
    m_pDownloads = l_pDl;
    m_oFileGate.f_RefreshTitleFormats();
}


// ---- Settings > Download format (docs/engine/26 §4.6) ----
















