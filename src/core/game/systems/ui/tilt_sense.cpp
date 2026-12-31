// tilt_sense.cpp -- see tilt_sense.h.
#include "tilt_sense.h"

#include <algorithm>
#include <cmath>

namespace toms {
namespace {

constexpr float g_fFull = 0.35f, g_fStill = 0.03f;   // radians: 20 degrees are all of it, under 2 nothing
constexpr float g_fTrust = 4.0f;                     // 1/s: how fast the accelerometer's down is taken over

}  // namespace

void cTiltSense::f_Gyro(const glm::vec3& l_v3RadPerS, float l_fDt) {
    if (!m_bKnown || !(glm::length(l_v3RadPerS) < 60.0f)) return;   // (not a number: no)
    const glm::vec3 l_v3New = m_v3Up - glm::cross(l_v3RadPerS, m_v3Up) * std::clamp(l_fDt, 0.0f, 0.1f);   // what stands still in the world turns the other way in the phone
    if (glm::length(l_v3New) > 0.1f) m_v3Up = glm::normalize(l_v3New);
}

void cTiltSense::f_Accel(const glm::vec3& l_v3Ms2, float l_fDt) {
    const float l_fLong = glm::length(l_v3Ms2);
    if (!(l_fLong > 2.0f && l_fLong < 40.0f)) return;   // (falling, shaken hard, not a number)
    const glm::vec3 l_v3Up = l_v3Ms2 / l_fLong;
    if (!m_bKnown) { m_v3Up = l_v3Up; m_bKnown = true; return; }
    const glm::vec3 l_v3New = glm::mix(m_v3Up, l_v3Up, 1.0f - std::exp(-g_fTrust * std::clamp(l_fDt, 0.0f, 0.1f)));
    if (glm::length(l_v3New) > 0.1f) m_v3Up = glm::normalize(l_v3New);
}

float cTiltSense::f_Angle(int l_iQuarters) const {
    static const glm::vec3 l_arrRight[4] = {{1.0f, 0.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}};
    return -std::asin(std::clamp(glm::dot(m_v3Up, l_arrRight[((l_iQuarters % 4) + 4) % 4]), -1.0f, 1.0f));
}

float cTiltSense::f_Way(float l_fAngle, float l_fLevel) {
    const float l_fOff = l_fAngle - l_fLevel, l_fFar = std::max(0.0f, std::fabs(l_fOff) - g_fStill) / (g_fFull - g_fStill);
    return std::copysign(std::min(1.0f, l_fFar), l_fOff);
}

}  // namespace toms
