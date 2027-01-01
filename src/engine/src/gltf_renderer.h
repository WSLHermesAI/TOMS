// gltf_renderer.h -- draws glTF models (gltf_model.h) with bgfx: PBR metallic-roughness, GPU
// skinning, morph targets (morphed on the CPU, uploaded when the weights change), instancing
// (EXT_mesh_gpu_instancing: one instanced draw per primitive), alpha mask / blend (blended draws go
// to a second, back-to-front view), up to 4 directional / point / spot lights with shadow maps.
// docs/engine/08_GLTF.md.
//
// Usage, once per frame:
//   GltfRenderer::Frame f;  f.view = ...; f.proj = projection(...); f.eye = ...; f.lights = {...};
//   f.boundsMin / boundsMax = what the shadows must cover (the scene, its floor)
//   renderer.begin(viewId, f, width, height);    // views viewId .. viewId + m_u16Views - 1
//   renderer.draw(*gpu, pose, placement);        // as many models as you like (they cast and receive)
//   renderer.lines(points);                      // optional debug lines (grid, skeleton)
//
// Shadows: one depth texture (the atlas, Frame::shadowMapSize square) holds a tile per shadow:
// a directional light 1 (orthographic, fitted to the bounds), a spot light 1 (its cone), a point
// light 6 (one 90-degree face each). At most kMaxShadowTiles tiles; the tiles shrink as more lights
// cast. Sampled with 3x3 hardware PCF, with a normal offset and a small depth bias against acne.
//
// Image-based lighting (gltf_environment.h): setEnvironment() uploads an HDR picture prefiltered on the CPU (a cubemap
// blurred per roughness, 9 harmonics of its diffuse light); while Frame::environment it replaces the plain sky / ground
// as what the models reflect and are lit by, and Frame::background draws it behind them.
//
// Crowds (gltf_anim_texture.h): a skin's animations baked into one texture (uploadAnimTexture, shared by every
// crowd of that model), and drawCrowd() draws every instance in one instanced draw per primitive -- each with
// its own clip, time, and a second clip to blend or cross-fade to. No posing on the CPU per instance.
#pragma once
#include "gltf_anim_texture.h"
#include "gltf_environment.h"
#include "gltf_model.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace bgfx { struct ProgramHandle; }

namespace toms::next {

class cGltfRenderer {
public:
    static constexpr int m_iMaxLights = 4;
    static constexpr int m_iMaxShadowTiles = 24;
    static constexpr int m_iGlowSteps = 6;                           // the glow's pictures (gltf_renderer/post_pass.h)
    static constexpr uint16_t m_u16FinishViews = 2 * m_iGlowSteps + 4;   // the finishing pass: the contact shading (3), the glow down and up, the light in the air, the screen
    static constexpr uint16_t m_u16Views = m_iMaxShadowTiles + 3 + m_u16FinishViews;   // shadow tiles, opaque, blended, the stretch (Frame m_uTargetW), the finish

    struct sLight {
        enum class eType { Directional, Point, Spot };
        eType m_eType = eType::Directional;
        glm::vec3 m_v3Color{1.0f};
        float m_fIntensity = 3.0f;              // directional: as is; point / spot: / distance^2
        glm::vec3 m_v3Position{0.0f};            // point, spot
        glm::vec3 m_v3Direction{0.0f, -1.0f, 0.0f};   // where it shines (directional, spot)
        float m_fRange = 0.0f;                  // point, spot: 0 = infinite
        float m_fInnerCone = 0.35f, m_fOuterCone = 0.6f;   // spot: radians from the axis
        bool m_bCastShadows = true;
    };

    // The finishing pass (docs/gameplay/39 §9.3; post_pass.h): the scene drawn into a bright (HDR) picture; the glow round what is
    // brighter than white, the colour grading and the tone mapping done once for the whole picture. Off: each shader does its own.
    struct sFinish {
        bool m_bOn = false;
        int m_iGlow = 2;                        // 0 none, 1 half (from a quarter of the size), 2 full
        float m_fGlow = 0.6f, m_fGlowFrom = 1.0f;   // how strong; the light it starts at (1: white)
        glm::vec3 m_v3Tint{1.0f};               // the light's colour x this
        float m_fSaturation = 1.0f, m_fContrast = 0.0f, m_fCorners = 0.0f;   // 1: as it is; 0..1; how much darker the corners are
        float m_fShade = 0.0f, m_fShadeReach = 0.7f;   // the contact shading where things meet: how strong (0: none), how far (metres)
        float m_fShadeFar = 140.0f;             // none from here on (metres)
        float m_fShimmer = 0.0f;                // hot air: how far it bends the picture above what glows (x its height; 0: none)
        float m_fSharpTo = 0.0f, m_fSoftFrom = 1.0f, m_fSoft = 0.0f;   // the lens: sharp up to here, softest from there (metres), how soft (x the picture's height; 0: all sharp)
    };
    // The air (haze_common.sh): what is far takes its colour, thicker near the ground, warmer towards the first light (the sun).
    struct sHaze {
        float m_fDensity = 0.0f;                // a metre's share; 0: none
        float m_fThin = 0.05f;                  // how fast it thins with the height (a metre's share)
        float m_fStart = 0.0f, m_fMax = 1.0f;   // clear up to here (metres); the most of it
        glm::vec3 m_v3Color{0.6f, 0.6f, 0.65f}; // linear
        float m_fSun = 0.0f;                    // how much of the sun's light it takes
        float m_fDisc = 0.0f;                   // the sun itself in the sky, x its light; 0: not drawn
    };

    // Leaves over the place and the light in the air (docs/engine/34_REALISTIC_ART.md R6; leaf_common.sh, fs_shafts.sc)
    struct sAir {
        float m_fLeaves = 0.0f;                 // how much of the sun (the first light) they take where they are thick, 0..1; 0: none
        float m_fLeafSize = 6.0f, m_fLeafSway = 0.06f;   // their picture's size, how far the wind moves it (metres)
        float m_fShafts = 0.0f;                 // the sun in the air: a metre's share of its light; 0: none
        float m_fShaftFar = 20.0f, m_fShaftThin = 0.25f;   // how far it is followed (metres), how fast the air thins with the height
        float m_fFireGlow = 0.0f;               // the point lights' glow in the air, a metre's share
    };

    // The lighting and output of a frame. Defaults: a key light with shadows and a soft fill.
    struct sFrame {
        glm::mat4 m_mat4View{1.0f}, m_mat4Proj{1.0f};   // proj from projection() (backend-correct depth range)
        glm::vec3 m_v3Eye{0.0f, 0.0f, 5.0f};
        std::vector<sLight> m_vLights = f_DefaultLights();   // up to kMaxLights
        float m_fAmbient = 0.7f;
        glm::vec3 m_v3Sky{0.62f, 0.66f, 0.72f}, m_v3Ground{0.22f, 0.2f, 0.18f};
        float m_fExposure = 1.0f;
        bool m_bTonemap = true;                 // ACES
        bool m_bSrgbOut = true;                 // the backbuffer is not sRGB: encode in the shader
        int m_iDebug = 0;                       // 0 lit, 1 normals, 2 base colour, 3 metal/rough, 4 uv
        // Shadows.
        bool m_bShadows = true;
        int m_iShadowMapSize = 4096;            // the atlas (square)
        int m_iSunAreas = 1;                    // 3: the first light, a directional one, has a map for the near, the middle and the far
        float m_fSunNear = 2.0f;                // ... the nearest thing seen (metres): the first area starts here
        glm::vec3 m_v3BoundsMin{-1.0f}, m_v3BoundsMax{1.0f};   // what directional shadows cover; infinite ranges end here
        float m_fShadowBias = 1.0f;             // x the built-in depth bias / normal offset
        // Image-based lighting (setEnvironment): used while one is set.
        bool m_bEnvironment = true;
        float m_fEnvironmentIntensity = 1.0f;
        float m_fEnvironmentYaw = 0.0f;         // radians: turns the picture about +Y
        bool m_bBackground = false;             // the picture behind the models (else the clear colour)
        float m_fBackgroundBlur = 0.0f;         // 0 sharp .. 1 as blurred as roughness 1
        // Fog around a point on the ground (docs/gameplay/28_STAGE_FOG.md): clear to m_fFogClear metres from
        // m_v2FogCenter (x, z), fading into m_v3FogColor by m_fFogFade; a tile seen before (f_SetFogSeen) stays,
        // greyed and darker (m_fFogSeenBright). Off while m_fFogFade <= 0 (the battle's stage).
        glm::vec2 m_v2FogCenter{0.0f};
        float m_fFogClear = 0.0f, m_fFogFade = 0.0f;
        glm::vec3 m_v3FogColor{0.0f};           // linear
        float m_fFogSeenBright = 0.45f;
        bool m_bFogCheap = false;               // one value a tile (no smooth edge)
        // See-through (docs/gameplay/29): a model's pixel inside the cone from the eye to the point xyz (m_v4SeeThrough.w
        // metres round it, narrowing to the eye), nearer than it and above the ground, is drawn half: every other pixel
        // (w <= 0: off). The walls between the first-person camera and the hero.
        glm::vec4 m_v4SeeThrough{0.0f};
        float m_fSeeThroughAlpha = 0.5f;        // how much of the wall stays (f_DrawSeeThrough's pass): 0.5 half
        // Settings > Graphics (docs/engine/27). A smaller picture: the colour views are drawn into m_uTargetW x m_uTargetH
        // (0, or the screen's own size: straight to the screen), then stretched onto the screen (smoothly) in the last
        // view. Simple light: no detail textures (metal/rough, normal, occlusion, specular): the base colour, the lights.
        uint32_t m_uTargetW = 0, m_uTargetH = 0;
        bool m_bSimpleLight = false;            // (a figure keeps its normal map: it is close, docs/engine/30)
        bool m_bLiteShader = false;             // the solid scenery by the light shader (fs_mesh_lite.sc): a phone's
        float m_fLodPixels = 1.0f;              // a mesh's lighter copy is drawn when it is less than this wrong (0: never)
        sFinish m_oFinish;
        sHaze m_oHaze;
        sAir m_oAir;
        glm::vec4 m_v4Heat{0.0f};               // the light a lake of lava throws on what is beside it (linear), the height at which it is halved; where: f_SetHeatMap
        bool m_bReflections = false;            // wet and watery places reflect the scene (needs the finishing pass); else only the sky
        // The wind (materials with m_fSway): the way it blows (x, z), how strong, the seconds; what is walked through bends away
        // from m_v4Push (xyz the feet, w the radius)
        glm::vec2 m_v2WindWay{0.8f, 0.6f};
        float m_fWind = 1.0f, m_fWindTime = 0.0f;
        glm::vec4 m_v4Push{0.0f};
        int m_iEdgeSamples = 0;                 // 2, 4: smooth edges (drawn into a picture with that many samples a pixel); 0: none
    };
    static std::vector<sLight> f_DefaultLights();

    struct sLinePoint {
        glm::vec3 m_v3Pos;
        uint32_t m_uAbgr;
    };
    struct sStats {
        int m_iDrawCalls = 0, m_iInstances = 0, m_iSkinnedDraws = 0, m_iMorphUploads = 0, m_iShadowTiles = 0, m_iShadowDraws = 0;
        int m_iOutOfView = 0, m_iShadowOutOfView = 0;   // draws left out: wholly outside the camera's view, a shadow picture's
        int m_iCrowdInstances = 0;              // drawn through drawCrowd (also counted in instances)
    };

    // Per-model GPU resources (buffers, textures). Made by upload(); free with the renderer alive.
    struct sGpuModel;
    // A baked animation texture on the GPU (RGBA32F). Made by uploadAnimTexture(); share it between every crowd
    // of the same model; free with the renderer alive.
    struct sAnimTextureGpu;

    cGltfRenderer();
    ~cGltfRenderer();
    bool f_Init();                             // programs, uniforms, default textures (bgfx must be up)
    void f_Shutdown();
    bool f_Ready() const;
    bool f_ShadowsSupported() const;           // depth textures with compare (every desktop backend)

    // smooth: each triangle becomes 4 (1) or 16 (2), rounded (gltf/mesh_refine.h, docs/engine/30).
    std::shared_ptr<sGpuModel> f_Upload(const gltf::sModel& l_oModel, int l_iSmooth = 0);
    // Null (and a log line) when this backend cannot sample RGBA32F textures or the texture is too big.
    std::shared_ptr<sAnimTextureGpu> f_UploadAnimTexture(std::shared_ptr<const gltf::sAnimTexture> l_spAnim);
    bool f_CrowdsSupported() const;           // the crowd program exists and RGBA32F textures can be sampled
    // The environment for image-based lighting (an RGBA16F cubemap and the diffuse terms). False (and why) when the
    // backend cannot sample RGBA16F cubemaps; the plain sky / ground stays then.
    bool f_SetEnvironment(const gltf::sEnvironment& l_oEnv, std::string* l_pError = nullptr);
    void f_ClearEnvironment();
    bool f_HasEnvironment() const;
    // The fog's seen map (Frame's fog): one byte a tile, row by row (0 never seen .. 255 seen), w x h tiles, tile (x, y)
    // the square x..x+1, y..y+1 in world x, z. Uploaded again only when it changes (the caller's version).
    void f_SetFogSeen(int l_iW, int l_iH, const std::vector<uint8_t>& l_vSeen, int l_iVersion);
    // How near lava is (Frame's m_v4Heat): a byte a texel, w x h texels, the first one's corner at l_v2From (x, z), l_fTexel metres each
    void f_SetHeatMap(int l_iW, int l_iH, const std::vector<uint8_t>& l_vNear, const glm::vec2& l_v2From, float l_fTexel);
    // What is drawn from here on is not in the fog (the sea round a floor, docs/gameplay/44), until it is set back.
    void f_SetNoFog(bool l_bNoFog);

    // A render target's row 0 is its bottom on this backend (OpenGL, WebGL): a picture drawn into one is read upside down.
    static bool f_OriginBottomLeft();
    // Perspective matrix for this backend (depth 0..1 on D3D/Vulkan, -1..1 on OpenGL).
    static glm::mat4 f_Projection(float l_fFovYDegrees, float l_fAspect, float l_fZNear, float l_fZFar);

    void begin(uint16_t l_u16ViewId, const sFrame& l_oFrame, uint32_t l_uWidth, uint32_t l_uHeight, uint32_t l_uClearRgba = 0x3a3d42ff);
    // castShadows = false: drawn and shadowed, but not drawn into the shadow maps (e.g. a floor).
    void f_Draw(sGpuModel& l_oGpu, const gltf::cPose& l_oPose, const glm::mat4& l_mat4Placement = glm::mat4(1.0f), bool l_bCastShadows = true);
    // A figure of the game in the scene (a 3D fighter, systems/actors/actor3d.h): its colours multiplied, a light of its own like the
    // 2D sprites' (x its base colour texture), fading out with alpha below 1; never cut away by the see-through cone.
    struct sFigureLook {
        glm::vec4 m_v4Tint{1.0f};
        float m_fGlow = 0.0f;                          // its own light, x its painted colours (the 2D sprites')
        float m_fEmissive = 1.0f;                      // its glowing parts' light (emissive) x this
        glm::vec3 m_v3Rim{0.0f};                       // light along its outline (docs/engine/30 §3 B)
        float m_fSoft = 0.0f;                          // 0..1: a softer way from light to shadow, less shine
        float m_fShine = 0.0f;                         // a bright window above the camera, seen in its glossy parts (of the rim's colour)
        int m_iFogKind = 0;                            // sSprites'
        float m_fSkin = 0.0f, m_fWet = 0.0f;           // living skin: the light under it, its wet coat (docs/engine/34 R5); 0 and 0: as ever
    };
    // Only its shadow: what is not drawn because it stands before the camera (docs/gameplay/39 §9.10).
    void f_DrawShadow(sGpuModel& l_oGpu, const gltf::cPose& l_oPose, const glm::mat4& l_mat4Placement = glm::mat4(1.0f));
    void f_DrawFigure(sGpuModel& l_oGpu, const gltf::cPose& l_oPose, const glm::mat4& l_mat4Placement, const sFigureLook& l_oLook);
    // Every instance of the model's meshes skinned by the texture's skin, animated from the texture: one
    // instanced draw per primitive (plus its shadow casts). Primitives of other skins / unskinned ones are not
    // drawn (draw those with a Pose). The crowd's texture must be the one `anim` was uploaded from.
    void f_DrawCrowd(sGpuModel& l_oGpu, const sAnimTextureGpu& l_oAnim, const gltf::cCrowd& l_oCrowd, bool l_bCastShadows = true);
    void f_DrawCrowd(sGpuModel& l_oGpu, const sAnimTextureGpu& l_oAnim, const std::vector<gltf::sCrowdGpuInstance>& l_vInstances,
                   bool l_bCastShadows = true);
    void f_Lines(const std::vector<sLinePoint>& l_vPoints, bool l_bDepthTest = true);   // pairs of points

    // 2D sprites in the scene (docs/gameplay/21 §4.3: a fighter's sprites, placed in the world by BgfxRenderer's world
    // groups): triangles already in world metres, drawn with the models' shader -- double sided, alpha blended, depth
    // tested, sorted with the other blended draws by `sortDistance` -- lit by this frame's lights (lit), or as they are
    // (unlit; additive: light added). They cast no shadow.
    struct sSpriteVertex { glm::vec3 m_v3Pos; glm::vec2 m_v2Uv; glm::vec4 m_v4Color; };
    struct sSprites {
        const sSpriteVertex* m_pVerts = nullptr;
        uint32_t m_uVertexCount = 0;
        const uint16_t* m_pIdx = nullptr;
        uint32_t m_uIndexCount = 0;
        uint16_t m_u16Texture = UINT16_MAX;            // a bgfx texture handle index; UINT16_MAX: none (the colour alone)
        bool m_bLinear = false;                        // sampled linear, else point (pixel art)
        bool m_bLit = true, m_bAdditive = false;
        glm::vec3 m_v3Normal{0.0f, 0.0f, 1.0f};        // the sprites' plane, facing the camera
        glm::vec3 m_v3Emissive{0.0f};                  // lit: its own light (x its texture), so it reads in the dark
        float m_fSortDistance = 0.0f;                  // metres from the eye: farther drawn first
        // In the fog (Frame's fog): 0 like the floor (greyed once seen, gone where never seen: a door, a stair's
        // sign), 1 only in sight (fades out with the distance, even on a tile seen before: a monster, an item).
        int m_iFogKind = 0;
    };
    void f_DrawSprites(const sSprites& l_oS);
    // See-through (Frame m_v4SeeThrough): f_Draw leaves out a model's pixels inside the cone to the point; this draws only
    // them, blended at m_fSeeThroughAlpha, after everything (the hero included), no shadows, no depth written. Call it
    // after f_Draw for the models whose parts may hide the point (the walking floor's walls).
    void f_DrawSeeThrough(sGpuModel& l_oGpu, const gltf::cPose& l_oPose, const glm::mat4& l_mat4Placement = glm::mat4(1.0f));
    const sStats& f_Stats() const { return m_oStats; }
    // The size the colour views drew at this frame (the screen's, or Frame m_uTargetW x m_uTargetH).
    void f_DrawSize(uint32_t& l_uW, uint32_t& l_uH) const;

private:
    void f_SubmitPrimitive(sGpuModel& l_oGpu, const gltf::sPrimitive& l_oP, const gltf::sMaterial& l_oMat, const std::function<bool(int)>& l_fnGeometry,
                         bgfx::ProgramHandle l_oColourProg, bgfx::ProgramHandle l_oShadowProg, const glm::mat4& l_mat4SortBase, bool l_bMirrored,
                         bool l_bCastShadows, bool l_bSkinned, float l_fSortDistance = -1.0f);
    struct sImpl;
    std::unique_ptr<sImpl> m_upImpl;
    sStats m_oStats;
};

}  // namespace toms::next
