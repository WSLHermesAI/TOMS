// gameplay_debug.cpp -- see gameplay_debug.h.
#include "gameplay_debug.h"

#include "field_keys.h"   // toms::field
#include "game_names.h"   // toms::view_mode, toms::fog_mode
#include "log.h"
#include "save_slots.h"   // toms::f_SettingsPath

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace toms {

void cGameplayDebug::f_LoadDefaults(const nlohmann::json& l_jStage3D) {
    m_bHaveStage3D = l_jStage3D.is_object();
    auto l_fnObj = [&](const char* l_pszKey) {
        const nlohmann::json l_jV = m_bHaveStage3D ? l_jStage3D.value(l_pszKey, nlohmann::json::object()) : nlohmann::json::object();
        return l_jV.is_object() ? l_jV : nlohmann::json::object();
    };
    m_jFirstPerson = l_fnObj(field::g_pszFirstPerson);
    m_jFog = l_fnObj(field::g_pszFog);
    f_LoadFog();
    f_LoadCamera(-1);
}

int cGameplayDebug::f_CameraCount() const {
    const nlohmann::json l_jList = m_jFirstPerson.value(field::g_pszCameras, nlohmann::json::array());
    return l_jList.is_array() ? (int)l_jList.size() : 0;
}

// One of firstPerson "cameras" (its eyeHeight, back, pitch, fov; a missing one: firstPerson's own). The values come
// from the data only (the owner, 2026-12-05: "a default setting file ... not hard code in the game"); a value the file
// lacks keeps sFpCamera's own (a broken file still shows something) and says so in the log.
sFpCamera cGameplayDebug::f_CameraOfPlace(int l_iPlace, int* l_pResolved) const {
    const nlohmann::json& l_jFp = m_jFirstPerson;
    const nlohmann::json l_jList = l_jFp.value(field::g_pszCameras, nlohmann::json::array());
    if (l_iPlace < 0) l_iPlace = l_jFp.value(field::g_pszCamera, 0);
    const int l_iN = l_jList.is_array() ? (int)l_jList.size() : 0;
    const int l_iP = l_iN > 0 ? std::clamp(l_iPlace, 0, l_iN - 1) : 0;
    if (l_pResolved) *l_pResolved = l_iP;
    const nlohmann::json l_jC = l_iN > 0 && l_jList[(size_t)l_iP].is_object() ? l_jList[(size_t)l_iP] : nlohmann::json::object();
    sFpCamera l_oCam;
    auto l_fnGet = [&](const char* l_pszKey, float& l_fOut) {
        if (l_jC.contains(l_pszKey) && l_jC[l_pszKey].is_number()) l_fOut = l_jC[l_pszKey].get<float>();
        else if (l_jFp.contains(l_pszKey) && l_jFp[l_pszKey].is_number()) l_fOut = l_jFp[l_pszKey].get<float>();
        else if (m_bHaveStage3D) TOMS_LOG_WARN("stage3d.json firstPerson: camera {} has no \"{}\"", l_iP, l_pszKey);
    };
    l_fnGet(field::g_pszEyeHeight, l_oCam.m_fEye);
    l_fnGet(field::g_pszBack, l_oCam.m_fBack);
    l_fnGet(field::g_pszPitch, l_oCam.m_fPitch);
    l_fnGet(field::g_pszFov, l_oCam.m_fFov);
    l_fnGet(field::g_pszHeroHeight, l_oCam.m_fHeroHeight);
    l_fnGet(field::g_pszHeroAhead, l_oCam.m_fHeroAhead);
    l_fnGet(field::g_pszSeeThroughSize, l_oCam.m_fSeeThroughSize);
    return l_oCam;
}

void cGameplayDebug::f_LoadFog() {
    m_oFog = sFogSettings{};
    const nlohmann::json& l_jF = m_jFog;
    if (!m_bHaveStage3D) return;
    m_oFog.m_bOn = l_jF.value(field::g_pszOn, true);
    m_oFog.m_fClear = std::max(0.0f, l_jF.value(field::g_pszClearRadius, 4.0f));
    m_oFog.m_fFade = std::max(m_oFog.m_fClear, l_jF.value(field::g_pszFadeRadius, 6.0f));
    m_oFog.m_fSeenBright = std::clamp(l_jF.value(field::g_pszSeenBright, 0.45f), 0.0f, 1.0f);
    m_oFog.m_bCheap = l_jF.value(field::g_pszMode, std::string(fog_mode::g_pszSmooth)) == fog_mode::g_pszCheap;
    const nlohmann::json l_jC = l_jF.value(field::g_pszColor, nlohmann::json());
    if (l_jC.is_array() && l_jC.size() >= 3 && l_jC[0].is_number() && l_jC[1].is_number() && l_jC[2].is_number())
        m_oFog.m_v3Color = glm::vec3(l_jC[0].get<float>(), l_jC[1].get<float>(), l_jC[2].get<float>());
}

void cGameplayDebug::f_SetView(bool l_bFirstPerson) {
    m_bFirstPerson = l_bFirstPerson;
    if (m_fnView) m_fnView(l_bFirstPerson);
}

// ---- saved (docs/gameplay/29 §2): what the window changes goes into settings.json "gameplayDebug" and is put back when
// the game starts; Set all to default goes back to stage3d.json's. A scenario starts from stage3d.json's.

nlohmann::json cGameplayDebug::f_ToJson() const {
    nlohmann::json l_jJ = nlohmann::json::object();
    l_jJ[field::g_pszViewMode] = m_bFirstPerson ? view_mode::g_pszFirstPerson : view_mode::g_pszAbove;
    l_jJ[field::g_pszCamera] = {{field::g_pszCamera, m_iCamPlace}, {field::g_pszEyeHeight, m_oCam.m_fEye}, {field::g_pszBack, m_oCam.m_fBack},
                                {field::g_pszPitch, m_oCam.m_fPitch}, {field::g_pszFov, m_oCam.m_fFov},
                                {field::g_pszShowHero, m_bShowHero}, {field::g_pszHeroHeight, m_oCam.m_fHeroHeight},
                                {field::g_pszHeroAhead, m_oCam.m_fHeroAhead}, {field::g_pszSeeThrough, m_bSeeThrough},
                                {field::g_pszSeeThroughSize, m_oCam.m_fSeeThroughSize}};
    l_jJ[field::g_pszActors3d] = m_bActors3D;
    if (m_pMiniMap) l_jJ[field::g_pszMiniMap] = m_pMiniMap->f_SavedJson();
    l_jJ[field::g_pszFog] = {{field::g_pszOn, m_oFog.m_bOn}, {field::g_pszClearRadius, m_oFog.m_fClear}, {field::g_pszFadeRadius, m_oFog.m_fFade},
                             {field::g_pszSeenBright, m_oFog.m_fSeenBright},
                             {field::g_pszMode, m_oFog.m_bCheap ? fog_mode::g_pszCheap : fog_mode::g_pszSmooth},
                             {field::g_pszColor, {m_oFog.m_v3Color.r, m_oFog.m_v3Color.g, m_oFog.m_v3Color.b}}};
    return l_jJ;
}

void cGameplayDebug::f_Apply(const nlohmann::json& l_jJ) {
    f_LoadFog();   // stage3d.json's first: a value the file does not have stays at it
    f_LoadCamera(-1);
    f_SetView(m_jFirstPerson.value(field::g_pszDefault, false));   // the default view (firstPerson "default"; the owner, 2026-12-02: first person)
    m_bShowHero = m_jFirstPerson.value(field::g_pszShowHero, true);
    m_bSeeThrough = m_jFirstPerson.value(field::g_pszSeeThrough, true);
    if (m_pMiniMap) m_pMiniMap->f_ResetToLook();
    m_bActors3D = !l_jJ.is_object() || l_jJ.value(field::g_pszActors3d, true);
    if (!l_jJ.is_object() || l_jJ.empty()) return;
    if (l_jJ.contains(field::g_pszViewMode))
        f_SetView(l_jJ.value(field::g_pszViewMode, std::string(view_mode::g_pszAbove)) == view_mode::g_pszFirstPerson);
    const nlohmann::json l_jC = l_jJ.value(field::g_pszCamera, nlohmann::json::object());
    if (l_jC.is_object()) {
        if (l_jC.contains(field::g_pszCamera) && l_jC[field::g_pszCamera].is_number_integer()) f_LoadCamera(l_jC[field::g_pszCamera].get<int>());
        m_oCam.m_fEye = std::clamp(l_jC.value(field::g_pszEyeHeight, m_oCam.m_fEye), 0.2f, 8.0f);
        m_oCam.m_fBack = std::clamp(l_jC.value(field::g_pszBack, m_oCam.m_fBack), 0.0f, 6.0f);
        m_oCam.m_fPitch = std::clamp(l_jC.value(field::g_pszPitch, m_oCam.m_fPitch), -30.0f, 89.0f);
        m_oCam.m_fFov = std::clamp(l_jC.value(field::g_pszFov, m_oCam.m_fFov), 30.0f, 110.0f);
        m_bShowHero = l_jC.value(field::g_pszShowHero, m_bShowHero);
        m_bSeeThrough = l_jC.value(field::g_pszSeeThrough, m_bSeeThrough);
        m_oCam.m_fSeeThroughSize = std::clamp(l_jC.value(field::g_pszSeeThroughSize, m_oCam.m_fSeeThroughSize), 0.2f, 5.0f);
        m_oCam.m_fHeroHeight = std::clamp(l_jC.value(field::g_pszHeroHeight, m_oCam.m_fHeroHeight), 0.2f, 3.0f);
        m_oCam.m_fHeroAhead = std::clamp(l_jC.value(field::g_pszHeroAhead, m_oCam.m_fHeroAhead), -1.0f, 2.0f);
    }
    if (m_pMiniMap) m_pMiniMap->f_ApplySaved(l_jJ.value(field::g_pszMiniMap, nlohmann::json::object()));
    const nlohmann::json l_jF = l_jJ.value(field::g_pszFog, nlohmann::json::object());
    if (l_jF.is_object()) {
        m_oFog.m_bOn = l_jF.value(field::g_pszOn, m_oFog.m_bOn);
        m_oFog.m_fClear = std::clamp(l_jF.value(field::g_pszClearRadius, m_oFog.m_fClear), 0.0f, 50.0f);
        m_oFog.m_fFade = std::max(m_oFog.m_fClear, std::min(60.0f, l_jF.value(field::g_pszFadeRadius, m_oFog.m_fFade)));
        m_oFog.m_fSeenBright = std::clamp(l_jF.value(field::g_pszSeenBright, m_oFog.m_fSeenBright), 0.0f, 1.0f);
        m_oFog.m_bCheap = l_jF.value(field::g_pszMode, std::string(m_oFog.m_bCheap ? fog_mode::g_pszCheap : fog_mode::g_pszSmooth)) == fog_mode::g_pszCheap;
        const nlohmann::json l_jCol = l_jF.value(field::g_pszColor, nlohmann::json());
        if (l_jCol.is_array() && l_jCol.size() >= 3 && l_jCol[0].is_number() && l_jCol[1].is_number() && l_jCol[2].is_number())
            m_oFog.m_v3Color = glm::vec3(l_jCol[0].get<float>(), l_jCol[1].get<float>(), l_jCol[2].get<float>());
    }
}

void cGameplayDebug::f_LoadSaved() {
    f_Apply(nlohmann::json::object());
    m_jDefaults = f_ToJson();
    f_Apply(m_pSettings ? m_pSettings->m_jGameplayDebug : nlohmann::json::object());
    m_jSaved = f_ToJson();
    if (m_pSettings) m_fUiFontSaved = m_pSettings->m_fUiFontScale;
}

bool cGameplayDebug::f_Unsaved() const {
    return f_ToJson() != m_jSaved || (m_pSettings && std::fabs(m_pSettings->m_fUiFontScale - m_fUiFontSaved) > 1e-4f);
}

// Only what the player changed is kept (the owner, 2026-12-05: "a default setting file, and if [the] player change[s]
// it, create a player current setting"): stage3d.json stays the defaults, and a later change to it reaches every player
// for each value they never touched. A camera place other than the default one is compared with that place's values.
nlohmann::json cGameplayDebug::f_ChangedJson() const {
    const nlohmann::json l_jNow = f_ToJson();
    nlohmann::json l_jBase = m_jDefaults;
    const nlohmann::json l_jCamNow = l_jNow.value(field::g_pszCamera, nlohmann::json::object());
    nlohmann::json& l_jCamBase = l_jBase[field::g_pszCamera];
    if (l_jCamNow.contains(field::g_pszCamera) && l_jCamBase.is_object() && l_jCamNow[field::g_pszCamera] != l_jCamBase.value(field::g_pszCamera, nlohmann::json())) {
        const sFpCamera l_oCam = f_CameraOfPlace(l_jCamNow[field::g_pszCamera].get<int>());
        l_jCamBase[field::g_pszEyeHeight] = l_oCam.m_fEye;
        l_jCamBase[field::g_pszBack] = l_oCam.m_fBack;
        l_jCamBase[field::g_pszPitch] = l_oCam.m_fPitch;
        l_jCamBase[field::g_pszFov] = l_oCam.m_fFov;
        l_jCamBase[field::g_pszHeroHeight] = l_oCam.m_fHeroHeight;
        l_jCamBase[field::g_pszHeroAhead] = l_oCam.m_fHeroAhead;
        l_jCamBase[field::g_pszSeeThroughSize] = l_oCam.m_fSeeThroughSize;
    }
    std::function<nlohmann::json(const nlohmann::json&, const nlohmann::json&)> l_fnChanged =
        [&](const nlohmann::json& l_jA, const nlohmann::json& l_jB) {
            nlohmann::json l_jOut = nlohmann::json::object();
            for (auto l_oItIt = l_jA.begin(); l_oItIt != l_jA.end(); ++l_oItIt) {
                const nlohmann::json l_jOld = l_jB.is_object() ? l_jB.value(l_oItIt.key(), nlohmann::json()) : nlohmann::json();
                if (l_oItIt.value().is_object() && l_jOld.is_object()) {
                    nlohmann::json l_jSub = l_fnChanged(l_oItIt.value(), l_jOld);
                    if (!l_jSub.empty()) l_jOut[l_oItIt.key()] = std::move(l_jSub);
                } else if (l_oItIt.value() != l_jOld) {
                    l_jOut[l_oItIt.key()] = l_oItIt.value();
                }
            }
            return l_jOut;
        };
    return l_fnChanged(l_jNow, l_jBase);
}

// Save (the owner, 2026-11-30: "add a save button in gameplay setting, while click save button save the settings")
void cGameplayDebug::f_Save() {
    if (!m_pSettings) return;
    m_pSettings->m_jGameplayDebug = f_ChangedJson();
    f_EnsureSaveDir(f_DefaultSaveDir());
    f_SaveGameSettings(f_SettingsPath(), *m_pSettings);
    m_jSaved = f_ToJson();
    m_fUiFontSaved = m_pSettings->m_fUiFontScale;
}

void cGameplayDebug::f_Reset() {
    f_Apply(nlohmann::json::object());
    if (m_pSettings) m_pSettings->m_fUiFontScale = sGameSettings{}.m_fUiFontScale;
}

void cGameplayDebug::f_SaveMiniMapNow() {
    if (!m_pSettings || !m_pMiniMap) return;
    const nlohmann::json l_jMm = m_pMiniMap->f_SavedJson();
    if (!m_pSettings->m_jGameplayDebug.is_object()) m_pSettings->m_jGameplayDebug = nlohmann::json::object();
    m_pSettings->m_jGameplayDebug[field::g_pszMiniMap] = l_jMm;
    if (m_jSaved.is_object()) m_jSaved[field::g_pszMiniMap] = l_jMm;
    f_EnsureSaveDir(f_DefaultSaveDir());
    f_SaveGameSettings(f_SettingsPath(), *m_pSettings);
}

// ---- the window: the gameplay test switches over the game (the menu closes, so what each does shows at once). Its X
// (or the System row again) closes it.
void cGameplayDebug::f_DrawWindow(const sGameplayDebugFrame& l_oF) {
    if (!m_bShown) return;
    ImGui::SetNextWindowPos(ImVec2(ImGui::GetIO().DisplaySize.x * 0.45f, 60.0f), ImGuiCond_FirstUseEver);
    // its size follows its rows (and the font size), its sliders a width in letters; never past the screen (a phone
    // with large text): it scrolls instead
    ImGui::SetNextWindowSizeConstraints(ImVec2(0.0f, 0.0f), ImVec2(ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y - 20.0f));
    if (!ImGui::Begin("Debug: gameplay", &m_bShown, ImGuiWindowFlags_AlwaysAutoResize)) { ImGui::End(); return; }
    {   // grown past the screen's edge (a larger text): slid back inside
        const ImVec2 l_oV2D = ImGui::GetIO().DisplaySize, l_oV2P = ImGui::GetWindowPos(), l_oV2S = ImGui::GetWindowSize();
        const ImVec2 l_oV2In(std::max(0.0f, std::min(l_oV2P.x, l_oV2D.x - l_oV2S.x)), std::max(0.0f, std::min(l_oV2P.y, l_oV2D.y - l_oV2S.y)));
        if (l_oV2In.x != l_oV2P.x || l_oV2In.y != l_oV2P.y) ImGui::SetWindowPos(l_oV2In);
    }
    ImGui::PushItemWidth(ImGui::GetFontSize() * 11.0f);
    if (ImGui::Button("Jump to any floor")) { m_bShown = false; if (m_fnJump) m_fnJump(); }
    if (l_oF.m_pPerfShown) {
        ImGui::SameLine();
        ImGui::Checkbox("Perf checker (F4)", l_oF.m_pPerfShown);
    }
    if (m_fnExtra) m_fnExtra();
    ImGui::Separator();
    f_DrawControls(l_oF);
    ImGui::PopItemWidth();
    ImGui::End();
}

// The text size, the view, the first-person camera and the fog: changed live here, kept by Save (docs/gameplay/29 §2).
void cGameplayDebug::f_DrawControls(const sGameplayDebugFrame& l_oF) {
    m_bFirstPerson = l_oF.m_bFirstPerson;
    const bool l_bUnsaved = f_Unsaved();
    if (ImGui::Button("Save")) f_Save();
    ImGui::SameLine();
    if (ImGui::Button("Set all to default")) f_Reset();
    ImGui::SameLine();
    if (l_bUnsaved) ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.35f, 1.0f), "(not saved)");
    else ImGui::TextDisabled("(saved)");
    // the windows' text (the owner, 2026-11-30: "the font is hard to see on mobile"); Ctrl + click to type
    if (m_pSettings) ImGui::SliderFloat("Font size", &m_pSettings->m_fUiFontScale, 0.75f, 4.0f, "x%.2f");
    {   // how the floor is looked at (docs/gameplay/29): from above, or at the hero's eyes with the four arrows
        int l_iView = m_bFirstPerson ? 1 : 0;
        static const char* l_arrViews[] = {"From above", "First person"};
        if (ImGui::Combo("View", &l_iView, l_arrViews, IM_ARRAYSIZE(l_arrViews))) f_SetView(l_iView == 1);
    }
    ImGui::Checkbox("3D hero and monsters (docs/engine/29)", &m_bActors3D);   // off: their 2D pictures, in the battle and on the floor
    if (m_pMiniMap) {   // the mini map (docs/gameplay/29 §3b): on, and how many tiles round the hero it shows
        bool l_bMiniMapOn = m_pMiniMap->f_On();
        if (ImGui::Checkbox("Mini map", &l_bMiniMapOn)) m_pMiniMap->f_SetOn(l_bMiniMapOn);
        if (l_bMiniMapOn) {
            ImGui::SameLine();
            int l_iRange = m_pMiniMap->f_Range();
            if (ImGui::SliderInt("Mini map range (tiles)", &l_iRange, cMiniMap::m_iRangeMin, cMiniMap::m_iRangeMax)) m_pMiniMap->f_SetRange(l_iRange);
        }
    }
    if (ImGui::CollapsingHeader("First-person camera (docs/gameplay/29)", ImGuiTreeNodeFlags_DefaultOpen)) {
        // its places (firstPerson "cameras"), then any value between them with the sliders
        static const char* l_arrPlaces[] = {"Near", "Far", "High"};
        const int l_iN = std::max(1, f_CameraCount());
        for (int l_iP = 0; l_iP < l_iN; l_iP++) {
            if (l_iP > 0) ImGui::SameLine();
            const std::string l_strLabel = (l_iP < IM_ARRAYSIZE(l_arrPlaces) ? std::string(l_arrPlaces[l_iP]) : "Camera " + std::to_string(l_iP + 1)) +
                                           (l_iP == m_iCamPlace ? " *" : "");
            if (ImGui::Button(l_strLabel.c_str())) f_LoadCamera(l_iP);
        }
        ImGui::Checkbox("Show hero (in front of the camera)", &m_bShowHero);
        if (m_bShowHero) {
            ImGui::SliderFloat("Hero height (m)", &m_oCam.m_fHeroHeight, 0.2f, 3.0f, "%.2f");
            ImGui::SliderFloat("Hero ahead (m)", &m_oCam.m_fHeroAhead, -1.0f, 2.0f, "%.2f");
            ImGui::Checkbox("See-through walls (in front of him)", &m_bSeeThrough);
            if (m_bSeeThrough) ImGui::SliderFloat("See-through size (x)", &m_oCam.m_fSeeThroughSize, 0.2f, 5.0f, "%.2f");
        }
        ImGui::SliderFloat("Height (m)", &m_oCam.m_fEye, 0.2f, 8.0f, "%.2f");
        ImGui::SliderFloat("Back (m)", &m_oCam.m_fBack, 0.0f, 6.0f, "%.2f");
        ImGui::SliderFloat("Looks down (deg)", &m_oCam.m_fPitch, -30.0f, 89.0f, "%.0f");
        ImGui::SliderFloat("Field of view (deg)", &m_oCam.m_fFov, 30.0f, 110.0f, "%.0f");
        if (m_bFirstPerson && l_oF.m_fBackNow + 0.05f < m_oCam.m_fBack)   // the wall behind him holds it closer
            ImGui::TextDisabled("back now %.2f m: a wall behind him", l_oF.m_fBackNow);
        ImGui::TextDisabled("Ctrl + click a slider to type a value");
        if (ImGui::Button("Camera back to stage3d.json")) f_LoadCamera(m_iCamPlace);
    }
    if (ImGui::CollapsingHeader("Fog (the floor, docs/gameplay/28)", ImGuiTreeNodeFlags_DefaultOpen)) {
        // stage3d.json "fog" at start; changed here while the game runs
        ImGui::Checkbox("Fog on", &m_oFog.m_bOn);
        ImGui::SliderFloat("Clear (tiles)", &m_oFog.m_fClear, 0.5f, 15.0f, "%.1f");
        ImGui::SliderFloat("Faded out by (tiles)", &m_oFog.m_fFade, 0.5f, 20.0f, "%.1f");
        if (m_oFog.m_fFade < m_oFog.m_fClear) m_oFog.m_fFade = m_oFog.m_fClear;
        ImGui::SliderFloat("Seen tiles' brightness", &m_oFog.m_fSeenBright, 0.0f, 1.0f, "%.2f");
        int l_iMode = m_oFog.m_bCheap ? 1 : 0;
        static const char* l_arrModes[] = {"Smooth edge", "Cheap (a value a tile)"};
        if (ImGui::Combo("Edge", &l_iMode, l_arrModes, IM_ARRAYSIZE(l_arrModes))) m_oFog.m_bCheap = l_iMode == 1;
        ImGui::ColorEdit3("Fog colour (linear)", &m_oFog.m_v3Color.x);
        if (ImGui::Button("Reveal this floor") && m_fnFogReveal) m_fnFogReveal(true);
        ImGui::SameLine();
        if (ImGui::Button("Forget this floor") && m_fnFogReveal) m_fnFogReveal(false);
        if (ImGui::Button("Back to stage3d.json")) f_LoadFog();
    }
}

}  // namespace toms
