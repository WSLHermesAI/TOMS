// system_memory.cpp -- see system_memory.h.
#include "system_memory.h"

#if defined(_WIN32)
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#  include <psapi.h>   // K32GetProcessMemoryInfo: in kernel32, no other library
#endif

toms::next::sSystemMemory toms::next::f_ReadSystemMemory() {
    sSystemMemory l_oM;
#if defined(_WIN32)
    MEMORYSTATUSEX l_oAll{};
    l_oAll.dwLength = sizeof l_oAll;
    PROCESS_MEMORY_COUNTERS_EX l_oOwn{};
    if (!GlobalMemoryStatusEx(&l_oAll) || !K32GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&l_oOwn, sizeof l_oOwn)) return l_oM;
    l_oM.m_u64Used = l_oOwn.PrivateUsage;
    l_oM.m_u64Free = l_oAll.ullAvailPhys;
    l_oM.m_u64Total = l_oAll.ullTotalPhys;
#endif
    return l_oM;
}
