// run_video.h -- a run's pictures into a small video while it plays (--perf-record; docs/engine/35_PERF_RECORDING.md).
//
// The frame only copies its picture; a thread makes it smaller and hands it to ffmpeg (tools/ffmpeg, a program of its own at a
// low priority). The video's clock is the run's: one picture each 1 / m_iFps s, the last one again while the game stood still,
// so a stop of 2 s is 2 s in the video. When the game ends in any way, ffmpeg finishes the file.
#pragma once

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace toms::next {

struct sHostPicture;   // bgfx_host.h

class cRunVideo {
public:
    static constexpr int m_iFps = 10, m_iWidth = 640;

    ~cRunVideo() { f_Stop(); }
    // l_iW, l_iH: the window; the video keeps its shape. False: l_strErr says why (no ffmpeg, not Windows)
    bool f_Start(const std::string& l_strFfmpeg, const std::string& l_strFile, int l_iW, int l_iH, std::string& l_strErr);
    bool f_On() const { return m_oThread.joinable(); }
    void f_Add(const sHostPicture& l_oP, double l_dAtS);   // l_dAtS: since the video's start
    void f_Stop();

private:
    struct sPicture { std::vector<uint8_t> m_vPx; uint32_t m_uW = 0, m_uH = 0, m_uPitch = 0; bool m_bBgra = true, m_bFlipped = false; double m_dAtS = 0.0; };
    void f_Run();
    void f_Shrink(const sPicture& l_oP, std::vector<uint8_t>& l_vOut) const;
    bool f_Write(const std::vector<uint8_t>& l_vPx);

    int m_iW = 0, m_iH = 0;
    void* m_pPipe = nullptr;      // ffmpeg's input
    void* m_pProcess = nullptr;
    std::thread m_oThread;
    std::mutex m_oLock;
    std::condition_variable m_oCome;
    std::vector<sPicture> m_vWaiting, m_vFree;   // (the copies' memory is used again)
    bool m_bEnd = false;
};

}  // namespace toms::next
