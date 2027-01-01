// town_view.h -- the 3D town (docs/gameplay/39_TOWN_3D.md §4): opened from the main screen, walked by the hero, its places open what
// the main screen's buttons open. An object of its own: it keeps the hero's place there, the camera (town_camera.h), the way
// he walks and what stands where (town_plan.h), and gives the host its stage, camera and shadows as a floor does
// (walk_view3d.h). A place entered goes out as an event of the main screen (f_SetOnEnter).
#pragma once

#include "game_fwd.h"
#include "town_camera.h"
#include "town_crowd.h"
#include "town_plan.h"
#include "walk_hero3d.h"

#include <json.hpp>   // it holds its file and its stage

#include <functional>
#include <string>
#include <vector>

namespace toms {

struct sTownViewData {
    cIRenderer*& m_pRen;
    toms::cActorCast& m_oCast;
    toms::cOwnedGear& m_oGear;
    toms::cLocale& m_oLocale;
    sAudio& m_oAudio;
    toms::cGameArt& m_oArt;
    const bool& m_bPhone;
    const toms::sGameSettings& m_oSettings;
};

class cTownView : private sTownViewData {
public:
    using sData = sTownViewData;
    explicit cTownView(const sData& l_oD) : sTownViewData(l_oD), m_oCrowd({l_oD.m_pRen, l_oD.m_oLocale, l_oD.m_oArt, l_oD.m_oCast}) {}

    // data/town.json, data/town_people.json; a model missing and nowhere to download it from: no town
    void f_Load(const nlohmann::json& l_jFile, const nlohmann::json& l_jPeople, std::function<bool(const std::string&)> l_fnHasFile);
    void f_SetOnEnter(std::function<void(const std::string&)> l_fnFn) { m_fnOnEnter = std::move(l_fnFn); }
    // who is home (docs/gameplay/40): a village place -> its flag, a flag of the run; and a talk begun: the place, the person's id
    void f_SetRecord(std::function<std::string(const std::string&)> l_fnPlaceFlag, cRescueBook::tFlag l_fnFlag) { m_fnFlag = l_fnFlag; m_oCrowd.f_SetRecord(std::move(l_fnPlaceFlag), std::move(l_fnFlag)); }
    void f_SetOnTalk(std::function<void(const std::string&, const std::string&)> l_fnFn) { m_fnOnTalk = std::move(l_fnFn); }
    void f_SetItems(std::function<int(const std::string&)> l_fnHeld, std::function<std::string(const std::string&)> l_fnName) { m_oCrowd.f_SetItems(std::move(l_fnHeld), std::move(l_fnName)); }
    bool f_Dress(nlohmann::json& l_jTalk, const std::string& l_strWho) { return m_oCrowd.f_Dress(l_jTalk, l_strWho); }   // their gift or request before their talk
    // the web (docs/engine/26 §4.7): its files are downloaded when it is first opened. here: are they all; ask: get them
    void f_SetDownload(std::function<bool()> l_fnHere, std::function<void()> l_fnAsk) { m_fnHere = std::move(l_fnHere); m_fnAsk = std::move(l_fnAsk); }
    bool f_Has() const { return m_oPlan.f_Loaded() && (m_bFiles || m_fnHere); }
    void f_SetWebLocked(bool l_bLocked) { m_bWebLocked = l_bLocked; }   // (a test opens it)
    bool f_Locked() const { return m_fnHere && m_bWebLocked; }   // town.json "webLocked": too much to download for now (docs/engine/26 §4.7)

    bool f_IsOpen() const { return m_bOpen; }
    void f_SetOpen(bool l_bOpen);
    bool f_OnHero() const { return m_oCamera.f_OnHero(); }
    void f_SwitchView();
    bool f_Event(const std::string& l_strName, int l_iArg);   // a button of main.rml; false: not one of the town's
    void f_FillUi(sUiMain& l_oM) const;

    // ---- the player, while nothing is open over the town
    void f_Hold(int l_iDx, int l_iDy, int l_iTurn);              // the keys held: a way on the screen, a turn of the camera
    void f_Pointer(int l_iPhase, float l_fPx, float l_fPy);      // 0 pressed on the town, 1 moved, 2 let go: a tap walks, a drag turns
    void f_Wheel(float l_fSteps) { m_oCamera.f_Zoom(l_fSteps); }
    void f_EnterNear();                                          // the person near him, else the door he stands at
    void f_Update(int l_iDtMs, bool l_bFree);                    // free: nothing open over it
    void f_KeepReady(int l_iDtMs);                               // closed, the main screen shown: as big as its people, for f_StageAhead

    // ---- the host's (as cWalkView3D's)
    const nlohmann::json& f_Stage() const;                        // null while it is closed
    // where a scene in the town plays: the first of "spots" ([{at: [x, z], people, until}]) that stands now; its middle when none does
    glm::vec3 f_SceneSpot(const nlohmann::json& l_jSpots) const;
    const nlohmann::json& f_StageAhead() const;                   // the same one before it is opened: loaded while the main screen shows
    const std::string& f_StageKey() const { f_StageNow(); return m_strStageKey; }
    sWalk3DCamera f_Camera(float l_fDtSeconds);
    void f_SetView(bool l_bOn, const glm::mat4& l_mat4ViewProj, const glm::vec2& l_v2Device, const glm::vec4& l_v4Design);
    std::vector<glm::vec4> f_Shadows() const;                     // (the hero's first)
    std::vector<sBattle3DLight> f_Lights(int l_iMost) const;      // the lamps and fires nearest to what the camera looks at
    void f_Draw();

    const glm::vec2& f_HeroAt() const { return m_v2Hero; }
    void f_LookAgain() { if (m_bOpen) f_Grow(false); }   // a house finished just now stands at once
    // the plot of this door while its house is a ruin (docs/gameplay/53 §1): nothing of it opens, wherever it is asked for. Null: open
    const nlohmann::json* f_RuinOf(const std::string& l_strAct) const;
    const cTownPlan& f_Plan() const { return m_oPlan; }
    const cTownCrowd& f_Crowd() const { return m_oCrowd; }
    int f_GrownAt() const { return m_iGrownAt; }   // the number of rescued people it last grew at

private:
    void f_Tap(float l_fPx, float l_fPy);
    void f_GoTo(int l_iPlot);   // walks to its door, then in
    void f_GoIn(int l_iPlot);
    void f_GoTalk(int l_iWho);  // walks up to them, then talks
    void f_Talk(int l_iWho);
    void f_Stop();              // the way he was sent on is dropped
    void f_Grow(bool l_bFresh); // the record read again: the town as big as its people, those come home in it
    sTownLook f_LookNow() const;
    bool f_FilesHere() const;   // nothing of it left to download
    const nlohmann::json& f_StageNow() const;
    bool f_ToScreen(const glm::vec3& l_v3P, glm::vec2& l_v2Out) const;

    cTownPlan m_oPlan;
    cTownCamera m_oCamera;
    cTownCrowd m_oCrowd;
    cWalkHero3D m_oHero3D;
    std::function<void(const std::string&)> m_fnOnEnter;
    std::function<void(const std::string&, const std::string&)> m_fnOnTalk;
    std::function<bool()> m_fnHere;                // the web's: null where every file is on the disk
    std::function<void()> m_fnAsk;
    std::function<bool(const std::string&)> m_fnFlag;   // a flag of the run
    bool m_bWebLocked = false;
    bool m_bFiles = false;                         // every model of town.json is on the disk
    mutable bool m_bHere = false;                  // all downloaded: they stay
    bool m_bOpen = false;
    int m_iGrownAt = -1;                           // the plan is the one of so many people (-1: none yet)
    float m_fReadIn = 0.0f;                        // seconds to the next look at the record
    int m_iTalkTo = -1, m_iTalking = -1;           // the person he walks to; the one he talks with now
    float m_fTalkWay = 0.0f;                       // seconds to another way to them
    glm::vec2 m_v2Hero{0.0f}, m_v2Way{0.0f};       // his feet; the way he walks now
    float f_Pace(bool l_bKeys, float l_fDt);   // metres a second now: he sets out walking and runs when the way is long
    float m_fWalkSpeed = 1.7f, m_fRunAfter = 1.5f, m_fGoing = 0.0f, m_fPace = 0.0f;   // seconds he walks first; how long he has been going; his speed now
    float m_fFace = 0.0f, m_fSpeed = 3.6f, m_fHeroHeight = 1.6f, m_fHeroShadow = 0.45f;
    double m_dClockMs = 0.0;
    std::string m_strWeapon;                       // the 3D hero's when the one worn has none
    glm::ivec3 m_v3Held{0};
    std::vector<glm::vec2> m_vWay;                 // a tap's way, its corners left
    int m_iGoingTo = -1;                           // the plot he goes in at its end
    bool m_bPressed = false, m_bDragged = false;
    glm::vec2 m_v2PressAt{0.0f}, m_v2LastAt{0.0f};
    // the host's view of the last frame
    bool m_bShown = false;
    glm::mat4 m_mat4ViewProj{1.0f};
    glm::vec2 m_v2Device{0.0f};
    glm::vec4 m_v4Design{0.0f, 0.0f, 1.0f, 1.0f};
    nlohmann::json m_jWhole, m_jFile;              // data/town.json; ... with only what stands (what the board's quests built: town_work_book.h)
    std::string m_strBuilt;                        // which of them it was made for
    mutable nlohmann::json m_jStage;
    mutable std::vector<sBattle3DLight> m_vLights;   // of the stage now
    mutable std::string m_strStageKey, m_strStageFor;
};

}  // namespace toms
