// town_camera.h -- the town's two views (the owner, 2026-12-23; docs/gameplay/39_TOWN_3D.md §4.3), one button between them:
//   the whole town: high, north up, as far back as it takes to see all of it in this window: every place, and all the ground
//     he can walk on, so he is never off the picture; zoomed in, it follows him;
//   the hero: low behind him, as in a Dragon Quest town. The player turns it; while the hero walks aside it swings slowly
//     behind him, and it comes closer when a building stands between.
// It glides from one to the other. Rules only: town_view.h draws with it (unit.town_test).
#pragma once

#include "json_fwd.h"
#include "scene_view.h"

#include <glm/glm.hpp>

namespace toms {

class cTownPlan;

class cTownCamera {
public:
    void f_Load(const nlohmann::json& l_jCamera);
    void f_Start(bool l_bHero, float l_fHeroYaw);   // at once, no glide
    void f_Look(bool l_bHero, float l_fHeroYaw);    // glides there; behind the hero, the way he faces
    bool f_OnHero() const { return m_bHero; }

    void f_Turn(float l_fYaw, float l_fTilt);       // the player's (radians)
    void f_Zoom(float l_fSteps);                    // + nearer; in the whole town's view also toward the hero, - no farther than all of it
    bool f_CanZoom(bool l_bNearer) const;           // there is more of it that way
    // hero: his feet; way: the way he walks (0: he stands); aspect: the window's width / height
    void f_Update(float l_fDt, const cTownPlan& l_oPlan, const glm::vec2& l_v2Hero, const glm::vec2& l_v2Way, float l_fAspect);

    const sWalk3DCamera& f_View() const { return m_oView; }
    glm::vec2 f_OnMap(const glm::vec2& l_v2Screen) const;   // a way on the screen (x right, y up) -> on the map

private:
    struct sPose { glm::vec3 m_v3Look{0.0f}; float m_fYaw = 0.0f, m_fPitch = 0.8f, m_fFar = 10.0f, m_fFov = 45.0f; };   // yaw 0: looking north; clockwise
    static glm::vec3 f_Back(float l_fYaw, float l_fPitch);   // from what it looks at to the eye
    sPose f_TownPose(const cTownPlan& l_oPlan, float l_fAspect) const;

    float m_fTownPitch = 0.85f, m_fTownFov = 40.0f, m_fTownNear = 14.0f;
    float m_fHeroFar = 5.5f, m_fHeroNear = 2.5f, m_fHeroMost = 10.0f, m_fHeroPitch = 0.3f, m_fHeroFov = 50.0f, m_fEyeLevel = 1.3f, m_fFollow = 1.1f, m_fGlideS = 0.9f;
    bool m_bHero = false;
    float m_fOnHero = 0.0f;          // 0 the town .. 1 the hero
    float m_fTownYaw = 0.0f, m_fYaw = 0.0f, m_fPitch = 0.3f, m_fFar = 5.5f, m_fFree = 1.0f;
    float m_fFarTo = 5.5f;           // where the zoom glides to: the hero's view, metres
    float m_fTownZoom = 1.0f, m_fTownZoomTo = 1.0f, m_fTownMost = 5.0f;   // the whole town's: 1 all of it, 2 twice as near; the nearest in this window
    float m_fLeaveMs = 0.0f;         // the player just turned it: it does not swing behind the hero for a while
    float m_fShownYaw = 0.0f;
    sWalk3DCamera m_oView;
};

}  // namespace toms
