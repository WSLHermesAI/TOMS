// map_icons.h -- the little pictures that say what a thing is (docs/gameplay/45 §3; the owner, 2026-12-26: "[the] mini map
// [shows an] icon ... [a] monster is a weapon ..., [a] treasure box is a money symbol, and the NPC and event also should
// have their own icon ... the stair should be easy to understand too"): 11 x 11 dots each, drawn as squares of one colour,
// so they stay sharp at any size and need no picture file. The mini map and the stairs' signs use them.
#pragma once

#include "render_iface.h"   // sQuad

#include <vector>

namespace toms {

enum class eMapIcon { Fight, Boss, Treasure, Key, Person, Event, Quest, Lock, StairsUp, StairsDown };

constexpr int g_iMapIconDots = 11;

// The icon's dots into l_vOut, in the square (x, y, size); l_fDim: its colours times this; l_bAlert: a monster's in red
// (it would join a fight started now). l_fArrow: a stair's arrow moved this many dots along its way (its sign's: it bobs).
void f_AddMapIcon(std::vector<sQuad>& l_vOut, eMapIcon l_eIcon, float l_fX, float l_fY, float l_fSize, float l_fDim, float l_fAlpha,
                  bool l_bAlert = false, float l_fArrow = 0.0f);

}  // namespace toms
