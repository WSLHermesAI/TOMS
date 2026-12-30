// touch_play.cpp -- see touch_play.h.
#include "game_names.h"    // toms::state, toms::battle_event, ... (no hard-coded name)
#include "field_keys.h"    // toms::field: every data field by its constant
#include "touch_play.h"

#include <json.hpp>
#include <algorithm>
#include <cmath>

namespace toms {

namespace {
constexpr float g_fPi = 3.14159265f;
}

void cTouchPlay::f_Start(ePlayType l_eType, int l_iPoints, bool l_bUltimate, const glm::vec4& l_v4Area, uint32_t l_uSeed,
                      const sTouchPlaySettings& l_oS) {
    *this = cTouchPlay{};
    m_eType = l_eType; m_oS = l_oS; m_v4Area = l_v4Area; m_oRng.seed(l_uSeed);
    m_iPoints = std::max(1, l_iPoints); m_bUltimate = l_bUltimate;
    m_bRunning = true;
    m_bStarted = l_bUltimate || m_eType != ePlayType::ePULL_RELEASE;   // the bow waits for its first pull; the others run at once
    std::uniform_real_distribution<float> l_oU(0.0f, 1.0f);
    if (m_eType == ePlayType::ePULL_RELEASE) f_NextTarget();
    if (f_IsSwipePlay(m_eType)) {
        const char* l_pszDefault = m_eType == ePlayType::eSWIPE_GESTURE ? toms::gesture::g_pszV : toms::gesture::g_pszWay;
        std::vector<int> l_vExtra;
        for (int l_iK = 0; l_iK < m_iPoints; l_iK++) {
            m_vCueKinds.push_back(l_iK < (int)m_oS.m_vSliceCues.size() && !m_oS.m_vSliceCues[(size_t)l_iK].empty() ? m_oS.m_vSliceCues[(size_t)l_iK] : l_pszDefault);
            int l_iDir = std::uniform_int_distribution<int>(0, 7)(m_oRng);
            if (m_eType == ePlayType::eSWIPE_RECALL && l_iK > 0 && l_iDir == m_vCueDirs.back()) l_iDir = (l_iDir + 1 + std::uniform_int_distribution<int>(0, 6)(m_oRng)) % 8;   // never the same way twice in a row: it would read as one
            m_vCueDirs.push_back(l_iDir);
            m_vCueReversed.push_back(m_eType == ePlayType::eSWIPE_RECALL && m_vCueKinds.back() == toms::gesture::g_pszWay && l_oU(m_oRng) < m_oS.m_fRecallReverse ? 1 : 0);
            const auto l_itExtra = m_oS.m_mapCueExtraMs.find(m_vCueKinds.back());
            l_vExtra.push_back(l_itExtra == m_oS.m_mapCueExtraMs.end() ? 0 : l_itExtra->second);
        }
        if (f_IsCueTrackSwipe(m_eType)) m_oCueTrack.f_Start(m_iPoints, m_oS.m_oSliceCue, l_vExtra);
        m_eRecallPhase = m_eType == ePlayType::eSWIPE_RECALL ? eRecallPhase::Show : eRecallPhase::Answer;
    }
    if (m_eType == ePlayType::eSEQUENCE_CLICK) {
        const float l_fM = m_oS.m_fCircleRadius;
        // Each circle apart from the others (the owner, 2026-11-27: "make it not overlap if possible; if no more space,
        // overlap is ok"): up to 80 tries, the first clear one (a gap of 0.6 radius) kept; when none is clear (a small
        // area), the try farthest from the others.
        m_bCircleSliding = false;
        m_bCircleSymbol = (int)m_oS.m_vCircleSymbol.size() >= m_iPoints;
        if (m_bCircleSymbol) {   // a symbol (data/circle_symbols.json): each place 0..1 in the area, the circles inside its edge
            for (int l_iK = 0; l_iK < m_iPoints; l_iK++) {
                const glm::vec2& l_v2P = m_oS.m_vCircleSymbol[(size_t)l_iK];
                sCircle l_oC;
                l_oC.m_fX = m_v4Area.x + l_fM + l_v2P.x * std::max(0.0f, m_v4Area.z - 2 * l_fM);
                l_oC.m_fY = m_v4Area.y + l_fM + l_v2P.y * std::max(0.0f, m_v4Area.w - 2 * l_fM);
                m_vCircles.push_back(l_oC);
            }
        }
        for (int l_iK = m_bCircleSymbol ? m_iPoints : 0; l_iK < m_iPoints; l_iK++) {
            sCircle l_oBest;
            float l_fBestGap = -1.0f;
            for (int l_iTryNo = 0; l_iTryNo < 80; l_iTryNo++) {
                sCircle l_oC;
                l_oC.m_fX = m_v4Area.x + l_fM + l_oU(m_oRng) * std::max(0.0f, m_v4Area.z - 2 * l_fM);
                l_oC.m_fY = m_v4Area.y + l_fM + l_oU(m_oRng) * std::max(0.0f, m_v4Area.w - 2 * l_fM);
                float l_fGap = 1e9f;   // to the nearest circle placed
                for (const sCircle& l_oO : m_vCircles) l_fGap = std::min(l_fGap, std::hypot(l_oC.m_fX - l_oO.m_fX, l_oC.m_fY - l_oO.m_fY));
                if (l_fGap > l_fBestGap) { l_fBestGap = l_fGap; l_oBest = l_oC; }
                if (l_fGap >= 2.6f * l_fM) break;
            }
            m_vCircles.push_back(l_oBest);
        }
    }
    if (m_eType == ePlayType::eSPIN_CIRCLE) {   // the ring in the area's middle; each turn's way from the cues (none: half one way, half the other)
        m_v2SpinC = {m_v4Area.x + m_v4Area.z * 0.5f, m_v4Area.y + m_v4Area.w * 0.5f};
        for (int l_iK = 0; l_iK < m_iPoints; l_iK++)
            m_vCueKinds.push_back(l_iK < (int)m_oS.m_vSliceCues.size() && !m_oS.m_vSliceCues[(size_t)l_iK].empty() ? m_oS.m_vSliceCues[(size_t)l_iK]
                                                                                                         : std::string(l_iK < (m_iPoints + 1) / 2 ? "cw" : "ccw"));
    }
    if (m_eType == ePlayType::eDRAW_SHAPE) {
        m_oTrace.f_Start(m_oS.m_strShape, {m_v4Area.x + m_v4Area.z * 0.5f, m_v4Area.y + m_v4Area.w * 0.5f}, m_oS.m_fShapeSize, m_oS.m_fShapeCornerRadius * (1.0f + m_oS.m_fCornerBonus), m_oS.m_bShapeEveryPoint);
        m_iPoints = std::max(1, m_oTrace.f_StepCount());
    }
}

// ---- bow ----

void cTouchPlay::f_NextTarget() {
    std::uniform_real_distribution<float> l_oU(0.0f, 1.0f);
    m_oTarget.m_fR = m_oS.m_fBowRadius * (m_bUltimate ? 0.8f : 1.0f);
    // the targets keep to the monster's middle; a move's spread over the whole area
    const float l_fSpread = m_bUltimate ? 1.0f : 0.45f;
    const float l_fCx = m_v4Area.x + m_v4Area.z * 0.5f, l_fCy = m_v4Area.y + m_v4Area.w * 0.5f;
    const float l_fHw = std::max(0.0f, m_v4Area.z * 0.5f - m_oTarget.m_fR), l_fHh = std::max(0.0f, m_v4Area.w * 0.5f - m_oTarget.m_fR);
    m_v2TargetTo = {l_fCx + (l_oU(m_oRng) - 0.5f) * 2.0f * l_fHw * l_fSpread, l_fCy + (l_oU(m_oRng) - 0.5f) * 2.0f * l_fHh * l_fSpread};
    const float l_fA = l_oU(m_oRng) * 2.0f * g_fPi;   // it comes in from a little way off, then stops (the owner: 0.5 s)
    m_v2TargetFrom = m_v2TargetTo + glm::vec2(std::cos(l_fA), std::sin(l_fA)) * m_oS.m_fBowMoveDist;
    m_v2TargetFrom.x = std::clamp(m_v2TargetFrom.x, m_v4Area.x + m_oTarget.m_fR, m_v4Area.x + std::max(m_oTarget.m_fR, m_v4Area.z - m_oTarget.m_fR));
    m_v2TargetFrom.y = std::clamp(m_v2TargetFrom.y, m_v4Area.y + m_oTarget.m_fR, m_v4Area.y + std::max(m_oTarget.m_fR, m_v4Area.w - m_oTarget.m_fR));
    m_iTargetAgeMs = 0;
    m_iOneMs = 0;
    m_bAiming = false;
    m_iHoldMs = 0;
    m_fGrow = 0.0f;
    m_bGrowStopped = false;
    const glm::vec2 l_v2P = f_TargetPos();
    m_oTarget.m_fX = l_v2P.x; m_oTarget.m_fY = l_v2P.y;
}

void cTouchPlay::f_CancelHold() {
    if (m_eType == ePlayType::ePULL_RELEASE) m_iOneMs = 0;   // the arrow taken away gets its whole time again
    m_bAiming = false;
    m_iHoldMs = 0;
    m_fGrow = 0.0f;
    m_bGrowStopped = false;
    m_vStroke.clear();
    m_bCircleSliding = false;
    m_bSpinHasLast = false;
}

void cTouchPlay::f_FollowArea(const glm::vec4& l_v4Area) {
    const glm::vec2 l_v2D(l_v4Area.x + l_v4Area.z * 0.5f - (m_v4Area.x + m_v4Area.z * 0.5f), l_v4Area.y + l_v4Area.w * 0.5f - (m_v4Area.y + m_v4Area.w * 0.5f));
    m_v4Area = l_v4Area;
    if (m_eType != ePlayType::ePULL_RELEASE) return;
    m_v2TargetFrom += l_v2D;
    m_v2TargetTo += l_v2D;
    m_oTarget.m_fX += l_v2D.x;
    m_oTarget.m_fY += l_v2D.y;
}

glm::vec2 cTouchPlay::f_TargetPos() const {
    const float l_fK = std::clamp((float)m_iTargetAgeMs / (float)std::max(1, m_oS.m_iBowMoveMs), 0.0f, 1.0f);
    const float l_fE = 1.0f - (1.0f - l_fK) * (1.0f - l_fK);   // eased out: it slows down to a stop
    return m_v2TargetFrom + (m_v2TargetTo - m_v2TargetFrom) * l_fE;
}

float cTouchPlay::f_Charge() const {
    if (f_GrowMode()) return m_bAiming ? std::clamp(f_AimLength() / std::max(1.0f, f_TargetDistance()), 0.0f, 1.0f) : 0.0f;   // the line's reach
    return m_bAiming ? std::clamp((float)m_iHoldMs / (float)std::max(1, m_oS.m_iBowHoldMs), 0.0f, 1.0f) : 0.0f;
}

// ---- the long bow (docs/gameplay/26) ----

float cTouchPlay::f_TargetDistance() const {
    return std::hypot(m_oTarget.m_fX - m_oS.m_v2BowOrigin.x, m_oTarget.m_fY - m_oS.m_v2BowOrigin.y);
}

glm::vec2 cTouchPlay::f_AimDir() const {
    // at the target at first; the drag (back, away from where it should go) turns it, more the longer it is: a pull the
    // other way, weighed against twice the shortest pull, so a small drag makes a small correction
    const glm::vec2 l_v2T = glm::vec2(m_oTarget.m_fX, m_oTarget.m_fY) - m_oS.m_v2BowOrigin;
    const float l_fT = std::sqrt(l_v2T.x * l_v2T.x + l_v2T.y * l_v2T.y);
    const glm::vec2 l_v2At = l_fT > 0.001f ? l_v2T / l_fT : glm::vec2(1.0f, 0.0f);
    const glm::vec2 l_v2W = l_v2At * (2.0f * m_oS.m_fBowMinPull) - (m_v2AimTo - m_v2AimFrom);
    const float l_fW = std::sqrt(l_v2W.x * l_v2W.x + l_v2W.y * l_v2W.y);
    return l_fW > 0.001f ? l_v2W / l_fW : l_v2At;
}

float cTouchPlay::f_AimLength() const {
    const glm::vec2 l_v2D = m_v2AimTo - m_v2AimFrom;
    return m_fGrow * f_TargetDistance() + std::sqrt(l_v2D.x * l_v2D.x + l_v2D.y * l_v2D.y) * m_oS.m_fBowPull;
}

float cTouchPlay::f_RingTier(float l_fDist, const sTouchPlaySettings& l_oS) {
    const float l_fX = l_fDist / std::max(0.01f, l_oS.m_fBowRingScale);
    for (const glm::vec2& l_v2R : l_oS.m_vBowRings) if (l_fX <= l_v2R.x) return l_v2R.y;
    return 0.0f;
}

float cTouchPlay::f_TipTier() const {
    const glm::vec2 l_v2C = f_Crosshair();
    return f_RingTier(std::hypot(l_v2C.x - m_oTarget.m_fX, l_v2C.y - m_oTarget.m_fY), m_oS);
}

glm::vec2 cTouchPlay::f_Crosshair() const {   // drag back, the crosshair goes the other way (a slingshot), and it shakes
    glm::vec2 l_v2C = f_GrowMode() ? m_oS.m_v2BowOrigin + f_AimDir() * f_AimLength()   // the long bow: the line's tip
                                   : m_v2AimFrom - (m_v2AimTo - m_v2AimFrom) * m_oS.m_fBowPull;
    const float l_fAmp = m_oS.m_fBowShakePx * (float)m_iHoldMs / 1000.0f;
    l_v2C += glm::vec2(std::sin((float)m_iAgeMs * 0.021f), std::cos((float)m_iAgeMs * 0.017f)) * l_fAmp;
    return l_v2C;
}

void cTouchPlay::f_Release() {
    const glm::vec2 l_v2D = m_v2AimTo - m_v2AimFrom;
    const float l_fLen = std::sqrt(l_v2D.x * l_v2D.x + l_v2D.y * l_v2D.y);
    const float l_fCh = f_Charge();
    if (f_GrowMode()) {   // the long bow: the arrow flies to the line's tip; the rings round the target say how well
        const bool l_bTap = m_iHoldMs < 150 && l_fLen < m_oS.m_fBowMinPull;   // a touch let go at once: not a shot
        const glm::vec2 l_v2Tip = f_Crosshair();
        m_bAiming = false;
        m_iHoldMs = 0;
        if (l_bTap) { m_fGrow = 0.0f; m_bGrowStopped = false; return; }
        const float l_fTier = f_RingTier(std::hypot(l_v2Tip.x - m_oTarget.m_fX, l_v2Tip.y - m_oTarget.m_fY), m_oS);
        const float l_fMul = l_fTier > 0.0f ? l_fTier * m_oS.m_fBowStrBonus : 0.0f;
        const bool l_bPerfect = !m_oS.m_vBowRings.empty() && l_fTier >= m_oS.m_vBowRings.front().y;
        m_fChargeSum += l_fCh;
        m_iShots++;
        m_fMulSum += l_fMul;
        m_iMulShots++;
        f_FinishOne(l_fTier > 0.0f, l_bPerfect, l_v2Tip.x, l_v2Tip.y);
        if (!m_vHits.empty()) m_vHits.back().m_fMul = l_fMul;
        return;
    }
    m_bAiming = false;
    if (l_fLen < m_oS.m_fBowMinPull) { m_iHoldMs = 0; return; }   // not a shot
    const glm::vec2 l_v2C = f_Crosshair();
    m_iHoldMs = 0;
    m_fChargeSum += l_fCh;
    m_iShots++;
    const float l_fDist = std::hypot(l_v2C.x - m_oTarget.m_fX, l_v2C.y - m_oTarget.m_fY);
    f_FinishOne(l_fDist <= m_oTarget.m_fR, l_fDist <= m_oTarget.m_fR * 0.4f, l_v2C.x, l_v2C.y);
}

// ---- slice ----

glm::vec2 cTouchPlay::f_PromptAt() const { return {m_v4Area.x + m_v4Area.z * 0.5f, m_v4Area.y + m_v4Area.w - 50.0f}; }

void cTouchPlay::f_JudgeStroke() {
    const bool l_bTrack = f_IsCueTrackSwipe(m_eType);
    if (m_vStroke.size() < 2 || (l_bTrack ? !m_oCueTrack.f_Open() : m_eRecallPhase != eRecallPhase::Answer)) return;   // only the window takes the answer (a swipe too soon: nothing)
    const int l_iK = l_bTrack ? m_oCueTrack.f_Index() : m_iIndex;
    if (l_iK < 0 || l_iK >= (int)m_vCueKinds.size()) return;
    const glm::vec2 l_v2D = m_vStroke.back() - m_vStroke.front();
    const float l_fLen = std::sqrt(l_v2D.x * l_v2D.x + l_v2D.y * l_v2D.y);
    m_fStrokeAngle = std::atan2(l_v2D.y, l_v2D.x) * 180.0f / g_fPi;
    bool l_bOk = false, l_bPerfect = false;
    if (m_vCueKinds[(size_t)l_iK] == toms::gesture::g_pszWay) {
        if (l_fLen < m_oS.m_fSliceMinLength) return;   // not a cut
        const float l_fWant = (float)(m_vCueDirs[(size_t)l_iK] + (f_CueReversed(l_iK) ? 4 : 0)) * g_fPi / 4.0f, l_fGot = std::atan2(l_v2D.y, l_v2D.x);
        const float l_fDiff = std::fabs(std::fmod(l_fGot - l_fWant + 3.0f * g_fPi, 2.0f * g_fPi) - g_fPi);
        l_bOk = l_fDiff < m_oS.m_fSliceTolerance;
        l_bPerfect = l_fDiff < m_oS.m_fSliceTolerance * 0.45f && l_fLen > 2.0f * m_oS.m_fSliceMinLength;
    } else {
        glm::vec2 l_v2Lo = m_vStroke[0], l_v2Hi = m_vStroke[0];
        for (glm::vec2 l_v2P : m_vStroke) { l_v2Lo = glm::min(l_v2Lo, l_v2P); l_v2Hi = glm::max(l_v2Hi, l_v2P); }
        if (std::max(l_v2Hi.x - l_v2Lo.x, l_v2Hi.y - l_v2Lo.y) < m_oS.m_fSliceMinLength) return;   // too small to be a shape
        const std::string& l_strCue = m_vCueKinds[(size_t)l_iK];
        if (f_GestureTier(l_strCue) > 1) {
            l_bOk = f_MatchGesture(m_vStroke, l_strCue, m_oS.m_fGestureExtraDeg);
            l_bPerfect = l_bOk && f_MatchGesture(m_vStroke, l_strCue, m_oS.m_fGestureExtraDeg - 12.0f);
        } else {
            l_bOk = f_MatchStroke(m_vStroke, l_strCue, m_oS.m_fShapeTolerance);
            l_bPerfect = l_bOk && f_MatchStroke(m_vStroke, l_strCue, m_oS.m_fShapeTolerance * 0.65f);
        }
    }
    if (l_bTrack) m_oCueTrack.f_Answer(l_bOk);
    const glm::vec2 l_v2At = f_PromptAt();
    f_FinishOne(l_bOk, l_bPerfect, l_v2At.x, l_v2At.y);
}

// ---- spin ----

bool cTouchPlay::f_SpinClockwise(int l_iK) const {
    if (m_oS.m_bSpinFree) return m_fSpinTurn >= 0.0f;   // either way: the way it goes now
    return l_iK < 0 || l_iK >= (int)m_vCueKinds.size() || m_vCueKinds[(size_t)l_iK] != "ccw";
}

// The finger's angle round the ring's middle, turn by turn: the right way adds, the wrong way takes back (never below 0);
// a whole circle (m_fSpinTurnDeg) is one step, and the next starts from 0. Near the middle the angle is not read.
void cTouchPlay::f_SpinPoint(glm::vec2 l_v2P) {
    const glm::vec2 l_v2D = l_v2P - m_v2SpinC;
    if (glm::length(l_v2D) < m_oS.m_fSpinMinRadius) { m_bSpinHasLast = false; return; }
    const float l_fAng = std::atan2(l_v2D.y, l_v2D.x) * 180.0f / g_fPi;   // screen y down: a growing angle turns clockwise
    if (m_bSpinHasLast && m_iIndex < m_iPoints) {
        float l_fDelta = l_fAng - m_fSpinLast;
        while (l_fDelta > 180.0f) l_fDelta -= 360.0f;
        while (l_fDelta < -180.0f) l_fDelta += 360.0f;
        m_fSpinTotal += l_fDelta;
        if (m_oS.m_bSpinFree) {   // either way: a whole circle one way or the other is a turn (going back takes off)
            m_fSpinTurn += l_fDelta;
            if (std::fabs(m_fSpinTurn) >= m_oS.m_fSpinTurnDeg) {
                m_fSpinTurn -= m_fSpinTurn > 0.0f ? m_oS.m_fSpinTurnDeg : -m_oS.m_fSpinTurnDeg;
                f_FinishOne(true, m_iClockMs - m_iLastAnswerMs <= m_oS.m_iSpinPerfectMs, l_v2P.x, l_v2P.y);
            }
        } else {
            m_fSpinTurn = std::max(0.0f, m_fSpinTurn + (f_SpinClockwise(m_iIndex) ? l_fDelta : -l_fDelta));
            if (m_fSpinTurn >= m_oS.m_fSpinTurnDeg) {
                m_fSpinTurn = 0.0f;
                f_FinishOne(true, m_iClockMs - m_iLastAnswerMs <= m_oS.m_iSpinPerfectMs, l_v2P.x, l_v2P.y);
            }
        }
    }
    m_fSpinLast = l_fAng;
    m_bSpinHasLast = true;
}

// ---- the plays ----

int cTouchPlay::f_CirclesLit() const {
    if (m_eCirclePhase != eCirclePhase::Count) return (int)m_vCircles.size();
    if (m_oS.m_vCircleTimesMs.size() >= m_vCircles.size()) {   // a symbol's own rhythm (data/circle_symbols.json "times")
        int l_iLit = 0;
        while (l_iLit < (int)m_vCircles.size() && m_oS.m_vCircleTimesMs[(size_t)l_iLit] <= m_iPhaseMs) l_iLit++;
        return std::max(1, l_iLit);
    }
    return std::min((int)m_vCircles.size(), m_iPhaseMs / std::max(1, m_oS.m_iCircleCountMs) + 1);
}

int cTouchPlay::f_CirclesShown() const {
    const int l_iN = (int)m_vCircles.size();
    switch (m_eCirclePhase) {
    case eCirclePhase::Count: return f_CirclesLit();
    case eCirclePhase::Hide: return 0;
    case eCirclePhase::Warn: return l_iN;
    case eCirclePhase::Tap: return m_oS.m_iCircleReturnMs <= 0 || m_oS.m_iCircleWarnMs > 0 ? l_iN : std::min(l_iN, m_iPhaseMs / m_oS.m_iCircleReturnMs + 1);
    }
    return l_iN;
}

bool cTouchPlay::f_CircleNumbersShown() const {
    return m_eCirclePhase == eCirclePhase::Count || (m_eCirclePhase == eCirclePhase::Tap && f_CirclesShown() < (int)m_vCircles.size());
}

int cTouchPlay::f_AnswerTimeMs() const {
    if (m_eType == ePlayType::eSWIPE_CHAIN) return std::max(1, m_oS.m_iChainTimeMs);
    return std::max(1, m_oS.m_iRecallAnswerMs + m_oS.m_iRecallPerCueMs * m_iPoints);
}

int cTouchPlay::f_RecallShowing() const {
    if (m_eType != ePlayType::eSWIPE_RECALL || m_eRecallPhase != eRecallPhase::Show) return -1;
    const int l_iSlot = std::max(1, m_oS.m_iRecallShowMs + m_oS.m_iRecallGapMs), l_iK = m_iRecallMs / l_iSlot;
    return l_iK < m_iPoints && m_iRecallMs % l_iSlot < m_oS.m_iRecallShowMs ? l_iK : -1;
}

int cTouchPlay::f_RecallShownAgeMs() const {
    return f_RecallShowing() < 0 ? -1 : m_iRecallMs % std::max(1, m_oS.m_iRecallShowMs + m_oS.m_iRecallGapMs);
}

float cTouchPlay::f_TimeLeft() const {
    if (!m_bStarted) return 1.0f;
    auto l_fnLeft = [](int l_iUsed, int l_iAll) { return std::clamp(1.0f - (float)l_iUsed / (float)std::max(1, l_iAll), 0.0f, 1.0f); };
    switch (m_eType) {
    case ePlayType::ePULL_RELEASE: return l_fnLeft(m_iOneMs, m_oS.m_iBowTimeMs);
    case ePlayType::eSWIPE_WAY:
    case ePlayType::eSWIPE_GESTURE: return m_oCueTrack.f_TimeLeft();
    case ePlayType::eSWIPE_RECALL: return m_eRecallPhase == eRecallPhase::Answer ? l_fnLeft(m_iRecallMs, f_AnswerTimeMs()) : 1.0f;
    case ePlayType::eSWIPE_CHAIN: return l_fnLeft(m_iClockMs, f_AnswerTimeMs());
    case ePlayType::eFREE_SWIPE:
    case ePlayType::eFREE_TAP:
    case ePlayType::eFREE_SHOT: return l_fnLeft(m_iClockMs, m_oS.m_iFreeTimeMs);
    case ePlayType::eSEQUENCE_CLICK: return m_eCirclePhase == eCirclePhase::Tap ? l_fnLeft(m_iPhaseMs, m_oS.m_iCircleTapMs * m_iPoints) : 1.0f;
    case ePlayType::eDRAW_SHAPE: return l_fnLeft(m_iClockMs, m_oS.m_iShapeTimeMs);
    case ePlayType::eMASH: return l_fnLeft(m_iClockMs, m_oS.m_iMashTimeMs);
    case ePlayType::eSPIN_CIRCLE: return l_fnLeft(m_iClockMs, m_oS.m_iSpinTimeMs);
    default: return 1.0f;
    }
}

void cTouchPlay::f_FinishOne(bool l_bOk, bool l_bPerfect, float l_fX, float l_fY) {
    m_vMarks.push_back({l_fX, l_fY, l_bOk, 0});
    m_vHits.push_back({l_bOk, l_bOk && l_bPerfect, l_fX, l_fY, m_iIndex, m_fStrokeAngle});
    if (l_bOk) { m_iHitCount++; if (l_bPerfect) m_iPerfects++; }
    m_iLastAnswerMs = m_iClockMs;
    m_iIndex++;
    m_iOneMs = 0;
    if (f_IsFreePlay(m_eType)) { m_iPoints = std::max(1, m_iHitCount); return; }   // as many as the player makes, until the time is up
    if (m_iIndex >= m_iPoints) { m_bDone = true; return; }
    if (m_eType == ePlayType::ePULL_RELEASE) f_NextTarget();
}

void cTouchPlay::f_Pointer(int l_iPhase, float l_fX, float l_fY) {
    if (!f_Running()) return;
    const glm::vec2 l_v2P(l_fX, l_fY);
    switch (m_eType) {
    case ePlayType::ePULL_RELEASE:
        if (l_iPhase == 0) { m_bAiming = true; m_v2AimFrom = m_v2AimTo = l_v2P; m_iHoldMs = 0; m_fGrow = 0.0f; m_bGrowStopped = false; m_bStarted = true; return; }
        if (!m_bAiming) return;
        m_v2AimTo = l_v2P;
        if (l_iPhase == 2) f_Release();
        return;
    case ePlayType::eFREE_TAP:
        if (l_iPhase == 0) f_FinishOne(true, false, l_fX, l_fY);
        return;
    case ePlayType::eFREE_SWIPE:
    case ePlayType::eFREE_SHOT:
        if (l_iPhase == 0) { m_bAiming = true; m_vStroke.assign(1, l_v2P); return; }
        if (!m_bAiming) return;
        if (glm::length(l_v2P - m_vStroke.back()) >= 3.0f) m_vStroke.push_back(l_v2P);
        if (l_iPhase == 2) {
            m_bAiming = false;
            if (glm::length(l_v2P - m_vStroke.front()) >= m_oS.m_fFreeMinSwipe) {   // a shot always hits: it lands on the monster
                if (m_eType == ePlayType::eFREE_SHOT) f_FinishOne(true, false, m_v4Area.x + m_v4Area.z * 0.5f, m_v4Area.y + m_v4Area.w * 0.5f);
                else f_FinishOne(true, false, l_fX, l_fY);
            }
            m_vStroke.clear();
        }
        return;
    case ePlayType::eSWIPE_WAY:
    case ePlayType::eSWIPE_GESTURE:
    case ePlayType::eSWIPE_RECALL:
    case ePlayType::eSWIPE_CHAIN:
        if (l_iPhase == 0) { m_bAiming = true; m_vStroke.assign(1, l_v2P); return; }
        if (!m_bAiming) return;
        if (m_vStroke.empty() || glm::length(l_v2P - m_vStroke.back()) >= 3.0f) m_vStroke.push_back(l_v2P);
        if (l_iPhase == 2) { m_bAiming = false; f_JudgeStroke(); m_vStroke.clear(); }
        return;
    case ePlayType::eSEQUENCE_CLICK: {
        if (l_iPhase == 2) { m_bCircleSliding = false; return; }
        if (m_eCirclePhase != eCirclePhase::Tap) return;   // only once they come back (and any "!" has gone)
        if (l_iPhase == 1) {   // the slide (the owner, 2026-11-27): the finger moving on from a circle, still down
            if (!m_bCircleSliding || m_bDone) return;
            for (size_t l_nK = 0; l_nK < m_vCircles.size() && (int)l_nK < f_CirclesShown(); l_nK++) {
                sCircle& l_oC = m_vCircles[l_nK];
                if (l_oC.m_iState != 0) continue;   // one already taken (the one it came from among them)
                const float l_fD = std::hypot(l_fX - l_oC.m_fX, l_fY - l_oC.m_fY);
                if ((int)l_nK == m_iIndex && l_fD <= m_oS.m_fCircleRadius * 1.2f) {   // the next in order: as a tap
                    const bool l_bPerfect = m_iClockMs - m_iLastAnswerMs <= m_oS.m_iCirclePerfectMs;
                    l_oC.m_iState = l_bPerfect ? 2 : 1;
                    f_FinishOne(true, l_bPerfect, l_oC.m_fX, l_oC.m_fY);
                    return;
                }
                if ((int)l_nK != m_iIndex && l_fD <= m_oS.m_fCircleRadius * m_oS.m_fCircleSlideWrong) {   // through a wrong one
                    sCircle& l_oDue = m_vCircles[(size_t)m_iIndex];
                    l_oDue.m_iState = 3;
                    f_FinishOne(false, false, l_oDue.m_fX, l_oDue.m_fY);
                    m_bCircleSliding = false;   // the slide ends: lift and touch again
                    return;
                }
            }
            return;
        }
        for (size_t l_nK = 0; l_nK < m_vCircles.size(); l_nK++) {
            sCircle& l_oC = m_vCircles[l_nK];
            if ((int)l_nK >= f_CirclesShown()) break;   // not back yet: they come back in order
            if (l_oC.m_iState != 0 || std::hypot(l_fX - l_oC.m_fX, l_fY - l_oC.m_fY) > m_oS.m_fCircleRadius * 1.2f) continue;
            if ((int)l_nK == m_iIndex) {   // the next in the remembered order: a spell
                const bool l_bPerfect = m_iClockMs - m_iLastAnswerMs <= m_oS.m_iCirclePerfectMs;
                l_oC.m_iState = l_bPerfect ? 2 : 1;
                f_FinishOne(true, l_bPerfect, l_oC.m_fX, l_oC.m_fY);
                m_bCircleSliding = m_oS.m_bCircleSlide;   // still down: moving on to the next takes it too
            } else {                  // a wrong circle: the one due is missed, the play goes on (Q40)
                sCircle& l_oDue = m_vCircles[(size_t)m_iIndex];
                l_oDue.m_iState = 3;
                f_FinishOne(false, false, l_oDue.m_fX, l_oDue.m_fY);
            }
            return;
        }
        return;
    }
    case ePlayType::eDRAW_SHAPE: {
        const int l_iBefore = m_oTrace.f_Steps();
        if (m_oTrace.f_Pointer(l_iPhase, l_fX, l_fY) <= 0) return;
        for (int l_iK = l_iBefore; l_iK < m_oTrace.f_Steps(); l_iK++) {
            const glm::vec2 l_v2C = m_oTrace.f_StepAt(l_iK);
            f_FinishOne(true, m_iClockMs - m_iLastAnswerMs <= m_oS.m_iShapeStepPerfectMs, l_v2C.x, l_v2C.y);
        }
        return;
    }
    case ePlayType::eMASH:
        if (l_iPhase == 0) f_FinishOne(true, true, l_fX, l_fY);
        return;
    case ePlayType::eSPIN_CIRCLE:   // circles round the ring, held or in several strokes (a lift keeps the turn so far)
        if (l_iPhase == 0) { m_bAiming = true; m_vStroke.assign(1, l_v2P); m_bSpinHasLast = false; }
        else if (!m_bAiming) return;
        else if (m_vStroke.empty() || glm::length(l_v2P - m_vStroke.back()) >= 3.0f) {
            m_vStroke.push_back(l_v2P);
            if (m_vStroke.size() > 28) m_vStroke.erase(m_vStroke.begin());   // a short trail
        }
        f_SpinPoint(l_v2P);
        if (l_iPhase == 2) { m_bAiming = false; m_bSpinHasLast = false; m_vStroke.clear(); }
        return;
    default:
        return;
    }
}

void cTouchPlay::f_AgeMarks(int l_iDtMs) { for (sMark& l_oM : m_vMarks) l_oM.m_iAgeMs += l_iDtMs; }

void cTouchPlay::f_Update(int l_iDtMs) {
    if (!f_Running()) return;
    m_iAgeMs += l_iDtMs;
    if (m_eType == ePlayType::ePULL_RELEASE) {   // the target moves a moment, then stops; it does so before the first pull too
        m_iTargetAgeMs += l_iDtMs;
        const glm::vec2 l_v2P = f_TargetPos();
        m_oTarget.m_fX = l_v2P.x; m_oTarget.m_fY = l_v2P.y;
        if (m_bAiming && f_GrowMode()) {   // the long bow: no charge limit; the line grows to the target's distance, then stops
            m_iHoldMs += l_iDtMs;
            if (!m_bGrowStopped) {
                m_fGrow += m_oS.m_fBowGrowPerSec * (float)l_iDtMs / 1000.0f;
                const float l_fD = f_TargetDistance();
                if (f_AimLength() >= l_fD) {   // at the target's distance: it grows no more (dragging still moves it)
                    const glm::vec2 l_v2Drag = m_v2AimTo - m_v2AimFrom;
                    const float l_fDrag = std::sqrt(l_v2Drag.x * l_v2Drag.x + l_v2Drag.y * l_v2Drag.y) * m_oS.m_fBowPull;
                    m_fGrow = std::max(0.0f, (l_fD - l_fDrag) / std::max(1.0f, l_fD));
                    m_bGrowStopped = true;
                }
            }
        } else if (m_bAiming) {
            m_iHoldMs += l_iDtMs;
            if (m_iHoldMs >= m_oS.m_iBowHoldMs) { m_iHoldMs = m_oS.m_iBowHoldMs; f_Release(); }   // the charge limit: the arrow goes (Q41)
        }
    }
    if (!m_bStarted || !f_Running()) return;
    m_iClockMs += l_iDtMs;
    m_iOneMs += l_iDtMs;
    switch (m_eType) {
    case ePlayType::ePULL_RELEASE:
        if (m_iOneMs > m_oS.m_iBowTimeMs) { m_bAiming = false; m_iHoldMs = 0; f_FinishOne(false, false, m_oTarget.m_fX, m_oTarget.m_fY); }
        break;
    case ePlayType::eFREE_SWIPE:
    case ePlayType::eFREE_TAP:
    case ePlayType::eFREE_SHOT:
        if (m_iClockMs >= m_oS.m_iFreeTimeMs) {   // time up: what was done counts
            m_bAiming = false;
            m_bFailed = m_iHitCount == 0;
            m_iPoints = std::max(1, m_iHitCount);
            m_iIndex = m_iPoints;
            m_bDone = true;
        }
        break;
    case ePlayType::eSWIPE_WAY:
    case ePlayType::eSWIPE_GESTURE: {
        const int l_iMissed = m_oCueTrack.f_Update(l_iDtMs);
        for (int l_iK = 0; l_iK < l_iMissed; l_iK++) {   // a prompt let pass: a miss (finishOne counts it; the track has moved on)
            const glm::vec2 l_v2At = f_PromptAt();
            f_FinishOne(false, false, l_v2At.x, l_v2At.y);
        }
        break;
    }
    case ePlayType::eSWIPE_RECALL: {
        m_iRecallMs += l_iDtMs;
        const int l_iShowAll = m_iPoints * std::max(1, m_oS.m_iRecallShowMs + m_oS.m_iRecallGapMs);
        if (m_eRecallPhase == eRecallPhase::Show && m_iRecallMs >= l_iShowAll) { m_eRecallPhase = eRecallPhase::Ready; m_iRecallMs -= l_iShowAll; m_bAiming = false; m_vStroke.clear(); }
        if (m_eRecallPhase == eRecallPhase::Ready && m_iRecallMs >= m_oS.m_iRecallReadyMs) {
            m_eRecallPhase = eRecallPhase::Answer; m_iRecallMs -= m_oS.m_iRecallReadyMs; m_iLastAnswerMs = m_iClockMs;
        }
        if (m_eRecallPhase == eRecallPhase::Answer && m_iRecallMs >= f_AnswerTimeMs()) {   // time up: the rest are missed
            m_bAiming = false;
            const glm::vec2 l_v2At = f_PromptAt();
            while (!m_bDone) f_FinishOne(false, false, l_v2At.x, l_v2At.y);
        }
        break;
    }
    case ePlayType::eSWIPE_CHAIN:
        if (m_iClockMs >= f_AnswerTimeMs()) {
            m_bAiming = false;
            const glm::vec2 l_v2At = f_PromptAt();
            while (!m_bDone) f_FinishOne(false, false, l_v2At.x, l_v2At.y);
        }
        break;
    case ePlayType::eSEQUENCE_CLICK: {
        m_iPhaseMs += l_iDtMs;
        const int l_iN = (int)m_vCircles.size();
        // counting: until the last has been lit circleCountMs (with a symbol's times: its last time, then that long)
        const int l_iCountMs = m_oS.m_vCircleTimesMs.size() >= (size_t)l_iN && l_iN > 0 ? m_oS.m_vCircleTimesMs[(size_t)l_iN - 1] + m_oS.m_iCircleCountMs
                                                                                     : l_iN * m_oS.m_iCircleCountMs;
        if (m_eCirclePhase == eCirclePhase::Count && m_iPhaseMs >= l_iCountMs) { m_eCirclePhase = eCirclePhase::Hide; m_iPhaseMs = 0; }
        if (m_eCirclePhase == eCirclePhase::Hide && m_iPhaseMs >= m_oS.m_iCircleHideMs) { m_eCirclePhase = eCirclePhase::Warn; m_iPhaseMs = 0; }
        // (no "!" now by default: they come back one by one, already to be tapped; 20 §2)
        if (m_eCirclePhase == eCirclePhase::Warn && m_iPhaseMs >= m_oS.m_iCircleWarnMs) {
            m_eCirclePhase = eCirclePhase::Tap; m_iPhaseMs = 0; m_iLastAnswerMs = m_iClockMs;
        }
        if (m_eCirclePhase == eCirclePhase::Tap && m_iPhaseMs >= m_oS.m_iCircleTapMs * l_iN)   // time up: the rest are missed
            while (!m_bDone) { m_vCircles[(size_t)m_iIndex].m_iState = 3; f_FinishOne(false, false, m_vCircles[(size_t)m_iIndex].m_fX, m_vCircles[(size_t)m_iIndex].m_fY); }
        break;
    }
    case ePlayType::eSPIN_CIRCLE:
        if (m_iClockMs >= m_oS.m_iSpinTimeMs) {   // time up: the turns not done are missed
            m_bAiming = false;
            while (!m_bDone) f_FinishOne(false, false, m_v2SpinC.x, m_v2SpinC.y);
        }
        break;
    case ePlayType::eDRAW_SHAPE:
    case ePlayType::eMASH:
        if (m_iClockMs >= (m_eType == ePlayType::eDRAW_SHAPE ? m_oS.m_iShapeTimeMs : m_oS.m_iMashTimeMs)) {   // time up: what is done counts
            m_bFailed = m_iHitCount == 0;
            m_iIndex = m_iPoints;
            m_bDone = true;
        }
        break;
    default:
        break;
    }
}

sTouchPlaySettings f_TouchPlayFromJson(const nlohmann::json& l_jB) {
    sTouchPlaySettings l_oS;
    if (!l_jB.is_object() || !l_jB.contains(toms::field::g_pszPlays) || !l_jB[toms::field::g_pszPlays].is_object()) return l_oS;
    const nlohmann::json& l_jJ = l_jB[toms::field::g_pszPlays];
    l_oS.m_iBowTimeMs = std::max(500, l_jJ.value(toms::field::g_pszBowTimeMs, l_oS.m_iBowTimeMs));
    l_oS.m_fBowRadius = std::max(8.0f, l_jJ.value(toms::field::g_pszBowRadius, l_oS.m_fBowRadius));
    l_oS.m_fBowPull = std::max(0.1f, l_jJ.value(toms::field::g_pszBowPull, l_oS.m_fBowPull));
    if (l_jJ.contains(toms::field::g_pszBowRings) && l_jJ[toms::field::g_pszBowRings].is_array()) {   // the long bow's rings (26 §3)
        l_oS.m_vBowRings.clear();
        for (const auto& l_jR : l_jJ[toms::field::g_pszBowRings])
            if (l_jR.is_array() && l_jR.size() == 2 && l_jR[0].is_number() && l_jR[1].is_number())
                l_oS.m_vBowRings.push_back({std::max(0.0f, l_jR[0].get<float>()), std::max(0.0f, l_jR[1].get<float>())});
        std::sort(l_oS.m_vBowRings.begin(), l_oS.m_vBowRings.end(), [](const glm::vec2& l_v2A, const glm::vec2& l_v2B) { return l_v2A.x < l_v2B.x; });
    }
    for (const auto& [l_pszKey, l_pV2] : {std::pair<const char*, glm::vec2*>{toms::field::g_pszBowDex, &l_oS.m_v2BowDex},
                                          std::pair<const char*, glm::vec2*>{toms::field::g_pszBowStr, &l_oS.m_v2BowStr}})
        if (l_jJ.contains(l_pszKey) && l_jJ[l_pszKey].is_array() && l_jJ[l_pszKey].size() == 2)
            *l_pV2 = {std::max(0.0f, l_jJ[l_pszKey][0].get<float>()), std::max(1.0f, l_jJ[l_pszKey][1].get<float>())};
    l_oS.m_iBowMoveMs = std::max(0, l_jJ.value(toms::field::g_pszBowMoveMs, l_oS.m_iBowMoveMs));
    l_oS.m_fBowMoveDist = std::max(0.0f, l_jJ.value(toms::field::g_pszBowMoveDist, l_oS.m_fBowMoveDist));
    l_oS.m_iBowHoldMs = std::max(200, l_jJ.value(toms::field::g_pszBowHoldMs, l_oS.m_iBowHoldMs));
    l_oS.m_fBowShakePx = std::max(0.0f, l_jJ.value(toms::field::g_pszBowShakePx, l_oS.m_fBowShakePx));
    l_oS.m_iBowHoldPerStr = std::max(0, l_jJ.value(toms::field::g_pszBowHoldPerStr, l_oS.m_iBowHoldPerStr));
    l_oS.m_fBowShakePerDex = std::max(0.0f, l_jJ.value(toms::field::g_pszBowShakePerDex, l_oS.m_fBowShakePerDex));
    l_oS.m_oSliceCue.m_iCueMs = std::max(200, l_jJ.value(toms::field::g_pszCueMs, l_oS.m_oSliceCue.m_iCueMs));
    l_oS.m_oSliceCue.m_iInputMs = std::clamp(l_jJ.value(toms::field::g_pszInputMs, l_oS.m_oSliceCue.m_iInputMs), 50, l_oS.m_oSliceCue.m_iCueMs);
    l_oS.m_oSliceCue.m_bWindowAtEnd = l_jJ.value(toms::field::g_pszInputAtEnd, l_oS.m_oSliceCue.m_bWindowAtEnd);
    l_oS.m_oSliceCue.m_iGapMs = std::max(0, l_jJ.value(toms::field::g_pszCueGapMs, l_oS.m_oSliceCue.m_iGapMs));
    l_oS.m_iRecallShowMs = std::max(100, l_jJ.value(toms::field::g_pszRecallShowMs, l_oS.m_iRecallShowMs));
    l_oS.m_iRecallGapMs = std::max(0, l_jJ.value(toms::field::g_pszRecallGapMs, l_oS.m_iRecallGapMs));
    l_oS.m_iRecallReadyMs = std::max(0, l_jJ.value(toms::field::g_pszRecallReadyMs, l_oS.m_iRecallReadyMs));
    l_oS.m_iRecallAnswerMs = std::max(200, l_jJ.value(toms::field::g_pszRecallAnswerMs, l_oS.m_iRecallAnswerMs));
    l_oS.m_iRecallPerCueMs = std::max(0, l_jJ.value(toms::field::g_pszRecallPerCueMs, l_oS.m_iRecallPerCueMs));
    l_oS.m_fRecallReverse = std::clamp(l_jJ.value(toms::field::g_pszRecallReverse, l_oS.m_fRecallReverse), 0.0f, 1.0f);
    l_oS.m_iChainTimeMs = std::max(500, l_jJ.value(toms::field::g_pszChainTimeMs, l_oS.m_iChainTimeMs));
    l_oS.m_iSpinTimeMs = std::max(500, l_jJ.value(toms::field::g_pszSpinTimeMs, l_oS.m_iSpinTimeMs));
    l_oS.m_fSpinRadius = std::max(30.0f, l_jJ.value(toms::field::g_pszSpinRadius, l_oS.m_fSpinRadius));
    l_oS.m_fSpinMinRadius = std::max(0.0f, l_jJ.value(toms::field::g_pszSpinMinRadius, l_oS.m_fSpinMinRadius));
    l_oS.m_fSpinTurnDeg = std::clamp(l_jJ.value(toms::field::g_pszSpinTurnDeg, l_oS.m_fSpinTurnDeg), 90.0f, 720.0f);
    l_oS.m_iSpinPerfectMs = std::max(0, l_jJ.value(toms::field::g_pszSpinPerfectMs, l_oS.m_iSpinPerfectMs));
    l_oS.m_iCircleCountMs = std::max(100, l_jJ.value(toms::field::g_pszCircleCountMs, l_oS.m_iCircleCountMs));
    l_oS.m_iCircleHideMs = std::max(0, l_jJ.value(toms::field::g_pszCircleHideMs, l_oS.m_iCircleHideMs));
    l_oS.m_iCircleWarnMs = std::max(0, l_jJ.value(toms::field::g_pszCircleWarnMs, l_oS.m_iCircleWarnMs));
    l_oS.m_iCircleReturnMs = std::max(0, l_jJ.value(toms::field::g_pszCircleReturnMs, l_oS.m_iCircleReturnMs));
    l_oS.m_iCircleTapMs = std::max(200, l_jJ.value(toms::field::g_pszCircleTapMs, l_oS.m_iCircleTapMs));
    l_oS.m_iCirclePerfectMs = std::max(0, l_jJ.value(toms::field::g_pszCirclePerfectMs, l_oS.m_iCirclePerfectMs));
    l_oS.m_bCircleSlide = l_jJ.value(toms::field::g_pszCircleSlide, l_oS.m_bCircleSlide);
    l_oS.m_fCircleSlideWrong = std::clamp(l_jJ.value(toms::field::g_pszCircleSlideWrong, l_oS.m_fCircleSlideWrong), 0.0f, 1.5f);
    if (l_jJ.contains(toms::field::g_pszCueExtraMs) && l_jJ[toms::field::g_pszCueExtraMs].is_object())
        for (auto l_oIt = l_jJ[toms::field::g_pszCueExtraMs].begin(); l_oIt != l_jJ[toms::field::g_pszCueExtraMs].end(); ++l_oIt)
            if (l_oIt.value().is_number()) l_oS.m_mapCueExtraMs[l_oIt.key()] = std::max(0, l_oIt.value().get<int>());
    l_oS.m_fFreeMinSwipe = std::max(1.0f, l_jJ.value(toms::field::g_pszFreeMinSwipe, l_oS.m_fFreeMinSwipe));
    l_oS.m_fDexWayDeg = std::max(0.0f, l_jJ.value(toms::field::g_pszDexWayDeg, l_oS.m_fDexWayDeg));
    l_oS.m_fDexWayMaxDeg = std::max(0.0f, l_jJ.value(toms::field::g_pszDexWayMaxDeg, l_oS.m_fDexWayMaxDeg));
    l_oS.m_fDexGestureMaxDeg = std::max(0.0f, l_jJ.value(toms::field::g_pszDexGestureMaxDeg, l_oS.m_fDexGestureMaxDeg));
    l_oS.m_fDexCornerPct = std::max(0.0f, l_jJ.value(toms::field::g_pszDexCornerPct, l_oS.m_fDexCornerPct));
    l_oS.m_iDexWindowMs = std::max(0, l_jJ.value(toms::field::g_pszDexWindowMs, l_oS.m_iDexWindowMs));
    return l_oS;
}

void cTouchPlay::f_AutoPlay(int l_iHits, float l_fCharge, float l_fShotMul) {
    if (!m_bRunning || m_bDone) return;
    m_bStarted = true;
    const int l_iFrom = m_iIndex;
    l_iHits = std::clamp(l_iHits, 0, std::max(0, m_iPoints - l_iFrom));
    for (int l_iK = l_iFrom; l_iK < m_iPoints; l_iK++) {
        sHit l_oH;
        l_oH.m_bOk = l_iK - l_iFrom < l_iHits;
        l_oH.m_bPerfect = l_oH.m_bOk && l_iHits == m_iPoints - l_iFrom;
        l_oH.m_iOrder = l_iK;
        l_oH.m_fX = m_oTarget.m_fX; l_oH.m_fY = m_oTarget.m_fY;
        if (l_oH.m_bOk) { m_iHitCount++; if (l_oH.m_bPerfect) m_iPerfects++; }
        m_vHits.push_back(l_oH);
    }
    m_iIndex = m_iPoints;
    m_iShots++;
    m_fChargeSum += std::clamp(l_fCharge, 0.0f, 1.0f);
    if (l_fShotMul >= 0.0f) { m_iMulShots++; m_fMulSum += l_fShotMul; }
    m_bFailed = m_iHitCount == 0;
    m_bDone = true;
}

sComboResult cTouchPlay::f_Result() const {
    sComboResult l_oR;
    l_oR.m_iPoints = m_iPoints;
    l_oR.m_iHits = m_iHitCount;
    l_oR.m_iPerfects = m_iPerfects;
    l_oR.m_bFailed = m_bFailed || m_iHitCount == 0;
    return l_oR;
}

} // namespace toms
