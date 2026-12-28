// actor_editor.h -- the binding editor of the 3D fighters (docs/engine/29_3D_HERO.md §4): one fighter with his weapon on the
// battle's own stage, a target in front of him, one clip playing with everything bound to it. The fighter, the arrow and the
// effects are the game's (toms::cActor3D, the particle runtime, cBattleStage): what is seen here is what the game shows.
//
// This class is the scene and the playing, without any window: its picture is shown by cActorView, the window around it is
// cActorWindow, the file cActorFile. What it tells is data; the window puts it into words, in the language chosen.
#pragma once
#include "actor3d.h"
#include "actor_file.h"
#include "actor_models.h"
#include "Audio.h"
#include "battle_stage.h"
#include "bgfx_renderer.h"
#include "fx_place.h"
#include "gltf_model.h"
#include "particle_fx.h"
#include "resource.h"
#include "resource_types.h"
#include "weapon_play.h"

#include <json.hpp>

#include <memory>
#include <string>
#include <vector>

namespace toms::next {

// Who can be edited: the hero with each weapon, in the battle and walking, each monster, and the actors only used as a base
struct sWho {
    std::string m_strActor, m_strWeapon, m_strMonster;             // a weapon: the hero with it; neither: only a base for others
    bool m_bWalk = false;
    bool f_Monster() const { return !m_strMonster.empty(); }
};

class cActorEditor {
public:
    bool f_Start(const std::string& l_strAssetDir, bool l_bWait, std::string& l_strError);
    void f_Stop();                                                 // before bgfx goes
    void f_Update(float l_fMs);
    void f_Draw(float l_fDtSeconds, uint32_t l_uW, uint32_t l_uH);

    void f_SavePicture(const std::string& l_strFile) { m_upRen->f_SavePNG(l_strFile); }   // of the next frame

    // ---- what is edited
    cActorFile& f_File() { return m_oFile; }
    const std::vector<sWho>& f_Everyone() const { return m_vWho; }
    int f_Who() const { return m_iWho; }
    void f_Pick(int l_iWho);
    bool f_PickByName(const std::string& l_strActor);              // an actor's name
    const sActorDef& f_Def() const { return m_oDef; }
    void f_SetDef(const sActorDef& l_oDef);                        // changed: into the file and onto the fighter
    void f_ReloadDef();                                            // after an undo
    cActor3D* f_Actor() { return m_upActor.get(); }
    const std::vector<std::string>& f_BadFiles() const { return m_vBadFiles; }   // without an actor: the files that do not load; none: it has no clips
    // The name the game shows for a monster or a weapon ({"en", "zh_TW"}); null: none
    nlohmann::json f_ShownName(const std::string& l_strId) const;

    // ---- playing
    void f_Play(const std::string& l_strClip);
    void f_Seek(float l_fMs);                                      // that moment, standing still
    void f_SetPaused(bool l_bPaused) { m_bPaused = l_bPaused; }
    bool f_Paused() const { return m_bPaused; }
    const std::string& f_Clip() const { return m_strClip; }
    std::string f_ClipName() const;                                // the file's own name of it (an alias resolved)
    float f_TimeMs() const { return m_upActor ? m_upActor->f_TimeMs() : 0.0f; }
    int f_LengthMs() const { return m_upActor ? m_upActor->f_LengthMs(m_strClip) : 0; }
    int f_ArrowLandsMs() const;                                    // of this clip's first shot; -1: none
    void f_Try(const sActorEvent& l_oE);                           // that event now
    bool m_bRepeat = true;
    float m_fSpeed = 1.0f;
    int m_iWeaponLevel = 1;                                        // whose "@release" and hit effects play
    int m_iTarget = 0;                                             // 0 the post, 1.. the monsters
    const std::vector<std::string>& f_Targets() const { return m_vTargets; }   // (monster ids)
    size_t f_EffectsPlayed() const { return m_nEffectsPlayed; }    // (the self-test)
    size_t f_EffectsMissing() const { return m_nEffectsMissing; }

    // ---- names to choose from
    std::vector<std::string> f_EffectNames() const;
    std::vector<std::string> f_SoundKeys() const;
    void f_PlaySound(const std::string& l_strKey) { m_oAudio.f_Play(l_strKey); }

    // ---- the camera
    void f_GameCamera() { m_bGameCamera = true; }
    void f_ViewFrom(float l_fYawDeg, float l_fPitchDeg);           // round the fighter
    void f_Orbit(float l_fDx, float l_fDy);
    void f_Pan(float l_fDx, float l_fDy);
    void f_Zoom(float l_fSteps);
    bool f_OnGameCamera() const { return m_bGameCamera; }
    bool f_ToScreen(const glm::vec3& l_v3P, glm::vec2& l_v2Out) const;

private:
    struct sPlaying { fx::cEffectInstance m_oFx; sFxPlace m_oPlace; bool m_bTarget = false; };

    void f_ListEveryone();
    void f_Make();
    void f_Stand();
    void f_OnCue(const sActorCue& l_oC);
    void f_StartFx(const std::string& l_strName, const sFxPlace& l_oP, bool l_bTarget);
    void f_Hit();
    glm::vec3 f_TargetPoint() const;
    std::string f_WeaponFx(bool l_bHit) const;
    float f_GameMetresPerPx(const glm::vec3& l_v3P) const;
    cBattleStage::sCamera f_Camera(uint32_t l_uW, uint32_t l_uH) const;

    std::string m_strAssetDir;
    std::vector<std::string> m_vBadFiles;
    nlohmann::json m_jEnemies, m_jItems, m_jText;                  // (their names)
    cActorFile m_oFile;
    cActorModels m_oModels;
    std::unique_ptr<cBgfxRenderer> m_upRen;
    std::unique_ptr<res::cResourceManager> m_upRes;
    std::shared_ptr<res::cParticleRes> m_spFx;
    cBattleStage m_oStage;
    nlohmann::json m_jStage;
    std::string m_strStageKey;
    sWeaponPlayTable m_oWeapons;
    sAudio m_oAudio;
    bool m_bWait = false;

    std::vector<sWho> m_vWho;
    int m_iWho = -1;
    sActorDef m_oDef;
    std::unique_ptr<cActor3D> m_upActor, m_upTarget;
    int m_iTargetMade = -1;
    std::vector<std::string> m_vTargets;
    std::shared_ptr<const gltf::sModel> m_spPost;
    gltf::cPose m_oPostPose;
    float m_fPostLean = 0.0f;                                      // the post, struck: how far it still swings

    std::string m_strClip;
    bool m_bPaused = false;
    float m_fRestMs = 0.0f;                                        // since the clip ended
    std::vector<sPlaying> m_vFx;
    uint32_t m_uSeed = 0;
    size_t m_nEffectsPlayed = 0, m_nEffectsMissing = 0;

    bool m_bGameCamera = true;
    float m_fYaw = 200.0f, m_fPitch = 12.0f, m_fDistance = 5.0f;
    glm::vec3 m_v3Focus{0.0f};
    glm::mat4 m_mat4ViewProj{1.0f};
    glm::vec2 m_v2Window{1.0f};
};

}  // namespace toms::next
