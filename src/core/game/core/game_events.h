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

}  // namespace toms
