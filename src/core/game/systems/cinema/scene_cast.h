// scene_cast.h -- the people of a cinematic (docs/gameplay/48_CINEMATIC_STORY.md §5.1): each a 3D figure (actor3d.h) or, until its files are
// here, only a place; they walk to a mark, turn to somebody, play a clip and go back to standing. It is told what to do by the
// scene's cues and draws them; the effects a cue starts on somebody go on with them.
#pragma once

#include "game_fwd.h"
#include "scene_camera.h"   // sSceneBody

#include <functional>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace toms {
class cActor3D;
struct sScene;
struct sFxPlace;
namespace fx { class cEffectInstance; struct sEffect; }
namespace anim { struct sAtlasSet; }

struct sScenePerson {
    std::string m_strId, m_strSign;
    nlohmann::json m_jData;                 // the cast's entry
    std::unique_ptr<cActor3D> m_upActor;
    sSceneBody m_oBody;
    std::string m_strRest;                  // what it does when nothing else ("idle", "tied")
    std::string m_strClip;                  // once, now; "": resting
    bool m_bHold = false;                   // its last picture stays
    bool m_bShown = true;
    float m_fSize = 1.6f;                   // the height its figure is made for (its body's is the one really seen)
    float m_fAlpha = 1.0f, m_fSignMs = 0.0f, m_fFaceTo = 0.0f;
    bool m_bWalking = false, m_bRun = false;
    bool m_bTurnNow = false;                // put somewhere: it looks the right way at once
    glm::vec3 m_v3To{0.0f};
    float m_fSpeed = 1.4f, m_fStepMs = 0.0f;
    std::string m_strLookAt;                // it keeps looking at them
    glm::vec2 m_v2Tilt{0.0f}, m_v2TiltTo{0.0f};   // turned round its middle, degrees: now, and where it is going
    float m_fTiltMs = 0.0f;                 // ...in so many ms still
    std::set<std::string> m_setAway;        // what it carries and does not show now
};

class cSceneCast {
public:
    cSceneCast();
    ~cSceneCast();

    // origin: where the scene's 0, 0, 0 is (a spot in the town)
    void f_Start(const sScene& l_oScene, const std::string& l_strWeapon, const glm::vec3& l_v3Origin = glm::vec3(0.0f));
    void f_Clear();
    // The figures made as their files arrive; true: everybody who has one is here (or has none and never will)
    bool f_Ready(cActorCast& l_oCast);
    void f_Do(const nlohmann::json& l_jCue, bool l_bQuick);
    void f_Update(float l_fMs);
    void f_Draw(cIRenderer* l_pRen, const std::vector<std::string>* l_pOnly = nullptr) const;

    // The people with a "tile", standing on the tower's floor: as many times their height, the ground's height there
    void f_DrawOnFloor(cIRenderer* l_pRen, float l_fTimes, const std::function<float(float, float)>& l_fnGround) const;

    void f_PlayFx(const fx::sEffect* l_pEffect, const nlohmann::json& l_jCue);
    void f_DrawFx(cIRenderer* l_pRen, const anim::sAtlasSet& l_oAtlases, const glm::mat4& l_mat4ViewProj);

    bool f_Where(const std::string& l_strId, sSceneBody& l_oOut) const;    // a person or, standing still, a mark
    std::vector<std::string> f_Shown() const;
    const std::vector<sScenePerson>& f_People() const { return m_vPeople; }
    const sScenePerson* f_Find(const std::string& l_strId) const;
    std::vector<glm::vec4> f_Shadows() const;

private:
    struct sPlaying;
    sScenePerson* f_Of(const std::string& l_strId);
    void f_Pose(sScenePerson& l_oP, float l_fMs);
    static float f_YawTo(const sSceneBody& l_oB, const glm::vec3& l_v3At);

    std::vector<sScenePerson> m_vPeople;
    nlohmann::json m_jMarks;
    glm::vec3 m_v3Origin{0.0f};
    std::string m_strWeapon;
    std::vector<std::unique_ptr<sPlaying>> m_vFx;
};

}  // namespace toms
