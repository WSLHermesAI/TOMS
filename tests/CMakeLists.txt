# tests/ -- everything CTest runs (docs/project/08_TESTS.md).
#
#   unit   the core game code's own *_test.cpp programs (next to the code they test, in src/core).
#          Pure logic plus checks on the shipped data; no window, no GPU. Seconds.
#   smoke  the real toms_game: a scripted scene, a screenshot, compared with a reference image in
#          tests/golden/. Needs a GPU and opens a window for a second or two.
#   web    tools/web_smoke_test.mjs in headless Chrome: the single- and multithreaded web builds and
#          the packaged page (skipped when a build, Node 22+ or Chrome is missing).
#
#   ctest --preset windows-release            all of them
#   ctest --preset windows-release -L unit    one label only
# Visual Studio: Test > Test Explorer lists every test (CMake presets feed it).

# ---- unit tests -------------------------------------------------------------------------------
# Each test is one .cpp with its own main(). They are all built into ONE program, toms_tests
# (main is renamed to toms_test_<name> per file, a generated driver picks one by name), so the
# IDE's target list has one entry instead of thirty; CTest still runs each test on its own:
#   toms_tests <name>     run one (e.g. toms_tests save_test)
#   toms_tests --list     the names
#   toms_tests --all      every test in turn
# Types and helpers a test defines for itself go in an anonymous namespace: linked together, two
# same-named classes would silently replace one another. Data files are read as "data/...",
# relative to the working directory -- the old project's layout -- so they run in assets/.
set(_core "${TOMS_CORE_SRC}")
set(TOMS_UNIT_TESTS
    engine/anim_clip_test           engine/particle_fx_test        engine/gltf_model_test       engine/mesh_refine_test  engine/gltf_lod_test       engine/gltf_pick_test   engine/gltf_clip_import_test
    engine/anim_skin_test           engine/sprite_mesh_test        engine/anim_character_test
    engine/anim_lattice_test        engine/anim_fx_test            engine/anim_set_test
    engine/gltf_anim_texture_test   engine/gltf_physics_test       engine/gltf_environment_test
    engine/ocean_sim_test
    engine/condition_eval_test      engine/encounter_resolve_test  engine/entity_status_test
    engine/job_system_test
    engine/event_bus_test           engine/log_test                engine/node_test
    engine/node_transform_test      engine/object_test             engine/power_bar_test
    engine/state_machine_test
    engine/resource_test            engine/render_object_test      engine/render_mesh_test
    engine/safe_timer_test          engine/tween_test              engine/timed_hits_test
    engine/canvas_test              engine/image_decode_test
    engine/md5_test                 engine/downloads_test   # the web's downloads (docs/engine/26)
    engine/glyph_atlas_test   # the web's text textures (docs/gameplay/01 Fonts)
    engine/memory_keeper_test   # when unused things are let go (docs/engine/33)
    engine/perf_record_test   # a run's performance file, what was loaded and let go (docs/engine/35)
    engine/perf_window_test   # the performance checker's window (docs/engine/25)
    game/core/atlas_sprites_test   game/core/res_keys_test   game/core/fog_seen_test   game/core/view_cull_test
    game/save/save_test   game/save/save_store_test   game/save/graphics_options_test
    engine/sha256_test   game/cloud/cloud_save_test   game/cloud/cloud_platform_test   # the saves in the player's Google Drive (docs/gameplay/59)
    game/systems/story/cycle_system_test     game/systems/story/ending_system_test
    game/systems/hero/equipment_actives_test game/systems/hero/equipment_test    game/systems/tower/floor_table_test
    game/systems/dungeon/maze_maker_test   game/systems/dungeon/maze_filler_test   game/systems/dungeon/dungeon_run_test   game/systems/dungeon/wall_outline_test
    game/systems/floor/footprint_test   game/systems/floor/run_away_test   game/systems/floor/quick_kill_test   game/systems/floor/walk_camera_test   game/systems/floor/door_gate_test   game/systems/hero/item_said_test   game/systems/hero/attribute_guide_test   game/systems/ui/mini_map_test   game/systems/ui/controls_test   game/systems/ui/weapon_info_test   game/systems/plays/magic_knife_test   game/systems/actors/actor3d_test   game/systems/ui/gameplay_debug_test   game/systems/ui/fp_pad_test   game/systems/floor/hero_mover_test   game/systems/town/town_test   game/systems/town/town_folk_test   game/systems/town/town_work_test   game/systems/town/town_bonds_test   game/systems/ui/overlays_test   game/systems/battle/attack_moment_test   game/systems/battle/attack_tempo_test   game/systems/battle/foe_wind_up_test   game/nodes/game_node_test   game/nodes/main_screen_node_test   game/nodes/battle_node_test   game/nodes/stage_node_test   game/systems/hero/inventory_objects_test   game/systems/battle/combat_system_test   game/systems/battle/damage_formula_test   game/systems/battle/magic_book_test   game/systems/battle/battle_commands_test   game/systems/battle/battle_shots_test   game/systems/battle/foe_closeup_test   game/systems/battle/defend_stance_test   game/systems/battle/foe_traits_test   game/systems/cinema/scene_player_test   game/systems/battle/blow_queue_test   game/systems/battle/battle_places_test   game/systems/battle/battle_music_test   game/systems/battle/hero_voice_test   game/systems/tower/climb_start_test   game/systems/battle/battle_materials_test   game/systems/battle/boss_show_test   game/systems/battle/ultimate_show_test   game/systems/battle/dodge_game_test   game/systems/battle/hero_approach_test   game/systems/battle/skill_picker_test   game/systems/floor/chest_book_test   game/systems/floor/floor_scenery_test   game/systems/floor/wall_growth_test   game/systems/floor/floor_air_test   game/systems/art/real_look_test   game/systems/ui/announce_test   game/systems/ui/store_build_test   game/systems/hero/level_table_test   game/systems/auto/auto_pilot_test   game/systems/auto/run_record_test   game/systems/auto/run_states_test   game/systems/auto/run_progress_test   game/systems/auto/monster_tuner_test   game/systems/auto/replay_browser_test     game/systems/hero/forge_system_test     game/systems/tower/hub_system_test
    game/systems/story/mission_test       game/systems/story/run_state_test        game/systems/hero/skill_system_test
    game/systems/ui/player_menu_test   game/systems/floor/stair_links_test  game/systems/floor/floor_index_test
    game/systems/story/story_controller_test   game/systems/story/event_files_test   game/systems/story/event_chain_test   game/systems/story/talk_system_test
    game/systems/plays/weapon_play_test   game/systems/hero/card_collection_test   game/systems/plays/combo_play_test   game/systems/floor/mini_game_test   game/systems/battle/battle_party_test   game/systems/battle/battle_rules_test   game/systems/plays/touch_play_test   game/systems/plays/key_finger_test   game/systems/plays/hint_bar_test   game/systems/plays/play_blocks_test   game/systems/plays/play_types_test   game/systems/plays/circle_symbols_test   game/systems/tower/tower_run_test   game/systems/tower/monster_level_test   game/systems/tower/memory_echo_test   game/systems/hero/weapon_upgrade_test
    game/systems/ui/title_song_test   # the title's song (docs/gameplay/52)
    game/ui/title_screen_test      game/ui/version_label_test   game/audio/audio_ogg_test)

get_filename_component(_data_parent "${TOMS_DATA_DIR}" DIRECTORY)
set(_sources "")
set(_decls "")
set(_table "")
foreach(_t IN LISTS TOMS_UNIT_TESTS)
    get_filename_component(_name "${_t}" NAME)
    set(_src "${_core}/${_t}.cpp")
    list(APPEND _sources "${_src}")
    set_source_files_properties("${_src}" PROPERTIES COMPILE_DEFINITIONS "main=toms_test_${_name}")
    string(APPEND _decls "int toms_test_${_name}();\n")
    string(APPEND _table "    {\"${_name}\", &toms_test_${_name}},\n")
    add_test(NAME unit.${_name} COMMAND toms_tests ${_name})
    set_tests_properties(unit.${_name} PROPERTIES WORKING_DIRECTORY "${_data_parent}" LABELS unit TIMEOUT 60)
endforeach()
set_property(SOURCE "${_core}/game/audio/audio_ogg_test.cpp" APPEND PROPERTY INCLUDE_DIRECTORIES
    "${TOMS_THIRD_PARTY_DIR}/stb" "${TOMS_THIRD_PARTY_DIR}/miniaudio" "${TOMS_THIRD_PARTY_DIR}/json")
set(_driver "${CMAKE_CURRENT_BINARY_DIR}/toms_tests_main.cpp")
file(CONFIGURE OUTPUT "${_driver}" CONTENT [=[
// Generated by tests/CMakeLists.txt: runs one of the unit tests built into toms_tests.
#include <cstdio>
#include <cstring>
@_decls@
namespace {
struct Test { const char* name; int (*run)(); };
const Test kTests[] = {
@_table@};
}  // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::strcmp(argv[1], "--list") == 0) {
        for (const Test& t : kTests) std::printf("%s\n", t.name);
        return 0;
    }
    if (argc == 2 && std::strcmp(argv[1], "--all") == 0) {
        int failed = 0;
        for (const Test& t : kTests) {
            const int rc = t.run();
            std::printf("[%s] %s\n", rc == 0 ? "ok" : "FAILED", t.name);
            failed += rc != 0;
        }
        std::printf("toms_tests: %d failed\n", failed);
        return failed ? 1 : 0;
    }
    if (argc == 2)
        for (const Test& t : kTests)
            if (std::strcmp(argv[1], t.name) == 0) return t.run();
    std::fprintf(stderr, "usage: toms_tests <name> | --list | --all   (run in assets/)\n");
    return 3;
}
]=] @ONLY)
add_executable(toms_tests "${_driver}" ${_sources})
toms_target_defaults(toms_tests)
target_link_libraries(toms_tests PRIVATE toms_core toms_physics)
toms_shared_pch(toms_tests)
if(MSVC)
    target_compile_options(toms_tests PRIVATE /wd4605)   # main=... is not in the precompiled header: right
endif()
set_target_properties(toms_tests PROPERTIES FOLDER "tests" RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/tests"
                      VS_DEBUGGER_WORKING_DIRECTORY "${_data_parent}")

# The game's UI font (a subset of Noto Sans CJK TC) holds every character the game's text uses: new text with a
# character not in it would show an empty box (tools/make_ui_font.py; fix: run it without --check).
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
    add_test(NAME data.ui_font_covers_text COMMAND Python3::Interpreter "${CMAKE_SOURCE_DIR}/tools/make_ui_font.py" --check)
    set_tests_properties(data.ui_font_covers_text PROPERTIES LABELS unit TIMEOUT 60 SKIP_RETURN_CODE 77)
    # No hard-coded name in the game's C++: every status, clip, battle event, ... by its constant in game_names.h
    # (the owner, 2026-11-26; docs/project/12_CPP_NAMING.md §7).
    add_test(NAME lint.game_names COMMAND Python3::Interpreter "${CMAKE_SOURCE_DIR}/tools/naming/check_names.py")
    set_tests_properties(lint.game_names PROPERTIES LABELS unit TIMEOUT 60)
    # No design resolution written in the code: canvas.h holds it (the owner, 2027-01-01; docs/gameplay/12_UI_LAYOUT.md §2.1)
    add_test(NAME lint.design_size COMMAND Python3::Interpreter "${CMAKE_SOURCE_DIR}/tools/naming/check_design_size.py")
    set_tests_properties(lint.design_size PROPERTIES LABELS unit TIMEOUT 60)
    # text_keys.h is text.json's (toms::<GROUP>_TEXT: every line of text by its key; run tools/make_text_keys.py after changing it)
    add_test(NAME data.text_keys_up_to_date COMMAND Python3::Interpreter "${CMAKE_SOURCE_DIR}/tools/make_text_keys.py" --check)
    set_tests_properties(data.text_keys_up_to_date PROPERTIES LABELS unit TIMEOUT 60)
    # the floors of Ten Years Later: ways 3 tiles wide, all reached, a key before its door (docs/gameplay/49 §5)
    add_test(NAME data.later_floors COMMAND Python3::Interpreter "${CMAKE_SOURCE_DIR}/tools/make_later_floors.py" --check)
    set_tests_properties(data.later_floors PROPERTIES LABELS unit TIMEOUT 60)
    # the game design wiki (docs/gdd/) is what the data gives now (run tools/gdd/make_gdd.py after changing the data)
    add_test(NAME data.gdd_up_to_date COMMAND Python3::Interpreter "${CMAKE_SOURCE_DIR}/tools/gdd/make_gdd.py" --check)
    set_tests_properties(data.gdd_up_to_date PROPERTIES LABELS unit TIMEOUT 120)
endif()

# ---- screenshot smoke tests -------------------------------------------------------------------
# The real game, a scripted scene (keys/clicks at given frames), a screenshot, compared with
# tests/golden/<name>.png. --fixed-dt makes every run identical (animations, battle bars, timers);
# real mouse/keyboard input is ignored in that mode. Tolerance = % of pixels allowed to differ
# (more than a small per-channel amount). The reference images come from Direct3D 11, where a run
# matches its reference exactly (0.000%); the other backends are compared with the same images at a
# looser limit (OpenGL differs on ~0.02% of pixels at edges). 0.1% is small enough to catch a changed
# HP bar (0.3% of the screen).
# After an intended visual change: TOMS_UPDATE_GOLDEN=1 ctest ... -L smoke  (then review the PNGs).
add_executable(image_diff tools/image_diff.cpp)
toms_target_defaults(image_diff)
target_include_directories(image_diff PRIVATE "${TOMS_THIRD_PARTY_DIR}/stb")
set_target_properties(image_diff PROPERTIES FOLDER "tests" RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/tests")

set(TOMS_GOLDEN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/golden")
function(toms_smoke_test name golden renderer tolerance)
    # The game's arguments travel as one "a|b|c" string; run_smoke.cmake splits it again.
    list(JOIN ARGN "|" _scene)
    # --skip-start-story: Enter on the title's New Game goes straight to stage 1, as when these references were made;
    # --design=default: the canvas they were made on (without it the canvas follows the window's shape, canvas.h). A
    # test that wants another canvas passes its own --design (or --window) after these: the last one wins.
    set(_args "--renderer=${renderer}|--fixed-dt=16|--skip-start-story|--design=default|${_scene}")
    add_test(NAME smoke.${name}
             COMMAND ${CMAKE_COMMAND}
                     -DGAME=$<TARGET_FILE:toms_game> -DDIFF=$<TARGET_FILE:image_diff>
                     -DNAME=${name} -DGOLDEN=${TOMS_GOLDEN_DIR}/${golden}.png
                     -DWORK=${CMAKE_BINARY_DIR}/test-run/${name} -DTOLERANCE=${tolerance}
                     "-DGAME_ARGS=${_args}"
                     -P ${CMAKE_CURRENT_SOURCE_DIR}/smoke/run_smoke.cmake)
    # One window at a time: the tests share the GPU and the screen.
    set_tests_properties(smoke.${name} PROPERTIES LABELS smoke RUN_SERIAL TRUE TIMEOUT 180)
endfunction()

#                name        reference   backend tolerance  scene
toms_smoke_test(title        title       d3d11   0.1  --frames=60)
# The title over the sea (in normal play the host takes the sea and the model in turns). No reference picture: the look is still being chosen.
add_test(NAME smoke.title_ocean COMMAND toms_game --title-scene=ocean --renderer=d3d11 --design=default --frames=20 --fixed-dt=33
         "--screenshot=${CMAKE_BINARY_DIR}/test-run/title_ocean.png")
set_tests_properties(smoke.title_ocean PROPERTIES LABELS smoke TIMEOUT 60 PASS_REGULAR_EXPRESSION "\\[title\\] the ocean")
toms_smoke_test(stage        stage       d3d11   0.1  --frames=120 --keys=enter@30)
# The battle on its 3D stage (docs/gameplay/21_BATTLE_3D.md): the moonlit ruins, the sky, the 2D fighters on their marks.
toms_smoke_test(battle_3d    battle_3d   d3d11   0.1  --frames=40 --battle-3d=on --scenario=${CMAKE_CURRENT_SOURCE_DIR}/scenarios/battle_3d)
# The player menu (docs/gameplay/03_PLAYER_MENU.md): one test per tab. --give hands the player items and gear
# when the title closes, so the grids, the gear comparison and the scrolling have something to show.
set(_pm_give "--give=potion_red,potion_red,gem_atk,gem_atk,scroll,exp_up,potion_blue,gem_def,key_yellow,key_blue,wand,twin_daggers,war_hammer,cloth_robe,guardian_plate,focus_talisman,gold:100")
toms_smoke_test(player_status player_status d3d11 0.1 --frames=130 --keys=enter@30,esc@80,down@100 ${_pm_give})
toms_smoke_test(player_gear   player_gear   d3d11 0.1 --frames=140 --keys=enter@30,esc@80,e@90,enter@100,right@110 ${_pm_give})
toms_smoke_test(player_items  player_items  d3d11 0.1 --frames=140 --keys=enter@30,i@80,down@95,down@100,down@105,down@110 ${_pm_give})
toms_smoke_test(player_events player_events d3d11 0.1 --frames=130 --keys=enter@30,esc@80,q@90,q@100)
toms_smoke_test(player_system player_system d3d11 0.1 --frames=150 --keys=enter@30,esc@80,q@90,down@100,down@104,down@108,down@112,enter@118)
# Locked stairs (Q7, stair_links.h): --stair-lock locks F01's stair up behind ev_common_whisper_old_song. stairs_locked walks
# the player to it (the padlock, and the hint on bumping it); stairs_unlock finishes the event (the dialog).
toms_smoke_test(stairs_locked stairs_locked d3d11 0.1 --frames=270 --keys=enter@30,up@60,right@66,right@72,right@78,right@84,right@90,up@96,up@102,up@108,up@114,up@120,up@126,right@132,right@138,right@144,right@150,right@156,right@162,up@168,up@174,up@180,up@186,up@192,up@198,left@204,left@210,left@216,down@222,down@228,down@234,down@240,right@246 --stair-lock=F01:ev_common_whisper_old_song)
toms_smoke_test(stairs_unlock stairs_unlock d3d11 0.1 --frames=120 --keys=enter@30 --stair-lock=F01:ev_common_whisper_old_song --events-done=ev_common_whisper_old_song)
# A key gate (docs/gameplay/event_editor/07_KEY_GATES.md): on F04 with the bell-carved key, the player walks to the bell gate,
# opens it (the key goes), walks into the bell-ringer's room and fires ev_bell_ringer_room (its chain is done up to it).
toms_smoke_test(bell_gate bell_gate d3d11 0.1 --frames=300 --keys=enter@30,down@60,down@66,down@72,down@78,down@84,down@90,down@96,down@102,right@108,right@114,right@120,right@126,right@132,right@138,up@144,up@150,right@156,right@162,down@168,right@174,down@180,right@186,right@192,right@198,up@204,up@210,right@216,right@222,down@228,down@234,down@240,right@246,down@252 --goto=F04 --give=key_bellward --events-done=ev_bell_cracked,ev_bell_ringer_key)
toms_smoke_test(dialogue     dialogue    d3d11   0.1  --frames=190 --keys=enter@30,esc@80,q@85,down@90,down@95,enter@110,enter@130)
# NPCs and their events (docs/gameplay/event_editor/08_NPC_DIALOGUE.md): on F02 the player steps onto the village elder. talk_menu: his
# two open topics, the menu with his name and greeting. talk_chain: "The Well at Night", "I'll climb down" (ATK +2), then
# Enter on his tile again: the well is done (listed for its after-dialogue) and it woke "The Missing Ledger".
toms_smoke_test(talk_menu    talk_menu   d3d11   0.1  --frames=110 --keys=enter@30,up@60,left@66,left@72 --goto=F02)
toms_smoke_test(talk_chain   talk_chain  d3d11   0.1  --frames=175 --keys=enter@30,up@60,left@66,left@72,down@90,enter@96,enter@115,enter@130,enter@150 --goto=F02)
# talk_trusted: the road, the well and the ledger bring elder_trust to 3, and the "varChanged" event ev_elder_trusted fires
# (its title as a notice). talk_repeat: with the story done and 100 gold, the repeatable potion trade ("once": false,
# maxTimes 3) is bought three times; the fourth talk no longer lists it.
# The stage editor's per-object settings (docs/gameplay/02_STAGE_EDITOR.md): tests/stage/objects.stage.json -- a tinted slime, a bat
# playing another clip, a villager drawn with another sprite at half opacity; picking up the potion fires its linked event.
toms_smoke_test(stage_objects stage_objects d3d11 0.1 --frames=100 --keys=enter@30,right@70
                "--goto=${CMAKE_CURRENT_SOURCE_DIR}/stage/objects.stage.json")
toms_smoke_test(talk_trusted talk_trusted d3d11  0.1  --frames=262 --keys=enter@30,up@60,left@66,left@72,enter@90,enter@105,enter@120,enter@135,enter@150,enter@165,enter@180,enter@195,enter@210,enter@225,enter@240 --goto=F02)
toms_smoke_test(talk_repeat  talk_repeat d3d11   0.1  --frames=232 --keys=enter@30,up@60,left@66,left@72,enter@90,enter@105,enter@120,enter@135,enter@150,enter@165,enter@180,enter@195,enter@210 --goto=F02 --give=gold:100
                --events-done=ev_elder_north_road,ev_elder_well_night,ev_elder_ledger,ev_elder_bell_rumour,ev_elder_last_wish)
# --battle-tuning=default: the bars move by the built-in values, not data/battle.json, so tuning the game never
# breaks this picture (W23). The player starts on F01's '@' and walks right into the bat (keys, not a click: bats
# roam, so a click-to-walk route ends beside it).
toms_smoke_test(battle       battle      d3d11   0.1  --frames=420 --keys=enter@30,right@100,right@106,right@112,right@118,right@124,right@130,right@136,right@142,enter@380 --battle-tuning=default)
toms_smoke_test(store        store       d3d11   0.1  --stage=stage02 --frames=150 --keys=enter@30,enter@60,enter@90,b@120)
# A node animation (tests/smoke/anim_preview.anim, anim_clip.h) over the map: nested transforms,
# rotation, easing, draw order and additive blending through the real sprite batch.
toms_smoke_test(anim         anim        d3d11   0.1  --frames=110 --keys=enter@30
                "--anim=${CMAKE_CURRENT_SOURCE_DIR}/smoke/anim_preview.anim#orbit")
# A triangle mesh (IRenderer::drawMesh, docs/engine/16_MESH_ANIMATION.md) over the map: the golem as an 8 x 8 grid
# swaying in a sine wave, the plain golem beside it -- a mesh drawn between quads, from the sprite atlas.
toms_smoke_test(mesh         mesh        d3d11   0.1  --frames=110 --keys=enter@30 --mesh-test=golem)
# ... and between quads of the CPU path: the same image.
toms_smoke_test(mesh_cpu     mesh        d3d11   0.1  --frames=110 --keys=enter@30 --mesh-test=golem --sprite-path=cpu)
# A skinned clip (tests/smoke/anim_skin.anim, docs/engine/16_MESH_ANIMATION.md): the golem's mesh (game.mesh.json) bent by three
# bones, hip / chest / head, the chest and head swaying -- the feet stay, the top leans.
toms_smoke_test(anim_skin    anim_skin   d3d11   0.1  --frames=110 --keys=enter@30
                "--anim=${CMAKE_CURRENT_SOURCE_DIR}/smoke/anim_skin.anim#bend")
# A deform lattice (tests/smoke/anim_deform.anim): the slime squashed by its 4 x 4 lattice, the plain slime beside it.
toms_smoke_test(anim_deform  anim_deform d3d11   0.1  --frames=31 --scenario=${CMAKE_CURRENT_SOURCE_DIR}/scenarios/stage_new_game
                "--anim=${CMAKE_CURRENT_SOURCE_DIR}/smoke/anim_deform.anim#squash")
# Node effects (docs/engine/18_NODE_EFFECTS.md): the brawler's super move as it dashes in (assets/media/anim/brawler.anim)
# -- each effect a layer of its subtree through fs_layer.sc: the body's HDR outline aura, the dash's additive afterimages
# fading behind it, the dimmed screen -- through the real renderer.
toms_smoke_test(anim_fx      anim_fx     d3d11   0.1  --frames=40 --scenario=${CMAKE_CURRENT_SOURCE_DIR}/scenarios/stage_new_game
                "--anim=${CMAKE_SOURCE_DIR}/assets/media/anim/brawler.anim#super_combo")
# A particle effect (docs/examples/fx_recipes.particle, particle_fx.h) over the map: a prewarmed
# fire from the fx atlas -- flipbook frames, additive and normal emitters, colour/size curves, seed 1.
toms_smoke_test(fx           fx          d3d11   0.1  --frames=110 --keys=enter@30
                "--fx=${CMAKE_SOURCE_DIR}/docs/examples/fx_recipes.particle#torch_fire")
# The same scene through the sprite batch's CPU path: the same reference image, so the GPU paths
# (instancing, the default) and the fallback cannot drift apart.
toms_smoke_test(fx_cpu       fx          d3d11   0.1  --frames=110 --keys=enter@30 --sprite-path=cpu
                "--fx=${CMAKE_SOURCE_DIR}/docs/examples/fx_recipes.particle#torch_fire")
# ... and through its compute path (cs_sprite.sc), the same image again.
toms_smoke_test(fx_compute   fx          d3d11   0.1  --frames=110 --keys=enter@30 --sprite-path=compute
                "--fx=${CMAKE_SOURCE_DIR}/docs/examples/fx_recipes.particle#torch_fire")
# ... and with every emitter simulated on the GPU (cs_fx_update.sc; --fx-gpu-threshold=1): the same
# image again -- the GPU simulation matches the CPU one (curves come from 64-entry tables: within a
# few levels of colour).
toms_smoke_test(fx_gpu       fx          d3d11   0.1  --frames=110 --keys=enter@30 --fx-gpu-threshold=1
                "--fx=${CMAKE_SOURCE_DIR}/docs/examples/fx_recipes.particle#torch_fire")
toms_smoke_test(stage_d3d12  stage       d3d12   0.5  --frames=120 --keys=enter@30)
toms_smoke_test(stage_vulkan stage       vulkan  0.5  --frames=120 --keys=enter@30)
toms_smoke_test(stage_opengl stage       opengl  0.5  --frames=120 --keys=enter@30)

# ---- test scenarios (docs/gameplay/08_TEST_SCENARIOS.md) ----------------------------------------------------
# Each folder tests/scenarios/<name>/ with a scenario.json is one test, scenario.<name>: the game starts straight in
# that scene from the setting files (--scenario), runs the scenario's own "test" frames and keys (--scenario-test), and
# fails when the scene it expects is not showing (exit 3). A screenshot is kept in test-run/scenario/<name>/ to look
# at; nothing is compared with a reference image. A new folder is a new test after the next configure.
file(GLOB _scenarios RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/scenarios" CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/scenarios/*/scenario.json")
foreach(_s IN LISTS _scenarios)
    get_filename_component(_name "${_s}" DIRECTORY)
    add_test(NAME scenario.${_name}
             COMMAND ${CMAKE_COMMAND} -DGAME=$<TARGET_FILE:toms_game> -DNAME=${_name}
                     -DSCENARIO=${CMAKE_CURRENT_SOURCE_DIR}/scenarios/${_name}
                     -DWORK=${CMAKE_BINARY_DIR}/test-run/scenario/${_name}
                     -P ${CMAKE_CURRENT_SOURCE_DIR}/scenarios/run_scenario.cmake)
    set_tests_properties(scenario.${_name} PROPERTIES LABELS scenario RUN_SERIAL TRUE TIMEOUT 120)
endforeach()

# ---- the web's downloads on Windows (docs/engine/26_WEB_DOWNLOAD_ON_DEMAND.md §6) -------------------------------
# tools.file_plan: the tool that sorts the files (core / downloaded, each part's files) on a made-up game.
# stream.<name>: a scenario played from the core only, the other files "downloaded" from a folder file_plan.py lays out
# (toms_game --stream-test): a file read before the file list asked for it fails the test. stream.download_box stops
# while the floor's files are still on their way, to look at the box (test-run/stream/download_box/download_box.png).
if(Python3_Interpreter_FOUND)
    # an offscreen auto-play run is repeatable: the same seed twice, and drawn, give the same run (docs/gameplay/34 §4)
    add_test(NAME sim.autoplay_repeat COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/sim/autoplay_repeat.py"
             $<TARGET_FILE:toms_game> "${CMAKE_BINARY_DIR}/test-run/sim/autoplay_repeat")
    set_tests_properties(sim.autoplay_repeat PROPERTIES LABELS sim TIMEOUT 600)
    # quick checks (docs/gameplay/34 §3.7): a new game played by itself until its target (a run flag) is set
    add_test(NAME sim.autoplay_target COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/sim/autoplay_target.py"
             $<TARGET_FILE:toms_game> "${CMAKE_BINARY_DIR}/test-run/sim/autoplay_target")
    set_tests_properties(sim.autoplay_target PROPERTIES LABELS sim TIMEOUT 600)
    # the analysis page of the auto-play runs, from made-up runs: its batch, flags and challenges (docs/gameplay/34 §7)
    add_test(NAME tools.autoplay_report COMMAND Python3::Interpreter "${CMAKE_SOURCE_DIR}/tools/balance/make_autoplay_report_test.py")
    set_tests_properties(tools.autoplay_report PROPERTIES LABELS unit TIMEOUT 120)
    # a recorded run's performance page, from a made-up record (docs/engine/35)
    add_test(NAME tools.perf_report COMMAND Python3::Interpreter "${CMAKE_SOURCE_DIR}/tools/balance/make_perf_report_test.py")
    set_tests_properties(tools.perf_report PROPERTIES LABELS unit TIMEOUT 60)
    add_test(NAME tools.file_plan COMMAND Python3::Interpreter "${CMAKE_SOURCE_DIR}/tools/web/file_plan_test.py")
    set_tests_properties(tools.file_plan PROPERTIES LABELS unit TIMEOUT 60)
    # the lock of the folder both web builds pack into (docs/project/17_BUILD_SPEED.md §4)
    add_test(NAME tools.web_shared_folder COMMAND Python3::Interpreter "${CMAKE_SOURCE_DIR}/tools/web/shared_folder_test.py")
    set_tests_properties(tools.web_shared_folder PROPERTIES LABELS unit TIMEOUT 60)
    # (scenario: a folder under tests/; frames: a number, or "scenario" for its own; any more arguments: -D options)
    function(toms_stream_test name scenario frames speed check)
        add_test(NAME stream.${name}
                 COMMAND ${CMAKE_COMMAND} -DGAME=$<TARGET_FILE:toms_game> -DPYTHON=${Python3_EXECUTABLE} -DROOT=${CMAKE_SOURCE_DIR}
                         -DNAME=${name} -DSCENARIO=${CMAKE_CURRENT_SOURCE_DIR}/${scenario} -DFRAMES=${frames}
                         -DSPEED=${speed} -DCHECK=${check} -DWORK=${CMAKE_BINARY_DIR}/test-run/stream/${name}
                         -DTEXTUREC=$<TARGET_FILE_DIR:toms_game>/texturec${CMAKE_EXECUTABLE_SUFFIX} ${ARGN}
                         -P ${CMAKE_CURRENT_SOURCE_DIR}/stream/run_stream.cmake)
        set_tests_properties(stream.${name} PROPERTIES LABELS stream RUN_SERIAL TRUE TIMEOUT 900)
    endfunction()
    toms_stream_test(walk_3d          scenarios/walk_3d          120 64  1)   # a floor: its look, the walk, its monsters, the weapon
    toms_stream_test(battle_3d        scenarios/battle_3d        120 64  1)   # a battle: the fight, the foe, the 3D stage
    toms_stream_test(battle_boss      scenarios/battle_boss_intro 200 64 1)   # a boss's intro: its sounds and effects
    toms_stream_test(cinematic        scenarios/cinematic_baker 420 64 1)   # a story scene on its floor (docs/gameplay/48): its people, their things, its music, its fight
    toms_stream_test(town             scenarios/main_town        520 64  1)   # (more frames than its own 420: the download takes some) the 3D town, downloaded when it is opened (docs/engine/26 §4.7)
    toms_stream_test(download_box     scenarios/walk_3d          40  0.5 0)   # the box mid-download (a picture to look at)
    # Settings > Download quality (docs/engine/32 §7): the small files chosen, saved, a relaunch asked for; a battle in
    # them with ASTC (bgfx unpacks it on Windows: the path is tested here, the GPU's own on a phone) and as WebP; the same
    # choice on the title; the question before the very first download
    toms_stream_test(format_switch    stream/format_switch       scenario 64 1)
    toms_stream_test(astc_battle      stream/astc_battle         120 64  1 -DSETTINGS=${CMAKE_CURRENT_SOURCE_DIR}/stream/settings_small.json)
    toms_stream_test(small_battle     stream/astc_battle         120 64  1 -DSETTINGS=${CMAKE_CURRENT_SOURCE_DIR}/stream/settings_small.json -DGAME_ARGS=--stream-astc=off)
    toms_stream_test(format_hidden    stream/format_hidden       scenario 64 1 -DGAME_ARGS=--stream-astc=off)
    toms_stream_test(title_format     stream/title_format        scenario 64 1)
    toms_stream_test(title_song       stream/title_song          scenario 64 1)   # the title's song (docs/gameplay/52): asked, downloaded before the quality is chosen, played
    toms_stream_test(first_quality    stream/first_quality       scenario 64 1)
    toms_stream_test(late_quality     stream/late_quality        scenario 64 1 -DSETTINGS=${CMAKE_CURRENT_SOURCE_DIR}/stream/settings_small.json -DGAME_ARGS=--stream-late=30)   # the web reads the saved quality after the title is up
endif()

# glTF models (docs/engine/08_GLTF.md) in tools/gltf_viewer, on the test models of tests/gltf/
# (tools/gltf_viewer/make_test_models.py): GPU skinning (linear and cubic spline), morph targets,
# EXT_mesh_gpu_instancing, PBR materials (metal / roughness, texture + KHR_texture_transform, emissive,
# alpha mask / blend, unlit). The animation time is frozen (--time), the panel hidden (--no-ui).
# The reference images come from Direct3D 11; another backend compares with the same image (golden).
function(toms_gltf_test name golden model renderer tolerance)
    list(JOIN ARGN "|" _extra)
    set(_args "${CMAKE_CURRENT_SOURCE_DIR}/gltf/${model}.gltf|--renderer=${renderer}|--size=1280x800|--no-ui|--frames=10")
    if(_extra)
        string(APPEND _args "|${_extra}")
    endif()
    add_test(NAME smoke.${name}
             COMMAND ${CMAKE_COMMAND}
                     -DGAME=$<TARGET_FILE:gltf_viewer> -DDIFF=$<TARGET_FILE:image_diff>
                     -DNAME=${name} -DGOLDEN=${TOMS_GOLDEN_DIR}/${golden}.png
                     -DWORK=${CMAKE_BINARY_DIR}/test-run/${name} -DTOLERANCE=${tolerance}
                     "-DGAME_ARGS=${_args}"
                     -P ${CMAKE_CURRENT_SOURCE_DIR}/smoke/run_smoke.cmake)
    set_tests_properties(smoke.${name} PROPERTIES LABELS "smoke;gltf" RUN_SERIAL TRUE TIMEOUT 120)
endfunction()
#              name                 reference           model          backend  tolerance  scene
toms_gltf_test(gltf_skin            gltf_skin           skin_tube      d3d11    0.1  --anim=bend --time=0.5)
toms_gltf_test(gltf_skin_cubic      gltf_skin_cubic     skin_tube      d3d11    0.1  --anim=wave --time=0.7 --yaw=80)
toms_gltf_test(gltf_morph           gltf_morph          morph_cube     d3d11    0.1  --anim=breathe --time=1.4)
toms_gltf_test(gltf_morph_step      gltf_morph_step     morph_cube     d3d11    0.1  --anim=steps --time=1.2)
toms_gltf_test(gltf_instancing      gltf_instancing     instancing     d3d11    0.1  --pitch=35)
toms_gltf_test(gltf_pbr             gltf_pbr            pbr_materials  d3d11    0.1  --yaw=15 --pitch=8)
toms_gltf_test(gltf_debug_normals   gltf_debug_normals  pbr_materials  d3d11    0.1  --yaw=15 --pitch=8 --debug=1)
# Several models side by side (extra_models.h): the cube opened, the tube and the instances added.
toms_gltf_test(gltf_side_by_side    gltf_side_by_side   morph_cube     d3d11    0.1  --time=0.5 ${CMAKE_CURRENT_SOURCE_DIR}/gltf/skin_tube.gltf ${CMAKE_CURRENT_SOURCE_DIR}/gltf/instancing.gltf)
# Shadow maps (one atlas): the default key light (directional), a point light (6 cube faces), a spot
# light, and all three at once; skinned and instanced casters on the ground.
toms_gltf_test(gltf_shadow_dir      gltf_shadow_dir     skin_tube      d3d11    0.1  --anim=bend --time=0.5 --pitch=30 --zoom=1.4)
toms_gltf_test(gltf_shadow_point    gltf_shadow_point   instancing     d3d11    0.1  --light=point --pitch=40 --zoom=1.6)
toms_gltf_test(gltf_shadow_spot     gltf_shadow_spot    skin_tube      d3d11    0.1  --light=spot --anim=bend --time=0.5 --pitch=30 --zoom=1.4)
toms_gltf_test(gltf_shadow_all      gltf_shadow_all     instancing     d3d11    0.1  --light=all --pitch=40 --zoom=1.6)
# The file's own lights (KHR_lights_punctual: a red point, a blue spot, a warm sun, with little ambient) seen through
# its cameras: "front" (perspective) and "side" (orthographic); tools/gltf_viewer/make_test_models.py lights_cameras.
toms_gltf_test(gltf_lights          gltf_lights         lights_cameras d3d11    0.1  --camera=front)
toms_gltf_test(gltf_camera_side     gltf_camera_side    lights_cameras d3d11    0.1  --camera=side)
# Crowds (instanced skinning from a baked animation texture, gltf_anim_texture.h): one copy must look exactly
# like the same clip drawn with a Pose (the gltf_skin reference); nine copies with their own clips, times and
# held blends, on three backends.
toms_gltf_test(gltf_crowd_one       gltf_skin           skin_tube      d3d11    0.1  --anim=bend --time=0.5 --crowd=1)
toms_gltf_test(gltf_crowd           gltf_crowd          skin_tube      d3d11    0.1  --time=0.6 --crowd=9 --pitch=30)
toms_gltf_test(gltf_crowd_vulkan    gltf_crowd          skin_tube      vulkan   0.5  --time=0.6 --crowd=9 --pitch=30)
toms_gltf_test(gltf_crowd_opengl    gltf_crowd          skin_tube      opengl   0.5  --time=0.6 --crowd=9 --pitch=30)
# The same shaders on the other backends (SPIR-V, GLSL), compared with the Direct3D 11 images.
# Physics (KHR_physics_rigid_bodies on Jolt, gltf_physics.h): the test scene simulated up to 2.5 s -- shapes landed, the
# ghost fallen through, the platform moved, the pendulum swinging. Deterministic, so one picture.
toms_gltf_test(gltf_physics         gltf_physics        physics_scene  d3d11    0.1  --time=2.5 --pitch=25)
toms_gltf_test(gltf_skin_vulkan     gltf_skin           skin_tube      vulkan   0.5  --anim=bend --time=0.5)
toms_gltf_test(gltf_pbr_vulkan      gltf_pbr            pbr_materials  vulkan   0.5  --yaw=15 --pitch=8)
toms_gltf_test(gltf_skin_opengl     gltf_skin           skin_tube      opengl   0.5  --anim=bend --time=0.5)
toms_gltf_test(gltf_pbr_opengl      gltf_pbr            pbr_materials  opengl   0.5  --yaw=15 --pitch=8)
toms_gltf_test(gltf_shadow_all_vulkan gltf_shadow_all   instancing     vulkan   0.5  --light=all --pitch=40 --zoom=1.6)
toms_gltf_test(gltf_shadow_all_opengl gltf_shadow_all   instancing     opengl   0.5  --light=all --pitch=40 --zoom=1.6)

# The web publish's version number (assets/data/version.json): create, increase, undo, adopt.
if(WIN32)
    add_test(NAME tools.bump_version COMMAND powershell -NoProfile -ExecutionPolicy Bypass -File "${CMAKE_SOURCE_DIR}/tools/bump_version_test.ps1")
    set_tests_properties(tools.bump_version PROPERTIES LABELS unit TIMEOUT 60)
endif()

# ---- web smoke tests --------------------------------------------------------------------------
# tools/web_smoke_test.mjs in headless Chrome (title -> new game -> save -> reload). Each test is
# skipped -- not failed -- when its folder, Node 22+ or Chrome/Edge is missing.
#   web.smoke            the single-threaded build (tools\build_web.cmd), on the real GPU (WebGPU)
#   web.smoke_mt         the multithreaded build (tools\build_web.cmd mt), served with COOP/COEP, on the real GPU
#   web.page_coi         the packaged page (tools\release_web.cmd) on a server WITHOUT the headers, like
#                        GitHub Pages: coi-serviceworker must make it isolated -> threaded build
#   web.page_nothreads   the packaged page with ?nothreads: the single-threaded fallback
#   web.page_gpu         the packaged page on the REAL GPU (ANGLE -> Direct3D 11 on Windows), not the
#                        SwiftShader software GPU the others use: stricter about shaders (2026-10-05:
#                        the glTF shader linked on SwiftShader and failed on the GPU, stopping the game)
# docs/engine/02_THREADS.md
find_program(TOMS_NODE node)
set(TOMS_WEB_BUILD_DIR    "${CMAKE_SOURCE_DIR}/Build/web-release-windows/bin"    CACHE PATH "Single-threaded web build tested by the 'web' label")
set(TOMS_WEB_MT_BUILD_DIR "${CMAKE_SOURCE_DIR}/Build/web-release-mt-windows/bin" CACHE PATH "Multithreaded web build tested by the 'web' label")
set(TOMS_WEB_PACKAGE_DIR  "${CMAKE_SOURCE_DIR}/Build/dist/TOMS-web"              CACHE PATH "Packaged web page tested by the 'web' label")
function(toms_web_test name dir)
    add_test(NAME web.${name}
             COMMAND "${TOMS_NODE}" "${CMAKE_SOURCE_DIR}/tools/web_smoke_test.mjs" "${dir}" "${CMAKE_BINARY_DIR}/test-run/web_${name}" ${ARGN})
    set_tests_properties(web.${name} PROPERTIES LABELS web SKIP_RETURN_CODE 77 RUN_SERIAL TRUE TIMEOUT 300)
endfunction()
if(TOMS_NODE)
    # --gpu: the web is WebGPU only (2026-12-03), and Chrome's software GPU (SwiftShader) has no WebGPU by default
    toms_web_test(smoke          "${TOMS_WEB_BUILD_DIR}"    --expect-threads=no --gpu)
    toms_web_test(smoke_mt       "${TOMS_WEB_MT_BUILD_DIR}" --isolate --expect-threads=yes --gpu)
    toms_web_test(page_coi       "${TOMS_WEB_PACKAGE_DIR}"  --expect-threads=yes)
    toms_web_test(page_nothreads "${TOMS_WEB_PACKAGE_DIR}"  --query=nothreads --expect-threads=no)
    toms_web_test(page_gpu       "${TOMS_WEB_PACKAGE_DIR}"  --expect-threads=yes --gpu)
    # The ocean viewer's page (tools\build_ocean_web.cmd): it starts on the real GPU and no shader fails.
    add_test(NAME web.ocean_viewer
             COMMAND "${TOMS_NODE}" "${CMAKE_SOURCE_DIR}/tools/ocean_viewer/web/ocean_web_test.mjs" "${TOMS_WEB_BUILD_DIR}" "${CMAKE_BINARY_DIR}/test-run/web_ocean_viewer" --seconds=3)
    set_tests_properties(web.ocean_viewer PROPERTIES LABELS web SKIP_RETURN_CODE 77 RUN_SERIAL TRUE TIMEOUT 120)
endif()
