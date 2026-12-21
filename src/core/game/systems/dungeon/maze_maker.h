// maze_maker.h -- makes a maze from numbers (docs/gameplay/38_DUNGEON_TOWER.md §3): a shape's parameters
// (data/dungeon.json "shapes") and a seed give a floor of rooms joined by crooked passages (halls, catacombs), or a cave.
// The same shape and seed give the same maze on every platform: its own random numbers, whole-number arithmetic only.
//
// Every maze it hands out follows the rules (data/dungeon.json "rules"): each open tile can be walked to from the start,
// the way up is far enough from the start, and the open ground is neither too little nor too much. One that breaks a rule
// is thrown away and the next is tried (sMaze::m_iTries says how many).
//
// Made once with the data; it keeps nothing of a maze and knows nothing of the game: f_Make gives the tiles, f_ToStage
// the same as a stage file's json (stage.h f_ParseStage), so a maze is loaded, and later saved, as any other floor.
#pragma once

#include "json_fwd.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace toms {

enum class eMazeType { Rooms, Cave };
enum class eRoomShape { Cut, Round, Diamond, Cross };   // cut: a rectangle, its corners cut off

struct sMazeSpan { int m_iLow = 0, m_iHigh = 0; };       // a random number from low to high, both included
sMazeSpan f_MazeSpan(const nlohmann::json& l_jFrom, const char* l_pszKey, sMazeSpan l_oElse);   // "key": [low, high], or one number

// One named kind of maze (docs/gameplay/38 §3b)
struct sMazeShape {
    std::string m_strId;
    eMazeType m_eType = eMazeType::Rooms;
    int m_iWidth = 64, m_iHeight = 64;                   // "size": tiles
    sMazeSpan m_oRooms{12, 16};                          // "rooms": how many
    sMazeSpan m_oRoomSize{8, 15};                        // "roomSize": tiles across
    std::vector<eRoomShape> m_vRoomShapes{eRoomShape::Cut, eRoomShape::Round, eRoomShape::Cross};
    float m_fPassageWidth = 3.0f;                        // "passageWidth": tiles
    float m_fWander = 0.5f;                              // "wander": how crooked a passage is (0 straight)
    int m_iLoops = 5;                                    // "loops": passages more than needed, so there is another way round
    float m_fRock = 0.47f;                               // "rock": a cave's part of rock before it is smoothed (0..1)
    int m_iSmooth = 6;                                   // "smooth": a cave's smoothing passes
    int m_iHall = 0;                                     // a round hall round the way up, its radius in tiles (a boss's; 0: none)
    std::string m_strLook;                               // "look": the floor's theme (data/stage3d.json "looks")
};

struct sMazeRules {
    int m_iMinSteps = 40;                                // "minSteps": from the start to the way up (8 directions)
    float m_fOpenMin = 0.25f, m_fOpenMax = 0.5f;         // "openMin", "openMax": the open tiles' part of the map
    int m_iTries = 60;                                   // "tries"
};

struct sMaze {
    int m_iWidth = 0, m_iHeight = 0;
    std::vector<std::string> m_vRows;                    // '#' wall, '.' open, 'D' the way back, 'U' the way up, '@' the start
    std::vector<std::pair<int, int>> m_vRooms;           // the rooms' middles (a cave: open places spread over it)
    int m_iStartX = -1, m_iStartY = -1, m_iUpX = -1, m_iUpY = -1;
    int m_iSteps = 0;                                    // the shortest way from the start to the way up
    int m_iOpen = 0;                                     // open tiles
    int m_iHall = 0;                                     // the boss's hall round the way up (its radius)
    uint32_t m_uSeed = 0;                                // the seed asked for
    int m_iTries = 0;                                    // mazes made until this one kept the rules
    bool m_bOk = false;                                  // false: no maze of this shape kept them (m_strWhy)
    std::string m_strWhy;
    bool f_Open(int l_iX, int l_iY) const {
        return l_iX >= 0 && l_iY >= 0 && l_iX < m_iWidth && l_iY < m_iHeight && m_vRows[(size_t)l_iY][(size_t)l_iX] != '#';
    }
};

// Where a maze's stairs lead
struct sMazeStage {
    std::string m_strId, m_strUp, m_strDown;             // the stage's id; the floors its stairs lead to
    bool m_bTest = false;                                // the debug page's: the run is not saved on it
};

class cMazeMaker {
public:
    // data/dungeon.json; false: no shapes in it
    bool f_Load(const nlohmann::json& l_jDungeon);
    const std::vector<sMazeShape>& f_Shapes() const { return m_vShapes; }
    const sMazeShape* f_Find(const std::string& l_strId) const;
    const sMazeRules& f_Rules() const { return m_oRules; }

    sMaze f_Make(const sMazeShape& l_oShape, uint32_t l_uSeed) const;
    // The same as a stage file: its tiles, look, view ("cameraYaw", "wallStyle") and stairs
    nlohmann::json f_ToStage(const sMaze& l_oMaze, const sMazeShape& l_oShape, const sMazeStage& l_oStage) const;

    // The steps from a tile to every other in 8 directions (a slanted step needs both tiles beside it open); -1: no way
    static std::vector<int> f_Steps(const sMaze& l_oMaze, int l_iX, int l_iY);

private:
    std::vector<sMazeShape> m_vShapes;
    std::vector<std::string> m_vNames;                   // each shape's "name", as text (json: a language each)
    sMazeRules m_oRules;
    std::string m_strView = "{}";                        // "view", as text
};

}  // namespace toms
