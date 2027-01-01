#pragma once
// ui_state.h -- everything the game's UI shows, as plain data.
//
// Game::buildUiState() fills one UiState per frame from the game's own state (all text already
// translated), and the host binds it to the RmlUi documents in assets/media/ui/*.rml (data model
// "game", see src/game/src/game_ui.cpp). Buttons in those documents call Game::uiEvent(name, arg).
// So Game keeps every rule and every string, the .rml/.rcss files own every pixel, and this
// header is the contract between them. No RmlUi (or renderer) types here: the core code stays
// free of UI-library dependencies.
//
// Naming: members are snake_case because they are the names used inside the .rml files
// ({{hud.hp_text}}, data-if="battle.active", ...).
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include <string>
#include <vector>

namespace toms {

// One selectable row / button in a list (title pages, menus, dialogue choices, stage select).
struct sUiRow {
    std::string m_strLabel;
    std::string m_strSub;          // second, dimmer line ("" = none)
    bool m_bSelected = false;    // keyboard cursor / hover
    bool m_bEnabled = true;      // false = shown dimmed (locked skill, unaffordable recipe, ...)
    std::string m_strSection;      // a heading drawn above this row ("" = none): Settings' Language / Graphics
    bool m_bExtra = false;       // the row's second button shows (the Status tab: - takes a draft point back)
    std::string m_strNote;         // a small line under it (the Status tab: what a point of it gives)
    std::string m_strTag;          // a word at its side, coloured by m_iTone (the Status tab: how much it does for the weapon)
    int m_iTone = 0;
};

// A world-anchored name plate over a boss or roaming monster (design-space position).
struct sUiBanner {
    std::string m_strText;
    float m_fX = 0, m_fY = 0;       // centre of the plate's bottom edge
};

struct sUiTitle {
    bool m_bVisible = false;
    bool m_bScene = false;                // a 3D scene is drawn behind the title (the host's TitleScene): see-through body
    std::string m_strTitle, m_strSubtitle, m_strHint;
    std::string m_strVersion;             // "v12" in the corner ("": none; version_label.h)
    int m_iPage = 0;                      // 0 menu, 1 continue (save slots), 2 settings (languages)
    std::string m_strHeader, m_strSubheader;     // page heading ("" on the menu page)
    std::vector<sUiRow> m_vRows;           // the current page's rows
    bool m_bShowBack = false;
    std::string m_strBackLabel;
    bool m_bShowEmptyHint = false;      // continue page with no saves at all
    std::string m_strEmptyHint;
    // "Start a new game in this slot?" / "Switch to <language>?"
    bool m_bConfirmOpen = false;
    std::string m_strConfirmQuestion, m_strConfirmBody, m_strYesLabel, m_strNoLabel;
    bool m_bConfirmYes = true;           // which answer the keyboard cursor is on
    bool m_bConfirmTall = false;   // its answers one under the other
    std::string m_strThirdLabel;   // a third answer ("": none), and whether the cursor is on it
    bool m_bConfirmThird = false;
};

struct sUiHud {
    bool m_bVisible = false;              // the walking scene (map) is on screen
    std::string m_strTitleLine;            // "魔法塔 — <floor> (n/70)"
    float m_fHpPct = 0;                  // 0..100
    std::string m_strHpText, m_strStatsLine, m_strResLine, m_strFooter;
    // The walking scene's one button, ≡: it opens the player menu (docs/gameplay/03_PLAYER_MENU.md).
    std::string m_strMenuLabel;
    bool m_bMenuNews = false;            // a dot on it: something new inside (store, gear, events, skill points)
    bool m_bChapterCard = false;
    std::string m_strChapterTitle, m_strChapterSub;
    float m_fChapterAlpha = 0;           // 0..1, fades out
    std::vector<sUiBanner> m_vBanners;
};

struct sUiPowerBar {                    // a Battle v2 timing bar; zones and marker in percent
    std::string m_strPrompt, m_strButtonLabel;
    bool m_bCooling = false;
    float m_fRedL = 0, m_fBlueL = 0, m_fGreen = 0, m_fBlueR = 0, m_fRedR = 0;   // zone widths (sum 100)
    float m_fMarker = 0;                  // 0..100
};

struct sUiComboPoint {                  // one point of the combo track
    float m_fPos = 0;                     // 0..100
    bool m_bHit = false;
    bool m_bNear = false;                 // the marker is in its window: a tap now hits it (the hint)
};

struct sUiCombo {                       // Battle v3's point play (docs/gameplay/07 phase 1): the charge, the track, its points
    std::string m_strPrompt, m_strButtonLabel, m_strLevelText;
    bool m_bRunning = false, m_bCooling = false, m_bWaiting = false;
    float m_fChargePct = 0;              // 0..100
    float m_fMarker = 0;                  // 0..100
    std::vector<sUiComboPoint> m_vPoints;
};

struct sUiMiniGame {                    // a reward event (docs/gameplay/07 phase 6): its text, the point track, the result
    bool m_bVisible = false;
    std::string m_strTitle, m_strText, m_strPrompt, m_strButtonLabel, m_strResult, m_strCloseLabel;
    bool m_bRunning = false, m_bDone = false;
    float m_fMarker = 0;                  // 0..100
    std::vector<sUiComboPoint> m_vPoints;
};

struct sUiPopup {                       // a damage number rising over a fighter (docs/gameplay/07_GAMEPLAY_PLAN.md phase 0)
    std::string m_strText;
    float m_fX = 0, m_fY = 0;                // design px: its box's left / top
    float m_fOpacity = 1;
    std::string m_strStyle = toms::pop_style::g_pszHit;         // battle.rcss .popup.<style>: hit great perfect miss guard hurt, and the words
                                       // parry block early chain move-<tier> (docs/gameplay/15 §3.8)
};

struct sUiTouchItem {                   // one piece of a weapon's own play (touch_play.h): a target, the aim, an arrow, a circle
    std::string m_strCls;                   // battle.rcss .tp.<cls>
    float m_fX = 0, m_fY = 0, m_fW = 0, m_fH = 0;  // design px: its box (it turns about its middle)
    float m_fRot = 0;                     // degrees, clockwise
    float m_fRadius = 0;                  // px: round corners (a ring: half its size)
    float m_fOpacity = 1;
    std::string m_strText;
};

struct sUiFoe {                         // one monster of the battle (docs/gameplay/13 §4.6)
    float m_fHpPct = 0;
    std::string m_strHpText;               // "Slime HP 24" (one monster: one line)
    std::string m_strName, m_strHpLine;         // "Slime" / "HP 24" (two or three: two lines, the slots are narrow)
    std::string m_strTraits;               // its card: "slow, heavy blows", "fears magic"; "": neither
    bool m_bTarget = false;               // the player's attacks go to it (shown only with two or more)
    bool m_bDown = false;
    bool m_bAway = false;                 // the camera is close on another one: its name plate is hidden
    // its next move (docs/gameplay/13 §6.1): the words and the time left, and how far its wind-up is
    std::string m_strIntent;
    std::string m_strIntentKind;           // strike, heavy, jabs, spell, guard; stagger / broken while stunned
    float m_fIntentPct = 0;
    float m_fBreakPct = 0;               // its break gauge (§6.4)
    bool m_bMpOn = false;                 // it has a move that costs MP: its MP shows under its HP
    float m_fMpPct = 0;                  // its MP, 0..100 of its max
    bool m_bMpReady = false;              // enough for its dearest move (its special attack can come)
    bool m_bWarn = false;                 // the "!" over it: its hit comes, guard now (docs/gameplay/16 §4)
    // the top middle of where it stands on the screen (design pixels; on the 3D stage, projected): its name, HP and next
    // move sit there, on its head (battle.rml .fhead)
    float m_fHeadX = 0, m_fHeadY = 0;
    float m_fPickX = 0, m_fPickY = 0, m_fPickW = 0, m_fPickH = 0;   // where it stands: a tap there picks it
};

struct sUiGauntletStep {                // one fight of a boss's sequence (battle.rml #gauntlet, docs/gameplay/25)
    std::string m_strSprite, m_strName;    // the monster's picture (_atlas.rcss); "?" / "BOSS" until it is reached
    std::string m_strState;                // done, now, next (black: not reached yet)
    bool m_bBoss = false;                  // the last: the boss
};

struct sUiBattleCell {                  // one of the battle's cells (battle_cells.h)
    float m_fX = 0, m_fY = 0, m_fW = 0, m_fH = 0;   // in #cells
    float m_fSkew = 0;                  // the outer columns lean in, as a floor seen in perspective
    bool m_bHere = false, m_bDanger = false;
    float m_fFill = 0;                  // how near the hit is, percent
};

struct sUiBattle {
    bool m_bVisible = false;
    bool m_bActive = false;               // fighting (false: won, showing "tap to continue")
    std::string m_strTitle;
    float m_fPlayerHpPct = 0, m_fEnemyHpPct = 0;
    std::string m_strPlayerHpText, m_strEnemyHpText, m_strLog, m_strContinueHint;
    std::string m_strClockLabel;
    float m_fClockPct = 0;
    sUiPowerBar m_oAttack, m_oDefense;            // (attack: Battle v2's bar, no longer shown; combo replaced it)
    sUiCombo m_oCombo;
    std::string m_strShieldText;
    bool m_bShieldArmed = false;
    bool m_bCritArmed = false;
    std::string m_strCritHint;
    std::string m_strSuperLabel;
    std::vector<int> m_vSuperDots;       // 1 = charged
    // the magic (docs/gameplay/33): the hero's MP under his HP, shown once a spell is learned
    float m_fPlayerMpPct = 0;
    std::string m_strPlayerMpText;
    std::string m_strDefendText;         // the Defend command's guard: "Guard 9 s"; "": none
    float m_fDefendPct = 0;              // ...what is left of it
    bool m_bMagicShown = false;          // a spell learned: the MP bar shows
    // the command menu (docs/gameplay/41): the four commands, and the open list beside them (or "pick a monster")
    bool m_bCmdShown = false;
    std::vector<sUiRow> m_vCmdMain;
    bool m_bCmdList = false;
    bool m_bCmdTarget = false;           // a monster is being picked: an arrow over the marked one's head
    std::string m_strCmdTitle, m_strCmdHint, m_strCmdBack, m_strCmdConfirm;
    std::vector<sUiRow> m_vCmdRows;
    std::vector<sUiPopup> m_vPopups;
    std::string m_strTouchKind;            // the weapon's own play: bow, slice, circles ("" = the track; docs/gameplay/15 §3.3)
    bool m_bCellsOn = false;
    std::string m_strCellHint;
    std::string m_strTutorial, m_strTutorialMark;   // the new game's tutorial: its words, and what it points at
    bool m_bTutorialHidden = false;                  // its box has gone away (its step's hideMs passed); the step goes on
    float m_fCellHintY = -24.0f;           // the words above the grid, whatever its height
    float m_fTutorialScale = 1.0f, m_fCellsScale = 1.0f;   // their pop as they appear
    bool m_bFocus = false;                 // the first danger's moment: only the monster is shown
    // a boss's introduction (Game::f_StartBossIntro): the banner, its words, the name typed so far, the banner's slide (px)
    bool m_bBossIntro = false;
    bool m_bHeroIntro = false;     // ...the hero's own (a move's "intro" beat): the same banner from the other side, his colours
    std::string m_strBossIntroLabel, m_strBossIntroName;
    float m_fBossIntroX = 0.0f;
    std::vector<sUiBattleCell> m_vCells;
    std::vector<sUiTouchItem> m_vTouch;    // what it draws over the monster
    std::string m_strSkillPrompt, m_strSkillTime;   // a move's play: "Draw the pentagram!", its seconds left (16 §6)
    std::vector<sUiFoe> m_vFoes;           // 1..3; foes[0] is enemy_* above
    std::vector<sUiGauntletStep> m_vSteps; // a boss's sequence: every fight, top to bottom (empty: none)
    // ---- the revamp (docs/gameplay/15_BATTLE_REVAMP.md) ----
    std::string m_strBanner, m_strBannerKind;   // across the screen: break / line / ultimate
    float m_fBannerOpacity = 0, m_fBannerShift = 0;   // its slide in and out (px)
    std::string m_strChainText;            // "Chain ×3" (§3.4)
    bool m_bGuardTiming = true;          // one guard button (§3.2); false: the five-zone bar (an option)
    bool m_bGuardLit = false, m_bGuardCooling = false;
    std::string m_strGuardLabel, m_strGuardHint;
    std::string m_strAttackState;          // ready / running / recovering / short: the attack is the play, this only shows it
    std::string m_strAttackLabel, m_strAttackHint;
    float m_fAttackPct = 0;              // recovering: how far
    bool m_bShowClock = false;           // the stamina pace's bar (the global enemy clock is gone: §4)
    bool m_bResultShown = false, m_bGradeS = false;   // the result screen (§3.6)
    std::string m_strGrade, m_strResultTitle, m_strResultStats, m_strResultWeapon, m_strResultProgress, m_strResultNext, m_strResultGold, m_strResultCard,
                m_strResultLevelup, m_strResultDrops;   // drops: what the monsters dropped (docs/gameplay/30)
    float m_fResultPct = 0;
    bool m_bStaminaPace = false;         // the stamina pace (13 §6.3): the clock row shows the stamina
    bool m_bAttackShort = false, m_bGuardShort = false;   // not enough stamina for it
};

struct sUiDialogue {
    bool m_bVisible = false;
    std::string m_strSpeaker;               // the NPC's name (its NPC file); empty: no name line
    std::string m_strText;
    std::vector<sUiRow> m_vChoices;
    float m_fScale = 1.0f;                // Game::setUiScale (phones)
    float m_fSide = 40.0f;                // the box's left/right margin in design px, so that scaled it still fits the screen
};

// ---- the player menu (player.rml): Status / Equipment / Items / Events / System ----
struct sUiTab {                         // a tab, or a filter chip
    std::string m_strLabel;
    bool m_bActive = false;
    bool m_bNews = false;                 // a dot: something new on it
};

struct sUiCell {                        // one cell of a 3-per-row grid (Items, Equipment)
    std::string m_strIcon, m_strName, m_strBadge;     // icon: a sprite name; badge: "x2" / ""
    bool m_bSelected = false, m_bWorn = false, m_bLocked = false;   // locked: an important item (cannot be dropped)
};

struct sUiLine {                        // "label  value" (and, comparing gear, "-> extra")
    std::string m_strLabel, m_strValue, m_strExtra;
    int m_iTone = 0;                      // the comparison: 1 better, -1 worse, 0 the same / not compared
};

struct sUiButton {
    std::string m_strLabel;
    bool m_bEnabled = true;
};

struct sUiWeaponSkill { std::string m_strName, m_strState, m_strBody; bool m_bOpen = true; };   // a move or an ability of the weapon
struct sUiWeaponInfo {                  // a weapon's details, over the menu (weapon_info.h, docs/gameplay/30 §1c)
    bool m_bVisible = false;
    std::string m_strIcon, m_strName, m_strLevel, m_strDesc, m_strClose;
    std::vector<sUiLine> m_vStats;
    std::string m_strNextTitle, m_strNextNote;
    std::vector<sUiLine> m_vNeeds;        // tone 1 enough, -1 not yet
    std::string m_strSkillsTitle;
    std::vector<sUiWeaponSkill> m_vSkills;
    std::string m_strAttrsTitle;
    std::vector<sUiLine> m_vAttrs;        // which attributes help it: value how much, extra why; tone 3 most ... 1 little
    std::string m_strMagicTitle;
    std::vector<sUiLine> m_vMagic;        // the spells that hit every monster; tone 1 learned
    int m_iScroll = 0;                    // steps down asked by the keys
};

struct sUiPlayer {
    sUiWeaponInfo m_oInfo;
    bool m_bVisible = false;
    int m_iTab = 0;                       // 0 status, 1 equipment, 2 items, 3 events, 4 system
    std::vector<sUiTab> m_vTabs;
    std::string m_strHint, m_strCloseLabel;
    // Status
    std::string m_strLevel, m_strHpText, m_strExpText;
    float m_fHpPct = 0, m_fExpPct = 0;
    std::string m_strCombatTitle, m_strAttrTitle, m_strAttrDesc;
    std::string m_strAttrUse;              // ... for the weapon in his hand, and why
    int m_iAttrUseRank = 0;                // 3 matters most, 2 helps, 1 little
    std::string m_strAttrPer, m_strAttrNow;    // the selected attribute's effect: per point / in total now ("" = none)
    std::string m_strAttrPoints;           // "Points to spend: 2" ("" = none to spend)
    std::string m_strAttrPointsHint;
    bool m_bAttrCanAdd = false;         // the rows show a + button
    bool m_bAttrDraft = false;           // points placed, not confirmed: Confirm / Reset show
    std::string m_strAttrConfirm, m_strAttrReset;
    bool m_bAttrConfirmSel = false, m_bAttrResetSel = false;   // the keyboard cursor is on Confirm / Reset
    std::vector<sUiLine> m_vCombat;        // ATK, DEF, Gold, Keys, Floor, Chapter
    std::vector<sUiLine> m_vMore;          // Weapon, Armor, Skills, Memory shards, State of mind
    std::vector<sUiRow> m_vAttrs;          // label "STR  力量", sub = the value
    // Equipment and Items: filter chips, the grid, the selected entry
    std::vector<sUiTab> m_vFilters;
    std::string m_strWornTitle;
    std::vector<sUiLine> m_vWorn;          // Equipment: what each slot wears (click = that slot)
    std::vector<sUiCell> m_vCells;
    std::string m_strEmptyText;            // the grid is empty
    bool m_bDetail = false;               // an entry is selected
    std::string m_strSelectHint;           // ... and when none is
    std::string m_strDIcon, m_strDName, m_strDDesc, m_strDNote;
    std::vector<sUiLine> m_vDLines;       // Effect, Price, You have
    std::string m_strDLevelsTitle;       // a weapon: each level, what it needs (label: Lv, value) and gives (extra);
    std::vector<sUiLine> m_vDLevels;      //   tone 1 reached, 2 the level now, 0 not yet (docs/gameplay/30 §1b)
    bool m_bDCompare = false;            // gear: compared with what is worn now
    std::string m_strDNowLabel, m_strDWithLabel;
    std::vector<sUiLine> m_vDCompareLines;
    std::vector<sUiButton> m_vDButtons;   // Use / Equip / Unequip / Drop
    // "Drop <item>?"
    bool m_bConfirmOpen = false;
    std::string m_strConfirmQuestion, m_strYesLabel, m_strNoLabel;
    bool m_bConfirmYes = false;
    // Events (its own lists: every tab's data is there every frame, so a hidden tab never reads a
    // list that another tab emptied)
    std::vector<sUiTab> m_vEvFilters;     // Unfinished (n) / All (n)
    std::vector<sUiRow> m_vEvRows;        // label: the mark and the title; sub: "done"; enabled=false: finished (greyed)
    bool m_bEvDetail = false;
    std::string m_strEvEmpty, m_strEvHint;
    std::string m_strEvKind, m_strEvTitle, m_strEvDesc, m_strEvConnectedTitle;
    std::vector<std::string> m_vEvConnected;
    // System: its rows and pages are menu.* (UiMenu)
    std::string m_strSysHint;
};

// ---- Save / Load (saveload.rml), opened from the player menu's System tab ----
struct sUiSlot {
    std::string m_strTitle;                 // "Slot 1"
    std::string m_strLine1, m_strLine2;          // floor, level, HP, gold / saved at, play time ("" when empty)
    std::string m_strTag;                   // "This run" on the run's own slot
    std::string m_strAction;                // the Debug tab: "Clear" ("" = no button)
    bool m_bEmpty = true, m_bSelected = false, m_bEnabled = true;   // enabled=false: an empty slot on the Load tab
};

struct sUiSaveLoad {
    bool m_bVisible = false;
    std::string m_strTitle, m_strHint, m_strCloseLabel;
    std::vector<sUiTab> m_vModes;          // Save / Load
    std::vector<sUiSlot> m_vCards;         // one per save slot (not "slots": a Qt macro in the editor build)
    // "Save to slot 2?" / "Overwrite slot 2?" / "Load slot 2?"
    bool m_bConfirmOpen = false;
    std::string m_strConfirmQuestion, m_strConfirmBody, m_strYesLabel, m_strNoLabel;
    bool m_bConfirmYes = false;
};

struct sUiStoreTab { std::string m_strLabel; bool m_bActive = false; };
struct sUiStoreItem {
    std::string m_strIcon, m_strName, m_strDesc, m_strEffect, m_strStatus, m_strPrice;   // icon: a sprite name (_atlas.rcss)
    bool m_bSelected = false, m_bEquipped = false;
    bool m_bLocked = false;   // a weapon built from a material not got yet (store_build.h)
};

struct sUiStore {
    bool m_bVisible = false;
    std::string m_strTitle, m_strHint, m_strGoldLabel, m_strCloseLabel, m_strEffectLabel, m_strPriceLabel, m_strBuyLabel;
    int m_iGold = 0;
    std::vector<sUiStoreTab> m_vTabs;
    std::vector<sUiStoreItem> m_vItems;
    // "Store unlocked!" popup (shown once, when the store unlocks)
    bool m_bUnlockedDialog = false;
    std::string m_strUnlockedTitle, m_strUnlockedBody, m_strUnlockedOk;
};

struct sUiMenu {                        // the player menu's System tab (the old in-game menu)
    bool m_bVisible = false;
    int m_iPage = 0;                      // 0 main, 1 settings, 2 skills, 3 forge, 4 village
    std::vector<sUiRow> m_vMainRows;      // the left list: Store, Skills, ... Back to title (always)
    std::string m_strHeader, m_strSubheader;     // the open page (page != 0), shown on the right
    std::vector<sUiRow> m_vRows;           // its rows
    std::string m_strCloseLabel;           // main page: Close; sub-pages: Back
    bool m_bConfirmOpen = false;         // "Switch to <language>?" / "Change the graphics quality to ...?"
    std::string m_strConfirmQuestion, m_strConfirmBody, m_strYesLabel, m_strNoLabel;
    bool m_bConfirmYes = true;
};

struct sUiStairs {
    bool m_bVisible = false;
    std::string m_strQuestion, m_strBody, m_strYesLabel, m_strNoLabel;   // body: more about it ("": none)
};

// Q7: an OK popup ("Stairs unlocked" ...), dialogs.rml.
struct sUiNotice {
    bool m_bVisible = false;
    std::string m_strTitle, m_strBody, m_strOk, m_strYesLabel;   // (the yes of a question; empty: none)
};

struct sUiStageSelect {
    bool m_bVisible = false;
    std::string m_strTitle, m_strHint, m_strCloseLabel;
    std::vector<sUiRow> m_vRows;           // enabled=false: locked (sub = why / preview text)
};

// The main screen (the owner, 2026-11-28; docs/gameplay/27 §6): the tower of chapters, the hero, the money and stamina,
// the buttons; its lists (stories, chapters, the village); a climb's tally; the "no stamina" box.
struct sUiTowerRow {
    std::string m_strLabel, m_strSub;
    std::string m_strState;               // a band: "cleared", "next", "locked" (toms::tower_state); "" for a plain row
    std::string m_strValue;               // a tally row's number
    bool m_bEnabled = true;
};
struct sUiTownSign {                    // a name over a place of the 3D town (docs/gameplay/39_TOWN_3D.md), or the hero's mark
    std::string m_strLabel;
    float m_fX = 0.0f, m_fY = 0.0f;       // the canvas's
    int m_iPlot = -1;                     // the place (-1: the hero's mark)
    bool m_bYou = false;
};
struct sUiTownPerson {                  // somebody in the town's streets (docs/gameplay/40_TOWN_PEOPLE.md)
    std::string m_strName, m_strSay;      // name: near the hero or new ("": not shown); say: the words over their head
    float m_fX = 0.0f, m_fY = 0.0f;
    int m_iWho = -1;
    bool m_bNew = false;                  // rescued, not talked to yet: "!"
};
struct sUiMain {
    bool m_bVisible = false;              // the document: the screen, or only its tally / no-stamina box over the map
    bool m_bHome = false;                 // the main screen itself
    int m_iPanel = 0;                     // 0 none, 1 the stories, 2 a story's chapters, 3 the village, 4 the smith (docs/gameplay/30)
    bool m_bSmithOn = false;              // the smith's button: once the blacksmith is rescued
    std::string m_strSmithLabel;
    bool m_bConfirm = false;              // "challenge this chapter?" (yes / no)
    std::string m_strConfirmText, m_strYesLabel, m_strNoLabel;
    std::string m_strConfirmHigh, m_strConfirmHint;   // "start at F04, the highest" ("": no choice); how to get that choice
    bool m_bTallyGaveUp = false;          // the tally of a climb given up
    std::string m_strTitle, m_strSubtitle, m_strPanelTitle;
    std::string m_strHeroLevel, m_strHeroHp, m_strHeroAtk, m_strHeroDef, m_strAtkLabel, m_strDefLabel, m_strHpLabel;
    float m_fHeroHpPct = 100.0f;
    std::string m_strGoldText, m_strCrystalsText, m_strStaminaText, m_strStaminaNext;
    std::string m_strClimbLabel, m_strVillageLabel, m_strBagLabel, m_strShopLabel, m_strQuestsLabel, m_strRankLabel, m_strHeroesLabel, m_strBackLabel;
    std::vector<sUiTowerRow> m_vTower;     // the current story's chapters as bands, the last on top
    std::vector<sUiTowerRow> m_vRows;      // the open panel's list
    bool m_bTally = false, m_bTallyCleared = false;
    std::string m_strTallyTitle, m_strTallyRank, m_strTallyScore, m_strTallyNote;
    std::vector<sUiTowerRow> m_vTallyRows;
    std::string m_strContinueLabel, m_strHomeLabel;
    bool m_bNoStamina = false;
    std::string m_strNoStaminaText, m_strWaitLabel;
    bool m_bTownLocked = false;                 // its button is grey: "coming soon"
    bool m_bTownHas = false, m_bTown = false;   // the 3D town: this build has it; it is open (town_view.h)
    bool m_bTownNearer = false, m_bTownFarther = false;   // its + and - have somewhere to go
    std::string m_strTownLabel, m_strTownViewLabel, m_strTownLeaveLabel, m_strTownHint, m_strTownEnter, m_strTownAsk;   // enter: "" away from a door; ask: the request heard, "" none
    std::vector<sUiTownSign> m_vTownSigns;
    std::vector<sUiTownPerson> m_vTownPeople;
};

struct sUiEnding {
    bool m_bVisible = false;
    std::string m_strName, m_strText, m_strHint;
    bool m_bRebirth = false;              // two buttons instead of "tap to continue"
    std::string m_strRebirthLabel, m_strTitleLabel;
};

struct sUiOverlay {                     // always on top
    bool m_bToast = false;                // store purchase / "not enough gold" / "saved"
    std::string m_strToastText;
    bool m_bToastGood = false;            // green
    std::vector<std::string> m_vNotifications;   // level up, mission available, floor events, ...
    // The web's downloads (docs/engine/26 §4.2): "讀取資料中…請稍候", then "下載 12 個檔案（3.4 MB）", the file now,
    // MB done and a bar; a failed file: why, Retry / Back to the title.
    bool m_bLoad = false;
    std::string m_strLoadTitle, m_strLoadFile, m_strLoadBytes;
    std::string m_strLoadWidth = "0%";    // the bar's width: "53%" (a valid width even with no bar: RmlUi reads it anyway)
    bool m_bLoadFailed = false;
    std::string m_strLoadError, m_strRetryLabel, m_strBackLabel;
};

struct sUiControlRow {                  // Settings > Controls (controls_screen.h): an action with its keys, or an option
    std::string m_strSection;           // a heading above it ("" = none)
    std::string m_strLabel;
    std::string m_strKeys, m_strPad;    // an action: its keyboard keys, its gamepad buttons; an option: its value in m_strKeys
    bool m_bAction = false;             // two cells (else the whole row is one button)
    bool m_bSelected = false, m_bKeysSelected = false, m_bPadSelected = false;
};
struct sUiControls {
    bool m_bVisible = false;
    std::string m_strTitle, m_strColKeys, m_strColPad, m_strBack;
    std::string m_strNote;              // the hint, or what the last change did (m_bNews)
    bool m_bNews = false;
    std::vector<sUiControlRow> m_vRows;
    bool m_bCapture = false;            // "press the new key"
    std::string m_strCaptureTitle, m_strCaptureBody, m_strCaptureCancel;
};

struct sUiWorkRow {                    // the town's board (town_work.h): a job, a quest, or a tower's entry
    std::string m_strSection, m_strPic, m_strLook, m_strTitle, m_strDesc, m_strGoal, m_strReward, m_strState, m_strButton;   // look: work_state
    std::string m_strBar;                  // a villager's affinity ("40%"); "": no bar
    std::vector<sUiRow> m_vLevels;         // a job's levels: selected, enabled (open)
    bool m_bSelected = false;
};
struct sUiWork {
    bool m_bVisible = false;
    int m_iPage = 0;                    // eWorkPage
    std::string m_strTitle, m_strNoteLine, m_strCloseText, m_strBackText;
    std::string m_strDebugText;         // a developer's run: the button that opens everything; "": no button
    bool m_bDebugOn = false;
    std::vector<sUiRow> m_vDebugLevels; // a developer's run, a job or its result: every level to play at once (m_strDebugText: what they are)
    std::vector<sUiRow> m_vTabs;
    std::vector<sUiWorkRow> m_vRows;
    std::string m_strPlace, m_strHowText, m_strInfo, m_strCount, m_strShout;   // a job: info: "tap to begin" while it waits
    bool m_bShoutGood = false;
    float m_fShoutSize = 1.0f;          // it comes up big
    std::string m_strResultTitle, m_strResultScore, m_strResultLines, m_strAgainText, m_strNextText;   // next: "" = no higher level open
};

struct sUiSceneSign { std::string m_strText; float m_fX = 0.0f, m_fY = 0.0f; };   // over a head
struct sUiCinema {                      // a story cinematic (docs/gameplay/48; systems/cinema/cinema_system.h)
    bool m_bVisible = false;
    bool m_bBars = false;               // the black bars above and below
    float m_fBlack = 0.0f;              // the picture faded to black, 0..1
    std::string m_strTitleCard;
    std::string m_strSpeaker, m_strColor = "#ffffff", m_strText;
    bool m_bKeyMark = false;            // "press a key"
    std::vector<sUiRow> m_vChoices;
    std::vector<sUiSceneSign> m_vSigns;
    bool m_bPlay = false;               // a play in time: the mark goes over the bar, "good" is where to press
    std::string m_strPlayText;
    std::string m_strPlayMark = "0%", m_strPlayGoodAt = "0%", m_strPlayGoodW = "0%";
    std::string m_strSkipLabel, m_strSkipShare = "0%";   // held so far
};

struct sUiState {
    sUiTitle m_oTitle;
    sUiHud m_oHud;
    sUiBattle m_oBattle;
    sUiDialogue m_oDialogue;
    sUiPlayer m_oPlayer;
    sUiSaveLoad m_oSaveload;
    sUiStore m_oStore;
    sUiMenu m_oMenu;
    sUiStairs m_oStairs;
    sUiNotice m_oNotice;
    sUiStageSelect m_oStageSelect;
    sUiMain m_oMain;
    sUiEnding m_oEnding;
    sUiMiniGame m_oMinigame;
    sUiControls m_oControls;
    sUiCinema m_oCinema;
    sUiWork m_oWork;
    sUiOverlay m_oOverlay;
};

}  // namespace toms
