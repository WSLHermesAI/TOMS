// game_walk3d.cpp -- walking a floor in 3D (docs/gameplay/24_STAGE_3D.md). The host makes the floor's model from its
// tile map when the floor is entered (its walls and ground: floor_mesh.h) and draws it with the battle stage's renderer
// and a camera tilted down on the hero; the game draws the map's objects as before, each in its own world group
// standing on its tile (the battle's fighters' way, docs/gameplay/21 §4.3), and the ground's marks (stairs, padlocks,
// the walk target) lying on the floor. One tile is one metre: x its column, z its row, y up. There is no 2D map: while
// the floor's model loads, the screen shows a turning circle (f_DrawLoadingCircle).
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "game_internal.h"
#include "map_objects.h"
#include "fog_seen.h"       // the floor's fog: its seen tiles (docs/gameplay/28_STAGE_FOG.md)
#include "perf.h"           // toms::perf: the counters (F4)
#include "view_cull.h"      // what a frame leaves out: outside the view, past the fog (docs/gameplay/24 §8)

#include <functional>
#include <glm/gtc/matrix_transform.hpp>

using namespace toms::game_detail;

// stage3d.json's values, read once (m_oS3): what the walking scene used to look up in the json every frame, per sprite.
void cGame::f_LoadStage3DView() {
    m_oS3 = sStage3DView{};
    m_strWalk3DStageFor.clear();   // (the floor's row is made again)
    if (!m_jStage3D.is_object()) return;
    const nlohmann::json& l_jJ = m_jStage3D;
    auto l_fnObj = [](const nlohmann::json& l_jIn, const char* l_pszKey) {
        const auto l_oIt = l_jIn.find(l_pszKey);
        return l_oIt != l_jIn.end() && l_oIt->is_object() ? *l_oIt : nlohmann::json::object();
    };
    auto l_fnColor = [](const nlohmann::json& l_jIn, const char* l_pszKey, glm::vec3& l_v3Out) {
        const auto l_oIt = l_jIn.find(l_pszKey);
        if (l_oIt == l_jIn.end() || !l_oIt->is_array() || l_oIt->size() < 3) return false;
        for (int l_iC = 0; l_iC < 3; l_iC++) if (!(*l_oIt)[(size_t)l_iC].is_number()) return false;
        l_v3Out = glm::vec3((*l_oIt)[0].get<float>(), (*l_oIt)[1].get<float>(), (*l_oIt)[2].get<float>());
        return true;
    };
    auto l_fnHeights = [](const nlohmann::json& l_jH, std::map<std::string, float>& l_mapOut) {
        if (!l_jH.is_object()) return;
        for (auto l_oIt = l_jH.begin(); l_oIt != l_jH.end(); ++l_oIt) if (l_oIt->is_number()) l_mapOut[l_oIt.key()] = l_oIt->get<float>();
    };
    m_oS3.m_fWallHeight = l_jJ.value(toms::field::g_pszWallHeight, 1.0f);
    m_oS3.m_fGroundRepeat = l_jJ.value(toms::field::g_pszGroundRepeat, 2.0f);
    m_oS3.m_fStairShade = l_jJ.value(toms::field::g_pszStairShade, 0.5f);
    m_oS3.m_iLoadingDelayMs = l_jJ.value(toms::field::g_pszLoadingDelayMs, 250);
    const auto l_oItScales = l_jJ.find(toms::field::g_pszViewScales);
    if (l_oItScales != l_jJ.end() && l_oItScales->is_array())
        for (const auto& l_jS : *l_oItScales) if (l_jS.is_number()) m_oS3.m_vViewScales.push_back(l_jS.get<float>());
    m_oS3.m_strShadow = l_jJ.value(toms::field::g_pszShadow, std::string());
    const nlohmann::json l_jSp = l_fnObj(l_jJ, toms::field::g_pszSprites);
    m_oS3.m_fSpriteShadow = l_jSp.value(toms::field::g_pszShadow, 0.3f);
    m_oS3.m_fSpriteGlow = l_jSp.value(toms::field::g_pszGlow, 0.5f);
    m_oS3.m_fSpriteLean = l_jSp.value(toms::field::g_pszLean, 20.0f);
    m_oS3.m_bPaintedHero = l_jSp.value(toms::field::g_pszPaintedHero, false);
    m_oS3.m_fPaintedHeroHeight = l_jSp.value(toms::field::g_pszPaintedHeroHeight, 1.6f);
    const nlohmann::json l_jH = l_fnObj(l_jSp, toms::field::g_pszHeights);
    l_fnHeights(l_jH, m_oS3.m_mapHeights);
    m_oS3.m_fHeightOther = l_jH.value(toms::field::g_pszOther, 1.0f);
    const nlohmann::json l_jCam = l_fnObj(l_jJ, toms::field::g_pszCamera);
    m_oS3.m_fCamPitch = l_jCam.value(toms::field::g_pszPitch, 55.0f);
    m_oS3.m_fCamDistance = l_jCam.value(toms::field::g_pszDistance, 11.0f);
    m_oS3.m_fCamFov = l_jCam.value(toms::field::g_pszFov, 38.0f);
    m_oS3.m_fCamFollow = l_jCam.value(toms::field::g_pszFollow, 7.0f);
    m_oS3.m_fCamLookAhead = l_jCam.value(toms::field::g_pszLookAhead, 0.0f);
    const nlohmann::json l_jL = l_fnObj(l_jJ, toms::field::g_pszStairLights);
    m_oS3.m_bStairLightsOff = l_jL.value(toms::field::g_pszOff, false);
    l_fnColor(l_jL, toms::stair_dir::g_pszUp, m_oS3.m_v3StairUp);
    l_fnColor(l_jL, toms::stair_dir::g_pszDown, m_oS3.m_v3StairDown);
    m_oS3.m_fStairLightIntensity = l_jL.value(toms::field::g_pszIntensity, 6.0f);
    m_oS3.m_fStairLightRange = l_jL.value(toms::field::g_pszRange, 3.0f);
    const nlohmann::json l_jSign = l_fnObj(l_jJ, toms::field::g_pszStairSign);
    m_oS3.m_fStairSignSize = l_jSign.value(toms::field::g_pszSize, 1.0f);
    m_oS3.m_fStairSignSpeed = l_jSign.value(toms::field::g_pszSpeed, 0.8f);
    const nlohmann::json l_jFp = l_fnObj(l_jJ, toms::field::g_pszFirstPerson);
    m_oS3.m_fFpWallHeight = std::max(0.5f, l_jFp.value(toms::field::g_pszWallHeight, 2.0f));
    m_oS3.m_fFpFollow = l_jFp.value(toms::field::g_pszFollow, 12.0f);
    m_oS3.m_fFpTurn = l_jFp.value(toms::field::g_pszTurn, 12.0f);
    m_oS3.m_fFpSeeThroughAlpha = std::clamp(l_jFp.value(toms::field::g_pszSeeThroughAlpha, 0.5f), 0.0f, 1.0f);
    m_oS3.m_bFpDefault = l_jFp.value(toms::field::g_pszDefault, false);
    const nlohmann::json l_jCull = l_fnObj(l_jJ, toms::field::g_pszCull);
    m_oS3.m_bCullView = l_jCull.value(toms::field::g_pszView, true);
    m_oS3.m_bCullFog = l_jCull.value(toms::field::g_pszFog, true);
    m_oS3.m_bInstancedWalls = l_jCull.value(toms::field::g_pszInstancedWalls, false);
    const nlohmann::json l_jMm = l_fnObj(l_jJ, toms::field::g_pszMiniMap);
    m_oS3.m_bMiniMapOn = l_jMm.value(toms::field::g_pszOn, true);
    m_oS3.m_iMiniMapRadius = std::clamp(l_jMm.value(toms::field::g_pszRadius, 5), 1, 30);
    m_oS3.m_fMiniMapSize = std::max(40.0f, l_jMm.value(toms::field::g_pszSize, 200.0f));
    m_oS3.m_fMiniMapX = l_jMm.value(toms::field::g_pszX, 16.0f);
    m_oS3.m_fMiniMapY = l_jMm.value(toms::field::g_pszY, 120.0f);
    m_oS3.m_fMiniMapAlpha = std::clamp(l_jMm.value(toms::field::g_pszAlpha, 0.85f), 0.0f, 1.0f);
    l_fnColor(l_jMm, toms::field::g_pszWalkedColor, m_oS3.m_v3MiniMapWalked);
    m_oS3.m_fFpPadSize = std::max(24.0f, l_fnObj(l_jFp, toms::field::g_pszPad).value(toms::field::g_pszSize, 64.0f));
    m_oS3.m_fFpPadPhoneSize = std::max(24.0f, l_fnObj(l_jFp, toms::field::g_pszPad).value(toms::field::g_pszPhoneSize, 120.0f));   // (a finger's size on a phone)
    l_fnHeights(l_fnObj(l_jFp, toms::field::g_pszHeights), m_oS3.m_mapFpHeights);
    const auto l_oItCams = l_jFp.find(toms::field::g_pszCameras);
    m_oS3.m_iFpCameraCount = l_oItCams != l_jFp.end() && l_oItCams->is_array() ? (int)l_oItCams->size() : 0;
    m_oS3.m_strDefaultLook = l_jJ.value(toms::field::g_pszDefaultLook, std::string("castle"));
    const nlohmann::json l_jLooks = l_fnObj(l_jJ, toms::field::g_pszLooks);
    for (auto l_oIt = l_jLooks.begin(); l_oIt != l_jLooks.end(); ++l_oIt) {
        m_oS3.m_mapLooks[l_oIt.key()] = l_oIt->is_object() ? *l_oIt : nlohmann::json::object();
        glm::vec3 l_v3C(0.0f);
        if (l_oIt->is_object() && l_fnColor(*l_oIt, toms::field::g_pszFogColor, l_v3C)) m_oS3.m_mapFogColors[l_oIt.key()] = l_v3C;
    }
}

const nlohmann::json& cGame::f_Walk3DStage() const {
    static const nlohmann::json l_jNone;
    if (!m_jStage3D.is_object() || m_oSt.m_iWidth <= 0 || m_oSt.m_iHeight <= 0) return l_jNone;
    if (m_bMainOpen) return l_jNone;   // the main screen: outside the tower, no floor (docs/gameplay/27 §6)
    if (m_oGate.m_bOn) return l_jNone;   // the web: its look's textures still on their way (docs/engine/26 §4.2)
    // the look: the floor's theme where data/stage3d.json has it (its painted textures, its light), else the default
    const std::string l_strLook = f_LookOf(m_oSt);
    // the walls and the stairs only (a door or a monster's tile is ground): a door opening does not make the floor again
    std::string l_strWalls;
    l_strWalls.reserve((size_t)(m_oSt.m_iWidth * m_oSt.m_iHeight));
    for (int l_iY = 0; l_iY < m_oSt.m_iHeight; l_iY++)
        for (int l_iX = 0; l_iX < m_oSt.m_iWidth; l_iX++) {
            const char l_cC = m_oSt.f_At(l_iX, l_iY);
            l_strWalls += l_cC == '#' || l_cC == 'U' || l_cC == 'D' ? l_cC : '.';   // walls, and the stairs' steps
        }
    // what the row is made of: the same as the last frame's, the same row (no json made, no text)
    const std::string l_strFor = m_oSt.m_strId + '|' + std::to_string(m_oSt.m_iWidth) + '|' + l_strLook + '|' + (m_bFirstPerson ? '1' : '0') + (m_oS3.m_bInstancedWalls ? 'i' : 'm') + '|' + l_strWalls;
    if (l_strFor == m_strWalk3DStageFor) return m_jWalk3DStage;
    const auto l_itLook = m_oS3.m_mapLooks.find(l_strLook);
    nlohmann::json l_jRow = l_itLook != m_oS3.m_mapLooks.end() ? l_itLook->second : nlohmann::json::object();
    nlohmann::json l_jWalls = nlohmann::json::array();
    for (int l_iY = 0; l_iY < m_oSt.m_iHeight; l_iY++) l_jWalls.push_back(l_strWalls.substr((size_t)(l_iY * m_oSt.m_iWidth), (size_t)m_oSt.m_iWidth));
    // the floor as a prop: its walls cast the sun's shadows (a "ground" casts none)
    const float l_fWallH = f_Walk3DWallHeight();
    nlohmann::json l_jFloor = {{toms::field::g_pszWalls, l_jWalls}, {toms::field::g_pszLook, l_strLook}, {toms::field::g_pszWallHeight, l_fWallH},
                               {toms::field::g_pszGroundRepeat, m_oS3.m_fGroundRepeat}, {toms::field::g_pszStairShade, m_oS3.m_fStairShade}};
    if (m_oS3.m_bInstancedWalls) l_jFloor[toms::field::g_pszInstancedWalls] = true;   // (docs/gameplay/24 §8.2)
    l_jRow[toms::field::g_pszProps] = nlohmann::json::array({{{toms::field::g_pszFloor, l_jFloor}, {toms::field::g_pszAt, {0, 0, 0}}}});
    if (!m_oS3.m_strShadow.empty() && m_oS3.m_fSpriteShadow > 0.0f) l_jRow[toms::field::g_pszShadow] = m_oS3.m_strShadow;
    l_jRow[toms::field::g_pszSprites] = {{toms::field::g_pszGlow, m_oS3.m_fSpriteGlow}};
    l_jRow[toms::field::g_pszShadowBounds] = {{-1.0f, -1.2f * l_fWallH, -1.0f}, {m_oSt.m_iWidth + 1.0f, l_fWallH + 1.0f, m_oSt.m_iHeight + 1.0f}};   // (down: the stairs' pits)
    m_jWalk3DStage = std::move(l_jRow);
    m_strWalk3DStageKey = m_jWalk3DStage.dump();
    m_strWalk3DStageFor = l_strFor;
    return m_jWalk3DStage;
}

const std::string& cGame::f_Walk3DStageKey() const {
    static const std::string l_strNone;
    return f_Walk3DStage().is_null() ? l_strNone : m_strWalk3DStageKey;
}

void cGame::f_CycleViewScale() {
    std::vector<float> l_vScales = m_oS3.m_vViewScales;
    if (l_vScales.empty()) l_vScales = {1.0f, 1.5f, 2.0f, 3.0f};
    std::sort(l_vScales.begin(), l_vScales.end());
    float l_fNext = l_vScales.front();
    for (float l_fS : l_vScales) if (l_fS > m_oSettings.m_fViewScale + 0.001f) { l_fNext = l_fS; break; }
    m_oSettings.m_fViewScale = l_fNext;
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
}

void cGame::f_CycleGfx(int l_iOption) {
    if (l_iOption < 0 || l_iOption >= toms::gfx::g_iCount) return;
    int& l_iChosen = m_oSettings.m_arrGfx[(size_t)l_iOption];
    l_iChosen = toms::gfx::f_Next(l_iOption, l_iChosen);
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
}

std::string cGame::f_GfxRowText(int l_iOption) const {
    using namespace toms::gfx;
    if (l_iOption < 0 || l_iOption >= g_iCount) return std::string();
    const toms::cLocale& l_oL = m_oLocale;
    // a choice's words: 3D resolution 0 = the screen's, else its height; frame rate 0 = the screen's
    auto l_fnValue = [&](int l_iC) -> std::string {
        switch (l_iOption) {
            case g_iRes3D: return l_iC == 0 ? l_oL.f_Tr(toms::text::g_pszSettingsGfxScreen) : std::to_string(g_arrRes3D[l_iC]);
            case g_iLighting: return l_oL.f_Tr(l_iC == 0 ? toms::text::g_pszSettingsGfxFull : toms::text::g_pszSettingsGfxSimple);
            case g_iStairLights: return g_arrStairLights[l_iC] == 0 ? l_oL.f_Tr(toms::text::g_pszSettingsGfxNone) : std::to_string(g_arrStairLights[l_iC]);
            case g_iFrameRate: return l_iC == 0 ? l_oL.f_Tr(toms::text::g_pszSettingsGfxScreen) : std::to_string(g_arrFrameRate[l_iC]);
            case g_iFog: return l_oL.f_Tr(l_iC == 0 ? toms::text::g_pszSettingsGfxSmooth : toms::text::g_pszSettingsGfxSimple);
            case g_iShadows: return l_oL.f_Tr(l_iC == 0 ? toms::text::g_pszSystemOn : toms::text::g_pszSystemOff);
            default: return std::string();
        }
    };
    static const char* const l_arrLabels[g_iCount] = {toms::text::g_pszSettingsGfxRes3d, toms::text::g_pszSettingsGfxLighting,
                                                      toms::text::g_pszSettingsGfxStairLights, toms::text::g_pszSettingsGfxFrameRate,
                                                      toms::text::g_pszSettingsGfxFog, toms::text::g_pszSettingsGfxShadows};
    const int l_iChosen = m_oSettings.m_arrGfx[(size_t)l_iOption];
    const std::string l_strValue = l_iChosen >= 0 ? l_fnValue(l_iChosen)
        : f_TrParam(l_oL.f_Tr(toms::text::g_pszSettingsGfxAuto), toms::field::g_pszX, l_fnValue(f_Choice(l_iOption, -1, m_bPhone)));
    return f_TrParam(l_oL.f_Tr(l_arrLabels[l_iOption]), toms::field::g_pszX, l_strValue);
}

void cGame::f_SetSceneLoading(bool l_bLoading, int l_iDtMs) {
    if (!l_bLoading) { m_iSceneLoadingMs = -1; return; }
    m_iSceneLoadingMs = std::max(0, m_iSceneLoadingMs) + std::max(0, l_iDtMs);
}

// A scene that takes a while to come (the floor's or the battle's 3D stage loading): after a short moment (a quick load
// shows nothing), twelve dots in a circle at the middle of the screen, the bright one going round, fading in.
void cGame::f_DrawLoadingCircle() {
    const int l_iDelayMs = m_oS3.m_iLoadingDelayMs;
    if (m_iSceneLoadingMs < l_iDelayMs || !m_pRen) return;
    m_pRen->f_SetNode(NODE_STAGE);
    const float l_fFade = std::min(1.0f, (float)(m_iSceneLoadingMs - l_iDelayMs) / 300.0f);
    const float l_fCx = (float)m_pRen->f_Width() * 0.5f, l_fCy = (float)m_pRen->f_Height() * 0.5f;
    const float l_fR = 28.0f, l_fDot = 9.0f;
    const float l_fTurn = (float)std::fmod((double)m_iSceneLoadingMs / 1000.0, 1.0);   // one turn a second
    for (int l_iI = 0; l_iI < 12; l_iI++) {
        const float l_fA = (float)l_iI / 12.0f * 6.2831853f - 1.5707963f;
        // how far behind the bright dot this one is (0 = it): the tail fades
        const float l_fBehind = std::fmod(l_fTurn * 12.0f - (float)l_iI + 12.0f, 12.0f) / 12.0f;
        const float l_fLight = 0.25f + 0.75f * (1.0f - l_fBehind) * (1.0f - l_fBehind);
        sQuad l_oQ;
        l_oQ.m_arrRect[0] = l_fCx + std::cos(l_fA) * l_fR - l_fDot * 0.5f;
        l_oQ.m_arrRect[1] = l_fCy + std::sin(l_fA) * l_fR - l_fDot * 0.5f;
        l_oQ.m_arrRect[2] = l_fDot;
        l_oQ.m_arrRect[3] = l_fDot;
        l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1;
        l_oQ.m_bSolid = true;
        l_oQ.m_arrTint[0] = 1.0f; l_oQ.m_arrTint[1] = 0.88f; l_oQ.m_arrTint[2] = 0.55f; l_oQ.m_arrTint[3] = l_fLight * l_fFade;
        m_pRen->f_DrawSprite(l_oQ);
    }
}

glm::vec2 cGame::f_Walk3DToDesign(const glm::vec3& l_v3P, bool& l_bOk) const {
    l_bOk = false;
    if (!m_pRen || m_v2Walk3DDevice.x <= 0.0f || m_v4Walk3DDesign.z <= 0.0f || m_v4Walk3DDesign.w <= 0.0f) return glm::vec2(0.0f);
    const glm::vec4 l_v4C = m_mat4Walk3DViewProj * glm::vec4(l_v3P, 1.0f);
    if (l_v4C.w <= 1e-4f) return glm::vec2(0.0f);
    l_bOk = true;
    const glm::vec2 l_v2Dev((l_v4C.x / l_v4C.w * 0.5f + 0.5f) * m_v2Walk3DDevice.x, (0.5f - l_v4C.y / l_v4C.w * 0.5f) * m_v2Walk3DDevice.y);
    return glm::vec2((l_v2Dev.x - m_v4Walk3DDesign.x) / m_v4Walk3DDesign.z * (float)m_pRen->f_Width(),
                     (l_v2Dev.y - m_v4Walk3DDesign.y) / m_v4Walk3DDesign.w * (float)m_pRen->f_Height());
}

// W38 off the screen: a stair that just opened and is not in view gets a gold badge at the screen's edge, its arrow
// pointing the way to it (on the screen, over the 3D floor).
void cGame::f_DrawWalk3DStairPointer() {
    const float l_fW = (float)m_pRen->f_Width(), l_fH = (float)m_pRen->f_Height(), l_fU = 3.0f, l_fM = 40.0f;
    auto l_fnSolid = [&](float l_fX, float l_fY, float l_fSw, float l_fSh, float l_fR, float l_fG, float l_fB, float l_fA) {
        sQuad l_oQ; l_oQ.m_arrRect[0] = l_fX; l_oQ.m_arrRect[1] = l_fY; l_oQ.m_arrRect[2] = l_fSw; l_oQ.m_arrRect[3] = l_fSh;
        l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1; l_oQ.m_bSolid = true;
        l_oQ.m_arrTint[0] = l_fR; l_oQ.m_arrTint[1] = l_fG; l_oQ.m_arrTint[2] = l_fB; l_oQ.m_arrTint[3] = l_fA;
        m_pRen->f_DrawSprite(l_oQ);
    };
    for (const toms::sStairLink& l_oS : m_oSt.m_vStairs) {
        if (!f_StairJustOpened(m_oSt.m_strId, l_oS) || l_oS.m_iX < 0) continue;
        bool l_bOk = false;
        const glm::vec2 l_v2P = f_Walk3DToDesign(glm::vec3(l_oS.m_iX + 0.5f, 0.0f, l_oS.m_iY + 0.5f), l_bOk);
        if (l_bOk && l_v2P.x >= 0.0f && l_v2P.x <= l_fW && l_v2P.y >= 0.0f && l_v2P.y <= l_fH) continue;   // in view: its own arrow
        const glm::vec2 l_v2C(l_fW * 0.5f, l_fH * 0.5f);
        const glm::vec2 l_v2D = l_bOk ? l_v2P - l_v2C : glm::vec2(0.0f, -1.0f);
        if (glm::length(l_v2D) < 1e-3f) continue;
        // the badge on the screen's edge (a margin in), toward the stair
        const float l_fK = std::min((l_fW * 0.5f - l_fM) / std::max(1e-3f, std::fabs(l_v2D.x)), (l_fH * 0.5f - l_fM) / std::max(1e-3f, std::fabs(l_v2D.y)));
        const glm::vec2 l_v2B = l_v2C + l_v2D * l_fK;
        const bool l_bHoriz = std::fabs(l_v2D.x) * l_fH >= std::fabs(l_v2D.y) * l_fW;
        const int l_iSign = l_bHoriz ? (l_v2D.x > 0 ? 1 : -1) : (l_v2D.y > 0 ? 1 : -1);
        const float l_fBx = l_v2B.x - 8 * l_fU, l_fBy = l_v2B.y - 8 * l_fU;
        const float l_fPulse = 0.75f + 0.25f * std::sin((float)std::fmod(m_dIdleClockMs, 800.0) / 800.0f * 6.2831853f);
        l_fnSolid(l_fBx + 2 * l_fU, l_fBy + 2 * l_fU, 12 * l_fU, 12 * l_fU, 0.20f, 0.16f, 0.08f, 0.9f);   // badge outline
        l_fnSolid(l_fBx + 3 * l_fU, l_fBy + 3 * l_fU, 10 * l_fU, 10 * l_fU, 1.0f, 0.85f, 0.3f, l_fPulse);   // badge
        for (int l_iR = 0; l_iR < 4; l_iR++) {   // the arrow head
            const float l_fLen = (7.0f - 2.0f * l_iR) * l_fU, l_fOff = (l_iSign > 0 ? 9.0f + l_iR : 6.0f - l_iR) * l_fU;
            if (l_bHoriz) l_fnSolid(l_fBx + l_fOff, l_fBy + 8 * l_fU - l_fLen * 0.5f, l_fU, l_fLen, 0.20f, 0.16f, 0.08f, 1.0f);
            else l_fnSolid(l_fBx + 8 * l_fU - l_fLen * 0.5f, l_fBy + l_fOff, l_fLen, l_fU, 0.20f, 0.16f, 0.08f, 1.0f);
        }
        if (l_bHoriz) l_fnSolid(l_fBx + (l_iSign > 0 ? 4 : 10) * l_fU, l_fBy + 7.5f * l_fU, 5 * l_fU, l_fU, 0.20f, 0.16f, 0.08f, 1.0f);   // the shaft
        else l_fnSolid(l_fBx + 7.5f * l_fU, l_fBy + (l_iSign > 0 ? 4 : 10) * l_fU, l_fU, 5 * l_fU, 0.20f, 0.16f, 0.08f, 1.0f);
    }
}

bool cGame::f_WalkSceneShown() const {
    if (m_oTitle.f_IsOpen() || f_EndingActive() || f_StoreModal()) return false;
    if ((m_iHideMask & 1) == 0 && (m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_iResultPauseMs > 0)) return false;
    if ((m_iHideMask & 2) == 0 && m_bInDialogue) return false;
    return true;
}

cGame::sWalk3DCamera cGame::f_Walk3DCamera(float l_fDtSeconds) {
    if (m_iFpPadLitMs > 0) m_iFpPadLitMs = std::max(0, m_iFpPadLitMs - (int)(l_fDtSeconds * 1000.0f));
    if (m_iMiniMapLitMs > 0) m_iMiniMapLitMs = std::max(0, m_iMiniMapLitMs - (int)(l_fDtSeconds * 1000.0f));
    if (m_bFirstPerson) {   // at his eyes, facing his way; easing after a step and a turn (docs/gameplay/29)
        const glm::vec2 l_v2Hero(m_oPl.m_iX + 0.5f, m_oPl.m_iY + 0.5f);
        const float l_fDt = std::clamp(l_fDtSeconds, 0.0f, 0.25f);
        // how far back: as set, but never into a wall behind him (the tiles behind, one by one, while the eye is under the
        // walls' top); 0.4 m is the most a wall right behind him leaves
        float l_fBackMax = std::max(0.0f, m_oFpCam.m_fBack);
        // (the hero shown with see-through walls: the camera keeps its place behind him, a wall there drawn half, so he is
        // never hidden by a wall right behind him, as on F01's first tile; the owner, 2026-12-05)
        if (!(m_bFpShowHero && m_bFpSeeThrough) && m_oFpCam.m_fEye < f_Walk3DWallHeight() + 0.05f) {
            static const int l_arrFx[4] = {0, 1, 0, -1}, l_arrFy[4] = {-1, 0, 1, 0};
            float l_fFree = 0.4f;
            for (int l_iK = 1; l_iK <= 4 && l_fFree < l_fBackMax; l_iK++) {
                const int l_iX = m_oPl.m_iX - l_arrFx[m_iFpFacing] * l_iK, l_iY = m_oPl.m_iY - l_arrFy[m_iFpFacing] * l_iK;
                if (l_iX < 0 || l_iY < 0 || l_iX >= m_oSt.m_iWidth || l_iY >= m_oSt.m_iHeight || m_oSt.f_At(l_iX, l_iY) == '#') break;
                l_fFree += 1.0f;
            }
            l_fBackMax = std::min(l_fBackMax, l_fFree);
        }
        if (m_strFpFloor != m_oSt.m_strId) {   // a new floor (or the view just switched): straight there
            m_strFpFloor = m_oSt.m_strId;
            m_v2FpPos = l_v2Hero;
            m_fFpYaw = m_fFpYawTarget;
            m_fFpBackNow = l_fBackMax;
        } else {
            m_fFpBackNow += (l_fBackMax - m_fFpBackNow) * (1.0f - std::exp(-std::max(0.1f, m_oS3.m_fFpFollow) * l_fDt));
            m_v2FpPos += (l_v2Hero - m_v2FpPos) * (1.0f - std::exp(-std::max(0.1f, m_oS3.m_fFpFollow) * l_fDt));
            m_fFpYaw += (m_fFpYawTarget - m_fFpYaw) * (1.0f - std::exp(-std::max(0.1f, m_oS3.m_fFpTurn) * l_fDt));
        }
        const float l_fYaw = glm::radians(m_fFpYaw);
        const glm::vec3 l_v3Dir(std::sin(l_fYaw), 0.0f, -std::cos(l_fYaw));   // 0 north (-z), 90 east (+x)
        sWalk3DCamera l_oC;
        // behind the hero's tile middle and up (f_LoadFpCamera, F1 > View), looking down a little, so the tiles ahead show
        l_oC.m_v3Eye = glm::vec3(m_v2FpPos.x, std::max(0.2f, m_oFpCam.m_fEye), m_v2FpPos.y) - l_v3Dir * m_fFpBackNow;
        const float l_fPitch = glm::radians(std::clamp(m_oFpCam.m_fPitch, -30.0f, 80.0f));
        l_oC.m_v3Look = l_oC.m_v3Eye + l_v3Dir * std::cos(l_fPitch) - glm::vec3(0.0f, std::sin(l_fPitch), 0.0f);
        l_oC.m_fFovYDeg = std::clamp(m_oFpCam.m_fFov, 20.0f, 110.0f);
        {   // where it is going: at his tile, facing his way, as far back as it may be (§8.2)
            const float l_fYawT = glm::radians(m_fFpYawTarget);
            const glm::vec3 l_v3DirT(std::sin(l_fYawT), 0.0f, -std::cos(l_fYawT));
            l_oC.m_v3EyeTarget = glm::vec3(l_v2Hero.x, std::max(0.2f, m_oFpCam.m_fEye), l_v2Hero.y) - l_v3DirT * l_fBackMax;
            l_oC.m_v3LookTarget = l_oC.m_v3EyeTarget + l_v3DirT * std::cos(l_fPitch) - glm::vec3(0.0f, std::sin(l_fPitch), 0.0f);
            l_oC.m_u64PoseKey = f_Walk3DPoseKey(1, (int)std::lround(m_fFpYawTarget), l_fBackMax, m_oFpCam.m_fEye + m_oFpCam.m_fPitch * 7.0f + l_oC.m_fFovYDeg * 131.0f);
        }
        // the owner, 2026-12-02: "if [the] camera change[s] height or back … [and a] wall block[s] the vision to see the
        // character, make [the] wall half transparent": walls near the line from the eye to his middle, drawn half
        if (m_bFpSeeThrough && m_bFpShowHero && m_fFpBackNow >= 0.8f) {
            const glm::vec3 l_v3Hero(m_v2FpPos.x + l_v3Dir.x * m_oFpCam.m_fHeroAhead, std::max(0.1f, m_oFpCam.m_fHeroHeight) * 0.5f,
                                     m_v2FpPos.y + l_v3Dir.z * m_oFpCam.m_fHeroAhead);
            // (seeThroughSize: the owner, 2026-12-02, "make [it] bigger 2x")
            l_oC.m_v4SeeThrough = glm::vec4(l_v3Hero, std::max(0.45f, m_oFpCam.m_fHeroHeight * 0.65f) * std::max(0.1f, m_oFpCam.m_fSeeThroughSize));
            l_oC.m_fSeeThroughAlpha = m_oS3.m_fFpSeeThroughAlpha;   // (the owner, 2026-12-02: "set alpha to 0.5")
        }
        return l_oC;
    }
    const glm::vec3 l_v3Target(m_oPl.m_iX + 0.5f, 0.6f, m_oPl.m_iY + 0.5f - m_oS3.m_fCamLookAhead);
    if (m_strWalk3DFloor != m_oSt.m_strId) {   // a new floor: straight on the hero
        m_strWalk3DFloor = m_oSt.m_strId;
        m_v3Walk3DLook = l_v3Target;
    } else {
        const float l_fK = 1.0f - std::exp(-std::max(0.1f, m_oS3.m_fCamFollow) * std::clamp(l_fDtSeconds, 0.0f, 0.25f));
        m_v3Walk3DLook += (l_v3Target - m_v3Walk3DLook) * l_fK;
    }
    const float l_fPitch = glm::radians(std::clamp(m_oS3.m_fCamPitch, 10.0f, 89.0f));
    // Settings > View size: further back, more of the floor (x1.5 about 18 tiles across, x2 about 24, x3 about 36)
    const float l_fDist = std::max(2.0f, m_oS3.m_fCamDistance) * std::clamp(f_ViewScale(), 0.5f, 4.0f);
    sWalk3DCamera l_oC;
    l_oC.m_v3Look = m_v3Walk3DLook;
    const glm::vec3 l_v3Back(0.0f, std::sin(l_fPitch) * l_fDist, std::cos(l_fPitch) * l_fDist);
    l_oC.m_v3Eye = m_v3Walk3DLook + l_v3Back;   // south of him, looking north
    l_oC.m_fFovYDeg = m_oS3.m_fCamFov;
    l_oC.m_v3LookTarget = l_v3Target;   // (where it is going, §8.2)
    l_oC.m_v3EyeTarget = l_v3Target + l_v3Back;
    l_oC.m_u64PoseKey = f_Walk3DPoseKey(2, 0, l_fDist, m_oS3.m_fCamPitch + l_oC.m_fFovYDeg * 131.0f);
    return l_oC;
}

// The camera's key (§8.2): the floor, the hero's tile, the view (1 first person, 2 from above), its turn and its numbers.
uint64_t cGame::f_Walk3DPoseKey(int l_iView, int l_iTurn, float l_fA, float l_fB) const {
    uint64_t l_u64H = 1469598103934665603ull;   // FNV-1a over the parts
    auto l_fnMix = [&](uint64_t l_u64V) { for (int l_iK = 0; l_iK < 8; l_iK++) { l_u64H ^= (l_u64V >> (l_iK * 8)) & 0xffu; l_u64H *= 1099511628211ull; } };
    for (char l_cC : m_oSt.m_strId) l_fnMix((uint64_t)(unsigned char)l_cC);
    l_fnMix((uint64_t)(uint32_t)m_oPl.m_iX);
    l_fnMix((uint64_t)(uint32_t)m_oPl.m_iY);
    l_fnMix((uint64_t)(uint32_t)l_iView);
    l_fnMix((uint64_t)(uint32_t)l_iTurn);
    l_fnMix((uint64_t)(int64_t)std::lround(l_fA * 1000.0f));
    l_fnMix((uint64_t)(int64_t)std::lround(l_fB * 1000.0f));
    return l_u64H | 1u;   // (never 0: the stage's "not culled yet")
}

void cGame::f_SetWalk3DView(bool l_bOn, const glm::mat4& l_mat4ViewProj, const glm::vec2& l_v2Device, const glm::vec4& l_v4DesignInDevice) {
    m_bWalk3DOn = l_bOn && m_pRen && m_pRen->f_SupportsWorld();
    if (!m_bWalk3DOn) return;
    m_mat4Walk3DViewProj = l_mat4ViewProj;
    m_v2Walk3DDevice = l_v2Device;
    m_v4Walk3DDesign = l_v4DesignInDevice;
}

std::vector<glm::vec4> cGame::f_Walk3DShadows() const {
    std::vector<glm::vec4> l_vOut;
    const float l_fR = m_jStage3D.is_object() ? m_oS3.m_fSpriteShadow : 0.0f;
    if (l_fR <= 0.0f) return l_vOut;
    if (!m_bFirstPerson) l_vOut.push_back(glm::vec4(m_oPl.m_iX + 0.5f, 0.0f, m_oPl.m_iY + 0.55f, l_fR));
    else if (m_bFpShowHero && m_fFpBackNow >= 0.8f) {   // (first person: where he is drawn)
        const float l_fYaw = glm::radians(m_fFpYaw);
        l_vOut.push_back(glm::vec4(m_v2FpPos.x + std::sin(l_fYaw) * m_oFpCam.m_fHeroAhead, 0.0f, m_v2FpPos.y - std::cos(l_fYaw) * m_oFpCam.m_fHeroAhead,
                                   l_fR * std::max(0.3f, m_oFpCam.m_fHeroHeight / 1.6f)));
    }
    for (const sEntity& l_oE : m_oSt.m_vEntities) {
        if (l_oE.m_bConsumed) continue;
        const std::string l_strK = l_oE.m_strKind.substr(0, l_oE.m_strKind.find(':'));
        if (l_strK != "monster" && l_strK != "npc") continue;
        // in the fog: no disc for what cannot be seen (it would show where a monster stands)
        if (f_FogSight(l_oE.m_iX + l_oE.m_oFp.m_iW * 0.5f, l_oE.m_iY + l_oE.m_oFp.m_iH * 0.5f) <= 0.0f) continue;
        const glm::vec2 l_v2Off = f_BehaviorDrawOffset((int)(&l_oE - m_oSt.m_vEntities.data()));   // a moving one: where it is drawn (docs/gameplay/31)
        l_vOut.push_back(glm::vec4(l_oE.m_iX + l_v2Off.x + l_oE.m_oFp.m_iW * 0.5f, 0.0f, l_oE.m_iY + l_v2Off.y + l_oE.m_oFp.m_iH - 0.45f, l_fR * (float)l_oE.m_oFp.m_iW));
    }
    return l_vOut;
}

std::vector<cGame::sBattle3DLight> cGame::f_Walk3DLights() const {
    std::vector<sBattle3DLight> l_vOut;
    if (m_oS3.m_bStairLightsOff) return l_vOut;
    const float l_fWallH = f_Walk3DWallHeight();
    for (const toms::sStairLink& l_oS : m_oSt.m_vStairs) {
        if (l_oS.m_iX < 0) continue;
        sBattle3DLight l_oL;
        l_oL.m_v3Pos = glm::vec3(l_oS.m_iX + 0.5f, l_oS.m_bUp ? l_fWallH + 0.7f : -0.3f, l_oS.m_iY + 0.5f);
        l_oL.m_v3Color = l_oS.m_bUp ? m_oS3.m_v3StairUp : m_oS3.m_v3StairDown;
        l_oL.m_fIntensity = m_oS3.m_fStairLightIntensity * (f_StairJustOpened(m_oSt.m_strId, l_oS) ? 1.6f : f_StairLocked(l_oS) ? 0.5f : 1.0f);
        l_oL.m_fRange = m_oS3.m_fStairLightRange;
        l_vOut.push_back(l_oL);
    }
    const glm::vec3 l_v3Hero(m_oPl.m_iX + 0.5f, 0.0f, m_oPl.m_iY + 0.5f);
    std::sort(l_vOut.begin(), l_vOut.end(), [&](const sBattle3DLight& l_oA, const sBattle3DLight& l_oB) {
        return glm::length(glm::vec2(l_oA.m_v3Pos.x, l_oA.m_v3Pos.z) - glm::vec2(l_v3Hero.x, l_v3Hero.z)) <
               glm::length(glm::vec2(l_oB.m_v3Pos.x, l_oB.m_v3Pos.z) - glm::vec2(l_v3Hero.x, l_v3Hero.z));
    });
    return l_vOut;
}

float cGame::f_Walk3DHeight(const std::string& l_strKind) const {
    if (m_bFirstPerson) {   // the first-person view's own (its walls are taller)
        const auto l_itFp = m_oS3.m_mapFpHeights.find(l_strKind);
        if (l_itFp != m_oS3.m_mapFpHeights.end()) return l_itFp->second;
    }
    const auto l_itIt = m_oS3.m_mapHeights.find(l_strKind);
    return l_itIt != m_oS3.m_mapHeights.end() ? l_itIt->second : m_oS3.m_fHeightOther;
}

glm::mat4 cGame::f_Walk3DSpriteMatrix(const glm::vec2& l_v2Anchor, const glm::vec3& l_v3At, float l_fMetresPerPx) const {
    // the camera's right on the ground, the way it looks along the ground (away), the sprite's up leaning back that much
    glm::vec3 l_v3Right(m_mat4Walk3DViewProj[0][0], 0.0f, m_mat4Walk3DViewProj[2][0]);
    l_v3Right = glm::length(l_v3Right) > 1e-6f ? glm::normalize(l_v3Right) : glm::vec3(1.0f, 0.0f, 0.0f);
    const glm::vec3 l_v3Away(l_v3Right.z, 0.0f, -l_v3Right.x);
    const float l_fLean = m_bFirstPerson ? 0.0f   // (first person: upright, seen from their own height)
                                         : glm::radians(m_oS3.m_fSpriteLean);
    const glm::vec3 l_v3Up = glm::vec3(0.0f, std::cos(l_fLean), 0.0f) + l_v3Away * std::sin(l_fLean);
    const glm::vec3 l_v3Normal = -l_v3Away * std::cos(l_fLean) + glm::vec3(0.0f, std::sin(l_fLean), 0.0f);   // toward the camera
    glm::mat4 l_mat4M(1.0f);
    l_mat4M[0] = glm::vec4(l_v3Right * l_fMetresPerPx, 0.0f);
    l_mat4M[1] = glm::vec4(-l_v3Up * l_fMetresPerPx, 0.0f);
    l_mat4M[2] = glm::vec4(l_v3Normal, 0.0f);
    l_mat4M[3] = glm::vec4(l_v3At - l_v3Right * (l_v2Anchor.x * l_fMetresPerPx) + l_v3Up * (l_v2Anchor.y * l_fMetresPerPx), 1.0f);
    return l_mat4M;
}

// An object of the map (MapFloor::f_Render): drawn as in 2D into its rect on a map of m_fWalk3DTile pixels a tile, that
// rect standing on its bottom row's middle, its sprite the kind's height (a one-tile sprite; a bigger one in proportion).
bool cGame::f_Walk3DBeginObject(const cMapObject& l_oO, const sMapView& l_oV) {
    const sMapRect l_oR = l_oO.f_Rect(l_oV);
    if (l_oR.m_fW <= 0.0f || l_oR.m_fH <= 0.0f || l_oV.m_fSSize <= 0.0f) return false;
    const sEntity* l_pE = l_oO.f_Entity();
    const std::string l_strKind = l_pE ? l_pE->m_strKind.substr(0, l_pE->m_strKind.find(':')) : std::string("player");
    const float l_fMpp = f_Walk3DHeight(l_strKind) / l_oV.m_fSSize;
    const glm::vec2 l_v2Feet(l_oR.m_fX + l_oR.m_fW * 0.5f, l_oR.m_fY + l_oR.m_fH);
    const glm::vec3 l_v3At(l_v2Feet.x / l_oV.m_fTs, 0.0f, (l_v2Feet.y + l_oV.m_fInset) / l_oV.m_fTs - 0.45f);
    // left out when the camera or the fog cannot show it (docs/gameplay/24 §8): its box round the feet, as wide as the
    // sprite and its lean back, as tall as it, with half a metre more for what it draws beyond its rect (a bubble, a hit)
    const float l_fW = l_oR.m_fW * l_fMpp, l_fH = l_oR.m_fH * l_fMpp;
    const float l_fLean = m_bFirstPerson ? 0.0f : l_fH * std::sin(glm::radians(m_oS3.m_fSpriteLean));
    const float l_fHalf = l_fW * 0.5f + l_fLean + 0.5f;
    const bool l_bDoor = l_strKind == toms::field::g_pszDoor;
    if (!f_Walk3DWorthDrawing(glm::vec3(l_v3At.x - l_fHalf, 0.0f, l_v3At.z - l_fHalf), glm::vec3(l_v3At.x + l_fHalf, l_fH + 0.5f, l_v3At.z + l_fHalf),
                              !l_bDoor && l_pE != nullptr))
        return false;
    const glm::mat4 l_mat4M = f_Walk3DSpriteMatrix(l_v2Feet, l_v3At, l_fMpp);
    m_pRen->f_BeginWorld(&l_mat4M[0][0], true);
    // in the fog (docs/gameplay/28): a door stays where it was seen; a monster, a person, a thing only while in sight
    m_pRen->f_SetWorldFog(l_bDoor ? 0 : 1);
    return true;
}

bool cGame::f_Walk3DWorthDrawing(const glm::vec3& l_v3Min, const glm::vec3& l_v3Max, bool l_bOnlyInSight) {
    bool l_bDraw = true;
    if (m_oS3.m_bCullView && !toms::f_BoxInView(m_mat4Walk3DViewProj, l_v3Min, l_v3Max)) l_bDraw = false;
    // past the fog: the shader's sight is 0 from the faded-out radius on (+0.75: the cheap fog takes a tile's middle)
    else if (m_oS3.m_bCullFog && l_bOnlyInSight && f_FogOn() &&
             toms::f_RectBeyondFog(m_v2FogCenter, std::max(m_oFog.m_fFade, m_oFog.m_fClear) + 0.75f, l_v3Min.x, l_v3Min.z, l_v3Max.x, l_v3Max.z))
        l_bDraw = false;
    toms::perf::f_Count(l_bDraw ? toms::perf::counter::g_pszWalk3DDrawn : toms::perf::counter::g_pszWalk3DCulled, 1);
    return l_bDraw;
}

void cGame::f_Walk3DEndObject() { m_pRen->f_EndWorld(); }

// A key door (a 'y', 'b' or 'r' tile) as a panel standing in the middle of its tile, across the passage: along x when
// walls (or doors) are beside it east or west, else along z; as tall as the walls, seen from both sides, in the fog as
// a door is (where it was seen).
bool cGame::f_IsDoorCell(char l_cC) const { return l_cC == 'y' || l_cC == 'b' || l_cC == 'r'; }   // name-ok: the tile letters

// A cage: its tiles' box with iron bars on its four sides and rails at the top and the bottom, a little taller than a
// villager; a padlock on its south side. Just opened: the bars rise and fade (1.2 s).
void cGame::f_DrawWalk3DCages() {
    std::map<std::string, glm::ivec4> l_mapBox;   // npc -> x0, y0, x1, y1
    std::map<std::string, bool> l_mapShut;
    for (const sEntity& l_oE : m_oSt.m_vEntities) {
        if (l_oE.m_strKind.rfind(toms::key_prefix::g_pszCage, 0) != 0) continue;
        const std::string l_strNpc = l_oE.m_strKind.substr(std::string(toms::key_prefix::g_pszCage).size());
        auto l_itB = l_mapBox.find(l_strNpc);
        if (l_itB == l_mapBox.end()) l_mapBox[l_strNpc] = glm::ivec4(l_oE.m_iX, l_oE.m_iY, l_oE.m_iX, l_oE.m_iY);
        else l_itB->second = glm::ivec4(std::min(l_itB->second.x, l_oE.m_iX), std::min(l_itB->second.y, l_oE.m_iY),
                                         std::max(l_itB->second.z, l_oE.m_iX), std::max(l_itB->second.w, l_oE.m_iY));
        l_mapShut[l_strNpc] = l_mapShut[l_strNpc] || !l_oE.m_bConsumed;
    }
    const float l_fH = std::max(f_Walk3DHeight(toms::field::g_pszNpc) * 1.1f, 0.9f);
    for (const auto& [l_strNpc, l_v4B] : l_mapBox) {
        float l_fLift = 0.0f, l_fAlpha = 1.0f;
        if (!l_mapShut[l_strNpc]) {   // open: only while its bars are rising away
            const auto l_itL = m_mapCageLift.find(l_strNpc);
            const float l_fT = l_itL == m_mapCageLift.end() ? 1.0f : (float)((m_dIdleClockMs - l_itL->second) / 1200.0);
            if (l_fT >= 1.0f) continue;
            l_fLift = l_fT * l_fT * l_fH * 1.5f;
            l_fAlpha = 1.0f - l_fT;
        }
        const float l_fIn = 0.06f;
        const glm::vec3 l_v3Min(l_v4B.x + l_fIn, 0.0f, l_v4B.y + l_fIn), l_v3Max(l_v4B.z + 1.0f - l_fIn, 0.0f, l_v4B.w + 1.0f - l_fIn);
        if (!f_Walk3DWorthDrawing(l_v3Min, glm::vec3(l_v3Max.x, l_fH + l_fLift + 0.1f, l_v3Max.z), false)) continue;   // (docs/gameplay/24 §8)
        // the four sides: a start corner and the way along it (south side first: the padlock)
        const glm::vec3 l_arrStart[4] = {glm::vec3(l_v3Min.x, 0, l_v3Max.z), glm::vec3(l_v3Max.x, 0, l_v3Min.z), glm::vec3(l_v3Min.x, 0, l_v3Min.z), glm::vec3(l_v3Max.x, 0, l_v3Max.z)};
        const glm::vec3 l_arrEnd[4]   = {glm::vec3(l_v3Max.x, 0, l_v3Max.z), glm::vec3(l_v3Min.x, 0, l_v3Min.z), glm::vec3(l_v3Min.x, 0, l_v3Max.z), glm::vec3(l_v3Max.x, 0, l_v3Min.z)};
        for (int l_iS = 0; l_iS < 4; l_iS++) {
            const glm::vec3 l_v3Run = l_arrEnd[l_iS] - l_arrStart[l_iS];
            const float l_fLen = glm::length(l_v3Run);
            const glm::vec3 l_v3Dir = l_v3Run / std::max(1e-4f, l_fLen);
            for (int l_iFace = 0; l_iFace < 2; l_iFace++) {   // both faces
                const float l_fF = l_iFace == 0 ? 1.0f : -1.0f;
                const glm::vec3 l_v3Origin = (l_iFace == 0 ? l_arrStart[l_iS] : l_arrEnd[l_iS]) + glm::vec3(0.0f, l_fH + l_fLift, 0.0f);
                glm::mat4 l_mat4M(1.0f);   // local x: metres along the side, y: metres down
                l_mat4M[0] = glm::vec4(l_v3Dir * l_fF, 0.0f);
                l_mat4M[1] = glm::vec4(0.0f, -1.0f, 0.0f, 0.0f);
                l_mat4M[2] = glm::vec4(glm::cross(l_v3Dir * l_fF, glm::vec3(0.0f, 1.0f, 0.0f)), 0.0f);
                l_mat4M[3] = glm::vec4(l_v3Origin, 1.0f);
                m_pRen->f_BeginWorld(&l_mat4M[0][0], false);
                auto l_fnBar = [&](float l_fX, float l_fY, float l_fW, float l_fBh, float l_fR, float l_fG, float l_fB) {
                    sQuad l_oQ; l_oQ.m_arrRect[0] = l_fX; l_oQ.m_arrRect[1] = l_fY; l_oQ.m_arrRect[2] = l_fW; l_oQ.m_arrRect[3] = l_fBh;
                    l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1; l_oQ.m_bSolid = true;
                    l_oQ.m_arrTint[0] = l_fR; l_oQ.m_arrTint[1] = l_fG; l_oQ.m_arrTint[2] = l_fB; l_oQ.m_arrTint[3] = l_fAlpha;
                    m_pRen->f_DrawSprite(l_oQ);
                };
                const int l_iBars = std::max(2, (int)std::round(l_fLen / 0.17f));
                for (int l_iK = 0; l_iK <= l_iBars; l_iK++)   // the bars (dark iron)
                    l_fnBar(l_fLen * l_iK / l_iBars - 0.025f, 0.0f, 0.05f, l_fH, 0.020f, 0.018f, 0.016f);
                l_fnBar(-0.03f, 0.0f, l_fLen + 0.06f, 0.07f, 0.035f, 0.030f, 0.025f);          // the top rail
                l_fnBar(-0.03f, l_fH - 0.10f, l_fLen + 0.06f, 0.07f, 0.035f, 0.030f, 0.025f);  // the bottom rail
                l_fnBar(-0.03f, l_fH * 0.45f, l_fLen + 0.06f, 0.05f, 0.035f, 0.030f, 0.025f);  // the middle rail
                if (l_iS == 0) {   // the padlock, in the middle of the south side
                    const float l_fMid = l_iFace == 0 ? l_fLen * 0.5f : l_fLen * 0.5f;
                    l_fnBar(l_fMid - 0.09f, l_fH * 0.40f, 0.18f, 0.16f, 0.60f, 0.42f, 0.08f);
                    l_fnBar(l_fMid - 0.02f, l_fH * 0.45f, 0.04f, 0.06f, 0.05f, 0.04f, 0.02f);
                }
                m_pRen->f_EndWorld();
            }
        }
    }
}

void cGame::f_DrawWalk3DDoors(const sMapView& l_oV) {
    static const float l_arrWhite[4] = {1, 1, 1, 1};
    const float l_fH = f_Walk3DWallHeight();
    const float l_fTs = l_oV.m_fTs;
    auto l_fnBlocks = [&](int l_iX, int l_iY) {
        const char l_cN = m_oSt.f_At(l_iX, l_iY);
        return l_cN == '#' || f_IsDoorCell(l_cN);
    };
    for (int l_iY = 0; l_iY < m_oSt.m_iHeight; l_iY++) for (int l_iX = 0; l_iX < m_oSt.m_iWidth; l_iX++) {
        const char l_cC = m_oSt.f_At(l_iX, l_iY);
        if (!f_IsDoorCell(l_cC)) continue;
        if (!f_Walk3DWorthDrawing(glm::vec3((float)l_iX, 0.0f, (float)l_iY), glm::vec3(l_iX + 1.0f, l_fH, l_iY + 1.0f), false)) continue;   // (§8)
        const bool l_bAlongX = l_fnBlocks(l_iX - 1, l_iY) || l_fnBlocks(l_iX + 1, l_iY) || !(l_fnBlocks(l_iX, l_iY - 1) || l_fnBlocks(l_iX, l_iY + 1));
        const glm::vec3 l_v3Axis = l_bAlongX ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(0.0f, 0.0f, 1.0f);
        const glm::vec3 l_v3Normal = l_bAlongX ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(1.0f, 0.0f, 0.0f);
        const glm::vec3 l_v3Mid(l_iX + 0.5f, 0.0f, l_iY + 0.5f);
        const int l_iLayer = f_SpriteLayer(f_CellSprite(l_cC));
        for (int l_iSide = 0; l_iSide < 2; l_iSide++) {   // both faces: the picture reads the right way from each side
            const float l_fS = l_iSide == 0 ? 1.0f : -1.0f;
            glm::mat4 l_mat4M(1.0f);
            l_mat4M[0] = glm::vec4(l_v3Axis * (l_fS / l_fTs), 0.0f);
            l_mat4M[1] = glm::vec4(0.0f, -l_fH / l_fTs, 0.0f, 0.0f);
            l_mat4M[2] = glm::vec4(l_v3Normal * l_fS, 0.0f);
            l_mat4M[3] = glm::vec4(l_v3Mid - l_v3Axis * (0.5f * l_fS) + glm::vec3(0.0f, l_fH, 0.0f) + l_v3Normal * (0.01f * l_fS), 1.0f);
            m_pRen->f_BeginWorld(&l_mat4M[0][0], true);
            m_pRen->f_SetWorldFog(0);
            m_pRen->f_DrawSprite(f_SpriteQuad(0.0f, 0.0f, l_fTs, l_fTs, l_iLayer, l_arrWhite));
            m_pRen->f_EndWorld();
        }
    }
}

void cGame::f_DrawWalk3D() {
    sMapView l_oV;
    l_oV.m_fTs = m_fWalk3DTile;
    l_oV.m_fInset = l_oV.m_fTs / 6.0f;
    l_oV.m_fSSize = l_oV.m_fTs - 2.0f * l_oV.m_fInset;
    // the marks lying on the ground, a little above it: a map pixel is 1 / tile metres, its x the world's x, its y the z
    glm::mat4 l_mat4Ground(1.0f);
    l_mat4Ground[0] = glm::vec4(1.0f / l_oV.m_fTs, 0.0f, 0.0f, 0.0f);
    l_mat4Ground[1] = glm::vec4(0.0f, 0.0f, 1.0f / l_oV.m_fTs, 0.0f);
    l_mat4Ground[2] = glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);   // facing up
    l_mat4Ground[3] = glm::vec4(0.0f, 0.015f, 0.0f, 1.0f);
    m_pRen->f_BeginWorld(&l_mat4Ground[0][0], true);
    f_DrawGroundMarks(l_oV);
    m_pRen->f_EndWorld();
    f_DrawWalk3DDoors(l_oV);   // the key doors standing across their way (not lying on the ground; the owner, 2026-12-02)
    f_DrawWalk3DCages();       // a villager's cage: iron bars (docs/gameplay/30 §2)
    m_oFloor.f_Render(l_oV);   // each object in its own standing group (f_Walk3DBeginObject)
    // each stair's sign (a padlock, or chevrons rising / sinking: its way) standing over it: on the top step (up) or over the pit (down)
    const float l_fWallH = f_Walk3DWallHeight();
    for (const toms::sStairLink& l_oS : m_oSt.m_vStairs) {
        if (l_oS.m_iX < 0) continue;
        const float l_fBase = l_oS.m_bUp ? l_fWallH : 0.0f;
        const float l_fSign = std::max(0.5f, m_oS3.m_fStairSignSize);   // its box: the sign's size round the tile's middle (§8)
        if (!f_Walk3DWorthDrawing(glm::vec3(l_oS.m_iX + 0.5f - l_fSign, l_fBase, l_oS.m_iY + 0.5f - l_fSign),
                                  glm::vec3(l_oS.m_iX + 0.5f + l_fSign, l_fBase + 2.0f * l_fSign, l_oS.m_iY + 0.5f + l_fSign), false))
            continue;
        const glm::mat4 l_mat4M = f_Walk3DSpriteMatrix(glm::vec2(l_oV.m_fTs * 0.5f, l_oV.m_fTs), glm::vec3(l_oS.m_iX + 0.5f, l_fBase, l_oS.m_iY + 0.5f),
                                                      m_oS3.m_fStairSignSize / l_oV.m_fTs);
        m_pRen->f_BeginWorld(&l_mat4M[0][0], false);
        f_DrawStairSign(l_oS, 0.0f, 0.0f, l_oV.m_fTs);
        m_pRen->f_EndWorld();
    }
    f_DrawWalk3DStairPointer();
    if (m_bFirstPerson) f_DrawFpPad();   // the four arrows (docs/gameplay/29)
    f_DrawMiniMap();                     // (docs/gameplay/29 §3b)
}

// A point of the screen (design pixels) -> the tile under it on the ground (the 3D floor's f_ScreenToTile).
bool cGame::f_Walk3DScreenToTile(float l_fPx, float l_fPy, int& l_iTx, int& l_iTy) const {
    if (!m_pRen || m_v2Walk3DDevice.x <= 0.0f || m_v2Walk3DDevice.y <= 0.0f) return false;
    const glm::vec2 l_v2Dev(m_v4Walk3DDesign.x + l_fPx / (float)m_pRen->f_Width() * m_v4Walk3DDesign.z,
                            m_v4Walk3DDesign.y + l_fPy / (float)m_pRen->f_Height() * m_v4Walk3DDesign.w);
    const glm::vec2 l_v2Ndc(l_v2Dev.x / m_v2Walk3DDevice.x * 2.0f - 1.0f, 1.0f - l_v2Dev.y / m_v2Walk3DDevice.y * 2.0f);
    const glm::mat4 l_mat4Inv = glm::inverse(m_mat4Walk3DViewProj);
    auto l_fnAt = [&](float l_fZ) { const glm::vec4 l_v4P = l_mat4Inv * glm::vec4(l_v2Ndc, l_fZ, 1.0f); return glm::vec3(l_v4P) / l_v4P.w; };
    const glm::vec3 l_v3A = l_fnAt(0.2f), l_v3B = l_fnAt(0.8f);   // two points on the ray (inside either depth range)
    if (std::fabs(l_v3B.y - l_v3A.y) < 1e-6f) return false;
    const float l_fT = -l_v3A.y / (l_v3B.y - l_v3A.y);
    const glm::vec3 l_v3G = l_v3A + (l_v3B - l_v3A) * l_fT;
    l_iTx = (int)std::floor(l_v3G.x);
    l_iTy = (int)std::floor(l_v3G.z);
    return l_iTx >= 0 && l_iTy >= 0 && l_iTx < (int)m_oSt.m_iWidth && l_iTy < (int)m_oSt.m_iHeight;
}

bool cGame::f_DrawWalk3DHero() {
    // first person (the owner, 2026-11-30: "please show character in 3D view too"): he stands in front of the camera, at
    // the camera's eased place (no jump a tile at a time); a camera closer than 0.8 m fades him out (gone by 0.45 m: the
    // near camera, or a wall behind him). Off: he is the camera, not drawn.
    float l_fAlpha = 1.0f;
    if (m_bFirstPerson) {
        if (!m_bFpShowHero) return true;
        l_fAlpha = std::clamp((m_fFpBackNow - 0.45f) / (0.8f - 0.45f), 0.0f, 1.0f);
        if (l_fAlpha <= 0.01f) return true;
    }
    if (!m_oS3.m_bPaintedHero) return false;
    auto l_itDef = m_mapEquipmentDefs.find(m_oEquipped.m_strWeaponId);
    if (l_itDef == m_mapEquipmentDefs.end()) return false;
    if (!m_upWalkHeroView || m_strWalkHeroWeapon != m_oEquipped.m_strWeaponId) {   // the weapon's look, once per weapon
        m_strWalkHeroWeapon = m_oEquipped.m_strWeaponId;
        toms::sFighterLook l_oLook;
        l_oLook.m_strRender = l_itDef->second.m_strBattleRender;
        l_oLook.m_strCharacter = l_itDef->second.m_strBattleCharacterAnim;
        l_oLook.m_strHeld = l_itDef->second.m_strBattleHeldAnim;
        l_oLook.m_strModel = l_itDef->second.m_strBattleModel;
        m_upWalkHeroView = f_MakeFighterView(l_oLook, [this](const toms::anim::sClip& l_oC) { return f_FitClipToCharacter(l_oC, f_PlayerSprite()); },
                                             32.0f, false);
        if (m_upWalkHeroView && !m_upWalkHeroView->f_Play(l_itDef->second.f_BattleClip(toms::state::g_pszIdle), true)) m_upWalkHeroView.reset();
        m_dWalkHeroClockMs = -1.0;
    }
    if (!m_upWalkHeroView) return false;
    if (m_dWalkHeroClockMs >= 0.0) m_upWalkHeroView->f_Update((int)std::clamp(m_dIdleClockMs - m_dWalkHeroClockMs, 0.0, 100.0));
    m_dWalkHeroClockMs = m_dIdleClockMs;
    if (m_iWalkHeroLastX >= 0 && m_oPl.m_iX != m_iWalkHeroLastX) m_iWalkHeroFacing = m_oPl.m_iX < m_iWalkHeroLastX ? -1 : 1;
    m_iWalkHeroLastX = m_oPl.m_iX;
    // the battle's box shape: its height is the hero's height (as on the 3D battle stage)
    glm::vec4 l_v4Box(0.0f, 0.0f, std::max(1.0f, m_v4UiPlayerBox.z), std::max(1.0f, m_v4UiPlayerBox.w));
    const glm::vec2 l_v2Feet(l_v4Box.z * 0.5f, l_v4Box.w);
    // first person: smaller (heroHeight) and a little ahead (heroAhead) along the way the camera looks, so he is seen
    // whole in front of it; from above: as before
    const float l_fYaw = glm::radians(m_fFpYaw);
    const glm::vec3 l_v3At = m_bFirstPerson ? glm::vec3(m_v2FpPos.x + std::sin(l_fYaw) * m_oFpCam.m_fHeroAhead, 0.0f, m_v2FpPos.y - std::cos(l_fYaw) * m_oFpCam.m_fHeroAhead)
                                            : glm::vec3(m_oPl.m_iX + 0.5f, 0.0f, m_oPl.m_iY + 0.55f);
    const float l_fTall = m_bFirstPerson ? std::max(0.1f, m_oFpCam.m_fHeroHeight) : m_oS3.m_fPaintedHeroHeight;
    glm::mat4 l_mat4M = f_Walk3DSpriteMatrix(l_v2Feet, l_v3At, l_fTall / l_v4Box.w);
    if (m_iWalkHeroFacing < 0) {   // turned left: mirrored about his feet
        const glm::vec3 l_v3Feet = glm::vec3(l_mat4M * glm::vec4(l_v2Feet, 0.0f, 1.0f));
        l_mat4M[0] = -l_mat4M[0];
        l_mat4M[3] = glm::vec4(l_v3Feet - glm::vec3(l_mat4M * glm::vec4(l_v2Feet, 0.0f, 0.0f)), 1.0f);
    }
    m_pRen->f_BeginWorld(&l_mat4M[0][0], true);
    m_pRen->f_SetWorldFog(1);
    if (l_fAlpha < 1.0f) { const float l_arrTint[4] = {1.0f, 1.0f, 1.0f, l_fAlpha}; m_pRen->f_SetWorldTint(l_arrTint); }
    m_upWalkHeroView->f_Draw(m_pRen, l_v4Box);
    m_pRen->f_EndWorld();
    return true;
}

// ---- The floor's fog (docs/gameplay/28_STAGE_FOG.md) ---------------------------------------------------------------
// Clear around the hero, faded out further away, every floor; a tile once in the clear stays seen (greyed and darker,
// its monsters and things not shown) for the run. The renderer draws it (fs_mesh.sc); the game keeps the seen tiles,
// eases the clear point after the hero and says what hides (f_SetWorldFog, f_FogSight).

void cGame::f_LoadFogSettings() {
    m_oFog = sFogSettings{};
    const nlohmann::json l_jF = m_jStage3D.is_object() ? m_jStage3D.value(toms::field::g_pszFog, nlohmann::json::object()) : nlohmann::json::object();
    if (!l_jF.is_object()) return;
    m_oFog.m_bOn = l_jF.value(toms::field::g_pszOn, true);
    m_oFog.m_fClear = std::max(0.0f, l_jF.value(toms::field::g_pszClearRadius, 4.0f));
    m_oFog.m_fFade = std::max(m_oFog.m_fClear, l_jF.value(toms::field::g_pszFadeRadius, 6.0f));
    m_oFog.m_fSeenBright = std::clamp(l_jF.value(toms::field::g_pszSeenBright, 0.45f), 0.0f, 1.0f);
    m_oFog.m_bCheap = l_jF.value(toms::field::g_pszMode, std::string(toms::fog_mode::g_pszSmooth)) == toms::fog_mode::g_pszCheap;
    const nlohmann::json l_jC = l_jF.value(toms::field::g_pszColor, nlohmann::json());
    if (l_jC.is_array() && l_jC.size() >= 3 && l_jC[0].is_number() && l_jC[1].is_number() && l_jC[2].is_number())
        m_oFog.m_v3Color = glm::vec3(l_jC[0].get<float>(), l_jC[1].get<float>(), l_jC[2].get<float>());
}

bool cGame::f_FogOn() const { return m_oFog.m_bOn && m_oFog.m_fFade > 0.0f && m_oSt.m_iWidth > 0 && m_oSt.m_iHeight > 0; }

std::vector<uint8_t>& cGame::f_FogSeenOfFloor() {
    std::vector<uint8_t>& l_vSeen = m_mapFogSeen[m_oSt.m_strId];
    const size_t l_nTiles = (size_t)std::max(0, m_oSt.m_iWidth) * (size_t)std::max(0, m_oSt.m_iHeight);
    if (l_vSeen.size() != l_nTiles || f_FogSeenWidth(m_oSt.m_strId) != m_oSt.m_iWidth) {   // new, or the map changed size
        l_vSeen.assign(l_nTiles, 0);
        m_mapFogSeenWidth[m_oSt.m_strId] = m_oSt.m_iWidth;
        m_iFogSeenVersion++;
    }
    return l_vSeen;
}

std::vector<uint8_t>& cGame::f_WalkedOfFloor() {
    std::vector<uint8_t>& l_vW = m_mapWalked[m_oSt.m_strId];
    const size_t l_nTiles = (size_t)std::max(0, m_oSt.m_iWidth) * (size_t)std::max(0, m_oSt.m_iHeight);
    if (l_vW.size() != l_nTiles || m_mapWalkedWidth[m_oSt.m_strId] != m_oSt.m_iWidth) {   // new, or the map changed size
        l_vW.assign(l_nTiles, 0);
        m_mapWalkedWidth[m_oSt.m_strId] = m_oSt.m_iWidth;
    }
    return l_vW;
}

void cGame::f_MarkWalked() {
    if (m_oSt.m_strId.empty() || m_oPl.m_iX < 0 || m_oPl.m_iY < 0 || m_oPl.m_iX >= m_oSt.m_iWidth || m_oPl.m_iY >= m_oSt.m_iHeight) return;
    std::vector<uint8_t>& l_vW = f_WalkedOfFloor();
    uint8_t& l_u8T = l_vW[(size_t)m_oPl.m_iY * (size_t)m_oSt.m_iWidth + (size_t)m_oPl.m_iX];
    if (l_u8T != 255) { l_u8T = 255; m_bSaveDirty = true; }
}

float cGame::f_FogSight(float l_fX, float l_fZ) const {
    if (!f_FogOn()) return 1.0f;
    return toms::f_FogSightAt(glm::length(glm::vec2(l_fX, l_fZ) - m_v2FogCenter), m_oFog.m_fClear, m_oFog.m_fFade);
}

void cGame::f_FogRevealFloor(bool l_bSeen) {
    if (m_oSt.m_iWidth <= 0 || m_oSt.m_iHeight <= 0) return;
    std::vector<uint8_t>& l_vSeen = f_FogSeenOfFloor();
    std::fill(l_vSeen.begin(), l_vSeen.end(), (uint8_t)(l_bSeen ? 255 : 0));
    m_iFogSeenVersion++;
    m_bSaveDirty = true;
}

cGame::sWalk3DFog cGame::f_Walk3DFog(float l_fDtSeconds) {
    sWalk3DFog l_oF;
    if (!f_FogOn()) return l_oF;
    // the clear point eases after the hero (he steps a tile at a time), as the camera does; straight on him on a new floor
    const glm::vec2 l_v2Hero(m_oPl.m_iX + 0.5f, m_oPl.m_iY + 0.5f);
    if (m_strFogFloor != m_oSt.m_strId) {
        m_strFogFloor = m_oSt.m_strId;
        m_v2FogCenter = l_v2Hero;
    } else {
        const float l_fK = 1.0f - std::exp(-std::max(0.1f, m_oS3.m_fCamFollow) * 1.5f * std::clamp(l_fDtSeconds, 0.0f, 0.25f));
        m_v2FogCenter += (l_v2Hero - m_v2FogCenter) * l_fK;
    }
    std::vector<uint8_t>& l_vSeen = f_FogSeenOfFloor();
    if (toms::f_FogMarkSeen(l_vSeen, m_oSt.m_iWidth, m_oSt.m_iHeight, m_oPl.m_iX, m_oPl.m_iY, m_oFog.m_fClear)) {
        m_iFogSeenVersion++;
        m_bSaveDirty = true;
    }
    l_oF.m_bOn = true;
    l_oF.m_bCheap = m_oFog.m_bCheap;
    l_oF.m_v2Center = m_v2FogCenter;
    l_oF.m_fClear = m_oFog.m_fClear;
    l_oF.m_fFade = std::max(m_oFog.m_fFade, m_oFog.m_fClear);
    l_oF.m_fSeenBright = m_oFog.m_fSeenBright;
    // the look's own colour (its row's "fogColor"), else the fog's
    l_oF.m_v3Color = m_oFog.m_v3Color;
    const auto l_itFogColor = m_oS3.m_mapFogColors.find(f_LookOf(m_oSt));
    if (l_itFogColor != m_oS3.m_mapFogColors.end()) l_oF.m_v3Color = l_itFogColor->second;
    l_oF.m_iW = m_oSt.m_iWidth;
    l_oF.m_iH = m_oSt.m_iHeight;
    l_oF.m_iVersion = m_iFogSeenVersion;
    l_oF.m_pSeen = &l_vSeen;
    return l_oF;
}

// ---- The first-person view (docs/gameplay/29_FIRST_PERSON_VIEW.md) -------------------------------------------------
// The camera at the hero's eyes, facing north, east, south or west. Up / down: a tile forward / back (his facing kept);
// left / right: a quarter turn (no step). Four arrows at the screen's bottom right do the same for a click or a touch.
// The floor's walls are taller in this view (firstPerson "wallHeight": the floor's model is made again on a switch).

nlohmann::json cGame::f_FirstPersonJson() const {
    const nlohmann::json l_jFp = m_jStage3D.is_object() ? m_jStage3D.value(toms::field::g_pszFirstPerson, nlohmann::json::object()) : nlohmann::json::object();
    return l_jFp.is_object() ? l_jFp : nlohmann::json::object();
}

float cGame::f_Walk3DWallHeight() const {
    return m_bFirstPerson ? m_oS3.m_fFpWallHeight : m_oS3.m_fWallHeight;
}

// One of firstPerson "cameras" (its eyeHeight, back, pitch, fov; a missing one: firstPerson's own, then the defaults).
// The values come from the data only (the owner, 2026-12-05: "a default setting file ... not hard code in the game"); a
// value the file lacks keeps sFpCamera's own (a broken file still shows something) and says so in the log.
cGame::sFpCamera cGame::f_FpCameraOfPreset(int l_iPreset, int* l_pResolved) const {
    const nlohmann::json l_jFp = f_FirstPersonJson();
    const nlohmann::json l_jList = l_jFp.value(toms::field::g_pszCameras, nlohmann::json::array());
    if (l_iPreset < 0) l_iPreset = l_jFp.value(toms::field::g_pszCamera, 0);
    const int l_iN = l_jList.is_array() ? (int)l_jList.size() : 0;
    const int l_iP = l_iN > 0 ? std::clamp(l_iPreset, 0, l_iN - 1) : 0;
    if (l_pResolved) *l_pResolved = l_iP;
    const nlohmann::json l_jC = l_iN > 0 && l_jList[(size_t)l_iP].is_object() ? l_jList[(size_t)l_iP] : nlohmann::json::object();
    sFpCamera l_oCam;
    auto l_fnGet = [&](const char* l_pszKey, float& l_fOut) {
        if (l_jC.contains(l_pszKey) && l_jC[l_pszKey].is_number()) l_fOut = l_jC[l_pszKey].get<float>();
        else if (l_jFp.contains(l_pszKey) && l_jFp[l_pszKey].is_number()) l_fOut = l_jFp[l_pszKey].get<float>();
        else if (m_jStage3D.is_object()) TOMS_LOG_WARN("stage3d.json firstPerson: camera {} has no \"{}\"", l_iP, l_pszKey);
    };
    l_fnGet(toms::field::g_pszEyeHeight, l_oCam.m_fEye);
    l_fnGet(toms::field::g_pszBack, l_oCam.m_fBack);
    l_fnGet(toms::field::g_pszPitch, l_oCam.m_fPitch);
    l_fnGet(toms::field::g_pszFov, l_oCam.m_fFov);
    l_fnGet(toms::field::g_pszHeroHeight, l_oCam.m_fHeroHeight);
    l_fnGet(toms::field::g_pszHeroAhead, l_oCam.m_fHeroAhead);
    l_fnGet(toms::field::g_pszSeeThroughSize, l_oCam.m_fSeeThroughSize);
    return l_oCam;
}

void cGame::f_LoadFpCamera(int l_iPreset) {
    m_oFpCam = f_FpCameraOfPreset(l_iPreset, &m_iFpCamPreset);
}

int cGame::f_FpCameraCount() const { return m_oS3.m_iFpCameraCount; }

void cGame::f_CycleFpCamera() {
    const int l_iN = std::max(1, f_FpCameraCount());
    f_LoadFpCamera((m_iFpCamPreset + 1) % l_iN);
}

void cGame::f_SetFirstPerson(bool l_bOn) {
    if (l_bOn == m_bFirstPerson) return;
    m_bFirstPerson = l_bOn;
    m_strFpFloor.clear();          // the camera straight at its place, no easing across the floor
    m_strWalk3DFloor.clear();
    m_iFpPadLit = -1;
    f_CancelWalk();
}

// The only way the camera turns: the player's left / right (a key, the screen's arrows). A walk (a step, a click-to-move
// path, a step back or aside) never turns it (the owner, 2026-11-30).
void cGame::f_FpTurn(int l_iQuarters) {
    m_fFpYawTarget += 90.0f * (float)l_iQuarters;
    m_iFpFacing = (((int)std::lround(m_fFpYawTarget / 90.0f)) % 4 + 4) % 4;
}

void cGame::f_MoveByArrow(int l_iDx, int l_iDy) {
    if (!m_bFirstPerson) { f_MovePlayer(l_iDx, l_iDy); return; }
    if (f_ModalActive()) return;
    static const int l_arrFx[4] = {0, 1, 0, -1}, l_arrFy[4] = {-1, 0, 1, 0};
    // left / right: a step aside (the owner, 2026-11-30: "left and right button should be to move left and right not
    // rotation"); up / down: forward / back. The camera keeps facing the same way: only Q / E and the turn buttons turn it.
    if (l_iDx != 0) {
        const int l_iSide = (m_iFpFacing + (l_iDx > 0 ? 1 : 3)) % 4;
        f_MovePlayer(l_arrFx[l_iSide], l_arrFy[l_iSide]);
        return;
    }
    const int l_iSign = l_iDy < 0 ? 1 : -1;
    f_MovePlayer(l_arrFx[m_iFpFacing] * l_iSign, l_arrFy[m_iFpFacing] * l_iSign);
}

void cGame::f_FpRotate(int l_iQuarters) {
    if (!m_bFirstPerson || f_ModalActive() || l_iQuarters == 0) return;
    f_CancelWalk();
    f_FpTurn(l_iQuarters > 0 ? 1 : -1);
}

std::vector<cGame::sFpPadButton> cGame::f_FpPadButtons() const {
    std::vector<sFpPadButton> l_vOut;
    if (!m_pRen) return l_vOut;
    const float l_fS = m_bPhone ? m_oS3.m_fFpPadPhoneSize : m_oS3.m_fFpPadSize;   // stage3d.json pad: size, phoneSize
    const float l_fGap = l_fS * 0.12f;
    // a cross at the bottom right, its middle a little over two buttons in from the edges (clear of the footer line)
    const float l_fCx = (float)m_pRen->f_Width() - l_fS * 2.2f, l_fCy = (float)m_pRen->f_Height() - l_fS * 2.6f;
    l_vOut.push_back({l_fCx - l_fS * 0.5f, l_fCy - l_fS * 1.5f - l_fGap, l_fS, 0, -1, 0, toms::walk_action::g_pszForward});
    l_vOut.push_back({l_fCx - l_fS * 0.5f, l_fCy + l_fS * 0.5f + l_fGap, l_fS, 0, 1, 0, toms::walk_action::g_pszBack});
    l_vOut.push_back({l_fCx - l_fS * 1.5f - l_fGap, l_fCy - l_fS * 0.5f, l_fS, -1, 0, 0, toms::walk_action::g_pszLeft});    // a step aside
    l_vOut.push_back({l_fCx + l_fS * 0.5f + l_fGap, l_fCy - l_fS * 0.5f, l_fS, 1, 0, 0, toms::walk_action::g_pszRight});
    // the two turns in the cross's top corners, beside forward (as Q and E sit beside W)
    l_vOut.push_back({l_fCx - l_fS * 1.5f - l_fGap, l_fCy - l_fS * 1.5f - l_fGap, l_fS, 0, 0, -1, toms::walk_action::g_pszTurnLeft});
    l_vOut.push_back({l_fCx + l_fS * 0.5f + l_fGap, l_fCy - l_fS * 1.5f - l_fGap, l_fS, 0, 0, 1, toms::walk_action::g_pszTurnRight});
    return l_vOut;
}

void cGame::f_FpPadAction(const std::string& l_strAction) {
    if (l_strAction == toms::walk_action::g_pszTurnLeft) f_FpRotate(-1);
    else if (l_strAction == toms::walk_action::g_pszTurnRight) f_FpRotate(1);
    if (!m_bFirstPerson) return;   // (from above: no buttons on the screen)
    const std::vector<sFpPadButton> l_vB = f_FpPadButtons();
    for (size_t l_nI = 0; l_nI < l_vB.size(); l_nI++)
        if (l_strAction == l_vB[l_nI].m_pszAction) { m_iFpPadLit = (int)l_nI; m_iFpPadLitMs = 160; }
}

std::vector<std::string> cGame::f_KeysOf(const char* l_pszSection, const char* l_pszAction) const {
    std::vector<std::string> l_vOut;
    const auto l_oItSec = m_jKeyMap.is_object() ? m_jKeyMap.find(l_pszSection) : m_jKeyMap.end();
    if (!m_jKeyMap.is_object() || l_oItSec == m_jKeyMap.end() || !l_oItSec->is_object()) return l_vOut;
    const auto l_oItAct = l_oItSec->find(l_pszAction);
    if (l_oItAct == l_oItSec->end() || !l_oItAct->is_array()) return l_vOut;
    for (const auto& l_jK : *l_oItAct) if (l_jK.is_string()) l_vOut.push_back(l_jK.get<std::string>());
    return l_vOut;
}

bool cGame::f_FpPadPress(float l_fPx, float l_fPy) {
    if (!m_bFirstPerson || !m_bWalk3DOn) return false;
    const std::vector<sFpPadButton> l_vB = f_FpPadButtons();
    for (size_t l_nI = 0; l_nI < l_vB.size(); l_nI++) {
        const sFpPadButton& l_oB = l_vB[l_nI];
        if (l_fPx < l_oB.m_fX || l_fPy < l_oB.m_fY || l_fPx > l_oB.m_fX + l_oB.m_fS || l_fPy > l_oB.m_fY + l_oB.m_fS) continue;
        f_CancelWalk();
        if (l_oB.m_iTurn != 0) f_FpRotate(l_oB.m_iTurn);   // a turn: one quarter a press
        else {   // a step: at once, then again and again while held, as a held key (the host keeps it held: f_FpPadHeldDir)
            m_iFpPadHeld = (int)l_nI;
            if (l_oB.m_iDy != 0) f_SetMoveHeldY(l_oB.m_iDy);
            else f_SetMoveHeldX(l_oB.m_iDx);
        }
        m_iFpPadLit = (int)l_nI;
        m_iFpPadLitMs = 160;
        return true;
    }
    return false;
}

void cGame::f_FpPadRelease() { m_iFpPadHeld = -1; }

void cGame::f_FpPadHeldDir(int& l_iDx, int& l_iDy) const {
    l_iDx = l_iDy = 0;
    if (m_iFpPadHeld < 0 || !m_bFirstPerson) return;
    const std::vector<sFpPadButton> l_vB = f_FpPadButtons();
    if (m_iFpPadHeld >= (int)l_vB.size()) return;
    l_iDx = l_vB[(size_t)m_iFpPadHeld].m_iDx;
    l_iDy = l_vB[(size_t)m_iFpPadHeld].m_iDy;
}

// Each arrow: a dark plate with cut corners, its arrow head in light bars (as the stair badge's); the one pressed last
// lit gold a moment. A step's arrow has a straight shaft, a turn's a tail curling down (its plate a little bluer).
void cGame::f_DrawFpPad() {
    if (!m_pRen) return;
    auto l_fnSolid = [&](float l_fX, float l_fY, float l_fW, float l_fH, float l_fR, float l_fG, float l_fB, float l_fA) {
        sQuad l_oQ; l_oQ.m_arrRect[0] = l_fX; l_oQ.m_arrRect[1] = l_fY; l_oQ.m_arrRect[2] = l_fW; l_oQ.m_arrRect[3] = l_fH;
        l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1; l_oQ.m_bSolid = true;
        l_oQ.m_arrTint[0] = l_fR; l_oQ.m_arrTint[1] = l_fG; l_oQ.m_arrTint[2] = l_fB; l_oQ.m_arrTint[3] = l_fA;
        m_pRen->f_DrawSprite(l_oQ);
    };
    const std::vector<sFpPadButton> l_vB = f_FpPadButtons();
    for (size_t l_nI = 0; l_nI < l_vB.size(); l_nI++) {
        const sFpPadButton& l_oB = l_vB[l_nI];
        const bool l_bLit = ((int)l_nI == m_iFpPadLit && m_iFpPadLitMs > 0) || (int)l_nI == m_iFpPadHeld;   // (gold while held)
        const float l_fS = l_oB.m_fS, l_fR = l_fS * 0.12f;
        const float l_fPb = l_oB.m_iTurn != 0 ? 0.16f : 0.09f;   // (a turn's plate bluer: it does not move him)
        l_fnSolid(l_oB.m_fX + l_fR, l_oB.m_fY, l_fS - 2 * l_fR, l_fS, 0.05f, 0.06f, l_fPb, 0.62f);
        l_fnSolid(l_oB.m_fX, l_oB.m_fY + l_fR, l_fR, l_fS - 2 * l_fR, 0.05f, 0.06f, l_fPb, 0.62f);
        l_fnSolid(l_oB.m_fX + l_fS - l_fR, l_oB.m_fY + l_fR, l_fR, l_fS - 2 * l_fR, 0.05f, 0.06f, l_fPb, 0.62f);
        const int l_iHx = l_oB.m_iTurn != 0 ? l_oB.m_iTurn : l_oB.m_iDx;   // the head's way: left / right (a step aside, a turn)
        const float l_fCr = l_bLit ? 1.0f : 0.92f, l_fCg = l_bLit ? 0.82f : 0.92f, l_fCb = l_bLit ? 0.35f : 0.88f, l_fCa = l_bLit ? 1.0f : 0.85f;
        const int l_iBars = 7;
        const float l_fU = l_fS * 0.055f, l_fMid = l_fS * 0.5f;
        for (int l_iK = 0; l_iK < l_iBars; l_iK++) {   // the head: bars narrowing toward its point
            const float l_fLen = l_fS * 0.56f * (1.0f - (float)l_iK / (float)l_iBars);
            const float l_fOff = l_fS * 0.30f + l_fU * (float)l_iK;
            if (l_oB.m_iDy != 0) {
                const float l_fY = l_oB.m_iDy < 0 ? l_oB.m_fY + l_fS - l_fOff - l_fU : l_oB.m_fY + l_fOff;
                l_fnSolid(l_oB.m_fX + l_fMid - l_fLen * 0.5f, l_fY, l_fLen, l_fU, l_fCr, l_fCg, l_fCb, l_fCa);
            } else {
                const float l_fX = l_iHx < 0 ? l_oB.m_fX + l_fS - l_fOff - l_fU : l_oB.m_fX + l_fOff;
                l_fnSolid(l_fX, l_oB.m_fY + l_fMid - l_fLen * 0.5f, l_fU, l_fLen, l_fCr, l_fCg, l_fCb, l_fCa);
            }
        }
        if (l_oB.m_iDy != 0) {   // a step forward / back: a straight shaft behind the head
            const float l_fY = l_oB.m_iDy < 0 ? l_oB.m_fY + l_fS * 0.70f - l_fU : l_oB.m_fY + l_fS * 0.12f;
            l_fnSolid(l_oB.m_fX + l_fMid - l_fU, l_fY, l_fU * 2.0f, l_fS * 0.18f, l_fCr, l_fCg, l_fCb, l_fCa);
        } else if (l_oB.m_iTurn == 0) {   // a step aside: the same, lying
            const float l_fX = l_oB.m_iDx < 0 ? l_oB.m_fX + l_fS * 0.70f - l_fU : l_oB.m_fX + l_fS * 0.12f;
            l_fnSolid(l_fX, l_oB.m_fY + l_fMid - l_fU, l_fS * 0.18f, l_fU * 2.0f, l_fCr, l_fCg, l_fCb, l_fCa);
        } else {                 // a turn: a tail curling down behind the head
            const float l_fSide = l_iHx < 0 ? 1.0f : -1.0f;
            const float l_fX0 = l_iHx < 0 ? l_oB.m_fX + l_fS * 0.70f : l_oB.m_fX + l_fS * 0.30f - l_fU * 2.0f;
            l_fnSolid(l_fX0, l_oB.m_fY + l_fMid - l_fU, l_fU * 2.0f, l_fU * 2.0f, l_fCr, l_fCg, l_fCb, l_fCa);
            l_fnSolid(l_fX0 + l_fSide * l_fU * 1.5f, l_oB.m_fY + l_fMid + l_fU, l_fU * 2.0f, l_fU * 2.0f, l_fCr, l_fCg, l_fCb, l_fCa);
            l_fnSolid(l_fX0 + l_fSide * l_fU * 2.5f, l_oB.m_fY + l_fMid + l_fU * 3.0f, l_fU * 2.0f, l_fU * 2.5f, l_fCr, l_fCg, l_fCb, l_fCa);
        }
    }
}

// ---- System > Debug: gameplay, saved (docs/gameplay/29 §2) ----------------------------------------------------------
// What the window changes (the view, the first-person camera, the fog) goes into settings.json "gameplayDebug" and is
// put back when the game starts; Set all to default goes back to stage3d.json's. A scenario starts from stage3d.json's.

nlohmann::json cGame::f_GameplayDebugToJson() const {
    nlohmann::json l_jJ = nlohmann::json::object();
    l_jJ[toms::field::g_pszViewMode] = m_bFirstPerson ? toms::view_mode::g_pszFirstPerson : toms::view_mode::g_pszAbove;
    l_jJ[toms::field::g_pszCamera] = {{toms::field::g_pszCamera, m_iFpCamPreset}, {toms::field::g_pszEyeHeight, m_oFpCam.m_fEye}, {toms::field::g_pszBack, m_oFpCam.m_fBack},
                                       {toms::field::g_pszPitch, m_oFpCam.m_fPitch}, {toms::field::g_pszFov, m_oFpCam.m_fFov},
                                       {toms::field::g_pszShowHero, m_bFpShowHero}, {toms::field::g_pszHeroHeight, m_oFpCam.m_fHeroHeight},
                                       {toms::field::g_pszHeroAhead, m_oFpCam.m_fHeroAhead}, {toms::field::g_pszSeeThrough, m_bFpSeeThrough},
                                       {toms::field::g_pszSeeThroughSize, m_oFpCam.m_fSeeThroughSize}};
    l_jJ[toms::field::g_pszMiniMap] = {{toms::field::g_pszOn, m_bMiniMapOn}, {toms::field::g_pszRadius, m_iMiniMapRadius}};
    l_jJ[toms::field::g_pszFog] = {{toms::field::g_pszOn, m_oFog.m_bOn}, {toms::field::g_pszClearRadius, m_oFog.m_fClear}, {toms::field::g_pszFadeRadius, m_oFog.m_fFade},
                                    {toms::field::g_pszSeenBright, m_oFog.m_fSeenBright},
                                    {toms::field::g_pszMode, m_oFog.m_bCheap ? toms::fog_mode::g_pszCheap : toms::fog_mode::g_pszSmooth},
                                    {toms::field::g_pszColor, {m_oFog.m_v3Color.r, m_oFog.m_v3Color.g, m_oFog.m_v3Color.b}}};
    return l_jJ;
}

void cGame::f_ApplyGameplayDebug(const nlohmann::json& l_jJ) {
    f_LoadFogSettings();   // stage3d.json's first: a value the file does not have stays at it
    f_LoadFpCamera(-1);
    f_SetFirstPerson(m_oS3.m_bFpDefault);   // the default view (stage3d.json firstPerson "default"; the owner, 2026-12-02: first person)
    m_bFpShowHero = f_FirstPersonJson().value(toms::field::g_pszShowHero, true);
    m_bFpSeeThrough = f_FirstPersonJson().value(toms::field::g_pszSeeThrough, true);
    m_bMiniMapOn = m_oS3.m_bMiniMapOn;
    m_iMiniMapRadius = m_oS3.m_iMiniMapRadius;
    if (!l_jJ.is_object() || l_jJ.empty()) return;
    if (l_jJ.contains(toms::field::g_pszViewMode))
        f_SetFirstPerson(l_jJ.value(toms::field::g_pszViewMode, std::string(toms::view_mode::g_pszAbove)) == toms::view_mode::g_pszFirstPerson);
    const nlohmann::json l_jC = l_jJ.value(toms::field::g_pszCamera, nlohmann::json::object());
    if (l_jC.is_object()) {
        if (l_jC.contains(toms::field::g_pszCamera) && l_jC[toms::field::g_pszCamera].is_number_integer()) f_LoadFpCamera(l_jC[toms::field::g_pszCamera].get<int>());
        m_oFpCam.m_fEye = std::clamp(l_jC.value(toms::field::g_pszEyeHeight, m_oFpCam.m_fEye), 0.2f, 8.0f);
        m_oFpCam.m_fBack = std::clamp(l_jC.value(toms::field::g_pszBack, m_oFpCam.m_fBack), 0.0f, 6.0f);
        m_oFpCam.m_fPitch = std::clamp(l_jC.value(toms::field::g_pszPitch, m_oFpCam.m_fPitch), -30.0f, 89.0f);
        m_oFpCam.m_fFov = std::clamp(l_jC.value(toms::field::g_pszFov, m_oFpCam.m_fFov), 30.0f, 110.0f);
        m_bFpShowHero = l_jC.value(toms::field::g_pszShowHero, m_bFpShowHero);
        m_bFpSeeThrough = l_jC.value(toms::field::g_pszSeeThrough, m_bFpSeeThrough);
        m_oFpCam.m_fSeeThroughSize = std::clamp(l_jC.value(toms::field::g_pszSeeThroughSize, m_oFpCam.m_fSeeThroughSize), 0.2f, 5.0f);
        m_oFpCam.m_fHeroHeight = std::clamp(l_jC.value(toms::field::g_pszHeroHeight, m_oFpCam.m_fHeroHeight), 0.2f, 3.0f);
        m_oFpCam.m_fHeroAhead = std::clamp(l_jC.value(toms::field::g_pszHeroAhead, m_oFpCam.m_fHeroAhead), -1.0f, 2.0f);
    }
    const nlohmann::json l_jMm = l_jJ.value(toms::field::g_pszMiniMap, nlohmann::json::object());
    if (l_jMm.is_object()) {
        m_bMiniMapOn = l_jMm.value(toms::field::g_pszOn, m_bMiniMapOn);
        m_iMiniMapRadius = std::clamp(l_jMm.value(toms::field::g_pszRadius, m_iMiniMapRadius), 1, 30);
    }
    const nlohmann::json l_jF = l_jJ.value(toms::field::g_pszFog, nlohmann::json::object());
    if (l_jF.is_object()) {
        m_oFog.m_bOn = l_jF.value(toms::field::g_pszOn, m_oFog.m_bOn);
        m_oFog.m_fClear = std::clamp(l_jF.value(toms::field::g_pszClearRadius, m_oFog.m_fClear), 0.0f, 50.0f);
        m_oFog.m_fFade = std::max(m_oFog.m_fClear, std::min(60.0f, l_jF.value(toms::field::g_pszFadeRadius, m_oFog.m_fFade)));
        m_oFog.m_fSeenBright = std::clamp(l_jF.value(toms::field::g_pszSeenBright, m_oFog.m_fSeenBright), 0.0f, 1.0f);
        m_oFog.m_bCheap = l_jF.value(toms::field::g_pszMode, std::string(m_oFog.m_bCheap ? toms::fog_mode::g_pszCheap : toms::fog_mode::g_pszSmooth)) == toms::fog_mode::g_pszCheap;
        const nlohmann::json l_jCol = l_jF.value(toms::field::g_pszColor, nlohmann::json());
        if (l_jCol.is_array() && l_jCol.size() >= 3 && l_jCol[0].is_number() && l_jCol[1].is_number() && l_jCol[2].is_number())
            m_oFog.m_v3Color = glm::vec3(l_jCol[0].get<float>(), l_jCol[1].get<float>(), l_jCol[2].get<float>());
    }
}

void cGame::f_LoadGameplayDebugSettings() {
    f_ApplyGameplayDebug(nlohmann::json::object());
    m_jGameplayDebugDefaults = f_GameplayDebugToJson();
    f_ApplyGameplayDebug(m_oSettings.m_jGameplayDebug);
    m_jGameplayDebugSaved = f_GameplayDebugToJson();
    m_fUiFontSaved = m_oSettings.m_fUiFontScale;
}

bool cGame::f_GameplayDebugUnsaved() const {
    return f_GameplayDebugToJson() != m_jGameplayDebugSaved || std::fabs(m_oSettings.m_fUiFontScale - m_fUiFontSaved) > 1e-4f;
}

// Save (the owner, 2026-11-30: "add a save button in gameplay setting, while click save button save the settings")
// Only what the player changed is kept (the owner, 2026-12-05: "a default setting file, and if [the] player change[s]
// it, create a player current setting"): stage3d.json stays the defaults, and a later change to it reaches every player
// for each value they never touched. A camera place other than the default one is compared with that place's values.
void cGame::f_SaveGameplayDebug() {
    const nlohmann::json l_jNow = f_GameplayDebugToJson();
    nlohmann::json l_jBase = m_jGameplayDebugDefaults;
    const nlohmann::json l_jCamNow = l_jNow.value(toms::field::g_pszCamera, nlohmann::json::object());
    nlohmann::json& l_jCamBase = l_jBase[toms::field::g_pszCamera];
    if (l_jCamNow.contains(toms::field::g_pszCamera) && l_jCamBase.is_object() && l_jCamNow[toms::field::g_pszCamera] != l_jCamBase.value(toms::field::g_pszCamera, nlohmann::json())) {
        const sFpCamera l_oCam = f_FpCameraOfPreset(l_jCamNow[toms::field::g_pszCamera].get<int>());
        l_jCamBase[toms::field::g_pszEyeHeight] = l_oCam.m_fEye;
        l_jCamBase[toms::field::g_pszBack] = l_oCam.m_fBack;
        l_jCamBase[toms::field::g_pszPitch] = l_oCam.m_fPitch;
        l_jCamBase[toms::field::g_pszFov] = l_oCam.m_fFov;
        l_jCamBase[toms::field::g_pszHeroHeight] = l_oCam.m_fHeroHeight;
        l_jCamBase[toms::field::g_pszHeroAhead] = l_oCam.m_fHeroAhead;
        l_jCamBase[toms::field::g_pszSeeThroughSize] = l_oCam.m_fSeeThroughSize;
    }
    std::function<nlohmann::json(const nlohmann::json&, const nlohmann::json&)> l_fnChanged =
        [&](const nlohmann::json& l_jA, const nlohmann::json& l_jB) {
            nlohmann::json l_jOut = nlohmann::json::object();
            for (auto l_itIt = l_jA.begin(); l_itIt != l_jA.end(); ++l_itIt) {
                const nlohmann::json l_jOld = l_jB.is_object() ? l_jB.value(l_itIt.key(), nlohmann::json()) : nlohmann::json();
                if (l_itIt.value().is_object() && l_jOld.is_object()) {
                    nlohmann::json l_jSub = l_fnChanged(l_itIt.value(), l_jOld);
                    if (!l_jSub.empty()) l_jOut[l_itIt.key()] = std::move(l_jSub);
                } else if (l_itIt.value() != l_jOld) {
                    l_jOut[l_itIt.key()] = l_itIt.value();
                }
            }
            return l_jOut;
        };
    m_oSettings.m_jGameplayDebug = l_fnChanged(l_jNow, l_jBase);
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
    m_jGameplayDebugSaved = l_jNow;
    m_fUiFontSaved = m_oSettings.m_fUiFontScale;
}

void cGame::f_ResetGameplayDebug() {
    f_ApplyGameplayDebug(nlohmann::json::object());
    m_oSettings.m_fUiFontScale = toms::sGameSettings{}.m_fUiFontScale;
}

// ---- The mini map (docs/gameplay/29 §3b) ----------------------------------------------------------------------------
// The owner, 2026-12-02: "a mini map in [the] 3D view ... all monsters and items will become a question icon, and [its]
// view range is adjustable". A square at the screen's top left (stage3d.json "miniMap": size, x, y, alpha), north up,
// m_iMiniMapRadius tiles round the hero: the walls and the ground of the tiles seen (the fog's memory; all with no fog),
// doors in their key's colour, stairs as a gold (up) or blue (down) triangle, the hero as an arrow (his way in first
// person, a dot from above), and every monster, item, person and event as a question mark.
void cGame::f_DrawMiniMap() {
    m_iMiniMapMarks = 0;
    if (!m_pRen || !m_bMiniMapOn || m_oSt.m_iWidth <= 0 || m_oSt.m_iHeight <= 0) return;
    auto l_fnSolid = [&](float l_fX, float l_fY, float l_fW, float l_fH, float l_fR, float l_fG, float l_fB, float l_fA) {
        sQuad l_oQ; l_oQ.m_arrRect[0] = l_fX; l_oQ.m_arrRect[1] = l_fY; l_oQ.m_arrRect[2] = l_fW; l_oQ.m_arrRect[3] = l_fH;
        l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1; l_oQ.m_bSolid = true;
        l_oQ.m_arrTint[0] = l_fR; l_oQ.m_arrTint[1] = l_fG; l_oQ.m_arrTint[2] = l_fB; l_oQ.m_arrTint[3] = l_fA;
        m_pRen->f_DrawSprite(l_oQ);
    };
    const int l_iR = std::clamp(m_iMiniMapRadius, 1, 30), l_iN = 2 * l_iR + 1;
    const float l_fS = m_oS3.m_fMiniMapSize, l_fX0 = m_oS3.m_fMiniMapX, l_fY0 = m_oS3.m_fMiniMapY, l_fA = m_oS3.m_fMiniMapAlpha;
    const float l_fC = l_fS / (float)l_iN;   // a tile's side
    // the gold frame: four strips round it (one square under it would show through its see-through dark)
    l_fnSolid(l_fX0 - 3.0f, l_fY0 - 3.0f, l_fS + 6.0f, 3.0f, 0.62f, 0.50f, 0.28f, l_fA);
    l_fnSolid(l_fX0 - 3.0f, l_fY0 + l_fS, l_fS + 6.0f, 3.0f, 0.62f, 0.50f, 0.28f, l_fA);
    l_fnSolid(l_fX0 - 3.0f, l_fY0, 3.0f, l_fS, 0.62f, 0.50f, 0.28f, l_fA);
    l_fnSolid(l_fX0 + l_fS, l_fY0, 3.0f, l_fS, 0.62f, 0.50f, 0.28f, l_fA);
    // (the colours are linear, as the sprites blend: 0.2 reads as about half grey on the screen)
    l_fnSolid(l_fX0, l_fY0, l_fS, l_fS, 0.0f, 0.0f, 0.004f, l_fA);                                // never seen: dark
    const std::vector<uint8_t>* l_pSeen = f_FogOn() ? &f_FogSeenOfFloor() : nullptr;
    auto l_fnSeen = [&](int l_iX, int l_iY) {
        return !l_pSeen || (*l_pSeen)[(size_t)l_iY * (size_t)m_oSt.m_iWidth + (size_t)l_iX] >= 128;
    };
    auto l_fnIn = [&](int l_iX, int l_iY) {   // on the map, in the range, seen
        return l_iX >= 0 && l_iY >= 0 && l_iX < m_oSt.m_iWidth && l_iY < m_oSt.m_iHeight && std::abs(l_iX - m_oPl.m_iX) <= l_iR &&
               std::abs(l_iY - m_oPl.m_iY) <= l_iR && l_fnSeen(l_iX, l_iY);
    };
    auto l_fnCellX = [&](int l_iX) { return l_fX0 + (float)(l_iX - m_oPl.m_iX + l_iR) * l_fC; };
    auto l_fnCellY = [&](int l_iY) { return l_fY0 + (float)(l_iY - m_oPl.m_iY + l_iR) * l_fC; };
    // a triangle of bars in a cell (a stair's way, the hero's arrow): way 0 north, 1 east, 2 south, 3 west
    auto l_fnTriangle = [&](float l_fX, float l_fY, int l_iWay, float l_fR, float l_fG, float l_fB) {
        const int l_iBars = 5;
        const float l_fU = l_fC * 0.12f;
        for (int l_iK = 0; l_iK < l_iBars; l_iK++) {
            const float l_fLen = l_fC * 0.7f * (float)(l_iK + 1) / (float)l_iBars, l_fOff = l_fC * 0.2f + l_fU * (float)l_iK;
            if (l_iWay == 0) l_fnSolid(l_fX + (l_fC - l_fLen) * 0.5f, l_fY + l_fOff, l_fLen, l_fU, l_fR, l_fG, l_fB, l_fA);
            else if (l_iWay == 2) l_fnSolid(l_fX + (l_fC - l_fLen) * 0.5f, l_fY + l_fC - l_fOff - l_fU, l_fLen, l_fU, l_fR, l_fG, l_fB, l_fA);
            else if (l_iWay == 3) l_fnSolid(l_fX + l_fOff, l_fY + (l_fC - l_fLen) * 0.5f, l_fU, l_fLen, l_fR, l_fG, l_fB, l_fA);
            else l_fnSolid(l_fX + l_fC - l_fOff - l_fU, l_fY + (l_fC - l_fLen) * 0.5f, l_fU, l_fLen, l_fR, l_fG, l_fB, l_fA);
        }
    };
    const std::vector<uint8_t>& l_vWalked = f_WalkedOfFloor();   // where he has been: green (the owner, 2026-12-02)
    // the tiles
    for (int l_iY = m_oPl.m_iY - l_iR; l_iY <= m_oPl.m_iY + l_iR; l_iY++)
        for (int l_iX = m_oPl.m_iX - l_iR; l_iX <= m_oPl.m_iX + l_iR; l_iX++) {
            if (!l_fnIn(l_iX, l_iY)) continue;
            const char l_cC = m_oSt.f_At(l_iX, l_iY);
            const float l_fX = l_fnCellX(l_iX), l_fY = l_fnCellY(l_iY);
            if (l_cC == '#') { l_fnSolid(l_fX, l_fY, l_fC, l_fC, 0.30f, 0.25f, 0.19f, l_fA); continue; }   // a wall: light stone
            if (l_vWalked[(size_t)l_iY * (size_t)m_oSt.m_iWidth + (size_t)l_iX] >= 128)
                l_fnSolid(l_fX, l_fY, l_fC, l_fC, m_oS3.m_v3MiniMapWalked.r, m_oS3.m_v3MiniMapWalked.g, m_oS3.m_v3MiniMapWalked.b, l_fA);   // walked: green
            else l_fnSolid(l_fX, l_fY, l_fC, l_fC, 0.035f, 0.028f, 0.022f, l_fA);                        // the ground: dark
            if (l_cC == 'y' || l_cC == 'b' || l_cC == 'r') {   // a door: a bar in its key's colour
                const float l_fDr = l_cC == 'b' ? 0.35f : 0.95f, l_fDg = l_cC == 'y' ? 0.80f : l_cC == 'b' ? 0.55f : 0.30f, l_fDb = l_cC == 'b' ? 1.0f : 0.25f;
                l_fnSolid(l_fX + l_fC * 0.15f, l_fY + l_fC * 0.35f, l_fC * 0.7f, l_fC * 0.3f, l_fDr, l_fDg, l_fDb, l_fA);
            } else if (l_cC == 'U') l_fnTriangle(l_fX, l_fY, 0, 1.0f, 0.82f, 0.3f);    // a stair up: gold
            else if (l_cC == 'D') l_fnTriangle(l_fX, l_fY, 2, 0.45f, 0.75f, 1.0f);    // a stair down: blue
        }
    // every monster, item, person and event: a question mark (what it is stays to be found)
    static const char* const l_arrQ[7] = {".###.", "#...#", "....#", "..##.", "..#..", ".....", "..#.."};
    for (const sEntity& l_oE : m_oSt.m_vEntities) {
        if (l_oE.m_bConsumed) continue;
        const std::string l_strK = l_oE.m_strKind.substr(0, l_oE.m_strKind.find(':'));
        if (l_strK == toms::field::g_pszDoor) continue;   // (doors are drawn with the tiles)
        if (l_oE.m_strKind.rfind(toms::key_prefix::g_pszCage, 0) == 0) continue;   // (a cage's bars: its villager is the mark)
        const int l_iX = l_oE.m_iX + (std::max(1, l_oE.m_oFp.m_iW) - 1) / 2, l_iY = l_oE.m_iY + (std::max(1, l_oE.m_oFp.m_iH) - 1) / 2;
        // a monster whose behaviour says "miniMap": "always" (one carrying treasure, docs/gameplay/31): in range even unseen
        const toms::cRunAway* l_pRun = f_RunAwayOf((int)(&l_oE - m_oSt.m_vEntities.data()));
        if (l_pRun && l_pRun->f_Params().m_bMiniMapAlways) {
            if (l_iX < 0 || l_iY < 0 || l_iX >= m_oSt.m_iWidth || l_iY >= m_oSt.m_iHeight || std::abs(l_iX - m_oPl.m_iX) > l_iR || std::abs(l_iY - m_oPl.m_iY) > l_iR) continue;
        } else if (!l_fnIn(l_iX, l_iY)) continue;
        const float l_fX = l_fnCellX(l_iX), l_fY = l_fnCellY(l_iY), l_fU = l_fC / 9.0f;
        l_fnSolid(l_fX + l_fU, l_fY + l_fU, l_fC - 2.0f * l_fU, l_fC - 2.0f * l_fU, 0.02f, 0.012f, 0.004f, l_fA);   // its plate
        for (int l_iRow = 0; l_iRow < 7; l_iRow++)
            for (int l_iCol = 0; l_iCol < 5; l_iCol++)
                if (l_arrQ[l_iRow][l_iCol] == '#')
                    l_fnSolid(l_fX + (2.0f + (float)l_iCol) * l_fU, l_fY + (1.0f + (float)l_iRow) * l_fU, l_fU, l_fU, 1.0f, 0.85f, 0.35f, l_fA);
        m_iMiniMapMarks++;
    }
    // the hero, in the middle: his way in first person, a dot from above
    const float l_fHx = l_fnCellX(m_oPl.m_iX), l_fHy = l_fnCellY(m_oPl.m_iY);
    if (m_bFirstPerson) l_fnTriangle(l_fHx, l_fHy, m_iFpFacing, 0.4f, 1.0f, 0.55f);
    else l_fnSolid(l_fHx + l_fC * 0.25f, l_fHy + l_fC * 0.25f, l_fC * 0.5f, l_fC * 0.5f, 0.4f, 1.0f, 0.55f, l_fA);
    // its - and + under it: a dark plate, a light bar (and a cross bar for +); the one pressed last lit gold a moment
    const std::vector<sMiniMapButton> l_vB = f_MiniMapButtons();
    for (size_t l_nI = 0; l_nI < l_vB.size(); l_nI++) {
        const sMiniMapButton& l_oB = l_vB[l_nI];
        const bool l_bLit = (int)l_nI == m_iMiniMapLit && m_iMiniMapLitMs > 0;
        const bool l_bEnd = (l_oB.m_iStep < 0 && m_iMiniMapRadius <= 1) || (l_oB.m_iStep > 0 && m_iMiniMapRadius >= 15);   // nothing more that way
        l_fnSolid(l_oB.m_fX, l_oB.m_fY, l_oB.m_fS, l_oB.m_fS, 0.62f, 0.50f, 0.28f, l_fA);                                  // its gold edge
        l_fnSolid(l_oB.m_fX + 2.0f, l_oB.m_fY + 2.0f, l_oB.m_fS - 4.0f, l_oB.m_fS - 4.0f, 0.01f, 0.01f, 0.015f, l_fA);   // its plate
        const float l_fGr = l_bLit ? 1.0f : 0.85f, l_fGg = l_bLit ? 0.82f : 0.85f, l_fGb = l_bLit ? 0.35f : 0.82f, l_fGa = l_bEnd ? 0.3f : 1.0f;
        const float l_fBar = l_oB.m_fS * 0.56f, l_fThick = std::max(2.0f, l_oB.m_fS * 0.14f);
        l_fnSolid(l_oB.m_fX + (l_oB.m_fS - l_fBar) * 0.5f, l_oB.m_fY + (l_oB.m_fS - l_fThick) * 0.5f, l_fBar, l_fThick, l_fGr, l_fGg, l_fGb, l_fGa);
        if (l_oB.m_iStep > 0) l_fnSolid(l_oB.m_fX + (l_oB.m_fS - l_fThick) * 0.5f, l_oB.m_fY + (l_oB.m_fS - l_fBar) * 0.5f, l_fThick, l_fBar, l_fGr, l_fGg, l_fGb, l_fGa);
    }
}

std::vector<cGame::sMiniMapButton> cGame::f_MiniMapButtons() const {
    // two squares under the map's right end: - then +
    const float l_fS = std::max(24.0f, m_oS3.m_fMiniMapSize * 0.16f), l_fGap = 6.0f;
    const float l_fY = m_oS3.m_fMiniMapY + m_oS3.m_fMiniMapSize + 3.0f + l_fGap;
    const float l_fRight = m_oS3.m_fMiniMapX + m_oS3.m_fMiniMapSize + 3.0f;
    return {{l_fRight - 2.0f * l_fS - l_fGap, l_fY, l_fS, -1}, {l_fRight - l_fS, l_fY, l_fS, 1}};
}

void cGame::f_SetMiniMapRadius(int l_iRadius) {
    m_iMiniMapRadius = std::clamp(l_iRadius, 1, 15);
    // kept at once, alone (the rest of Debug: gameplay waits for its Save): settings.json "gameplayDebug" "miniMap"
    const nlohmann::json l_jMm = {{toms::field::g_pszOn, m_bMiniMapOn}, {toms::field::g_pszRadius, m_iMiniMapRadius}};
    if (!m_oSettings.m_jGameplayDebug.is_object()) m_oSettings.m_jGameplayDebug = nlohmann::json::object();
    m_oSettings.m_jGameplayDebug[toms::field::g_pszMiniMap] = l_jMm;
    if (m_jGameplayDebugSaved.is_object()) m_jGameplayDebugSaved[toms::field::g_pszMiniMap] = l_jMm;
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
}

bool cGame::f_MiniMapPress(float l_fPx, float l_fPy) {
    if (!m_bMiniMapOn || !m_bWalk3DOn) return false;
    const std::vector<sMiniMapButton> l_vB = f_MiniMapButtons();
    for (size_t l_nI = 0; l_nI < l_vB.size(); l_nI++) {
        const sMiniMapButton& l_oB = l_vB[l_nI];
        if (l_fPx < l_oB.m_fX || l_fPy < l_oB.m_fY || l_fPx > l_oB.m_fX + l_oB.m_fS || l_fPy > l_oB.m_fY + l_oB.m_fS) continue;
        f_SetMiniMapRadius(m_iMiniMapRadius + l_oB.m_iStep);
        m_iMiniMapLit = (int)l_nI;
        m_iMiniMapLitMs = 160;
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        return true;
    }
    // on the map itself: taken, so a click there does not walk to the floor tile behind it
    const float l_fX0 = m_oS3.m_fMiniMapX - 3.0f, l_fY0 = m_oS3.m_fMiniMapY - 3.0f, l_fS = m_oS3.m_fMiniMapSize + 6.0f;
    return l_fPx >= l_fX0 && l_fPy >= l_fY0 && l_fPx <= l_fX0 + l_fS && l_fPy <= l_fY0 + l_fS;
}
