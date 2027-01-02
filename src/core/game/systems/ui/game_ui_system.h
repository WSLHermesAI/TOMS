// game_ui_system.h -- the game's screens as one object (docs/project/14 §9; ui/ui_state.h): what every RmlUi screen
// shows each frame (f_BuildUiState) and what its buttons do (f_UiEvent); the player menu and its tabs, the store, Stage
// Select, the title's pages, the main screen's rows. The top of the systems: handed the state and every system below it;
// what only the game can do (load a floor, a new run, back to the title) it asks on the bus.
#pragma once

#include "game_fwd.h"   // every type below by name only; the .cpp includes what it looks into

#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace toms {

// The data cGameUi works on, owned by the game (or its nodes): handed in once, when the game makes it.
struct sGameUiData {
    toms::sShopState& m_oShop;
    toms::cItemBook& m_oItems;
    sPlayer& m_oPl;
    toms::cStorySystem& m_oStory;
    toms::cOwnedGear& m_oGear;
    toms::cWeaponLevels& m_oWeaponLevels;
    toms::cHeroProgress& m_oProgress;
    toms::sMenuState& m_oMenuState;
    std::map<std::string, std::string>& m_mapEntityStatus;
    toms::tSeenTiles& m_mapFogSeen;
    toms::tSeenTiles& m_mapWalked;
    toms::tSeenWidths& m_mapWalkedWidth;
    toms::tSeenWidths& m_mapFogSeenWidth;
    toms::sWalkState& m_oWalk;
    toms::cRunStoryState& m_oRun;
    std::map<std::string, toms::sMissionTracker>& m_mapMissionTrackers;
    toms::sMetaSaveData& m_oMeta;
    std::vector<std::pair<std::string, int>>& m_vNotifications;
    sCombatState& m_oCs;
    toms::sDialogueState& m_oDlg;
    toms::sTravelState& m_oTravel;
    toms::sSaveState& m_oSave;
    toms::cTitleScreen& m_oTitle;
    toms::cFloorTable& m_oFloors;
    toms::sTowerState& m_oTower;
    toms::sGameContent& m_oData;
    sAudio& m_oAudio;
    toms::cPlayerStats& m_oStats;
    toms::cOverlays& m_oOverlays;
    toms::cHeroMover& m_oMover;
    toms::cFileGate& m_oFileGate;
    toms::cGraphicsLevel& m_oGraphicsLevel;
    std::string& m_strCurStage;
    toms::cEventBus& m_oBus;
    toms::cLocale& m_oLocale;
    sStage& m_oSt;
    toms::cFloorRules& m_oFloorRules;
    toms::cGameArt& m_oArt;
    toms::cBattleSystem& m_oBattleSys;
    toms::sBattleTuning& m_oTuning;
    int& m_iTotalStages;
    toms::cGameplayDebug& m_oGameplayDebug;
    toms::sGameSettings& m_oSettings;
    toms::cWalkView3D& m_oWalkView;
    toms::sSpriteSheet& m_oSprites;
    bool& m_bSkipStartStory;
    toms::cMainScreenNode& m_oMain;
    bool& m_bShowVersion;
    std::string& m_strVersionLabel;
    std::string& m_strActiveEndingId;
    int& m_iHideMask;
    cIRenderer*& m_pRen;
    toms::sBattleViewState& m_oBView;
    toms::sCellRules& m_oCellRules;
    sArena& m_oArena;
    sMiniGameState& m_oMiniGame;
    toms::sMiniGameTable& m_oMiniGames;
    float& m_fUiScale;
    toms::cDungeonRun& m_oDungeon;
    toms::cTownView& m_oTown;
    toms::cControlsScreen& m_oControlsScreen;
    toms::cTownWork& m_oWork;
    toms::cTitleSong& m_oSong;
    toms::cCloudSave& m_oCloud;
};

class cBattleUi;
class cPlayerMenuUi;
class cScreensUi;
class cSystemPageUi;
class cTitleUi;
class cTouchPlayUi;

class cSaveWriter;

class cGameUi : private sGameUiData {
public:
    using sData = sGameUiData;
    explicit cGameUi(const sData& l_oD);
    ~cGameUi();
    cGameUi(const cGameUi&) = delete;   // (its screens point at it)
    cGameUi& operator=(const cGameUi&) = delete;

    static constexpr int m_iMenuTabs = 6;
    static constexpr int m_iStoreSellTab = 4;

    // ---- UI (RmlUi, see ui/ui_state.h) ----
    // buildUiState(): what every screen shows this frame. uiEvent(): a button in one of the
    // assets/media/ui/*.rml documents was pressed ("inv_use", "menu_row" with the row, ...).
    void f_BuildUiState(toms::sUiState& l_oOut) const;
    void f_UiEvent(const std::string& l_strName, int l_iArg);
    eMenuTab f_PlayerMenuTab() const;
    void f_OpenPlayerMenu(int l_iTab = -1);
    void f_ClosePlayerMenu();
    void f_PlayerMenuTab(int l_iDelta);
    void f_PlayerMenuMove(int l_iDx, int l_iDy);
    void f_PlayerMenuActivate();
    void f_PlayerMenuBack();
    // I: the Items tab (closes the menu when it is already on Items). The web harness calls it too.
    void f_ToggleInventory();
    void f_StoreKey(int l_iKey);
    void f_OpenStore(bool l_bAnyway = false);   // anyway: a test's, its house a ruin or not
    void f_OpenSmith();                         // from a talk with him: his panel on the main screen
    bool f_SayRuin(const std::string& l_strAct);   // the place this main screen event opens is a ruin: a dialog says so (false: it stands)
    void f_CloseStore();
    void f_OpenStageSelect();
    // Settings > Test: jump to any floor: the same list with no locks (for testing; the owner, 2026-11-26)
    void f_OpenStageSelectTest();
    void f_CloseStageSelect();
    void f_OpenInGameMenu();
    void f_InGameMenuMove(int l_iDelta);
    void f_InGameMenuActivate();
    void f_InGameMenuBack();
    // Keyboard input, in the same shape the other overlays use: a direction move, a confirm and
    // a cancel. Each routes to the current title page (mouse/touch: uiEvent("title_row", ...)).
    void f_TitleMove(int l_iDx, int l_iDy);
    void f_TitleConfirm();
    void f_TitleCancel();
    // Starts a brand new run: default player stats, cleared meta/story/entity progress, and a
    // fresh slot (or the lowest-numbered slot when all are taken). Writes the slot immediately.
    // The overload starts the run in a specific slot -- what the Continue page's "start a new
    // game in this (empty) slot?" dialog needs.
    void f_NewGame();
    void f_NewGame(int l_iSlot);
    // Resumes slot N (1-based). Returns false (and leaves the title open) when that slot has no
    // save, so the caller can show "no save here" instead of dropping the player into nothing.
    bool f_ContinueFromSlot(int l_iSlot);
    // Re-reads the slot files into the title's Continue list.
    void f_RefreshSlots();
    // Writes the current run to activeSlot() atomically (no-op when no slot is active).
    void f_SaveCurrentRun();          // a copy of the run to the writer, in the background (save_writer.h)
    void f_WaitSaved() const;         // until it is on the disk: before a slot is read, before the game ends
    bool f_SaveFailed();              // since the last call: the run is still to be written
    // Applies settings_.language to the string table and persists settings.json.
    void f_ApplyLanguage();
    // The UI's sprite sheet: RCSS made from spriteAtlas_, which GameUi serves to RmlUi as
    // "_atlas.rcss" -- so the UI draws from the same packed texture as the map. Empty without a
    // prebuilt atlas. The revision changes whenever an atlas is loaded.
    std::string f_UiSpritesheet() const;
    // Sprites the UI or the data (items, store) can ask for that the atlas lacks; empty = fine.
    std::vector<std::string> f_MissingUiSprites() const;
    // ...its power-up: the clip, the particles, the rumble, the clock waits
    // one swipe or tap of a free mode (17 §5); true: the fight is won
    // a play's answer that hits at once (the sword's cut, the staff's spell)
    std::string f_TutorialText(const toms::sTutorialStep& l_oStep) const;
    std::string f_PlayHint() const;
    // S3.5 step (a)/(b): the run's progression source. `floorMode()` is false only when the floor
    // data is missing; `totalStages`/the HUD counter/the hub all read the table when it is present.
    bool f_FloorMode() const;
    // S3.5 verification probes (also used by the browser harness): which story line is showing, and
    // whether the act card is up.
    int f_StoryLineIndex() const;
    std::string f_ItemSprite(const std::string& l_strId) const;
    int f_SettingsFirstQualityRow() const;    // the player menu's Settings: where the Graphics quality rows start,
    int f_SettingsFirstGraphicsRow() const;   // and the Graphics rows under them (docs/engine/27)
    std::string f_ItemEffectSummary(const std::string& l_strId) const;   // empty: a weapon that adds nothing (f_WeaponDamageFrom says what it hits by)
    std::string f_WeaponDamageFrom(const std::string& l_strId) const;    // "STR Strength, AGI Agility (half each)"; empty: not a weapon
    std::vector<sItemCell> f_ItemCells() const;
    std::vector<std::string> f_GearCells() const;
    std::vector<sItemButton> f_ItemButtons(const sItemCell& l_oC) const;
    std::string f_MarkedWeapon() const;   // the weapon marked in the Equipment or Items tab ("": none, or no weapon)
    void f_RunItemAction(const sItemCell& l_oC, eItemAction l_eA);
    void f_PlayerMenuEvent(const std::string& l_strName, int l_iArg);
    // Save / Load (save_load_ui.cpp): mode 0 save, 1 load.
    void f_OpenSaveLoad(int l_iMode);
    void f_SaveLoadAsk(int l_iIndex);
    void f_SaveLoadAnswer(bool l_bYes);
    std::vector<sLogEntry> f_EventLog(bool l_bAll) const;
    // The same entries counted, without making them (no texts): an open one 1, a finished one 1000. The Events tab's news
    // dot compares it (Game::f_Update); making the whole log for it was a 20 ms frame on a phone (the owner, 2026-12-05).
    size_t f_EventLogSignature() const;
    // store system
    void f_LoadStore();
    // Milestone 8: the store's items are split into tabs of <=3 cards each. Returns the indices
    // into storeItems_ that belong to the current storeTab_ (0=potions,1=weapons,2=armor,3=talents).
    std::vector<int> f_StoreTabIndices() const;
    void f_BuyStoreItem(int l_iIdx);
    void f_GetStoreItem(const sStoreItemDef& l_oD);
    std::string f_BuildNeedLines(const sStoreItemDef& l_oD) const;
    bool f_AskDebugBuy(int l_iIdx);
    void f_AnswerDebugBuy(bool l_bYes);
    void f_FillDebugBuy(sUiStairs& l_oS) const;
    // A weapon built from a material (store_build.h): locked until its monster gives it; that monster's event gives it here.
    bool f_StoreLocked(const sStoreItemDef& l_oD) const;
    bool f_StoreWaitsForTown(const sStoreItemDef& l_oD) const;   // its house is still a ruin (docs/gameplay/53 §4)
    void f_UnlockStoreWeapon(const std::string& l_strWeapon);
    std::vector<sWorkTower> f_TowerQuests() const;   // the board's tabs of the towers (tower_quests.cpp)
    std::vector<std::string> f_SellRows() const;
    int f_SellPrice(const std::string& l_strId) const;
    void f_SellItem(int l_iRow);
    toms::sMainFrame f_MainFrame() const;
    void f_OnMainAction(const toms::sMainAction& l_oA);
    void f_MainEvent(const std::string& l_strName, int l_iArg);
    void f_FillMainUi(toms::sUiMain& l_oM) const;
    // (the player menu's state: m_oMenuState)
    std::vector<std::string> f_CardCells() const;
    void f_LoadEventDefs();
    // The ids an event is linked to: its `next`, the events whose `next` names it, and the events its
    // `requires` waits for (runFlagSet "event_<id>" / eventDone).
    std::vector<std::string> f_ConnectedEvents(const std::string& l_strEventId) const;
    std::string f_WhatFirst(const std::string& l_strEventId) const;   // for an event that waits for others: the one to do now, and its floor; "": none is known
    void f_EnsureStageListLoaded();
    // S5/S6: Forge and Village are each their OWN conditional row, gated on their own hub.* flag
    // (set by Game::applyChapterGrants) -- they only appear once the player has actually reached
    // them narratively, rather than showing an always-empty screen from floor 1 the way Skills
    // does (S4 chose the opposite trade-off there; these two have real gating data to read).
    // Nothing enforces which of the two unlocks first (today's content happens to grant Village at
    // F7 before Forge at F21), so mainMenuOrder() below re-derives the Main page's row LIST fresh
    // every call instead of two independent hardcoded row-count branches -- with two conditional
    // rows, "N booleans -> a hand-picked row count" stops being a small special case.
    bool f_ForgeMenuUnlocked() const;
    bool f_HubMenuUnlocked() const;
    std::vector<eMainMenuRow> f_MainMenuOrder() const;
    int f_MainMenuRowIndex(eMainMenuRow l_eR) const;
    void f_CloseInGameMenu();
    // Saves, tears down transient modal/run-in-progress state, and reopens the title (the
    // inverse of newGame()/applyLoadedRun() -- see their resets for what this mirrors).
    void f_ReturnToTitle();
    // Performs whatever the title phase asked for (see title_screen.h's TitleAction).
    void f_HandleTitleAction(toms::eTitleAction l_eA);
    std::string f_StageDisplayName(const std::string& l_strId) const;
    toms::sRunSaveData f_RunSaveFromState() const;
    // Applies a loaded slot to the live game state, then loads its stage.
    // l_bGoToFloor false: the run's state only, no floor loaded and no main screen (an auto-play state restored, game_states.cpp)
    void f_ApplyLoadedRun(const toms::sMetaSaveData& l_oM, const toms::sRunSaveData& l_oR, int l_iSlot, int l_iPlayTimeSec, bool l_bGoToFloor = true);

private:

    // the screens (game_ui_system/*_ui.h), each filling its part of the UI state from the same data
    std::unique_ptr<cTouchPlayUi> m_upTouchUi;
    std::unique_ptr<cBattleUi> m_upBattleUi;
    std::unique_ptr<cTitleUi> m_upTitleUi;
    std::unique_ptr<cScreensUi> m_upScreensUi;
    std::unique_ptr<cSystemPageUi> m_upSystemPage;
    std::unique_ptr<cPlayerMenuUi> m_upPlayerMenu;
    std::unique_ptr<cSaveWriter> m_upWriter;   // the run to its slot, in the background (docs/gameplay/55 §4)
};

}  // namespace toms
