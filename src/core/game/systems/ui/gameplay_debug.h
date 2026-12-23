// gameplay_debug.h -- System > Debug: gameplay (docs/gameplay/29 §2), an object of its own (the owner, 2026-12-07: "also
// make gameplay debug as a new class, not all written in [the] same class"; docs/project/12 §8).
//
// It keeps the settings the window changes: the view (from above or first person), the first-person camera and the hero
// in front of it, the see-through walls, the fog (and, through the mini map it is given, the mini map's on and range).
// stage3d.json gives their defaults ("firstPerson", "fog"); settings.json "gameplayDebug" keeps only what the player
// changed (the owner, 2026-12-05). It draws the window (ImGui; English only: ImGui's font has no CJK).
//
// Made once with the game. The game hands it stage3d.json (f_LoadDefaults), the settings file it saves into and the mini
// map (f_Bind), and each frame what the window shows of the game (sGameplayDebugFrame). It tells the game through events:
// the view chosen (f_SetOnView), "jump to any floor", "reveal / forget this floor". The game reads the settings from it
// (f_Camera, f_Fog, ...) and tells it when it changes the view itself (f_NoteView).
#pragma once

#include "game_settings.h"   // toms::sGameSettings
#include "mini_map.h"        // toms::cMiniMap

#include <functional>
#include <glm/glm.hpp>
#include <json.hpp>

namespace toms {

// The first-person camera (stage3d.json "firstPerson" "cameras"; each value from the file, a missing one keeps these)
struct sFpCamera {
    float m_fEye = 1.6f, m_fBack = 1.1f, m_fPitch = 16.0f, m_fFov = 62.0f;
    float m_fHeroHeight = 1.0f, m_fHeroAhead = 0.25f;   // the hero drawn in front of it: metres tall, metres ahead of his tile's middle
    float m_fSeeThroughSize = 2.0f;   // the see-through wall's round about him: x heroHeight x 0.65 m (the owner, 2026-12-02: 2x)
};

// The floor's fog (docs/gameplay/28_STAGE_FOG.md): stage3d.json "fog"
struct sFogSettings {
    bool m_bOn = true, m_bCheap = false;
    float m_fClear = 4.0f, m_fFade = 6.0f;   // tiles: clear to, gone by
    float m_fSeenBright = 0.45f;
    glm::vec3 m_v3Color{0.02f, 0.022f, 0.032f};   // linear; a look's "fogColor" replaces it
};

// What the window shows of the game this frame
struct sGameplayDebugFrame {
    bool m_bFirstPerson = false;
    float m_fBackNow = 0.0f;          // the first-person camera's distance now (a wall behind him holds it closer)
    bool* m_pPerfShown = nullptr;     // the performance checker's switch (F4)
};

class cGameplayDebug {
public:
    // ---- data in
    void f_LoadDefaults(const nlohmann::json& l_jStage3D);          // stage3d.json: its "firstPerson" and "fog"
    void f_Bind(sGameSettings* l_pSettings, cMiniMap* l_pMiniMap) { m_pSettings = l_pSettings; m_pMiniMap = l_pMiniMap; }
    // ---- events out
    void f_SetOnView(std::function<void(bool)> l_fnOn) { m_fnView = std::move(l_fnOn); }            // true: first person
    void f_SetOnJumpToFloor(std::function<void()> l_fnOn) { m_fnJump = std::move(l_fnOn); }
    void f_SetOnExtraRows(std::function<void()> l_fnOn) { m_fnExtra = std::move(l_fnOn); }          // the window's last rows: the random maze (maze_lab.h)
    void f_SetOnFogReveal(std::function<void(bool)> l_fnOn) { m_fnFogReveal = std::move(l_fnOn); }  // true: reveal, false: forget

    // ---- the settings now (the game reads them every frame)
    sFpCamera& f_Camera() { return m_oCam; }
    const sFpCamera& f_Camera() const { return m_oCam; }
    int f_CameraPlace() const { return m_iCamPlace; }                // which of "cameras" (0 near, 1 far, 2 high)
    int f_CameraCount() const;
    bool f_ShowHero() const { return m_bShowHero; }
    bool f_Actors3D() const { return m_bActors3D; }                  // the hero and monsters that have a 3D figure use it
    bool f_SeeThrough() const { return m_bSeeThrough; }
    sFogSettings& f_Fog() { return m_oFog; }
    const sFogSettings& f_Fog() const { return m_oFog; }
    bool f_FirstPerson() const { return m_bFirstPerson; }
    void f_NoteView(bool l_bFirstPerson) { m_bFirstPerson = l_bFirstPerson; }   // the game switched the view itself (no event)

    // One of "cameras" as stage3d.json has it (l_iPlace -1: firstPerson "camera", the default one); f_LoadCamera takes it
    sFpCamera f_CameraOfPlace(int l_iPlace, int* l_pResolved = nullptr) const;
    void f_LoadCamera(int l_iPlace) { m_oCam = f_CameraOfPlace(l_iPlace, &m_iCamPlace); }
    void f_LoadFog();                                                 // stage3d.json's fog

    // ---- saved (settings.json "gameplayDebug")
    nlohmann::json f_ToJson() const;                                  // the settings as they are now
    void f_Apply(const nlohmann::json& l_jJ);                         // stage3d.json's, then what l_jJ changes
    void f_LoadSaved();                                               // at start: the settings file's, and what saved / default mean
    nlohmann::json f_ChangedJson() const;                             // only what differs from stage3d.json's
    bool f_Unsaved() const;                                           // changed since the last Save (the text size too)
    void f_Save();                                                    // into settings.json now
    void f_Reset();                                                   // Set all to default: stage3d.json's, text x1.5 (not saved yet)
    void f_SaveMiniMapNow();                                          // the mini map's range alone, at once (its - / +; the rest waits for Save)

    // ---- the window
    bool f_Shown() const { return m_bShown; }
    void f_SetShown(bool l_bShown) { m_bShown = l_bShown; }
    void f_DrawWindow(const sGameplayDebugFrame& l_oF);               // System > Debug: gameplay
    void f_DrawControls(const sGameplayDebugFrame& l_oF);             // its settings rows (that window's and F1's)

private:
    nlohmann::json m_jFirstPerson = nlohmann::json::object(), m_jFog = nlohmann::json::object();   // stage3d.json's
    bool m_bHaveStage3D = false;
    sGameSettings* m_pSettings = nullptr;
    cMiniMap* m_pMiniMap = nullptr;
    std::function<void(bool)> m_fnView, m_fnFogReveal;
    std::function<void()> m_fnJump, m_fnExtra;
    sFpCamera m_oCam;
    int m_iCamPlace = 0;
    bool m_bShowHero = true, m_bSeeThrough = true, m_bFirstPerson = false, m_bActors3D = true;
    sFogSettings m_oFog;
    bool m_bShown = false;
    nlohmann::json m_jSaved, m_jDefaults;   // as last saved (or loaded); stage3d.json's
    float m_fUiFontSaved = 1.5f;
    void f_SetView(bool l_bFirstPerson);
};

}  // namespace toms
