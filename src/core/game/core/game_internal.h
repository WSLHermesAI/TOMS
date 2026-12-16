// game_internal.h -- what cGame's own files (core/game_*.cpp, map_objects.cpp) share: the game, its helpers, the names its
// code uses (files, texts, fields), the signals it answers. Only for them: a system (systems/) never includes this or
// game.h; it includes the headers of what it looks into (docs/project/12_CPP_NAMING.md §8).
#pragma once

#include "game.h"
#include "game_helpers.h"      // f_C4, f_TrParam, f_CellSprite, ...
#include "game_condition.h"    // toms::game_detail::cGameConditionContext

// the names: no string is written in the code
#include "field_keys.h"        // toms::field
#include "game_names.h"        // toms::state, ...
#include "res_keys.h"          // toms::key, toms::pattern
#include "text_keys.h"         // toms::<GROUP>_TEXT
#include "ui_names.h"          // toms::ui

// the signals on m_oBus the game sends and answers
#include "battle_signals.h"
#include "floor_signals.h"
#include "game_events.h"
#include "story_signals.h"
#include "ui_signals.h"

#include "condition.h"         // toms::f_Evaluate
#include "encounter.h"
#include "entity_status.h"
#include "renderer.h"          // the bgfx renderer (src/game/compat/renderer.h), desktop and web
#include "story_controller.h"
#include "imgui.h"             // the core API only (the F1 / F2 developer windows)

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
