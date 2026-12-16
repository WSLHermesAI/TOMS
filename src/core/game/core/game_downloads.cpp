// game_downloads.cpp -- the web's files downloaded when the game first needs them (docs/engine/26_WEB_DOWNLOAD_ON_DEMAND.md
// §4.2-4.5): the gate every floor change and a battle wait behind, the download box, the next floor asked for ahead, and
// debug.json's switches.
//
// The game's own loading stays as it was (synchronous, f_LoadStage / f_StartCombat): a file of the server's list that is
// not here yet reads as missing. So the gate freezes the game (no update, no input, nothing of the world drawn) until
// the files are here, then loads again what failed without them (f_AfterFilesArrived).
#include "game_internal.h"   // game.h, game_helpers.h (f_TrParam)
#include "file_gate.h"
#include "downloads.h"
#include "resource.h"
#include "ui_names.h"

#include <cstdio>

using namespace toms::game_detail;

void cGame::f_SetDownloads(toms::dl::cDownloads* l_pDl) {
    m_pDownloads = l_pDl;
    m_oFileGate.f_RefreshTitleFormats();
}
