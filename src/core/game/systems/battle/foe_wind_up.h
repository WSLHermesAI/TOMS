// foe_wind_up.h -- a monster gathering strength for its blow (the owner, 2026-12-28: "it must not stand there dumbly while the
// prompt shows"; docs/gameplay/27 §2.6): its attack clip is drawn slowly back to just before the blow, trembling, its colours
// beating red, then the blow at its own speed, landing with the hit. Only the sums: the battle asks each frame
// (battle_system_actors.cpp) and does it to the monster's 3D figure. No game, no renderer.
#pragma once

#include <glm/glm.hpp>

namespace toms {

struct sWindUpFrame {
    float m_fClipMs = 0.0f;      // where its attack clip is
    float m_fBlowMs = 0.0f;      // where in the clip the blow lands (actors3d.json "hitMs")
    float m_fWound = 0.0f;       // how far it is wound up, 0..1 (attack_moment.h f_WindUp)
    float m_fToHitMs = 0.0f;     // until the hit
    float m_fSinceHitMs = -1.0f; // the hit has come (a quick dodge: before its time), this long ago; -1: not yet
    float m_fStepMs = 16.0f;     // this frame
};

float f_WindUpSpeed(const sWindUpFrame& l_oF);                       // its clip's speed this frame
glm::vec3 f_WindUpTint(float l_fWound, float l_fMs, bool l_bTold);   // its colours, times this; told: the flash just before the blow
float f_WindUpShake(float l_fWound, float l_fMs);                    // how far it trembles sideways, in its own heights

}  // namespace toms
