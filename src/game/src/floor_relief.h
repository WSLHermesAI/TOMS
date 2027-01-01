// floor_relief.h -- what makes a floor's model uneven (docs/gameplay/44_FLOOR_SCENERY.md): pools, raised ground, coloured
// patches, walls of different heights, the sea round it, and a kit's pieces put in many places. The game decides what is where
// (floor_scenery.h) and writes it in the floor's 3D row; here it becomes triangles.
#pragma once
#include "floor_glb.h"

#include "json_fwd.h"

#include <string>
#include <vector>

namespace toms::gltf { struct sModel; class cPose; }

namespace toms::next {

struct sLiquid {
    bool m_bOn = false;
    std::string m_strColorFile, m_strNormalFile, m_strRoughFile;   // (the last: none, or what flowing lava is made of)
    glm::vec3 m_v3Color{0.1f, 0.4f, 0.6f}, m_v3Shore{0.8f, 0.95f, 1.0f}, m_v3Glow{0.0f};
    float m_fRepeat = 2.0f, m_fRoughness = 0.15f;
    glm::vec2 m_v2Flow{0.02f, 0.01f};         // how fast its picture moves (repeats a second)
};
inline constexpr const char g_pszLiquidMaterial[] = "liquid";   // the material whose picture moves

// A floor built of wooden boards (floor_boards.h): their pictures beside stage3d, m_iPlanks planks one over the other in them
struct sBoardLook {
    bool m_bOn = false;
    std::string m_strColorFile, m_strNormalFile, m_strRoughFile;
    int m_iPlanks = 1, m_iAcross = 6;        // m_iAcross: boards a tile
    int m_iMossy = 0;                        // the last so many of the planks are overgrown: for damp places
    float m_fPlankLong = 2.0f;               // metres the picture covers along them
};

// A surface's pictures in place of the look's (the realistic look, docs/engine/34)
struct sRockLook {
    std::string m_strColorFile, m_strNormalFile, m_strRoughFile;
    bool f_On() const { return !m_strColorFile.empty() && !m_strNormalFile.empty() && !m_strRoughFile.empty(); }
};

struct sFloorRelief {
    bool m_bOn = false;
    std::vector<std::string> m_vLevels, m_vTints, m_vTall;   // a letter a tile (floor_scenery.h)
    std::vector<glm::vec3> m_vPatches;
    float m_fWaterY = -0.06f, m_fRaiseY = 0.16f, m_fNookY = 0.1f, m_fSkirt = 0.0f;
    float m_fShoreDrop = 0.0f;                               // > 0: no walls; the ground's smooth edge drops so deep into the sea (floor_shore.h)
    glm::vec3 m_v3Ground{1.0f}, m_v3Wall{1.0f};
    sLiquid m_oLiquid;
    sBoardLook m_oBoards;
    sRockLook m_oRock, m_oSideRock;                          // the ground's, the sides'
    float m_fJagged = 0.0f;                                  // > 0: the shore is broken rock, its edge so far in and out (metres)
};
sLiquid f_ReadLiquid(const nlohmann::json& l_jL);
sFloorRelief f_ReadRelief(const nlohmann::json& l_jR);      // anything but an object: off

// The ground a tile at a time at its level, the steps between levels, the taller walls' extra, the skirt under the floor's edge.
struct sReliefParts { sPart& m_oGround; sPart& m_oSide; sPart& m_oTop; sPart& m_oLiquid; };
void f_AddRelief(const std::vector<std::string>& l_vWalls, const sFloorRelief& l_oR, float l_fWallHeight, float l_fGroundRepeat, bool l_bSmoothWalls, sReliefParts l_oOut);

// The sea round a floor of w x h tiles, l_fDrop below it: a ring (the stairs' pits stay dry), lighter by the shore.
// With the floor's rows it also lies between its ground (floor_shore.h).
std::string f_MakeSeaGlb(int l_iW, int l_iH, float l_fDrop, float l_fWidth, const sLiquid& l_oL, const std::vector<std::string>& l_vRows = {});

// A kit's pieces, each in its places ({"mushroom": [[x, y, z, turn, scale], ...]}): the others hidden. False: it lacks one.
bool f_Scatter(gltf::sModel& l_oM, gltf::cPose& l_oPose, const nlohmann::json& l_jPlaces, std::string& l_strError);

}  // namespace toms::next
