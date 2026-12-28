// mini_game.h -- reusable reward events (docs/gameplay/07 phase 6, the owner 2026-10-22): a short timing game that earns gold or
// crystals, defined in data/minigames.json and started from any dialogue choice ({"type": "miniGame", "id": ...}), so any
// NPC or event can offer one. The play is Battle v3's point play (combo_play.h): tap the points as the marker passes;
// each hit earns `perHit`, all of them `bonusAll` more. Each one can be played `limit` times a run.
//
// Pure content + pure functions, no Game dependency (systems/*).
#pragma once
#include "combo_play.h"

#include <json.hpp>
#include <map>
#include <string>

namespace toms {

struct sMiniGameDef {
    std::string m_strId;
    nlohmann::json m_jTitle, m_jText;      // {"zh_TW": ..., "en": ...} (Locale::field); a language missing falls back
    std::string m_strCurrency = "gold";   // "gold" or "crystals"
    int m_iPerHit = 10, m_iBonusAll = 0;
    int m_iLimit = 3;                   // plays a run (0: no limit)
    nlohmann::json m_jWonDo, m_jLostDo;   // story actions once it is closed: every point hit, or not (docs/gameplay/49: the last door)
    sComboSettings m_oPlay;              // points, sweepMs, turnBack, maxSweeps, hitWindow (missBack: none)
};

struct sMiniGameTable {
    std::map<std::string, sMiniGameDef> m_mapGames;
    const sMiniGameDef* f_Find(const std::string& l_strId) const {
        auto l_itIt = m_mapGames.find(l_strId);
        return l_itIt == m_mapGames.end() ? nullptr : &l_itIt->second;
    }
};

sMiniGameDef f_MiniGameFromJson(const std::string& l_strId, const nlohmann::json& l_jJ);
// data/minigames.json; a missing or broken file gives an empty table.
sMiniGameTable f_LoadMiniGames(const std::string& l_strPath);

// The reward for a finished play: perHit a hit, bonusAll more when every point was hit; a fail earns nothing.
int f_MiniGameReward(const sMiniGameDef& l_oG, const sComboResult& l_oR);

} // namespace toms
