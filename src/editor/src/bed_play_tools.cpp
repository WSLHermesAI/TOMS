// bed_play_tools.cpp -- see bed_play_tools.h.
#include "bed_play_tools.h"

#include <algorithm>
#include <cmath>

namespace bed {

float f_SpeedOfSlider(int l_iPos) { return 0.25f * std::pow(2.0f, (float)l_iPos / 20.0f); }
int f_SliderOfSpeed(float l_fSpeed) { return std::clamp((int)std::lround(std::log2(std::max(l_fSpeed, 0.25f) / 0.25f) * 20.0f), 0, 140); }
QString f_Clock(int l_iMs) {
    const int l_iS = std::max(0, l_iMs) / 1000;
    return l_iS >= 3600 ? QString::asprintf("%d:%02d:%02d", l_iS / 3600, l_iS / 60 % 60, l_iS % 60) : QString::asprintf("%d:%02d", l_iS / 60, l_iS % 60);
}

}  // namespace bed
