// walk_hero3d.h -- the hero walking a floor as a 3D figure (docs/engine/29_3D_HERO.md §4): his light walking model with his weapon,
// moving smoothly from tile to tile, his legs going and turned the way he walks. An object of its own: the walking view
// (walk_view3d.h) hands it where he should be each frame. The battle has its own model of him, seen from closer.
#pragma once

#include <glm/glm.hpp>

#include <memory>
#include <string>

class cIRenderer;

namespace toms {
class cActor3D;
class cActorCast;

struct sWalkHeroFrame {
    std::string m_strActor;                   // somebody else's figure (actors3d.json; walk_friend.h); "": the hero's
    std::string m_strWeapon, m_strFloor;      // the weapon worn; the floor (another one: he is simply there)
    glm::vec3 m_v3At{0.0f};                   // where he should stand
    bool m_bNear = false;                     // the camera comes close (the town): the battle's model, not the light one
    bool m_bEased = false;                    // the place moves smoothly already (the first-person camera's, the town's)
    bool m_bTurned = false;                   // ...and so does the way he looks (the town's)
    float m_fFaceYaw = 0.0f;                  // the way he looks (radians, 0 = +Z); he turns there as it changes. Not eased: also the way he goes
    float m_fHeight = 1.0f, m_fAlpha = 1.0f;
    std::string m_strClip;                    // he does this, once, instead of standing or walking (a cut; quick_kill.h)
    double m_dClockMs = 0.0;                  // the map's clock
};

class cWalkHero3D {
public:
    cWalkHero3D();
    ~cWalkHero3D();
    // False: this weapon's hero is 2D, or his files are still on their way
    bool f_Draw(cActorCast& l_oCast, cIRenderer* l_pRen, const sWalkHeroFrame& l_oF);
    bool f_On() const { return m_bOn; }                    // drawn at the last frame...
    const glm::vec3& f_Feet() const { return m_v3Feet; }   // ...here

private:
    void f_Move(const sWalkHeroFrame& l_oF, float l_fMs);
    std::unique_ptr<cActor3D> m_upActor;
    std::string m_strMade, m_strFloor;   // the actor made; the floor
    bool m_bOn = false;
    glm::vec3 m_v3Feet{0.0f}, m_v3Before{0.0f};
    float m_fYaw = 0.0f, m_fYawTo = 0.0f, m_fFaceWas = 0.0f, m_fStillMs = 0.0f, m_fSpeed = 0.0f;
    double m_dClockMs = -1.0;
};

}  // namespace toms
