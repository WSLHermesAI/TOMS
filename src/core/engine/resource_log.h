// resource_log.h -- what was loaded and let go, by file, while a performance recording runs (docs/engine/35_PERF_RECORDING.md).
//
// Whoever holds something big (the resource cache, a model or a picture on the card, an actor's file, a music track) keeps a
// cResourceMark beside it. Set: "it is here, so many bytes, in the RAM or on the card"; gone with its owner: "it was let go".
// Nobody has to remember to report a release. With no recording on, a mark does nothing. Any thread may use one.
#pragma once

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace toms::res {

enum class eMemoryPlace { Ram, Video };

struct sResourceEvent {
    double m_dAtS = 0.0;            // perf::cProfiler::f_NowS()
    bool m_bAdded = false;          // false: let go
    eMemoryPlace m_ePlace = eMemoryPlace::Ram;
    size_t m_nBytes = 0;
    std::string m_strFile;          // the file, or "(...)" for what the game makes itself
};

class cResourceLog {
public:
    static constexpr size_t m_nLeast = 100 * 1024;   // smaller ones are not noted (the owner, 2027-01-02: "only over 100k")
    static void f_Record(bool l_bOn);                // before the first load, so what is there from the start is known too
    static bool f_Recording();
    static void f_Note(bool l_bAdded, const std::string& l_strFile, eMemoryPlace l_ePlace, size_t l_nBytes);
    static std::vector<sResourceEvent> f_Take();     // those since the last call, in order
};

class cResourceMark {
public:
    cResourceMark() = default;
    ~cResourceMark() { f_Clear(); }
    cResourceMark(const cResourceMark&) = delete;
    cResourceMark& operator=(const cResourceMark&) = delete;
    cResourceMark(cResourceMark&& l_oO) noexcept { f_Swap(l_oO); }
    cResourceMark& operator=(cResourceMark&& l_oO) noexcept {
        if (this != &l_oO) { f_Clear(); f_Swap(l_oO); }
        return *this;
    }
    void f_Set(const std::string& l_strFile, eMemoryPlace l_ePlace, size_t l_nBytes);   // here (what it marked before: gone)
    void f_Resize(size_t l_nBytes);                                                     // a part of it went, or came
    void f_Clear();                                                                     // gone

private:
    void f_Swap(cResourceMark& l_oO) noexcept {
        std::swap(m_strFile, l_oO.m_strFile);
        std::swap(m_ePlace, l_oO.m_ePlace);
        std::swap(m_nBytes, l_oO.m_nBytes);
    }
    std::string m_strFile;
    eMemoryPlace m_ePlace = eMemoryPlace::Ram;
    size_t m_nBytes = 0;   // 0: marks nothing
};

}  // namespace toms::res
