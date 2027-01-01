// session_frame.cpp -- see game_session.h: one frame, its game updates, and its numbers (F3, F4).
#include "game_session.h"

#include "bgfx_host.h"
#include "bgfx_renderer.h"
#include "game.h"
#include "game_ui.h"
#include "log.h"
#include "perf.h"
#include "rml_ui.h"
#include "title_scene.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>

namespace toms::next {

// ---- one frame: update, then render -------------------------------------------------------------------------------
// Update: the game's clocks, then what the player did (keys, the pointer). Render: the frame's draw calls, in bgfx's
// views: they are only recorded here (bgfx's command buffer); the host's bgfx::frame() hands them to the GPU.
bool cGameSession::f_Frame(int l_iDtMs, const sInputState& l_oHostIn, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    if (!m_upGame) return true;
    sInputState l_oIn = l_oHostIn;
    f_PadPointer(l_oIn, l_iDtMs, l_uDeviceW, l_uDeviceH);   // a gamepad's pointer, when it is out (docs/gameplay/46)
    m_pRenderer->f_SetDeviceSize(l_uDeviceW, l_uDeviceH);
    f_FitCanvas(l_uDeviceW, l_uDeviceH);
    m_upGame->f_SetScreenShort((int)std::min(l_uDeviceW, l_uDeviceH));
    if (m_upRml) m_upRml->f_SetTextScale(m_upGame->f_TextScale());   // Settings > Graphics > Text size
    if (m_iStreamLate > 0 && --m_iStreamLate == 0) f_DownloadsCacheReady();
    // ---- update
    const auto l_oT0 = std::chrono::steady_clock::now();
    sAudio::f_SetSkipSounds(m_bNoDraw || m_upGame->f_ReplayJumping());   // no sound started where none is heard (Audio.h)
    m_upGame->f_SetNoVisuals(m_bNoDraw || m_upGame->f_ReplayJumping());  // nor what only draws (cBattleSystem::f_SetNoVisuals)
    if (m_upGame->f_Replaying()) {   // a run played back (docs/gameplay/34 §6.2): its own step, as many as its speed asks
        // A jump runs off screen: nothing drawn, no sound started (above), as many updates as fit in about 100 ms a frame,
        // with a waiting circle (f_RenderJumping). Playing: what fits in 30 ms.
        const bool l_bJump = m_upGame->f_ReplayJumping();
        const auto l_oBudget = std::chrono::milliseconds(l_bJump ? 100 : 30);
        if (l_bJump && !m_bJumpTimed) { m_bJumpTimed = true; m_oJumpT0 = l_oT0; m_iJumpUpdates = 0; }
        const int l_iWant = m_upGame->f_ReplayUpdatesWanted(l_iDtMs);
        for (int l_iK = 0; l_iK < l_iWant && m_upGame->f_Replaying() && (l_iK == 0 || std::chrono::steady_clock::now() - l_oT0 < l_oBudget); l_iK++) {
            f_UpdateGame(m_upGame->f_ReplayDtMs(), l_uDeviceW, l_uDeviceH);
            if (l_bJump) m_iJumpUpdates++;
        }
        if (m_bJumpTimed && !m_upGame->f_ReplayJumping()) {
            m_bJumpTimed = false;
            const long long l_llMs = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - m_oJumpT0).count();
            std::fprintf(stderr, "[replay] jumped %d updates in %lld ms\n", m_iJumpUpdates, l_llMs);
        }
    } else if (l_iDtMs > 0) {   // auto-play slower than real time (x0.25, x0.5): a shorter update each frame
        const float l_fSlow = m_upGame->f_AutoRunning() ? std::min(1.0f, m_upGame->f_AutoSpeed()) : 1.0f;
        f_UpdateGame(l_fSlow < 1.0f ? std::max(1, (int)std::lround((float)l_iDtMs * l_fSlow)) : l_iDtMs, l_uDeviceW, l_uDeviceH);
    }
    // auto-play's speed (docs/gameplay/34 §3): more game updates a frame, drawn once; an offscreen run (--sim, nothing
    // drawn) as many as fit in about 30 ms, so the window still answers
    for (int l_iK = 1; l_iDtMs > 0 && m_upGame->f_AutoRunning() &&
                       (m_bNoDraw ? std::chrono::steady_clock::now() - l_oT0 < std::chrono::milliseconds(30) : l_iK < (int)std::lround(m_upGame->f_AutoSpeed()));
         l_iK++)
        f_UpdateGame(l_iDtMs, l_uDeviceW, l_uDeviceH);
    const bool l_bKeepRunning = f_ReadKeys(l_oIn, l_iDtMs);
    if (!m_upGame->f_Replaying()) f_ReadPointer(l_oIn);   // (a replay's game is not the player's)
    if (m_bNoDraw) {   // an offscreen run: the UI laid out, nothing drawn
        f_LayoutUi(l_iDtMs, l_uDeviceW, l_uDeviceH);
        return l_bKeepRunning;
    }
    if (m_upGame->f_ReplayJumping()) {   // a replay's jump, off screen: the waiting circle only
        f_LayoutUi(l_iDtMs, l_uDeviceW, l_uDeviceH);
        f_RenderJumping(l_iDtMs, l_oIn, l_uDeviceW, l_uDeviceH);
        return l_bKeepRunning;
    }
    // ---- render
    f_Render(l_iDtMs, l_oIn, l_uDeviceW, l_uDeviceH);
    return l_bKeepRunning;
}

// The UI (RmlUi): its data from the game, its animations, then its draw calls in the UI's view
void cGameSession::f_UpdateGame(int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    m_upGame->f_Update(l_iDtMs);
    for (int l_iPass = 0; l_iPass < 3 && m_upGame->f_AutoDriving() && m_upGame->f_WantsUiLayout(); l_iPass++) f_LayoutUi(0, l_uDeviceW, l_uDeviceH);
}

// ---- the performance checker (docs/engine/25_PERFORMANCE.md) ----

void cGameSession::f_NameViews() {
    using namespace toms::perf::view;
    f_BgfxHostSetViewName(cBgfxRenderer::m_u16ViewClear, g_pszClear);
    f_BgfxHostSetViewName(cBgfxRenderer::m_u16ViewGame, g_pszGame);
    f_BgfxHostSetViewName(cBgfxRenderer::m_u16ViewUi, g_pszUi);
    f_BgfxHostSetViewName(cBgfxRenderer::m_u16ViewTop, g_pszTop);
    f_BgfxHostSetViewName(cBgfxRenderer::m_u16ViewOverlay, g_pszImgui);
    f_BgfxHostSetViewName(cBgfxRenderer::m_u16ViewCapture, g_pszCapture);
    for (int l_iI = 0; l_iI < cGltfRenderer::m_iMaxShadowTiles; l_iI++)   // the 3D scene's views (title, battle, floor)
        f_BgfxHostSetViewName((uint16_t)(cTitleScene::m_u16FirstView + l_iI), g_pszShadow);
    f_BgfxHostSetViewName((uint16_t)(cTitleScene::m_u16FirstView + cGltfRenderer::m_iMaxShadowTiles), g_pszOpaque);
    f_BgfxHostSetViewName((uint16_t)(cTitleScene::m_u16FirstView + cGltfRenderer::m_iMaxShadowTiles + 1), g_pszBlended);
    for (uint16_t l_u16I = cBgfxRenderer::m_u16ViewLayerFirst; l_u16I < cBgfxRenderer::m_u16ViewLayerFirst + 16; l_u16I++)
        f_BgfxHostSetViewName(l_u16I, g_pszLayer);
}

void cGameSession::f_EndPerfFrame() {
    toms::perf::cProfiler& l_oP = toms::perf::cProfiler::f_Get();
    if (m_pRenderer) toms::perf::f_Count(toms::perf::counter::g_pszSpriteQuads, (int64_t)m_pRenderer->f_LastDrawnQuads());
    if (m_upGame) l_oP.f_SetContext(f_BgfxHostRendererName() + ", " + toms::f_ToString(m_upGame->f_CurrentState()) + ", stage " + m_upGame->f_CurrentStageId());
    sBgfxFrameStats l_oS;
    f_BgfxHostFrameStats(l_oS);
    toms::perf::sGpuFrame l_oGpu;
    l_oGpu.m_dGpuMs = l_oS.m_dGpuMs;
    l_oGpu.m_uDrawCalls = l_oS.m_uDrawCalls;
    l_oGpu.m_uComputeCalls = l_oS.m_uComputeCalls;
    l_oGpu.m_u64Triangles = l_oS.m_u64Triangles;
    f_StepMemory(l_oGpu);   // how much is used; what is no longer used let go (session_memory.cpp)
    for (const sBgfxViewStats& l_oV : l_oS.m_vViews) l_oGpu.m_vViews.push_back({l_oV.m_pszName ? l_oV.m_pszName : "", l_oV.m_u16Id, l_oV.m_dGpuMs, l_oV.m_dCpuMs});
    l_oP.f_EndFrame(l_oGpu);
    if (const std::string l_strFreeze = l_oP.f_FreezeText(); !l_strFreeze.empty()) TOMS_LOG_WARN("freeze: {}", l_strFreeze);
    f_BgfxHostSetProfiler(l_oP.f_WantGpuViews());
}

// FPS 60.0 (16.7 ms) | Direct3D 11 | sprites: GPU instancing | compute: yes | 1234 quads, 3 draws
void cGameSession::f_DrawHud() {
    const double l_dNow = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    if (m_dHudClock < 0) m_dHudClock = l_dNow;
    m_iHudFrames++;
    if (l_dNow - m_dHudClock >= 0.5 || (m_dHudFps == 0 && m_iHudFrames >= 10 && l_dNow > m_dHudClock)) {   // a first value soon
        m_dHudFps = m_iHudFrames / (l_dNow - m_dHudClock);
        m_dHudMs = (l_dNow - m_dHudClock) * 1000.0 / m_iHudFrames;
        m_dHudClock = l_dNow;
        m_iHudFrames = 0;
    }
    if (!m_bShowHud || !m_pRenderer) return;
    char l_pszLine[256];
    // "quads drawn/asked": a frame that could not draw everything shows it.
    std::snprintf(l_pszLine, sizeof l_pszLine,
                  "FPS %5.1f (%5.2f ms) | %s | sprites: %s | compute: %s | %zu/%zu quads, %u draws | fx %d alive, GPU %d/%d emitters (>%d)",
                  m_dHudFps, m_dHudMs, f_BgfxHostRendererName().c_str(),
                  cBgfxRenderer::f_SpritePathName(m_pRenderer->f_SpritePath()),
                  f_BgfxHostSupportsCompute() ? "yes" : "no", m_pRenderer->f_LastDrawnQuads(), m_pRenderer->f_LastQuadCount(),
                  m_pRenderer->f_LastDrawCalls(), m_upGame ? m_upGame->f_PreviewFxLive() : 0, m_upGame ? m_upGame->f_PreviewFxGpuEmitters() : 0,
                  m_upGame ? m_upGame->f_PreviewFxEmitters() : 0, m_upGame ? m_upGame->f_ParticleGpuThreshold() : 0);
    f_BgfxHostHudText(l_pszLine);
}

}  // namespace toms::next
