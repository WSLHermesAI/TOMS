// scene_camera.h -- a cinematic's camera (docs/gameplay/48_CINEMATIC_STORY.md §5.2): a shot names whom it shows, this finds from where. The
// distance is what everybody named needs to fit the picture, wide or upright, above the subtitles, however big they are.
// Numbers only: no drawing, no game.
#pragma once

#include <glm/glm.hpp>
#include <json.hpp>

#include <functional>
#include <string>
#include <vector>

namespace toms {

struct sSceneBody { glm::vec3 m_v3Feet{0.0f}; float m_fYaw = 0.0f, m_fHeight = 1.7f; };   // yaw: 0 looks to +Z

struct sSceneView { glm::vec3 m_v3Eye{0.0f, 1.6f, 7.5f}, m_v3Look{0.0f, 1.0f, 0.0f}; float m_fFovY = 35.0f; };   // the picture's height, degrees

class cSceneCamera {
public:
    using tWhere = std::function<bool(const std::string&, sSceneBody&)>;   // a person of the cast now
    using tAll = std::function<std::vector<std::string>()>;                // everybody to be seen

    void f_Connect(tWhere l_fnWhere, tAll l_fnAll) { m_fnWhere = std::move(l_fnWhere); m_fnAll = std::move(l_fnAll); }
    void f_SetPicture(float l_fWide, float l_fHigh) { if (l_fWide > 0.0f && l_fHigh > 0.0f) m_fAspect = l_fWide / l_fHigh; }
    void f_SetCalm(bool l_bCalm) { m_bCalm = l_bCalm; }   // Settings > Reduce effects: no shaking
    void f_Reset();
    void f_Cue(const nlohmann::json& l_jCue, bool l_bCut);
    void f_Update(float l_fMs);
    const sSceneView& f_View() const { return m_oNow; }
    const nlohmann::json& f_Shot() const { return m_jShot; }

private:
    sSceneView f_Make() const;
    sSceneView f_Fit(const std::vector<sSceneBody>& l_vWho, const glm::vec3& l_v3Dir, float l_fFrom, float l_fFov) const;
    std::vector<sSceneBody> f_Who() const;

    tWhere m_fnWhere;
    tAll m_fnAll;
    float m_fAspect = 4.0f / 3.0f;
    bool m_bCalm = false;
    nlohmann::json m_jShot;
    float m_fMs = 0.0f, m_fGlideMs = 0.0f;
    bool m_bFixed = false;                 // the way it looks is known since the shot began
    glm::vec3 m_v3Way{0.0f, 0.0f, 1.0f};
    sSceneView m_oFrom, m_oShot, m_oNow;
    bool m_bAny = false;
    float m_fShake = 0.0f, m_fShakeMs = 0.0f, m_fShakeLong = 1.0f, m_fClock = 0.0f;
};

}  // namespace toms
