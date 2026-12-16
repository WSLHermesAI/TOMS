// time_text.h -- a time as text: "m:ss" (a wait, a climb) and "hh:mm:ss" (a run's play time).
#pragma once

#include <cstdio>
#include <string>

namespace toms {

// "m:ss"; a negative time reads as 0:00
inline std::string f_MinSec(int l_iSec) {
    if (l_iSec < 0) l_iSec = 0;
    char l_arrB[24];
    std::snprintf(l_arrB, sizeof(l_arrB), "%d:%02d", l_iSec / 60, l_iSec % 60);
    return l_arrB;
}

// "hh:mm:ss"; a negative time reads as 00:00:00
inline std::string f_HourMinSec(int l_iSec) {
    if (l_iSec < 0) l_iSec = 0;
    char l_arrB[32];
    std::snprintf(l_arrB, sizeof(l_arrB), "%02d:%02d:%02d", l_iSec / 3600, (l_iSec / 60) % 60, l_iSec % 60);
    return l_arrB;
}

}  // namespace toms
