// game_ui_system.h -- the game's screens as one object (docs/project/14 §9; ui/ui_state.h): what every RmlUi screen
// shows each frame (f_BuildUiState) and what its buttons do (f_UiEvent); the player menu and its tabs, the store, Stage
// Select, the title's pages, the main screen's rows. The top of the systems: handed the state and every system below it;
// what only the game can do (load a floor, a new run, back to the title) it asks on the bus.
#pragma once

#include "game_types.h"   // the game's types (everything game.h knew before cGame)
#include "file_gate.h"
#include "game_art.h"
#include "hero_progress.h"
#include "overlays.h"
#include "floor_rules.h"
#include "battle_system.h"
#include "walk_view3d.h"
#include "story_system.h"

namespace toms {

// The screens' signals on the game's bus (game_events.h): what only the game can do; it answers each.
struct sArtStyleAsked {};                          // the chosen art style's sprites, if not the ones in use (title only)
struct sStairsAnswered { bool m_bYes = false; };   // the stairs' confirm: go, or stay

class cGameUi {
public:
    // The data it works on, owned by the game (or its nodes): handed in once, when the game makes it.
    struct sData {
        toms::sShopState& m_oShop;
        toms::cItemBook& m_oItems;
        sPlayer& m_oPl;
        toms::cStorySystem& m_oStory;
        toms::cOwnedGear& m_oGear;
        toms::cWeaponLevels& m_oWeaponLevels;
        toms::cHeroProgress& m_oProgress;
        toms::sMenuState& m_oMenuState;
        std::map<std::string, std::string>& m_mapEntityStatus;
        toms::cStageNode::tSeen& m_mapFogSeen;
        toms::cStageNode::tSeen& m_mapWalked;
        toms::cStageNode::tWidths& m_mapWalkedWidth;
        toms::cStageNode::tWidths& m_mapFogSeenWidth;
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
    };
    explicit cGameUi(const sData& l_oD)
        : m_oShop(l_oD.m_oShop), m_oItems(l_oD.m_oItems), m_oPl(l_oD.m_oPl), m_oStory(l_oD.m_oStory), m_oGear(l_oD.m_oGear), m_oWeaponLevels(l_oD.m_oWeaponLevels), m_oProgress(l_oD.m_oProgress), m_oMenuState(l_oD.m_oMenuState), m_mapEntityStatus(l_oD.m_mapEntityStatus), m_mapFogSeen(l_oD.m_mapFogSeen), m_mapWalked(l_oD.m_mapWalked), m_mapWalkedWidth(l_oD.m_mapWalkedWidth), m_mapFogSeenWidth(l_oD.m_mapFogSeenWidth), m_oWalk(l_oD.m_oWalk), m_oRun(l_oD.m_oRun), m_mapMissionTrackers(l_oD.m_mapMissionTrackers), m_oMeta(l_oD.m_oMeta), m_vNotifications(l_oD.m_vNotifications), m_oCs(l_oD.m_oCs), m_oDlg(l_oD.m_oDlg), m_oTravel(l_oD.m_oTravel), m_oSave(l_oD.m_oSave), m_oTitle(l_oD.m_oTitle), m_oFloors(l_oD.m_oFloors), m_oTower(l_oD.m_oTower), m_oData(l_oD.m_oData), m_oAudio(l_oD.m_oAudio), m_oStats(l_oD.m_oStats), m_oOverlays(l_oD.m_oOverlays), m_oMover(l_oD.m_oMover), m_oFileGate(l_oD.m_oFileGate), m_strCurStage(l_oD.m_strCurStage), m_oBus(l_oD.m_oBus), m_oLocale(l_oD.m_oLocale), m_oSt(l_oD.m_oSt), m_oFloorRules(l_oD.m_oFloorRules), m_oArt(l_oD.m_oArt), m_oBattleSys(l_oD.m_oBattleSys), m_oTuning(l_oD.m_oTuning), m_iTotalStages(l_oD.m_iTotalStages), m_oGameplayDebug(l_oD.m_oGameplayDebug), m_oSettings(l_oD.m_oSettings), m_oWalkView(l_oD.m_oWalkView), m_oSprites(l_oD.m_oSprites), m_bSkipStartStory(l_oD.m_bSkipStartStory), m_oMain(l_oD.m_oMain), m_bShowVersion(l_oD.m_bShowVersion), m_strVersionLabel(l_oD.m_strVersionLabel), m_strActiveEndingId(l_oD.m_strActiveEndingId), m_iHideMask(l_oD.m_iHideMask), m_pRen(l_oD.m_pRen), m_oBView(l_oD.m_oBView), m_oCellRules(l_oD.m_oCellRules), m_oArena(l_oD.m_oArena), m_oMiniGame(l_oD.m_oMiniGame), m_oMiniGames(l_oD.m_oMiniGames), m_fUiScale(l_oD.m_fUiScale) {}

    // ---- UI (RmlUi, see ui/ui_state.h) ----
    // buildUiState(): what every screen shows this frame. uiEvent(): a button in one of the
    // assets/media/ui/*.rml documents was pressed ("inv_use", "menu_row" with the row, ...).
    void f_BuildUiState(toms::sUiState& l_oOut) const;
    void f_UiEvent(const std::string& l_strName, int l_iArg);
    eMenuTab f_PlayerMenuTab() const { return m_oMenuState.m_eMenuTab; }
    void f_OpenPlayerMenu(int l_iTab = -1);
    void f_ClosePlayerMenu();
    void f_PlayerMenuTab(int l_iDelta);
    void f_PlayerMenuMove(int l_iDx, int l_iDy);
    void f_PlayerMenuActivate();
    void f_PlayerMenuBack();
    // I: the Items tab (closes the menu when it is already on Items). The web harness calls it too.
    void f_ToggleInventory();
    void f_StoreKey(int l_iKey);
    void f_OpenStore();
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
    void f_SaveCurrentRun();
    // Applies settings_.language to the string table and persists settings.json.
    void f_ApplyLanguage();
    // Remembers art style `idx` (into artStyles()) in settings.json. On the title screen it is
    // applied at once (refreshArtStyle); chosen during a run, it applies on the way back to the title.
    void f_ApplyArtStyle(int l_iIdx);
    // The UI's sprite sheet: RCSS made from spriteAtlas_, which GameUi serves to RmlUi as
    // "_atlas.rcss" -- so the UI draws from the same packed texture as the map. Empty without a
    // prebuilt atlas. The revision changes whenever another atlas is loaded (art style switch).
    std::string f_UiSpritesheet() const;
    // Sprites the UI or the data (items, store) can ask for that the atlas lacks; empty = fine.
    std::vector<std::string> f_MissingUiSprites() const;
    int f_ChosenArtStyle() const { return toms::f_ArtStyleIndex(m_oSprites.m_vArtStyles, m_oSettings.m_strArtStyle); }
          // the worn weapon's play; a scenario's "play" (scenarios: the track)
                    // a monster's clock is full (held for the hero's attack) or its run of hits goes on
   // its move's time (toms::CombatSystem::f_MoveMs)
                    // where a touch play's targets go: over the hero's head (never over a monster)
   // a new touch play over the target (waits for its first touch)
   // battle.json "plays", the weapon's, STR / DEX
             // a normal attack's full hit on the monster (the moves' unit)
             // -1 the hero, else monster `who`: its view in a world group at its feet
               // the hero's mark and its move between the cells, in metres
   // a special attack coming: the low close-up on its monster
    // ...its power-up: the clip, the particles, the rumble, the clock waits
                 // ...its hit goes off: the burst, the shout, the shake
               // powering up or charging (its rig holds "charge" between clips)
                             // ...its hit hurt the hero: hurt_big, and no attack until it ends
                         // the fires' particles and the floor's ambient motes, on the stage
          // a fighter's feet on the stage (-1: the hero)
            // its height (metres)
                     // the floor's number, for battle.json's from..to rows
                            // HP gone: the fall, then finishCombatLose (17 §19)
                       // the clip for this end: big win, win, par win or lose
                             // an attack clip for one answer, by the combo so far (17 I1, §19)
          // the weapon's tier for the combo so far
                                  // "3 Combo!" from the second hit
    // one swipe or tap of a free mode (17 §5); true: the fight is won
    // a play's answer that hits at once (the sword's cut, the staff's spell)
                           // the "warn" guard stops the player's attack (16 §4.2)
                  // between the fighters (a step's burst with no place of its own)
    std::string f_TutorialText(const toms::sTutorialStep& l_oStep) const;
    std::string f_PlayHint() const;
                              // Settings > View size: the next of stage3d.json "viewScales"
                       // Settings > Graphics (docs/engine/27): the option's next choice, saved
        // its row: "3D resolution: Auto (720)"
                       // the battle's time this frame (hit stop, slow motion) and its effects
      // a moment's hit stop, shake and sound (data/battle.json "feel")
   // a word over a fighter, now
    void f_TouchPlayUi(toms::sUiBattle& l_oB) const;
    // S3.5 step (a)/(b): the run's progression source. `floorMode()` is false only when the floor
    // data is missing; `totalStages`/the HUD counter/the hub all read the table when it is present.
    bool f_FloorMode() const { return !m_oFloors.f_Empty(); }
    // S3.5 verification probes (also used by the browser harness): which story line is showing, and
    // whether the act card is up.
    int f_StoryLineIndex() const { return toms::f_StoryLineIndex(m_oTravel.m_iStoryTurns, (int)m_oTravel.m_vStoryAmbientKeys.size()); }
                     // base + perLevel for each level above 1
    std::string f_ItemSprite(const std::string& l_strId) const;
    std::string f_ArtStyleName(int l_iIdx) const;
    void f_AppendArtStyleRows(std::vector<toms::sUiRow>& l_vRows, int l_iSelected) const;
    int f_SettingsStyleRowCount() const { return m_oSprites.m_vArtStyles.size() > 1 ? (int)m_oSprites.m_vArtStyles.size() : 0; }
    std::string f_ItemEffectSummary(const std::string& l_strId) const;
    void f_BuildMenuUi(toms::sUiMenu& l_oOut) const;
    void f_BuildPlayerUi(toms::sUiState& l_oU) const;
    std::vector<sItemCell> f_ItemCells() const;
    std::vector<std::string> f_GearCells() const;
    std::vector<sItemButton> f_ItemButtons(const sItemCell& l_oC) const;
    void f_RunItemAction(const sItemCell& l_oC, eItemAction l_eA);
    void f_PlayerMenuEvent(const std::string& l_strName, int l_iArg);
    // Save / Load (game_player_menu.cpp): mode 0 save, 1 load.
    void f_OpenSaveLoad(int l_iMode);
    void f_SaveLoadAsk(int l_iIndex);
    void f_SaveLoadAnswer(bool l_bYes);
    void f_BuildSaveLoadUi(toms::sUiSaveLoad& l_oOut) const;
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
    std::vector<std::string> f_SellRows() const;
    int f_SellPrice(const std::string& l_strId) const;
    void f_SellItem(int l_iRow);
    toms::sMainFrame f_MainFrame() const;
    void f_OnMainAction(const toms::sMainAction& l_oA);
   // true: the climb took the stairs (cleared, or not out of the chapter)
    void f_MainEvent(const std::string& l_strName, int l_iArg);
    void f_FillMainUi(toms::sUiMain& l_oM) const;
   // past the next level's need thrown away (unless keepExtraExp)
    // (the player menu's state: m_oMenuState)
    std::vector<std::string> f_CardCells() const;
    void f_LoadEventDefs();
                  // the unbeaten stair guard's monster id on this floor; "" none
   // enemies.json "name", in the language
       // the stair at (x, y), if open: ask to take it
    // The ids an event is linked to: its `next`, the events whose `next` names it, and the events its
    // `requires` waits for (runFlagSet "event_<id>" / eventDone).
    std::vector<std::string> f_ConnectedEvents(const std::string& l_strEventId) const;
    void f_EnsureStageListLoaded();
   // the title's Settings: m_oFileGate.f_DownloadRows() and the one in use
    // S5/S6: Forge and Village are each their OWN conditional row, gated on their own hub.* flag
    // (set by Game::applyChapterGrants) -- they only appear once the player has actually reached
    // them narratively, rather than showing an always-empty screen from floor 1 the way Skills
    // does (S4 chose the opposite trade-off there; these two have real gating data to read).
    // Nothing enforces which of the two unlocks first (today's content happens to grant Village at
    // F7 before Forge at F21), so mainMenuOrder() below re-derives the Main page's row LIST fresh
    // every call instead of two independent hardcoded row-count branches -- with two conditional
    // rows, "N booleans -> a hand-picked row count" stops being a small special case.
    bool f_ForgeMenuUnlocked() const { return m_oRun.f_Flag("hub.forge"); }
    bool f_HubMenuUnlocked() const { return m_oRun.f_Flag("hub.village"); }
   // GiveUp: during a climb
    std::vector<eMainMenuRow> f_MainMenuOrder() const;
    int f_MainMenuRowIndex(eMainMenuRow l_eR) const;
    void f_CloseInGameMenu();
   // its row on the System tab (0 if absent)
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
    // the magic in the battle screen (docs/gameplay/33; game_ui_system_magic.cpp): the MP bar, the Magic button and the
    // spellbook's rows; a row picked (an element, then a spell)
    void f_FillMagicUi(toms::sUiBattle& l_oB) const;
    void f_MagicPick(int l_iRow);
    toms::sShopState& m_oShop;
    toms::cItemBook& m_oItems;
    sPlayer& m_oPl;
    toms::cStorySystem& m_oStory;
    toms::cOwnedGear& m_oGear;
    toms::cWeaponLevels& m_oWeaponLevels;
    toms::cHeroProgress& m_oProgress;
    toms::sMenuState& m_oMenuState;
    std::map<std::string, std::string>& m_mapEntityStatus;
    toms::cStageNode::tSeen& m_mapFogSeen;
    toms::cStageNode::tSeen& m_mapWalked;
    toms::cStageNode::tWidths& m_mapWalkedWidth;
    toms::cStageNode::tWidths& m_mapFogSeenWidth;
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
    static constexpr int m_iStartingAtk = 12, m_iStartingDef = 4, m_iStartingHp = 120;
    static constexpr const char* m_pszStartingWeapon = "bow";
    static constexpr int m_iMenuTabs = 6;
    static constexpr int m_iStoreSellTab = 4;
};

}  // namespace toms
