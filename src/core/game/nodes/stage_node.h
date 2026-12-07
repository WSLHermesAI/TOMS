// stage_node.h -- walking a floor as a node of its own (the owner, 2026-12-07: "the stage walking should be a node too and
// this node has 2D and 3D behaviour and shares the player and monsters for the 2D and 3D views"; docs/project/14_GAME_NODES.md).
//
// The floor is one: its data (sStage: the tiles, the monsters, the items, the people), its things (cMapFloor: a class per
// kind, drawing themselves by status), the monsters' brains on it (roamers, run-aways), and what the run remembers of the
// floors (the tiles seen through the fog, the tiles walked). The 2D view and the 3D view both draw that one floor; the 3D
// view's settings (stage3d.json, read once) are here too, with the mini map and the first-person arrows. A Keep node: the
// battle (its child) comes and goes over it, and the floor stays.
//
// Step 1 (2026-12-07): the floor's state and systems live here; walking's functions are still cGame's (game_walk3d.cpp,
// game_scene_draw.cpp, game_behaviors.cpp, map_objects.cpp), reaching them through references. Step 2 moves them in.
#pragma once

#include "game_node.h"
#include "stage.h"          // sStage
#include "map_objects.h"    // cMapFloor
#include "mini_map.h"       // toms::cMiniMap
#include "fp_pad.h"         // toms::cFpPad
#include "hero_mover.h"     // toms::cHeroMover
#include "roamer.h"         // toms::cRoamer
#include "run_away.h"       // toms::cRunAway

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>
#include <glm/glm.hpp>
#include <json.hpp>

namespace toms {

// stage3d.json's values the walking scene reads every frame, read once when it loads (cGame::f_LoadStage3DView): looking
// into the json each frame copied whole objects for every sprite (docs/engine/25_PERFORMANCE.md)
struct sStage3DView {
    float m_fWallHeight = 1.0f, m_fGroundRepeat = 2.0f, m_fStairShade = 0.5f;
    int m_iLoadingDelayMs = 250;
    std::vector<float> m_vViewScales;
    std::string m_strShadow;                         // the soft disc's model ("" none)
    float m_fSpriteShadow = 0.3f, m_fSpriteGlow = 0.5f, m_fSpriteLean = 20.0f;
    bool m_bPaintedHero = false;
    float m_fPaintedHeroHeight = 1.6f;
    std::map<std::string, float> m_mapHeights;       // sprites heights by kind
    float m_fHeightOther = 1.0f;
    float m_fCamPitch = 55.0f, m_fCamDistance = 11.0f, m_fCamFov = 38.0f, m_fCamFollow = 7.0f, m_fCamLookAhead = 0.0f;
    bool m_bStairLightsOff = false;
    glm::vec3 m_v3StairUp{1.0f, 0.8f, 0.45f}, m_v3StairDown{0.45f, 0.65f, 1.0f};
    float m_fStairLightIntensity = 6.0f, m_fStairLightRange = 3.0f;
    float m_fStairSignSize = 1.0f, m_fStairSignSpeed = 0.8f;
    float m_fFpWallHeight = 2.0f, m_fFpFollow = 12.0f, m_fFpTurn = 12.0f, m_fFpSeeThroughAlpha = 0.5f;
    bool m_bCullView = true, m_bCullFog = true;      // "cull": leave out what the camera / the fog cannot show (docs/gameplay/24 §8)
    bool m_bInstancedWalls = false;                  // "cull" "instancedWalls": the walls as instances, culled when the hero moves (§8.2)
    std::map<std::string, float> m_mapFpHeights;     // firstPerson heights by kind
    std::string m_strDefaultLook = "castle";
    std::map<std::string, nlohmann::json> m_mapLooks;   // each look's row (only copied when the floor's stage row is made)
    std::map<std::string, glm::vec3> m_mapFogColors;     // a look's own "fogColor"
};

class cStageNode : public cGameNode {
public:
    using tSeen = std::map<std::string, std::vector<uint8_t>>;   // floor id -> a byte a tile
    using tWidths = std::map<std::string, int>;                  // floor id -> the width those bytes were made for

    cStageNode();

    // ---- the floor: one, for both views ----
    ::sStage& f_Floor() { return m_oFloor; }
    ::cMapFloor& f_Things() { return m_oThings; }
    std::vector<std::pair<int, cRoamer>>& f_Roamers() { return m_vRoamers; }      // entity index -> brain
    std::vector<std::pair<int, cRunAway>>& f_RunAways() { return m_vRunAways; }
    // ---- what the run remembers of the floors (saved: "fogSeen", "walked") ----
    tSeen& f_FogSeen() { return m_mapFogSeen; }
    tWidths& f_FogSeenWidths() { return m_mapFogSeenWidth; }
    tSeen& f_Walked() { return m_mapWalked; }
    tWidths& f_WalkedWidths() { return m_mapWalkedWidth; }
    // ---- the views ----
    sStage3DView& f_View3D() { return m_oView3D; }
    cMiniMap& f_MiniMap() { return m_oMiniMap; }
    cFpPad& f_FpPad() { return m_oFpPad; }
    // ---- the hero walked by the player: held arrows, click-to-move (hero_mover.h) ----
    cHeroMover& f_Mover() { return m_oMover; }

private:
    ::sStage m_oFloor;
    ::cMapFloor m_oThings;
    std::vector<std::pair<int, cRoamer>> m_vRoamers;
    std::vector<std::pair<int, cRunAway>> m_vRunAways;
    tSeen m_mapFogSeen, m_mapWalked;
    tWidths m_mapFogSeenWidth, m_mapWalkedWidth;
    sStage3DView m_oView3D;
    cMiniMap m_oMiniMap;
    cFpPad m_oFpPad;
    cHeroMover m_oMover;
};

}  // namespace toms
