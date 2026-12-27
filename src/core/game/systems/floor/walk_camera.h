// walk_camera.h -- how near the walking camera is to the hero (docs/gameplay/45_CAMERA_LEVELS.md; the owner, 2026-12-26:
// "make [the] camera [have] different level[s] to follow [the] player"), an object of its own. Four levels: close, normal
// (the view's own distance), far and the whole floor. The player picks one (its button, the mouse wheel, a key), or
// leaves it on automatic: close beside a monster or a person, far in an open place or on a long walk, else normal. The
// whole floor is there only once the floor is cleared (m_bFloorAllowed): before that it is passed over, and the
// introduction with it. A floor entered for the first time is shown whole for a moment, then the camera comes down to him; a step ends that.
//
// Made once by the walking view. Each frame it is handed what it needs (sWalkCameraFrame) and eases; the view multiplies
// its distance by f_Scale and gives its camera to f_Overview, which carries it to the whole floor. A level the player
// chose is told through f_SetOnChosen (the game saves it, says it, plays the click).
#pragma once

#include "json_fwd.h"
#include "render_iface.h"   // sQuad, cIRenderer
#include "scene_view.h"     // sWalk3DCamera

#include <functional>
#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace toms {

enum class eCameraLevel { Auto = -1, Close, Normal, Far, Floor };

// stage3d.json "cameraLevels" (a missing value keeps these)
struct sWalkCameraLook {
    float m_fClose = 0.72f, m_fFar = 1.7f;             // x the view's distance (normal: 1)
    float m_fEase = 2.2f;                              // how quickly it goes there (1 / s)
    float m_fHoldMs = 550.0f;                          // automatic: a new level is wanted this long before it is taken
    int m_iFarSteps = 4;                               // automatic: far after so many steps on end
    float m_fOpenShare = 0.72f;                        // ... or where so much of the 5 x 5 tiles round him is open
    float m_fFloorPitch = 62.0f, m_fFloorMost = 60.0f; // the whole floor: its tilt (degrees), the furthest it goes (metres)
    bool m_bIntro = true;                              // a new floor shown whole first
    float m_fIntroHoldMs = 1500.0f;
    bool m_bGlimpse = true;                            // ... with its fog lifted meanwhile (nothing counts as seen)
    float m_fUnseen = 0.5f;                            // "unseen": at the whole floor, how clear the ways not walked yet are (0..1)
    glm::vec4 m_v4Button{57.0f, 326.0f, 78.0f, 32.0f}; // "button": x, y, w, h (design pixels)
};

struct sWalkCameraFrame {
    std::string m_strFloor;
    glm::ivec2 m_v2Hero{0}, m_v2Size{0};               // tiles
    bool m_bNear = false;                              // a monster or a person beside him
    float m_fOpen = 0.0f;                              // 0..1: how much of the tiles round him is open
    bool m_bNewFloor = false;                          // he has never been here (its introduction)
    bool m_bFloorAllowed = true;                       // the whole floor may be seen (it is cleared; the owner, 2026-12-27)
    float m_fYaw = 0.0f;                               // the way the view looks (degrees from north, clockwise)
    float m_fAspect = 16.0f / 9.0f;
    glm::vec2 m_v2Part{1.0f};                          // how much of the picture is his (a split screen: half of one way)
};

class cWalkCamera {
public:
    void f_LoadLook(const nlohmann::json& l_jLevels);
    const sWalkCameraLook& f_Look() const { return m_oLook; }

    // ---- the level: the player's (Auto: the camera's own choice) and the one it is at now
    void f_SetLevel(eCameraLevel l_eLevel) { m_eChosen = l_eLevel; m_fWantedMs = 0.0f; }   // (no event)
    eCameraLevel f_Level() const { return m_eChosen; }
    eCameraLevel f_LevelNow() const { return m_eNow; }
    void f_Cycle();                                    // its button: automatic, close, normal, far, whole floor (where allowed), automatic
    void f_Wheel(float l_fSteps);                      // a step nearer (+) or further (-) than it is now
    void f_SetOnChosen(std::function<void(eCameraLevel)> l_fnChosen) { m_fnChosen = std::move(l_fnChosen); }
    void f_SetOnLocked(std::function<void()> l_fnLocked) { m_fnLocked = std::move(l_fnLocked); }   // the whole floor asked for, not allowed yet
    void f_SetIntroOn(bool l_bOn) { m_bIntroOn = l_bOn; }   // (a scenario: only where it asks)

    void f_Update(const sWalkCameraFrame& l_oF, float l_fDtSeconds);
    float f_Scale() const { return m_fScale; }         // x the view's distance
    float f_FloorShare() const;                        // 0 at the hero .. 1 the whole floor
    float f_Glimpse() const;                           // 0..1: the fog lifted (the introduction)
    float f_Peek() const;                              // 0..1: how clear what he has not seen is (the player's whole floor)
    // The view's camera carried towards the whole floor; its key (sWalk3DCamera::m_u64PoseKey) changed while it moves
    void f_Overview(sWalk3DCamera& l_oC, const sWalkCameraFrame& l_oF) const;

    // ---- its button on the screen: the levels as four bars, those lit up to the one it is at; a dot on automatic
    bool f_Press(float l_fPx, float l_fPy);
    // moved beside the split map's buttons (docs/gameplay/29 §3b); false: its own place
    void f_MoveButton(bool l_bMoved, const glm::vec2& l_v2At) { m_bMoved = l_bMoved; m_v2ButtonAt = l_v2At; }
    void f_Build(std::vector<sQuad>& l_vOut) const;
    void f_Draw(cIRenderer* l_pRen);

private:
    eCameraLevel f_Wanted(const sWalkCameraFrame& l_oF) const;
    void f_Choose(eCameraLevel l_eLevel);

    sWalkCameraLook m_oLook;
    eCameraLevel m_eChosen = eCameraLevel::Auto, m_eNow = eCameraLevel::Normal;
    std::function<void(eCameraLevel)> m_fnChosen;
    std::function<void()> m_fnLocked;
    bool m_bFloorAllowed = true;                       // (the last frame's)
    bool m_bIntroOn = true;
    std::string m_strFloor;
    glm::ivec2 m_v2HeroWas{0};
    int m_iStreak = 0;                                 // steps on end
    float m_fSinceStepMs = 0.0f, m_fWantedMs = 0.0f;
    float m_fIntroMs = 0.0f;                           // left of the introduction's hold
    bool m_bIntro = false;                             // it is on (its hold, then on the way down)
    float m_fScale = 1.0f, m_fFloor = 0.0f;
    std::vector<sQuad> m_vQuads;
    bool m_bMoved = false;
    glm::vec2 m_v2ButtonAt{0.0f};
    glm::vec4 f_Button() const { return m_bMoved ? glm::vec4(m_v2ButtonAt, m_oLook.m_v4Button.z, m_oLook.m_v4Button.w) : m_oLook.m_v4Button; }
};

}  // namespace toms
