#!/usr/bin/env python3
"""test_select.py -- run only the tests the current changes can break (tools/test.cmd calls it; docs/project/08_TESTS.md).

    tools\\test.cmd                       the tests for what changed (uncommitted changes, untracked files included)
    tools\\test.cmd all                   every test, web included
    tools\\test.cmd --since main          the tests for what changed since a commit / branch
    tools\\test.cmd --list                only print which tests would run, and why
    tools\\test.cmd -L unit               any ctest filter (-L -LE -R -E -I) is passed through as is, no selection

Every area has its own tests, and an area that did not change is not tested (the owner, 2026-10-12: "if glTF did not
change, skip the glTF tests; if the game did not change, skip all game tests"):

  area            its files                                              its tests
  game            src/core/game, src/game, assets/ (data, UI, sprites)   the game's unit tests (src/core/game/**_test)
                                                                         + the game screenshots on D3D11, narrowed by
                                                                         the file's name (menu, battle, store, ...)
  glTF            gltf code, gltf_viewer, mesh shaders, tests/gltf       unit.gltf_* + the glTF screenshots
  particles       particle_fx, the particle editor, fx files, fx shaders particle checks, unit test, smoke.fx*
  node anims      anim_clip / anim_player, the anim editor, .anim files  anim checks, unit test, smoke.anim
  atlases         the atlas tool, atlas files                            atlas checks (+ game screenshots for sprites)
  picture fonts   tools/font, tests/font, bitmap_font.*                  font.tool, font.editor_selftest
  resources       resource* / render_object* in src/core/engine          engine unit tests + anim / fx checks + the game area
  engine core     the rest of src/core/engine (conditions, nodes, ...)   the engine's unit tests + the game area
  renderer        src/engine: shared files                               every screenshot, every backend
                  src/engine: sprite / UI / ImGui files and shaders      the game screenshots, every backend
  web             web/, the web test                                     the web tests
  tests           a *_test.cpp, a line of tests/CMakeLists.txt          exactly those tests
                  a folder under tests/: tests/test_folders.json says    that folder's tests; a folder not listed there
                  which ones are test data and what they feed            runs nothing (it is not test data)
  global          the root CMakeLists.txt, presets, cmake/, external/   every desktop test
  nothing         docs, *.md, the HTML editors, Android, this script

A file no rule knows runs nothing and is listed as "not mapped": add a rule to RULES for it.

Tests switched off in tests/test_switches.json (edit it with tools\test_switches.cmd: a tree with a checkbox per test)
never run, changed-only or `all`; a ctest filter given by hand (-R, -L ...) runs as given.
"""
import fnmatch
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


# ---- test groups: predicates over a test {name, labels, golden, src} ----
def is_web(t):        return 'web' in t['labels']
def is_smoke(t):      return 'smoke' in t['labels']
def is_gltf(t):       return 'gltf' in t['labels']
def is_game_smoke(t): return is_smoke(t) and not is_gltf(t)
BACKEND_VARIANT = re.compile(r'_(d3d12|vulkan|opengl|cpu|compute|gpu)$')
def is_game_smoke_d3d11(t): return is_game_smoke(t) and not BACKEND_VARIANT.search(t['name'])
def is_scenario(t):    return 'scenario' in t['labels']   # tests/scenarios/<name>/ (docs/gameplay/08_TEST_SCENARIOS.md)
def named(*patterns): return lambda t: any(fnmatch.fnmatch(t['name'], p) for p in patterns)
def any_of(*preds):   return lambda t: any(p(t) for p in preds)
def unit_in(prefix):  return lambda t: t['name'].startswith('unit.') and t['src'].startswith(prefix)
DESKTOP = lambda t: not is_web(t)

GAME_UNIT = unit_in('game/')
ENGINE_SPECIFIC = re.compile(r'^unit\.(gltf_|anim_clip|anim_skin|anim_character|anim_lattice|sprite_mesh|particle_fx)')
ENGINE_UNIT = lambda t: unit_in('engine/')(t) and not ENGINE_SPECIFIC.match(t['name'])
GLTF = any_of(named('unit.gltf_*', 'unit.mesh_refine_test'), is_gltf)
PARTICLES = named('unit.particle_fx_test', 'particle.*', 'smoke.fx*')
ANIMS = named('unit.anim_clip_test', 'unit.anim_skin_test', 'unit.anim_character_test', 'unit.anim_lattice_test', 'anim.*',
              'unit.anim_fx_test', 'smoke.anim', 'smoke.anim_skin', 'smoke.anim_deform', 'smoke.anim_fx')
# sprite meshes (docs/engine/16_MESH_ANIMATION.md): the mesh file and cutter, the skinning that bends them, `atlaspack meshes`
MESHES = named('unit.sprite_mesh_test', 'unit.anim_skin_test', 'unit.anim_lattice_test', 'smoke.anim_skin',
               'smoke.anim_deform', 'anim.check_skin', 'anim.check_skin_meshes', 'anim.meshes_up_to_date')
ATLAS = named('atlas.*', 'unit.atlas_sprites_test')
FONTS = named('font.*')

# The game's screenshots narrowed by the changed file's name; a game file matching none runs every game screenshot.
# The scenario tests (tests/scenarios/) are narrowed the same way: each scene's scenarios with its screenshots.
GAME_SMOKE_BY_NAME = [
    (re.compile(r'scenario'), is_scenario),
    (re.compile(r'player|saveload|inventory|equipment|items?\.json|stats\.json'),
     named('smoke.player_*', 'scenario.menu_*', 'scenario.save_load')),
    (re.compile(r'battle|combat|enemies\.json|looks\.json|moves\.json'), named('smoke.battle', 'scenario.battle_*')),
    (re.compile(r'store'), named('smoke.store', 'scenario.store_*')),
    (re.compile(r'weapon_master|trial'), named('scenario.trial_*')),   # the new game's weapon trial (docs/gameplay/07 phase 3)
    (re.compile(r'dialog'), named('smoke.dialogue', 'smoke.stairs_unlock', 'scenario.dialogue_*', 'scenario.talk_*')),
    (re.compile(r'talk|npc'), named('smoke.talk_*', 'scenario.talk_*')),
    (re.compile(r'title'), named('smoke.title', 'scenario.title')),
    (re.compile(r'stair|floor|stage|scene_draw|camera'),
     named('smoke.stage', 'smoke.stairs_*', 'scenario.stage_*', 'scenario.stairs_*', 'scenario.notice_*')),
    (re.compile(r'ending'), named('scenario.ending')),
    (re.compile(r'hub'), named('scenario.hub_*')),
    (re.compile(r'hud'), named('smoke.stage', 'smoke.player_*')),
]

# tests/test_folders.json: the folders under tests/ that are test data, and the tests each one feeds. A test entry is a
# ctest name (wildcards allowed), 'label:<label>', or '@golden' (the screenshot tests using the changed image).
TEST_FOLDERS_FILE = 'tests/test_folders.json'


def test_folders():
    try:
        with open(os.path.join(ROOT, TEST_FOLDERS_FILE), encoding='utf-8') as f:
            j = json.load(f)
    except (OSError, ValueError) as e:
        print('[toms] %s unreadable (%s): every folder under tests/ runs nothing' % (TEST_FOLDERS_FILE, e))
        return {}, {}
    return j.get('folders', {}), j.get('files', {})


TEST_SWITCHES_FILE = 'tests/test_switches.json'


def switched_off():
    """The tests the owner switched off (tools/test_switches.cmd writes the file)."""
    try:
        with open(os.path.join(ROOT, TEST_SWITCHES_FILE), encoding='utf-8-sig') as f:
            return set(json.load(f).get('off', []))
    except FileNotFoundError:
        return set()
    except (OSError, ValueError) as e:
        print('[toms] %s unreadable (%s): no test is switched off' % (TEST_SWITCHES_FILE, e))
        return set()


def folder_pred(entries, f):
    preds = []
    for e in entries:
        if e == '@golden':
            preds.append(lambda t, g=os.path.basename(f): t['golden'] == g)
        elif e.startswith('label:'):
            preds.append(lambda t, l=e[6:]: l in t['labels'])
        else:
            preds.append(named(e))
    return any_of(*preds)


# Besides a file's own rule (only the first that matches counts): whatever draws a floor's things also runs the walking
# scenes that count what was drawn ("drawn" in their scenario.json).
FLOOR_DRAWING = ['src/core/game/core/map_objects*', 'src/core/game/core/game_parts*', 'src/core/game/core/view_cull*',
                 'src/core/game/core/game_scene_draw.cpp', 'src/core/game/core/game_walk3d.cpp', 'src/core/game/systems/floor/walk_view3d*',
                 'src/core/game/systems/art/game_art*', 'src/core/game/core/game_scenario/scenario_check.cpp']
FLOOR_DRAWN = named('scenario.walk_3d', 'scenario.walk_minimap', 'scenario.walk_fog')

# (glob patterns, tests, why); the first rule a file matches decides. Paths are repo-relative with '/'.
RULES = [
    # files other rules would take for the wrong area
    (['docs/examples/fx_*'], named('particle.check_recipes'), 'particle recipes'),
    (['docs/examples/anim_*'], named('anim.check_recipes'), 'anim recipes'),
    (['docs/examples/tutorial/*', 'docs/engine/17_SKINNING_TUTORIAL.md', 'docs/engine/zh_TW/17_SKINNING_TUTORIAL.md'],
     named('anim.check_tutorial_*', 'anim.editor_selftest', 'anim.meshes_up_to_date'),
     'the skinning tutorial and its golem files (the editor opens them from Help)'),
    # picture fonts: toms_core builds the runtime, but no game screen draws with it yet, so the font tool's
    # tests (which test the runtime too); add the game's screenshots here once a screen uses FontText
    (['tools/font/*', 'src/core/engine/bitmap_font*'], FONTS,
     'picture fonts: the font tool tests'),
    (['tools/test_select.py', 'tools/test.cmd', 'tests/test_folders.json', 'tests/test_switches.json',
      'tools/test_switches.*'], None, 'the test runner itself'),
    # the editor release: copies of what the build made, launchers and docs (run `tools\test.cmd all` before a release)
    (['Editor/*', 'tools/package_editors.*'], None, 'the packaged editors (Editor/): no test'),
    (['tools/web_editors/floor_index.js', 'tools/web_editors/sync_floor_index.mjs'], named('unit.floor_index_test', 'unit.stage_core_test'),
     'the event index (the native editor builds the same bytes)'),
    (['tools/web_editors/*'], None, 'the HTML stage editor: no test (the native editor has them)'),
    (['tools/event_files.py'], named('data.gdd_up_to_date'), 'the events for the Python tools (the wiki, the chests, the store weapons)'),
    (['assets/data/events/*', 'src/core/game/systems/story/event_files*'],
     named('unit.event_files_test', 'unit.event_chain_test', 'unit.talk_system_test', 'unit.floor_index_test', 'unit.player_menu_test',
           'unit.stage_core_test', 'data.gdd_up_to_date', 'scenario.events_*', 'scenario.menu_events'),
     'the event files (event_files.h; docs/gameplay/event_editor/09): the loader, every shipped event, the editor that writes them'),
    (['tools/stage_event_editor/*'], named('unit.stage_core_test', 'stage_editor.*'),
     'the stage / event editor app: its rules test and its window self test'),
    (['tools/make_weapon_sheet.py'], None, 'the weapon page (docs/gameplay/weapons/weapons.html) made from the data: no test'),
    (['tools/make_monster_sheet.py'], None, 'the monsters-by-floor pages (docs/gameplay/monsters/*.html) made from the data: no test'),
    (['tools/make_ui_font.py', 'assets/media/fonts/*'], named('data.ui_font_covers_text'), 'the UI font subset: it covers the text'),
    (['tools/make_combo_sfx.py', 'tools/make_battle_sfx.py'], None,
     'writes sounds (assets/media/sfx: combo_ready, the battle_* moments of docs/gameplay/15): no automated test, listen to them'),
    # nothing
    (['reference/*', 'tools/reference/*', 'DQReference', 'DQReference/*'], None, 'reference data (the Dragon Quest monster dictionary and its DQReference submodule, never shipped) and its fetch tool: no test'),
    (['docs/*', '*.md', 'tools/web_editors/*', 'android/*', '.claude/*', '.gitignore', '.gitattributes', 'AIGamestyle*', 'launch.vs.json'],
     None, 'docs / HTML editors / Android: no test'),
    (['tools/release_*.cmd', 'tools/publish_web.cmd', 'setup_new_pc.bat', 'TOMS_Launcher.bat',
      'tools/launcher*', 'tools/build_android.cmd', 'tools/run_android.cmd',
      'tools/check_env.ps1', 'tools/check_git_ssh.*', 'tools/package.ps1', 'tools/publish_pages.ps1'], None,
     'setup, web publish, Android and packaging scripts: no automated test (run them by hand)'),
    (['tools/build_gltf_web.cmd', 'tools/build_atlas_web.cmd', 'tools/build_ocean_web.cmd'], None,
     'the web glTF viewer / web atlas tool builds: no automated test (build and open them by hand)'),
    # global
    (['CMakeLists.txt', 'CMakePresets.json', 'cmake/*', 'external/*', 'tools/build.cmd'], DESKTOP,
     'global build setup: every desktop test'),
    # the tests themselves
    (['tests/CMakeLists.txt'], 'TESTS_CMAKE', 'the test list: the tests on the changed lines'),
    (['*_test.cpp'], 'SELF', 'a unit test itself'),
    # the web's files downloaded when needed (docs/engine/26): the file plan, the download layer, the gate; on Windows
    (['tools/web/shared_folder*'], named('tools.web_shared_folder', 'tools.file_plan'),
     'the lock of the folder both web builds pack into (docs/project/17 §4): its test and the file plan that uses it'),
    (['tools/web/file_plan*', 'tools/web/pack_glb.py', 'tools/web/pictures.py', 'tools/web/web_parts.json', 'tests/stream/*'], named('tools.file_plan', 'stream.*'),
     "the web's file plan (docs/engine/26 §3): its test and the stream tests (the game from the core only)"),
    (['src/core/engine/glyph_atlas*'], named('unit.glyph_atlas_test'),
     "the web's text textures, each character once (docs/gameplay/01 Fonts): its unit test"),
    (['src/core/engine/downloads*', 'src/core/engine/md5*'], named('unit.md5_test', 'unit.downloads_test', 'stream.*'),
     'the download layer and its md5 (docs/engine/26 §4.1): their unit tests and the stream tests'),
    (['src/core/game/core/game_downloads.cpp', 'src/core/game/systems/ui/file_gate*', 'src/core/game/systems/ui/graphics_level*'], named('stream.*', 'scenario.save_load'),
     "the floor's and battle's file gate, the download box, debug.json's switches (docs/engine/26 §4): the stream tests"),
    (['assets/data/debug.json'], named('scenario.save_load', 'scenario.menu_*', 'stream.*'),
     'which debug tools are on (docs/engine/26 §4.5): the save screen (its Debug tab) and the menus'),
    # web
    (['web/*', 'tools/web_smoke_test.mjs', 'tools/build_web.cmd', 'tools/serve_web*'], is_web, 'the web page: web tests'),
    (['tools/web/*'], is_web, 'the web package (pack_webp.py: the atlas pages as WebP): web tests'),
    # the realistic look (docs/engine/34): its data and options; its pictures come with the 3D floor's and the village fight's tests
    (['src/core/game/systems/art/real_look*', 'src/core/game/core/names/real_names.h', 'src/core/game/systems/floor/wall_growth*', 'src/core/game/systems/floor/floor_air*', 'src/core/game/systems/floor/floor_heat*', 'src/game/src/floor_boards.*', 'src/game/src/battle_stage/stage_look.*'],
     named('unit.real_look_test', 'unit.wall_growth_test', 'unit.floor_air_test', 'unit.battle_places_test', 'scenario.walk_3d', 'scenario.battle_3d', 'scenario.floor_boxes'),
     'the realistic look (docs/engine/34): its unit tests, a floor and a fight in 3D'),
    (['tools/battle3d/make_real_places.py', 'tools/battle3d/make_lava_place.py', 'tools/battle3d/paint_real_places.py', 'tools/stage3d/make_lava_ground.py', 'tools/stage3d/make_volcano_things.py', 'tools/stage3d/make_real_things.py', 'tools/model3d/make_real_hero.py', 'tools/model3d/grow_strands.py'], named('scenario.battle_3d'), "the realistic village's tools: a fight in it"),
    (['src/engine/src/gltf_renderer/rich_pass.*', 'src/engine/src/gltf_renderer/leaf_mask.*', 'src/engine/shaders/fs_keep.sc', 'src/engine/shaders/fs_shafts.sc', 'src/engine/shaders/fs_finish.sc', 'src/engine/shaders/leaf_common.sh', 'src/engine/shaders/mirror_common.sh', 'src/engine/shaders/lava_common.sh'],
     named('scenario.walk_3d', 'scenario.battle_3d'), 'wet ground, water, leaf shade, light in the air: a floor and a fight in 3D'),
    # glTF
    (['src/core/engine/gltf*', 'src/engine/src/gltf*', 'src/engine/shaders/*mesh*', 'src/engine/shaders/fs_shadow.sc',
      'tools/gltf_viewer/*'], GLTF, 'glTF: its unit tests and screenshots'),
    # the published version number: its script, the title's text
    (['tools/bump_version*'], named('tools.bump_version'), 'the version number: its script test'),
    (['src/core/game/ui/version_label*'], named('unit.version_label_test'), "the title's version text"),
    # the ocean: the viewer and the title scene use it
    (['tools/ocean_viewer/*', 'src/core/engine/ocean_*', 'src/engine/src/ocean_*', 'src/engine/shaders/*ocean*'],
     named('unit.ocean_sim_test', 'smoke.ocean_viewer', 'smoke.title_ocean'), 'the ocean: its unit test, the viewer and the title over it'),
    (['src/game/src/title_scene*'], named('smoke.title', 'smoke.title_ocean'), 'the title scene: the title over the city and over the sea'),
    # particles, node animations, atlases, the Qt editors' shared code
    (['src/core/engine/particle*', 'tools/particle/*', 'src/engine/shaders/cs_fx_*'], PARTICLES,
     'particles: checks, unit test, fx screenshots'),
    (['assets/media/fx/battle.particle', 'tools/make_battle_fx.py'], named('particle.check_battle', 'unit.weapon_play_test'),
     "the battle's weapon effects: their check + weapon_play.json's names in them"),
    (['assets/media/particle*', 'assets/media/fx/*'], any_of(PARTICLES), 'particle files'),
    (['src/core/engine/sprite_mesh*'], MESHES, 'sprite meshes: their unit tests, the skinned and deformed clips'),
    (['src/core/engine/anim*', 'tools/anim/*'], ANIMS, 'node animations: checks, unit test, anim screenshot'),
    (['*.mesh.json', '*.mesh.bin', 'tools/refresh_meshes.py'], MESHES,
     "an atlas's sprite meshes (written by the anim tools): the mesh tests"),
    (['assets/media/resources.json', 'tools/make_res_keys.py', 'src/core/game/core/res_keys.h'],
     any_of(named('unit.resource_test', 'unit.res_keys_test'), is_game_smoke_d3d11),
     'the resource manifest and its keys: its checks (every entry is there, res_keys.h up to date) + the game screenshots'),
    (['tools/make_weapon_icons.py'], named('atlas.*', 'unit.atlas_sprites_test'), 'the weapon icons: the atlas checks'),
    (['assets/media/anim/brawler*.anim', 'tools/make_brawler_anim.py', 'tools/art/brawler_rig.json',
      'assets/media/atlas/brawler.*'],
     named('anim.check_brawler*', 'unit.anim_fx_test', 'smoke.anim_fx'),
     'the brawler showcase (make_brawler_anim.py writes it; docs/engine/18): its checks, the effects test and screenshot'),
    (['src/core/engine/anim_set*', 'src/core/engine/anim/anim_set*', 'src/core/engine/anim/anim_player*', 'src/core/engine/anim_player*',
      'src/core/engine/anim/anim_pose_cache*'],
     any_of(ANIMS, named('unit.anim_set_test')),
     'animation sets, the character rig and its blend between clips: the anim tests'),
    (['tools/anim/qt/AnimSet*'], named('anim.editor_selftest'),
     'the anim editor\'s animation sets (File > Animation Set): its self test'),
    (['assets/media/anim/*', 'tools/make_idle_clips.py'], any_of(ANIMS, is_game_smoke_d3d11),
     '.anim files (make_idle_clips.py writes the idle ones): anim checks + game screenshots'),
    (['tools/atlas/*', 'src/core/engine/atlas*'], ATLAS, 'the atlas tool: atlas checks'),
    # the raw art (art_raw/, not shipped): a project change can change the cooked atlas; raw PNGs change nothing
    # the game sees until they are imported and cooked
    (['art_raw/atlas/*'], any_of(ATLAS, is_game_smoke_d3d11), 'atlas projects: atlas checks + game screenshots'),
    (['tools/make_archer_anim.py', 'tools/make_bow_anim.py', 'tools/make_monster_battle_anims.py', 'tools/make_weapon_anims.py'], None, 'the 2D battle and its tools, removed 2026-12-28: no test'),
    (['tools/art/*'], None, 'the AI art scripts (reskins, the brawler and hero pictures; docs/engine/20): no test'),
    (['src/core/game/audio/*', 'assets/media/sfx/*', 'assets/media/music/*', 'src/third_party/stb/stb_vorbis*', 'src/third_party/miniaudio/*'],
     named('unit.audio_ogg_test', 'scenario.battle_music*'), 'the game sound: every file an OGG that decodes (docs/engine/22); which music plays where'),
    (['tools/make_battle_sfx.py', 'tools/make_combo_sfx.py'], named('unit.audio_ogg_test'), 'they write the game sounds'),
    (['tools/get_ffmpeg.*'], None, 'downloads ffmpeg into tools/ffmpeg (docs/engine/22): no test, run it by hand'),
    (['tools/model3d/motion.py', 'tools/model3d/motions/*'], named('unit.actor3d_test'), "the hero's clips made from text (docs/engine/28 §9): the shipped files, the blow at its time"),
    (['src/core/game/systems/battle/battle_system/battle_system_fx.cpp', 'src/core/game/systems/battle/battle_system/battle_system_rig.cpp'], named('scenario.battle_hero_hurt', 'scenario.battle_lose_fall'), 'the hero shows a blow, or falls'),
    (['tools/model3d/gait.py'], named('unit.actor3d_test'), 'how the hero and the people walk: the test measures that their feet do not slide'),
    (['tools/model3d/*'], None, 'makes 3D models from pictures outside the game (docs/engine/28): no test, run it by hand'),
    (['tools/audio/*', 'tools/convert_mp3_to_ogg.cmd'], None, 'makes or converts music and sound effects outside the game (docs/engine/22): no test, run it by hand'),
    (['tools/setup_ai_art.*'], None, 'the AI art installer (ComfyUI, models; docs/engine/20): no test, run it by hand'),
    (['tools/frames_to_gif.py'], None, 'merges a --record run\'s frames into a GIF (docs/gameplay/18 §4): no test'),
    (['src/core/game/systems/actors/*', 'assets/data/actors3d.json', 'assets/media/actors3d/*', 'tests/scenarios/battle_actors_3d/*', 'tests/scenarios/battle_boss_3d/*', 'tests/scenarios/battle_hero_hurt/*',
      'src/core/game/systems/battle/battle_system/battle_system_actors.cpp', 'src/core/game/systems/floor/walk_hero3d*', 'src/game/src/battle_stage*'],
     named('unit.actor3d_test', 'tools.actor_editor_selftest', 'scenario.battle_actors_3d', 'scenario.battle_hero_hurt', 'scenario.battle_boss_3d', 'scenario.battle_3d', 'scenario.walk_3d'),
     'the 3D fighters (docs/engine/29 §4): their unit test with the shipped data, the editor playing every clip, a fight, a boss and a walk'),
    (['src/core/game/systems/town/*', 'src/core/game/core/names/town_names.h', 'assets/data/town.json', 'assets/data/town_people.json', 'assets/media/town/*', 'tools/town/*', 'tests/scenarios/main_town/*', 'tests/scenarios/main_town_people/*', 'tests/scenarios/main_town_gift/*', 'tests/scenarios/main_town_request/*'],
     named('unit.town_test', 'unit.town_folk_test', 'stream.town', 'scenario.main_town', 'scenario.main_town_people', 'scenario.main_town_gift', 'scenario.main_town_request', 'scenario.main_screen'), 'the 3D town (docs/gameplay/39): its rules with the shipped data, the view button and a walk to a place'),
    (['src/core/game/systems/town/town_work*', 'src/core/game/systems/town/job_play*', 'src/core/game/systems/town/job_moment*', 'src/core/game/systems/ui/tilt_sense*', 'src/game/src/main_sdl/app_tilt.cpp', 'src/core/game/systems/town/job_view*', 'src/core/game/core/names/work_names.h', 'src/core/game/core/state/town_work_state.h',
      'src/core/game/core/game_work.cpp', 'src/core/game/systems/ui/game_ui_system/tower_quests.cpp', 'assets/data/town_work.json', 'assets/data/town.json', 'assets/media/ui/work.*', 'assets/media/ui/photo/work/*', 'assets/media/work/*', 'assets/media/atlas/work.*', 'assets/media/fx/town_work.particle',
      'tests/scenarios/town_work_*/*'],
     named('unit.town_work_test', 'unit.overlays_test', 'scenario.town_work_*', 'scenario.main_town'), "the town's jobs and quests (docs/gameplay/50): the plays, the pay and the quests with the shipped data; the board, a job, a quest done"),
    (['src/core/game/systems/town/town_trial*', 'src/core/game/systems/town/town_work*', 'src/core/game/systems/town/town_plan*', 'src/core/game/systems/town/town_folk*', 'src/core/game/core/game_work.cpp', 'src/core/game/core/names/work_names.h',
      'src/core/game/core/state/shop_state.h', 'src/core/game/systems/story/run_state*', 'assets/data/town.json', 'assets/data/town_work.json', 'assets/data/store.json', 'tests/scenarios/town_rebuild_*/*', 'tests/scenarios/store_town_*/*'],
     named('unit.town_work_test', 'unit.town_folk_test', 'unit.run_state_test', 'scenario.town_rebuild_*', 'scenario.store_town_*'), "the village built again (docs/gameplay/53): ruins, building sites and houses by the quests; the news, the developer's tab, and what the shop sells after a house"),
    (['src/core/game/systems/town/town_bonds*', 'src/core/game/core/names/bond_names.h', 'src/core/game/core/game_bonds.cpp', 'src/core/game/core/state/town_work_state.h', 'src/core/game/systems/town/town_work*', 'assets/data/town_bonds.json', 'assets/data/town_work.json',
      'assets/data/cinematics/bonds/*', 'tools/town/*bond_scenes*', 'tests/scenarios/town_bond_*/*', 'src/core/game/core/game_cinema.cpp'],
     named('unit.town_bonds_test', 'unit.scene_player_test', 'scenario.town_bond_*'), "the villagers' affinity (docs/gameplay/51): the points, errands and steps with the shipped data and all its scenes; a step's scene and reward, an errand done"),
    (['tools/art/make_work_art.py', 'tools/art/make_work_fx.py'], None, "makes the pictures of the town's jobs with ComfyUI (docs/gameplay/50 §6): no test, run it by hand"),
    (['assets/media/ui/dialogs.*', 'src/core/game/systems/ui/game_ui_system/store.cpp', 'tests/scenarios/store_debug_buy*/*'], named('scenario.store_debug_buy*', 'scenario.store_build_locked'), "a developer's run: an item that cannot be bought is asked about and given for nothing"),
    (['src/core/game/systems/cinema/*', 'src/core/game/core/game_cinema.cpp', 'src/core/game/core/state/cinema_state.h', 'src/core/game/core/names/cinema_names.h',
      'assets/data/cinematics/*', 'assets/data/events/ch01/ev_c1_rescue_baker.json', 'assets/media/ui/cinema.*', 'tests/scenarios/cinematic_*/*',
      'tools/model3d/make_scene_props.py', 'assets/media/actors3d/prop_*.glb', 'assets/media/actors3d/weapon_bandit_knife.glb'],
     named('unit.scene_player_test', 'scenario.cinematic_*', 'stream.cinematic', 'cinematic_editor.selftest'),
     "the story's cinematics (docs/gameplay/48): the player of steps with every shipped scene checked, the baker's rescue won and lost, the editor's own test"),
    (['assets/data/npcs/village_boy.json', 'assets/data/npcs/cartographer.json', 'assets/data/npcs/innkeeper.json', 'assets/data/npcs/scholar.json', 'assets/data/npcs/dwarf.json',
      'assets/data/npcs/archer_scout.json', 'assets/data/events/ch01/ev_c1_rescue_healer.json', 'assets/data/events/ch05/ev_c5_cells.json', 'assets/data/events/ch05/ev_c5_mira.json',
      'assets/data/events/ch06/ev_c6_cradles.json', 'assets/data/events/ch07/ev_c7_star.json', 'assets/data/story/endings.json', 'src/core/game/systems/story/ending_system*',
      'src/core/game/systems/story/talk_system*', 'src/core/game/systems/story/story_system/story_missions.cpp', 'src/core/game/systems/story/story_system/story_talk.cpp',
      'assets/media/actors3d/folk_*.glb'],
     named('unit.scene_player_test', 'unit.talk_system_test', 'unit.ending_system_test', 'scenario.cinematic_*'),
     "the rescues and the endings as scenes (docs/gameplay/48 §9): the lines and events that start them, the ending's scene before its page, the people in them"),
    (['src/editor/src/cined/*', 'Editor/CinematicEditor.cmd'], named('cinematic_editor.selftest', 'smoke.cinematic_editor'), "the Cinematic Editor (docs/gameplay/48 §6): its files and form, and a scene in the running game"),
    (['tools/actor_editor/*', 'Editor/ActorEditor.cmd'], named('tools.actor_editor_selftest', 'studio.i18n_complete'), "the 3D fighters' editor: every clip played in a hidden window"),
    (['tools/battle3d/*'], named('smoke.battle_3d', 'scenario.battle_3d'), 'the 3D battle stage builder (docs/gameplay/21 §6): the 3D battle tests'),
    (['src/core/game/systems/battle/battle_system*', 'assets/media/ui/battle.rml', 'assets/media/ui/battle.rcss'], named('scenario.boss_gauntlet_start', 'scenario.boss_gauntlet_next', 'scenario.battle_four_monsters', 'scenario.boss_opens_special'), 'a boss\'s fight as a sequence (docs/gameplay/25): its tests'),
    (['src/core/game/core/game_tower.cpp', 'src/core/game/systems/story/story_system*', 'assets/data/tower_run.json', 'assets/media/ui/main.rml', 'assets/media/ui/main.rcss', 'tests/scenarios/main_dungeon/*'], named('scenario.main_screen', 'scenario.main_dungeon', 'scenario.walk_dungeon_first_boss', 'scenario.walk_dungeon_floor', 'scenario.walk_dungeon_boss', 'scenario.walk_dungeon_saved', 'scenario.walk_dungeon_story', 'scenario.main_pick_chapter', 'scenario.main_chapter_confirm', 'scenario.climb_died', 'scenario.climb_cleared', 'scenario.climb_give_up', 'scenario.smith_*', 'unit.tower_run_test'), "the tower in climbs and the main screen (docs/gameplay/27 §3, §6): their tests"),
    (['src/core/game/systems/floor/walk_friend*', 'src/core/game/systems/battle/battle_friend*', 'src/core/game/systems/tower/monster_level*', 'src/core/game/systems/tower/tower_run*', 'src/core/game/systems/tower/memory_echo*', 'src/core/game/core/names/tower_names.h', 'src/core/game/core/state/tower_state.h', 'assets/data/tower_run.json',
      'assets/data/stages/N*.json', 'assets/data/events/later*/*', 'assets/data/dialogue/n[0-9]*', 'assets/data/npcs/nia.json', 'assets/data/npcs/*_later.json', 'assets/data/npcs/slime_pupil.json', 'tools/make_later_floors.py', 'tools/later_floor_plans.py', 'assets/data/story/endings.json', 'src/core/game/systems/story/ending_system*', 'src/game/src/main_sdl/developer_run*', 'tests/scenarios/later_*/*'],
     named('unit.monster_level_test', 'unit.memory_echo_test', 'data.later_floors', 'unit.tower_run_test', 'unit.ending_system_test', 'scenario.later_*', 'scenario.climb_cleared'),
     "Ten Years Later (docs/gameplay/49): monsters that follow a strong hero, the story locked or open, the hero whole after each ending"),
    (['src/core/game/nodes/game_node*'], named('unit.game_node_test', 'unit.main_screen_node_test', 'scenario.main_screen', 'scenario.title', 'scenario.stage_new_game', 'scenario.battle_won'),
     'the game as a tree of nodes (docs/project/14): its unit test, the main screen node, and a title, a floor and a battle the tree follows'),
    (['src/core/game/nodes/battle_node*', 'src/core/game/nodes/battle_state.h'], named('unit.battle_node_test', 'scenario.battle_won', 'scenario.battle_moment_dodge', 'scenario.battle_party'),
     'a fight as a node (docs/project/14): its unit test, a fight, its beat, a party'),
    (['src/core/game/nodes/stage_node*'], named('unit.stage_node_test', 'scenario.walk_3d', 'scenario.walk_first_person', 'scenario.walk_fog', 'scenario.walk_minimap', 'scenario.walk_run_away', 'scenario.walk_pad_hold'),
     'walking a floor as a node (docs/project/14): its unit test and the walking scenarios'),
    (['src/core/game/nodes/main_screen_node*'], named('unit.main_screen_node_test', 'scenario.main_screen', 'scenario.main_pick_chapter', 'scenario.main_chapter_confirm', 'scenario.smith_*'),
     'the main screen as a node (docs/project/14; docs/gameplay/27 §6): its unit test and scenarios'),
    (['tools/art/make_main_tower.py'], None, "paints the main screen's tower (docs/gameplay/27 §6; needs ComfyUI): no test, run it by hand"),
    (['tools/make_monster_attacks.py', 'src/core/game/systems/battle/battle_system*'], named('scenario.battle_moment_dodge', 'scenario.battle_moment_guard_only'), "a monster attack's beat (docs/gameplay/27 §2): its tests"),
    (['tools/stage3d/*', 'assets/media/stage3d/*', 'assets/data/stage3d.json', 'src/core/game/core/game_walk3d.cpp', 'src/core/game/systems/floor/walk_view3d*', 'src/game/src/floor_mesh.*'], named('scenario.walk_3d', 'scenario.walk_3d_far'), 'walking the floors in 3D (docs/gameplay/24): the 3D floor tests'),
    (['src/core/game/systems/floor/floor_scenery*', 'src/core/game/systems/floor/floor_props*', 'src/core/game/core/map_objects/monster_mood*',
      'src/game/src/floor_mesh.*', 'src/game/src/floor_shore.*', 'src/game/src/floor_glb.*', 'src/game/src/floor_relief.*', 'src/game/src/ground_mesh.*', 'src/game/src/grass_field.*', 'src/game/src/tree_field.*', 'src/game/src/battle_stage*', 'assets/data/stage3d.json',
      'src/core/game/systems/floor/walk_view3d*', 'assets/media/stage3d/scenery/*', 'tools/stage3d/make_scenery.py', 'tests/scenarios/floor_boxes/*'],
     named('unit.floor_scenery_test', 'scenario.floor_boxes', 'scenario.walk_3d'),
     "the floors' scenery (docs/gameplay/44): its layout and data, a box opened"),
    (['assets/data/dialogue/c1_smith_news.json', 'assets/data/dialogue/c1_sir_wobbles.json', 'assets/data/dialogue/c2_blacksmith.json',
      'assets/data/events/ch01/*', 'assets/data/story/floors/F01.stage.json', 'assets/data/story/floors/F02.stage.json',
      'src/core/game/core/map_objects*', 'src/core/game/core/game_story.cpp', 'src/core/game/systems/story/story_system*'],
     named('scenario.story_c1_smith_news', 'scenario.story_c1_smith_news_end', 'scenario.story_c1_wobbles_key', 'scenario.smith_cage_locked',
           'scenario.smith_cage_open'),
     "the blacksmith's cage on F02 and its key (docs/gameplay/30 §2): the chain's tests"),
    (['src/core/game/core/game_walk3d.cpp', 'src/core/game/systems/floor/walk_view3d*', 'src/core/game/core/game_scene_draw.cpp', 'src/core/game/systems/floor/walk_view3d*', 'assets/data/stage3d.json'],
     named('scenario.smith_cage_locked', 'scenario.walk_first_person', 'scenario.walk_fog'),
     'the 3D floor: the standing doors, the cage, the first-person default (docs/gameplay/29, 30)'),
    (['src/core/game/systems/hero/weapon_upgrade*', 'assets/data/weapon_upgrade.json', 'assets/data/items.json', 'assets/data/enemies.json',
      'assets/data/dialogue/blacksmith.json', 'src/core/game/core/game_tower.cpp', 'src/core/game/systems/story/story_system*', 'src/core/game/systems/ui/game_ui_system*', 'src/core/game/systems/hero/hero_progress*',
      'src/core/game/systems/battle/battle_system*', 'src/core/game/save/save_system.*', 'src/core/game/systems/ui/game_ui_system*',
      'assets/data/story/floors/F05.stage.json', 'assets/data/story/floors/F08.stage.json'],
     named('unit.weapon_upgrade_test', 'scenario.smith_*', 'scenario.battle_drops', 'scenario.store_sell', 'scenario.store_buy', 'scenario.battle_weapon_exp',
           'scenario.battle_weapon_level', 'scenario.climb_give_up', 'scenario.main_chapter_confirm', 'scenario.main_pick_chapter'),
     "the smith's weapon upgrades, the drops, the Sell tab, the chapter's confirm, giving up (docs/gameplay/30): their tests"),
    (['src/core/game/systems/battle/combat_system*', 'src/core/game/systems/battle/battle_system*', 'src/core/game/systems/battle/battle_system*', 'src/core/game/core/game.cpp'],
     named('unit.combat_system_test'), "a fight's timing rules (combat_system.h; docs/gameplay/27 §2.2): its unit test"),
    (['src/core/game/systems/battle/damage_formula*'],
     named('unit.damage_formula_test'), "the hit pipeline (damage_formula.h; docs/gameplay/32 §9.3): its unit test"),
    (['src/core/game/systems/battle/magic_book*', 'src/core/game/systems/battle/battle_system/battle_system_magic*', 'src/core/game/systems/ui/game_ui_system/battle_ui_controls*',
      'assets/data/magic.json', 'tools/make_magic.py', 'tests/scenarios/magic_*/*'],
     named('unit.magic_book_test', 'scenario.magic_*'),
     "the magic, its own object (magic_book.h; docs/gameplay/33): its unit test, a spell drawn and cast, a monster's poison spell, MP back (potion, spring, walking)"),
    (['src/core/game/systems/battle/skill_picker*', 'src/core/game/systems/battle/battle_commands*', 'src/core/game/systems/battle/battle_system/battle_system_commands*',
      'src/core/game/systems/ui/game_ui_system/battle_ui_controls*', 'tests/scenarios/skill_pick_*/*', 'tests/scenarios/battle_command_*/*'],
     named('unit.skill_picker_test', 'unit.battle_commands_test', 'scenario.skill_pick_*', 'scenario.battle_command_*', 'scenario.magic_cast_thunder'),
     "the battle's command menu (docs/gameplay/41; battle_commands.h, skill_picker.h): its unit tests, the monsters held while it is open, a move, a spell, a potion, Defend"),
    (['src/core/game/systems/battle/defend_stance*', 'src/core/game/core/names/guard_names.h', 'src/core/game/systems/hero/equipment_system*', 'tests/scenarios/battle_defend_*/*'],
     named('unit.defend_stance_test', 'unit.equipment_test', 'scenario.battle_defend_*'),
     "the Defend command's guard (defend_stance.h; docs/gameplay/41 §3): how long it lasts, with equipment, attacking under it"),
    (['src/core/game/systems/battle/foe_traits*', 'src/core/game/core/names/trait_names.h', 'src/core/game/systems/battle/battle_system/battle_system_traits*', 'tests/scenarios/battle_trait_*/*'],
     named('unit.foe_traits_test', 'scenario.battle_trait_*'),
     "the monsters' specials (foe_traits.h; docs/gameplay/34 §2.5): its unit test, and each special in a fight"),
    (['src/core/game/systems/battle/foe_closeup*', 'src/core/game/systems/battle/battle_system/battle_system_3d*',
      'src/core/game/systems/battle/battle_system/battle_system_moment*', 'src/core/game/systems/battle/battle_commands*', 'assets/media/ui/battle.rml', 'assets/media/ui/battle.rcss'],
     named('unit.foe_closeup_test', 'scenario.battle_command_cards', 'scenario.battle_moment_dodge'),
     "the camera close to the monster chosen or attacking, and the monsters' cards (foe_closeup.h; docs/gameplay/41 §5b): its unit test, a card touched, an attack dodged"),
    (['src/core/game/systems/ui/controls*', 'src/core/game/systems/plays/key_finger*', 'src/core/game/systems/battle/battle_system/battle_system_finger*',
      'src/game/src/game_session/session_controls.cpp', 'src/game/src/game_session/session_keys.cpp', 'src/game/src/main_sdl/app_gamepad.cpp', 'src/game/src/main_sdl/app_input.cpp',
      'assets/data/keymap.json', 'assets/media/ui/controls.*', 'tests/scenarios/controls_menu/*', 'tests/scenarios/controls_from_title/*', 'tests/scenarios/battle_gamepad/*'],
     named('unit.controls_test', 'unit.key_finger_test', 'unit.fp_pad_test', 'scenario.controls_menu', 'scenario.controls_from_title', 'scenario.battle_gamepad', 'scenario.walk_numpad', 'scenario.walk_pad_hold'),
     "the keys, the gamepad and the Controls screen (controls.h, controls_screen.h, key_finger.h; docs/gameplay/46): their unit tests, a key changed and saved, a fight with a gamepad"),
    (['src/core/game/systems/battle/dodge_game*', 'src/core/game/systems/battle/battle_system/battle_system_dodge*', 'src/core/game/core/names/dodge_names.h',
      'tools/model3d/make_cover_rocks.py', 'assets/media/actors3d/prop_cover_rock_*', 'assets/data/boss_ultimates.json', 'tests/scenarios/battle_dodge_*/*'],
     named('unit.dodge_game_test', 'scenario.battle_dodge_mash', 'scenario.battle_dodge_draw', 'scenario.battle_dodge_hide'),
     "the games that dodge an ultimate (docs/gameplay/57; dodge_game.h): tapping, drawing, hiding behind rocks, each played in a fight"),
    (['src/core/game/systems/battle/ultimate_show*', 'src/core/game/systems/battle/battle_system/battle_system_ultimate*', 'src/core/game/core/names/ultimate_names.h',
      'assets/data/boss_ultimates.json', 'assets/media/fx/ultimates.particle', 'assets/media/atlas/ultimate.*', 'art_raw/atlas/ultimate.atlasproj', 'assets/media/actors3d/boss_ult_clips.glb',
      'tools/battle3d/ultimates.py', 'tools/battle3d/make_ultimate_fx.py', 'tools/atlas/make_ultimate_sprites.py', 'tools/model3d/ultimate_poses.py', 'tests/scenarios/battle_boss_ultimate/*'],
     named('unit.ultimate_show_test', 'unit.actor3d_test', 'scenario.battle_boss_ultimate', 'scenario.battle_floor_boss', 'scenario.battle_special_down'),
     "the bosses' own ultimates (docs/gameplay/56; ultimate_show.h): each one's clip, effects and camera, a boss opening with its own, a special attack after its dodge"),
    (['src/core/game/systems/battle/hero_approach*', 'src/core/game/systems/battle/battle_system/battle_system_approach*', 'tests/scenarios/battle_jump_*/*'],
     named('unit.hero_approach_test', 'scenario.battle_jump_*', 'scenario.battle_play_slice'),
     "a close weapon jumps to its monster (docs/gameplay/41 §4; hero_approach.h): its unit test, there and back, its ultimate, without the 3D stage"),
    (['src/core/game/systems/battle/hero_voice*', 'tools/audio/hero_voice.json', 'assets/media/sfx/shout_*', 'assets/media/sfx/ult_*', 'src/core/game/core/names/climb_names.h', 'src/core/game/core/state/gauntlet_state.h'],
     named('unit.hero_voice_test', 'unit.audio_ogg_test', 'scenario.battle_music_s*', 'scenario.boss_gauntlet_next'),
     "the hero's shouts with his attacks and ultimates, and a sequence's music (docs/gameplay/42 §9.3, §9.4; hero_voice.h): each weapon's own, the shipped sounds, a kill in a sequence and alone"),
    (['src/core/game/systems/tower/climb_start*', 'src/core/game/core/names/climb_names.h', 'src/core/game/systems/story/story_system/story_system_tower.cpp', 'src/core/game/nodes/main_screen_node*', 'src/core/game/systems/story/story_signals.h',
      'src/core/game/core/state/tower_state.h', 'src/core/game/systems/ui/game_ui_system/main_screen.cpp', 'assets/data/tower_run.json', 'assets/media/ui/main.*', 'tests/scenarios/climb_*/*'],
     named('unit.climb_start_test', 'unit.main_screen_node_test', 'unit.tower_run_test', 'unit.dungeon_run_test', 'scenario.climb_*', 'scenario.main_chapter_confirm'),
     "where a climb starts and ends (docs/gameplay/27 §3.6, 30 §5; climb_start.h): the first floor or the highest reached, back to town"),
    (['assets/data/dialogue/c2_blacksmith*.json', 'tests/scenarios/smith_*/*'], named('scenario.smith_*', 'scenario.cinematic_smith'), "the blacksmith's rescue (docs/gameplay/48 §9): his cage, his scene, his talk"),
    (['src/core/game/systems/battle/battle_places*', 'src/core/game/systems/battle/battle_music*', 'src/core/game/systems/battle/battle_materials*', 'src/core/game/systems/battle/boss_show*',
      'src/core/game/systems/battle/battle_system/battle_system_boss*', 'tests/scenarios/battle_boss_phase/*',
      'src/core/game/systems/battle/battle_system/battle_system_scene*', 'assets/media/battle3d/*', 'tests/scenarios/battle_music*/*'],
     named('unit.battle_places_test', 'unit.battle_music_test', 'unit.battle_materials_test', 'unit.boss_show_test', 'scenario.battle_boss_phase', 'scenario.battle_boss_intro', 'scenario.battle_music*', 'scenario.battle_3d', 'scenario.battle_boss_3d'),
     "where a fight is, what it sounds like, what a monster is made of (docs/gameplay/42 §4, §6.1, §9): their unit tests, the music by boss, a fight and a boss in 3D"),
    (['src/core/game/systems/battle/blow_queue*', 'src/core/game/systems/battle/hero_blow.h', 'src/core/game/systems/battle/battle_system/battle_system_blow*', 'tests/scenarios/battle_blow_*/*'],
     named('unit.blow_queue_test', 'scenario.battle_blow_*'),
     "a hit is one moment (docs/gameplay/42 §6.1; blow_queue.h): its unit test, a sword's cuts and an arrow landing with their hits"),
    (['src/core/game/systems/battle/battle_shots*', 'src/core/game/systems/battle/battle_system/battle_system_shots*', 'src/core/game/systems/battle/battle_system/battle_system_3d*',
      'tests/scenarios/battle_shot_*/*'],
     named('unit.battle_shots_test', 'scenario.battle_shot_*'),
     "the camera behind the hero while he shoots (docs/gameplay/41 §5; battle_shots.h): its unit test, a shot on one monster, a spell on a group"),
    (['src/core/game/systems/ui/announce*', 'src/core/game/core/game_events.h', 'src/core/game/core/game_calls.cpp',
      'src/core/game/core/map_objects*', 'src/core/game/systems/story/story_system*', 'src/core/game/systems/hero/hero_progress*',
      'src/core/game/systems/floor/floor_rules*', 'src/core/game/systems/battle/battle_system.cpp'],
     named('unit.announce_test', 'scenario.chest_*', 'scenario.events_stairs_where', 'scenario.notice_stair_unlock', 'scenario.walk_treasure_quest'),
     "important news as a dialog with OK (announce.h; the owner, 2026-12-18): its unit test, the dialogs a chest, an event and the stairs show"),
    (['src/core/game/systems/ui/store_build*', 'src/core/game/systems/ui/game_ui_system/store.cpp', 'src/core/game/systems/ui/game_ui_system/screens_ui*',
      'src/core/game/core/state/shop_state.h', 'src/core/game/systems/story/story_signals.h', 'assets/data/store.json',
      'assets/data/events/weapons/*', 'assets/media/ui/store.*', 'tools/make_weapon_unlocks.py', 'tests/scenarios/store_build_*/*'],
     named('unit.store_build_test', 'scenario.store_*'),
     "weapons the store builds from a material a monster gives (store_build.h; the owner, 2026-12-19): its unit test and data check, the locked card's dialog, the monster's unlock dialog"),
    (['src/core/game/systems/floor/chest_book*', 'src/core/game/systems/floor/floor_rules_chests*', 'src/core/game/systems/floor/floor_rules_behaviors*',
      'src/core/game/core/map_objects*', 'src/core/game/systems/story/story_system*', 'src/core/game/core/game_story*',
      'src/core/game/systems/ui/game_ui_system/event_log*', 'assets/data/chests.json', 'assets/data/events/chests/*',
      'tools/make_chests.py', 'tests/scenarios/chest_*/*'],
     named('unit.chest_book_test', 'scenario.chest_*'),
     "the locked chests a boss reveals (Q32; chest_book.h, data/chests.json): its unit test with the data, the reveal after the battle, a chest opened"),
    (['tests/scenarios/battle_greatsword/*'], named('scenario.battle_greatsword', 'unit.weapon_play_test'),
     "the two-handed sword (Q59-Q63): its chain in battle, its data's rules"),
    (['src/core/game/systems/hero/hero_progress*', 'src/core/game/systems/hero/item_book*', 'src/core/game/core/map_objects*',
      'src/core/game/systems/story/story_system*', 'assets/data/items.json', 'assets/data/store.json', 'art_raw/sprites/potion_mp.png',
      'art_raw/sprites/mana_spring.png'],
     named('unit.inventory_objects_test', 'scenario.magic_mana_spring', 'scenario.magic_walk_mp_*'),
     "MP back (docs/gameplay/33 §2, Q181): the potion's and the spring's MP, walking with a staff or wand"),
    (['tools/balance/make_autoplay_report*', 'assets/data/balance_targets.json'],
     named('tools.autoplay_report', 'battle_editor.auto_tab'), "the auto-play analysis page and its targets (docs/gameplay/34 §7): made from made-up runs"),
    (['src/core/game/systems/hero/player_stats*', 'src/core/game/systems/hero/level_table_test.cpp', 'src/core/game/systems/ui/player_menu_rules.h',
      'assets/data/stats.json', 'tools/balance/*'],
     named('unit.level_table_test'),
     "the hero's level table (stats.json levelUp.table, docs/gameplay/34 §2): its unit test"),
    (['src/core/game/systems/auto/*', 'src/core/game/core/game_auto.cpp', 'assets/data/autoplay.json', 'src/core/game/systems/battle/battle_system/battle_system_auto.cpp',
      'src/core/game/systems/plays/touch_play*', 'src/core/game/systems/battle/attack_moment*', 'src/core/game/core/game_states.cpp'],
     named('unit.auto_pilot_test', 'unit.run_record_test', 'unit.run_states_test', 'unit.run_progress_test', 'unit.monster_tuner_test', 'unit.replay_browser_test', 'sim.autoplay_repeat', 'sim.autoplay_target',
           'battle_editor.auto_tab'),
     "auto-play, its panel, its offscreen runs, record, replay, saved states and tuning (docs/gameplay/34 §3-§8): unit tests, a run repeated and replayed"),
    (['tests/sim/autoplay_target.py', 'tests/sim/quick_checks/*', 'tools/quick_check.cmd', 'assets/data/chests.json', 'src/core/game/systems/floor/floor_rules_chests.cpp',
      'src/core/game/systems/floor/chest_book*', 'src/game/src/game_session/session_keys.cpp', 'src/game/src/game_session/session_frame.cpp'],
     named('sim.autoplay_target'),
     "quick checks (docs/gameplay/34 §3.7): a new game played by itself to its target (chest_f05 opened)"),
    (['tests/sim/*', 'src/game/src/game_session*', 'src/game/src/main_sdl*', 'src/core/game/systems/battle/battle_system.*',
      'tools/balance/run_profiles*', 'cmake/TomsDependencies.cmake'],
     named('sim.autoplay_repeat'),
     "the offscreen run (--sim: updates only, seeded; docs/gameplay/34 §4): the same seed twice, and drawn, give the same run; its replay goes the same way"),
    (['src/core/game/systems/story/mission_system*', 'src/core/game/systems/story/story_system.*', 'src/core/game/systems/ui/mini_map*',
      'assets/data/missions.json', 'tests/scenarios/walk_treasure_quest/*', 'assets/data/story/floors/F12.stage.json'],
     named('unit.mission_test', 'unit.mini_map_test', 'scenario.walk_treasure_quest'),
     "quests with no giver (startOnFloor, autoClaim) and the mini map's \"!\" for a quest's monster (docs/gameplay/34 §8)"),
    (['tools/make_qingxiao_fx.py'], named('particle.check_battle'), "the magic knife's effects in battle.particle (docs/gameplay/47): their check"),
    (['tools/model3d/make_magic_knife.py', 'tools/model3d/make_war_hammer.py', 'assets/media/actors3d/weapon_magic_knife.glb', 'src/core/game/systems/plays/combo_play*', 'src/core/game/systems/plays/gesture*', 'src/core/game/systems/plays/magic_knife_test.cpp', 'src/core/game/systems/ui/game_ui_system/touch_play_ui*',
      'src/core/game/systems/battle/battle_system/battle_system_play.cpp', 'src/core/game/systems/battle/battle_system/battle_system_hero.cpp',
      'assets/data/special_moves.json', 'assets/data/weapon_play.json', 'tests/scenarios/battle_magic_knife_bar/*', 'tests/scenarios/battle_ultimate_hexagram/*',
      'tests/scenarios/battle_ultimate_comet/*', 'tests/scenarios/battle_ultimate_shadow_dance/*',
      'tests/scenarios/battle_ultimate_mountain_breaker/*', 'src/core/game/systems/battle/battle_system/battle_system_skills.cpp'],
     named('unit.magic_knife_test', 'unit.combo_play_test', 'unit.play_blocks_test', 'scenario.battle_magic_knife_bar', 'scenario.battle_ultimate_hexagram',
           'scenario.battle_ultimate_comet', 'scenario.battle_ultimate_shadow_dance', 'scenario.battle_ultimate_mountain_breaker'),
     "the magic knife: its bar that cuts at each point and its six-pointed star (docs/gameplay/47)"),
    (['src/core/game/systems/plays/hint_bar*', 'src/core/game/systems/plays/touch_play*', 'src/core/game/systems/plays/play_type.h', 'src/core/game/core/names/play_names.h',
      'src/core/game/systems/plays/key_finger*', 'src/core/game/systems/plays/weapon_play*', 'src/core/game/systems/ui/game_ui_system/touch_play_ui*',
      'src/core/game/systems/battle/battle_system/battle_system_play.cpp', 'src/core/game/systems/battle/battle_system/battle_system_hero.cpp', 'assets/data/weapon_play.json',
      'assets/media/ui/battle/tap_*.png', 'tools/art/make_cue_icons.py', 'tests/scenarios/battle_daggers_*/*'],
     named('unit.hint_bar_test', 'unit.touch_play_test', 'unit.key_finger_test', 'scenario.battle_daggers_combo', 'scenario.battle_daggers_stop'),
     "the twin daggers' bar of hints (docs/gameplay/54): the bar itself, a full row of cuts, and one that a miss stops"),
    (['tools/make_magic_fx.py', 'tools/battle3d/make_*_fx.py'], named('particle.check_battle'), "the magic's effects in battle.particle (docs/gameplay/33 §7): their check"),
    (['tools/make_magic_sfx.py'], named('unit.audio_ogg_test'), "it writes the magic's sounds (docs/gameplay/33 §7)"),
    (['src/core/game/systems/floor/quick_kill*', 'src/core/game/core/game_quick_kill.cpp', 'src/core/game/core/names/quick_names.h', 'tests/scenarios/walk_quick_kill*/*'],
     named('unit.quick_kill_test', 'scenario.walk_quick_kill*'), "a far weaker monster cut down on the map (docs/gameplay/58)"),
    (['src/core/game/systems/floor/run_away*', 'src/core/game/systems/floor/floor_rules*', 'assets/data/monster_behaviors.json',
      'tests/scenarios/walk_run_away/*'],
     named('unit.run_away_test', 'scenario.walk_run_away', 'scenario.walk_treasure_quest'), "monsters that move by a behaviour (docs/gameplay/31): the run-away brain, F02's loot runner"),
    (['src/core/game/systems/ui/gameplay_debug*', 'src/core/game/save/game_settings.*', 'assets/data/stage3d.json',
      'tests/scenarios/menu_debug_gameplay/*', 'tests/scenarios/walk_saved_debug/*'],
     named('unit.gameplay_debug_test', 'scenario.menu_debug_gameplay', 'scenario.walk_saved_debug', 'scenario.walk_first_person'),
     "System > Debug: gameplay, its own object (gameplay_debug.h; docs/gameplay/29 §2): its unit test and scenarios"),
    (['src/core/game/systems/hero/item_said*', 'src/core/game/systems/story/story_system/story_system_items.cpp', 'src/core/game/systems/ui/game_ui_system/player_menu.cpp', 'tests/scenarios/item_use_toast*/*'],
     named('unit.item_said_test', 'scenario.item_use_toast', 'scenario.battle_command_item'),
     "a used item says the new numbers (item_said.h): its unit test, the bag and a fight's potion"),
    (['src/core/game/systems/floor/door_gate*', 'src/core/game/systems/floor/floor_rules.*', 'src/core/game/core/map_objects/map_kinds.cpp', 'tests/scenarios/door_gate*/*'],
     named('unit.door_gate_test', 'scenario.door_gate_wide', 'scenario.door_gate_tall'),
     "a key door of several tiles is one gate (door_gate.h): its unit test and scenarios"),
    (['src/core/game/systems/floor/walk_camera*', 'src/core/game/systems/floor/walk_view3d.cpp', 'assets/data/stage3d.json', 'assets/data/keymap.json', 'tests/scenarios/walk_camera*/*'],
     named('unit.walk_camera_test', 'scenario.walk_camera_button', 'scenario.walk_camera_near', 'scenario.walk_camera_intro'),
     "the walking camera's levels, its own object (walk_camera.h; docs/gameplay/45): its unit test and scenarios"),
    (['src/core/game/systems/ui/mini_map*', 'src/core/game/systems/ui/map_icons*','src/core/game/core/game_walk3d.cpp', 'src/core/game/systems/floor/walk_view3d*', 'src/core/game/core/game_input.cpp', 'src/core/game/systems/floor/floor_rules*', 'assets/data/stage3d.json',
      'tests/scenarios/walk_minimap*/*'],
     named('unit.mini_map_test', 'scenario.walk_minimap', 'scenario.walk_minimap_zoom', 'scenario.walk_minimap_toggle', 'scenario.walk_minimap_walked', 'scenario.walk_minimap_split', 'scenario.walk_minimap_cleared', 'scenario.walk_minimap_stairs'),
     "the 3D floor's mini map, its own object (mini_map.h; docs/gameplay/29 §3b): its unit test and scenarios"),
    (['src/core/game/systems/battle/battle_system/battle_system_play.cpp', 'assets/media/ui/battle.rml', 'tests/scenarios/battle_tap_anywhere/*'],
     named('scenario.battle_tap_anywhere'), "the attack track asks for timing only: a click anywhere counts (docs/gameplay/17)"),
    (['src/core/game/systems/battle/attack_moment*', 'src/core/game/systems/battle/attack_tempo*', 'src/core/game/systems/battle/foe_wind_up*', 'src/core/game/systems/battle/battle_system*'],
     named('unit.attack_moment_test', 'unit.attack_tempo_test', 'unit.foe_wind_up_test', 'scenario.battle_enemy_attack', 'scenario.battle_moment_dodge', 'scenario.battle_moment_guard_only'),
     "a monster attack's beat, its own object (attack_moment.h; docs/gameplay/27 §2): its unit test and scenarios"),
    (['src/core/game/systems/hero/attribute_guide*', 'src/core/game/core/names/hero_names.h', 'src/core/game/systems/hero/player_stats*', 'assets/data/stats.json', 'assets/media/ui/player.rml', 'assets/media/ui/player.rcss'],
     named('unit.attribute_guide_test', 'unit.player_menu_test', 'scenario.menu_status', 'scenario.menu_weapon_info'),
     "what an attribute's point does, and for which weapon (attribute_guide.h; docs/gameplay/03 §3b)"),
    (['src/core/game/systems/ui/weapon_info*', 'src/core/game/systems/ui/game_ui_system/player_menu*', 'src/core/game/systems/ui/game_ui_system/item_detail_ui.cpp',
      'assets/media/ui/player.rml', 'assets/media/ui/player.rcss', 'tests/scenarios/menu_weapon_info/*'],
     named('unit.weapon_info_test', 'scenario.menu_weapon_info'),
     "a weapon's details, the player menu's Info button (weapon_info.h; docs/gameplay/30 §1c): its unit test and its scenario"),
    (['src/core/game/systems/hero/item_book*', 'src/core/game/systems/hero/player_stats*', 'src/core/game/systems/hero/weapon_levels*',
      'src/core/game/systems/hero/owned_gear*', 'src/core/game/systems/hero/inventory_objects_test.cpp', 'src/core/game/systems/hero/hero_progress*'],
     named('unit.inventory_objects_test', 'scenario.menu_items', 'scenario.menu_status', 'scenario.menu_gear', 'scenario.store_buy',
           'scenario.battle_weapon_exp', 'scenario.smith_upgrade'),
     "items, stats, weapon levels, gear: objects of their own (item_book.h, player_stats.h, weapon_levels.h, owned_gear.h): their unit test and scenarios"),
    (['src/core/game/cloud/*', 'src/core/engine/sha256*', 'src/core/game/core/game_cloud.cpp', 'src/core/game/core/names/cloud_names.h', 'assets/data/cloud.json'],
     named('unit.cloud_save_test', 'unit.cloud_platform_test', 'unit.sha256_test', 'unit.title_screen_test'),
     "the saves in the player's Google Drive (docs/gameplay/59): a fake Drive in memory, the sign-in, the timer, two saves that went on apart"),
    (['src/core/game/save/save_*', 'src/core/game/core/names/save_names.h', 'src/core/game/core/state/save_state.h', 'assets/data/save.json', 'tests/scenarios/save_*/*'],
     named('unit.save_store_test', 'unit.save_test', 'unit.title_screen_test', 'scenario.save_*', 'scenario.title*'),
     'the save folders (docs/gameplay/55): a power cut at every step, the writer, when it writes, the slots on the title'),
    (['src/core/engine/perf_record*', 'src/core/engine/resource_log*', 'src/game/src/main_sdl/perf_run*', 'src/game/src/main_sdl/run_video*'],
     named('unit.perf_record_test', 'unit.resource_test'),
     "a run's performance recorded (docs/engine/35): the record, what was loaded and let go"),
    (['tools/balance/make_perf_report*', 'tools/balance/perf_report_page.html'], named('tools.perf_report', 'battle_editor.auto_tab'),
     "a recorded run's page (docs/engine/35), from a made-up record, and made by the editor"),
    (['src/core/engine/memory_keeper*', 'src/core/game/core/game_memory.cpp', 'src/core/game/core/names/memory_names.h', 'assets/data/memory.json',
      'src/game/src/game_session/session_memory.cpp', 'src/engine/src/system_memory.*', 'src/engine/src/video_memory.*'],
     named('unit.memory_keeper_test', 'unit.resource_test', 'unit.actor3d_test', 'scenario.main_town', 'scenario.battle_boss_3d'),
     'unused things let go, by time, scene and how full the memory is (docs/engine/33): its unit test, the two caches, the town and a 3D fight'),
    (['src/core/engine/perf_window*', 'src/core/engine/perf.h'],
     named('unit.perf_window_test'),
     "the performance checker's window (F4), its own object (perf_window.h; docs/engine/25): its unit test"),
    (['src/core/game/core/map_objects*', 'src/core/game/core/game_input.cpp', 'src/core/game/systems/floor/floor_rules*', 'tests/scenarios/walk_bump_*'],
     named('scenario.walk_bump_npc', 'scenario.walk_bump_monster'),
     'walking into an NPC or a monster: it talks or fights, the hero stays on his own tile (the owner, 2026-12-07)'),
    (['src/core/game/systems/ui/overlays*', 'assets/media/ui/dialogs.*', 'assets/media/ui/dialogue.*', 'tests/scenarios/notice_then_talk/*'], named('unit.overlays_test', 'scenario.notice_then_talk'), 'what is open over the world (docs/project/14 §9): its unit test'),
    (['src/core/game/systems/floor/hero_mover*', 'src/core/game/core/game_input.cpp', 'src/core/game/systems/floor/floor_rules*', 'tests/scenarios/walk_numpad/*'],
     named('unit.hero_mover_test', 'scenario.walk_numpad', 'scenario.walk_pad_hold', 'scenario.walk_first_person',
           'scenario.walk_bump_npc', 'scenario.walk_bump_monster', 'scenario.walk_3d'),
     "walking by the player's input, its own object (hero_mover.h): held arrows, click-to-move, the first-person step"),
    (['src/core/game/systems/dungeon/*', 'src/core/game/systems/dungeon/*/*', 'src/core/game/systems/floor/run_away*', 'src/core/game/systems/floor/floor_rules*', 'src/core/game/core/state/gauntlet_state.h', 'assets/data/dungeon.json', 'tests/scenarios/walk_maze_*/*', 'tests/scenarios/walk_dungeon_*/*', 'src/core/game/core/game_dungeon.cpp', 'assets/data/stages/M01.json', 'assets/data/events/dungeon/*', 'assets/data/dialogue/d_*.json', 'src/core/game/core/stage.h', 'src/core/game/core/state/maze_visit.h',
      'src/core/game/systems/floor/hero_mover*', 'src/core/game/systems/floor/walk_view3d*', 'src/game/src/floor_mesh*', 'src/game/src/floor_shore*'],
     named('unit.maze_maker_test', 'unit.maze_filler_test', 'unit.dungeon_run_test', 'scenario.walk_dungeon_themes', 'scenario.walk_dungeon_first_boss', 'scenario.walk_dungeon_floor', 'scenario.walk_dungeon_boss', 'scenario.walk_dungeon_saved', 'scenario.walk_dungeon_story', 'unit.wall_outline_test', 'unit.hero_mover_test', 'unit.mini_map_test',
           'scenario.walk_maze_halls', 'scenario.walk_maze_caves', 'scenario.walk_maze_leave', 'scenario.walk_maze_fight', 'scenario.walk_maze_join', 'scenario.walk_maze_join_lost', 'scenario.walk_maze_vault', 'unit.run_away_test', 'scenario.walk_3d'),
     "the dungeon tower's random mazes (docs/gameplay/38): 1,000 of each shape against the rules, their smooth walls, walked at 45 degrees"),
    (['src/core/game/systems/ui/fp_pad*', 'tests/scenarios/walk_pad_hold/*'],
     named('unit.fp_pad_test', 'scenario.walk_pad_hold', 'scenario.walk_first_person'),
     "the first-person view's arrows on the screen, its own object (fp_pad.h; docs/gameplay/29 §1): its unit test and scenarios"),
    (['src/core/game/core/view_cull*', 'src/core/engine/view_box.h', 'src/core/game/core/game_walk3d.cpp', 'src/core/game/systems/floor/walk_view3d*', 'assets/data/stage3d.json'],
     named('unit.view_cull_test', 'scenario.walk_fog', 'scenario.walk_first_person'), "what the 3D floor leaves out of a frame (docs/gameplay/24 §8): the view and fog checks, the walking scenarios"),
    (['src/core/game/core/fog_seen*', 'tests/scenarios/walk_fog/*', 'assets/data/stage3d.json', 'src/core/game/core/game_walk3d.cpp', 'src/core/game/systems/floor/walk_view3d*'],
     named('unit.fog_seen_test', 'scenario.walk_fog'), "the floor's fog (docs/gameplay/28): its seen tiles, the fog scenario"),
    (['src/core/game/core/game_walk3d.cpp', 'src/core/game/systems/floor/walk_view3d*', 'src/core/game/core/game_input.cpp', 'src/core/game/systems/floor/floor_rules*', 'assets/data/stage3d.json', 'tests/scenarios/walk_first_person/*', 'tests/scenarios/walk_numpad/*',
      'tests/scenarios/walk_pad_hold/*', 'src/game/src/game_session*', 'src/game/src/main_sdl*'],
     named('scenario.walk_first_person', 'scenario.walk_numpad', 'scenario.walk_pad_hold', 'scenario.walk_minimap', 'scenario.walk_minimap_zoom', 'scenario.walk_minimap_toggle', 'scenario.walk_minimap_walked'), 'the first-person view (docs/gameplay/29): its scenarios (a held screen arrow: walk_pad_hold)'),
    (['src/core/game/systems/ui/game_ui_system*', 'src/core/game/core/game_scene_draw.cpp', 'src/core/game/systems/floor/walk_view3d*', 'tests/scenarios/menu_debug_gameplay/*', 'tests/scenarios/walk_saved_debug/*', 'src/core/game/save/game_settings.*'],
     named('scenario.menu_debug_gameplay', 'scenario.walk_saved_debug'), "Settings' view row (docs/gameplay/29): its scenario"),
    (['src/core/game/save/graphics_options*', 'src/core/game/save/game_settings.*', 'tests/scenarios/menu_settings_graphics/*',
      'tests/scenarios/menu_settings_quality/*', 'src/core/game/systems/ui/graphics_level*', 'src/core/game/systems/ui/game_ui_system*', 'src/core/game/core/game_scenario*'],
     named('unit.graphics_options_test', 'unit.save_test', 'scenario.menu_settings_graphics', 'scenario.menu_settings_quality'),
     "Settings > Graphics (docs/engine/27): the choices, the device defaults, settings.json, the Settings rows"),
    (['src/core/game/systems/ui/title_song*', 'src/core/game/core/game_song.cpp', 'src/core/game/core/names/song_names.h', 'assets/data/title_song.json', 'tests/scenarios/title_song/*', 'tests/stream/title_song/*'],
     named('unit.title_song_test', 'unit.title_screen_test', 'scenario.title_song', 'stream.title_song'), "the title's song (docs/gameplay/52): asked, downloaded, played, the sea by night"),
    (['src/core/game/ui/title_screen.*', 'src/core/game/systems/ui/game_ui_system*', 'src/core/game/core/game_assets.cpp'],
     named('unit.title_screen_test', 'scenario.title'), "the title's pages and their rows (Settings > Graphics too, docs/engine/27)"),
    (['tools/check_exe_dlls.py'], None, 'checks every built exe for missing DLLs (docs/project/02 §7): no test, it is the check'),
    (['tools/naming/check_names.py', 'src/core/game/core/game_names.h', 'src/core/game/core/field_keys.h', 'src/core/game/core/names/*',
      'src/core/game/core/ui_names.h'], named('lint.game_names'), 'no hard-coded name in the game code (docs/project/12 §7): its check'),
    (['tools/make_text_keys.py', 'src/core/game/core/text_keys.h'], named('data.text_keys_up_to_date', 'lint.game_names'),
     'text_keys.h, made from text.json (docs/project/12 §7): it is up to date, and the code uses it'),
    (['tools/gdd/*', 'docs/gdd/*'], named('data.gdd_up_to_date', 'unit.damage_formula_test'),
     'the game design wiki (docs/gdd/, tools/gdd/make_gdd.py): it is what the data gives, and its damage examples are the game\'s'),
    (['tools/naming/check_design_size.py'], named('lint.design_size'), 'no design resolution written in the code (docs/gameplay/12 §2.1): its check'),
    (['tools/naming/*'], None, 'the C++ naming renamer (docs/project/12 §6): no test; the build checks what it renamed'),
    (['art_raw/*'], ATLAS, 'raw art (sprite PNGs): the atlas checks'),
    (['assets/media/atlas/*'], any_of(ATLAS, is_game_smoke_d3d11), 'atlas files: atlas checks + game screenshots'),
    (['docs/examples/ui_tutorial/*', 'docs/gameplay/10_UI_EDITOR.md', 'docs/gameplay/zh_TW/10_UI_EDITOR.md'], named('ui_editor.selftest', 'smoke.ui_editor'),
     "the UI editor's tutorial and its practice screen (the editor opens them from Help)"),
    (['src/editor/src/uied_*'], named('ui_editor.selftest', 'smoke.ui_editor'), 'the UI editor (ui_editor)'),
    (['src/editor/src/bed_*', 'tools/battle_editor/*'], named('battle_editor.selftest', 'smoke.battle_editor', 'battle_editor.auto_tab'),
     'the battle editor (battle_editor, docs/gameplay/13), its test setups, its Auto-play tab by clicks (docs/gameplay/34 §6.6)'),
    (['src/editor/src/bgfx_viewport*'],
     named('ui_editor.selftest', 'smoke.ui_editor', 'battle_editor.selftest', 'smoke.battle_editor'),
     'the game viewport ui_editor and battle_editor share'),
    (['src/editor/*'], None, 'the Qt editors beside the game (ui_editor, battle_editor): their tests are selected by their own rules'),
    (['tools/studio_common/*'], named('atlas.core', 'anim.*', 'particle.*', 'font.*', 'studio.*', 'stage_editor.*'),
     'the Qt editors: their checks'),
    # the renderer
    (['src/engine/src/bgfx_*', 'src/engine/src/embedded_shaders*', 'src/engine/src/shared_*', 'src/engine/CMakeLists.txt',
      'src/engine/shaders/varying.def.sc', 'src/engine/shaders/*.sh'],
     any_of(is_smoke, named('unit.gltf_*')), 'the shared renderer: every screenshot, every backend'),
    (['src/engine/*'], is_game_smoke, 'the 2D / UI renderer: the game screenshots, every backend'),
    # engine core, then the game
    (['src/core/engine/resource*', 'src/core/engine/render_object*'], 'ENGINE_RES',
     'the resource cache and render objects: engine unit tests + the clip / effect previews + the game'),
    (['src/core/engine/*'], 'ENGINE', 'engine core: the engine unit tests + the game'),
    # tools/add_stage_uids.py writes the stage files' object ids (docs/gameplay/05_SAVE_SYSTEM.md)
    (['src/core/game/*', 'src/game/*', 'assets/*', 'tools/add_stage_uids.py',
      'tools/redesign_floors.py'], 'GAME',
     'the game: its unit tests + its screenshots (D3D11)'),
]


def git(*args):
    return subprocess.run(['git', *args], cwd=ROOT, capture_output=True, text=True, encoding='utf-8').stdout


def changed_files(since):
    files = set(l for l in git('diff', '--name-only', since or 'HEAD').splitlines() if l)
    for line in git('status', '--porcelain', '--untracked-files=all').splitlines():
        if line.startswith('??'):
            files.add(line[3:].strip().strip('"'))
    return sorted(f.replace('\\', '/') for f in files)


def unit_sources():
    """unit test name -> its source path under src/core (from tests/CMakeLists.txt's TOMS_UNIT_TESTS)."""
    text = open(os.path.join(ROOT, 'tests', 'CMakeLists.txt'), encoding='utf-8').read()
    m = re.search(r'set\(TOMS_UNIT_TESTS(.*?)\)', text, re.S)
    out = {}
    for path in (m.group(1).split() if m else []):
        out[path.split('/')[-1]] = path
    return out


def list_tests(ctest, preset):
    out = subprocess.run([ctest, '--preset', preset, '-N', '--show-only=json-v1'], cwd=ROOT,
                         capture_output=True, text=True, encoding='utf-8').stdout
    data = json.loads(out[out.index('{'):])
    srcs = unit_sources()
    tests = []
    for t in data.get('tests', []):
        props = {p['name']: p['value'] for p in t.get('properties', [])}
        golden = next((c.split('=', 1)[1].replace('\\', '/').split('/')[-1] for c in t.get('command', [])
                       if c.startswith('-DGOLDEN=')), '')
        short = t['name'].split('.', 1)[-1]
        tests.append({'name': t['name'], 'labels': props.get('LABELS', []), 'golden': golden,
                      'src': srcs.get(short, '') if t['name'].startswith('unit.') else ''})
    return tests


def tests_cmake_changes(since, tests):
    """The tests tests/CMakeLists.txt's changed lines name, directly or through a variable they set."""
    diff = git('diff', '-U0', since or 'HEAD', '--', 'tests/CMakeLists.txt')
    lines = [l[1:] for l in diff.splitlines() if l[:1] in '+-' and not l.startswith(('+++', '---'))]
    lines = [l for l in lines if l.strip() and not l.strip().startswith('#')]
    text = open(os.path.join(ROOT, 'tests', 'CMakeLists.txt'), encoding='utf-8').read()
    picked = set()
    for l in lines:
        for t in tests:
            short = t['name'].split('.', 1)[-1]
            if re.search(r'(?<![\w])' + re.escape(short) + r'(?![\w])', l):
                picked.add(t['name'])
        for var in re.findall(r'set\((\w+)', l):   # a variable the tests use, e.g. ${_pm_give}
            for line in text.splitlines():
                if '${' + var + '}' in line:
                    m = re.match(r'\s*toms_\w+\((\w+)', line)
                    if m:
                        picked.update(t['name'] for t in tests if t['name'].split('.', 1)[-1] == m.group(1))
    return picked


def select(files, tests, since):
    chosen, unmapped = {}, []
    folders, folder_files = test_folders()
    not_test_data = []   # folders under tests/ that test_folders.json does not list

    def take(pred, why):
        for t in tests:
            if pred(t):
                chosen.setdefault(t['name'], why)

    def game(f, why):
        take(GAME_UNIT, why)
        if f.endswith(('.cpp', '.h')):   # no hard-coded name in the game's C++ (docs/project/12 §7)
            take(named('lint.game_names'), why)
        if f == 'assets/data/text.json':   # text_keys.h must still be text.json's (tools/make_text_keys.py)
            take(named('data.text_keys_up_to_date', 'lint.game_names'), why)
        if f.startswith(('assets/data/', 'assets/media/ui/')):   # text: the UI font must have it
            take(named('data.ui_font_covers_text'), why)
        if f.startswith('assets/data/'):   # the design wiki (docs/gdd/) is built from the data: still up to date
            take(named('data.gdd_up_to_date'), why)
        if f.startswith('assets/data/'):   # the native stage editor reads every floor, type and event (and the index)
            take(named('unit.stage_core_test'), why)
        if f in ('assets/data/weapon_trial.json', 'assets/data/store.json', 'assets/data/weapon_play.json',
                 'src/core/game/systems/plays/weapon_play_test.cpp'):   # the trial offers no store-built weapon
            take(named('unit.weapon_play_test'), why)
        if f in ('assets/data/enemies.json', 'assets/data/weapon_play.json', 'assets/data/stats.json'):
            take(named('battle_editor.selftest'), why)   # the battle editor writes these back in their own layout
        base = os.path.basename(f).lower()
        narrowed = [p for rx, p in GAME_SMOKE_BY_NAME if rx.search(base)]
        take(any_of(*narrowed) if narrowed else any_of(is_game_smoke_d3d11, is_scenario), why)

    names = {t['name'] for t in tests}
    for f in files:
        if f.startswith(('src/', 'tools/', 'tests/')) and f.endswith(('.cpp', '.h', '.cmake', 'CMakeLists.txt')):   # (docs/gameplay/12 §2.1)
            take(named('lint.design_size'), f + ': no design resolution written in the code')
        # a scenario folder (tests/scenarios/<name>/...): just that scenario; the shared files and the runner: all of them
        if f.startswith('tests/scenarios/'):
            parts = f.split('/')
            if len(parts) > 3 and 'scenario.' + parts[2] in names:
                take(named('scenario.' + parts[2]), f + ': its scenario')
            else:
                take(is_scenario, f + ': shared by the scenarios (or their runner): every scenario')
            continue
        # a folder under tests/: test_folders.json decides (a file entry first, then its folder; unlisted -> nothing)
        if f.startswith('tests/') and f.count('/') >= 2:
            rel = f[len('tests/'):]
            entry = folder_files.get(rel) or folders.get(rel.split('/', 1)[0])
            if entry:
                take(folder_pred(entry.get('tests', []), f), f + ': ' + entry.get('why', TEST_FOLDERS_FILE))
            else:
                top = 'tests/' + rel.split('/', 1)[0] + '/'
                if top not in not_test_data:
                    not_test_data.append(top)
            continue
        if any(fnmatch.fnmatch(f, p) for p in FLOOR_DRAWING):
            take(FLOOR_DRAWN, f + ": draws the floor's monsters and items: are they drawn (docs/gameplay/24 §8)")
        for patterns, what, why in RULES:
            if not any(fnmatch.fnmatch(f, p) for p in patterns):
                continue
            why = f + ': ' + why
            if what is None:
                pass
            elif what == 'SELF':
                take(named('unit.' + os.path.splitext(os.path.basename(f))[0]), why)
            elif what == 'TESTS_CMAKE':
                picked = tests_cmake_changes(since, tests)
                take(lambda t: t['name'] in picked, why)
            elif what == 'ENGINE':
                take(ENGINE_UNIT, why)
                game(f, why)
            elif what == 'ENGINE_RES':   # the game, the --anim / --fx previews and the tools load through it
                take(ENGINE_UNIT, why)
                take(ANIMS, why)
                take(PARTICLES, why)
                game(f, why)
            elif what == 'GAME':
                game(f, why)
            else:
                take(what, why)
            break
        else:
            unmapped.append(f)
    return chosen, unmapped, not_test_data


def main():
    # tools/test.cmd passes --ctest <exe> --preset <name>, then the user's words: [all|changed] [--since REF] [--list]
    # and any ctest options, kept in order.
    argv = sys.argv[1:]
    opts, rest, i = {'mode': None, 'since': None, 'list': False, 'ctest': None, 'preset': None}, [], 0
    while i < len(argv):
        a = argv[i]
        if a in ('--ctest', '--preset', '--since') and i + 1 < len(argv):
            opts[a[2:]] = argv[i + 1]
            i += 2
            continue
        if a == '--list':
            opts['list'] = True
        elif a in ('all', 'changed') and opts['mode'] is None and not rest:
            opts['mode'] = a
        else:
            rest.append(a)
        i += 1
    base = [opts['ctest'], '--preset', opts['preset'], '-j', '4']
    off = switched_off()
    if any(a in rest for a in ('-R', '-I', '--tests-regex')):   # tests asked for by name: run as asked
        print('[toms] running the tests named (switches not applied: they were asked for by name)')
        return subprocess.call(base + rest, cwd=ROOT)
    if any(a in rest for a in ('-L', '-LE', '-E', '--label-regex')):   # a group: its switched-off tests stay off
        if off:
            print('[toms] running the given ctest filter but %d switched off in %s' % (len(off), TEST_SWITCHES_FILE))
            if '-E' in rest:   # one -E only: the owner's and the switches' joined
                k = rest.index('-E') + 1
                rest[k] = '(' + rest[k] + ')|^(' + '|'.join(re.escape(n) for n in sorted(off)) + ')$'
            else:
                rest = rest + ['-E', '^(' + '|'.join(re.escape(n) for n in sorted(off)) + ')$']
        return subprocess.call(base + rest, cwd=ROOT)
    if opts['mode'] == 'all':
        if off:
            print('[toms] running every test but %d switched off in %s' % (len(off), TEST_SWITCHES_FILE))
            rest = rest + ['-E', '^(' + '|'.join(re.escape(n) for n in sorted(off)) + ')$']
        else:
            print('[toms] running every test')
        return subprocess.call(base + rest, cwd=ROOT)

    files = changed_files(opts['since'])
    tests = list_tests(opts['ctest'], opts['preset'])
    chosen, unmapped, not_test_data = select(files, tests, opts['since'])
    skipped = sorted(n for n in chosen if n in off)
    for n in skipped:
        del chosen[n]
    print('[toms] %d changed file(s)%s; %d of %d tests selected (tools\\test.cmd all runs every test)'
          % (len(files), ' since ' + opts['since'] if opts['since'] else '', len(chosen), len(tests)))
    if skipped:
        print('[toms] %d selected test(s) switched off in %s: %s' % (len(skipped), TEST_SWITCHES_FILE, ' '.join(skipped)))
    if not_test_data:
        print('[toms] not test data (not listed in %s), no test: %s' % (TEST_FOLDERS_FILE, ' '.join(not_test_data)))
    if unmapped:
        print('[toms] NOT MAPPED -- no test ran for these; add a rule to RULES in tools/test_select.py:')
        for f in unmapped:
            print('         ' + f)
    if opts['list']:
        for t in tests:
            if t['name'] in chosen:
                print('  %-34s %s' % (t['name'], chosen[t['name']]))
        return 0
    if not chosen:
        print('[toms] nothing to test for these changes')
        return 0
    regex = '^(' + '|'.join(re.escape(n) for n in chosen) + ')$'
    return subprocess.call(base + ['-R', regex] + rest, cwd=ROOT)


if __name__ == '__main__':
    sys.exit(main())
