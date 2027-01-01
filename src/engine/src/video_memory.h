// video_memory.h -- how much of the graphics card's memory the game uses (docs/engine/25_PERFORMANCE.md §2).
//
// Windows: DXGI's own numbers for the card bgfx draws with, whatever its maker and the renderer. Elsewhere: what bgfx
// reports (Vulkan), else only bgfx's own count of its textures. Made once by the host and read each frame; it asks the
// system at most twice a second.
#pragma once

#include <chrono>
#include <cstdint>
#include <memory>

namespace toms::next {

struct sVideoMemory {
    uint64_t m_u64Used = 0;        // bytes this game has on the card (0: not known)
    uint64_t m_u64Budget = 0;      // what the system lets this game use now (0: not known); above it, it moves memory out
    uint64_t m_u64Total = 0;       // the card's memory (a card without its own: the share of the RAM it may use)
    uint64_t m_u64Own = 0;         // the card's own memory alone (0: not known)
    bool m_bShared = false;        // it is known to work in the RAM (built into the processor)
    uint64_t m_u64Textures = 0;    // bgfx's count: textures and the pictures drawn into
};

// A card strong enough for the heaviest pictures (docs/engine/34 §8): a graphics card with memory of its own. One built into
// the processor draws them about six times slower than today's. What is not known counts as weak.
inline bool f_StrongCard(const sVideoMemory& l_oVm) { return !l_oVm.m_bShared && l_oVm.m_u64Own >= (3500ull << 20); }

class cVideoMemory {
public:
    cVideoMemory();
    ~cVideoMemory();
    cVideoMemory(const cVideoMemory&) = delete;
    cVideoMemory& operator=(const cVideoMemory&) = delete;

    const sVideoMemory& f_Read();   // while bgfx is up

private:
    struct sAdapter;                // the card (Windows)
    std::unique_ptr<sAdapter> m_upAdapter;
    std::chrono::steady_clock::time_point m_oNext{};
    sVideoMemory m_oLast;
};

}  // namespace toms::next
