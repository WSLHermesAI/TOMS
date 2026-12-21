// maze_filler.h -- puts the monsters and the treasure on a maze (docs/gameplay/38_DUNGEON_TOWER.md §4): packs (each one
// monster on the map, with the ones that fight beside it), elites (a stronger pack with a named leader and a sure drop),
// chests off the way, a locked treasure room with its key on the same floor, a spring, a monster running with a treasure.
// How many and where are data/dungeon.json's; which monsters may come is handed in. The same maze, rules, monsters and
// seed give the same floor.
//
// "Off the way": a tile's detour is how many steps longer the way up gets by going past it (0: on the shortest way).
//
// Made once with the data, like cMazeMaker; it keeps nothing of a maze and knows nothing of the game.
#pragma once

#include "json_fwd.h"
#include "maze_maker.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace toms {

struct sMazePackRules {
    sMazeSpan m_oCount{8, 14};       // "count": packs on a floor
    sMazeSpan m_oSize{1, 3};         // "size": monsters in a pack's fight (1..4)
    sMazeSpan m_oOnWay{3, 5};        // "onWay": so many of the packs near the shortest way up
    int m_iFromStart = 8;            // "fromStart": steps from the hero's start, at least
    int m_iApart = 5;                // "apart": tiles between two packs, at least
    std::string m_strBehavior;       // "behavior": how the monster on the map moves (data/monster_behaviors.json)
};

struct sMazeEliteRules {             // "elites"
    sMazeSpan m_oCount{0, 0};
    int m_iOffWay = 12;              // "offWay": its detour, at least
    float m_fHp = 2.5f, m_fAtk = 1.25f, m_fDef = 1.1f, m_fPay = 3.0f;   // the leader's: times a common one's ("pay": gold and EXP)
    std::vector<std::string> m_vDrops;   // "drops": one of these for sure
};

struct sMazeChestRules {             // "chests", "treasureRoom"
    sMazeSpan m_oCount{0, 0};
    int m_iOffWay = 10;
    int m_iLevel = 1;                // "level": its look and name (data/chests.json "levels")
    sMazeSpan m_oGold{20, 50};
    std::vector<std::string> m_vItems;   // "items": one of these in each
};

struct sMazeFillRules {
    sMazePackRules m_oPacks;
    sMazeEliteRules m_oElites;
    sMazeChestRules m_oChests;
    sMazeSpan m_oRoom{0, 0};         // "treasureRoom" "count": 0..1
    std::string m_strRoomKey;        // ... "key": the item that opens its door
    sMazeChestRules m_oRoomChests;   // ... "chests" (1..3) and what is in them
    sMazeSpan m_oSpring{0, 0};       // "spring" "count"
    std::string m_strSpring;         // ... "item"
    sMazeSpan m_oRunner{0, 0};       // "runner" "count": a monster running about with a treasure
    std::string m_strRunner, m_strRunnerBehavior;   // ... "monster", "behavior"
    sMazeSpan m_oEvent{0, 0};        // "events" "count": something to step on
    std::vector<std::string> m_vEvents;             // ... "ids": one of these (data/events)
    std::string m_strBoss;           // a boss floor's (dungeon_run.h): it stands in the maze's hall, before the way up
    std::vector<std::string> m_vGuards;             // ... fought one after another before it
    int m_iJoinSteps = 4, m_iJoinMax = 4;           // "join": packs so near join a fight, so many fights at most (§4b)
};

struct sMazePack {
    int m_iX = 0, m_iY = 0;
    std::vector<std::string> m_vMonsters;   // the first stands on the map, the others fight beside it
    std::string m_strBehavior;
    int m_iElite = -1;                      // an elite: the number of its name (dungeon.json "elites" "names")
    std::string m_strDrop;                  // ... and what it drops
    bool m_bBoss = false;                   // the floor's boss; the others in m_vMonsters are its guards
};
struct sMazeThing { int m_iX = 0, m_iY = 0; std::string m_strKind; };            // a spring, the key, the treasure room's door, an event: a legend's kind
struct sMazeChest { int m_iX = 0, m_iY = 0, m_iLevel = 1, m_iGold = 0; std::string m_strItem; };

struct sMazeFill {
    std::vector<sMazePack> m_vPacks;        // the elites and the runner too
    std::vector<sMazeThing> m_vThings;
    std::vector<sMazeChest> m_vChests;
    bool m_bRoom = false;                   // it has a treasure room
    int f_Elites() const;
};

class cMazeFiller {
public:
    cMazeFiller();
    ~cMazeFiller();
    void f_Load(const nlohmann::json& l_jDungeon);
    const sMazeFillRules& f_Rules() const { return m_oRules; }

    // Fewer than asked for when the maze has no more places; no packs without monsters. The treasure room is cut into the
    // maze's rock (a room of its own behind one door), so this comes before cMazeMaker::f_ToStage.
    sMazeFill f_Fill(sMaze& l_oMaze, const sMazeFillRules& l_oRules, const std::vector<std::string>& l_vMonsters, uint32_t l_uSeed) const;
    // All of it into the stage file's json: its tiles, "legend", "objects", "chests" and "join"
    void f_AddTo(nlohmann::json& l_jStage, const sMazeFill& l_oFill, const sMazeFillRules& l_oRules, uint32_t l_uSeed) const;

private:
    sMazeFillRules m_oRules;
    std::unique_ptr<nlohmann::json> m_upNames;   // the elites' names, each in every language
};

}  // namespace toms
