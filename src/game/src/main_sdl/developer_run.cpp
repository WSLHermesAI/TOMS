// developer_run.cpp -- see developer_run.h.
#include "developer_run.h"

#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#elif defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace toms::next {

namespace {
bool f_Look() {
#if defined(__EMSCRIPTEN__)
    return EM_ASM_INT({
        var h = (typeof location !== 'undefined' && location.hostname) || '';
        return (h === 'localhost' || h === '127.0.0.1' || h === '[::1]') ? 1 : 0;
    }) != 0;
#elif defined(_WIN32)
    if (IsDebuggerPresent()) return true;                                     // F5
    return GetEnvironmentVariableA("VSAPPIDNAME", nullptr, 0) > 0;            // Ctrl+F5: Visual Studio's own variable, handed to what it starts
#else
    return false;
#endif
}
}  // namespace

bool f_IsDeveloperRun() {
    static const bool g_bIs = f_Look();
    return g_bIs;
}

}  // namespace toms::next
