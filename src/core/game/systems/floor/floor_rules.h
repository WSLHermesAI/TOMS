// floor_rules.h -- the floor's rules as one object (docs/project/14 Â§9): a step onto a tile (a wall, a door, a key, a
// monster, the stairs, an event), the stairs' locks and guards, gates, the roamers' turns and the monsters' behaviours.
// Made once by the game and handed the floor, the player and the content; it tells the game what happened on the bus
// (game_events.h: a fight to start, an event to fire, a floor to change to) and the game answers.
#pragma once

#include "game_types.h"   // the game's types (everything game.h knew before cGame)
#include "game_art.h"
#include "overlays.h"

namespace toms {

// The floor's signals on the game's bus (game_events.h): what a step asks of the other systems; the game answers each.
struct sFightAsked { sEnemyInst m_oEnemy; std::vector<sEnemyInst> m_vParty; };      // a monster touched: fight it (and its party)
struct sGauntletAsked { sEnemyInst m_oBoss; std::vector<sEnemyInst> m_vGuards; };  // a boss with guards: its sequence (docs/gameplay/25)
struct sGauntletEndAsked {};                                                       // any boss sequence under way is over
struct sLinkedEventsAsked { const sEntity* m_pEntity = nullptr; };                 // the events linked to a thing (a door, a gate)
struct sEventWakeAsked { std::string m_strEvent; int m_iDepth = 0; };              // an event's next one starts
struct sDialogueAsked { std::string m_strNpc; };                                   // a dialogue file opens
struct sStairsAsked { std::string m_strTo; bool m_bUp = false; };                  // the stairs: confirm the floor change
struct sFightPayAsked { bool* m_pPaid = nullptr; };                                // a climb's fight costs stamina: false = not enough
struct sHeroStepped {};                                                           // the hero walked a tile (walking gives MP back; docs/gameplay/33)

class cFloorRules {
public:
    // The data it works on, owned by the game (or its nodes): handed in once, when the game makes it.
    struct sData {
        sStage& m_oSt;
        toms::sGameContent& m_oData;
        toms::cGameArt& m_oArt;
        std::vector<std::pair<int, toms::cRunAway>>& m_vRunAways;
        toms::cOverlays& m_oOverlays;
        sPlayer& m_oPl;
        cIRenderer*& m_pRen;
        toms::sBattleTuning& m_oTuning;
        std::map<std::string, std::string>& m_mapEntityStatus;
        sAudio& m_oAudio;
        cMapFloor& m_oFloor;
        toms::sMetaSaveData& m_oMeta;
        std::map<std::string, toms::sMissionTracker>& m_mapMissionTrackers;
        toms::cRunStoryState& m_oRun;
        toms::cOwnedGear& m_oGear;
        toms::cLocale& m_oLocale;
        std::vector<std::pair<std::string, int>>& m_vNotifications;
        toms::sTravelState& m_oTravel;
        toms::cFloorTable& m_oFloors;
        toms::cEventBus& m_oBus;
        toms::cItemBook& m_oItems;
        std::vector<std::pair<int, toms::cRoamer>>& m_vRoamers;
        sEnemyInst& m_oPendingEncounterEnemy;
        bool& m_bHasPendingEncounter;
        toms::sDialogueState& m_oDlg;
        toms::sTowerState& m_oTower;
    };
    explicit cFloorRules(const sData& l_oD)
        : m_oSt(l_oD.m_oSt), m_oData(l_oD.m_oData), m_oArt(l_oD.m_oArt), m_vRunAways(l_oD.m_vRunAways), m_oOverlays(l_oD.m_oOverlays), m_oPl(l_oD.m_oPl), m_pRen(l_oD.m_pRen), m_oTuning(l_oD.m_oTuning), m_mapEntityStatus(l_oD.m_mapEntityStatus), m_oAudio(l_oD.m_oAudio), m_oFloor(l_oD.m_oFloor), m_oMeta(l_oD.m_oMeta), m_mapMissionTrackers(l_oD.m_mapMissionTrackers), m_oRun(l_oD.m_oRun), m_oGear(l_oD.m_oGear), m_oLocale(l_oD.m_oLocale), m_vNotifications(l_oD.m_vNotifications), m_oTravel(l_oD.m_oTravel), m_oFloors(l_oD.m_oFloors), m_oBus(l_oD.m_oBus), m_oItems(l_oD.m_oItems), m_vRoamers(l_oD.m_vRoamers), m_oPendingEncounterEnemy(l_oD.m_oPendingEncounterEnemy), m_bHasPendingEncounter(l_oD.m_bHasPendingEncounter), m_oDlg(l_oD.m_oDlg), m_oTower(l_oD.m_oTower) {}

    // input (scripted for headless)
    void f_MovePlayer(int l_iDx, int l_iDy);
    void f_Interact();
    void f_DismissNotice();
    std::vector<sEnemyInst> f_PartyOf(const sEnemyInst& l_oLead);
    bool f_IsGauntletBoss(const std::string& l_strId) const;
    std::vector<sEnemyInst> f_GauntletGuards(const sEnemyInst& l_oBoss, const std::vector<std::string>& l_vStageList);
    // Builds the EnemyInst for a monster tile and starts the fight (or its dialogue gate); shared
    // by the bump-to-fight path in movePlayer() and the harness hook debugStartNearestBattle().
    void f_EngageMonster(const sEntity& l_oE);
    // Advance every roamer one turn (the game is turn-based: one step per player step). Called by
    // movePlayer() -- a bump into a monster consumes the turn too, so a roamer can corner you.
    void f_AdvanceRoamers();
    // entity index -> brain, rebuilt by loadStage(). Kept as indices (not Entity*) because a stage
    // reload replaces the whole entity vector (stairs, Stage Select) and stale pointers would
    // silently drive the wrong monster.
    // ---- monster behaviours on the floor (docs/gameplay/31, game_behaviors.cpp) ------------------------------------
    // data/monster_behaviors.json by name; one brain per monster on this floor that has a behaviour (entity index ->
    // brain, rebuilt by loadStage). They move on the clock, stopped while anything modal is open.
    void f_LoadBehaviors();
    void f_StartBehaviors();
    void f_UpdateBehaviors(int l_iDtMs);
    std::string f_BehaviorOf(const sEntity& l_oE) const;
    const toms::cRunAway* f_RunAwayOf(int l_iEntityIndex) const;
    // Where a moving monster is drawn this frame, in tiles from its tile (eased between tiles, with its hop).
    glm::vec2 f_BehaviorDrawOffset(int l_iEntityIndex) const;
    float f_BehaviorHop(int l_iEntityIndex) const;
    // Its carried thing over its head (a treasure box), in the object's rect (map_objects.cpp MonsterObject::f_Render).
    void f_DrawCarried(int l_iEntityIndex, float l_fX, float l_fY, float l_fW, float l_fH);
    // A door the player walks into with its key: the key is used, the door opens (its clip plays), the tile becomes
    // floor and stays open on later visits (EntityStatus::Opened). The player stays where they were.
    void f_OpenDoor(int l_iX, int l_iY, char l_cC);
    // A gate ("gate:<item id>" in a floor's legend): opens only for that item, which it takes; else says what
    // it needs. Opened gates stay open (entity status Opened).
    void f_BumpGate(sEntity& l_oGate);
    // Q7: stairs locked by an event (m_oData.m_mapStairUnlocks). finishEvent is every finished event (the run flag, the
    // log, `next`, and the stairs it opens with their dialog).
    void f_LoadStairLocks();
    void f_FinishEvent(const std::string& l_strEvId, int l_iDepth = 0);
    // W38: a stair waits for all of its events. A boss guards this floor's up stair too (the owner, 2026-11-13): while a
    // monster with enemies.json "guardsStairs" stands here unbeaten, the stair up stays locked (f_StairGuard).
    bool f_StairLocked(const toms::sStairLink& l_oS) const {
        for (const std::string& l_strE : l_oS.m_vUnlockEvents) if (!m_oRun.f_EventFinished(l_strE)) return true;
        const bool l_bHere = !m_oSt.m_vStairs.empty() && &l_oS >= &m_oSt.m_vStairs.front() && &l_oS <= &m_oSt.m_vStairs.back();
        return l_bHere && l_oS.m_bUp && !f_StairGuard().empty();
    }
    std::string f_StairGuard() const;
    std::string f_EnemyDisplayName(const std::string& l_strId) const;
    // The floor's stairs that are open but not taken yet since they opened (their "go to the stairs" event is
    // started, not finished): the map points at them with an arrow (W38).
    bool f_StairJustOpened(const std::string& l_strFloor, const toms::sStairLink& l_oS) const;
    const toms::sStairLink* f_FindStair(const std::string& l_strFloor, const std::string& l_strTo) const;
    bool f_StepOntoStairs(int l_iX, int l_iY);
    void f_BumpLockedStairs(const toms::sStairLink& l_oS);
    // The save key of the object at (x, y) on the open floor: by its stable uid when the stage file gives one, else
    // by its position (entity_status.h).
    std::string f_StatusKeyAt(int l_iX, int l_iY) const;
    bool f_EnemyFromData(const std::string& l_strId, const nlohmann::json& l_jOverrides, sEnemyInst& l_oOut) const;

    // ---- tile rules, without a floor rules object
    static bool f_IsDoorCell(char l_cC) { return l_cC == 'y' || l_cC == 'b' || l_cC == 'r'; }   // name-ok: the door tile letters
    // True when the entity's footprint covers tile (x,y): its anchor is its top-left tile, so a 2x2 boss "is" on all four
    // of its tiles for blocking, bump-to-fight and pickup (one predicate for movement, interaction and the roamers' grid).
    static bool f_EntityCovers(const sEntity& l_oE, int l_iX, int l_iY) { return toms::f_FootprintCovers(l_oE.m_iX, l_oE.m_iY, l_oE.m_oFp, l_iX, l_iY); }

private:
    sStage& m_oSt;
    toms::sGameContent& m_oData;
    toms::cGameArt& m_oArt;
    std::vector<std::pair<int, toms::cRunAway>>& m_vRunAways;
    toms::cOverlays& m_oOverlays;
    sPlayer& m_oPl;
    cIRenderer*& m_pRen;
    toms::sBattleTuning& m_oTuning;
    std::map<std::string, std::string>& m_mapEntityStatus;
    sAudio& m_oAudio;
    cMapFloor& m_oFloor;
    toms::sMetaSaveData& m_oMeta;
    std::map<std::string, toms::sMissionTracker>& m_mapMissionTrackers;
    toms::cRunStoryState& m_oRun;
    toms::cOwnedGear& m_oGear;
    toms::cLocale& m_oLocale;
    std::vector<std::pair<std::string, int>>& m_vNotifications;
    toms::sTravelState& m_oTravel;
    toms::cFloorTable& m_oFloors;
    toms::cEventBus& m_oBus;
    toms::cItemBook& m_oItems;
    std::vector<std::pair<int, toms::cRoamer>>& m_vRoamers;
    sEnemyInst& m_oPendingEncounterEnemy;
    bool& m_bHasPendingEncounter;
    toms::sDialogueState& m_oDlg;
    toms::sTowerState& m_oTower;
};

}  // namespace toms
