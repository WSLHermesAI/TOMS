// game_walk3d.cpp -- walking a floor in 3D (docs/gameplay/24_STAGE_3D.md). The host makes the floor's model from its
// tile map when the floor is entered (its walls and ground: floor_mesh.h) and draws it with the battle stage's renderer
// and a camera tilted down on the hero; the game draws the map's objects as before, each in its own world group
// standing on its tile (the battle's fighters' way, docs/gameplay/21 §4.3), and the ground's marks (stairs, padlocks,
// the walk target) lying on the floor. One tile is one metre: x its column, z its row, y up. There is no 2D map: while
// the floor's model loads, the screen shows a turning circle (f_DrawLoadingCircle).
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "game_internal.h"
#include "game_art.h"
#include "game_ui_system.h"
#include "walk_view3d.h"
#include "map_objects.h"
#include "floor_rules.h"
#include "hero_progress.h"
#include "fog_seen.h"       // the floor's fog: its seen tiles (docs/gameplay/28_STAGE_FOG.md)
#include "perf.h"           // toms::perf: the counters (F4)
#include "view_cull.h"      // what a frame leaves out: outside the view, past the fog (docs/gameplay/24 §8)

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <functional>
#include <glm/gtc/matrix_transform.hpp>

using namespace toms::game_detail;

// ---- The floor's fog (docs/gameplay/28_STAGE_FOG.md) ---------------------------------------------------------------
// Clear around the hero, faded out further away, every floor; a tile once in the clear stays seen (greyed and darker,
// its monsters and things not shown) for the run. The renderer draws it (fs_mesh.sc); the game keeps the seen tiles,
// eases the clear point after the hero and says what hides (f_SetWorldFog, f_FogSight).

// ---- The first-person view (docs/gameplay/29_FIRST_PERSON_VIEW.md) -------------------------------------------------
// The camera at the hero's eyes, facing north, east, south or west. Up / down: a tile forward / back (his facing kept);
// left / right: a quarter turn (no step). Four arrows at the screen's bottom right do the same for a click or a touch.
// The floor's walls are taller in this view (firstPerson "wallHeight": the floor's model is made again on a switch).

// ---- System > Debug: gameplay (docs/gameplay/29 §2): toms::cGameplayDebug (systems/ui/gameplay_debug.h) -------------------
// Made once with the game: its data and its events, set when stage3d.json is read (f_LoadAssets).
void cGame::f_SetUpGameplayDebug() {
    m_oGameplayDebug.f_Bind(&m_oSettings, &m_oMiniMap);
    m_oGameplayDebug.f_LoadDefaults(m_oData.m_jStage3D);
    m_oGameplayDebug.f_SetOnView([this](bool l_bFirstPerson) { m_oWalkView.f_SetFirstPerson(l_bFirstPerson); });
    m_oGameplayDebug.f_SetOnJumpToFloor([this]() { m_oUi.f_OpenStageSelectTest(); });
    m_oGameplayDebug.f_SetOnFogReveal([this](bool l_bReveal) { m_oWalkView.f_FogRevealFloor(l_bReveal); });
    f_SetUpDungeon();
}
