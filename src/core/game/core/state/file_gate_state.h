// file_gate_state.h -- the gate a floor or a battle waits behind for its files (cGame::m_oGate; file_gate.h).
#pragma once

#include <string>
#include <vector>

namespace toms {

// ---- the web's downloads (game_downloads.cpp, docs/engine/26 §4) ----
struct sFileGate {
    bool m_bOn = false;
    bool m_bBattle = false;          // a battle's (no "please wait" of its own: only while something downloads)
    int m_iShownMs = 0;              // how long it has been on the screen ("讀取資料中" shows at least fileCheckMs)
    std::vector<std::string> m_vFiles;
    std::vector<std::string> m_vParts;   // the parts they are of (asked again when the quality is chosen)
};

}  // namespace toms
