// actor3d.h -- one 3D fighter playing (docs/engine/29_3D_HERO.md §4): a model posed by clips of another file, the weapon in his
// hand (a model of its own, with its own clips), what happens during a clip (its events), and the arrow, which no model has: the
// program puts it on the string, lets it go, flies it and tells when it lands.
//
// Made from an actor's data (actor_book.h) once its files are there. Each frame it is given its place in the world and its target,
// then the time (f_Update). It tells what happens through one event (f_SetOnEvent): play this effect here, this sound; the owner
// plays them (the battle binds a monster's to that monster). It draws itself through cIRenderer::f_DrawWorldModel.
#pragma once

#include "actor_book.h"
#include "gltf_model.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

class cIRenderer;

namespace toms {
class cActorModels;

struct sActorCue {
    enum class eKind { Fx, Sound };
    eKind m_eKind = eKind::Fx;
    std::string m_strName;
    glm::vec3 m_v3At{0.0f};               // in the world
    std::string m_strFollow;              // not empty: it moves on with this place...
    glm::vec3 m_v3Offset{0.0f};           // ...this far from it
    float m_fScale = 1.0f, m_fTurn = 0.0f;
    bool m_bOnTarget = false;             // where the arrow landed
};

class cActor3D {
public:
    // Null: an actor's file is still on its way or does not load (cActorModels).
    static std::unique_ptr<cActor3D> f_Make(const sActorDef& l_oDef, cActorModels& l_oModels);

    void f_SetOnEvent(std::function<void(const sActorCue&)> l_fnOn) { m_fnEvent = std::move(l_fnOn); }
    // Timings, places and effects changed (the actor editor); the files stay as they are
    void f_SetDef(const sActorDef& l_oDef) { m_oDef = l_oDef; }
    const sActorDef& f_Def() const { return m_oDef; }

    // ---- clips
    bool f_Has(const std::string& l_strClip) const { return f_Index(l_strClip) >= 0; }
    bool f_Play(const std::string& l_strClip, bool l_bRestart);
    void f_Stop();
    const std::string& f_Clip() const { return m_strClip; }           // as it was asked for
    std::string f_ClipName(const std::string& l_strClip) const;       // the file's own name of a clip (an alias resolved); "": none
    std::string f_Playing() const;                                    // the file's own name of it (an alias resolved)
    bool f_Finished() const;
    int f_LengthMs(const std::string& l_strClip) const;
    float f_TimeMs() const { return m_fMs; }
    std::vector<std::string> f_ClipNames() const;
    void f_SetSpeed(float l_fSpeed) { m_fSpeed = l_fSpeed; }          // until the next clip
    // A walk or run at the speed it really goes (metres a second), so its feet stay where they are put; false: its data has no "pace" for it
    bool f_PaceTo(float l_fMetresPerS, float l_fLeast, float l_fMost);
    void f_Update(float l_fMs);
    void f_SkipTo(float l_fMs);                                       // starts the clip part way in (no events of the part left out)
    void f_Seek(float l_fMs);                                         // that moment of the clip, no blending and no events (the editor)

    // ---- its place
    // The feet, the way it looks (radians about +Y, 0 = +Z), its height in metres
    void f_Stand(const glm::vec3& l_v3Feet, float l_fYaw, float l_fHeight);
    void f_SetTilt(const glm::vec2& l_v2Tilt) { m_v2Tilt = l_v2Tilt; }   // turned round its middle: forward and sideways, radians (lying, upside down); from the next f_Stand
    void f_LimitStep(float l_fM) { m_fStepMost = l_fM; }               // its clips step at most this far to the target
    void f_SetTarget(const glm::vec3& l_v3Target);
    // The blow: from a clip's start until it touches the target (an arrow: until it is there); -1: the clip has none
    int f_BlowMs(const std::string& l_strClip) const;
    // The clip playing goes on from just before its blow: at most l_iMostMs before it, an arrow's l_iLooseMs before it leaves.
    // How long until it touches now; -1: none
    int f_HurryToBlow(int l_iMostMs, int l_iLooseMs);
    void f_MissNext(bool l_bWide) { m_bWide = l_bWide; }               // the arrows let go now fly past
    // Hit: pushed this way (metres) and leaning with it, then back in its place; it starts most of the way there
    void f_Knock(const glm::vec3& l_v3Push, float l_fLeanDeg, float l_fMs);
    void f_JumpIn(float l_fMs);                                       // the clip just started is this far in already, its blend too
    bool f_Point(const std::string& l_strPlace, const glm::vec3& l_v3Offset, glm::vec3& l_v3Out) const;   // a place in the world
    glm::vec3 f_FxPoint() const;                                      // where the battle's effects on it start
    float f_Height() const { return m_fHeight; }
    float f_Tall() const;                                             // metres from its feet to its top as it stands now, without its weapon
    float f_Yaw() const { return m_fYaw; }
    float f_StepM() const { return m_fStepM; }                        // how far it has stepped to its target now
    std::vector<std::string> f_Places() const;                        // every place's name (the editor)
    bool f_ShotReady() const { return m_bNocked; }                    // an arrow is on the string
    size_t f_ShotsFlying() const { return m_vFlying.size(); }

    void f_ShowPart(const std::string& l_strName, bool l_bShow);      // one of its attached models: the sword put away, a rope cut
    void f_Draw(cIRenderer* l_pRen, const glm::vec4& l_v4Tint, int l_iFogKind = 0) const;

private:
    // A model with the clips of another file
    struct sPart {
        std::shared_ptr<const gltf::sModel> m_spModel;
        std::vector<gltf::sAnimation> m_vClips;
        gltf::cPose m_oPose;
        int m_iBone = -1;                     // an attached one: the fighter's node that carries it
        bool m_bShown = true;
    };
    struct sFlying { glm::vec3 m_v3From{0.0f}, m_v3To{0.0f}, m_v3Hit{0.0f}; float m_fMs = 0.0f, m_fTrailMs = 0.0f, m_fFlightMs = 1.0f; bool m_bWide = false; };
    struct sStuck { glm::vec3 m_v3Off{0.0f}, m_v3Way{0.0f}; float m_fMs = 0.0f; };   // in the target: the arrow's end from its aim point

    cActor3D() = default;
    int f_Index(const std::string& l_strClip) const;                  // of the body's clips; -1: none
    void f_Pose();
    void f_StepOn(float l_fMs);
    void f_FireEvents(float l_fFrom, float l_fTo);
    void f_Do(const sActorEvent& l_oE, float l_fLateMs);
    void f_Loose(float l_fLateMs);
    float f_FlightMs() const;
    int f_LooseAtMs(const std::string& l_strClip) const;              // when this clip lets an arrow go; -1: never
    void f_NockAt(float l_fMs);                                       // the arrow as it is at that moment of the clip
    float f_KnockNow() const;                                         // 0..1
    void f_Fly(float l_fMs);
    void f_Tell(const sActorCue& l_oC) const { if (m_fnEvent) m_fnEvent(l_oC); }
    glm::mat4 f_AttachMatrix(size_t l_nI) const;                      // an attached model's place, in the fighter's space
    bool f_PlaceMatrix(const std::string& l_strPlace, glm::mat4& l_mat4Out) const;
    glm::vec3 f_FlightPoint(const sFlying& l_oF, float l_fMs) const;
    glm::mat4 f_ShotMatrix(const glm::vec3& l_v3At, const glm::vec3& l_v3Way) const;
    bool f_OnString(glm::mat4& l_mat4Out) const;

    sActorDef m_oDef;
    sPart m_oBody;
    std::vector<sPart> m_vAttached;                                   // m_oDef.m_vAttach's, the same order
    std::shared_ptr<const gltf::sModel> m_spShot;
    gltf::cPose m_oShotPose;
    std::function<void(const sActorCue&)> m_fnEvent;

    std::string m_strClip;
    int m_iClip = -1;
    float m_fMs = 0.0f, m_fBlendMs = 0.0f, m_fSpeed = 1.0f;
    struct sLocal { glm::vec3 m_v3T, m_v3S; glm::quat m_qR; };
    std::vector<sLocal> m_vFrom;                                      // the pose the clip before left: blended out of
    glm::mat4 m_mat4Place{1.0f};
    glm::vec2 m_v2Tilt{0.0f};
    float m_fHeight = 1.0f;
    glm::vec3 m_v3Target{0.0f};
    glm::vec3 m_v3Feet{0.0f};
    float m_fYaw = 0.0f, m_fStepM = 0.0f, m_fStepMost = 100.0f, m_fOverMs = 0.0f;           // ...the time since its clip ended
    bool m_bNocked = false;
    bool m_bWide = false;
    float m_fNextFlightMs = 0.0f;                                     // f_HurryToBlow said so: the next arrow keeps to it
    std::vector<sFlying> m_vFlying;
    std::vector<sStuck> m_vStuck;
    float m_fShotLong = 0.0f;                                         // the arrow, from its end to its tip (its own units)
    glm::vec3 m_v3Knock{0.0f};
    float m_fKnockLean = 0.0f, m_fKnockMs = 0.0f, m_fKnockLong = 0.0f;
};

}  // namespace toms
