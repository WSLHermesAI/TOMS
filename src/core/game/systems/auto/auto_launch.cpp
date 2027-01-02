// auto_launch.cpp -- auto-play's offscreen runs (auto_launch.h)
#include "auto_launch.h"
#include "field_keys.h"   // toms::field
#include <json.hpp>
#include <cctype>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace toms {

namespace {
#ifdef _WIN32
std::wstring f_Wide(const std::string& l_strS) {
    if (l_strS.empty()) return std::wstring();
    const int l_iN = MultiByteToWideChar(CP_UTF8, 0, l_strS.c_str(), (int)l_strS.size(), nullptr, 0);
    std::wstring l_wstrOut((size_t)l_iN, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, l_strS.c_str(), (int)l_strS.size(), l_wstrOut.data(), l_iN);
    return l_wstrOut;
}
#endif
}  // namespace

cAutoLaunch::~cAutoLaunch() {
#ifdef _WIN32
    for (sAutoJob& l_oJ : m_vJobs) if (l_oJ.m_pProcess) CloseHandle((HANDLE)l_oJ.m_pProcess);   // (the runs go on by themselves)
#endif
}

std::string cAutoLaunch::f_FolderName(const std::string& l_strName, int l_iIndex) {
    const std::time_t l_tNow = std::time(nullptr);
    std::tm l_oTm{};
#ifdef _WIN32
    localtime_s(&l_oTm, &l_tNow);
#else
    localtime_r(&l_tNow, &l_oTm);
#endif
    char l_pszT[32];
    std::strftime(l_pszT, sizeof l_pszT, "%Y%m%d_%H%M%S", &l_oTm);
    std::string l_strSafe;
    for (char l_cC : l_strName) l_strSafe += (std::isalnum((unsigned char)l_cC) || l_cC == '_' || l_cC == '-') ? l_cC : '_';
    if (l_strSafe.empty()) l_strSafe = "run";   // name-ok
    return std::string(l_pszT) + "_" + std::to_string(l_iIndex) + "_" + l_strSafe;
}

namespace {
std::string g_strGameExe;   // cAutoLaunch::f_SetGameExe ("" this program)
#ifdef _WIN32
void f_GameExe(wchar_t* l_pszOut, DWORD l_uSize) {
    if (g_strGameExe.empty()) { GetModuleFileNameW(nullptr, l_pszOut, l_uSize); return; }
    const std::wstring l_wstrExe = std::filesystem::u8path(g_strGameExe).wstring();
    wcsncpy_s(l_pszOut, l_uSize, l_wstrExe.c_str(), _TRUNCATE);
}
#endif
}  // namespace

void cAutoLaunch::f_SetGameExe(const std::string& l_strExe) { g_strGameExe = l_strExe; }

bool cAutoLaunch::f_Launch(const nlohmann::json& l_jProfile, const std::string& l_strRoot, const std::string& l_strAssets, std::string& l_strErr,
                           bool l_bShow, bool l_bPerf) {
#ifdef _WIN32
    namespace fs = std::filesystem;
    std::error_code l_oEc;
    wchar_t l_pszExe[MAX_PATH * 2];
    f_GameExe(l_pszExe, (DWORD)(sizeof l_pszExe / sizeof l_pszExe[0]));
    if (!fs::is_regular_file(fs::path(l_pszExe), l_oEc)) {   // (an editor built alone, e.g. F5 on it in Visual Studio: build toms_game too)
        l_strErr = "the game program is not there: " + fs::path(l_pszExe).u8string() + " (build toms_game)";
        return false;
    }
    const std::string l_strName = l_jProfile.is_object() ? l_jProfile.value(field::g_pszName, std::string()) : std::string();
    const fs::path l_oDir = fs::absolute(fs::path(l_strRoot) / f_FolderName(l_strName, ++m_iCount), l_oEc);
    fs::create_directories(l_oDir / "save", l_oEc);   // name-ok (the run's own save folder)
    if (l_oEc) { l_strErr = "cannot make " + l_oDir.string() + ": " + l_oEc.message(); return false; }
    const fs::path l_oProfile = l_oDir / "profile.json";   // name-ok (the run's settings, in its folder)
    { std::ofstream l_oF(l_oProfile); l_oF << l_jProfile.dump(2); }
    std::wstring l_wstrCmd = L"\"" + std::wstring(l_pszExe) + (l_bShow || l_bPerf ? L"\" --autoplay-quit" : L"\" --sim") + L" --autoplay=\"" + l_oProfile.wstring() +
                             L"\" --autoplay-out=\"" + l_oDir.wstring() + L"\"";
    if (!l_strAssets.empty()) l_wstrCmd += L" --assets=\"" + fs::absolute(fs::path(l_strAssets), l_oEc).wstring() + L"\"";
    if (l_bPerf) l_wstrCmd += L" --perf-record=\"" + l_oDir.wstring() + L"\"";
    // its console into run.log
    SECURITY_ATTRIBUTES l_oSa{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE l_hLog = CreateFileW((l_oDir / "run.log").wstring().c_str(), GENERIC_WRITE, FILE_SHARE_READ, &l_oSa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);   // name-ok (the run's console)
    STARTUPINFOW l_oSi{};
    l_oSi.cb = sizeof l_oSi;
    if (l_hLog != INVALID_HANDLE_VALUE) { l_oSi.dwFlags = STARTF_USESTDHANDLES; l_oSi.hStdOutput = l_hLog; l_oSi.hStdError = l_hLog; l_oSi.hStdInput = nullptr; }
    // its own save folder (the player's saves untouched): set for the child, then put back
    const wchar_t* l_pszVar = L"TOMS_SAVE_DIR";   // name-ok (save_slots.cpp reads it)
    wchar_t l_pszOld[MAX_PATH * 2];
    const DWORD l_uOld = GetEnvironmentVariableW(l_pszVar, l_pszOld, (DWORD)(sizeof l_pszOld / sizeof l_pszOld[0]));
    SetEnvironmentVariableW(l_pszVar, (l_oDir / "save").wstring().c_str());   // name-ok
    PROCESS_INFORMATION l_oPi{};
    std::vector<wchar_t> l_vCmd(l_wstrCmd.begin(), l_wstrCmd.end());
    l_vCmd.push_back(L'\0');
    const BOOL l_bOk = CreateProcessW(nullptr, l_vCmd.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | (l_bPerf ? NORMAL_PRIORITY_CLASS : BELOW_NORMAL_PRIORITY_CLASS), nullptr, l_oDir.wstring().c_str(), &l_oSi, &l_oPi);   // its folder: its own log/ too
    SetEnvironmentVariableW(l_pszVar, l_uOld > 0 ? l_pszOld : nullptr);
    if (l_hLog != INVALID_HANDLE_VALUE) CloseHandle(l_hLog);
    if (!l_bOk) { l_strErr = "the game could not be started (error " + std::to_string(GetLastError()) + ")"; return false; }
    CloseHandle(l_oPi.hThread);
    sAutoJob l_oJ;
    l_oJ.m_strName = l_strName;
    l_oJ.m_strDir = l_oDir.string();
    l_oJ.m_pProcess = l_oPi.hProcess;
    m_vJobs.push_back(l_oJ);
    return true;
#else
    (void)l_jProfile; (void)l_strRoot; (void)l_strAssets; (void)l_bShow; (void)l_bPerf;
    l_strErr = "offscreen runs are made on Windows only";
    return false;
#endif
}

bool cAutoLaunch::f_LaunchReplay(const std::string& l_strRunDir, const std::string& l_strAssets, std::string& l_strErr) {
#ifdef _WIN32
    namespace fs = std::filesystem;
    std::error_code l_oEc;
    const fs::path l_oDir = fs::absolute(fs::path(l_strRunDir), l_oEc);
    // a run (its run.sqlite), or a folder of runs: the game opens its list (cReplayBrowser)
    if (!fs::is_regular_file(l_oDir / "run.sqlite", l_oEc) && !fs::is_directory(l_oDir, l_oEc)) { l_strErr = "no such run or folder"; return false; }   // name-ok (cRunRecord's file)
    const fs::path l_oSave = l_oDir / "replay_save";   // name-ok (the replay's own save folder)
    fs::create_directories(l_oSave, l_oEc);
    wchar_t l_pszExe[MAX_PATH * 2];
    f_GameExe(l_pszExe, (DWORD)(sizeof l_pszExe / sizeof l_pszExe[0]));
    std::wstring l_wstrCmd = L"\"" + std::wstring(l_pszExe) + L"\" --replay=\"" + l_oDir.wstring() + L"\"";
    if (!l_strAssets.empty()) l_wstrCmd += L" --assets=\"" + fs::absolute(fs::path(l_strAssets), l_oEc).wstring() + L"\"";
    const wchar_t* l_pszVar = L"TOMS_SAVE_DIR";   // name-ok (save_slots.cpp reads it)
    wchar_t l_pszOld[MAX_PATH * 2];
    const DWORD l_uOld = GetEnvironmentVariableW(l_pszVar, l_pszOld, (DWORD)(sizeof l_pszOld / sizeof l_pszOld[0]));
    SetEnvironmentVariableW(l_pszVar, l_oSave.wstring().c_str());
    STARTUPINFOW l_oSi{};
    l_oSi.cb = sizeof l_oSi;
    PROCESS_INFORMATION l_oPi{};
    std::vector<wchar_t> l_vCmd(l_wstrCmd.begin(), l_wstrCmd.end());
    l_vCmd.push_back(L'\0');
    const BOOL l_bOk = CreateProcessW(nullptr, l_vCmd.data(), nullptr, nullptr, FALSE, 0, nullptr, l_oDir.wstring().c_str(), &l_oSi, &l_oPi);
    SetEnvironmentVariableW(l_pszVar, l_uOld > 0 ? l_pszOld : nullptr);
    if (!l_bOk) { l_strErr = "the game could not be started (error " + std::to_string(GetLastError()) + ")"; return false; }
    CloseHandle(l_oPi.hThread);
    CloseHandle(l_oPi.hProcess);
    return true;
#else
    (void)l_strRunDir; (void)l_strAssets;
    l_strErr = "replays are started from here on Windows only";
    return false;
#endif
}

void cAutoLaunch::f_Poll() {
#ifdef _WIN32
    for (sAutoJob& l_oJ : m_vJobs) {
        if (l_oJ.m_bDone || !l_oJ.m_pProcess) continue;
        if (WaitForSingleObject((HANDLE)l_oJ.m_pProcess, 0) != WAIT_OBJECT_0) continue;
        DWORD l_uCode = 0;
        GetExitCodeProcess((HANDLE)l_oJ.m_pProcess, &l_uCode);
        l_oJ.m_iExit = (int)l_uCode;
        l_oJ.m_bDone = true;
        CloseHandle((HANDLE)l_oJ.m_pProcess);
        l_oJ.m_pProcess = nullptr;
    }
#endif
}

int cAutoLaunch::f_Running() const {
    int l_iN = 0;
    for (const sAutoJob& l_oJ : m_vJobs) l_iN += l_oJ.m_bDone ? 0 : 1;
    return l_iN;
}

void cAutoLaunch::f_StopAll() {
#ifdef _WIN32
    for (sAutoJob& l_oJ : m_vJobs)
        if (!l_oJ.m_bDone && l_oJ.m_pProcess) TerminateProcess((HANDLE)l_oJ.m_pProcess, 9);
#endif
}

}  // namespace toms
