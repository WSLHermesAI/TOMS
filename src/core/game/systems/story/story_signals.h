// story_signals.h -- the story's signals on the game's bus (story_system.h, game_events.h).
// Apart from its class, so a file that only sends or answers a signal does not read the whole system.
#pragma once

namespace toms {

// The story's signals on the game's bus (game_events.h): what it asks of the screens and the game; the game answers each.
struct sStoreAsked {};                         // open the store
struct sInGameMenuCloseAsked {};               // close the pause menu
struct sMainScreenAsked { bool m_bOpen = true; };   // the main screen opens / closes (docs/gameplay/27 §6)

}  // namespace toms
