// floor_scenery.h -- what a walked floor looks like beyond its walls (docs/gameplay/44_FLOOR_SCENERY.md): pools, raised ground,
// coloured patches, walls of different heights, small things standing about, the funny ones in the nooks of its walls, the
// sea round it. An object of its own: the walking view hands it the floor's map once, and asks for the pieces of the floor's 3D
// row and for the ground's height at a point.
//
// Only the picture: no rule reads it. A nook is still a wall, a pool and a raised tile are walked as any tile. Everything is chosen by
// a hash of the floor's id and the tile, so a floor looks the same each time, and a door that opened changes nothing far from it.
#pragma once

#include "json_fwd.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace toms {

// 0 .. 2^32-1 from a seed, a tile and which question is asked of it
uint32_t f_TileHash(uint32_t l_uSeed, int l_iX, int l_iY, uint32_t l_uSalt);
float f_TileRandom(uint32_t l_uSeed, int l_iX, int l_iY, uint32_t l_uSalt);   // the same, 0..1
uint32_t f_TextHash(const std::string& l_strText);

// A floor as the scenery needs it
struct sSceneryFloor {
    std::string m_strId, m_strLook;
    std::vector<std::string> m_vRows;        // '#' a wall, 'U' 'D' stairs, anything else open ground
    std::vector<glm::ivec2> m_vFlat;         // nothing uneven here nor beside it (doors, gates, cages, big monsters)
    std::vector<glm::ivec2> m_vTaken;        // something stands here: no water under it, no small thing in its way
    float m_fWallHeight = 1.0f;
    bool m_bSmooth = false;                  // smooth walls (the mazes): only open middles are uneven, no nooks; no sea unless the look has a "shoreDrop"
};

// A funny thing in a nook of a wall: bumped, it answers
struct sNook {
    glm::ivec2 m_v2Cell{0}, m_v2Front{0};    // the wall's tile; the open tile before it
    std::string m_strPiece;
};
struct sNookKind {
    std::vector<std::string> m_vLines;       // text keys
    std::string m_strSound, m_strMove;       // a sound's key; toms::nook_move
    float m_fScale = 1.0f;
};

class cFloorScenery {
public:
    void f_Load(const nlohmann::json& l_jScenery);                  // stage3d.json "scenery"; anything else: off
    bool f_On() const { return m_bOn; }
    bool f_Build(const sSceneryFloor& l_oF);                        // false: off, or this look has none (the floor is flat)
    void f_Clear();
    const std::vector<glm::ivec2>& f_Flat() const { return m_vFlat; }   // the tiles with nothing beside them (doors, cages)

    // ---- for the floor's 3D row ----
    void f_AddToRow(nlohmann::json& l_jFloor, nlohmann::json& l_jProps) const;

    // ---- where things stand ----
    float f_GroundAt(float l_fX, float l_fZ) const;                 // metres: a pool's bottom, a raised tile's top, easing over the step
    float f_SurfaceAt(float l_fX, float l_fZ) const;                // the same, but a pool's water
    char f_LevelAt(int l_iX, int l_iY) const;                       // 'p' a pool, 'r' raised, 'n' a nook, '.' level
    const std::vector<sNook>& f_Nooks() const { return m_vNooks; }
    const sNook* f_NookAt(int l_iX, int l_iY) const;
    const sNookKind* f_NookKind(const std::string& l_strPiece) const;

    // ---- the settings the walking view reads ----
    const std::string& f_Model() const { return m_strModel; }
    glm::vec3 f_BoxColor(const std::string& l_strItem) const;       // the bands of an item's box (its whole id, else its start, else "other")
    int f_BoxOpenMs() const { return m_iBoxOpenMs; }
    bool f_BoxPeek() const { return m_bBoxPeek; }   // a box he stands by shows what is in it
    bool f_MoodsOn() const { return m_bOn && m_bMoods; }            // the monsters' own sizes, hops and signs (monster_mood.h)
    bool f_BoxesOn() const { return m_bOn && m_iBoxOpenMs > 0; }

private:
    using tPieces = std::vector<std::pair<std::string, float>>;     // a piece, how often it is chosen
    struct sPalette { glm::vec3 m_v3Ground{1.0f}, m_v3Wall{1.0f}; };
    struct sLook {
        std::string m_strLiquid, m_strSea;
        float m_fPools = 0, m_fRaised = 0, m_fPatches = 0, m_fTall = 0, m_fThings = 0, m_fWallThings = 0, m_fWaterThings = 0;
        float m_fShoreDrop = 0, m_fShoreThings = 0, m_fFarThings = 0, m_fOpenThings = 0;   // a maze with no walls: its ground's edge drops into the sea
        bool m_bMazeThings = false;                                     // small things in a maze too
        int m_iSeaThings = 0;
        std::vector<glm::vec3> m_vPatches;
        std::vector<float> m_vTall;
        std::vector<sPalette> m_vPalettes;
        tPieces m_vThings, m_vWallThings, m_vWater, m_vSea, m_vShore, m_vFar, m_vOpen;
        std::vector<std::string> m_vNooks;
    };
    struct sPlaced { std::string m_strPiece; glm::vec3 m_v3At{0.0f}; float m_fTurn = 0, m_fScale = 1; };

    static sLook f_ReadLook(const nlohmann::json& l_jL);
    char f_Cell(int l_iX, int l_iY) const;
    bool f_Wall(int l_iX, int l_iY) const { return f_Cell(l_iX, l_iY) == '#'; }
    bool f_OpenAround(int l_iX, int l_iY) const;
    int f_FromOpen(int l_iX, int l_iY) const;                       // how many tiles a wall is from the open ground: 1, 2, 3 (or more)
    bool f_Shore() const { return m_bSmooth && m_pLook->m_fShoreDrop > 0.0f && m_mapLiquids.count(m_pLook->m_strSea) > 0; }
    float f_LevelHeight(char l_cL, bool l_bSurface) const;
    float f_HeightAt(float l_fX, float l_fZ, bool l_bSurface) const;
    static const std::string& f_Choose(const tPieces& l_vP, float l_fR);
    void f_MakeLevels(const sSceneryFloor& l_oF);
    void f_MakeWalls(const sSceneryFloor& l_oF);
    void f_MakeNooks(const sSceneryFloor& l_oF);
    void f_MakeThings(const sSceneryFloor& l_oF);
    void f_MakeWallThing(int l_iX, int l_iY, float l_fWallHeight);
    void f_Put(const tPieces& l_vP, uint32_t l_uKind, int l_iX, int l_iY, const glm::vec3& l_v3At);

    bool m_bOn = false, m_bMoods = false, m_bSmooth = false;
    std::string m_strModel, m_strLiquidColor, m_strLiquidNormal;
    float m_fPoolDepth = 0.2f, m_fWaterDrop = 0.06f, m_fRaise = 0.16f, m_fNookRaise = 0.1f, m_fSeaDrop = 0.35f, m_fSeaWidth = 45.0f;
    bool m_bBoxPeek = false;
    int m_iNookCount = 3, m_iNookSpacing = 5, m_iBoxOpenMs = 1100;
    std::map<std::string, sLook> m_mapLooks;
    std::map<std::string, std::string> m_mapLiquids;                // a liquid's row, as text (only copied into the floor's row)
    std::map<std::string, sNookKind> m_mapNookKinds;
    std::map<std::string, glm::vec3> m_mapBoxColors;

    // the floor now
    const sLook* m_pLook = nullptr;
    uint32_t m_uSeed = 0;
    int m_iW = 0, m_iH = 0;
    std::vector<std::string> m_vRows, m_vLevels, m_vTints, m_vTall;  // m_vTall: a wall's extra height in decimetres, a digit
    std::vector<sNook> m_vNooks;
    std::vector<glm::ivec2> m_vFlat;
    std::vector<sPlaced> m_vThings, m_vSeaThings;
};

}  // namespace toms
