# game/ -- the core game code (src/core) compiled against bgfx, plus the SDL3 executable.
set(L        ${TOMS_CORE_SRC})
set(L_ENGINE ${L}/engine)
set(L_GAME   ${L}/game)

# ---- toms_core: the game's own code, src/core/game (every non-test source there), on the common library toms_engine
# (src/core/engine/CMakeLists.txt; docs/project/17_BUILD_SPEED.md) ----
# The *_test.cpp files are not built yet (CTest, migration phase 2).
add_library(toms_core STATIC
    ${L_GAME}/core/game.cpp ${L_GAME}/core/game_assets.cpp
    ${L_GAME}/core/game_scene_draw.cpp ${L_GAME}/core/game_walk3d.cpp ${L_GAME}/core/game_dungeon.cpp ${L_GAME}/core/game_tower.cpp ${L_GAME}/core/game_input.cpp
    ${L_GAME}/core/game_story.cpp
    ${L_GAME}/nodes/game_node.cpp ${L_GAME}/nodes/main_screen_node.cpp ${L_GAME}/nodes/battle_node.cpp ${L_GAME}/nodes/stage_node.cpp   # the game as a tree of nodes (docs/project/14)
    ${L_GAME}/core/game_downloads.cpp   # the web: the file gate, the download box, debug.json (docs/engine/26 §4)
    ${L_GAME}/core/game_scenario.cpp ${L_GAME}/core/game_scenario/scenario_scenes.cpp
    ${L_GAME}/core/game_scenario/scenario_arena.cpp ${L_GAME}/core/game_scenario/scenario_check.cpp   # test scenarios: one scene from a setting file (docs/gameplay/08_TEST_SCENARIOS.md)
    ${L_GAME}/core/map_objects.cpp ${L_GAME}/core/map_objects/map_kinds.cpp ${L_GAME}/core/map_objects/map_builder.cpp   # the floor's things, a class per kind (docs/engine/12 §4.10)
    ${L_GAME}/audio/Audio.cpp
    ${L_GAME}/save/save_system.cpp ${L_GAME}/save/save_slots.cpp ${L_GAME}/save/game_settings.cpp
    ${L_GAME}/save/save_parts.cpp ${L_GAME}/save/save_store.cpp ${L_GAME}/save/save_writer.cpp   # a folder per slot, a file per category (docs/gameplay/55)
    ${L_GAME}/cloud/cloud_pack.cpp ${L_GAME}/cloud/google_drive.cpp ${L_GAME}/cloud/cloud_save.cpp ${L_GAME}/cloud/cloud_text.cpp
    ${L_GAME}/cloud/cloud_platform_win.cpp ${L_GAME}/core/game_cloud.cpp   # the saves in the player's Google Drive (docs/gameplay/59)
    ${L_GAME}/ui/localization.cpp ${L_GAME}/ui/title_screen.cpp
    ${L_GAME}/systems/story/mission_system.cpp ${L_GAME}/systems/hero/equipment_system.cpp
    ${L_GAME}/systems/hero/skill_system.cpp ${L_GAME}/systems/hero/forge_system.cpp ${L_GAME}/systems/tower/hub_system.cpp
    ${L_GAME}/systems/hero/equipment_actives.cpp ${L_GAME}/systems/story/ending_system.cpp
    ${L_GAME}/systems/story/cycle_system.cpp ${L_GAME}/systems/floor/roamer.cpp ${L_GAME}/systems/floor/run_away.cpp ${L_GAME}/systems/floor/quick_kill.cpp ${L_GAME}/systems/battle/combat_system.cpp ${L_GAME}/systems/battle/damage_formula.cpp
    ${L_GAME}/systems/ui/gameplay_debug.cpp   # System > Debug: gameplay, its own object (docs/gameplay/29 §2)
    ${L_GAME}/systems/dungeon/maze_maker.cpp ${L_GAME}/systems/dungeon/maze_maker/maze_grid.cpp   # random mazes (docs/gameplay/38)
    ${L_GAME}/systems/dungeon/wall_outline.cpp ${L_GAME}/systems/dungeon/maze_lab.cpp ${L_GAME}/systems/dungeon/maze_filler.cpp ${L_GAME}/systems/dungeon/maze_filler/maze_places.cpp ${L_GAME}/systems/dungeon/dungeon_run.cpp   # their smooth walls, their debug rows
    ${L_GAME}/systems/ui/map_icons.cpp ${L_GAME}/systems/floor/walk_camera.cpp ${L_GAME}/systems/floor/door_gate.cpp   # the map's little pictures, the walking camera's levels (docs/gameplay/45)
    ${L_GAME}/systems/ui/controls.cpp ${L_GAME}/systems/ui/controls_screen.cpp   # which key does what, and its settings (docs/gameplay/46)
    ${L_GAME}/systems/ui/weapon_info.cpp   # a weapon's details, the player menu's Info button (docs/gameplay/30 §1c)
    ${L_GAME}/systems/ui/mini_map.cpp   # the 3D floor's mini map, its own object (docs/gameplay/29 §3b)
    ${L_GAME}/systems/hero/item_said.cpp ${L_GAME}/systems/hero/item_book.cpp ${L_GAME}/systems/hero/player_stats.cpp ${L_GAME}/systems/hero/attribute_guide.cpp ${L_GAME}/systems/hero/weapon_levels.cpp ${L_GAME}/systems/hero/owned_gear.cpp   # items, stats, weapon levels, gear: objects of their own
    ${L_GAME}/systems/actors/actor_book.cpp ${L_GAME}/systems/actors/actor_models.cpp ${L_GAME}/systems/actors/actor3d.cpp ${L_GAME}/systems/actors/actor_cast.cpp ${L_GAME}/systems/actors/fx_place.cpp   # the 3D fighters: model, clips, weapon, arrow (docs/engine/29 §4)
    ${L_GAME}/systems/battle/attack_tempo.cpp ${L_GAME}/systems/battle/foe_wind_up.cpp   # how each blow comes; the monster gathering strength (docs/gameplay/27 §2.6)
    ${L_GAME}/systems/battle/attack_moment.cpp   # a monster attack's beat, its own object (docs/gameplay/27 §2)
    ${L_GAME}/systems/battle/magic_book.cpp   # the magic: elements, spells, MP, resistances, its own object (docs/gameplay/33)
    ${L_GAME}/systems/battle/battle_commands.cpp   # the command menu: whose turn, its pages (docs/gameplay/41)
    ${L_GAME}/systems/battle/defend_stance.cpp   # the Defend command's guard: how long it lasts (docs/gameplay/41 §3)
    ${L_GAME}/systems/battle/foe_traits.cpp ${L_GAME}/systems/battle/battle_system/battle_system_traits.cpp   # the monsters' specials (docs/gameplay/34 §2.5)
    ${L_GAME}/systems/battle/foe_closeup.cpp   # the camera close on one monster (docs/gameplay/41 §5b)
    ${L_GAME}/systems/battle/battle_shots.cpp   # the camera behind the hero while he shoots (docs/gameplay/41 §5)
    ${L_GAME}/systems/battle/battle_system/battle_system_shots.cpp
    ${L_GAME}/systems/battle/hero_approach.cpp   # a close weapon jumps to its monster (docs/gameplay/41 §4)
    ${L_GAME}/systems/battle/blow_queue.cpp      # a hit shows as it touches (docs/gameplay/42 §6.1)
    ${L_GAME}/systems/battle/battle_places.cpp ${L_GAME}/systems/battle/battle_music.cpp ${L_GAME}/systems/battle/hero_voice.cpp ${L_GAME}/systems/tower/climb_start.cpp ${L_GAME}/systems/battle/battle_materials.cpp ${L_GAME}/systems/battle/boss_show.cpp ${L_GAME}/systems/battle/ultimate_show.cpp ${L_GAME}/systems/battle/battle_system/battle_system_ultimate.cpp ${L_GAME}/systems/battle/dodge_game.cpp ${L_GAME}/systems/battle/dodge_game_ui.cpp ${L_GAME}/systems/battle/battle_system/battle_system_dodge.cpp   # where a fight is, what it sounds like (docs/gameplay/42 §4, §9)
    ${L_GAME}/systems/battle/battle_system/battle_system_scene.cpp ${L_GAME}/systems/battle/battle_system/battle_system_boss.cpp
    ${L_GAME}/systems/battle/battle_system/battle_system_approach.cpp
    ${L_GAME}/systems/battle/battle_system/battle_system_blow.cpp
    ${L_GAME}/systems/battle/skill_picker.cpp   # the battle's skill picker: the weapon's moves (Q37)
    ${L_GAME}/systems/ui/fp_pad.cpp     # the first-person view's arrows on the screen, its own object (docs/gameplay/29 §1)
    ${L_GAME}/systems/floor/hero_mover.cpp   # walking by the player's input: held arrows, click-to-move, its own object
    # the systems cGame is made of (docs/project/14 §9): each its own object, handed its data
    ${L_GAME}/systems/art/game_art.cpp
    ${L_GAME}/systems/hero/hero_progress.cpp
    ${L_GAME}/systems/floor/floor_rules.cpp
    ${L_GAME}/systems/battle/battle_system.cpp
    ${L_GAME}/systems/floor/walk_view3d.cpp ${L_GAME}/systems/floor/walk_hero3d.cpp
    ${L_GAME}/systems/floor/walk_friend.cpp   # who climbs along (docs/gameplay/49 §6.4)
    ${L_GAME}/systems/battle/battle_friend.cpp
    ${L_GAME}/systems/town/town_plan.cpp ${L_GAME}/systems/town/town_camera.cpp ${L_GAME}/systems/town/town_view.cpp ${L_GAME}/systems/town/town_people.cpp ${L_GAME}/systems/town/town_walk_map.cpp ${L_GAME}/systems/town/town_folk.cpp ${L_GAME}/systems/town/town_crowd.cpp ${L_GAME}/systems/town/town_favors.cpp ${L_GAME}/systems/town/town_cast.cpp ${L_GAME}/systems/town/town_labels.cpp ${L_GAME}/systems/town/job_play.cpp ${L_GAME}/systems/town/job_play_mine.cpp ${L_GAME}/systems/town/job_play_hunt.cpp ${L_GAME}/systems/town/job_moment.cpp ${L_GAME}/systems/ui/tilt_sense.cpp ${L_GAME}/systems/town/job_view.cpp ${L_GAME}/systems/town/town_work_book.cpp ${L_GAME}/systems/town/town_work.cpp ${L_GAME}/systems/town/town_trial.cpp ${L_GAME}/systems/town/town_bonds.cpp ${L_GAME}/core/game_work.cpp ${L_GAME}/core/game_bonds.cpp ${L_GAME}/systems/ui/game_ui_system/tower_quests.cpp   # the 3D town (docs/gameplay/39)
    ${L_GAME}/systems/cinema/scene_book.cpp ${L_GAME}/systems/cinema/scene_player.cpp ${L_GAME}/systems/cinema/scene_camera.cpp ${L_GAME}/systems/cinema/scene_cast.cpp ${L_GAME}/systems/cinema/cinema_system.cpp   # the story's cinematics (docs/gameplay/48)
    ${L_GAME}/core/game_cinema.cpp   # the game feeds them and answers
    ${L_GAME}/systems/story/story_system.cpp
    ${L_GAME}/systems/ui/file_gate.cpp
    ${L_GAME}/systems/ui/graphics_level.cpp
    ${L_GAME}/systems/ui/title_song.cpp ${L_GAME}/core/game_song.cpp   # the title's song (docs/gameplay/52)
    ${L_GAME}/systems/ui/game_ui_system.cpp   # the screens: game_ui_system/*_ui.cpp
    ${L_GAME}/systems/ui/game_ui_system/battle_ui.cpp ${L_GAME}/systems/ui/game_ui_system/battle_ui_controls.cpp
    ${L_GAME}/systems/ui/game_ui_system/event_log.cpp ${L_GAME}/systems/ui/game_ui_system/item_detail_ui.cpp
    ${L_GAME}/systems/ui/game_ui_system/main_screen.cpp ${L_GAME}/systems/ui/game_ui_system/new_run_ui.cpp
    ${L_GAME}/systems/ui/game_ui_system/player_menu.cpp ${L_GAME}/systems/ui/game_ui_system/player_menu_ui.cpp
    ${L_GAME}/systems/ui/game_ui_system/save_load_ui.cpp ${L_GAME}/systems/ui/game_ui_system/screens_ui.cpp
    ${L_GAME}/systems/ui/game_ui_system/store.cpp ${L_GAME}/systems/ui/game_ui_system/system_page_ui.cpp
    ${L_GAME}/systems/ui/game_ui_system/title.cpp ${L_GAME}/systems/ui/game_ui_system/title_ui.cpp
    ${L_GAME}/systems/ui/game_ui_system/touch_play_ui.cpp
    ${L_GAME}/systems/art/previews.cpp
    ${L_GAME}/systems/battle/battle_system/battle_system_info.cpp
    ${L_GAME}/systems/ui/overlays.cpp
    ${L_GAME}/systems/battle/battle_system/battle_system_3d.cpp
    ${L_GAME}/systems/battle/battle_system/battle_system_actors.cpp   # its 3D fighters
    ${L_GAME}/systems/battle/battle_system/battle_system_foes.cpp
    ${L_GAME}/systems/battle/battle_system/battle_system_fx.cpp
    ${L_GAME}/systems/battle/battle_system/battle_system_gauntlet.cpp
    ${L_GAME}/systems/battle/battle_system/battle_system_hero.cpp
    ${L_GAME}/systems/battle/battle_system/battle_system_moment.cpp
    ${L_GAME}/systems/battle/battle_system/battle_system_rig.cpp
    ${L_GAME}/systems/battle/battle_system/battle_system_play.cpp
    ${L_GAME}/systems/battle/battle_system/battle_system_finger.cpp
    ${L_GAME}/systems/battle/battle_system/battle_system_skills.cpp
    ${L_GAME}/systems/battle/battle_system/battle_system_magic.cpp   # the magic in a battle: the spellbook, spells, poison (docs/gameplay/33)
    ${L_GAME}/systems/battle/battle_system/battle_system_commands.cpp   # the command menu in the fight (docs/gameplay/41)
    ${L_GAME}/systems/battle/battle_system/battle_system_auto.cpp   # auto-play in a battle: what it sees, its commands (docs/gameplay/34 §3)
    ${L_GAME}/systems/auto/auto_pilot.cpp ${L_GAME}/systems/auto/auto_pilot/auto_pilot_command.cpp ${L_GAME}/systems/auto/auto_pilot/auto_profile.cpp
    ${L_GAME}/systems/auto/auto_pilot/auto_pilot_walk.cpp ${L_GAME}/systems/auto/auto_pilot/auto_pilot_result.cpp
    ${L_GAME}/systems/auto/auto_panel.cpp ${L_GAME}/systems/auto/auto_launch.cpp   # auto-play, its panel, its offscreen runs (docs/gameplay/34)
    ${L_GAME}/systems/auto/run_record.cpp ${L_GAME}/systems/auto/run_replay.cpp ${L_GAME}/systems/auto/monster_tuner.cpp   # its record, a replay, the tuning pause (34 §6)
    ${L_GAME}/systems/auto/replay_browser.cpp   # the runs to play back (34 §6.5)
    ${L_GAME}/systems/auto/run_progress.cpp   # a run's simple log, followed live by the battle editor (34 §6.6)
    ${L_GAME}/systems/auto/run_states.cpp   # a run's saved states, where a replay's jump starts (34 §6.7)
    ${L_GAME}/core/game_auto.cpp   # the game feeds auto-play and carries out its commands
    ${L_GAME}/core/game_parts.cpp   # makes the systems cGame holds by pointer
    ${L_GAME}/core/game_quick_kill.cpp   # a far weaker monster cut down on the map (docs/gameplay/58)
    ${L_GAME}/core/game_memory.cpp   # what it lets go of, the dialog when memory is full (docs/engine/33)
    ${L_GAME}/core/game_calls.cpp   # the calls cGame hands to them
    ${L_GAME}/core/game_states.cpp   # a saved state made and restored, and checked (34 §6.7)
    ${L_GAME}/systems/story/story_system/story_missions.cpp
    ${L_GAME}/systems/story/story_system/story_system_items.cpp
    ${L_GAME}/systems/story/story_system/story_system_tower.cpp
    ${L_GAME}/systems/story/story_system/story_talk.cpp
    ${L_GAME}/systems/story/story_system/story_trial.cpp
    ${L_GAME}/systems/story/story_system/story_village.cpp
    ${L_GAME}/systems/floor/walk_view3d/walk_view3d_draw.cpp
    ${L_GAME}/systems/floor/walk_view3d/walk_view3d_fog.cpp
    ${L_GAME}/systems/floor/walk_view3d/walk_view3d_objects.cpp
    ${L_GAME}/systems/floor/walk_view3d/walk_view3d_scenery.cpp
    ${L_GAME}/systems/floor/floor_scenery.cpp ${L_GAME}/systems/floor/floor_props.cpp ${L_GAME}/systems/art/real_look.cpp ${L_GAME}/systems/floor/wall_growth.cpp ${L_GAME}/systems/floor/floor_heat.cpp ${L_GAME}/systems/floor/floor_air.cpp ${L_GAME}/core/map_objects/monster_mood.cpp   # pools, nooks, item boxes, moods (docs/gameplay/44)
    ${L_GAME}/systems/floor/floor_rules_behaviors.cpp
    ${L_GAME}/systems/floor/floor_rules_scenario.cpp
    ${L_GAME}/systems/floor/floor_rules_chests.cpp   # the locked chests a boss reveals (data/chests.json, Q32)
    ${L_GAME}/systems/floor/chest_book.cpp ${L_GAME}/systems/ui/announce.cpp   # the chests' data and rules, no game
    ${L_GAME}/systems/ui/store_build.cpp   # weapons the store builds from a material (store.json "build")
    ${L_GAME}/systems/story/run_state.cpp ${L_GAME}/systems/tower/floor_table.cpp
    ${L_GAME}/systems/plays/weapon_play.cpp   # data/weapon_play.json (docs/gameplay/07 §5.6)
    ${L_GAME}/systems/tower/memory_echo.cpp   # remembered monsters (docs/gameplay/49 §6.4)
    ${L_GAME}/systems/tower/monster_level.cpp   # monsters that follow a strong hero (docs/gameplay/49 §6.2)
    ${L_GAME}/systems/tower/tower_run.cpp   # data/tower_run.json: stamina, chapters, a climb's score (docs/gameplay/27 §3)
    ${L_GAME}/systems/plays/circle_symbols.cpp   # data/circle_symbols.json: the staff's circles as symbols (docs/gameplay/22 §5.1)
    ${L_GAME}/systems/plays/combo_play.cpp    # Battle v3 point play (docs/gameplay/07 §4, §5.1)
    ${L_GAME}/systems/battle/battle_party.cpp  # 1-3 monsters: targeting, the battle event log (docs/gameplay/13 §4.6)
    ${L_GAME}/systems/battle/battle_rules.cpp  # looks, monster events, moves, the pace, break (docs/gameplay/13)
    ${L_GAME}/systems/plays/touch_play.cpp    # each weapon's own play, a move's, a special guard's (docs/gameplay/15 §3.3, 16)
    ${L_GAME}/systems/plays/touch_play/touch_play_json.cpp
    ${L_GAME}/systems/plays/hint_bar.cpp      # the twin daggers' bar (docs/gameplay/54)
    ${L_GAME}/systems/plays/cue_track.cpp     # the reusable blocks of docs/gameplay/16 §2: cues, drawn shapes, skills
    ${L_GAME}/systems/plays/gesture.cpp
    ${L_GAME}/systems/plays/key_finger.cpp    # the plays by keys or a gamepad (docs/gameplay/46 §3)
    ${L_GAME}/systems/battle/special_moves.cpp
    ${L_GAME}/systems/floor/mini_game.cpp     # reward events, data/minigames.json (docs/gameplay/07 phase 6)
    ${L_GAME}/systems/hero/card_collection.cpp   # monster cards (docs/gameplay/07 §3)
    ${L_GAME}/systems/story/event_files.cpp   # one JSON file an event (docs/gameplay/event_editor/09)
    ${L_GAME}/systems/story/story_actions.cpp ${L_GAME}/systems/story/talk_system.cpp   # NPCs and their events (docs/gameplay/event_editor/08)
    compat/renderer.h)
toms_target_defaults(toms_core)
# compat/renderer.h: `Renderer` = the bgfx renderer (see the header).
target_include_directories(toms_core BEFORE PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/compat)
target_include_directories(toms_core PUBLIC
    ${L_GAME} ${L_GAME}/core ${L_GAME}/core/names ${L_GAME}/core/state ${L_GAME}/nodes
    ${L_GAME}/systems/battle ${L_GAME}/systems/plays ${L_GAME}/systems/hero ${L_GAME}/systems/floor ${L_GAME}/systems/art   # systems/, by kind
    ${L_GAME}/systems/story ${L_GAME}/systems/tower ${L_GAME}/systems/dungeon ${L_GAME}/systems/ui ${L_GAME}/systems/auto ${L_GAME}/systems/actors ${L_GAME}/systems/town ${L_GAME}/systems/cinema
    ${L_GAME}/save ${L_GAME}/ui ${L_GAME}/audio
    ${L_ENGINE}
    ${TOMS_THIRD_PARTY_DIR}/stb ${TOMS_THIRD_PARTY_DIR}/json ${TOMS_THIRD_PARTY_DIR}/miniaudio
    ${TOMS_THIRD_PARTY_DIR}             # <tweeny/easing.h> (anim/anim_clip.cpp)
    ${TOMS_SRC_DIR}/engine/src)          # bgfx_renderer.h (through compat/renderer.h), no bgfx headers
# Only ImGui is linked here; bgfx itself stays out of the core code's compile settings.
target_link_libraries(toms_core PUBLIC toms_engine toms_imgui glm::glm)
toms_shared_pch(toms_core)
target_link_libraries(toms_core PUBLIC toms_sqlite)    # auto-play's play record (run_record.cpp; docs/gameplay/34 §6)
if(WIN32)
    target_link_libraries(toms_core PRIVATE ole32 shell32 uuid   # the replay browser's folder dialog (replay_browser.cpp)
                          winhttp ws2_32 crypt32 bcrypt)   # the cloud saves (cloud/cloud_platform_win.cpp)
endif()
set_target_properties(toms_core PROPERTIES FOLDER "toms")
# ---- toms_game_host: GameSession, shared by the SDL game and the Qt editor ----
add_library(toms_game_host STATIC src/game_session.h
            src/game_session/session_start.cpp src/game_session/session_downloads.cpp src/game_session/session_frame.cpp
            src/game_session/session_keys.cpp src/game_session/session_controls.cpp src/game_session/session_pointer.cpp src/game_session/session_render.cpp
            src/game_ui.h src/game_ui.cpp src/game_ui/ui_model.h src/game_ui/ui_model_battle.cpp src/game_ui/ui_model_menus.cpp
            src/title_scene.h src/title_scene.cpp
            src/battle_stage.h src/battle_stage.cpp src/battle_stage/stage_scenery.cpp
            src/battle_stage/stage_models.h src/battle_stage/stage_models.cpp src/game_session/session_memory.cpp src/floor_mesh.h src/floor_mesh.cpp src/floor_shore.h src/floor_shore.cpp
            src/floor_glb.h src/floor_glb.cpp src/floor_relief.h src/floor_relief.cpp src/floor_boards.h src/floor_boards.cpp src/battle_stage/stage_look.h src/battle_stage/stage_look.cpp
            src/ground_mesh.h src/ground_mesh.cpp src/grass_field.h src/grass_field.cpp
            src/tree_field.h src/tree_field.cpp)
toms_target_defaults(toms_game_host)
target_include_directories(toms_game_host PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(toms_game_host PUBLIC toms_core toms_bgfx)
toms_shared_pch(toms_game_host)
if(EMSCRIPTEN)
    # The browser build packs assets/ and data/ into toms_game.data, mounted at /assets and /data.
    target_compile_definitions(toms_game_host PRIVATE TOMS_DEFAULT_ASSET_DIR="/assets")
elseif(ANDROID)
    # The APK carries the repo's assets/ as its assets root; vfs.h maps "assets/media/..." to the entry
    # "media/..." (and "assets/media/../data/..." to "data/...").
    target_compile_definitions(toms_game_host PRIVATE TOMS_DEFAULT_ASSET_DIR="assets/media")
else()
    target_compile_definitions(toms_game_host PRIVATE TOMS_DEFAULT_ASSET_DIR="${TOMS_ASSET_DIR}")
endif()
set_target_properties(toms_game_host PROPERTIES FOLDER "toms")

set(_toms_game_sources src/main_sdl.cpp
    src/main_sdl/launch_args.h src/main_sdl/launch_args.cpp src/main_sdl/app.h src/main_sdl/app_start.cpp
    src/main_sdl/app_frame.cpp src/main_sdl/app_input.cpp src/main_sdl/app_gamepad.cpp src/main_sdl/app_tilt.cpp src/main_sdl/app_run_options.cpp
    src/main_sdl/perf_run.h src/main_sdl/perf_run.cpp src/main_sdl/run_video.h src/main_sdl/run_video.cpp   # --perf-record (docs/engine/35)
    src/main_sdl/developer_run.h src/main_sdl/developer_run.cpp   # a run from Visual Studio or a local web page (docs/gameplay/49 Q313)
    src/leak_check.h src/leak_check.cpp       # Windows Debug: memory still allocated at exit (docs/engine/15_LEAK_CHECK.md)
    src/crash_report.h src/crash_report.cpp)  # Windows: a crash's call stack into the log (elsewhere both are empty)

# ---- toms_game: SDL3 + bgfx, what ships (no Qt). Desktop: toms_game.exe. Web: toms_game.html ----
if(ANDROID)
    # SDLActivity loads libmain.so and calls SDL_main (main() renamed by SDL_main.h). SDL3 is static, so
    # its JNI code lives in this library too; keep JNI_OnLoad (it registers SDL's native methods).
    add_library(toms_game SHARED ${_toms_game_sources})
    set_target_properties(toms_game PROPERTIES OUTPUT_NAME main)
    target_link_options(toms_game PRIVATE "-Wl,--undefined=JNI_OnLoad" "-Wl,-z,max-page-size=16384")
else()
    add_executable(toms_game ${_toms_game_sources})
endif()
toms_target_defaults(toms_game)
target_link_libraries(toms_game PRIVATE toms_game_host ${TOMS_SDL3_TARGET})
set_target_properties(toms_game PROPERTIES
    FOLDER "toms"
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT toms_game)

# Shipping: a normal Windows app (no console window when double-clicked). main() stays the entry
# point (SDL_MAIN_HANDLED), so the linker is told to start there. Errors still show as popups;
# the log goes to log/toms.log next to the exe.
option(TOMS_WINDOWED_EXE "Build toms_game.exe without a console window (the shipping preset sets this)" OFF)
if(MSVC AND TOMS_WINDOWED_EXE)
    set_target_properties(toms_game PROPERTIES WIN32_EXECUTABLE ON)
    target_link_options(toms_game PRIVATE /ENTRY:mainCRTStartup)
endif()

if(EMSCRIPTEN)
    # The atlas pages as WebP, quality 90 (the owner, 2026-11-23: 17.5 MB of PNG -> 3.8 MB): converted here into the
    # build folder and packed at the PNGs' place (assets/atlas/*.webp); the PNGs are left out. The game reads "x.png"
    # as "x.webp" (vfs.h f_VfsWebpTwin, image_decode.cpp). The repo keeps only the PNGs; the desktop never sees WebP.
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    # The packed pictures and models are the same in the single-threaded and the multithreaded build: both keep them in
    # Build/web-shared, so the second finds them made (docs/project/17_BUILD_SPEED.md). Each build has its own stamps:
    # a shared one, touched by one build, would link the other again.
    set(TOMS_WEB_SHARED_DIR "${CMAKE_SOURCE_DIR}/Build/web-shared" CACHE PATH "The packed pictures and models every web build shares")
    set(_webp_dir "${TOMS_WEB_SHARED_DIR}/atlas")
    set(_webp_stamp "${CMAKE_BINARY_DIR}/web_pack/atlas.stamp")
    set(_webp_tool "${CMAKE_SOURCE_DIR}/tools/web/pack_webp.py")
    file(GLOB _atlas_pngs CONFIGURE_DEPENDS "${TOMS_ASSET_DIR}/atlas/*.png")
    add_custom_command(OUTPUT "${_webp_stamp}"
        COMMAND Python3::Interpreter "${_webp_tool}" "${TOMS_ASSET_DIR}/atlas" "${_webp_dir}" --quality 90
                --skip "brawler*" --stamp "${_webp_stamp}"
        DEPENDS ${_atlas_pngs} "${_webp_tool}"
        COMMENT "Atlas pages to WebP for the web package"
        VERBATIM)
    add_custom_target(toms_web_webp DEPENDS "${_webp_stamp}")
    set_target_properties(toms_web_webp PROPERTIES FOLDER "toms")
    add_dependencies(toms_game toms_web_webp)
    # The host's texturec (cmake/TomsPrerequisites.cmake) makes the ASTC copies; none: WebP only (docs/engine/32 §6)
    set(_host_texturec "")
    if(TOMS_HOST_TEXTUREC AND EXISTS "${TOMS_HOST_TEXTUREC}")
        set(_host_texturec --texturec "${TOMS_HOST_TEXTUREC}")
    endif()
    # The 3D models packed, in three qualities (tools/web/pack_glb.py, web_parts.json; docs/engine/32 §6).
    set(_glb_dir "${TOMS_WEB_SHARED_DIR}/models")
    set(_glb_stamp "${CMAKE_BINARY_DIR}/web_pack/models.stamp")
    set(_glb_tool "${CMAKE_SOURCE_DIR}/tools/web/pack_glb.py")
    file(GLOB _model_glbs CONFIGURE_DEPENDS "${TOMS_ASSET_DIR}/actors3d/*.glb" "${TOMS_ASSET_DIR}/town/*.glb" "${TOMS_ASSET_DIR}/battle3d/*/*.glb")
    add_custom_command(OUTPUT "${_glb_stamp}"
        COMMAND Python3::Interpreter "${_glb_tool}" "${TOMS_ASSET_DIR}" "${_glb_dir}" --stamp "${_glb_stamp}"
                --astc-cache "${TOMS_WEB_SHARED_DIR}/astc_models" ${_host_texturec}
        DEPENDS ${_model_glbs} "${_glb_tool}" "${CMAKE_SOURCE_DIR}/tools/web/pictures.py" "${CMAKE_SOURCE_DIR}/tools/web/web_parts.json"
        COMMENT "The 3D models packed for the web package (about a minute the first time)"
        VERBATIM)
    # Only the core goes into toms_game.data; every other file is downloaded when the game first needs it (the owner,
    # 2026-11-30; docs/engine/26_WEB_DOWNLOAD_ON_DEMAND.md). tools/web/file_plan.py sorts them (tools/web/web_parts.json):
    # the core laid out in web_pack/core/{media,data} (packed below), the rest copied to bin/assets/ (the server's copy,
    # fetched as assets/<path>?h=<md5>), and their list bin/web_files.json (also in the core, as /assets/web_files.json).
    set(_core_dir "${CMAKE_BINARY_DIR}/web_pack/core")
    set(_plan_stamp "${CMAKE_BINARY_DIR}/web_pack/core.stamp")
    set(_plan_tool "${CMAKE_SOURCE_DIR}/tools/web/file_plan.py")
    file(GLOB_RECURSE _web_content CONFIGURE_DEPENDS "${TOMS_DATA_DIR}/*" "${TOMS_ASSET_DIR}/*")
    list(FILTER _web_content EXCLUDE REGEX "/(fonts|env)/")
    add_custom_command(OUTPUT "${_plan_stamp}"
        COMMAND Python3::Interpreter "${_plan_tool}" --media "${TOMS_ASSET_DIR}" --data "${TOMS_DATA_DIR}"
                --webp "${_webp_dir}" --glb "${_glb_dir}" --out "${CMAKE_BINARY_DIR}/bin" --core "${_core_dir}" --stamp "${_plan_stamp}"
                --astc-cache "${TOMS_WEB_SHARED_DIR}/astc" ${_host_texturec}
        DEPENDS "${_webp_stamp}" "${_glb_stamp}" "${_plan_tool}" "${CMAKE_SOURCE_DIR}/tools/web/pictures.py" "${CMAKE_SOURCE_DIR}/tools/web/web_parts.json" ${_web_content}
        COMMENT "The web's core package and its downloaded files (tools/web/file_plan.py; the first time it also encodes the atlas pages, a minute or two)"
        USES_TERMINAL   # its progress shows while it runs (Ninja otherwise holds a command's output until it ends)
        VERBATIM)
    add_custom_target(toms_web_files DEPENDS "${_plan_stamp}")
    set_target_properties(toms_web_files PROPERTIES FOLDER "toms")
    add_dependencies(toms_web_files toms_web_webp)
    add_dependencies(toms_game toms_web_files)
    set(_shell ${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html)
    # Output: bin/toms_game.html + .js + .wasm + .data (the preset's .js suffix is overridden here).
    set_target_properties(toms_game PROPERTIES SUFFIX ".html" LINK_DEPENDS "${_shell}")
    set_property(TARGET toms_game APPEND PROPERTY LINK_DEPENDS "${_webp_stamp}" "${_plan_stamp}")
    target_link_options(toms_game PRIVATE
        "--shell-file=${_shell}"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sFORCE_FILESYSTEM=1" "-lidbfs.js"                    # saves: IDBFS at /save; downloads kept at /dlcache
        "-sFETCH=1"                                            # the downloads (src/core/engine/downloads.cpp WebSource)
        "-sEXPORTED_RUNTIME_METHODS=['ccall','cwrap','FS','UTF8ToString','stringToNewUTF8']"
        "-sEXPORTED_FUNCTIONS=['_main','_malloc','_free']"
        "-sSTACK_SIZE=1048576"
        # The core (above): the data, the UI documents and their pictures, what the title and the main screen show,
        # the atlas pages as WebP. Never on the web (web_parts.json "exclude"): the fonts (the browser draws the text,
        # src/engine/src/rml_canvas_font.*), env/ (only the glTF viewer), the brawler showcase, the city title model.
        "--preload-file=${_core_dir}/media@/assets"
        "--preload-file=${_core_dir}/data@/data"
        # the package compressed (LZ4, unpacked file by file as the game reads them): the clips' and data's text shrinks
        # a lot; pictures and sound are already compressed (the owner, 2026-11-23: "the data file is too large")
        "-sLZ4=1")
    # The multithreaded web build (preset web-release-mt-windows, docs/engine/02_THREADS.md): Web Workers
    # started before main(), so the job system never has to wait for one to be created. One spare
    # beyond the job system's 4 for anything else that starts a thread.
    if(TOMS_WEB_WEBGPU)   # WebGPU's start-up waits for the browser's adapter and device: Asyncify lets main() wait
        # Only the functions on that wait's path (web/asyncify_only.txt), not every function that might pause: bgfx
        # reaches its renderer through a function-pointer table, and without the list Asyncify rewrote most of the game
        # (the owner, 2026-12-03: the link went from ~17 s to ~55 s, the wasm from 7.1 to 10-11 MB). The list has
        # wildcards so it holds whether the compiler inlines a step or not. A pause anywhere else crashes the page:
        # nothing else may wait (SDL's own sleeping is off, main_sdl.cpp; no fsync on the web, save_system.cpp).
        # web.smoke starts WebGPU and saves, so a broken list fails it.
        set(_asyncify_only "${CMAKE_CURRENT_SOURCE_DIR}/web/asyncify_only.txt")
        target_link_options(toms_game PRIVATE "-sASYNCIFY=1" "-sASYNCIFY_STACK_SIZE=65536"
            "-sASYNCIFY_ONLY=@${_asyncify_only}")
        set_property(TARGET toms_game APPEND PROPERTY LINK_DEPENDS "${_asyncify_only}")
    endif()
    option(TOMS_WEB_THREADS "Web build with WebAssembly threads (set by the -mt presets, together with -pthread)" OFF)
    if(TOMS_WEB_THREADS)
        target_link_options(toms_game PRIVATE "-sPTHREAD_POOL_SIZE=5")
        target_compile_definitions(toms_engine PRIVATE TOMS_WEB_THREAD_POOL=4)   # job_system.cpp
    endif()
    # (A content change re-runs file_plan.py, whose stamp re-links: the .data bundle never goes stale.)
endif()

# Android needs the audio and log system libraries: miniaudio's Android backends (OpenSL ES, and AAudio
# when the device has it) need OpenSLES, and log.h's __android_log_print needs log. Guarded by TARGET so a
# renamed target cannot break configure, and inert everywhere else.
if(ANDROID)
    foreach(_toms_android_target toms_game toms_core)
        if(TARGET ${_toms_android_target})
            target_link_libraries(${_toms_android_target} PRIVATE OpenSLES log)
        endif()
    endforeach()
    # bgfx's OpenGL ES backend creates its context with EGL (bgfx.cmake links GLESv2 but not EGL)
    target_link_libraries(toms_game PRIVATE EGL android)
endif()
