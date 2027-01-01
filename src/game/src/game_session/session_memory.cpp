// session_memory.cpp -- see game_session.h: how much memory is used, and letting go of what is not (docs/engine/33_MEMORY.md).
#include "game_session.h"

#include "battle_stage.h"
#include "battle_stage/stage_models.h"
#include "bgfx_renderer.h"
#include "game.h"
#include "perf.h"
#include "resource.h"
#include "system_memory.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <limits>

namespace toms::next {

std::unique_ptr<cBattleStage> cGameSession::f_MakeStage() const {
    auto l_upS = std::make_unique<cBattleStage>();
    l_upS->f_SetModels(m_spStageModels);
    return l_upS;
}

// Which scene is on. A fight is part of its floor: the floor stays loaded under it
std::string cGameSession::f_MemoryScene() const {
    if (m_upGame->f_TitleOpen()) return "title";   // name-ok (compared with itself only)
    if (!m_upGame->f_TownStageAhead().is_null()) return "main";   // name-ok
    return "floor " + m_upGame->f_CurrentStageId();   // name-ok
}

void cGameSession::f_StepMemory(toms::perf::sGpuFrame& l_oGpu) {
    const double l_dNow = toms::perf::cProfiler::f_NowS();
    const sVideoMemory& l_oVm = m_oVideoMemory.f_Read();
    if (l_dNow >= m_dRamNextS) { m_oRam = f_ReadSystemMemory(); m_dRamNextS = l_dNow + 0.5; }
    uint64_t l_u64Allowed = l_oVm.m_u64Budget;
    if (m_iMemoryLimitMb > 0) l_u64Allowed = std::min(l_u64Allowed, (uint64_t)m_iMemoryLimitMb << 20);   // --vram-limit: as on a smaller card
    l_oGpu.m_oMemory = {l_oVm.m_u64Used, l_u64Allowed, l_oVm.m_u64Total, l_oVm.m_u64Textures};
    const uint64_t l_u64RamMay = m_oRam.m_u64Used + m_oRam.m_u64Free;   // (all it could have: its own and what is free)
    l_oGpu.m_oRam = {m_oRam.m_u64Used, l_u64RamMay, m_oRam.m_u64Total, 0};
    if (!m_upGame) return;

    const std::string l_strScene = f_MemoryScene();
    const toms::sMemoryOrder l_oO = m_oMemoryKeeper.f_Update(l_dNow, {l_oVm.m_u64Used, l_u64Allowed}, {m_oRam.m_u64Used, l_u64RamMay}, l_strScene, !m_bSceneComing);
    if (!l_oO.m_bCheck) return;
    // the card's numbers known: these rules, not the cache's own limit for what is unused
    if (toms::res::cResourceManager* l_pRes = m_upGame->f_Resources(); l_pRes && l_u64Allowed > 0) l_pRes->f_SetBudget(std::numeric_limits<size_t>::max());
    const bool l_bFloorLeft = l_oO.m_bSceneChanged && (m_upGame->f_TitleOpen() || !m_upGame->f_TownStageAhead().is_null());
    if (l_bFloorLeft) {   // the floor's and its fight's places are not in this scene
        if (m_upWalkStage && (m_upGame->f_TitleOpen() || m_upGame->f_TownShown())) m_upWalkStage->f_Drop();
        if (m_upBattleStage && !m_upGame->f_Battle3DStage() && m_upGame->f_Battle3DStageForFloor().is_null()) m_upBattleStage->f_Drop();
    }
    const int l_iThings = m_upGame->f_ReleaseIdle(l_dNow, l_oO.m_dIdleS, l_bFloorLeft);
    const int l_iFigures = m_spStageModels->f_ReleaseIdle(l_dNow, l_oO.m_dIdleS);
    if (l_iThings + l_iFigures > 0 || l_oO.m_bSceneChanged || l_oO.m_bFull)
        std::fprintf(stderr, "[memory] %s (%s): %d files and %d figures let go, %d figures stay; VRAM %llu MB, RAM %llu MB before\n",
                     l_oO.m_bFull ? "nearly full" : l_oO.m_bSceneChanged ? "another scene" : "unused", l_strScene.c_str(), l_iThings, l_iFigures, m_spStageModels->f_Figures(),
                     (unsigned long long)(l_oVm.m_u64Used >> 20), (unsigned long long)(m_oRam.m_u64Used >> 20));
    if (l_oO.m_eAsk != toms::eMemoryKind::None) {
        std::fprintf(stderr, "[memory] still too full: the run is saved and the player asked\n");
        m_upGame->f_MemoryFull(l_oO.m_eAsk == toms::eMemoryKind::Video);
    }
}

}  // namespace toms::next
