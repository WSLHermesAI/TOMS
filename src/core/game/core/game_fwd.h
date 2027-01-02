// game_fwd.h -- the game's types by name only. A header that keeps a reference or a pointer, or names a type in a
// function's line, includes this one; the .cpp that looks into a type includes that type's own header (the owner,
// 2026-12-16; docs/project/15_FILE_SIZE_AND_HEADERS.md). So a change in one type's header compiles only the files that use it.
// A type missing here: add its line (class, struct or enum class as it is declared: MSVC's names differ by it).
#pragma once

#include "json_fwd.h"   // nlohmann::json by name
#include <glm/fwd.hpp>  // glm::vec2, mat4, ... by name

#include <cstdint>
#include <map>
#include <string>
#include <vector>

class cIRenderer;
class cMapFloor;
class cMapObject;
struct sAudio;
struct sBattleFoe;
struct sCombatState;
struct sEnemyInst;
struct sEntity;
struct sMapView;
struct sPlayer;
struct sQuad;
struct sStage;
struct sStoreItemDef;

namespace toms {
struct sMazeVisit;
struct sActorCue;
struct sActorDef;
struct sFxPlace;
class cActor3D;
class cActorCast;
struct sKeepRules;   // engine/memory_keeper.h
namespace fx { class cEffectInstance; }
class cAttackMoment;
class cControlsScreen;
class cControls;
class cBattleNode;
class cBattleCommands;
class cBattleSystem;
class cUltimateShow;
class cDodgeGame;
enum class eDodgeEvent;
struct sUltimateCue;
class cCombatSystem;
class cDungeonRun;
class cEventBus;
class cFileGate;
class cFloorRules;
class cFloorTable;
class cFpPad;
struct sUiControls;
struct sUiCinema;
struct sKeyFingerFrame;
class cKeyFinger;
class cGameArt;
class cGraphicsLevel;
class cGameUi;
class cGameplayDebug;
class cHeroMover;
class cHeroProgress;
class cItemBook;
class cLocale;
class cMainScreenNode;
class cMiniMap;
class cOverlays;
class cOwnedGear;
class cPlayerStats;
class cPreviews;
class cRoamer;
class cQuickKill;
struct sQuickFoe;
class cRunAway;
class cRunStoryState;
class cStorySystem;
class cTimerOwner;
class cTimerQueue;
class cTouchPlay;
class cTitleScreen;
class cTownView;
class cTitleSong;
class cCloudSave;
class cTownWork;
class cJobView;
struct sTownWorkState;
struct sWorkTower;
struct sUiWork;
class cCinemaSystem;
class cWalkView3D;
class cWeaponLevels;
enum class eDlgMode;
enum class eItemAction;
enum class eMainMenuRow;
enum class eMenuTab;
enum class ePace;
enum class ePlayType;
enum class eTitleAction;
struct sArena;
struct sAutoBattle;
enum class eAutoBattleDo;
struct sBattle3DCamera;
struct sBattle3DLight;
struct sBattleEvent;
struct sBattleTuning;
struct sBattleViewState;
struct sCellRules;
struct sCinemaState;
struct sComboResult;
struct sComboTier;
struct sDialogueState;
struct sEventCheck;
struct sFileGate;
struct sFpPadScreen;
struct sGameContent;
struct sGameSettings;
struct sGauntlet;
struct sItemButton;
struct sItemCell;
struct sLogEntry;
struct sMainAction;
struct sMainFrame;
struct sMenuState;
struct sMetaSaveData;
struct sMiniGameState;
struct sMiniGameTable;
struct sMiniMapFrame;
struct sMissionTracker;
struct sMomentEvent;
struct sMoveDef;
struct sPowerBarParams;
struct sPreviewState;
struct sRunSaveData;
struct sSaveState;
struct sScenarioState;
struct sShopState;
struct sShowBeat;
struct sSpecialMove;
struct sSpecialMoveTable;
struct sSpellDef;
struct sSpriteSheet;
struct sStage3DView;
struct sStairLink;
struct sTouchHit;
struct sTouchPlaySettings;
struct sTowerChapter;
struct sTowerState;
struct sTravelState;
struct sTutorialStep;
struct sUiDialogue;
struct sUiEnding;
struct sUiHud;
struct sUiMiniGame;
struct sUiPlayer;
struct sUiStageSelect;
struct sUiStairs;
struct sUiStore;
struct sUiTitle;
struct sUiTouchItem;
struct sScenarioReport;       // game_scenario/scenario_parts.h
struct sUiBattle;
struct sUiMain;
struct sUiMenu;
struct sUiOverlay;
struct sUiRow;
struct sUiSaveLoad;
struct sUiState;
struct sUiTowerRow;
struct sWalk3DCamera;
struct sWalk3DFog;
struct sWalkState;
struct sWeaponFx;
struct sWeaponPlayTable;

// tiles the hero has seen (the fog) or walked: floor id -> a byte a tile, and the width those bytes were made for
using tSeenTiles = std::map<std::string, std::vector<uint8_t>>;
using tSeenWidths = std::map<std::string, int>;
}  // namespace toms

namespace toms::anim {
struct sAtlasSet;
struct sClip;
}  // namespace toms::anim

namespace toms::dl {
class cDownloads;
}  // namespace toms::dl

namespace toms::res {
class cAnimRes;
class cParticleRes;
class cResourceManager;
}  // namespace toms::res

namespace toms::talk {
struct sMenuEntry;
struct sNpcDef;
}  // namespace toms::talk
