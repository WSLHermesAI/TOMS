// memory_keeper.cpp -- see memory_keeper.h.
#include "memory_keeper.h"

#include <algorithm>

namespace toms {

sMemoryOrder cMemoryKeeper::f_Update(double l_dNowS, const sMemoryUse& l_oVideo, const sMemoryUse& l_oRam, const std::string& l_strScene, bool l_bSceneReady) {
    sMemoryOrder l_oO;
    if (l_dNowS < m_dNextS) return l_oO;
    m_dNextS = l_dNowS + m_dCheckS;
    l_oO.m_bCheck = true;
    l_oO.m_dIdleS = m_oRules.m_dKeepS;
    // another scene: the timer no longer counts, only what the new one uses
    if (l_strScene != m_strScene) {
        m_bChanging = !m_strScene.empty();   // (the first one: nothing before it)
        m_dChangedS = l_dNowS;
        m_strScene = l_strScene;
    }
    if (m_bChanging && l_bSceneReady && l_dNowS - m_dChangedS >= m_oRules.m_dSettleS) {
        m_bChanging = false;
        l_oO.m_bSceneChanged = true;
        l_oO.m_dIdleS = std::min(l_oO.m_dIdleS, l_dNowS - m_dChangedS);
    }
    const double l_dShare = std::max(l_oVideo.f_Share(), l_oRam.f_Share());
    m_iFull = l_dShare >= m_oRules.m_dFullShare ? m_iFull + 1 : 0;
    m_iOver = l_dShare >= m_oRules.m_dAskShare ? m_iOver + 1 : 0;
    if (l_dShare >= m_oRules.m_dCalmShare) m_dNotCalmS = l_dNowS;
    else m_bMayAsk = true;
    if (l_dNowS - m_dNotCalmS >= m_oRules.m_dKeepS) { m_dWaitS = 0.0; m_bUrgentDone = false; }   // calm for long: as new
    if (l_oO.m_bSceneChanged) { m_dSweptS = l_dNowS; return l_oO; }   // (a release too: see first what it gave)

    // nearly full: everything unused, but each time after a longer wait. A scene on its way brings its own release.
    const bool l_bUrgent = m_iOver > 0 && !m_bUrgentDone && l_dNowS - m_dSweptS >= m_oRules.m_dAgainS;
    if (l_bUrgent || (m_iFull >= m_iFullChecks && !m_bChanging && l_dNowS - m_dSweptS >= m_dWaitS)) {
        if (l_bUrgent) m_bUrgentDone = true;
        m_dWaitS = std::min(std::max(m_dWaitS * 2.0, m_oRules.m_dAgainS), std::max(m_oRules.m_dKeepS, m_oRules.m_dAgainS));
        m_dSweptS = l_dNowS;
        m_iOver = 0;   // counted again from here: did it help?
        l_oO.m_bFull = true;
        l_oO.m_dIdleS = std::min(l_oO.m_dIdleS, m_dGraceS);
        return l_oO;
    }
    // ... and it did not help
    if (m_iOver >= m_iOverChecks && m_bMayAsk && !m_bChanging && l_dNowS - m_dAskedS >= m_oRules.m_dAskAgainS) {
        m_bMayAsk = false;
        m_dAskedS = l_dNowS;
        l_oO.m_eAsk = l_oVideo.f_Share() >= l_oRam.f_Share() ? eMemoryKind::Video : eMemoryKind::Ram;
    }
    return l_oO;
}

}  // namespace toms
