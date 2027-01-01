// story_signals.h -- the story's signals on the game's bus (story_system.h, game_events.h).
// Apart from its class, so a file that only sends or answers a signal does not read the whole system.
#pragma once

#include <string>

namespace toms {

// The story's signals on the game's bus (game_events.h): what it asks of the screens and the game; the game answers each.
struct sStoreAsked {};                         // open the store
struct sSmithAsked {};                         // open the smith's panel
struct sWeaponBuildAsked { std::string m_strWeapon; };   // the store can build this weapon now (its material: store_build.h)
struct sInGameMenuCloseAsked {};               // close the pause menu
struct sCinematicAsked { std::string m_strScene, m_strTalk; };   // play this scene; where it cannot be shown, this talk (docs/gameplay/48)
struct sEndingSceneAsked { std::string m_strEnding, m_strScene; };   // this ending's cut scene, then its page (cStorySystem::f_ShowEnding)
struct sMainScreenAsked { bool m_bOpen = true, m_bTown = false; };   // the main screen opens / closes (docs/gameplay/27 §6); m_bTown: with the 3D town open, where there is one

}  // namespace toms
