// game_types.h -- the game's types: everything game.h knew before class cGame (the engine, the data tables, the state
// groups, sPlayer, eStageArrival). The systems cGame is made of (docs/project/14 §9) include this, not game.h: they never
// know cGame.
#pragma once
#include "text_keys.h"     // toms::<GROUP>_TEXT: every line of text by its key
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include <array>
#include <memory>
#include <vector>
#include <set>
#include <string>
#include <map>
#include <random>
#include <json.hpp>
#include "object.h"      // Trackable base: Player/EnemyInst/CombatState/Game are tracked
#include "render_iface.h"
#include "game_state.h"  // toms::GameState — see Game::currentState()
#include "save_slots.h"
#include "tower_run.h"     // toms::TowerRunRules, StaminaClock: the tower in climbs (docs/gameplay/27 §3)  // toms::SlotSummary -- the Save / Load screen's slot cards
#include "save_system.h" // toms::MetaSaveData — see Game::meta_ (Milestone 3; disk persistence is Milestone 5's job)
#include "mission_system.h" // toms::MissionDefinition/MissionTracker — see Game::missionDefs_/missionTrackers_
#include "power_bar.h"
// power_bar.h: toms::PowerBarParams/simulatePosition/... — see CombatState's Phase
#include "equipment_system.h" // toms::EquippedSet/EquipmentDefinition — see Game::equipped_/equipmentDefs_
#include "skill_system.h"     // toms::SkillDefinition — see Game::skillDefs_ (S4: the skill tree)
#include "forge_system.h"     // toms::ForgeRecipeDefinition — see Game::forgeDefs_ (S5: forging)
#include "hub_system.h"       // toms::HubLocationDefinition — see Game::hubDefs_ (S6: village hub)
#include "equipment_actives.h" // toms::ActiveDefinition — see Game::activeDefs_ (S7: equipment actives)
#include "ending_system.h"    // toms::EndingsTable — see Game::endingsTable_ (M7: the 15-ending resolver)
#include "cycle_system.h"     // toms::CyclesConfig — see Game::cyclesConfig_ (M8: rebirth)
#include "entity_status.h"   // toms::EntityStatus/entityStatusKey — see Game::entityStatus_
#include "roamer.h"
#include "combat_system.h"   // toms::CombatSystem -- a fight's timing rules (game_combat_foes.cpp asks it)
#include "run_away.h"        // toms::RunAway -- a monster that wanders and runs from the player (docs/gameplay/31)          // toms::Roamer — S1: floor wanderers that chase the player
#include "run_state.h"       // toms::RunStoryState — S3: choices/counters/side stories/flags/shards
#include "talk_system.h"     // toms::talk -- NPCs and their events (docs/gameplay/event_editor/08_NPC_DIALOGUE.md)
#include "floor_table.h"     // toms::FloorTable — S3.5: the 70-floor tower as ordered data
#include "stage.h"
#include "ui_state.h"       // toms::UiState -- what the UI shows (see buildUiState)
#include "title_screen.h"    // toms::TitleScreen/TitleAction — the title phase (New Game/Continue/Settings)
#include "game_settings.h"   // toms::GameSettings — persisted preferences (language, slots)
#include "fighter_view.h"     // toms::FighterView — a fighter on the battle screen, 2D or 3D (docs/gameplay/18)
#include "event_bus.h"       // toms::cEventBus, cSubscription -- cGame::m_oBus, m_vBusSubs
#include "game_events.h"     // the signals on cGame::m_oBus (sFloorLeft)
#include "safe_timer.h"      // toms::TimerQueue / TimerOwner -- delayed calls that die with their owner (battle numbers)
#include "tween.h"           // toms::Tween -- the damage numbers' rise
#include "player_menu_rules.h" // toms::LevelPoints -- attribute points by level (stats.json levelUp.points)
#include "res_keys.h"        // toms::key / toms::pattern -- every file by key (assets/media/resources.json)
#include "weapon_upgrade.h"  // toms::WeaponUpgradeRules, DropEntry -- the smith's upgrades, the drops (docs/gameplay/30)
#include "weapon_play.h"     // toms::WeaponPlayTable -- data/weapon_play.json (docs/gameplay/07_GAMEPLAY_PLAN.md §5.6)
#include "circle_symbols.h"  // toms::CircleSymbolTable -- data/circle_symbols.json (docs/gameplay/22 §5.1)
#include "combo_play.h"      // toms::ComboPlay -- Battle v3's point play (docs/gameplay/07 §4, §5.1)
#include "touch_play.h"      // toms::TouchPlay -- each weapon's own play: bow, slice, circles (docs/gameplay/15 §3.3)
#include "special_moves.h"          // toms::SpecialMoveTable -- special moves and special guards as data (docs/gameplay/16 §6)
#include "battle_party.h"    // toms::nextStanding, BattleEvent -- 1-3 monsters, the battle log (docs/gameplay/13 §4.6)
#include "battle_rules.h"    // toms::LooksTable, MonsterEvent, MovesTable, PaceSettings, BreakSettings (docs/gameplay/13)
#include "battle_cells.h"
#include "mini_game.h"       // toms::MiniGameTable -- reusable reward events (docs/gameplay/07 phase 6)
#include "art_styles.h"      // toms::ArtStyle — the selectable art styles (assets/media/styles)
#include "atlas_file.h"      // toms::AtlasFile — the prebuilt sprite atlas (tools/atlas)
#include "particle_fx.h"
#include "render_object.h"   // toms::RenderObject -- what a floor object draws for a status (map_objects.cpp)     // toms::fx — particle effects on the atlases (docs/engine/07_PARTICLES.md)
#include "anim_player.h"     // toms::anim — node animations on that atlas (anim_clip.h)
#include "resource_types.h"  // toms::res — the resource cache: atlases, clips, effects (docs/engine/12_RESOURCE_MANAGER.md)
#include "map_objects.h"     // MapObject / MapFloor — the floor's things, a class per kind (docs/engine/12 §4.10)
#include "localization.h"    // toms::Locale — key -> localized string (data/text.json)
#include "mini_map.h"          // toms::cMiniMap -- the 3D floor's mini map, an object of its own (docs/gameplay/29 §3b)
#include "gameplay_debug.h"   // toms::cGameplayDebug -- System > Debug: gameplay, an object of its own (docs/gameplay/29 §2)
#include "item_book.h"        // toms::cItemBook -- data/items.json, an object of its own
#include "player_stats.h"     // toms::cPlayerStats -- the attributes, level-ups, the Status tab's points
#include "weapon_levels.h"    // toms::cWeaponLevels -- each weapon's level and EXP
#include "owned_gear.h"       // toms::cOwnedGear -- the gear owned and worn
#include "attack_moment.h"    // toms::cAttackMoment -- a monster attack's beat, an object of its own (docs/gameplay/27 §2)
#include "stage_node.h"       // toms::cStageNode -- walking a floor as a node: the floor, its brains, its views
#include "battle_node.h"      // toms::cBattleNode -- a fight as a node: its state (battle_state.h), systems, art
#include "main_screen_node.h"  // toms::cGameNode, cNodeTree, cMainScreenNode -- the game as a tree of nodes (docs/project/14)
#include "fp_pad.h"           // toms::cFpPad -- the first-person view's arrows on the screen, an object of its own (docs/gameplay/29 §1)
#include "Audio.h"        // SFX (miniaudio) -- native device backends on desktop, Web Audio in the browser

struct sPlayer : public cTrackable {
    int m_iHp, m_iMaxhp, m_iAtk, m_iDef, m_iGold, m_iExp, m_iLv;
    int m_iKeyYellow = 0, m_iKeyBlue = 0, m_iKeyRed = 0;
    int m_iCrystals = 0;   // the second currency (docs/gameplay/07 phase 6): earned by the reward events (mini_game.h)
    int m_iX = 1, m_iY = 1;
    // inventory: list of item ids (a 9-grid, extendable UI). Keys/coins are NOT
    // stored here (they apply immediately); usable items (gems/potions/exp/scroll) are.
    std::vector<std::string> m_vInv;
    // The attributes of data/stats.json (str, dex, agi, ...) by id: base + level-ups + items used.
    // Worn equipment adds on top (Game::attrValue). Nothing in battle reads them yet.
    std::map<std::string, int> m_mapAttrs;
    int m_iAttrPoints = 0;   // attribute points not placed yet (stats.json levelUp.freePoints a level)
    int m_iMp = -1;          // the magic points left (docs/gameplay/33 §2); -1 = full (the max is from the level and INT)
    sPlayer() : m_iHp(100), m_iMaxhp(100), m_iAtk(10), m_iDef(5), m_iGold(0), m_iExp(0), m_iLv(1) {}
    TOMS_OBJECT(Player)
};

// cGame's state, grouped by what it is for (docs/project/14_GAME_NODES.md §8): each group a struct of its own, in state/
#include "state/game_content.h"       // toms::sGameContent      m_oData      the content tables, read once
#include "state/battle_tuning.h"      // toms::sBattleTuning     m_oTuning    battle.json and the battle's data files
#include "state/battle_view_state.h"  // toms::sBattleViewState  m_oBView     the battle screen: 3D view, boxes, rigs, fx
#include "state/walk_state.h"         // toms::sWalkState        m_oWalk      walking: held arrows, 3D view, fog, first person
#include "state/travel_state.h"       // toms::sTravelState      m_oTravel    floors: story lines, Stage Select, stairs, notices
#include "state/tower_state.h"        // toms::sTowerState       m_oTower     climbs: stamina, the climb, its tally
#include "state/dialogue_state.h"     // toms::sDialogueState    m_oDlg       the open dialogue (sDialogueChoice)
#include "state/shop_state.h"         // toms::sShopState        m_oShop      the store (sStoreItemDef)
#include "state/menu_state.h"         // toms::sMenuState        m_oMenuState the player menu and its System tab
#include "state/save_state.h"         // toms::sSaveState        m_oSave      the slot, the play time, the autosave
#include "state/scenario_state.h"     // toms::sScenarioState    m_oScenario  a test scenario and its overrides
#include "state/preview_state.h"      // toms::sPreviewState     m_oPreviews  --anim / --fx / --mesh-test previews
#include "state/sprite_sheet.h"       // toms::sSpriteSheet      m_oSprites   sprite layers, the atlas, art styles

// M9 (stair alignment): which tile a stage load should place the player on. Every floor's
// stairs_down is now forced to sit exactly where the previous floor's stairs_up landed (see
// docs/story/STAIR_ALIGNMENT.md), so arriving via a specific staircase has a real, correct tile
// to land on instead of always falling back to the floor's '@'/default spawn.
enum class eStageArrival { Fresh, FromBelow, FromAbove };

namespace toms::dl { class cDownloads; }   // the web's files downloaded when needed (downloads.h)

// The game's own types that were declared inside cGame: the systems (docs/project/14 §9) use them too.
namespace toms {

struct sBattle3DCamera {
    glm::vec3 m_v3Eye{0.0f, 1.5f, 4.0f}, m_v3Look{0.0f, 0.9f, 0.0f};
    float m_fFovYDeg = 45.0f;
    float m_fDim = 0.0f;   // 0..1: a special move darkens the stage (the 2D backdrop's black veil, as light)
    float m_fMoon = 1.0f;  // the moonlight now (clouds passing: battle.json "clouds")
};
// A point light on the stage this frame: a brazier's fire (flickering), a hit's flash (docs/gameplay/21 §4.4).
struct sBattle3DLight {
    glm::vec3 m_v3Pos{0.0f}, m_v3Color{1.0f};
    float m_fIntensity = 1.0f, m_fRange = 6.0f;
};
struct sWalk3DCamera {
    glm::vec3 m_v3Eye{0.0f, 8.0f, 6.0f}, m_v3Look{0.0f};
    float m_fFovYDeg = 40.0f;
    glm::vec4 m_v4SeeThrough{0.0f};   // first person: walls between the eye and the hero (xyz), w metres round, drawn half
    float m_fSeeThroughAlpha = 0.5f;   // how much of them stays (firstPerson "seeThroughAlpha")
    // where the camera is going (no easing left: the hero's tile, his facing), and a key that changes only when that
    // does (the floor, the tile, the facing, the view): the instanced walls are culled again on a new key (§8.2)
    glm::vec3 m_v3EyeTarget{0.0f, 8.0f, 6.0f}, m_v3LookTarget{0.0f};
    uint64_t m_u64PoseKey = 0;
};
struct sWalk3DFog {
    bool m_bOn = false, m_bCheap = false;
    glm::vec2 m_v2Center{0.0f};              // x, z (metres): easing after the hero as the camera does
    float m_fClear = 4.0f, m_fFade = 6.0f, m_fSeenBright = 0.45f;
    glm::vec3 m_v3Color{0.0f};
    int m_iW = 0, m_iH = 0, m_iVersion = 0;
    const std::vector<uint8_t>* m_pSeen = nullptr;   // this floor's seen tiles (0 / 255, row by row)
};
               // its time, while it runs
   // after its pointer or time: a sound per arrow, resolve when done
                 // its next move (its intent) and the wait before it
                     // Game::update: the monsters' clocks, stuns and timed events
  // its look's sound and particle for a status, and its clip
     // the player's ("player" in looks.json)
                  // quick jabs cut a running combo short
   // the override, else the weapon's, else data/battle.json's
// ---- a boss's fight as a sequence (game_gauntlet.cpp, docs/gameplay/25): its guards one at a time, then the boss ----
struct sGauntlet {
    bool m_bOn = false;
    std::vector<sEnemyInst> m_vSteps;   // each fight's lead: the guards' rounds, then the boss (last)
    std::vector<std::vector<sEnemyInst>> m_vParties;   // ...and who fights beside it (a round of 2 or 4: docs/gameplay/27 §3.3)
    int m_iStep = 0;                   // the fight now
    bool m_bAdvance = false;           // a guard just beaten: on to the next fight (no result screen)
};
// The Items tab's grid / the Equipment tab's grid, in display order.
struct sItemCell { enum eKind { Inv, Key, Gear } m_eKind; std::string m_strId; int m_iCount = 1; };
enum class eItemAction { Use, Equip, Unequip, Drop };
struct sItemButton { eItemAction m_eAction; bool m_bEnabled; };
// The Events tab: chapters reached and missions accepted, in progress first.
// kind 0 chapter, 1 mission, 2 event. connected: the names of linked events ("？？？" for one not met yet).
struct sLogEntry { int m_iKind = 0; std::string m_strId, m_strTitle, m_strDesc; bool m_bDone = false; std::vector<std::string> m_vConnected; };
         // this floor's (0 / 255 a tile, the floor's size)
                             // every frame: the hero's tile
        // this floor's, made (never seen) when it has none or its size changed
// ---- the web's downloads (game_downloads.cpp, docs/engine/26 §4) ----
struct sFileGate {
    bool m_bOn = false;
    bool m_bBattle = false;          // a battle's (no "please wait" of its own: only while something downloads)
    int m_iShownMs = 0;              // how long it has been on the screen ("讀取資料中" shows at least fileCheckMs)
    std::vector<std::string> m_vFiles;
};
// The Main page's row order/count as a pure function of the two flags above (plus the three
// always-present rows) -- so draw and every input handler below call this ONE function instead
// of separately re-deriving "is Forge row 3 or row 4 this time," the same principle
// skillMenuOrder()/forgeMenuOrder() already apply to their own sub-pages.
enum class eMainMenuRow { Store, Save, Settings, Debug, Skills, Village, Forge, Fullscreen, GiveUp, BackToTitle };
// The weapon test arena (scene "arena", toms_game --arena; docs/gameplay/07_GAMEPLAY_PLAN.md phase 0): fight after fight
// against the listed enemies in turn, full HP each time, no rewards and no story effects (no deaths counted).
struct sArena {
    bool m_bOn = false;
    std::vector<std::string> m_vEnemies;
    nlohmann::json m_jOverrides;     // "battle"'s hp / atk / def / atk_interval_ms, for every fight
    size_t m_nNext = 0;
    int m_iFights = 0, m_iWins = 0, m_iLosses = 0;
    bool m_bTrial = false;           // the start story's weapon trial (docs/gameplay/07 phase 3): one fight, then back to the master
    bool m_bTraining = false;        // the training ground (docs/gameplay/16 §5): fightsMax fights, EXP and weapon wins x2
    int m_iFightsMax = 0, m_iHpBefore = 0, m_iExpGained = 0, m_iWeaponExpGained = 0;
    int m_iTutorialStep = -1, m_iTutorialCount = 0;   // the new game's tutorial: this fight's step (-1: none)
    int m_iTutorialPopMs = 0;        // how long since its box popped up
};
struct sMiniGameState {
    bool m_bOpen = false;
    std::string m_strId;
    int m_iPhase = 0;              // 0: the text, waiting to start; 1: playing; 2: the result
    toms::cComboPlay m_oPlay;
    int m_iReward = 0;
};

}  // namespace toms
