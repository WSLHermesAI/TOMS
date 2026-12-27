// cined_selftest.h -- the Cinematic Editor's own tests: without a GPU (--selftest) and with the game running (--smoke=<png>).
#pragma once
#include <QString>

namespace cined {
class cCinematicWindow;
int f_SelfTest(cCinematicWindow& l_oW);                         // how many failed
void f_StartSmoke(cCinematicWindow& l_oW, const QString& l_oPng);   // ends the program: 0 = ok
}  // namespace cined
