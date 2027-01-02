// run_video.cpp -- see run_video.h.
#include "run_video.h"

#include "bgfx_host.h"   // sHostPicture

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace toms::next {

bool cRunVideo::f_Start(const std::string& l_strFfmpeg, const std::string& l_strFile, int l_iW, int l_iH, std::string& l_strErr) {
#ifdef _WIN32
    f_Stop();
    std::error_code l_oEc;
    const std::filesystem::path l_oExe = std::filesystem::absolute(std::filesystem::u8path(l_strFfmpeg), l_oEc).lexically_normal();
    if (!std::filesystem::is_regular_file(l_oExe, l_oEc)) { l_strErr = "ffmpeg is not there (tools/get_ffmpeg.cmd fetches it)"; return false; }
    if (l_iW < 16 || l_iH < 16) { l_strErr = "no window"; return false; }
    m_iW = m_iWidth;
    m_iH = std::max(2, (int)std::lround((double)m_iWidth * l_iH / l_iW / 2.0) * 2);
    SECURITY_ATTRIBUTES l_oSa{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE l_hRead = nullptr, l_hWrite = nullptr;
    if (!CreatePipe(&l_hRead, &l_hWrite, &l_oSa, 4u << 20)) { l_strErr = "no pipe"; return false; }
    SetHandleInformation(l_hWrite, HANDLE_FLAG_INHERIT, 0);   // (only ours: it ends when this program does, and ffmpeg with it)
    const std::filesystem::path l_oFile = std::filesystem::u8path(l_strFile);
    HANDLE l_hLog = CreateFileW((l_oFile.wstring() + L".log").c_str(), GENERIC_WRITE, FILE_SHARE_READ, &l_oSa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    // H.264: every browser plays it; a whole picture each second, so the page can jump anywhere. By the processor, two threads
    // at a low priority: the card is what is being measured.
    std::wstring l_wstrCmd = L"\"" + l_oExe.wstring() + L"\" -hide_banner -loglevel warning -y -f rawvideo -pixel_format bgra -video_size " + std::to_wstring(m_iW) + L"x" +
                             std::to_wstring(m_iH) + L" -framerate " + std::to_wstring(m_iFps) + L" -i - -an -c:v libopenh264 -b:v 900k -g " + std::to_wstring(m_iFps) +
                             L" -threads 2 -pix_fmt yuv420p -movflags +faststart \"" + l_oFile.wstring() + L"\"";
    STARTUPINFOW l_oSi{};
    l_oSi.cb = sizeof l_oSi;
    l_oSi.dwFlags = STARTF_USESTDHANDLES;
    l_oSi.hStdInput = l_hRead;
    l_oSi.hStdOutput = l_oSi.hStdError = l_hLog != INVALID_HANDLE_VALUE ? l_hLog : nullptr;
    PROCESS_INFORMATION l_oPi{};
    std::vector<wchar_t> l_vCmd(l_wstrCmd.begin(), l_wstrCmd.end());
    l_vCmd.push_back(L'\0');
    const BOOL l_bOk = CreateProcessW(nullptr, l_vCmd.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, nullptr, nullptr, &l_oSi, &l_oPi);
    CloseHandle(l_hRead);
    if (l_hLog != INVALID_HANDLE_VALUE) CloseHandle(l_hLog);
    if (!l_bOk) { CloseHandle(l_hWrite); l_strErr = "ffmpeg could not be started (error " + std::to_string(GetLastError()) + ")"; return false; }
    CloseHandle(l_oPi.hThread);
    m_pProcess = l_oPi.hProcess;
    m_pPipe = l_hWrite;
    m_bEnd = false;
    m_oThread = std::thread([this] { f_Run(); });
    return true;
#else
    (void)l_strFfmpeg; (void)l_strFile; (void)l_iW; (void)l_iH;
    l_strErr = "a run's video is made on Windows only";
    return false;
#endif
}

void cRunVideo::f_Add(const sHostPicture& l_oP, double l_dAtS) {
    if (!f_On() || !l_oP.m_pPixels) return;
    sPicture l_oC;
    {
        std::lock_guard<std::mutex> l_oL(m_oLock);
        if (m_vWaiting.size() >= 4) return;   // the thread is behind: this one is left out (the last stays on, its time kept)
        if (!m_vFree.empty()) { l_oC = std::move(m_vFree.back()); m_vFree.pop_back(); }
    }
    l_oC.m_uW = l_oP.m_uW; l_oC.m_uH = l_oP.m_uH; l_oC.m_uPitch = l_oP.m_uPitch;
    l_oC.m_bBgra = l_oP.m_bBgra; l_oC.m_bFlipped = l_oP.m_bFlipped;
    l_oC.m_dAtS = l_dAtS;
    l_oC.m_vPx.assign(l_oP.m_pPixels, l_oP.m_pPixels + (size_t)l_oP.m_uPitch * (l_oP.m_uH - 1) + (size_t)l_oP.m_uW * 4);
    {
        std::lock_guard<std::mutex> l_oL(m_oLock);
        m_vWaiting.push_back(std::move(l_oC));
    }
    m_oCome.notify_one();
}

// To the video's size: each pixel the middle of four of the picture's
void cRunVideo::f_Shrink(const sPicture& l_oP, std::vector<uint8_t>& l_vOut) const {
    l_vOut.resize((size_t)m_iW * (size_t)m_iH * 4);
    const int l_iR = l_oP.m_bBgra ? 2 : 0, l_iB = l_oP.m_bBgra ? 0 : 2;
    for (int l_iY = 0; l_iY < m_iH; l_iY++) {
        const auto l_fnRow = [&](int l_iHalf) {   // the two rows a quarter in from its edges
            uint32_t l_uY = std::min(l_oP.m_uH - 1, (uint32_t)(((uint64_t)l_iY * 4 + 1 + (uint64_t)l_iHalf * 2) * l_oP.m_uH / ((uint64_t)m_iH * 4)));
            if (l_oP.m_bFlipped) l_uY = l_oP.m_uH - 1 - l_uY;
            return l_oP.m_vPx.data() + (size_t)l_uY * l_oP.m_uPitch;
        };
        const uint8_t* l_pA = l_fnRow(0);
        const uint8_t* l_pB = l_fnRow(1);
        uint8_t* l_pD = l_vOut.data() + (size_t)l_iY * (size_t)m_iW * 4;
        for (int l_iX = 0; l_iX < m_iW; l_iX++, l_pD += 4) {
            const size_t l_nL = (size_t)(((uint64_t)l_iX * 4 + 1) * l_oP.m_uW / ((uint64_t)m_iW * 4)) * 4, l_nR = (size_t)(((uint64_t)l_iX * 4 + 3) * l_oP.m_uW / ((uint64_t)m_iW * 4)) * 4;
            const auto l_fnMix = [&](int l_iC) { return (uint8_t)((l_pA[l_nL + (size_t)l_iC] + l_pA[l_nR + (size_t)l_iC] + l_pB[l_nL + (size_t)l_iC] + l_pB[l_nR + (size_t)l_iC] + 2) / 4); };
            l_pD[0] = l_fnMix(l_iB);
            l_pD[1] = l_fnMix(1);
            l_pD[2] = l_fnMix(l_iR);
            l_pD[3] = 255;
        }
    }
}

bool cRunVideo::f_Write(const std::vector<uint8_t>& l_vPx) {
#ifdef _WIN32
    for (size_t l_nAt = 0; l_nAt < l_vPx.size();) {
        DWORD l_uDone = 0;
        if (!WriteFile((HANDLE)m_pPipe, l_vPx.data() + l_nAt, (DWORD)(l_vPx.size() - l_nAt), &l_uDone, nullptr) || l_uDone == 0) return false;
        l_nAt += l_uDone;
    }
    return true;
#else
    (void)l_vPx;
    return false;
#endif
}

void cRunVideo::f_Run() {
    std::vector<uint8_t> l_vNow, l_vNext;
    long long l_llWritten = 0;
    bool l_bBroken = false;
    for (;;) {
        sPicture l_oP;
        {
            std::unique_lock<std::mutex> l_oL(m_oLock);
            m_oCome.wait(l_oL, [this] { return m_bEnd || !m_vWaiting.empty(); });
            if (m_vWaiting.empty()) break;
            l_oP = std::move(m_vWaiting.front());
            m_vWaiting.erase(m_vWaiting.begin());
        }
        f_Shrink(l_oP, l_vNext);
        const long long l_llAt = std::llround(l_oP.m_dAtS * m_iFps);   // its place in the video
        if (l_vNow.empty()) l_vNow = l_vNext;
        for (; l_llWritten < l_llAt && !l_bBroken; l_llWritten++) l_bBroken = !f_Write(l_vNow);   // the game stood still: the last one again
        if (l_llWritten <= l_llAt && !l_bBroken) { l_bBroken = !f_Write(l_vNext); l_llWritten++; }
        l_vNow.swap(l_vNext);
        std::lock_guard<std::mutex> l_oL(m_oLock);
        m_vFree.push_back(std::move(l_oP));
    }
}

void cRunVideo::f_Stop() {
    if (!f_On()) return;
    { std::lock_guard<std::mutex> l_oL(m_oLock); m_bEnd = true; }
    m_oCome.notify_one();
    m_oThread.join();
#ifdef _WIN32
    CloseHandle((HANDLE)m_pPipe);   // the end: ffmpeg writes the file's index
    WaitForSingleObject((HANDLE)m_pProcess, 60000);
    CloseHandle((HANDLE)m_pProcess);
#endif
    m_pPipe = m_pProcess = nullptr;
}

}  // namespace toms::next
