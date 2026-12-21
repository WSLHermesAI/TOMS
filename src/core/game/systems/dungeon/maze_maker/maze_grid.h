// maze_grid.h -- the ground a maze is cut out of, and the random numbers it is cut with (maze_maker.cpp, maze_grid.cpp):
// rooms, crooked passages, caves. Whole numbers only: lengths and places in 1/256 tile, angles 256 to a turn, so the
// sums are the same on every machine.
#pragma once

#include "maze_maker.h"

#include <cstdint>
#include <vector>

namespace toms {

struct sMazeRandom {   // PCG32 (O'Neill), one stream
    uint64_t m_u64State;
    explicit sMazeRandom(uint32_t l_uSeed) : m_u64State(l_uSeed * 6364136223846793005ull + 1442695040888963407ull) { f_Next(); f_Next(); }
    uint32_t f_Next();
    int f_Range(int l_iLow, int l_iHigh) { return l_iHigh <= l_iLow ? l_iLow : l_iLow + (int)(f_Next() % (uint32_t)(l_iHigh - l_iLow + 1)); }
};

struct sMazeRoom { int m_iX, m_iY, m_iHw, m_iHh; };   // its middle and half its size (1/256 tile)

struct sMazeGrid {
    static constexpr int m_iOne = 256;                // a tile
    static constexpr int m_iEdge = 2;                 // tiles always left solid round the map

    int m_iW, m_iH;
    std::vector<uint8_t> m_vOpen;
    sMazeGrid(int l_iW, int l_iH) : m_iW(l_iW), m_iH(l_iH), m_vOpen((size_t)l_iW * (size_t)l_iH, 0) {}
    bool f_Inside(int l_iX, int l_iY) const { return l_iX >= m_iEdge && l_iY >= m_iEdge && l_iX < m_iW - m_iEdge && l_iY < m_iH - m_iEdge; }
    uint8_t& f_At(int l_iX, int l_iY) { return m_vOpen[(size_t)l_iY * (size_t)m_iW + (size_t)l_iX]; }
    bool f_Is(int l_iX, int l_iY) const { return l_iX >= 0 && l_iY >= 0 && l_iX < m_iW && l_iY < m_iH && m_vOpen[(size_t)l_iY * (size_t)m_iW + (size_t)l_iX] != 0; }
    bool f_Clear3x3(int l_iX, int l_iY) const;        // open, and all 8 tiles round it

    // Rooms that do not touch, joined by the shortest passages, then a few more passages for other ways round
    void f_MakeRooms(const sMazeShape& l_oShape, sMazeRandom& l_oRnd, std::vector<sMazeRoom>& l_vRooms);
    // Random rock in a round map, smoothed: a tile is open when most of the 9 round it are. Its caves are joined
    void f_MakeCave(const sMazeShape& l_oShape, sMazeRandom& l_oRnd);
    // Single-tile bumps and dents taken off the walls: they would only make the smooth wall jagged
    void f_Tidy();
    std::vector<std::vector<int>> f_Regions() const;  // the open regions (walked 4 ways), biggest first
    void f_Round(int l_iX, int l_iY, int l_iR) { f_Disk(l_iX * m_iOne, l_iY * m_iOne, l_iR * m_iOne + m_iOne / 2); }   // a round hall round a tile

private:
    void f_Disk(int l_iX, int l_iY, int l_iR);
    void f_Room(const sMazeRoom& l_oRoom, eRoomShape l_eShape);
    // A crooked passage: it heads for the target, its way drifting
    void f_Passage(sMazeRandom& l_oRnd, int l_iX, int l_iY, int l_iToX, int l_iToY, int l_iR, int l_iWander);
};

}  // namespace toms
