// announce.h -- important news as a dialog (the owner, 2026-12-18: "important message should popup as a dialog then user
// must click confirm to close the UI ... please make important event or hint as a popup dialog").
//
// An item received, an event's words or hint, the stairs or a gate opened, a mission, a skill or spell learned: a dialog
// with OK (sTravelState::m_vNotices, drawn by the UI, closed with Enter / the button), never a line that passes in the
// middle of the screen. Small feedback stays a passing line (m_vNotifications): a stat +1, "no gold", a locked door.
// A system asks for one on the game's bus (sAnnounce, game_events.h); the game queues it here.
#pragma once
#include <string>
#include <vector>

namespace toms {

struct sNotice;   // travel_state.h

// Adds a line under a title. A line with the same title as the last dialog in the queue joins it (a chest's items: one
// dialog), up to g_iAnnounceLines lines; else a new dialog. An empty line is not added.
inline constexpr int g_iAnnounceLines = 8;
void f_Announce(std::vector<sNotice>& l_vNotices, const std::string& l_strTitle, const std::string& l_strLine);

}  // namespace toms
