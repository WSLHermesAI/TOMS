// floor_rules.h -- the floor's rules as one object (docs/project/14 Â§9): a step onto a tile (a wall, a door, a key, a
// monster, the stairs, an event), the stairs' locks and guards, gates, the roamers' turns and the monsters' behaviours.
// Made once by the game and handed the floor, the player and the content; it tells the game what happened on the bus
// (game_events.h: a fight to start, an event to fire, a floor to change to) and the game answers.
#pragma once

#include "game_fwd.h"   // every type below by name only; the .cpp includes what it looks into

#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace toms {

class cChestBook;
struct sChestDef;

// The data cFloorRules works on, owned by the game (or its nodes): handed in once, when the game makes it.
struct sFloorRulesData {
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

class cFloorRules : private sFloorRulesData {
public:
    using sData = sFloorRulesData;
    explicit cFloorRules(const sData& l_oD);
    ~cFloorRules();

    // input (scripted for headless)
    void f_MovePlayer(int l_iDx, int l_iDy);
    void f_Interact();
    void f_DismissNotice();
    std::vector<sEnemyInst> f_PartyOf(const sEnemyInst& l_oLead);
    bool f_IsGauntletBoss(const std::string& l_strId) const;
    std::vector<sEnemyInst> f_GauntletGuards(const sEnemyInst& l_oBoss, const std::vector<std::string>& l_vStageList);
    // Builds the EnemyInst for a monster tile and starts the fight (or its dialogue gate); shared
    // by the bump-to-fight path in movePlayer() and the harness hook debugStartNearestBattle().
    // l_bAsk: a monster far too weak for him is offered as a quick kill first (docs/gameplay/58).
    void f_EngageMonster(const sEntity& l_oE, bool l_bAsk = true);
    // The monster on the map as it fights: enemies.json, where it stands, its company, and an elite's strength and name
    bool f_FoeOf(const sEntity& l_oE, sEnemyInst& l_oOut) const;
    // The packs near enough to join a fight (docs/gameplay/38 §4b; the stage file's "join"): their entity indices, nearest
    // first, by the hero's steps (so none behind a wall). Empty on a floor without it. f_PackMarked: shown on the map in
    // red, while there are two or more of them.
    std::vector<int> f_PacksNear() const;
    bool f_PackMarked(int l_iEntityIndex) const;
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
    // A gate of several tiles (door_gate.h) opens whole, for one key.
    void f_OpenDoor(int l_iX, int l_iY, char l_cC);
    void f_ApplyOpenedDoors();   // on loading a floor
    // A gate ("gate:<item id>" in a floor's legend): opens only for that item, which it takes; else says what
    // it needs. Opened gates stay open (entity status Opened).
    void f_BumpGate(sEntity& l_oGate);
    // ---- the locked chests (data/chests.json, chest_book.h; floor_rules_chests.cpp) ----
    // A chest is a "chest:<id>" thing on its floor's tile, hidden (used up) until its event reveals it (the run flag
    // cChestBook::f_RevealFlag), and gone once opened (entity status Opened). f_PlaceChests: on loading a floor.
    void f_LoadChests();
    void f_PlaceChests();
    // The reveal action ("revealChest"): the chest shows on its tile, its hint sound plays and a dialog says it is somewhere on its floor.
    void f_RevealChest(const std::string& l_strChestId);
    // Walked into: one of its keys in the bag opens it (the key is taken, its gold given) and it is returned, so its
    // items are given by the one above (cChestObject, through the story); else it says which keys and returns null.
    const sChestDef* f_BumpChest(sEntity& l_oChest);
    // The chest drawn in flat colours, in a rect (a floor's chest, a monster's carried box); its bands in pBand (gold if null).
    void f_DrawChest(float l_fX, float l_fY, float l_fW, float l_fH, const float* l_pBand = nullptr);
    const cChestBook& f_Chests() const { return *m_upChests; }
    // Q7: stairs locked by an event (m_oData.m_mapStairUnlocks). finishEvent is every finished event (the run flag, the
    // log, `next`, and the stairs it opens with their dialog).
    void f_LoadStairLocks();
    void f_FinishEvent(const std::string& l_strEvId, int l_iDepth = 0);
    // W38: a stair waits for all of its events. A boss guards this floor's up stair too (the owner, 2026-11-13): while a
    // monster with enemies.json "guardsStairs" stands here unbeaten, the stair up stays locked (f_StairGuard).
    bool f_StairLocked(const toms::sStairLink& l_oS) const;
    std::string f_StairGuard() const;
    // The floor's boss (a guard of the stairs, the floor's own named boss, a big monster): still standing, beaten, or the
    // floor has none.
    enum class eFloorBoss { None, Standing, Beaten };
    eFloorBoss f_FloorBoss() const;
    // Cleared: its boss beaten; with no boss, its stairs up reached (a floor with neither: every monster beaten). Only then the
    // whole floor is seen (docs/gameplay/45 §1).
    bool f_FloorCleared() const;
    void f_NoteStairReached(const std::string& l_strStageId, bool l_bReached = true);   // the hero came to its stairs up, locked or not; false: forgotten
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
    static bool f_EntityCovers(const sEntity& l_oE, int l_iX, int l_iY);

private:
    struct sGrid;   // the floor as the behaviours ask about it (floor_rules_behaviors.cpp)
    std::vector<int> m_vMarked;   // f_PacksNear() as of this frame
    std::unique_ptr<cChestBook> m_upChests;
};

}  // namespace toms
