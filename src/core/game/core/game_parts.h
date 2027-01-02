// game_parts.h -- what cGame is made of: its bus, its node tree, its state groups (state/), and the systems it makes once
// and hands that state to (docs/project/14 §8, §9). Data only: cGame (game.h) derives from it and does the work.
//
// The order counts: a member made from another comes after it (the systems last), and they go in the reverse order (the
// resource cache after everything that holds its resources).
#pragma once

#include "canvas.h"
#include "Audio.h"
#include "arena_state.h"
#include "attack_moment.h"
#include "auto_panel.h"
#include "auto_pilot.h"
#include "battle_cells.h"
#include "battle_node.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "cinema_state.h"
#include "town_work_state.h"
#include "combat_system.h"
#include "controls.h"
#include "controls_screen.h"
#include "dialogue_state.h"
#include "downloads.h"
#include "event_bus.h"
#include "file_gate_state.h"
#include "floor_table.h"
#include "fp_pad.h"
#include "game_content.h"
#include "game_names.h"
#include "game_node.h"
#include "game_settings.h"
#include "gameplay_debug.h"
#include "gauntlet_state.h"
#include "hero_mover.h"
#include "item_book.h"
#include "localization.h"
#include "main_screen_node.h"
#include "map_objects.h"
#include "menu_state.h"
#include "mini_game.h"
#include "mini_game_state.h"
#include "dungeon_run.h"
#include "maze_lab.h"
#include "mini_map.h"
#include "mission_system.h"
#include "monster_tuner.h"
#include "owned_gear.h"
#include "player.h"
#include "player_stats.h"
#include "preview_state.h"
#include "render_iface.h"
#include "render_object.h"
#include "replay_browser.h"
#include "resource.h"
#include "resource_types.h"
#include "roamer.h"
#include "run_away.h"
#include "run_progress.h"
#include "run_record.h"
#include "run_replay.h"
#include "run_state.h"
#include "run_states.h"
#include "safe_timer.h"
#include "save_state.h"
#include "save_system.h"
#include "scenario_state.h"
#include "shop_state.h"
#include "special_moves.h"
#include "sprite_sheet.h"
#include "stage.h"
#include "stage_node.h"
#include "title_screen.h"
#include "touch_play.h"
#include "tower_state.h"
#include "travel_state.h"
#include "walk_state.h"
#include "weapon_levels.h"

#include <glm/glm.hpp>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

struct sGameParts {
    sGameParts();
    ~sGameParts();
    // The systems held by pointer are made here, in game_parts.cpp: only it includes their headers, so a change in one
    // compiles only the files that use it (docs/project/15 §3). Their references keep the calls as they were.
    std::unique_ptr<toms::cActorCast> f_MakeCast();
    std::unique_ptr<toms::cGameArt> f_MakeArt();
    std::unique_ptr<toms::cHeroProgress> f_MakeProgress();
    std::unique_ptr<toms::cOverlays> f_MakeOverlays();
    std::unique_ptr<toms::cQuickKill> f_MakeQuickKill();
    std::unique_ptr<toms::cFloorRules> f_MakeFloorRules();
    std::unique_ptr<toms::cBattleSystem> f_MakeBattleSys();
    std::unique_ptr<toms::cWalkView3D> f_MakeWalkView();
    std::unique_ptr<toms::cTownView> f_MakeTown();
    std::unique_ptr<toms::cTownWork> f_MakeWork();
    std::unique_ptr<toms::cJobView> f_MakeJobView();
    std::unique_ptr<toms::cStorySystem> f_MakeStory();
    std::unique_ptr<toms::cCinemaSystem> f_MakeCinema();
    std::unique_ptr<toms::cFileGate> f_MakeFileGate();
    std::unique_ptr<toms::cGraphicsLevel> f_MakeGraphicsLevel();
    std::unique_ptr<toms::cTitleSong> f_MakeSong();
    std::unique_ptr<toms::cCloudSave> f_MakeCloud();
    std::unique_ptr<toms::cGameUi> f_MakeUi();
    std::unique_ptr<toms::cPreviews> f_MakePreviewSys();

    // ---- the game's own bus (game_events.h): systems wait for its signals and send theirs (sHeroStepAsked), instead of
    // the game calling them or handing them callbacks. Before the nodes, so it outlives every system's cSubscription.
    toms::cEventBus m_oBus;

    // ---- the game as a tree of nodes (docs/project/14_GAME_NODES.md) ----
    // Made once with the game, entered and left as play moves on; first in the class, so the references below are made
    // after them. The main screen and the battle are nodes of their own; title and stage are named in the tree and follow
    // the game's state until their code moves into them (f_SyncNodes).
    toms::cNodeTree m_oNodes{std::make_unique<toms::cGameNode>(toms::node::g_pszGame, toms::eNodeKeep::Keep)};
    toms::cGameNode& m_oTitleNode = m_oNodes.f_Root().f_Add(std::make_unique<toms::cGameNode>(toms::node::g_pszTitle));
    toms::cMainScreenNode& m_oMain = m_oNodes.f_Root().f_Add(std::make_unique<toms::cMainScreenNode>());
    toms::cStageNode& m_oStage = m_oNodes.f_Root().f_Add(std::make_unique<toms::cStageNode>());
    toms::cBattleNode& m_oBattle = m_oStage.f_Add(std::make_unique<toms::cBattleNode>());

    // The stage node's floor, systems and views: what walking's code (game_walk3d.cpp, game_scene_draw.cpp, ...) still works
    // on from cGame until it moves into the node (step 2, docs/project/14 §5).
    sStage& m_oSt = m_oStage.f_Floor();                    // the floor's data: shared by the 2D and the 3D view
    cMapFloor& m_oFloor = m_oStage.f_Things();             // its things, a class per kind (map_objects.h)
    std::vector<std::pair<int, toms::cRoamer>>& m_vRoamers = m_oStage.f_Roamers();      // entity index -> brain (S1)
    std::vector<std::pair<int, toms::cRunAway>>& m_vRunAways = m_oStage.f_RunAways();   // docs/gameplay/31
    toms::tSeenTiles& m_mapFogSeen = m_oStage.f_FogSeen();            // floor id -> its seen tiles (saved: "fogSeen")
    toms::tSeenWidths& m_mapFogSeenWidth = m_oStage.f_FogSeenWidths();
    toms::tSeenTiles& m_mapWalked = m_oStage.f_Walked();              // the tiles walked (the mini map; saved: "walked")
    toms::tSeenWidths& m_mapWalkedWidth = m_oStage.f_WalkedWidths();
    toms::sStage3DView& m_oS3 = m_oStage.f_View3D();       // stage3d.json, read once (f_LoadStage3DView)
    toms::cMiniMap& m_oMiniMap = m_oStage.f_MiniMap();     // docs/gameplay/29 §3b
    toms::cFpPad& m_oFpPad = m_oStage.f_FpPad();           // docs/gameplay/29 §1
    toms::cHeroMover& m_oMover = m_oStage.f_Mover();       // the hero walked by the player: held arrows, click-to-move (hero_mover.h)

    // The battle node's state, systems and art: what the fight's code (game_combat*.cpp) still works on from cGame until it
    // moves into the node (step 2, docs/project/14 §5).
    sCombatState& m_oCs = m_oBattle.f_State();
    toms::cCombatSystem& m_oCombat = m_oBattle.f_Combat();         // a fight's timing rules (battle.json attack_pause_ms, ...)
    toms::cAttackMoment& m_oAttackMoment = m_oBattle.f_Moment();   // a monster attack's beat (docs/gameplay/27 §2)
    toms::sSpecialMoveTable& m_oSpecialMoves = m_oBattle.f_SpecialMoves();   // data/special_moves.json
    toms::sCellRules& m_oCellRules = m_oBattle.f_CellRules();      // battle.json "cells"
    toms::sTouchPlaySettings& m_oTouchSettings = m_oBattle.f_TouchSettings();   // battle.json "plays"
    const std::shared_ptr<toms::res::cParticleRes>& m_spBattleFxFile = m_oBattle.f_Fx();   // its particles

    // ---- the game's state, grouped (docs/project/14 §8): each group in its own header under state/ ----
    toms::sGameContent m_oData;          // the content tables, read once (enemies, gear, skills, events, NPCs, ...)
    toms::sBattleTuning m_oTuning;       // data/battle.json's tuning and rules, looks, moves, weapon plays, symbols
    toms::sBattleViewState m_oBView;     // the battle screen: 3D view, the fighters' boxes and figures, particles
    toms::sWalkState m_oWalk;            // walking a floor: held arrows, click-to-move, the 3D view, fog, first person
    toms::sTravelState m_oTravel;        // between floors: story lines, Stage Select, the stairs' confirm, notices
    toms::sTowerState m_oTower;          // the tower in climbs: stamina, the climb, its tally, drops
    toms::sDialogueState m_oDlg;         // the open dialogue
    toms::sShopState m_oShop;            // the store
    toms::sMenuState m_oMenuState;       // the player menu, Save / Load, the System tab
    toms::sSaveState m_oSave;            // the slot in use, the play time, the autosave
    toms::sScenarioState m_oScenario;    // a test scenario: what it expects, its overrides
    toms::sPreviewState m_oPreviews;     // the developer previews (--anim, --fx, --mesh-test)
    toms::sTownWorkState m_oWorkState;   // the town's board or a job on the screen (docs/gameplay/50)
    toms::sCinemaState m_oCinemaState;   // a story cinematic plays (docs/gameplay/48)
    toms::sSpriteSheet m_oSprites;       // the sprite layers, the prebuilt atlas

    // DEBUG: hide individual overlay subsystems to bisect stray-sprite bugs.
    // bit 1 = combat overlay, bit 2 = dialogue overlay, bit 4 = inventory UI.
    int m_iHideMask = 0;
    toms::sGauntlet m_oGauntlet;
    bool m_bBattleLogToStderr = false;

    // S3: the run's story state (choices, counters, side-story states, run flags, shards, floor
    // progress, deaths). GameConditionContext reads it, the run save persists it, and rebirth resets
    // it (docs/story/STORY_DATA_SCHEMA.md sections 8/9).
    toms::cRunStoryState m_oRun;
    // S3.5: the 70-floor tower as ordered data (data/story/floors/*.json). Empty when that data is
    // absent, and every use is guarded -- so a checkout without the floors still plays the eleven
    // hand-authored stages exactly as before.
    toms::cFloorTable m_oFloors;

    cIRenderer* m_pRen = nullptr;        // the bgfx renderer, created in loadAssets
    // Every atlas, clip file and particle file the game draws, loaded once and shared (docs/engine/12_RESOURCE_MANAGER.md).
    // Declared before what holds its resources, so it goes last and frees their textures while the renderer is up.
    std::unique_ptr<toms::res::cResourceManager> m_upRes;
    // Makes render objects from JSON (render_object.h): everything the floor's objects draw (map_objects.cpp's looks).
    // A description used for many objects is made once and cloned (instance()).
    toms::cRenderObjectFactory m_oRenderFactory;
    bool m_bHotReload = false;         // setHotReload: reload changed files about once a second
    int m_iHotReloadMs = 0;

    sPlayer m_oPl;
    std::string m_strVersionLabel;                        // data/version.json as the title shows it (version_label.h)
    bool m_bShowVersion = true;
    // Messages about a missing file (f_ResourceMissing) wait here until the map is on screen (startup loads happen behind the title, and a new game or a
    // load clears the notifications).
    std::vector<std::string> m_vResourceMessages;
    toms::sFileGate m_oGate;
    toms::dl::cDownloads* m_pDownloads = nullptr;
    static constexpr float m_fWalk3DTile = 100.0f;       // the map's pixels a tile, drawn in the scene

    // System > Debug: gameplay (docs/gameplay/29 §2): its own object, made once with the game. It keeps the view's
    // settings (the first-person camera, the hero, the see-through walls, the fog) and saves them; the game reads them
    // from it (f_Camera, f_Fog, ...), tells it when it switches the view (f_NoteView), and answers its events (the view
    // chosen, jump to a floor, reveal / forget the floor), set in f_SetUpGameplayDebug.
    toms::cGameplayDebug m_oGameplayDebug;
    // ... and its random maze (docs/gameplay/38, D1): makes one and asks the game to walk it (f_WalkMaze)
    toms::cMazeLab m_oMazeLab;
    // The dungeon tower (docs/gameplay/38 §5): its floors, made as the hero reaches them, and his record there
    std::unique_ptr<toms::cDungeonRun> m_upDungeon = std::make_unique<toms::cDungeonRun>();
    toms::cDungeonRun& m_oDungeon = *m_upDungeon;
    std::shared_ptr<toms::sMazeVisit> m_spMazeVisit;   // (shared: its type is only named here) the run as it was before the maze (maze_visit.h); none: he is not on one

    // Auto-play (docs/gameplay/34; game_auto.cpp): the pilot, its panel, and what the game keeps of the run here
    toms::cAutoPilot m_oAutoPilot;
    toms::cAutoPanel m_oAutoPanel;
    toms::cRunProgressWriter m_oAutoProgress;   // its simple log (progress.txt)
    std::string m_strAutoOut;           // its result's folder ("" none)
    bool m_bAutoWritten = false, m_bAutoWasFighting = false, m_bAutoWasWon = false, m_bAutoPanelSet = false;
    int m_iAutoFlushMs = 0;   // game time since its files were last written
    int m_iAutoDeaths = 0;              // the run's deaths when last seen (a new one: a fight lost)
    // The record (docs/gameplay/34 §6.1): run.sqlite in the run's folder; what happened each update, seen by f_AutoTrack
    toms::cRunRecord m_oAutoRecord;
    toms::sAutoProfile m_oAutoRunProfile;   // the run's settings (the pilot's, or the run played back)
    int m_iAutoUpdate = 0, m_iAutoGameMs = 0, m_iAutoSnapMs = 0;   // updates and game time since the run began; to the next snapshot
    std::string m_strAutoFloorSeen;
    bool m_bAutoFightSeen = false, m_bAutoTalkSeen = false;
    size_t m_nAutoBattleEvents = 0;
    int m_iAutoLvSeen = 0, m_iAutoFightHp0 = 0, m_iAutoFightExp0 = 0;
    // the replay
    toms::cRunReplay m_oReplay;
    toms::cReplayBrowser m_oReplayBrowser;
    bool m_bReplayBrowserSet = false, m_bReplayFromBrowser = false;
    bool m_bReplaySet = false;
    // Saved states (docs/gameplay/34 §6.7; run_states.h, game_states.cpp): the whole game at a quiet moment, every 5 game
    // minutes into the record; a replay's jump starts from the last one before where it goes
    toms::cRunStates m_oAutoStates;     // a run's: when the next is due
    bool m_bStateChecking = false, m_bStateCheckEach = false;
    size_t m_nStateCheckAt = 0;
    int m_iStateChecks = 0;
    std::vector<std::string> m_vStateCheckFails;
    // the tuning pause
    toms::cMonsterTuner m_oTuner;
    bool m_bTunePaused = false, m_bTunerSet = false;
    bool m_bAutoPaused = false;          // auto-play's Pause (the panel, the Pause key): the game waits
    std::string m_strTuneLastSave;
    bool m_bHostTools = true;
    int m_iFxGpuThresholdOverride = -1;                 // --fx-gpu-threshold (-1: the setting)

    // Items, stats, weapon levels, gear: each its own object (docs/project/12 §8), made once with the game; their data from
    // the files at load and from the save. game_inventory.cpp hands them the player's numbers and answers.
    toms::cItemBook m_oItems;            // data/items.json, the all-item file
    toms::cPlayerStats m_oStats;         // data/stats.json: the attributes, the level-ups; the Status tab's draft
    toms::cWeaponLevels m_oWeaponLevels; // each weapon's level (the smith's, docs/gameplay/30) and EXP
    toms::cOwnedGear m_oGear;            // the weapons / armor / talents owned (in the order got) and worn
    // (the battle's tuning, data/battle.json: m_oTuning)

    // Delayed calls of the scenes (the battle's damage numbers). battleTimers_ owns the battle's: reset when a battle
    // starts, so a number from the last fight never lands in the next one.
    toms::cTimerQueue m_oTimers;
    toms::cTimerOwner m_oBattleTimers;
    std::vector<glm::vec2> m_vDebugSymbolPoints;   // the battle editor's "Try": every staff attack shows this symbol
    std::vector<int> m_vDebugSymbolTimesMs;
    std::mt19937 m_oShakeRng{20261031u};
    std::mt19937 m_oMoveRng{20261025u};    // the monsters' next moves (reseeded each battle: the same fight goes the same way)
    // the plays' places and orders (the staff's circles, the sword's prompts, the bow's targets): new each battle and
    // each attack; a scenario test (its "test" frames) seeds it the same way every run, so its results repeat
    std::mt19937 m_oPlayRng{20261031u};

    // current stage id
    std::string m_strCurStage;
    std::string m_strDataDir;

    // Milestone 3: story flags + main-story beat, evaluated by GameConditionContext (game.cpp)
    // for door/key gating and dialogue `requires` gating. In-memory only this milestone — reading
    // and writing this to an actual save file on disk is Milestone 5's job (Stage Select's
    // "Continue"), per docs/architecture/IMPLEMENTATION_ROADMAP.md.
    toms::sMetaSaveData m_oMeta;
    // Milestone 7: per-tile enemy/item status (Milestone 3's Entity Status System, wired in for
    // real here) -- a defeated monster or collected item stays cleared when the floor is
    // reloaded (stairs, or Milestone 5's Stage Select hub), matching the owner's decision that
    // cleared floors don't repopulate. Keyed by entityStatusKey(stageId, x, y); in-memory only
    // for now, same "persistence is later work" caveat as meta_ and missionTrackers_. An opened
    // door is recorded too (EntityStatus::Opened, see openDoor): it stays open, and costs its key once.
    std::map<std::string, std::string> m_mapEntityStatus;
    // (the content: equipment, skills, forge, hub, actives, endings, rebirth -- m_oData)
    // Empty = no ending showing. The one writer is Game::triggerEnding() (game_combat.cpp);
    // dismissEndingScreen()/rebirth() (public, see their declarations above) both clear it.
    std::string m_strActiveEndingId;

    // Milestone 4 (Encounter Resolution): when a monster tile resolves to EncounterKind::
    // DialogueGate, the enemy instance is stashed here so a later `action.enterBattle` dialogue
    // choice knows what to fight. hasPendingEncounter_ guards against acting on a stale/unset
    // EnemyInst (whose numeric fields are otherwise uninitialized garbage, matching CombatState's
    // own `enemy` member convention — see startCombat()).
    sEnemyInst m_oPendingEncounterEnemy;
    bool m_bHasPendingEncounter = false;
    // Milestone 4 (Mission System): the definitions are content (m_oData.m_mapMissionDefs); the tracker map is live state
    // (a mission "started" by id is meaningful even before content defines what that id means).
    std::map<std::string, toms::sMissionTracker> m_mapMissionTrackers;
    // Milestone 5: transient toast queue -- {message, remaining_ms}, decremented in update().
    std::vector<std::pair<std::string, int>> m_vNotifications;
    bool m_bPerfShown = false;          // the performance checker's window (the host draws it: session_render.cpp)
    // M2 styling spike backdrop state. Declared unguarded so Game::draw() — shared between the
    // desktop and web builds — can call drawStylingSpikeBackdrop() unconditionally; it is a no-op
    // whenever stylingSpikeVisible_ is false. GameSession drives it (F2) on desktop and web.
    bool m_bStylingSpikeVisible = false;
    int m_iTotalStages = 10;   // highest stage index (derived from data/stages at loadStage)
    // (the store: m_oShop; the in-game menu, the player menu's System tab: m_oMenuState)
    bool m_bEmulatedFormats = false;        // f_SetEmulatedFormatsAllowed

    // miniaudio backs both desktop (native device backends) and the browser
    // build (Web Audio via Emscripten) behind this one interface -- no-op
    // when no audio device/context is available (e.g. headless CI).
    sAudio m_oAudio;

    // ---- Title phase state (see the public title block above) ----
    toms::cTitleScreen m_oTitle;
    toms::sGameSettings m_oSettings;
    toms::cLocale m_oLocale;
    // Which key and gamepad button does what, and Settings > Controls that changes it (docs/gameplay/46)
    toms::cControls m_oControls;
    toms::cControlsScreen m_oControlsScreen{toms::cControlsScreen::sData{m_oControls, m_oSettings, m_oLocale}};
    // (the slot, the play time, the autosave: m_oSave)
    static constexpr int m_iEventLogCheckEveryMs = 500;
    float m_fUiScale = 1.0f;    // setUiScale(): dialogue box size on phones
    int m_iScreenShort = (int)toms::g_uShortSide;   // f_SetScreenShort: the screen's short side in pixels (the text's default size)
    bool m_bPhone = false;      // f_SetPhone: Settings > Graphics' defaults are a phone's
    toms::sArena m_oArena;
    std::set<int> m_setTutorialSeen;       // the tutorial's "once" steps done since this new game began
    bool m_bSkipStartStory = false;
    toms::sMiniGameState m_oMiniGame;
    toms::sMiniGameTable m_oMiniGames;   // data/minigames.json

    // ---- cGameArt (game_art.h): made with the game, handed its data (docs/project/14 §9)
    std::unique_ptr<toms::cGameArt> m_upArt = f_MakeArt();
    toms::cGameArt& m_oArt = *m_upArt;
    // ---- cActorCast (actor_cast.h): the 3D fighters' data and files (docs/engine/29_3D_HERO.md §4)
    std::unique_ptr<toms::cActorCast> m_upCast = f_MakeCast();
    toms::cActorCast& m_oCast = *m_upCast;
    // ---- cHeroProgress (hero_progress.h): made with the game, handed its data (docs/project/14 §9)
    std::unique_ptr<toms::cHeroProgress> m_upProgress = f_MakeProgress();
    toms::cHeroProgress& m_oProgress = *m_upProgress;
    std::unique_ptr<toms::cQuickKill> m_upQuickKill = f_MakeQuickKill();   // (quick_kill.h; docs/gameplay/58)
    toms::cQuickKill& m_oQuickKill = *m_upQuickKill;
    // ---- cOverlays (overlays.h): made with the game, handed its data (docs/project/14 §9)
    std::unique_ptr<toms::cOverlays> m_upOverlays = f_MakeOverlays();
    toms::cOverlays& m_oOverlays = *m_upOverlays;
    // ---- cFloorRules (floor_rules.h): made with the game, handed its data (docs/project/14 §9)
    std::unique_ptr<toms::cFloorRules> m_upFloorRules = f_MakeFloorRules();
    toms::cFloorRules& m_oFloorRules = *m_upFloorRules;
    // ---- cBattleSystem (battle_system.h): made with the game, handed its data (docs/project/14 §9)
    std::unique_ptr<toms::cBattleSystem> m_upBattleSys = f_MakeBattleSys();
    toms::cBattleSystem& m_oBattleSys = *m_upBattleSys;
    // ---- cWalkView3D (walk_view3d.h): made with the game, handed its data (docs/project/14 §9)
    std::unique_ptr<toms::cWalkView3D> m_upWalkView = f_MakeWalkView();
    toms::cWalkView3D& m_oWalkView = *m_upWalkView;
    // ---- cTownView (town_view.h): the 3D town outside the tower (docs/gameplay/39)
    std::unique_ptr<toms::cTownView> m_upTown = f_MakeTown();
    toms::cTownView& m_oTown = *m_upTown;
    // ---- cTownWork (town_work.h): the town's jobs and quests (docs/gameplay/50); game_work.cpp answers it
    std::unique_ptr<toms::cTownWork> m_upWork = f_MakeWork();
    toms::cTownWork& m_oWork = *m_upWork;
    toms::sBondRun m_oBondRun;               // the affinity scene on the screen (docs/gameplay/51)
    std::unique_ptr<toms::cJobView> m_upJobView = f_MakeJobView();   // ... drawn (job_view.h)
    toms::cJobView& m_oJobView = *m_upJobView;
    // ---- cCinemaSystem (cinema_system.h): the story's cinematics (docs/gameplay/48); game_cinema.cpp answers it
    std::unique_ptr<toms::cCinemaSystem> m_upCinema = f_MakeCinema();
    toms::cCinemaSystem& m_oCinema = *m_upCinema;
    toms::sEndingScene m_oEndingScene;   // an ending waiting for its cut scene and its page
    toms::sCinemaRun m_oCinemaRun;       // the fight of the one playing, and the event it was started for
    // ---- cStorySystem (story_system.h): made with the game, handed its data (docs/project/14 §9)
    std::unique_ptr<toms::cStorySystem> m_upStory = f_MakeStory();
    toms::cStorySystem& m_oStory = *m_upStory;
    // ---- cFileGate (file_gate.h): made with the game, handed its data (docs/project/14 §9)
    std::unique_ptr<toms::cFileGate> m_upFileGate = f_MakeFileGate();
    toms::cFileGate& m_oFileGate = *m_upFileGate;
    // ---- cGraphicsLevel (graphics_level.h): Settings > Graphics quality (docs/engine/27 §1.2)
    std::unique_ptr<toms::cGraphicsLevel> m_upGraphicsLevel = f_MakeGraphicsLevel();
    toms::cGraphicsLevel& m_oGraphicsLevel = *m_upGraphicsLevel;
    // ---- cTitleSong (title_song.h): the title's song (docs/gameplay/52); game_song.cpp answers it
    std::unique_ptr<toms::cTitleSong> m_upSong = f_MakeSong();
    toms::cTitleSong& m_oSong = *m_upSong;
    // ---- cCloudSave (cloud/cloud_save.h): the saves in the player's Google Drive (docs/gameplay/59); game_cloud.cpp answers it
    std::unique_ptr<toms::cCloudSave> m_upCloud = f_MakeCloud();
    toms::cCloudSave& m_oCloud = *m_upCloud;
    // ---- cGameUi (game_ui_system.h): made with the game, handed its data (docs/project/14 §9)
    std::unique_ptr<toms::cGameUi> m_upUi = f_MakeUi();
    toms::cGameUi& m_oUi = *m_upUi;
    // ---- cPreviews (previews.h): made with the game, handed its data (docs/project/14 §9)
    std::unique_ptr<toms::cPreviews> m_upPreviewSys = f_MakePreviewSys();
    toms::cPreviews& m_oPreviewSys = *m_upPreviewSys;
};
