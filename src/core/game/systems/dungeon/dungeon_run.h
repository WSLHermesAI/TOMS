// dungeon_run.h -- a climb of the dungeon tower (docs/gameplay/38_DUNGEON_TOWER.md §5, step D4): its floors D01, D02, ...
// each a maze made when the hero first enters it and kept, so it is the same when he comes back, also after a save and a
// load; the boss's hall on the floors that have one; the deepest floor reached (the record). data/dungeon.json "tower".
//
// Made once with the data. Which monsters may stand on a floor is asked of the game (f_SetOnMonsters); the climb itself
// (its gold, its tally) is the tower's, as any chapter's (tower_state.h sClimb). It knows nothing of the game.
#pragma once

#include "json_fwd.h"
#include "maze_filler.h"
#include "maze_maker.h"

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace toms {

struct sClimb;

struct sDungeonFloor {                                   // "tower" "floors": one of them
    std::string m_strShape;                              // "shape"
    std::string m_strLook;                               // "look": its theme (stage3d.json "looks"); "": its shape's
    std::map<std::string, std::string> m_mapName;        // "name", a language each: said in "floorName" for {shape}
    int m_iMonsters = 1;                                 // "monsters": whose monsters: a floor of the story tower
    float m_fHpX = 1.0f, m_fAtkX = 1.0f, m_fGoldX = 1.0f;   // "hpX", "atkX", "goldX"
    std::string m_strBoss;                               // "boss": it guards the way up, in its hall
    std::map<std::string, int> m_mapBossNumbers;         // "bossNumbers": its hp, atk, def, exp, gold here; one left out: enemies.json's
    std::vector<std::string> m_vGuards;                  // "guards": fought before it, one after another
};

class cDungeonRun {
public:
    cDungeonRun();
    ~cDungeonRun();
    bool f_Load(const nlohmann::json& l_jDungeon);
    void f_SetOnMonsters(std::function<std::vector<std::string>(int)> l_fnOn) { m_fnMonsters = std::move(l_fnOn); }

    int f_Floors() const { return (int)m_vFloors.size(); }
    int f_Stamina() const { return m_iStamina; }         // a fight's cost here
    static int f_FloorOf(const std::string& l_strId);    // "D03": 3; 0: no floor of this tower
    static std::string f_Id(int l_iFloor);               // 3: "D03"
    std::vector<std::string> f_Ids(int l_iFrom) const;   // a climb's floors, from this one up
    const sDungeonFloor* f_Floor(const std::string& l_strId) const;

    void f_Begin(int l_iFrom, uint32_t l_uSeed);         // a new climb: its mazes are all new
    bool f_Has(const std::string& l_strId) const;        // a floor of the climb begun
    const nlohmann::json* f_Stage(const std::string& l_strId);   // it as a stage file, made now if he has not been there; null: none
    void f_Reached(const std::string& l_strId);          // he stands on it: the record
    int f_Best() const { return m_iBest; }

    // For the run's save: the record, and (l_jClimb an object: a climb is on) the climb, its floors as they were made and his tile
    nlohmann::json f_Save(const nlohmann::json& l_jClimb, int l_iX, int l_iY) const;
    void f_Restore(const nlohmann::json& l_jSaved);      // null: a new run
    const nlohmann::json& f_SavedClimb() const;          // null: none was on
    int f_SavedX() const { return m_iX; }
    int f_SavedY() const { return m_iY; }

private:
    cMazeMaker m_oMaker;
    cMazeFiller m_oFiller;
    std::vector<sDungeonFloor> m_vFloors;
    int m_iStamina = 1, m_iHall = 6;                     // "stamina"; "hall": the boss's hall, its radius in tiles
    std::unique_ptr<nlohmann::json> m_upFloorName;       // "floorName": {n}, {shape}
    std::function<std::vector<std::string>(int)> m_fnMonsters;

    int m_iFrom = 0;                                     // the climb's first floor; 0: none begun
    uint32_t m_uSeed = 0;
    std::unique_ptr<nlohmann::json> m_upStages;          // the floors made so far, by id
    int m_iBest = 0;
    std::unique_ptr<nlohmann::json> m_upSavedClimb;
    int m_iX = -1, m_iY = -1;
};

// A climb under way, for the save. l_llNow: the time now (seconds): the hours the game was closed are not the climb's.
nlohmann::json f_ClimbToJson(const sClimb& l_oC, long long l_llNow);
sClimb f_ClimbFromJson(const nlohmann::json& l_jC, long long l_llNow);   // not an object: none on

}  // namespace toms
