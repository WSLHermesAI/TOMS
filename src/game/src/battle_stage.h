// battle_stage.h -- the battle's 3D stage (docs/gameplay/21_BATTLE_3D.md): glTF props on a ground, an HDR sky around
// them and a moonlight, drawn behind the 2D fighters and the UI.
//
// battle.json "stages3d" (one row per floor range):
//   "sky":    { "hdr": "<file>", "intensity": 1, "yaw": 0 (degrees), "blur": 0, "faceSize": 512 }
//   "ground": "<file>"            a model drawn first, receiving shadows, casting none
//   "shadow": "<file>"            the soft disc put under each fighter (Game::f_Battle3DShadows)
//   "props":  [ { "model": "<file>", "node": "<a root node: only it is drawn>", "at": [x, y, z],
//                 "turn": degrees about +Y, "scale": 1 }, ... ]   ("castShadows": false for flat ground: it only receives them)
//   "light":  { "dir": [x, y, z], "color": [r, g, b], "intensity": 2, "ambient": 0.4 }, "exposure": 1
//   "camera", "marks", "heights": read by the game (Game::f_Battle3DCamera / f_Battle3DMark)
// Files are relative to the asset folder (assets/media); a model several props use is read once.
//
// Loading never stops the game: f_Request starts it on a worker thread (reading, parsing, decoding the textures,
// prefiltering the sky); f_Poll, each frame, uploads the result to the GPU when it is done. The host asks for the
// floor's stage as soon as the floor is entered, so it is ready before the first monster. A scripted run waits
// (f_Request's wait), so its pictures never depend on the disk's speed. Drawn with GltfRenderer in views
// m_u16FirstView.. (the title's: the two are never on together).
#pragma once
#include "bgfx_renderer.h"   // (the world groups: plain structs, no bgfx)
#include "gltf_environment.h"
#include "gltf_model.h"
#include "gltf_renderer.h"
#include "battle_stage/stage_models.h"
#include "grass_field.h"
#include "tree_field.h"
#include "floor_heat.h"
#include "floor_mesh.h"      // WallPiece: the walking floor's instanced walls

#include <json.hpp>

#include <cstdint>
#include <future>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace toms::next {

class cBattleStage {
public:
    static constexpr uint16_t m_u16FirstView = 16;   // = TitleScene's
    ~cBattleStage();
    // Starts loading this row's stage (nothing when it is the one loaded or loading). wait: finish it now (tests).
    void f_Request(const nlohmann::json& l_jRow, const std::string& l_strAssetDir, bool l_bWait);
    // The same with its key (the row as text) made already: the walking floor's, kept by the game (Game::f_Walk3DStageKey).
    void f_Request(const nlohmann::json& l_jRow, const std::string& l_strKey, const std::string& l_strAssetDir, bool l_bWait);
    // Each frame: a finished load goes to the GPU. False + why when it failed (once; that row is not tried again).
    bool f_Poll(std::string& l_strError);
    void f_Shutdown();
    // The models on the card shared with the other stages (the host's; else it has its own). Before the first f_Request.
    void f_SetModels(const std::shared_ptr<cStageModels>& l_spM) { m_spModels = l_spM; }
    void f_Drop();   // the place let go (the next f_Request loads one again); the renderer stays
    // The stage of this row is on the GPU, ready to draw.
    bool f_ReadyFor(const std::string& l_strRowKey) const { return m_bReady && m_strRowKey == l_strRowKey; }
    uint16_t f_ViewCount() const { return cGltfRenderer::m_u16Views; }

    struct sCamera {
        glm::vec3 m_v3Eye{0.0f}, m_v3Look{0.0f, 0.0f, -1.0f};
        float m_fFovYDeg = 45.0f;
        float m_fDim = 0.0f;   // 0..1: darker (a special move); never black, the stage stays faintly there
        glm::vec4 m_v4SeeThrough{0.0f};   // walls between the eye and xyz, within w metres of that line, drawn half (GltfRenderer::Frame)
        float m_fSeeThroughAlpha = 0.5f;  // how much of those walls stays
        glm::vec2 m_v2LensShift{0.0f};   // the picture's middle moved on the screen (-1..1: a split screen, docs/gameplay/29 §3b)
        float m_fMoon = 1.0f;  // the moonlight's share now (clouds passing)
        struct sPoint { glm::vec3 m_v3Pos{0.0f}, m_v3Color{1.0f}; float m_fIntensity = 1.0f, m_fRange = 6.0f; };
        std::vector<sPoint> m_vPoints;   // fires, flashes: strongest first; the renderer takes up to 3 beside the moon
        bool m_bLight = false;          // Settings > 3D battle: light (Q95): no shadows, no point lights (the moon and the sky only)
        // Settings > Graphics (docs/engine/27): the picture's size (0: the screen's; else drawn this big, stretched onto it),
        // simple light (no detail textures), the moon's shadows.
        uint32_t m_uTargetW = 0, m_uTargetH = 0;
        bool m_bSimpleLight = false, m_bShadows = true;
        bool m_bLiteShader = false;    // a phone, or simple light: the scenery by the light shader
        float m_fLodPixels = 1.0f;     // how wrong, in pixels, a far building's lighter copy may be (docs/gameplay/24 §8.5)
        int m_iEdgeSamples = 0;         // Settings > Graphics > Smooth edges
        bool m_bContactShade = true, m_bSunAreas = true;   // Settings > Graphics > Contact shading, Sun shadows (sharp)
        bool m_bHdr = true, m_bHaze = true;   // Settings > Graphics > Film light, Distant haze: for a stage whose row has "finish", "haze"
        bool m_bReflections = false, m_bShafts = false;   // Settings > Graphics > Reflections, Light in the air: for a stage whose row has "reflect", "airLight"
        float m_fGrass = 1.0f;          // Grass: 1 all of a stage's meadow .. 0 none
        int m_iGlow = 2;                // Glow: 2 full, 1 half, 0 none
        // The walking floor's fog (docs/gameplay/28_STAGE_FOG.md; the battle has none): clear around m_v2Center (x, z),
        // gone into m_v3Color by m_fFade metres; the seen map (one byte a tile, w x h) uploaded when its version changes.
        struct sFog {
            bool m_bOn = false, m_bCheap = false;
            glm::vec2 m_v2Center{0.0f};
            float m_fClear = 4.0f, m_fFade = 6.0f, m_fSeenBright = 0.45f;
            glm::vec3 m_v3Color{0.0f};
            int m_iW = 0, m_iH = 0, m_iVersion = 0;
            const std::vector<uint8_t>* m_pSeen = nullptr;
        } m_oFog;
    };
    // Queues the stage for this frame (the whole backbuffer) and returns its view-projection, for placing the 2D
    // fighters on it. shadows: x, y, z the feet, w the radius (metres).
    // dt: the fade in from black when the stage comes on (f_HiddenFrame starts it again).
    glm::mat4 f_Draw(float l_fDtSeconds, uint32_t l_uWidth, uint32_t l_uHeight, const sCamera& l_oCam, const std::vector<glm::vec4>& l_vShadows);
    // After the game has drawn (the same frame, after f_Draw): its world groups -- the fighters' and the fires' 2D sprites
    // placed in metres (docs/gameplay/21 §4.3) -- in this frame's scene, lit by its lights, depth tested.
    void f_DrawSprites(const std::vector<sWorldGroup>& l_vGroups);
    // The 3D figures of the game (cIRenderer::f_DrawWorldModel: a fighter, his weapon, an arrow), after f_Draw like the sprites:
    // lit by the stage, with the sprites' own light, casting their shadows. A model goes to the GPU at its first frame.
    void f_DrawFigures(const std::vector<sWorldModel>& l_vModels);
    void f_HiddenFrame() { m_fShown = 0.0f; }   // a frame without the stage: the next battle fades in again
    // This row cannot load (it failed): the battle stays dark.
    bool f_Failed(const std::string& l_strRowKey) const { return m_strFailedKey == l_strRowKey; }

    // The walking floor's walls as instances (its floor prop's "instancedWalls"; docs/gameplay/24 §8.2). The host asks
    // again only when its key changes (the hero's tile, his facing, the view, the window): f_WallsNeedCull, then
    // f_CullWalls keeps the faces and tops inside any of the views given (where the camera is, where it is going), and
    // those whose shadow falls inside one (no views: all of them). Until the first ask, every piece is drawn.
    bool f_WallsNeedCull(uint64_t l_u64Key) const { return m_spWallModel && m_bReady && l_u64Key != m_u64WallKey; }
    void f_CullWalls(uint64_t l_u64Key, const std::vector<glm::mat4>& l_vViewProj, bool l_bShadows);
    int f_WallPiecesShown() const { return m_spWallModel ? m_iWallShown : -1; }   // (-1: the walls are merged)
    int f_WallPiecesAll() const { return (int)m_vWallPieces.size(); }
    int f_WallCulls() const { return m_iWallCulls; }   // how many times f_CullWalls ran (a count since the start)
    // A camera's view-projection, as f_Draw makes it (wider by l_fMoreFovDeg: a margin for culling).
    static glm::mat4 f_ViewProj(const sCamera& l_oCam, uint32_t l_uWidth, uint32_t l_uHeight, float l_fMoreFovDeg = 0.0f);

private:
    using sModel = sStageModel;
    struct sProp {
        std::shared_ptr<sModel> m_spModel;
        std::shared_ptr<gltf::cPose> m_spPose;   // a "node" prop: its own pose, only that node shown
        glm::mat4 m_mat4Place{1.0f};
        bool m_bCastShadows = true;
        float m_fSpin = 0.0f;       // it turns round its own front line, radians a second (a windmill's sails)
        float m_fEyeClear = 0.0f;   // not drawn while the eye is this near (a lamp post before the camera)
        bool m_bNoFog = false, m_bAfloat = false;   // the sea and what is on it: seen through the fog; it goes up and down
        std::vector<std::vector<glm::mat4>> m_vPlaces;   // a scattered kit: each node's places, all of them (f_ChoosePlaces)
    };
    struct sFlow { std::shared_ptr<sModel> m_spModel; size_t m_nMaterial = 0; glm::vec2 m_v2Speed{0.0f}; };   // a liquid: its picture moves
    struct sMeadow { std::shared_ptr<sModel> m_spKit; cGrassField m_oField; };   // a "terrain" prop's
    struct sWoods { std::shared_ptr<sModel> m_spNear, m_spFar; cTreeField m_oField; };   // its trees: those that throw shadows, those that do not
    // What the worker thread makes (no GPU): everything but the uploads.
    struct sLoaded {
        std::string m_strRowKey, m_strError;
        std::map<std::string, std::shared_ptr<sModel>> m_mapModels;
        std::shared_ptr<sModel> m_spGround, m_spShadow;
        std::vector<sProp> m_vProps;
        std::vector<sFlow> m_vFlows;
        std::shared_ptr<sMeadow> m_spMeadow;
        std::shared_ptr<sWoods> m_spWoods;
        float m_fSpriteGlow = 0.6f;
        bool m_bSky = false, m_bSkyCached = false;
        gltf::sEnvironment m_oEnv;
        cGltfRenderer::sFrame m_oLook;
        glm::vec3 m_v3BoundsMin{-10.0f, 0.0f, -10.0f}, m_v3BoundsMax{10.0f, 8.0f, 10.0f};
        sHeatMap m_oHeat;                        // where its sea of lava throws light ("heatLight")
        double m_dCpuMs = 0.0;
        std::shared_ptr<sModel> m_spWallModel;   // the floor with instanced walls (else none)
        std::vector<sWallPiece> m_vWallPieces;
        int m_iWallNode = -1, m_iTopNode = -1;
    };
    // l_mapKept: the models it uses that are on the card already (f_Kept): taken, not read
    static std::shared_ptr<sLoaded> f_LoadCpu(nlohmann::json l_jRow, std::string l_strAssetDir, cStageModels::Models l_mapKept);
    cStageModels::Models f_Kept(const nlohmann::json& l_jRow, const std::string& l_strAssetDir) const;
    static bool f_LoadSpecialProp(const nlohmann::json& l_jP, const std::string& l_strAssetDir, sLoaded& l_oL, sProp& l_oP);   // a scattered kit, the sea
    static bool f_LoadTerrain(const nlohmann::json& l_jT, const std::string& l_strAssetDir, sLoaded& l_oL, sProp& l_oP);   // the blended ground, its meadow
    static std::shared_ptr<sModel> f_ModelOf(const std::string& l_strGlb, const std::string& l_strDir, std::string& l_strError);
    static void f_AddFlow(const std::shared_ptr<sModel>& l_spM, const sLiquid& l_oL, std::vector<sFlow>& l_vFlows);
    void f_DrawMeadow(const glm::mat4& l_mat4ViewProj, float l_fThick);   // the grass and the trees
    void f_MoveLiquids(float l_fDtSeconds);
    void f_ChoosePlaces(sProp& l_oP, const glm::mat4& l_mat4ViewProj);   // the small things in view, but one right before the camera (first person, over a wall)
    bool f_Upload(sLoaded& l_oL, std::string& l_strError);

    std::vector<sFlow> m_vFlows;
    std::shared_ptr<sMeadow> m_spMeadow;
    std::shared_ptr<sWoods> m_spWoods;
    float m_fFlowTime = 0.0f;                   // seconds this stage has been drawn
    cGltfRenderer m_oRenderer;
    bool m_bInit = false, m_bReady = false;
    std::string m_strRowKey;                    // the stage on the GPU
    std::string m_strLoadingKey;                // the one the worker is making
    std::string m_strFailedKey;                 // a row that would not load (not tried again)
    std::future<std::shared_ptr<sLoaded>> m_oPending;
    nlohmann::json m_jNext;                     // asked for while another was loading: started after it
    std::string m_strNextDir;
    std::map<std::string, std::shared_ptr<sModel>> m_mapModels;
    std::shared_ptr<sModel> m_spGround, m_spShadow;
    std::vector<sProp> m_vProps;
    std::shared_ptr<cStageModels> m_spModels = std::make_shared<cStageModels>();   // (f_SetModels)
    float m_fSpriteGlow = 0.6f;                 // battle.json stage "sprites" "glow": the fighters' own light (x 1 / exposure)
    glm::vec3 m_v3Eye{0.0f};                    // this frame's (f_Draw), for f_DrawSprites
    float m_fExposure = 1.0f;
    glm::vec3 m_v3RimLight{1.0f};               // the colour of the light along a figure's outline
    cGltfRenderer::sFrame m_oLook;                // the light, the sky's settings, exposure
    glm::vec3 m_v3BoundsMin{-10.0f, 0.0f, -10.0f}, m_v3BoundsMax{10.0f, 8.0f, 10.0f};
    float m_fShown = 0.0f;                      // the fade in: 0 dark .. 1 as lit
    int m_iFramesDrawn = 0;                     // (the log's one line of draw counts)
    std::shared_ptr<sModel> m_spWallModel;       // instanced walls (f_CullWalls)
    std::vector<sWallPiece> m_vWallPieces;
    int m_iWallNode = -1, m_iTopNode = -1, m_iWallShown = 0, m_iWallCulls = 0;
    uint64_t m_u64WallKey = 0;                  // the key of the last cull (0: none yet)
    double m_dWallCullUs = 0.0;                 // the culls' time, summed (their log line)
};

}  // namespace toms::next
