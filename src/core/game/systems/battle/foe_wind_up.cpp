// foe_wind_up.cpp -- see foe_wind_up.h
#include "foe_wind_up.h"

#include <algorithm>
#include <cmath>

namespace toms {

float f_WindUpSpeed(const sWindUpFrame& l_oF) {
    const float l_fLeft = l_oF.m_fBlowMs - l_oF.m_fClipMs;   // of the clip, to the blow
    if (l_fLeft <= 0.0f) return 1.0f;
    const float l_fStep = std::max(1.0f, l_oF.m_fStepMs);
    if (l_oF.m_fSinceHitMs >= 0.0f) return std::clamp(l_fLeft / std::max(l_fStep, 110.0f - l_oF.m_fSinceHitMs), 1.0f, 12.0f);   // it came early: quickly
    const float l_fStrike = std::min(240.0f, l_oF.m_fBlowMs * 0.5f);   // the blow itself, at its own speed
    if (l_oF.m_fToHitMs <= l_fStrike) return std::clamp(l_fLeft / std::max(l_fStep, l_oF.m_fToHitMs), 0.0f, 12.0f);
    const float l_fWant = (l_oF.m_fBlowMs - l_fStrike) * std::clamp(l_oF.m_fWound, 0.0f, 1.0f);
    return std::clamp((l_fWant - l_oF.m_fClipMs) / l_fStep, 0.0f, 3.0f);
}

glm::vec3 f_WindUpTint(float l_fWound, float l_fMs, bool l_bTold) {
    if (l_fWound <= 0.0f) return glm::vec3(1.0f);
    if (l_bTold) return {1.9f, 1.45f, 1.35f};
    const float l_fBeat = 0.5f - 0.5f * std::cos(l_fMs * (0.007f + 0.013f * l_fWound));   // faster and faster
    const float l_fK = std::min(1.0f, l_fWound) * l_fBeat;
    return {1.0f + 0.75f * l_fK, 1.0f - 0.10f * l_fK, 1.0f - 0.18f * l_fK};
}

float f_WindUpShake(float l_fWound, float l_fMs) {
    if (l_fWound <= 0.0f) return 0.0f;
    return 0.013f * l_fWound * l_fWound * std::sin(l_fMs * 0.085f);
}

}  // namespace toms
