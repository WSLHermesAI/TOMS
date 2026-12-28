// battle_view_state.h -- what the battle screen shows: the 3D stage's view, the fighters' boxes, the hero's and the
// monsters' rigs, the place's air effects, the battle's particles, the plays' on-screen state (cGame::m_oBView).
// It goes to the battle node with the battle's functions (docs/project/14_GAME_NODES.md §5 step 1).
// One of cGame's state groups (docs/project/14_GAME_NODES.md §8).
#pragma once

#include "battle_state.h"    // toms::g_iMaxFoes (battle_party.h)
#include "actor3d.h"         // toms::cActor3D
#include "fx_place.h"        // toms::sFxPlace
#include "particle_fx.h"     // toms::fx::cEffectInstance

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <glm/glm.hpp>
#include <json.hpp>

namespace toms {

// A hit lighting the 3D stage a moment
struct sBattle3DFlash { glm::vec3 m_v3Pos{0.0f}, m_v3Color{1.0f}; float m_fIntensity = 8.0f, m_fRange = 5.0f; int m_iDelayMs = 0, m_iMs = 0, m_iMsMax = 1; };

// One rig a foe (cs.foes, the same order).
struct sFoeRig {
    std::unique_ptr<cActor3D> m_upActor;           // its 3D figure (actors3d.json), made on its first state
    glm::vec4 m_v4Tint{1.0f};                      // enemies.json "tint": a monster made from another's look
    std::string m_strState, m_strClip;
    std::string m_strFor;                          // the monster the figure was made for (transformInto: a new one)
    std::string m_strBeatClip;                     // the clip of its attack beat, started (f_StepBeatActor)
    int m_iStartAtMs = 0;                          // ...the next clip asked for starts this far in
    std::string m_strRequest;                      // attack / hurt / die: played from the start on the next update
    int m_iFlashMs = 0;                            // just hit: its colours white for this long
};

// One of the battle's particle effects (media/fx/battle.particle)
struct sBattleFx {
    fx::cEffectInstance m_oFx;
    sFxPlace m_oPlace;        // a 3D fighter's: in the scene, not on the screen
    bool m_bOverUi = false;   // drawn over the UI (a track hint)
    // A projectile (docs/gameplay/20 §5): it flies from `from` to `to` on a low arc; there it stops making particles (its
    // trail fades) and its impact plays, with a sound.
    bool m_bFlying = false;
    glm::vec2 m_v2From{0.0f}, m_v2To{0.0f};
    int m_iFlightMs = 0, m_iAgeMs = 0;
    std::string m_strImpact, m_strImpactSound;
};

// What f_WandCues has played (the staff's hints)
struct sWandSeen { int m_iClockMs = -1, m_iLit = 0, m_iShown = 0, m_iPhase = -1; };

struct sBattleViewState {
    // ---- the battle in 3D (f_SetBattle3DView, docs/gameplay/21) ----
    bool m_bBattle3DAllowed = false, m_bBattle3DOn = false, m_bBattle3DComing = false;
    glm::mat4 m_mat4Battle3DViewProj{1.0f};
    glm::vec4 m_v4Battle3DDesign{0.0f, 0.0f, 1.0f, 1.0f};
    glm::vec2 m_v2Battle3DDevice{0.0f};
    nlohmann::json m_jBattle3DStage;                     // this battle's "stages3d" row (null: none); chosen when it opens
    int m_iBattle3DTimeMs = 0;                           // the camera's breathing
    std::vector<sBattle3DFlash> m_vBattle3DFlashes;      // hits lighting the stage a moment
    std::vector<fx::cEffectInstance> m_vStageFireFx;     // the braziers' fire (battle.json stage "fires"), one each
    glm::vec3 m_v3BattleTravel{0.0f}, m_v3TravelFrom{0.0f}, m_v3TravelTo{0.0f};   // the 3D stage's offset: the monster's place now
    glm::vec3 m_v3HeroCarry{0.0f};                       // ...and how far from his spot the hero starts that run (he won at the monster)
    int m_iRunPuffStep = -1;                             // the hero running on: the last step that puffed dust

    // ---- the fighters' boxes (setBattleBoxes; the 1024 x 768 layout with one monster until told) ----
    glm::vec4 m_v4UiPlayerBox{262, 84, 134, 134};        // the layout's boxes (their shape is kept in 3D)
    glm::vec4 m_arrUiFoeBox[g_iMaxFoes] = {{652, 84, 134, 134}, {652, 84, 134, 134}, {652, 84, 134, 134}, {652, 84, 134, 134}};
    glm::vec4 m_v4PlayerBox{262, 84, 134, 134};
    glm::vec4 m_arrFoeBox[g_iMaxFoes] = {{652, 84, 134, 134}, {652, 84, 134, 134}, {652, 84, 134, 134}, {652, 84, 134, 134}};
    bool m_bBattleBoxesKnown = false;                    // the battle screen has laid out this battle's fighters (a play waits for it)
    glm::vec4 m_v4TouchArmedArea{0.0f};                  // where the waiting play was armed (re-armed if the layout moves)
    glm::vec2 m_v2HeroShift{0.0f};                       // the hero's picture, easing toward its cell
    float m_fHeroStepPx = 0.0f;                          // on a 3D stage: that step's pixels a metre and its way across, by the stage's own view
    glm::vec3 m_v3HeroStepRight{1.0f, 0.0f, 0.0f};
    std::vector<glm::vec2> m_vComboPointsOnScreen;       // where the UI drew the track's points (GameUi, a frame late)

    // ---- the hero on the battle screen (battleRigState): the weapon its look was made for, and the view playing it ----
    std::string m_strBattleRigClip;   // the clip the battle picture plays for the rig state ("" = none found)
    float m_fBattleRigSpeed = 1.0f;   // ...this many times faster (a move's volley, special_moves.json "speed")
    std::string m_strBattleRigWeapon;
    std::unique_ptr<cActor3D> m_upHero;             // his 3D figure, by the weapon he wears (actors3d.json "hero")
    std::string m_strBattleRigState;
    std::string m_strReleaseFx;                     // his weapon's effect, waiting for his clip's "@release"
    int m_iBlowInMs = 0;                            // ...his blow lands in this long: the monster falls no sooner
    int m_iBlowMostMs = 0;                          // ...the next clip's blow at most this long after the tap (0: battle.json "blow" "blowMs")
    float m_fArrowBurst = 0.0f;                     // the arrow let go now bursts this big where it hits (0: none)
    int m_iBlowsLanded = 0, m_iArrowsLanded = 0, m_iArrowBlows = 0, m_iBlowsOffTime = 0;   // this fight's, for a test
    int m_iActorDt = 0;                                // this frame's time for the 3D fighters' clips: they move on while the fight waits for a beat or an introduction (not in a hit stop)
    int m_iLastAttackDamage = 0;                    // the last attack tap's damage (attack or miss)
    // ---- the monsters on the battle screen: one rig a foe ----
    std::vector<sFoeRig> m_vFoeRigs;

    // ---- the fight's place (battle.json "stages3d"; battle_places.h) ----
    bool m_bPlacePicked = false;             // this fight's place, its air and its music are chosen
    bool m_bStageAsked = false;              // ...and the host has had a frame to say if its 3D stage comes
    std::vector<fx::cEffectInstance> m_vAirFx;   // what floats in its air (the place's "air"), over the whole screen
    std::vector<std::unique_ptr<cActor3D>> m_vWaiting;   // a boss's sequence: the monsters still to come, by step

    // ---- the battle's particles: one-shot effects at the player's weapon or a monster, drawn over both ----
    std::vector<sBattleFx> m_vBattleFx;
    uint32_t m_uBattleFxSeed = 0;   // each effect of a battle its own seed, from 1 again each battle (the same fight looks the same)

    // ---- the plays on the screen ----
    sWandSeen m_oWandSeen;                    // what f_WandCues has played
    int m_iBowGatherMs = 0, m_iBowGatherBeats = 0;
    bool m_bBowStopHeard = false;             // the long bow's line stopped at the target's distance (its click played once)
    bool m_bTouchHeld = false;                // the press that is held began on the play (not on a button)
};

}  // namespace toms
