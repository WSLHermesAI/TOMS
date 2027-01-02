// game_events.h -- the signals the game sends on its own bus (cGame::m_oBus, a toms::cEventBus; event_bus.h), so a
// system waits for what it cares about instead of the game calling it (the owner, 2026-12-07: "some system just need to
// wait the signal then process data, not put all the necessary target object as a friend class ... just need an
// event"). A system listens with cEventBus::f_Listen and keeps the cSubscription: it leaves the bus with the system.
//
// The game's own bus, not f_GlobalEventBus(): the editors keep more than one game alive, and one game's steps must not
// reach another's systems. A system's own signals are declared in its header (hero_mover.h: sHeroStepAsked).
#pragma once

#include <string>

namespace toms {

// A floor is being left: a new floor (or the same one again) is about to load. Whatever belonged to it ends (a
// click-to-move route).
struct sFloorLeft { std::string m_strFloor; };

// The run changed in a way the save keeps (gold, an item, a flag ...): the game marks its save out of date (the autosave
// writes it at the next quiet moment).
struct sProgressChanged {};

// A line at the top of the screen for a few seconds ("Level up! 5", "Skill unlocked: ...").
struct sNotify { std::string m_strText; };

// The short toast, a moment on the screen: what the player just tried cannot be done, and what is missing.
struct sToast { std::string m_strText; int m_iMs = 1800; bool m_bGood = false; };   // good: green (an item used), else the red one

// Important news: a dialog the player closes with OK (announce.h), its line under its title ("Received", "Hint", ...);
// lines with the same title at once join one dialog.
struct sAnnounce { std::string m_strTitle, m_strLine; };

// The run is written to its slot now (sSaveAsked), or only when something changed since (sFlushSaveAsked).
struct sSaveAsked {};
struct sFlushSaveAsked {};

// A slot's files are (being) written: the cloud saves send them later, or at once after a save by hand (docs/gameplay/59).
struct sSlotSaved { bool m_bByHand = false; };

// Back to the title screen.
struct sTitleAsked {};
struct sTownCloseAsked {};   // the 3D town, back to the main screen

// A stage or floor id's file (the floor table, data/stages, data/story/floors): the game fills *m_pPath.
struct sStagePathAsked { std::string m_strId; std::string* m_pPath = nullptr; };

}  // namespace toms
