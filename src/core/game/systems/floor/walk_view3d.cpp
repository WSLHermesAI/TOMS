// walk_view3d.cpp -- see walk_view3d.h: the 3D floor's settings, its camera and its mini map. Its other parts: walk_view3d/.
#include "walk_view3d.h"

#include "Audio.h"
#include "battle_state.h"
#include "dialogue_state.h"
#include "field_keys.h"
#include "file_gate_state.h"
#include "floor_air.h"
#include "floor_rules.h"
#include "floor_scenery.h"
#include "fp_pad.h"
#include "game_art.h"
#include "game_content.h"
#include "game_helpers.h"
#include "game_names.h"
#include "game_settings.h"
#include "gameplay_debug.h"
#include "graphics_options.h"
#include "hero_mover.h"
#include "localization.h"
#include "mini_map.h"
#include "names/real_names.h"
#include "overlays.h"
#include "player.h"
#include "real_look.h"
#include "render_iface.h"
#include "res_keys.h"
#include "resource_types.h"
#include "run_away.h"
#include "save_slots.h"
#include "scenario_state.h"
#include "scene_view.h"
#include "stage.h"
#include "stage_node.h"
#include "stair_links.h"
#include "text_keys.h"
#include "title_screen.h"
#include "walk_camera.h"
#include "walk_state.h"

#include <json.hpp>
#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

using namespace toms::game_detail;

// stage3d.json's values, read once (m_oS3): what the walking scene used to look up in the json every frame, per sprite.
void toms::cWalkView3D::f_LoadStage3DView() {
    m_oS3 = toms::sStage3DView{};
    m_oWalk.m_strWalk3DStageFor.clear();   // (the floor's row is made again)
    if (!m_oData.m_jStage3D.is_object()) return;
    const nlohmann::json& l_jJ = m_oData.m_jStage3D;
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
    const nlohmann::json l_jCull = l_fnObj(l_jJ, toms::field::g_pszCull);
    m_oS3.m_bCullView = l_jCull.value(toms::field::g_pszView, true);
    m_oS3.m_bCullFog = l_jCull.value(toms::field::g_pszFog, true);
    m_oS3.m_bInstancedWalls = l_jCull.value(toms::field::g_pszInstancedWalls, false);
    m_oMiniMap.f_LoadLook(l_fnObj(l_jJ, toms::field::g_pszMiniMap));   // the mini map's look (docs/gameplay/29 §3b)
    m_oMiniMap.f_SetOnRangeChanged([this](int) {   // its - / + pressed: kept at once, and the click
        m_oGameplayDebug.f_SaveMiniMapNow();
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    });
    m_oMiniMap.f_SetOnToggled([this](bool) {   // its on / off button (the owner, 2026-12-23): the same
        m_oGameplayDebug.f_SaveMiniMapNow();
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    });
    m_upCamera->f_LoadLook(l_fnObj(l_jJ, toms::field::g_pszCameraLevels));   // (docs/gameplay/45)
    m_upCamera->f_SetLevel((toms::eCameraLevel)m_oSettings.m_iCameraLevel);
    m_oFpPad.f_LoadLook(l_fnObj(l_jFp, toms::field::g_pszPad));   // the first-person arrows' size (docs/gameplay/29 §1)
    m_oFpPad.f_SetOnStep([this](int l_iDx, int l_iDy) {   // a step arrow pressed: a step now, more while held (f_FpPadHeldDir)
        m_oMover.f_Cancel();
        if (l_iDy != 0) m_oMover.f_SetHeldY(l_iDy);
        else m_oMover.f_SetHeldX(l_iDx);
    });
    m_oFpPad.f_SetOnTurn([this](int l_iQuarters) { f_FpRotate(l_iQuarters); });   // a turn arrow: a quarter
    l_fnHeights(l_fnObj(l_jFp, toms::field::g_pszHeights), m_oS3.m_mapFpHeights);
    m_upScenery->f_Load(l_fnObj(l_jJ, toms::field::g_pszScenery));   // (docs/gameplay/44)
    m_oS3.m_strDefaultLook = l_jJ.value(toms::field::g_pszDefaultLook, std::string("castle"));
    const nlohmann::json l_jLooks = l_fnObj(l_jJ, toms::field::g_pszLooks);
    for (auto l_oIt = l_jLooks.begin(); l_oIt != l_jLooks.end(); ++l_oIt) {
        m_oS3.m_mapLooks[l_oIt.key()] = l_oIt->is_object() ? *l_oIt : nlohmann::json::object();
        glm::vec3 l_v3C(0.0f);
        if (l_oIt->is_object() && l_fnColor(*l_oIt, toms::field::g_pszFogColor, l_v3C)) m_oS3.m_mapFogColors[l_oIt.key()] = l_v3C;
    }
}

const nlohmann::json& toms::cWalkView3D::f_Walk3DStage() const {
    static const nlohmann::json l_jNone;
    if (!m_oData.m_jStage3D.is_object() || m_oSt.m_iWidth <= 0 || m_oSt.m_iHeight <= 0) return l_jNone;
    if (m_oOverlays.f_MainOpen()) return l_jNone;   // the main screen: outside the tower, no floor (docs/gameplay/27 §6)
    if (m_oGate.m_bOn) return l_jNone;   // the web: its look's textures still on their way (docs/engine/26 §4.2)
    // the look: the floor's theme where data/stage3d.json has it (its painted textures, its light), else the default
    const std::string l_strLook = m_oArt.f_LookOf(m_oSt);
    // the walls and the stairs only (a door or a monster's tile is ground): a door opening does not make the floor again
    std::string l_strWalls;
    l_strWalls.reserve((size_t)(m_oSt.m_iWidth * m_oSt.m_iHeight));
    for (int l_iY = 0; l_iY < m_oSt.m_iHeight; l_iY++)
        for (int l_iX = 0; l_iX < m_oSt.m_iWidth; l_iX++) {
            const char l_cC = m_oSt.f_At(l_iX, l_iY);
            l_strWalls += l_cC == '#' || l_cC == 'U' || l_cC == 'D' ? l_cC : '.';   // walls, and the stairs' steps
        }
    const bool l_bReal = toms::gfx::f_Resolve(m_oSettings.m_arrGfx.data(), m_bPhone).m_bRealArt;   // (docs/engine/34)
    // what the row is made of: the same as the last frame's, the same row (no json made, no text)
    const std::string l_strFor = m_oSt.m_strId + '|' + std::to_string(m_oSt.m_iWidth) + '|' + l_strLook + '|' + (m_oWalk.m_bFirstPerson ? '1' : '0') + (l_bReal ? 'R' : 'P') + (m_oSt.m_bSmoothWalls ? 's' : m_oS3.m_bInstancedWalls ? 'i' : 'm') + '|' + l_strWalls;
    if (l_strFor == m_oWalk.m_strWalk3DStageFor) return m_oWalk.m_jWalk3DStage;
    const auto l_itLook = m_oS3.m_mapLooks.find(l_strLook);
    nlohmann::json l_jRow = toms::f_RealRow(l_itLook != m_oS3.m_mapLooks.end() ? l_itLook->second : nlohmann::json::object(), l_bReal);
    std::vector<std::string> l_vWalls;
    for (int l_iY = 0; l_iY < m_oSt.m_iHeight; l_iY++) l_vWalls.push_back(l_strWalls.substr((size_t)(l_iY * m_oSt.m_iWidth), (size_t)m_oSt.m_iWidth));
    // the floor as a prop: its walls cast the sun's shadows (a "ground" casts none)
    const float l_fWallH = f_Walk3DWallHeight();
    nlohmann::json l_jFloor = {{toms::field::g_pszWalls, l_vWalls}, {toms::field::g_pszLook, l_strLook}, {toms::field::g_pszWallHeight, l_fWallH},
                               {toms::field::g_pszGroundRepeat, l_jRow.value(toms::field::g_pszGroundRepeat, m_oS3.m_fGroundRepeat)}, {toms::field::g_pszStairShade, m_oS3.m_fStairShade}};
    if (m_oSt.m_bSmoothWalls) l_jFloor[toms::field::g_pszWallStyle] = toms::wall_style::g_pszSmooth;   // (docs/gameplay/38 §2)
    else if (m_oS3.m_bInstancedWalls) l_jFloor[toms::field::g_pszInstancedWalls] = true;   // (docs/gameplay/24 §8.2)
    nlohmann::json l_jScenery = nlohmann::json::array();   // its pools and steps go into the floor, its small things and the sea beside it
    f_BuildScenery(l_vWalls, l_strLook);
    m_upScenery->f_AddToRow(l_jFloor, l_jScenery);
    m_oWalk.m_strThingsKit = l_jRow.value(toms::field::g_pszKit, m_upScenery->f_Model());   // the item boxes and the nooks' figures too
    m_upAir->f_Set(l_jRow.value(toms::field::g_pszFloorAir, nlohmann::json()), l_vWalls);   // (docs/engine/34 §9)
    l_jRow.erase(toms::field::g_pszFloorAir);
    toms::f_RealScenery(l_jRow, l_jFloor, l_jScenery, m_upScenery->f_Flat());
    l_jRow[toms::field::g_pszProps] = nlohmann::json::array({{{toms::field::g_pszFloor, l_jFloor}, {toms::field::g_pszAt, {0, 0, 0}}}});
    for (nlohmann::json& l_jP : l_jScenery) l_jRow[toms::field::g_pszProps].push_back(std::move(l_jP));
    if (!m_oS3.m_strShadow.empty() && m_oS3.m_fSpriteShadow > 0.0f) l_jRow[toms::field::g_pszShadow] = m_oS3.m_strShadow;
    l_jRow[toms::field::g_pszSprites] = {{toms::field::g_pszGlow, m_oS3.m_fSpriteGlow}};
    l_jRow[toms::field::g_pszShadowBounds] = {{-1.0f, -1.2f * l_fWallH, -1.0f}, {m_oSt.m_iWidth + 1.0f, l_fWallH + 1.0f, m_oSt.m_iHeight + 1.0f}};   // (down: the stairs' pits)
    m_oWalk.m_jWalk3DStage = std::move(l_jRow);
    m_oWalk.m_strWalk3DStageKey = m_oWalk.m_jWalk3DStage.dump();
    m_oWalk.m_strWalk3DStageFor = l_strFor;
    return m_oWalk.m_jWalk3DStage;
}

const std::string& toms::cWalkView3D::f_Walk3DStageKey() const {
    static const std::string l_strNone;
    return f_Walk3DStage().is_null() ? l_strNone : m_oWalk.m_strWalk3DStageKey;
}

void toms::cWalkView3D::f_CycleViewScale() {
    std::vector<float> l_vScales = m_oS3.m_vViewScales;
    if (l_vScales.empty()) l_vScales = {1.0f, 1.5f, 2.0f, 3.0f};
    std::sort(l_vScales.begin(), l_vScales.end());
    float l_fNext = l_vScales.front();
    for (float l_fS : l_vScales) if (l_fS > m_oSettings.m_fViewScale + 0.001f) { l_fNext = l_fS; break; }
    m_oSettings.m_fViewScale = l_fNext;
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
}

void toms::cWalkView3D::f_CycleGfx(int l_iOption) {
    if (l_iOption < 0 || l_iOption >= toms::gfx::g_iCount) return;
    int& l_iChosen = m_oSettings.m_arrGfx[(size_t)l_iOption];
    l_iChosen = toms::gfx::f_Next(l_iOption, l_iChosen);
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
}

std::string toms::cWalkView3D::f_GfxRowText(int l_iOption) const {
    using namespace toms::gfx;
    if (l_iOption < 0 || l_iOption >= g_iCount) return std::string();
    const toms::cLocale& l_oL = m_oLocale;
    // a choice's words: 3D resolution 0 = the screen's, else its height; frame rate 0 = the screen's
    auto l_fnValue = [&](int l_iC) -> std::string {
        switch (l_iOption) {
            case g_iRes3D: return l_iC == 0 ? l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszGfxScreen) : std::to_string(g_arrRes3D[l_iC]);
            case g_iLighting: return l_oL.f_Tr(l_iC == 0 ? toms::SETTINGS_TEXT::g_pszGfxFull : toms::SETTINGS_TEXT::g_pszGfxSimple);
            case g_iStairLights: return g_arrStairLights[l_iC] == 0 ? l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszGfxNone) : std::to_string(g_arrStairLights[l_iC]);
            case g_iFrameRate: return l_iC == 0 ? l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszGfxScreen) : std::to_string(g_arrFrameRate[l_iC]);
            case g_iFog: return l_oL.f_Tr(l_iC == 0 ? toms::SETTINGS_TEXT::g_pszGfxSmooth : toms::SETTINGS_TEXT::g_pszGfxSimple);
            case g_iShadows: case g_iHdr: case g_iHaze: case g_iShade:
            case g_iRealArt: case g_iReflections: case g_iShafts: return l_oL.f_Tr(l_iC == 0 ? toms::SYSTEM_TEXT::g_pszOn : toms::SYSTEM_TEXT::g_pszOff);
            case g_iSunShadows: return l_oL.f_Tr(l_iC == 0 ? toms::SETTINGS_TEXT::g_pszGfxSharp : toms::SETTINGS_TEXT::g_pszGfxSimple);
            case g_iEdges: return g_arrEdges[l_iC] == 0 ? l_oL.f_Tr(toms::SYSTEM_TEXT::g_pszOff) : std::to_string(g_arrEdges[l_iC]) + "x";
            case g_iGlow: return l_oL.f_Tr(l_iC == 0 ? toms::SETTINGS_TEXT::g_pszGfxFull : l_iC == 1 ? toms::SETTINGS_TEXT::g_pszGfxHalf : toms::SYSTEM_TEXT::g_pszOff);
            case g_iGrass: return l_oL.f_Tr(l_iC == 0 ? toms::SETTINGS_TEXT::g_pszGfxThick : l_iC == 1 ? toms::SETTINGS_TEXT::g_pszGfxThin
                                            : l_iC == 2 ? toms::SETTINGS_TEXT::g_pszGfxFew : toms::SETTINGS_TEXT::g_pszGfxNone);
            case g_iTextSize: return l_oL.f_Tr(l_iC == 0 ? toms::SETTINGS_TEXT::g_pszGfxTextNormal : l_iC == 1 ? toms::SETTINGS_TEXT::g_pszGfxTextLarge
                                                                                              : toms::SETTINGS_TEXT::g_pszGfxTextExtra);
            default: return std::string();
        }
    };
    static const char* const l_arrLabels[g_iCount] = {toms::SETTINGS_TEXT::g_pszGfxRes3d, toms::SETTINGS_TEXT::g_pszGfxLighting,
                                                      toms::SETTINGS_TEXT::g_pszGfxStairLights, toms::SETTINGS_TEXT::g_pszGfxFrameRate,
                                                      toms::SETTINGS_TEXT::g_pszGfxFog, toms::SETTINGS_TEXT::g_pszGfxShadows,
                                                      toms::SETTINGS_TEXT::g_pszGfxSmoothEdges,
                                                      toms::SETTINGS_TEXT::g_pszGfxHdr, toms::SETTINGS_TEXT::g_pszGfxGlow, toms::SETTINGS_TEXT::g_pszGfxHaze,
                                                      toms::SETTINGS_TEXT::g_pszGfxContact, toms::SETTINGS_TEXT::g_pszGfxSunShadows, toms::SETTINGS_TEXT::g_pszGfxGrass,
                                                      toms::SETTINGS_TEXT::g_pszGfxRealArt, toms::SETTINGS_TEXT::g_pszGfxReflections, toms::SETTINGS_TEXT::g_pszGfxLightShafts,
                                                      toms::SETTINGS_TEXT::g_pszGfxTextSize};
    const int l_iAuto = l_iOption == g_iTextSize ? f_DefaultText(m_bPhone, m_iScreenShort) : f_Choice(l_iOption, -1, m_bPhone);
    const int l_iChosen = m_oSettings.m_arrGfx[(size_t)l_iOption];
    const std::string l_strValue = l_iChosen >= 0 ? l_fnValue(l_iChosen)
        : f_TrParam(l_oL.f_Tr(toms::SETTINGS_TEXT::g_pszGfxAuto), toms::field::g_pszX, l_fnValue(l_iAuto));
    return f_TrParam(l_oL.f_Tr(l_arrLabels[l_iOption]), toms::field::g_pszX, l_strValue);
}

void toms::cWalkView3D::f_SetSceneLoading(bool l_bLoading, int l_iDtMs) {
    if (!l_bLoading) { m_oWalk.m_iSceneLoadingMs = -1; return; }
    m_oWalk.m_iSceneLoadingMs = std::max(0, m_oWalk.m_iSceneLoadingMs) + std::max(0, l_iDtMs);
}

// A scene that takes a while to come (the floor's or the battle's 3D stage loading): after a short moment (a quick load
// shows nothing), twelve dots in a circle at the middle of the screen, the bright one going round, fading in.
void toms::cWalkView3D::f_DrawLoadingCircle() {
    const int l_iDelayMs = m_oS3.m_iLoadingDelayMs;
    if (m_oWalk.m_iSceneLoadingMs < l_iDelayMs || !m_pRen) return;
    m_pRen->f_SetNode(NODE_STAGE);
    const float l_fFade = std::min(1.0f, (float)(m_oWalk.m_iSceneLoadingMs - l_iDelayMs) / 300.0f);
    const float l_fCx = (float)m_pRen->f_Width() * 0.5f, l_fCy = (float)m_pRen->f_Height() * 0.5f;
    const float l_fR = 28.0f, l_fDot = 9.0f;
    const float l_fTurn = (float)std::fmod((double)m_oWalk.m_iSceneLoadingMs / 1000.0, 1.0);   // one turn a second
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

glm::vec2 toms::cWalkView3D::f_Walk3DToDesign(const glm::vec3& l_v3P, bool& l_bOk) const {
    l_bOk = false;
    if (!m_pRen || m_oWalk.m_v2Walk3DDevice.x <= 0.0f || m_oWalk.m_v4Walk3DDesign.z <= 0.0f || m_oWalk.m_v4Walk3DDesign.w <= 0.0f) return glm::vec2(0.0f);
    const glm::vec4 l_v4C = m_oWalk.m_mat4Walk3DViewProj * glm::vec4(l_v3P, 1.0f);
    if (l_v4C.w <= 1e-4f) return glm::vec2(0.0f);
    l_bOk = true;
    const glm::vec2 l_v2Dev((l_v4C.x / l_v4C.w * 0.5f + 0.5f) * m_oWalk.m_v2Walk3DDevice.x, (0.5f - l_v4C.y / l_v4C.w * 0.5f) * m_oWalk.m_v2Walk3DDevice.y);
    return glm::vec2((l_v2Dev.x - m_oWalk.m_v4Walk3DDesign.x) / m_oWalk.m_v4Walk3DDesign.z * (float)m_pRen->f_Width(),
                     (l_v2Dev.y - m_oWalk.m_v4Walk3DDesign.y) / m_oWalk.m_v4Walk3DDesign.w * (float)m_pRen->f_Height());
}

// W38 off the screen: a stair that just opened and is not in view gets a gold badge at the screen's edge, its arrow
// pointing the way to it (on the screen, over the 3D floor).
void toms::cWalkView3D::f_DrawWalk3DStairPointer() {
    if (m_oOverlays.f_ModalActive()) return;   // (over a scene or a dialog it would blink on top)
    const glm::vec4 l_v4Area = m_oMiniMap.f_Split() ? m_oMiniMap.f_GameArea() : glm::vec4(0.0f, 0.0f, (float)m_pRen->f_Width(), (float)m_pRen->f_Height());
    const float l_fW = l_v4Area.z, l_fH = l_v4Area.w, l_fU = 3.0f, l_fM = 40.0f;
    auto l_fnSolid = [&](float l_fX, float l_fY, float l_fSw, float l_fSh, float l_fR, float l_fG, float l_fB, float l_fA) {
        sQuad l_oQ; l_oQ.m_arrRect[0] = l_fX; l_oQ.m_arrRect[1] = l_fY; l_oQ.m_arrRect[2] = l_fSw; l_oQ.m_arrRect[3] = l_fSh;
        l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1; l_oQ.m_bSolid = true;
        l_oQ.m_arrTint[0] = l_fR; l_oQ.m_arrTint[1] = l_fG; l_oQ.m_arrTint[2] = l_fB; l_oQ.m_arrTint[3] = l_fA;
        m_pRen->f_DrawSprite(l_oQ);
    };
    for (const toms::sStairLink& l_oS : m_oSt.m_vStairs) {
        if (!m_oFloorRules.f_StairJustOpened(m_oSt.m_strId, l_oS) || l_oS.m_iX < 0) continue;
        bool l_bOk = false;
        const glm::vec2 l_v2P = f_Walk3DToDesign(glm::vec3(l_oS.m_iX + 0.5f, 0.0f, l_oS.m_iY + 0.5f), l_bOk);
        if (l_bOk && l_v2P.x >= l_v4Area.x && l_v2P.x <= l_v4Area.x + l_fW && l_v2P.y >= l_v4Area.y && l_v2P.y <= l_v4Area.y + l_fH) continue;   // in view: its own arrow
        const glm::vec2 l_v2C(l_v4Area.x + l_fW * 0.5f, l_v4Area.y + l_fH * 0.5f);
        const glm::vec2 l_v2D = l_bOk ? l_v2P - l_v2C : glm::vec2(0.0f, -1.0f);
        if (glm::length(l_v2D) < 1e-3f) continue;
        // the badge on the screen's edge (a margin in), toward the stair
        const float l_fK = std::min((l_fW * 0.5f - l_fM) / std::max(1e-3f, std::fabs(l_v2D.x)), (l_fH * 0.5f - l_fM) / std::max(1e-3f, std::fabs(l_v2D.y)));
        const glm::vec2 l_v2B = l_v2C + l_v2D * l_fK;
        const bool l_bHoriz = std::fabs(l_v2D.x) * l_fH >= std::fabs(l_v2D.y) * l_fW;
        const int l_iSign = l_bHoriz ? (l_v2D.x > 0 ? 1 : -1) : (l_v2D.y > 0 ? 1 : -1);
        const float l_fBx = l_v2B.x - 8 * l_fU, l_fBy = l_v2B.y - 8 * l_fU;
        const float l_fPulse = 0.75f + 0.25f * std::sin((float)std::fmod(m_oWalk.m_dIdleClockMs, 800.0) / 800.0f * 6.2831853f);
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

bool toms::cWalkView3D::f_WalkSceneShown() const {
    if (m_oTitle.f_IsOpen() || m_oOverlays.f_EndingActive() || m_oOverlays.f_StoreModal()) return false;
    if ((m_iHideMask & 1) == 0 && (m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_iResultPauseMs > 0)) return false;
    if ((m_iHideMask & 2) == 0 && m_oOverlays.f_TalkShown()) return false;
    return true;
}

toms::sWalk3DCamera toms::cWalkView3D::f_Walk3DCamera(float l_fDtSeconds) {
    m_oFpPad.f_Update((int)(l_fDtSeconds * 1000.0f));
    m_oMiniMap.f_Update((int)(l_fDtSeconds * 1000.0f));
    if (!m_upAir->f_Empty()) {
        const std::shared_ptr<toms::res::cParticleRes> l_spFx = m_fnAirFx ? m_fnAirFx() : nullptr;
        m_upAir->f_Update(l_fDtSeconds, glm::vec2(m_oPl.m_iX + 0.5f, m_oPl.m_iY + 0.5f), [&](const std::string& l_strFx) { return l_spFx ? l_spFx->f_Find(l_strFx) : nullptr; });
    }
    if (m_pRen) m_oMiniMap.f_SetScreen((float)m_pRen->f_Width(), (float)m_pRen->f_Height());
    m_upCamera->f_MoveButton(m_oMiniMap.f_Split(), m_oMiniMap.f_Split() ? m_oMiniMap.f_BesideAt() : glm::vec2(0.0f));
    const toms::sWalkCameraFrame l_oCamF = f_CameraFrame();   // its level now: close, normal, far, the whole floor (docs/gameplay/45)
    m_upCamera->f_Update(l_oCamF, l_fDtSeconds);
    if (m_oWalk.m_bFirstPerson) {   // at his eyes, facing his way; easing after a step and a turn (docs/gameplay/29)
        const glm::vec2 l_v2Hero(m_oPl.m_iX + 0.5f, m_oPl.m_iY + 0.5f);
        const float l_fDt = std::clamp(l_fDtSeconds, 0.0f, 0.25f);
        // how far back: as set, but never into a wall behind him (the tiles behind, one by one, while the eye is under the
        // walls' top); 0.4 m is the most a wall right behind him leaves
        float l_fBackMax = std::max(0.0f, m_oGameplayDebug.f_Camera().m_fBack);
        // its level: nearer or further along the line from his middle (a camera at his eyes, under 0.8 m back, stays)
        const float l_fMid = 0.5f * std::max(0.1f, m_oGameplayDebug.f_Camera().m_fHeroHeight), l_fLevel = l_fBackMax >= 0.8f ? m_upCamera->f_Scale() : 1.0f;
        const float l_fEye = std::max(0.2f, l_fMid + (m_oGameplayDebug.f_Camera().m_fEye - l_fMid) * l_fLevel);
        l_fBackMax *= l_fLevel;
        // (the hero shown with see-through walls: the camera keeps its place behind him, a wall there drawn half, so he is
        // never hidden by a wall right behind him, as on F01's first tile; the owner, 2026-12-05)
        if (!(m_oGameplayDebug.f_ShowHero() && m_oGameplayDebug.f_SeeThrough()) && l_fEye < f_Walk3DWallHeight() + 0.05f) {
            static const int l_arrFx[4] = {0, 1, 0, -1}, l_arrFy[4] = {-1, 0, 1, 0};
            float l_fFree = 0.4f;
            for (int l_iK = 1; l_iK <= 4 && l_fFree < l_fBackMax; l_iK++) {
                const int l_iX = m_oPl.m_iX - l_arrFx[m_oWalk.m_iFpFacing] * l_iK, l_iY = m_oPl.m_iY - l_arrFy[m_oWalk.m_iFpFacing] * l_iK;
                if (l_iX < 0 || l_iY < 0 || l_iX >= m_oSt.m_iWidth || l_iY >= m_oSt.m_iHeight || m_oSt.f_At(l_iX, l_iY) == '#') break;
                l_fFree += 1.0f;
            }
            l_fBackMax = std::min(l_fBackMax, l_fFree);
        }
        if (m_oWalk.m_strFpFloor != m_oSt.m_strId) {   // a new floor (or the view just switched): straight there
            m_oWalk.m_strFpFloor = m_oSt.m_strId;
            m_oWalk.m_v2FpPos = l_v2Hero;
            m_oWalk.m_fFpYaw = m_oWalk.m_fFpYawTarget;
            m_oWalk.m_fFpBackNow = l_fBackMax;
        } else {
            m_oWalk.m_fFpBackNow += (l_fBackMax - m_oWalk.m_fFpBackNow) * (1.0f - std::exp(-std::max(0.1f, m_oS3.m_fFpFollow) * l_fDt));
            m_oWalk.m_v2FpPos += (l_v2Hero - m_oWalk.m_v2FpPos) * (1.0f - std::exp(-std::max(0.1f, m_oS3.m_fFpFollow) * l_fDt));
            m_oWalk.m_fFpYaw += (m_oWalk.m_fFpYawTarget - m_oWalk.m_fFpYaw) * (1.0f - std::exp(-std::max(0.1f, m_oS3.m_fFpTurn) * l_fDt));
        }
        const float l_fYaw = glm::radians(m_oWalk.m_fFpYaw);
        const glm::vec3 l_v3Dir(std::sin(l_fYaw), 0.0f, -std::cos(l_fYaw));   // 0 north (-z), 90 east (+x)
        sWalk3DCamera l_oC;
        // behind the hero's tile middle and up (m_oGameplayDebug, F1 > View), looking down a little, so the tiles ahead show
        l_oC.m_v3Eye = glm::vec3(m_oWalk.m_v2FpPos.x, l_fEye, m_oWalk.m_v2FpPos.y) - l_v3Dir * m_oWalk.m_fFpBackNow;
        const float l_fPitch = glm::radians(std::clamp(m_oGameplayDebug.f_Camera().m_fPitch, -30.0f, 80.0f));
        l_oC.m_v3Look = l_oC.m_v3Eye + l_v3Dir * std::cos(l_fPitch) - glm::vec3(0.0f, std::sin(l_fPitch), 0.0f);
        l_oC.m_fFovYDeg = std::clamp(m_oGameplayDebug.f_Camera().m_fFov, 20.0f, 110.0f);
        {   // where it is going: at his tile, facing his way, as far back as it may be (§8.2)
            const float l_fYawT = glm::radians(m_oWalk.m_fFpYawTarget);
            const glm::vec3 l_v3DirT(std::sin(l_fYawT), 0.0f, -std::cos(l_fYawT));
            l_oC.m_v3EyeTarget = glm::vec3(l_v2Hero.x, l_fEye, l_v2Hero.y) - l_v3DirT * l_fBackMax;
            l_oC.m_v3LookTarget = l_oC.m_v3EyeTarget + l_v3DirT * std::cos(l_fPitch) - glm::vec3(0.0f, std::sin(l_fPitch), 0.0f);
            l_oC.m_u64PoseKey = f_Walk3DPoseKey(1, (int)std::lround(m_oWalk.m_fFpYawTarget), l_fBackMax, l_fEye + m_oGameplayDebug.f_Camera().m_fPitch * 7.0f + l_oC.m_fFovYDeg * 131.0f);
        }
        // the owner, 2026-12-02: "if [the] camera change[s] height or back … [and a] wall block[s] the vision to see the
        // character, make [the] wall half transparent": walls near the line from the eye to his middle, drawn half
        if (m_oGameplayDebug.f_SeeThrough() && m_oGameplayDebug.f_ShowHero() && m_oWalk.m_fFpBackNow >= 0.8f) {
            const glm::vec3 l_v3Hero(m_oWalk.m_v2FpPos.x + l_v3Dir.x * m_oGameplayDebug.f_Camera().m_fHeroAhead, std::max(0.1f, m_oGameplayDebug.f_Camera().m_fHeroHeight) * 0.5f,
                                     m_oWalk.m_v2FpPos.y + l_v3Dir.z * m_oGameplayDebug.f_Camera().m_fHeroAhead);
            // (seeThroughSize: the owner, 2026-12-02, "make [it] bigger 2x")
            l_oC.m_v4SeeThrough = glm::vec4(l_v3Hero, std::max(0.45f, m_oGameplayDebug.f_Camera().m_fHeroHeight * 0.65f) * std::max(0.1f, m_oGameplayDebug.f_Camera().m_fSeeThroughSize));
            l_oC.m_fSeeThroughAlpha = m_oS3.m_fFpSeeThroughAlpha;   // (the owner, 2026-12-02: "set alpha to 0.5")
        }
        m_upCamera->f_Overview(l_oC, l_oCamF);
        f_SplitView(l_oC);
        return l_oC;
    }
    const float l_fTurn = glm::radians(m_oSt.m_fCameraYaw);   // a floor seen turned (docs/gameplay/38 §2); 0: from the south
    const glm::vec3 l_v3Away(std::sin(l_fTurn), 0.0f, -std::cos(l_fTurn));
    const glm::vec3 l_v3Target = glm::vec3(m_oPl.m_iX + 0.5f, 0.6f, m_oPl.m_iY + 0.5f) + l_v3Away * m_oS3.m_fCamLookAhead;
    if (m_oWalk.m_strWalk3DFloor != m_oSt.m_strId) {   // a new floor: straight on the hero
        m_oWalk.m_strWalk3DFloor = m_oSt.m_strId;
        m_oWalk.m_v3Walk3DLook = l_v3Target;
    } else {
        const float l_fK = 1.0f - std::exp(-std::max(0.1f, m_oS3.m_fCamFollow) * std::clamp(l_fDtSeconds, 0.0f, 0.25f));
        m_oWalk.m_v3Walk3DLook += (l_v3Target - m_oWalk.m_v3Walk3DLook) * l_fK;
    }
    const float l_fPitch = glm::radians(std::clamp(m_oS3.m_fCamPitch, 10.0f, 89.0f));
    // Settings > View size: further back, more of the floor (x1.5 about 18 tiles across, x2 about 24, x3 about 36)
    const float l_fDist = std::max(2.0f, m_oS3.m_fCamDistance) * std::clamp(f_ViewScale(), 0.5f, 4.0f) * m_upCamera->f_Scale();   // (and its level: docs/gameplay/45)
    sWalk3DCamera l_oC;
    l_oC.m_v3Look = m_oWalk.m_v3Walk3DLook;
    const glm::vec3 l_v3Back = glm::vec3(0.0f, std::sin(l_fPitch) * l_fDist, 0.0f) - l_v3Away * (std::cos(l_fPitch) * l_fDist);
    l_oC.m_v3Eye = m_oWalk.m_v3Walk3DLook + l_v3Back;   // south of him, looking north (unless turned)
    l_oC.m_fFovYDeg = m_oS3.m_fCamFov;
    l_oC.m_v3LookTarget = l_v3Target;   // (where it is going, §8.2)
    l_oC.m_v3EyeTarget = l_v3Target + l_v3Back;
    l_oC.m_u64PoseKey = f_Walk3DPoseKey(2, (int)std::lround(m_oSt.m_fCameraYaw), l_fDist, m_oS3.m_fCamPitch + l_oC.m_fFovYDeg * 131.0f);
    m_upCamera->f_Overview(l_oC, l_oCamF);
    f_SplitView(l_oC);
    return l_oC;
}

// The split screen: the picture's middle in the half beside the map
void toms::cWalkView3D::f_SplitView(sWalk3DCamera& l_oC) const {
    if (!m_oMiniMap.f_Split()) return;
    l_oC.m_v2LensShift = m_oMiniMap.f_LensShift();
    l_oC.m_u64PoseKey = (l_oC.m_u64PoseKey ^ (m_oMiniMap.f_Tall() ? 0x5bd1e995ull : 0x1b873593ull)) | 1u;   // (its own walls to draw)
}

// What the camera's level is chosen from (walk_camera.h): who stands beside him, how open it is about him, a floor never seen.
toms::sWalkCameraFrame toms::cWalkView3D::f_CameraFrame() const {
    toms::sWalkCameraFrame l_oF;
    l_oF.m_strFloor = m_oSt.m_strId;
    l_oF.m_v2Hero = glm::ivec2(m_oPl.m_iX, m_oPl.m_iY);
    l_oF.m_v2Size = glm::ivec2(m_oSt.m_iWidth, m_oSt.m_iHeight);
    l_oF.m_fYaw = m_oWalk.m_bFirstPerson ? m_oWalk.m_fFpYaw : m_oSt.m_fCameraYaw;
    if (m_oWalk.m_v2Walk3DDevice.y > 0.0f) l_oF.m_fAspect = m_oWalk.m_v2Walk3DDevice.x / m_oWalk.m_v2Walk3DDevice.y;
    else if (m_pRen && m_pRen->f_Height() > 0) l_oF.m_fAspect = (float)m_pRen->f_Width() / (float)m_pRen->f_Height();
    if (m_oMiniMap.f_Split()) l_oF.m_v2Part = m_oMiniMap.f_Tall() ? glm::vec2(1.0f, 0.5f) : glm::vec2(0.5f, 1.0f);
    for (const sEntity& l_oE : m_oSt.m_vEntities) {
        if (l_oE.m_bConsumed || (l_oE.m_strKind.rfind(toms::key_prefix::g_pszMonster, 0) != 0 && l_oE.m_strKind.rfind(toms::key_prefix::g_pszNpc, 0) != 0)) continue;
        if (m_oPl.m_iX >= l_oE.m_iX - 1 && m_oPl.m_iX <= l_oE.m_iX + l_oE.m_oFp.m_iW && m_oPl.m_iY >= l_oE.m_iY - 1 && m_oPl.m_iY <= l_oE.m_iY + l_oE.m_oFp.m_iH) l_oF.m_bNear = true;
    }
    int l_iOpen = 0;
    for (int l_iY = -2; l_iY <= 2; l_iY++)
        for (int l_iX = -2; l_iX <= 2; l_iX++) {
            const int l_iTx = m_oPl.m_iX + l_iX, l_iTy = m_oPl.m_iY + l_iY;
            l_iOpen += l_iTx >= 0 && l_iTy >= 0 && l_iTx < m_oSt.m_iWidth && l_iTy < m_oSt.m_iHeight && m_oSt.f_At(l_iTx, l_iTy) != '#';
        }
    l_oF.m_fOpen = (float)l_iOpen / 25.0f;
    // never seen: no tile of it kept by the fog (a maze is there to be explored: no look at it whole)
    const auto l_itSeen = m_mapFogSeen.find(m_oSt.m_strId);
    l_oF.m_bNewFloor = !m_oSt.m_bSmoothWalls && (l_itSeen == m_mapFogSeen.end() || std::none_of(l_itSeen->second.begin(), l_itSeen->second.end(), [](uint8_t l_u8T) { return l_u8T != 0; }));
    l_oF.m_bFloorAllowed = m_oFloorRules.f_FloorCleared();
    return l_oF;
}

void toms::cWalkView3D::f_SaveCameraLevel() {
    m_oSettings.m_iCameraLevel = (int)m_upCamera->f_Level();
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
}

// The camera's key (§8.2): the floor, the hero's tile, the view (1 first person, 2 from above), its turn and its numbers.
uint64_t toms::cWalkView3D::f_Walk3DPoseKey(int l_iView, int l_iTurn, float l_fA, float l_fB) const {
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

void toms::cWalkView3D::f_SetWalk3DView(bool l_bOn, const glm::mat4& l_mat4ViewProj, const glm::vec2& l_v2Device, const glm::vec4& l_v4DesignInDevice) {
    m_oWalk.m_bWalk3DOn = l_bOn && m_pRen && m_pRen->f_SupportsWorld();
    if (!m_oWalk.m_bWalk3DOn) return;
    m_oWalk.m_mat4Walk3DViewProj = l_mat4ViewProj;
    m_oWalk.m_v2Walk3DDevice = l_v2Device;
    m_oWalk.m_v4Walk3DDesign = l_v4DesignInDevice;
}

// ---- The mini map (docs/gameplay/29 §3b): toms::cMiniMap (systems/ui/mini_map.h) -------------------------------------------
// The game only hands it the floor as it is this frame, and keeps what the player changes on it.
toms::sMiniMapFrame toms::cWalkView3D::f_MiniMapFrame() {
    toms::sMiniMapFrame l_oF;
    l_oF.m_pStage = &m_oSt;
    l_oF.m_iHeroX = m_oPl.m_iX;
    l_oF.m_iHeroY = m_oPl.m_iY;
    l_oF.m_bFirstPerson = m_oWalk.m_bFirstPerson;
    l_oF.m_iFacing = m_oWalk.m_iFpFacing;
    l_oF.m_fYaw = m_oWalk.m_bFirstPerson ? 0.0f : m_oSt.m_fCameraYaw;
    if (m_oSt.m_iWidth > 0 && m_oSt.m_iHeight > 0) {
        l_oF.m_pSeen = f_FogOn() ? &f_FogSeenOfFloor() : nullptr;
        l_oF.m_pWalked = &f_WalkedOfFloor();
    }
    l_oF.m_fnAlwaysShown = [this](int l_iEntity) {
        const toms::cRunAway* l_pRun = m_oFloorRules.f_RunAwayOf(l_iEntity);
        return l_pRun && l_pRun->f_Params().m_bMiniMapAlways;
    };
    l_oF.m_fnStairLocked = [this](int l_iStair) { return l_iStair >= 0 && l_iStair < (int)m_oSt.m_vStairs.size() && m_oFloorRules.f_StairLocked(m_oSt.m_vStairs[(size_t)l_iStair]); };
    l_oF.m_bShowUnseen = !m_oSt.m_bSmoothWalls && m_oFloorRules.f_FloorCleared();   // (docs/gameplay/45 §1; a maze is there to be explored)
    l_oF.m_fnWouldJoin = [this](int l_iEntity) { return m_oFloorRules.f_PackMarked(l_iEntity); };
    if (m_fnQuestTarget)
        l_oF.m_fnQuestTarget = [this](int l_iEntity) {
            if (l_iEntity < 0 || l_iEntity >= (int)m_oSt.m_vEntities.size()) return false;
            const sEntity& l_oE = m_oSt.m_vEntities[(size_t)l_iEntity];
            return l_oE.m_strKind.rfind(toms::key_prefix::g_pszMonster, 0) == 0 && m_fnQuestTarget(l_oE.m_strId);
        };
    return l_oF;
}

// ---- short answers (the header has only their lines: it names the types, it does not read them) ----

float toms::cWalkView3D::f_ViewScale() const { return m_oScenario.m_fScenarioViewScale > 0.0f ? m_oScenario.m_fScenarioViewScale : m_oSettings.m_fViewScale; }

int toms::cWalkView3D::f_FogSeenWidth(const std::string& l_strId) const { auto l_itIt = m_mapFogSeenWidth.find(l_strId); return l_itIt == m_mapFogSeenWidth.end() ? 0 : l_itIt->second; }

void toms::cWalkView3D::f_SetQuestTargetAsk(std::function<bool(const std::string&)> l_fn) { m_fnQuestTarget = std::move(l_fn); }
