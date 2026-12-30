// cinema_system.h -- the story's cinematics in the game (docs/gameplay/48_CINEMATIC_STORY.md §10): puts the player of steps (scene_player.h), the
// people (scene_cast.h) and the camera (scene_camera.h) together, and gives the host the place, camera, light and shadows as the
// battle does. On a floor step the floor stays on the screen and only its camera is led.
//
// It never reaches into the game: what a scene asks for (a story action, the fight, its end) goes out by the callbacks.
#pragma once

#include "cinema_state.h"
#include "game_fwd.h"
#include "scene_camera.h"
#include "scene_cast.h"
#include "scene_player.h"
#include "scene_view.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace toms {

struct sCinemaData {
    cIRenderer*& m_pRen;
    toms::cActorCast& m_oCast;
    toms::cOwnedGear& m_oGear;
    toms::cLocale& m_oLocale;
    sAudio& m_oAudio;
    toms::sGameSettings& m_oSettings;
    const std::shared_ptr<toms::res::cParticleRes>& m_spFx;   // the battle's effects file
    sPlayer& m_oPl;
    toms::sCinemaState& m_oCinemaState;
    const toms::sBattleViewState& m_oBView;                            // the 3D battle is allowed
};

struct sCinemaAnswers {
    std::function<const nlohmann::json*(const std::string&)> m_fnPlace;               // a battle place by its name ("": the floor's look)
    std::function<void()> m_fnLoadFx;
    std::function<std::string(const std::string&)> m_fnNameOf;                        // an actor's name in the player's language
    std::function<void(const nlohmann::json&)> m_fnStory;                             // a story action
    std::function<void(const nlohmann::json&, const std::string&)> m_fnFight;         // monsters, the place
    std::function<void(const std::string&, const std::string&, bool)> m_fnEnd;        // the scene, what it was started for, seen to its end
};

class cCinemaSystem : private sCinemaData {
public:
    using sData = sCinemaData;
    explicit cCinemaSystem(const sData& l_oD);
    // a scene of the 3D town (its "place": "town"): where its people stand
    void f_SetTownSpot(const glm::vec3& l_v3At) { m_v3TownSpot = l_v3At; }
    void f_SetAnswers(sCinemaAnswers l_oA) { m_oAnswers = std::move(l_oA); }

    bool f_CanPlay() const;                                       // the 3D figures and places are switched on
    // for: an event's id, given back at the end. step: where it starts (the steps before only put people in their places)
    bool f_Start(const nlohmann::json& l_jScene, int l_iStep, const std::string& l_strFor);
    void f_Stop();                                                // off at once: no end is told
    void f_FightOver(bool l_bWon);

    bool f_On() const { return m_oCinemaState.m_bOn; }
    bool f_ShowsPlace() const { return m_oCinemaState.f_Shows() && !f_OnFloor(); }
    bool f_OnFloor() const;
    bool f_InTown() const { return m_bTown && f_ShowsPlace(); }   // the host draws the town, as a floor, with this camera
    void f_Update(int l_iMs);

    // ---- the player's
    void f_Press();
    void f_MoveChoice(int l_iDir);
    void f_HoldSkip(bool l_bHeld) { m_bSkipKey = l_bHeld; }
    bool f_UiEvent(const std::string& l_strName, int l_iArg);     // cinema.rml's buttons; false: not one of them
    void f_FillUi(sUiCinema& l_oU, bool l_bBlack = false) const;   // black: its fight is over, its next picture not here yet

    // ---- the host's (as cBattleSystem's)
    const nlohmann::json* f_Stage() const;
    nlohmann::json f_StageAhead() const;                          // the place it will come to, while the floor still shows
    sBattle3DCamera f_Camera(const glm::vec2& l_v2Device, const glm::vec4& l_v4Canvas);
    std::vector<sBattle3DLight> f_Lights() const;
    std::vector<glm::vec4> f_Shadows() const { return m_oPeople.f_Shadows(); }
    sWalk3DCamera f_TownCamera();
    void f_SetView(bool l_bOn, const glm::mat4& l_mat4ViewProj, const glm::vec2& l_v2Device, const glm::vec4& l_v4Design);
    void f_LeadFloorCamera(sWalk3DCamera& l_oCam, float l_fDtSeconds);
    void f_Draw();
    void f_DrawOnFloor(float l_fHeroHeight, const std::function<float(float, float)>& l_fnGround);   // its people beside the walking hero
    void f_DrawWatching();                                        // during the fight: who stands by (its "watch")

    // ---- the editor (src/editor/cinematic_editor*): the real thing, but no story, no fight, and time as it says
    struct sPreview { bool m_bOn = false, m_bPaused = false; };
    void f_Preview(const nlohmann::json& l_jScene, int l_iStep, int l_iMs, bool l_bPaused);
    void f_SetPaused(bool l_bPaused) { m_oPreview.m_bPaused = l_bPaused; }
    void f_TakeCamera(const sSceneView* l_pView) { m_bOwnView = l_pView != nullptr; if (l_pView) m_oOwnView = *l_pView; }   // null: the scene's again
    sSceneView f_ViewNow() const { return m_bOwnView ? m_oOwnView : m_oCamera.f_View(); }
    const cScenePlayer& f_Player() const { return m_oPlayer; }
    const cSceneCast& f_People() const { return m_oPeople; }
    bool f_Waiting() const { return f_ShowsPlace() && !m_bShown; }   // the place or the people are still being read

private:
    void f_Cue(const sSceneCue& l_oC, bool l_bQuick);
    void f_StepBegins(const sSceneStep& l_oS);
    void f_End(bool l_bSeen);
    void f_Music(const nlohmann::json& l_jC);
    void f_FillWords(sUiCinema& l_oU) const;
    bool f_ToScreen(const glm::vec3& l_v3P, glm::vec2& l_v2Out) const;

    sCinemaAnswers m_oAnswers;
    cScenePlayer m_oPlayer;
    cSceneCast m_oPeople;
    cSceneCamera m_oCamera;
    std::string m_strFor;
    bool m_bTown = false;
    glm::vec3 m_v3TownSpot{0.0f};
    nlohmann::json m_jStage;                   // the place now
    std::vector<std::string> m_vWatch;
    bool m_bReady = false;                     // the figures' files are read
    int m_iWaitedMs = 0;
    float m_fClockMs = 0.0f;
    float m_fBlack = 0.0f, m_fBlackTo = 0.0f, m_fBlackMs = 0.0f;
    bool m_bSkipKey = false, m_bSkipButton = false;
    float m_fSkipMs = 0.0f;
    std::string m_strMusicBefore;
    bool m_bPriming = false;                   // the steps before the first one shown: people and the picture only
    // on the floor
    std::string m_strFloorAt;                  // whom the camera goes to
    float m_fFloorMs = 0.0f, m_fFloorGlide = 1200.0f, m_fFloorNear = 0.55f;
    int m_iFloorShots = 0;
    // the host's view of the last frame
    bool m_bShown = false;
    glm::mat4 m_mat4ViewProj{1.0f};
    glm::vec2 m_v2Device{0.0f};
    glm::vec4 m_v4Design{0.0f, 0.0f, 1.0f, 1.0f};
    sPreview m_oPreview;
    bool m_bOwnView = false;
    sSceneView m_oOwnView;
};

}  // namespace toms
