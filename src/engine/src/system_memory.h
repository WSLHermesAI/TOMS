// system_memory.h -- the RAM: this game's, what is free, all of it (docs/engine/33_MEMORY.md). Windows; elsewhere zeros (not known).
#pragma once

#include <cstdint>

namespace toms::next {

struct sSystemMemory { uint64_t m_u64Used = 0, m_u64Free = 0, m_u64Total = 0; };   // bytes
sSystemMemory f_ReadSystemMemory();

}  // namespace toms::next
