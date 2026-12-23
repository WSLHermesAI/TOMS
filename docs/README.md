# TOMS documents

The documents are in three folders (the owner, 2026-10-24). Each folder is numbered from 01 and has its Traditional
Chinese copies in its own `zh_TW/` (中文版 in each row).

| Folder | What belongs there |
|---|---|
| [gameplay/](#gameplay) | the game and its content: battle, stages, events, UI (RmlUi), saves, the stage/event and UI editors |
| [engine/](#engine) | the core engine and its tools: rendering, resources, animation, atlas, particles, fonts, glTF |
| [project/](#project) | setup, building, tests, the team, progress reports |

`docs/examples/` holds example files the tests and the editors open (recipes, tutorials); it is not a document folder.

**The game design wiki: [gdd/index.html](gdd/index.html)** (open it in a browser; 中文 / English switch on each page): what
the game has now, a page per area (story, tower, battle, damage formulas, weapons, magic, monsters, items, hero, events,
art, tools). Built from the game data by `python tools/gdd/make_gdd.py`; run it after changing the data (test
`data.gdd_up_to_date`). Never edit its pages by hand: the explanations are in `tools/gdd/gdd_pages_*.py`.

[`reference/dq_monsters/`](../reference/dq_monsters/README.md) (outside docs/) is reference data, never shipped: every Dragon Quest Wiki monster's numbers per game (CC BY-SA 3.0, sprites as links only), with pages to browse and filter it (`dq_monsters.html` a table, `dq_monster_sprites.html` the sprites: categories, search, number ranges), for balancing ([gameplay/32](gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) §9); `tools/reference/fetch_dq_monsters.py` refreshes it.

## gameplay

| Doc | Contents | 中文版 |
|---|---|---|
| [01_RMLUI.md](gameplay/01_RMLUI.md) | the game UI (RmlUi): where each screen lives, how it binds to the game, editing, the UI font | [zh_TW](gameplay/zh_TW/01_RMLUI.md) |
| [02_STAGE_EDITOR.md](gameplay/02_STAGE_EDITOR.md) | the stage editor (HTML, and the Windows app on the game engine) | [zh_TW](gameplay/zh_TW/02_STAGE_EDITOR.md) |
| [03_PLAYER_MENU.md](gameplay/03_PLAYER_MENU.md) | the player menu: status, items, gear, events, system | [zh_TW](gameplay/zh_TW/03_PLAYER_MENU.md) |
| [04_IMAGE_STAGES.md](gameplay/04_IMAGE_STAGES.md) | stage maps as images (design) | [zh_TW](gameplay/zh_TW/04_IMAGE_STAGES.md) |
| [05_SAVE_SYSTEM.md](gameplay/05_SAVE_SYSTEM.md) | the save system: slots, what a save holds, old saves | [zh_TW](gameplay/zh_TW/05_SAVE_SYSTEM.md) |
| [06_FLOOR_REDESIGN.md](gameplay/06_FLOOR_REDESIGN.md) | a look and a cast per chapter of the tower | [zh_TW](gameplay/zh_TW/06_FLOOR_REDESIGN.md) |
| [07_GAMEPLAY_PLAN.md](gameplay/07_GAMEPLAY_PLAN.md) | the gameplay plan: cards, combat, weapons, growth, phases built | [zh_TW](gameplay/zh_TW/07_GAMEPLAY_PLAN.md) |
| [08_TEST_SCENARIOS.md](gameplay/08_TEST_SCENARIOS.md) | test scenarios: start any scene from a setting file | [zh_TW](gameplay/zh_TW/08_TEST_SCENARIOS.md) |
| [09_DOWNLOADS_AND_DLC.md](gameplay/09_DOWNLOADS_AND_DLC.md) | downloads: shared test scenarios and DLC packs (plan) | [zh_TW](gameplay/zh_TW/09_DOWNLOADS_AND_DLC.md) |
| [10_UI_EDITOR.md](gameplay/10_UI_EDITOR.md) | tutorial: the UI editor | [zh_TW](gameplay/zh_TW/10_UI_EDITOR.md) |
| [11_BATTLE_DATA.md](gameplay/11_BATTLE_DATA.md) | battle data: shared stats, fighters, statuses → looks, battle events, who fights whom, formulas (design; points by level built) | [zh_TW](gameplay/zh_TW/11_BATTLE_DATA.md) |
| [12_UI_LAYOUT.md](gameplay/12_UI_LAYOUT.md) | UI layout for landscape and portrait: the canvas that follows the screen, the map, each screen's portrait rules | [zh_TW](gameplay/zh_TW/12_UI_LAYOUT.md) |
| [13_BATTLE_EDITOR.md](gameplay/13_BATTLE_EDITOR.md) | the battle editor (monsters, weapons and their result tiers, the test player and the growth calculator, monster events, one-click battle) and ideas for a real-time strategic battle; HTML mockup and playable demo in [gameplay/battle_editor/](gameplay/battle_editor/) | [zh_TW](gameplay/zh_TW/13_BATTLE_EDITOR.md) |
| [14_WEAPON_PLAY_AND_LOOT.md](gameplay/14_WEAPON_PLAY_AND_LOOT.md) | weapon plays v2 (bow: draw and hit targets; sword: slicing and memory combos; staff: timed circles and magic circles) and the loot grind (farm monsters, chests, go deeper, gear bonuses); the owner's ideas 2026-10-30, questions Q27–Q33 | [zh_TW](gameplay/zh_TW/14_WEAPON_PLAY_AND_LOOT.md) |
| [15_BATTLE_REVAMP.md](gameplay/15_BATTLE_REVAMP.md) | the battle revamp: the ideas of 07, 11, 13 and 14 put together into one loop (read, answer, play, break, burst, reward), the feel (hit stop, shake, tier sounds), the result screen with the weapon's progress, the screen for thumbs, an order of work R1–R7; questions Q34–Q38; a playable HTML prototype in [gameplay/battle_editor/](gameplay/battle_editor/) | [zh_TW](gameplay/zh_TW/15_BATTLE_REVAMP.md) |
| [16_SKILLS_AND_PLAYS.md](gameplay/16_SKILLS_AND_PLAYS.md) | skills and plays from five reusable blocks (cue track, gestures and drawn shapes, the "!" warning, the show timeline, `special_moves.json`): the sword, bow and staff reworked, monster attack rhythms and the "!" guard, special guard plays, the card training ground, special moves with their own show (the staff's pentagram); the owner's ideas 2026-10-31, built the same day (§10), questions Q39–Q46 | [zh_TW](gameplay/zh_TW/16_SKILLS_AND_PLAYS.md) |
| [17_WEAPONS_AND_PLAYS.md](gameplay/17_WEAPONS_AND_PLAYS.md) | weapon families (4 types per class, levels with abilities), every play as a play type in data, swipe tiers and DEX, the new ultimates, bow ammo and volleys, staff charges, resistances and weapon switching, the battle talk bar (280 draft lines in [gameplay/battle_talk/](gameplay/battle_talk/battle_talk_lines.json)), the difficulty curve, issues found; the owner's ideas 2026-10-31 night, questions Q47–Q56 | [zh_TW](gameplay/zh_TW/17_WEAPONS_AND_PLAYS.md) |
| [19_THREE_PART_PLAN.md](gameplay/19_THREE_PART_PLAN.md) | the plan in three parts (not built): the battle first (six cells, attack shapes, monster sizes, new weapon plays), tower events and story, the main screen and growth | [zh_TW](gameplay/zh_TW/19_THREE_PART_PLAN.md) |
| [20_BATTLE_EFFECTS.md](gameplay/20_BATTLE_EFFECTS.md) | the battle's feel (built): the staff's rising hints and their return, combo sprays, the staff's growing spells, the sword's slash, the bow's gathering and explosion, monster attacks with effects, projectiles and sounds, the target line; the web build's version stamp | [zh_TW](gameplay/zh_TW/20_BATTLE_EFFECTS.md) |
| [21_BATTLE_3D.md](gameplay/21_BATTLE_3D.md) | the battle in 3D: a 3D stage (glTF props + HDR night sky, the moonlit ruins of floors 1–10) and its camera moves, the 2D fighters' sprites drawn in it, lit and depth tested (B1, B2 built; a page explaining it: [battle3d/how_2d_meets_3d.html](gameplay/battle3d/how_2d_meets_3d.html)); 3D particles and special moves, the editor next (B3–B5); the answers Q88–Q93 | [zh_TW](gameplay/zh_TW/21_BATTLE_3D.md) |
| [22_MEMORY_BLADE_AND_SIGIL_CHAIN.md](gameplay/22_MEMORY_BLADE_AND_SIGIL_CHAIN.md) | new attack plays (built): the memory blade (憶刃: the ways shown one by one, then swiped back from memory in a time) and its ultimate the Sigil Chain (千刃印: ten commands on a top bar in 5 s; a full, partial or failed finish); the bow's Cyclone Volley (旋風連矢: circles round a ring, then 10 shots; 2026-11-19); more weapon and skill ideas, not built; Q100–Q109 | [zh_TW](gameplay/zh_TW/22_MEMORY_BLADE_AND_SIGIL_CHAIN.md) |
| [23_STORY_REVAMP.md](gameplay/23_STORY_REVAMP.md) | the story and events revamp (built: S1 tools, chapters 1–7, the four endings, every NPC following the story): which concept-book pitch fits the game (B, the orphan, with Princess Liora), the story and cast, 7 chapters × ~5 floors, events that do something (rescues that grow the village, quests, choices, scenes, comic side quests), endings, the tools to build, the order of work; Q110–Q116 | [zh_TW](gameplay/zh_TW/23_STORY_REVAMP.md) |
| [24_STAGE_3D.md](gameplay/24_STAGE_3D.md) | walking the floors in 3D (every floor 3D, no 2D map; steps 3–5 planned): each floor's walls and ground made from its tile map when entered (`floor_mesh.cpp`), 10 AI-painted seamless looks (`tools/stage3d/paint_looks.py`), the loading circle, the tilted camera following the hero, the map's sprites standing in the scene, the painted hero, the steps; Q118–Q121; §8 what a frame leaves out (outside the view, past the fog), §8.2 instanced walls vs one merged model (measured) | [zh_TW](gameplay/zh_TW/24_STAGE_3D.md) |
| [25_BOSS_GAUNTLET.md](gameplay/25_BOSS_GAUNTLET.md) | a boss's fight as a sequence (built): its guards one at a time, the 3D stage travelling on to the next monster after each win, then the boss; the ladder of fights (black until reached), the monsters still to come as dark shapes further on, no result screen between the guards; Q122–Q125 | [zh_TW](gameplay/zh_TW/25_BOSS_GAUNTLET.md) |
| [26_LONG_BOW.md](gameplay/26_LONG_BOW.md) | the long bow (built): a new weapon whose aim line grows from the bow hand to the target while held (by level), stops at its distance, is steered with small drags against its shake; its damage by rings round the target, widened by DEX, with STR's force | [zh_TW](gameplay/zh_TW/26_LONG_BOW.md) |
| [27_ATTACK_MOMENT_AND_TOWER_RUN.md](gameplay/27_ATTACK_MOMENT_AND_TOWER_RUN.md) | built 2026-11-28 (§8): every monster attack as a short beat (the camera in 0.3 s, no attacks, guard / dodge / tap / shape answers read from its animation, about 1-1.3 s); the tower run (out on death or a clear with a score, the story in chapters, challenge chapters, boss rounds of 1, 2, 4, stamina and spending outside); the main screen (story, chapter, tally); Q127-Q147 | [zh_TW](gameplay/zh_TW/27_ATTACK_MOMENT_AND_TOWER_RUN.md) |
| [28_STAGE_FOG.md](gameplay/28_STAGE_FOG.md) | built 2026-11-30: every floor in fog, explored as the hero walks: 4 tiles clear, gone by 6 (F1 > Fog adjusts them), tiles once seen remembered (greyed, their monsters and things hidden), walls do not block sight, saved per floor; `stage3d.json` "fog", `fs_mesh.sc` | [zh_TW](gameplay/zh_TW/28_STAGE_FOG.md) |
| [29_FIRST_PERSON_VIEW.md](gameplay/29_FIRST_PERSON_VIEW.md) | built 2026-11-30: the floor seen at the hero's eyes (F1 > View): up / down a tile forward / back, left / right a quarter turn, four arrows on the screen; taller walls, upright sprites; `stage3d.json` "firstPerson" | [zh_TW](gameplay/zh_TW/29_FIRST_PERSON_VIEW.md) |
| [30_WEAPON_UPGRADES.md](gameplay/30_WEAPON_UPGRADES.md) | built 2026-12-02: weapon EXP only makes a weapon ready, the smith (freed on F05) raises it for gold and, at Lv 3/5/7/9/10, its family's materials; monster drops, the store's Sell tab; a chapter asks "challenge it?"; give up a climb from the menu | [zh_TW](gameplay/zh_TW/30_WEAPON_UPGRADES.md) |
| [31_MONSTER_BEHAVIOURS.md](gameplay/31_MONSTER_BEHAVIOURS.md) | built 2026-12-03: monster behaviours on the floor by name (`data/monster_behaviors.json`, a monster's `"behavior"`); "runAway": wanders round its area, runs from the hero, tires; F02's loot runner carries a treasure box and shows on the mini map | [zh_TW](gameplay/zh_TW/31_MONSTER_BEHAVIOURS.md) |
| [32_CARDS_SKILLS_AND_UNLOCKS.md](gameplay/32_CARDS_SKILLS_AND_UNLOCKS.md) | design 2026-12-08, not built: the collecting loop: fights of up to 8 monsters on a budget, bosses made of parts, 2 × 2 / 1 × 2 chapter bosses on the map, level colours; skills as group attacks with EXP and a progress line after each fight; numbered monsters and the card book ("?" until held), cards by slot (head INT, body DEF, hands STR/DEX, feet AGI) stronger at 25 / 50 / 100 copies, milestones 5 / 15 / 45 / 75 / 100, card training v2; every part opened by an event (the bag on F01, the card book); today's formulas, the owner's Dragon Quest formula reference and how it would fit, a calculator; the Dragon Quest damage pipeline built 2026-12-08 (§9.5); Q158–Q177 | [zh_TW](gameplay/zh_TW/32_CARDS_SKILLS_AND_UNLOCKS.md) |
| [33_MAGIC.md](gameplay/33_MAGIC.md) | built 2026-12-12: magic in four elements (thunder, light, dark, poison), five levels each, learned by hero level; a Magic button and spellbook, the sign drawn to cast, then the special-attack introduction; a hero MP bar (walking and level-ups refill it); each monster's resistances and INT, weak/resist/immune words; poison over time; monsters cast spells too; 116 effects and 8 sounds; Q178–Q184 | [zh_TW](gameplay/zh_TW/33_MAGIC.md) |
| [34_AUTO_PLAY_AND_BALANCE.md](gameplay/34_AUTO_PLAY_AND_BALANCE.md) | plan 2026-12-13; phase A built the same day (DQ3 HD-2D numbers on 90 monsters, the hero level table in stats.json, the smooth-run page docs/gameplay/balance/expected_run.html: 4.8 h at 70 %, Q195 open); phase B built the same day (`cAutoPilot` auto-play, the F7 Auto-play panel: settings, Start here, offscreen runs into log/autoplay/, a results table that compares runs' settings and results; the 7 ready-made profiles: 70–100 % reach the F35 ending in 32–56 game minutes, 50 % and 60 % die on F07 and F15); the rest not built: Dragon Quest III's number curve on our monsters (numbers only) and a DQ3-like hero level table, a smooth-run calculator; `cAutoPilot` auto-play (paths, fights by command success rate, Stop, stop reasons), a no-drawing seeded `--sim`, player profiles 50–100 %, run records and `--replay` with seeking, a battle pause panel that tunes and saves monster numbers, a local analysis page; required-NPC markers, challenge monsters, a defeat quest with a treasure monster; Q185–Q194 | [zh_TW](gameplay/zh_TW/34_AUTO_PLAY_AND_BALANCE.md) |
| [35_DQ3_HD2D_MONSTERS.md](gameplay/35_DQ3_HD2D_MONSTERS.md) | generated 2026-12-13 (tools/balance/make_dq3_doc.py): every Dragon Quest III HD-2D monster from DQReference, weakest to strongest (normal by EXP, bosses by ATK, metal and no-EXP rows apart), CC BY-SA 3.0; then our 90 tower monsters in the order met, with the DQ3 place their numbers come from and the hero level when met. Tools: tools/balance (apply_dq3_curve.py writes enemies.json and the stats.json level table, logs to docs/gameplay/balance/adjustableParameters.json; expected_run.py writes docs/gameplay/balance/expected_run.html) | [zh_TW](gameplay/zh_TW/35_DQ3_HD2D_MONSTERS.md) |
| [36_TOWN_AND_BATTLE_CLARITY.md](gameplay/36_TOWN_AND_BATTLE_CLARITY.md) | pending jobs 2026-12-16, not built: battle messages (who uses what, the result), red / yellow / blue attack warnings, guard-only magic, the spellbook, the aim point, the cameras, treasure hunts, and the main screen as a town that grows (civilization, trade, population); Q203–Q215 | [zh_TW](gameplay/zh_TW/36_TOWN_AND_BATTLE_CLARITY.md) |
| [37_WEAPONS_BUILT_FROM_MATERIALS.md](gameplay/37_WEAPONS_BUILT_FROM_MATERIALS.md) | built 2026-12-19: weapons the store builds only from a material a special monster gives (6 monsters in DQ3 boss roles, F09/F11/F16/F19/F24/F31, each with its own tint and size), the locked card's dialog, the unlock dialog, rare upgrade materials when the weapon is owned; Q221 | [zh_TW](gameplay/zh_TW/37_WEAPONS_BUILT_FROM_MATERIALS.md) |
| [38_DUNGEON_TOWER.md](gameplay/38_DUNGEON_TOWER.md) | built 2026-12-21 up to the tower itself (D1–D4), balance and loot a plan (D5, D6): a second tower with generated Diablo-like mazes (halls, catacombs, caves), smooth walls, a 45° camera, 8 directions, packs, sequence battles and loot that grows; 10 floors and story maps; steps D1–D6; Q223–Q231 answered | [zh_TW](gameplay/zh_TW/38_DUNGEON_TOWER.md) |
| [39_TOWN_3D.md](gameplay/39_TOWN_3D.md) | plan 2026-12-23, not built: why battle effects are in the wrong place (measured) and one rule for it (sockets, marks in the clips), the main screen as a 3D town whose buildings grow plot by plot, a trial 3D monster first (the Thicketoad); a castle with cyberpunk technology, a camera the player turns, mock-up pictures; steps M1–M3, T0–T4, A1–A3 | [zh_TW](gameplay/zh_TW/39_TOWN_3D.md) |
| [weapons/weapons.html](gameplay/weapons/weapons.html) | every weapon in one page, made from the data files by `tools/make_weapon_sheet.py` (run it again after a data change): price, stats, how to play, by level (points, stats, EXP, the smith's gold and materials, miss rules, effects, cues), timing, the attack bar, results, combo tiers, its ultimate with its show beats, the other special moves; drawn pictures, one file, local only | (zh_TW + en in the page) |
| [monsters/stage_monsters.html](gameplay/monsters/stage_monsters.html) | every floor's monsters, made from the data files by `tools/make_monster_sheet.py` (run it again after a data change), laid out like the DQ reference pages: a table ([stage_monster_sprites.html](gameplay/monsters/stage_monster_sprites.html) the sprites), categories (chapter, floor, role, how to answer its attacks, special cells, magic: weak to / resists / immune to / casts), filters (INT too), a monster's record on a click: stats, MP, its special attack, its normal attacks (pose, answer, animation, share), its magic (resistance by element, INT, the spells it casts; [gameplay 33](gameplay/33_MAGIC.md)), moves, events, drops, floors; one file, local only | (zh_TW + en in the page) |
| [18_FIGHTER_VIEWS.md](gameplay/18_FIGHTER_VIEWS.md) | the player and the monsters behind one interface (FighterView): 2D clips or 3D switched in the data (items.json battleAnim, looks.json); recording frames without a window (`--record`, `tools/frames_to_gif.py`) | [zh_TW](gameplay/zh_TW/18_FIGHTER_VIEWS.md) |
| [event_editor/](gameplay/event_editor/README.md) | the event editor: data model, design, user guide, floor links, logic, key gates, NPC dialogue, categories, one file per event (built), the story map (a plan) | [zh_TW](gameplay/zh_TW/event_editor/README.md) |

## engine

| Doc | Contents | 中文版 |
|---|---|---|
| [01_ARCHITECTURE.md](engine/01_ARCHITECTURE.md) | targets, one frame, Qt + bgfx, shaders | [zh_TW](engine/zh_TW/01_ARCHITECTURE.md) |
| [02_THREADS.md](engine/02_THREADS.md) | the job system, and threads on the web | [zh_TW](engine/zh_TW/02_THREADS.md) |
| [03_ART_STYLES.md](engine/03_ART_STYLES.md) | art styles (AI-redrawn art, switched in Settings) | [zh_TW](engine/zh_TW/03_ART_STYLES.md) |
| [04_ATLAS_TOOL.md](engine/04_ATLAS_TOOL.md) | the atlas tool (sprites → one texture) | [zh_TW](engine/zh_TW/04_ATLAS_TOOL.md) |
| [05_ANIMATION.md](engine/05_ANIMATION.md) | node animations (`.anim`) and the anim editor | [zh_TW](engine/zh_TW/05_ANIMATION.md) |
| [06_ANIMATION_RECIPES.md](engine/06_ANIMATION_RECIPES.md) | writing simple `.anim` clips by hand (or by AI) | [zh_TW](engine/zh_TW/06_ANIMATION_RECIPES.md) |
| [07_PARTICLES.md](engine/07_PARTICLES.md) | particle effects (`.particle`) and the particle editor | [zh_TW](engine/zh_TW/07_PARTICLES.md) |
| [08_GLTF.md](engine/08_GLTF.md) | glTF 3D models | [zh_TW](engine/zh_TW/08_GLTF.md) |
| [09_FONT_TOOL.md](engine/09_FONT_TOOL.md) | picture fonts (the font tool) | [zh_TW](engine/zh_TW/09_FONT_TOOL.md) |
| [10_FONT_TOOL_GUIDE.md](engine/10_FONT_TOOL_GUIDE.md) | the font tool user guide | [zh_TW](engine/zh_TW/10_FONT_TOOL_GUIDE.md) |
| [11_EDITOR_LANGUAGE.md](engine/11_EDITOR_LANGUAGE.md) | the editors' language switch (English / 中文) | [zh_TW](engine/zh_TW/11_EDITOR_LANGUAGE.md) |
| [12_RESOURCE_MANAGER.md](engine/12_RESOURCE_MANAGER.md) | the resource manager and objects from JSON | [zh_TW](engine/zh_TW/12_RESOURCE_MANAGER.md) |
| [13_AI_RESTYLE.md](engine/13_AI_RESTYLE.md) | restyling a game's art with AI (moved to `AIGamestyle/`) | [zh_TW](engine/zh_TW/13_AI_RESTYLE.md) |
| [14_AI_SPRITES.md](engine/14_AI_SPRITES.md) | new TOMS sprites with AI | [zh_TW](engine/zh_TW/14_AI_SPRITES.md) |
| [15_LEAK_CHECK.md](engine/15_LEAK_CHECK.md) | the memory leak check (Windows) | [zh_TW](engine/zh_TW/15_LEAK_CHECK.md) |
| [16_MESH_ANIMATION.md](engine/16_MESH_ANIMATION.md) | mesh animation: replacing Spine | [zh_TW](engine/zh_TW/16_MESH_ANIMATION.md) |
| [17_SKINNING_TUTORIAL.md](engine/17_SKINNING_TUTORIAL.md) | tutorial: skinning, deforming and weight painting | [zh_TW](engine/zh_TW/17_SKINNING_TUTORIAL.md) |
| [18_NODE_EFFECTS.md](engine/18_NODE_EFFECTS.md) | node effects (shaders by hierarchy, afterimages) and the brawler showcase: the anim editor vs Spine | [zh_TW](engine/zh_TW/18_NODE_EFFECTS.md) |
| [19_DESIGN_MAP.md](engine/19_DESIGN_MAP.md) | the design map: how the game is put together (layers, one frame, screens and switching, drawing order, events, talking, battle) and how extendable it is; an interactive page in [engine/design_map/](engine/design_map/design_map.html) | [zh_TW](engine/zh_TW/19_DESIGN_MAP.md) |
| [20_CHARACTER_ART.md](engine/20_CHARACTER_ART.md) | character art for the battle: one picture cut into parts (A), painted key poses with IP-Adapter (B, being tried), a 3D glTF model (C, the fallback); what each needs installed (models, ComfyUI nodes, Blender) so a new PC can do the same | [zh_TW](engine/zh_TW/20_CHARACTER_ART.md) |
| [21_OCEAN_VIEWER.md](engine/21_OCEAN_VIEWER.md) | `ocean_viewer`: a real-time FFT ocean and sky in an app of their own (desktop and web, with quality levels for phones), to try the first 3D battle background outside the game; how it works, its numbers, what is not done | [zh_TW](engine/zh_TW/21_OCEAN_VIEWER.md) |
| [22_AUDIO_GENERATION.md](engine/22_AUDIO_GENERATION.md) | making music (ACE-Step in the local ComfyUI) and sound effects (recipes, no AI): the commands, loops, licences |
| [23_SPEECH_AND_SOUND_EFFECTS.md](engine/23_SPEECH_AND_SOUND_EFFECTS.md) | speech (Qwen3-TTS, any of 10 languages, one line or a whole speech) and AI sound effects (Stable Audio Open: animals, backgrounds, metal) with ComfyLive: recipe files, 22 examples, headless use for an AI agent, the two ComfyUIs (main 8188, speech 8189) and stopping them | [zh_TW](engine/zh_TW/23_SPEECH_AND_SOUND_EFFECTS.md) |
| [24_VIDEO_TO_SKELETON.md](engine/24_VIDEO_TO_SKELETON.md) | character animation from video (plan, not built): a local video model in ComfyLive makes a clip of one character from text, DWPose takes the skeleton out of it, one rest frame is cut into a part atlas, the joints become bone keys in a `.anim`, and the anim editor plays it beside the video with a compare that stops with an error when the rig cannot match; the hero first; the owner's answers 2026-11-16 | [zh_TW](engine/zh_TW/24_VIDEO_TO_SKELETON.md) |
| [25_PERFORMANCE.md](engine/25_PERFORMANCE.md) | the performance checker: F4 shows each major update and render (particles, clips, the 3D stages, the UI) per frame, draw calls, triangles, the GPU per view; a dump to perf_dumps/ when slower than 20 fps over a second; --perf-dump | [zh_TW](engine/zh_TW/25_PERFORMANCE.md) |
| [26_WEB_DOWNLOAD_ON_DEMAND.md](engine/26_WEB_DOWNLOAD_ON_DEMAND.md) | web: only the title and what the game needs to start in `toms_game.data` (17.6 MB to ~3–4 MB); every other file on the server as itself, checked by a file list of md5s on each floor change and battle, downloaded with a progress box and kept in IndexedDB; the debug switches (debug.json) and the Save/Load Debug tab; built 2026-11-30, tested on Windows with --stream-test | [zh_TW](engine/zh_TW/26_WEB_DOWNLOAD_ON_DEMAND.md) |
| [27_GRAPHICS_OPTIONS.md](engine/27_GRAPHICS_OPTIONS.md) | Settings > Graphics, in game and on the title: 3D resolution (the 3D drawn smaller and stretched; phones 720: 1280 × 720 / 720 × 1280), lighting, stair lights, frame rate, fog, shadows; Auto = the device's default (phones: Android, iOS, the web on a small or touch screen, `--phone`); the web on WebGPU only (no WebGL); built 2026-12-03 | [zh_TW](engine/zh_TW/27_GRAPHICS_OPTIONS.md) |
| [28_AI_3D_MODELS.md](engine/28_AI_3D_MODELS.md) | making 3D models from a picture with the local ComfyUI (TRELLIS.2, Pixal3D), the model files to download, and the light copy a phone can draw (60,000 triangles to 6,000 or 3,000) | [zh_TW](engine/zh_TW/28_AI_3D_MODELS.md) |
| [29_3D_HERO.md](engine/29_3D_HERO.md) | the 3D hero and the Thicketoad in the battle and on the floors: the files (models and animations apart), `actors3d.json` (weapon, arrow, effects, times), the actor editor, how they are made | [zh_TW](engine/zh_TW/29_3D_HERO.md) |

## project

| Doc | Contents | 中文版 |
|---|---|---|
| [01_INSTALL_WINDOWS.md](project/01_INSTALL_WINDOWS.md) | every prerequisite, the checker and popups, Qt and font setup | [zh_TW](project/zh_TW/01_INSTALL_WINDOWS.md) |
| [02_VISUAL_STUDIO.md](project/02_VISUAL_STUDIO.md) | build, run and debug in Visual Studio | [zh_TW](project/zh_TW/02_VISUAL_STUDIO.md) |
| [03_MIGRATION_PLAN.md](project/03_MIGRATION_PLAN.md) | the phases from the Vulkan project to Qt + bgfx | [zh_TW](project/zh_TW/03_MIGRATION_PLAN.md) |
| [04_TROUBLESHOOTING.md](project/04_TROUBLESHOOTING.md) | configure, build and runtime problems | [zh_TW](project/zh_TW/04_TROUBLESHOOTING.md) |
| [05_BUILD_WEB.md](project/05_BUILD_WEB.md) | the browser version | [zh_TW](project/zh_TW/05_BUILD_WEB.md) |
| [06_BUILD_ANDROID.md](project/06_BUILD_ANDROID.md) | the Android build and the emulator | [zh_TW](project/zh_TW/06_BUILD_ANDROID.md) |
| [07_PUBLISH_GITHUB_PAGES.md](project/07_PUBLISH_GITHUB_PAGES.md) | publishing the web version to GitHub Pages | [zh_TW](project/zh_TW/07_PUBLISH_GITHUB_PAGES.md) |
| [08_TESTS.md](project/08_TESTS.md) | the tests: `tools\test.cmd`, changed-only selection, reference images | [zh_TW](project/zh_TW/08_TESTS.md) |
| [09_NEW_MACHINE_SETUP.md](project/09_NEW_MACHINE_SETUP.md) | starting from scratch on a new computer | [zh_TW](project/zh_TW/09_NEW_MACHINE_SETUP.md) |
| [10_SSH_KEY_SETUP.md](project/10_SSH_KEY_SETUP.md) | SSH keys, and using them on another computer | [zh_TW](project/zh_TW/10_SSH_KEY_SETUP.md) |
| [11_TEAM_PLAN.md](project/11_TEAM_PLAN.md) | the team plan: a programmer, a game designer and an artist | [zh_TW](project/zh_TW/11_TEAM_PLAN.md) |
| [12_CPP_NAMING.md](project/12_CPP_NAMING.md) | C++ naming: `m_` / `l_` / `g_` scope and a type prefix in every variable's name (`m_strName`, `l_iCount`), `f_` on every function (`f_LoadBattleRig`), `c` / `s` / `e` on every class, struct and enum (`cGame`, `sLook`, `eKey`); third-party code untouched | [zh_TW](project/zh_TW/12_CPP_NAMING.md) |
| [13_OPEN_DECISIONS.md](project/13_OPEN_DECISIONS.md) | every decision the owner has not made yet, in one list: what blocks work, what runs on a proposal, where each is detailed | [zh_TW](project/zh_TW/13_OPEN_DECISIONS.md) |
| [14_GAME_NODES.md](project/14_GAME_NODES.md) | the game as a tree of nodes (title, main, stage > battle, overlays): each owns its systems, state and resources, discards or keeps them when left; data in, events out; the main screen built 2026-12-07, the order of the rest | [zh_TW](project/zh_TW/14_GAME_NODES.md) |
| [15_FILE_SIZE_AND_HEADERS.md](project/15_FILE_SIZE_AND_HEADERS.md) | C++ rule: files of about 650 lines, a bigger one split into a folder of objects; headers only name types (`class X;`), the `.cpp` includes them | [zh_TW](project/zh_TW/15_FILE_SIZE_AND_HEADERS.md) |
| [PROGRESS_REPORT.md](project/PROGRESS_REPORT.md) | the progress report | [zh_TW](project/zh_TW/PROGRESS_REPORT.md) |
| [progress_report/](project/progress_report/PROGRESS_REPORT.md) | the status board, daily reports, the working log | [zh_TW](project/zh_TW/progress_report/) |

## Old numbers

Before 2026-10-24 every document was in `docs/` with one number. Old commits, notes and messages may use them:

| Old | New | Old | New | Old | New |
|---|---|---|---|---|---|
| 01 | engine/01 | 14 | engine/04 | 27 | engine/14 |
| 02 | project/01 | 15 | engine/05 | 28 | gameplay/05 |
| 03 | project/02 | 16 | engine/06 | 29 | gameplay/06 |
| 04 | project/03 | 17 | engine/07 | 30 | gameplay/07 |
| 05 | project/04 | 18 | engine/08 | 31 | gameplay/08 |
| 06 | project/05 | 19 | gameplay/02 | 32 | gameplay/09 |
| 07 (Android) | project/06 | 20 | gameplay/03 | 33 | engine/15 |
| 07 (Pages) | project/07 | 21 | gameplay/04 | 34 | engine/16 |
| 08 | gameplay/01 | 22 | engine/09 | 35 | engine/17 |
| 09 | project/08 | 23 | engine/10 | 36 | project/11 |
| 10 | engine/02 | 24 | engine/11 | 37 | gameplay/10 |
| 11 | project/09 | 25 | engine/12 | | |
| 12 | project/10 | 26 | engine/13 | | |
| 13 | engine/03 | | | | |
