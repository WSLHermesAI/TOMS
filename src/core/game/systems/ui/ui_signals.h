// ui_signals.h -- the screens' signals on the game's bus (game_ui_system.h, game_events.h).
// Apart from its class, so a file that only sends or answers a signal does not read the whole system.
#pragma once

namespace toms {

// The screens' signals on the game's bus (game_events.h): what only the game can do; it answers each.
struct sCloudChosen { bool m_bCloud = false; };   // which of two saves that went on apart: the cloud's, or this device's
struct sNoticeConfirmed {};   // a news dialog's yes (sNotice::m_strYes)
struct sStairsAnswered { bool m_bYes = false; };   // the stairs' confirm: go, or stay

}  // namespace toms
