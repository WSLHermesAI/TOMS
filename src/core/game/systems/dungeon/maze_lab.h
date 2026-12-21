// maze_lab.h -- System > Debug: gameplay > "Random maze" (docs/gameplay/38_DUNGEON_TOWER.md, step D1): a maze shape's
// numbers on sliders, its seed, "make a new one", and the maze walked at once. An object of its own (docs/project/12 §8).
//
// Made once with the game and handed data/dungeon.json (f_Load). It makes the maze itself (cMazeMaker) and tells the game
// through its events: walk this maze (the stage, as a stage file's json), or go back to the floor the hero came from.
// It draws only its rows, in the window it is called from (ImGui; English only: ImGui's font has no CJK).
#pragma once

#include "maze_filler.h"
#include "maze_maker.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace toms {

class cMazeLab {
public:
    static constexpr const char* m_pszStageId = "MAZE";                      // the test floor's id

    bool f_Load(const nlohmann::json& l_jDungeon);
    // l_jStage: the maze as a stage file; its stairs have no floor to lead to yet (the game puts it in: "connect")
    void f_SetOnWalk(std::function<void(const nlohmann::json&)> l_fnOn) { m_fnWalk = std::move(l_fnOn); }
    void f_SetOnLeave(std::function<void()> l_fnOn) { m_fnLeave = std::move(l_fnOn); }

    // "Save as a stage": the maze walked now as a stage file of its own (docs/gameplay/38 §5b); it says where it was saved
    void f_SetOnSave(std::function<std::string(const nlohmann::json&)> l_fnOn) { m_fnSave = std::move(l_fnOn); }

    // The monsters that may stand on a maze: those of a floor of the tower (1..), or (0) of the floor he came from
    void f_SetOnMonsters(std::function<std::vector<std::string>(int)> l_fnOn) { m_fnMonsters = std::move(l_fnOn); }

    // Makes the maze of a shape (its numbers as in the file) and walks it; false: no such shape, or none kept the rules
    bool f_Walk(const std::string& l_strShape, uint32_t l_uSeed);
    const sMaze& f_Last() const { return m_oMaze; }

    void f_DrawControls(bool l_bOnMaze, int l_iFloors);                       // l_bOnMaze: the hero stands on a test maze now; the tower's floors

private:
    void f_Pick(int l_iShape);
    nlohmann::json f_StageNow(const std::string& l_strId, bool l_bTest) const;   // the last maze as a stage file
    bool f_MakeNow();
    void f_DrawShape();
    void f_DrawFill(int l_iFloors);

    cMazeMaker m_oMaker;
    cMazeFiller m_oFiller;
    sMazeFillRules m_oFillRules;                                             // the sliders' too
    int m_iMonsterFloor = 0;                                                 // whose monsters (f_SetOnMonsters)
    sMazeFill m_oFill;                                                       // what stands on the last maze
    int m_iShape = 0;
    sMazeShape m_oShape;                                                     // the sliders' (a copy of the file's shape, changed)
    uint32_t m_uSeed = 1;
    sMaze m_oMaze;
    std::function<void(const nlohmann::json&)> m_fnWalk;
    std::function<void()> m_fnLeave;
    std::function<std::string(const nlohmann::json&)> m_fnSave;
    std::string m_strSaved;                                                  // what it said
    std::function<std::vector<std::string>(int)> m_fnMonsters;
};

}  // namespace toms
