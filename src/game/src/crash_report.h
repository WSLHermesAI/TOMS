// crash_report.h -- Windows: when the game crashes (an access violation, a stack overflow, ...), the call stack is written
// to stderr (an auto-play run's run.log) and to log/crash.log, with function names and file:line from toms_game.pdb, so a
// crash in a hidden or scripted run can be found with no debugger. Other platforms: it does nothing.
#pragma once

namespace toms {

// At the top of main: the handler for a crash nobody catches. l_bQuietAsserts (a hidden or scripted run: nobody to click
// a box): a Debug build's failed assert or CRT error goes to stderr and the program stops, with no "Debug Assertion
// Failed" box left waiting.
void f_CrashReportInstall(bool l_bQuietAsserts = false);

} // namespace toms
