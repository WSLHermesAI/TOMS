// story_system.h -- the story and the run's events as one object (docs/project/14 §9): events and their chains,
// dialogues and NPCs, quests and missions, endings and rebirth, items used and received, the mini games, the tower's
// climbs and stamina. Made once by the game and handed the run, the player, the content and the systems below it
// (progress, floor, battle); what it asks of the screens and the game goes on the bus.
#pragma once

#include "game_types.h"   // the game's types (everything game.h knew before cGame)
#include "game_art.h"
#include "hero_progress.h"
#include "overlays.h"
#include "floor_rules.h"
#include "battle_system.h"

namespace toms {

// The story's signals on the game's bus (game_events.h): what it asks of the screens and the game; the game answers each.
struct sStoreAsked {};                         // open the store
struct sInGameMenuCloseAsked {};               // close the pause menu
struct sMainScreenAsked { bool m_bOpen = true; };   // the main screen opens / closes (docs/gameplay/27 §6)

class cStorySystem {
public:
    // The data it works on, owned by the game (or its nodes): handed in once, when the game makes it.
    struct sData {
        toms::cPlayerStats& m_oStats;
        sPlayer& m_oPl;
        toms::cHeroProgress& m_oProgress;
        toms::cItemBook& m_oItems;
        toms::cGameArt& m_oArt;
        sAudio& m_oAudio;
        toms::cEventBus& m_oBus;
        toms::cLocale& m_oLocale;
        toms::sDialogueState& m_oDlg;
        toms::sMetaSaveData& m_oMeta;
        std::map<std::string, toms::sMissionTracker>& m_mapMissionTrackers;
        toms::cRunStoryState& m_oRun;
        toms::cOwnedGear& m_oGear;
        std::string& m_strCurStage;
        toms::sBattleTuning& m_oTuning;
        toms::sGameContent& m_oData;
        toms::cOverlays& m_oOverlays;
        toms::cFloorRules& m_oFloorRules;
        std::vector<std::pair<std::string, int>>& m_vNotifications;
        toms::sMiniGameTable& m_oMiniGames;
        sMiniGameState& m_oMiniGame;
        std::set<int>& m_setTutorialSeen;
        sArena& m_oArena;
        toms::cBattleSystem& m_oBattleSys;
        sCombatState& m_oCs;
        toms::sMenuState& m_oMenuState;
        toms::cMainScreenNode& m_oMain;
        bool& m_bHasPendingEncounter;
        sEnemyInst& m_oPendingEncounterEnemy;
        sStage& m_oSt;
        toms::sWalkState& m_oWalk;
        std::map<std::string, std::string>& m_mapEntityStatus;
        std::string& m_strActiveEndingId;
        toms::cWeaponLevels& m_oWeaponLevels;
        toms::cStageNode::tSeen& m_mapFogSeen;
        toms::cStageNode::tSeen& m_mapWalked;
        toms::cStageNode::tWidths& m_mapWalkedWidth;
        toms::cStageNode::tWidths& m_mapFogSeenWidth;
        toms::sTowerState& m_oTower;
        bool& m_bSkipStartStory;
        toms::sSaveState& m_oSave;
    };
    explicit cStorySystem(const sData& l_oD)
        : m_oStats(l_oD.m_oStats), m_oPl(l_oD.m_oPl), m_oProgress(l_oD.m_oProgress), m_oItems(l_oD.m_oItems), m_oArt(l_oD.m_oArt), m_oAudio(l_oD.m_oAudio), m_oBus(l_oD.m_oBus), m_oLocale(l_oD.m_oLocale), m_oDlg(l_oD.m_oDlg), m_oMeta(l_oD.m_oMeta), m_mapMissionTrackers(l_oD.m_mapMissionTrackers), m_oRun(l_oD.m_oRun), m_oGear(l_oD.m_oGear), m_strCurStage(l_oD.m_strCurStage), m_oTuning(l_oD.m_oTuning), m_oData(l_oD.m_oData), m_oOverlays(l_oD.m_oOverlays), m_oFloorRules(l_oD.m_oFloorRules), m_vNotifications(l_oD.m_vNotifications), m_oMiniGames(l_oD.m_oMiniGames), m_oMiniGame(l_oD.m_oMiniGame), m_setTutorialSeen(l_oD.m_setTutorialSeen), m_oArena(l_oD.m_oArena), m_oBattleSys(l_oD.m_oBattleSys), m_oCs(l_oD.m_oCs), m_oMenuState(l_oD.m_oMenuState), m_oMain(l_oD.m_oMain), m_bHasPendingEncounter(l_oD.m_bHasPendingEncounter), m_oPendingEncounterEnemy(l_oD.m_oPendingEncounterEnemy), m_oSt(l_oD.m_oSt), m_oWalk(l_oD.m_oWalk), m_mapEntityStatus(l_oD.m_mapEntityStatus), m_strActiveEndingId(l_oD.m_strActiveEndingId), m_oWeaponLevels(l_oD.m_oWeaponLevels), m_mapFogSeen(l_oD.m_mapFogSeen), m_mapWalked(l_oD.m_mapWalked), m_mapWalkedWidth(l_oD.m_mapWalkedWidth), m_mapFogSeenWidth(l_oD.m_mapFogSeenWidth), m_oTower(l_oD.m_oTower), m_bSkipStartStory(l_oD.m_bSkipStartStory), m_oSave(l_oD.m_oSave) {}

                       // talk to NPC / trigger dialogue on current cell
    void f_ChooseDialogue(int l_iIdx);
    void f_StartDialogue(const std::string& l_strNpc);
    // Talk to an NPC (docs/gameplay/event_editor/08_NPC_DIALOGUE.md): a chat line, one topic, or the topic menu.
    void f_TalkTo(const std::string& l_strNpcId);
    void f_EnterNode(const std::string& l_strNode);
    // Test hook (toms_game --give=...): an item reaches the player as if picked up (receiveItem); "gold:<n>" adds gold, "exp:<n>" EXP (with its level-ups), "points:<n>" attribute points to place.
    void f_DebugGive(const std::string& l_strId);
 // index into sprite grid
    void f_ApplyItem(const std::string& l_strId);
    bool f_TryUnlockSkill(const std::string& l_strSkillId);
    // The skill-tree menu's row order: grouped by lineage in story order (yinqi/yuqi/yuqi's
    // ch_01/02/03 sequence), root before its own deeper tiers within a lineage. A pure function of
    // skillDefs_ (which never changes after loadAssets), so the in-game menu's draw code and its
    // input handlers can both call it and never disagree about which id is at which row.
    std::vector<std::string> f_SkillMenuOrder() const;
   // VIT
   // the worn weapon's bar, its hit zone widened by DEX
                      // battle.json's wait after a tap, shortened by AGI
    void f_SpendAttrPoint(int l_iIndex);
    void f_UnspendAttrPoint(int l_iIndex);
    void f_ConfirmAttrPoints();
    void f_ResetAttrDraft();
    bool f_TryCraft(const std::string& l_strRecipeId);
    // The forge menu's row order: plain id order (no lineage grouping concept for recipes) -- a
    // pure function of forgeDefs_, same reasoning as skillMenuOrder() above.
    std::vector<std::string> f_ForgeMenuOrder() const;
    bool f_ActivateHubLocation(const std::string& l_strLocationId);
    // The hub menu's row order: plain id order (no lineage grouping concept, same reasoning as
    // forgeMenuOrder() above) -- a pure function of hubDefs_.
    std::vector<std::string> f_HubMenuOrder() const;
    // M8: whether the CURRENTLY showing ending offers 輪迴 at all (STORY_BIBLE.md §8.1: every
    // ending except e_10 does) AND the cycle cap hasn't already been reached -- the one place both
    // checks live, so the ending screen's draw code and its input handlers can't disagree about
    // whether a second button even exists. False (never true) while no ending is showing.
    bool f_RebirthOffered() const;
    // The ending screen's two exits. dismissEndingScreen() always returns to the title (the
    // "start over" choice, or the only choice when rebirthOffered() is false). rebirth() re-checks
    // rebirthOffered() itself (never trusts the caller, same rule as tryUnlockSkill/tryCraft) and
    // is a no-op otherwise; on success it carries STORY_BIBLE.md §8's table forward (skills at half
    // power, memory shards, forge/actives knowledge already meta-scoped so untouched, +1 cycle)
    // and resets everything else, landing back on F01.
    void f_DismissEndingScreen();
    bool f_Rebirth();
    // A new item reaches the player (picked up, a reward, a gift): keys and autoUse items (coins) apply
    // at once, weapons / armor / talents join the owned gear, everything else goes into the backpack.
    void f_ReceiveItem(const std::string& l_strId);
    // Applies an item's stats (hp, atk, def, gold, exp, keys, attributes, warp) to the player.
    void f_ApplyStats(const std::string& l_strId, const nlohmann::json& l_jStats);
    void f_ResetAttrs();
    std::vector<toms::sUiTowerRow> f_VillageRows() const;
    std::vector<toms::sUiTowerRow> f_SmithRows() const;
    void f_ClimbGiveUp();
    // ---- the smith (docs/gameplay/30): a weapon's EXP makes it ready, the smith raises it for gold and materials ----
    bool f_SmithOpen() const;
    std::vector<std::string> f_SmithWeapons() const;
    void f_UpgradeWeapon(const std::string& l_strKey);
    std::string f_WeaponDisplayName(const std::string& l_strKey) const;
    void f_LoadTowerRules();
    std::string f_StaminaPath() const;
    void f_SaveStamina();
    void f_StepStamina(int l_iDtMs);
    bool f_PayFight();
    std::vector<std::string> f_ChapterFloors(const std::string& l_strOf) const;
    bool f_ChapterCleared(const std::string& l_strId) const;
    bool f_ChapterOpen(const toms::sTowerChapter& l_oC) const;
    std::string f_ChapterName(const toms::sTowerChapter& l_oC) const;
    void f_StartClimb(const std::string& l_strChapter);
    void f_FillTally(bool l_bCleared);
    void f_ClimbDied();
    void f_ClimbCleared();
    void f_TallyContinue();
    void f_TallyHome();
    bool f_ClimbStairs(const std::string& l_strTarget, bool l_bIsUp);
    void f_ClimbFightOver(bool l_bWon);
    std::vector<std::string> f_VillagePlaces() const;
    // An object's linked events, when the player interacts with it: a talk event wakes (a topic), the others run when
    // their `requires` holds (with their title as a notice), else they are started.
    void f_FireLinkedEvents(const sEntity& l_oE);
    // the dialogue (m_oDlg); NPCs and their events (docs/gameplay/event_editor/08_NPC_DIALOGUE.md, talk_system.h)
    void f_LoadNpcs();
    bool f_Holds(const nlohmann::json& l_jCondition) const;
    const toms::talk::sNpcDef& f_NpcDef(const std::string& l_strNpcId);
    nlohmann::json f_ReadDialogue(const std::string& l_strId) const;
    bool f_OpenDialogue(const nlohmann::json& l_jData, eDlgMode l_eMode);
    void f_PlayChatLine(const std::string& l_strNpcId, int l_iLine);
    void f_OpenTopic(const std::string& l_strEventId, bool l_bFinished);
    void f_OpenTopicMenu(const std::string& l_strNpcId, const std::vector<toms::talk::sMenuEntry>& l_vMenu);
    void f_EndDialogue();
    void f_FinishTalkEvent(const std::string& l_strEventId);
    // Wakes an event (an event's `next`, a choice's `fire`, the fireEvent action): it is started; a "chain" event
    // whose `requires` holds runs at once (its actions, then finished, which wakes its own `next`).
    void f_WakeEvent(const std::string& l_strEventId, int l_iDepth = 0);
    // Every story action in the game goes through here (story_actions.h): events, chat lines, dialogue choices.
    void f_RunStoryActions(const nlohmann::json& l_jActions);
    // One run of an event (docs/gameplay/event_editor/08_NPC_DIALOGUE.md section 11.1): its record's actions, counted; the first
    // time it is also finished (flag, log, `next`, stairs). A finished one-off does nothing (false); a repeatable one
    // ("once": false) runs again until "maxTimes".
    bool f_CompleteEvent(const std::string& l_strEventId, int l_iDepth = 0);
    bool f_CanRepeat(const std::string& l_strEventId) const;
    // An event variable changed: the "varChanged" events on it whose `requires` holds run (with their title as a notice).
    void f_VarChanged(const std::string& l_strVar);
    void f_NoticeEventTitle(const std::string& l_strEventId);
    std::string f_TrialHowTo(const std::string& l_strWeapon) const;
    std::string f_TrialWeaponsAbout() const;
    void f_TriggerEnding(const std::string& l_strEndingId);
    void f_StartMission(const std::string& l_strId);
    void f_StartFloorMissions(const std::string& l_strFloor);   // quests with "startOnFloor" this floor (not taken yet)
    bool f_QuestTarget(const std::string& l_strEnemyId) const;  // a taken "defeat" quest not done yet names this monster
    // Every quest's progress for one happening ("defeat" a monster id, "collect" an item id, "flag" a flag set: a rescue's
    // "home.<npc>", a choice's flag); a quest that is done says so (docs/gameplay/23 §7).
    void f_MissionProgress(const std::string& l_strType, const std::string& l_strTarget);
    std::string f_MissionTitle(const std::string& l_strId) const;
    // A villager freed in the tower goes home (docs/gameplay/23 §5): the run flag "home.<npc>" (the village's places with
    // that unlockFlag open, hub.json), a notice, and the quests waiting for it.
    void f_RescueNpc(const std::string& l_strNpc, const std::string& l_strTextKey = toms::VILLAGE_TEXT::g_pszRescued);
    // Milestone 8: grants a Completed mission's reward and flips it to Claimed. Idempotent --
    // a no-op unless the tracker's state is exactly Completed, so re-triggering this (e.g. the
    // dialogue choice that calls it stays visible after claiming) can never double-grant.
    void f_ClaimMission(const std::string& l_strId);
    void f_RunDialogueAction(const nlohmann::json& l_jAction);
    // S4: applies a chapter's top-level `grants` (skills/skillPoints; hub/unlocks as flags for a
    // later phase to read) exactly once -- called from loadStage() the first time a floor in that
    // chapter is reached. Idempotent via a reserved run flag ("_chapter_granted.<id>"), the same
    // "reuse the existing mechanism instead of a parallel one" choice this project keeps making
    // (see entity-status reuse, M3's log). A no-op for a chapter id with no file yet (ch_04+),
    // so this is safe to call unconditionally as soon as any floor names its chapter.
    void f_ApplyChapterGrants(const std::string& l_strChapterId);
    // Milestone 5: daily-mission reset check (architecture-doc §8.3), run once per session start
    // (see loadAssets). Inert today since missionDefs_ is empty until Milestone 8, but pushes a
    // real notification the moment a tracked daily mission actually rolls to Available.
    void f_RollDailyMissions();
    void f_PushNotification(const std::string& l_strMsg);
    // The start story (docs/gameplay/07 phase 3): the weapon master lets the player try the weapons (dialogue/weapon_master.json),
    // a trial fight each, until one is chosen; the run then begins on stage 1. Opened by the title's New Game.
    void f_StartWeaponTrial();
    void f_OpenMiniGame(const std::string& l_strId);
    void f_MiniGameTap();
    void f_CloseMiniGame();
    void f_FinishMiniGame();
    void f_TryWeapon(const std::string& l_strWeaponId);
    void f_ChooseWeapon();
    void f_EndWeaponTrialFight();

private:
    toms::cPlayerStats& m_oStats;
    sPlayer& m_oPl;
    toms::cHeroProgress& m_oProgress;
    toms::cItemBook& m_oItems;
    toms::cGameArt& m_oArt;
    sAudio& m_oAudio;
    toms::cEventBus& m_oBus;
    toms::cLocale& m_oLocale;
    toms::sDialogueState& m_oDlg;
    toms::sMetaSaveData& m_oMeta;
    std::map<std::string, toms::sMissionTracker>& m_mapMissionTrackers;
    toms::cRunStoryState& m_oRun;
    toms::cOwnedGear& m_oGear;
    std::string& m_strCurStage;
    toms::sBattleTuning& m_oTuning;
    toms::sGameContent& m_oData;
    toms::cOverlays& m_oOverlays;
    toms::cFloorRules& m_oFloorRules;
    std::vector<std::pair<std::string, int>>& m_vNotifications;
    toms::sMiniGameTable& m_oMiniGames;
    sMiniGameState& m_oMiniGame;
    std::set<int>& m_setTutorialSeen;
    sArena& m_oArena;
    toms::cBattleSystem& m_oBattleSys;
    sCombatState& m_oCs;
    static constexpr const char* m_pszStartingWeapon = "bow";
    toms::sMenuState& m_oMenuState;
    toms::cMainScreenNode& m_oMain;
    bool& m_bHasPendingEncounter;
    sEnemyInst& m_oPendingEncounterEnemy;
    sStage& m_oSt;
    toms::sWalkState& m_oWalk;
    std::map<std::string, std::string>& m_mapEntityStatus;
    std::string& m_strActiveEndingId;
    static constexpr int m_iStartingAtk = 12, m_iStartingDef = 4, m_iStartingHp = 120;   // a new run's hero
    toms::cWeaponLevels& m_oWeaponLevels;
    toms::cStageNode::tSeen& m_mapFogSeen;
    toms::cStageNode::tSeen& m_mapWalked;
    toms::cStageNode::tWidths& m_mapWalkedWidth;
    toms::cStageNode::tWidths& m_mapFogSeenWidth;
    toms::sTowerState& m_oTower;
    bool& m_bSkipStartStory;
    toms::sSaveState& m_oSave;
};

}  // namespace toms
