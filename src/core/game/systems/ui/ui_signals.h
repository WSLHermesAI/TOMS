// ui_signals.h -- the screens' signals on the game's bus (game_ui_system.h, game_events.h).
// Apart from its class, so a file that only sends or answers a signal does not read the whole system.
#pragma once

namespace toms {

// The screens' signals on the game's bus (game_events.h): what only the game can do; it answers each.
struct sArtStyleAsked {};                          // the chosen art style's sprites, if not the ones in use (title only)
struct sStairsAnswered { bool m_bYes = false; };   // the stairs' confirm: go, or stay

}  // namespace toms
