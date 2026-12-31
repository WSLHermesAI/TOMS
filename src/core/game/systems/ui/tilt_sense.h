// tilt_sense.h -- how far a phone is tilted to the left or the right, from its gyroscope and its accelerometer together
// (docs/gameplay/50 §2.5): the gyroscope follows a turn at once, the accelerometer knows where down is and keeps it from drifting.
// Works however the phone is held, upright or flat, and whichever way its screen is turned. No SDL here: app_tilt.cpp feeds it
// (unit.town_work_test).
#pragma once

#include <glm/glm.hpp>

namespace toms {

class cTiltSense {
public:
    // In the phone's own axes (x right, y up, z toward the player, as it is held by nature)
    void f_Gyro(const glm::vec3& l_v3RadPerS, float l_fDt);
    void f_Accel(const glm::vec3& l_v3Ms2, float l_fDt);
    void f_Reset() { m_bKnown = false; }
    bool f_Known() const { return m_bKnown; }
    // radians, + the right side down; quarters: how often the screen is turned from the phone's natural way, its right side going up
    float f_Angle(int l_iQuarters) const;

    static float f_Way(float l_fAngle, float l_fLevel);   // -1..1 for an angle, "level" being the one it was held at when the job began

private:
    glm::vec3 m_v3Up{0.0f, 1.0f, 0.0f};
    bool m_bKnown = false;
};

}  // namespace toms
