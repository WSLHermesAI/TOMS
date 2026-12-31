// hint_bar.cpp -- see hint_bar.h.
#include "hint_bar.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace toms {

namespace {
constexpr float g_fDeg = 57.29578f;
constexpr int g_iFinishMs = 140;   // a finger put down in time may finish its swipe this long after the window
}

void cHintBar::f_Start(int l_iCount, const sHintBarSettings& l_oS, std::mt19937& l_oRng) {
    *this = cHintBar{};
    m_oS = l_oS;
    m_oS.m_iStepMs = std::max(100, m_oS.m_iStepMs);
    m_oS.m_iWindowMs = std::clamp(m_oS.m_iWindowMs, 20, m_oS.m_iStepMs / 2);   // two hints never take the same answer
    std::uniform_real_distribution<float> l_oU(0.0f, 1.0f);
    std::uniform_int_distribution<int> l_oDir(0, 7);
    for (int l_iK = 0; l_iK < std::max(1, l_iCount); l_iK++) {
        sHint l_oH;
        l_oH.m_iAtMs = m_oS.m_iLeadMs + l_iK * m_oS.m_iStepMs;
        l_oH.m_bTap = l_oU(l_oRng) < m_oS.m_fTapShare;
        l_oH.m_iDir = l_oDir(l_oRng);
        m_vHints.push_back(l_oH);
    }
}

bool cHintBar::f_Open() const { return !f_Done() && std::abs(m_iMs - m_vHints[(size_t)m_iNext].m_iAtMs) <= m_oS.m_iWindowMs; }

bool cHintBar::f_Update(int l_iDtMs) {
    m_iMs += std::max(0, l_iDtMs);
    if (f_Done()) return false;
    const int l_iAt = m_vHints[(size_t)m_iNext].m_iAtMs;
    const bool l_bInTime = m_bHeld && std::abs(m_iDownMs - l_iAt) <= m_oS.m_iWindowMs;
    if (m_iMs <= l_iAt + m_oS.m_iWindowMs + (l_bInTime ? g_iFinishMs : 0)) return false;
    m_bHeld = false;
    m_iNext++;
    return true;
}

cHintBar::eAnswer cHintBar::f_Pointer(int l_iPhase, glm::vec2 l_v2At) {
    if (l_iPhase == 0) { m_bHeld = true; m_iDownMs = m_iMs; m_v2From = l_v2At; return eAnswer::None; }
    if (!m_bHeld) return eAnswer::None;
    const glm::vec2 l_v2D = l_v2At - m_v2From;
    if (std::hypot(l_v2D.x, l_v2D.y) >= m_oS.m_fSwipePx) {   // far enough: a swipe, judged now
        m_bHeld = false;
        m_fAngle = std::atan2(l_v2D.y, l_v2D.x) * g_fDeg;
        return f_Judge(false, m_iMs);
    }
    if (l_iPhase != 2) return eAnswer::None;
    m_bHeld = false;
    return f_Judge(true, m_iDownMs);   // a click counts when it was pressed
}

cHintBar::eAnswer cHintBar::f_Judge(bool l_bTap, int l_iAnsweredMs) {
    if (f_Done()) return eAnswer::None;
    const sHint& l_oH = m_vHints[(size_t)m_iNext];
    const int l_iOff = std::min(std::abs(m_iDownMs - l_oH.m_iAtMs), std::abs(l_iAnsweredMs - l_oH.m_iAtMs));   // begun or done in time
    if (l_iOff > m_oS.m_iWindowMs) return eAnswer::None;
    m_iNext++;
    if (l_bTap != l_oH.m_bTap) return eAnswer::Wrong;
    if (!l_bTap && std::fabs(std::remainder(m_fAngle - 45.0f * (float)l_oH.m_iDir, 360.0f)) > m_oS.m_fTolerance * g_fDeg) return eAnswer::Wrong;
    return l_iOff <= m_oS.m_iPerfectMs ? eAnswer::Perfect : eAnswer::Right;
}

void cHintBar::f_GiveTime(int l_iMs) {
    m_bHeld = false;
    if (f_Done()) return;
    const int l_iShort = l_iMs - (m_vHints[(size_t)m_iNext].m_iAtMs - m_iMs);
    if (l_iShort > 0) m_iMs -= l_iShort;   // the marker goes back
}

float cHintBar::f_Place(int l_iMs) const {   // the run-up takes a step's room, whatever its time
    const float l_fN = (float)m_vHints.size() + 0.5f, l_fLead = (float)std::max(1, m_oS.m_iLeadMs);
    const float l_fStep = (float)l_iMs < l_fLead ? std::max(0.0f, (float)l_iMs) / l_fLead : 1.0f + ((float)l_iMs - l_fLead) / (float)m_oS.m_iStepMs;
    return std::clamp(l_fStep / l_fN, 0.0f, 1.0f);
}

float cHintBar::f_At(int l_iK) const { return f_Place(m_vHints[(size_t)l_iK].m_iAtMs); }
float cHintBar::f_Marker() const { return f_Place(m_iMs); }

}  // namespace toms
