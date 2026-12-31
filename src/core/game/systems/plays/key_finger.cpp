// key_finger.cpp -- see key_finger.h.
#include "key_finger.h"

#include "attack_moment.h"
#include "game_names.h"
#include "gesture.h"
#include "touch_play.h"

#include <algorithm>
#include <cmath>

namespace toms {

namespace {
constexpr int g_iGatherMs = 60;            // the second direction of a slant comes within this
constexpr float g_fSwipe = 170.0f;         // a swipe's length
constexpr float g_fShape = 240.0f;         // a drawn shape's size
constexpr float g_fPullBack = 160.0f;      // the bow: the finger goes down this far from the target
constexpr float g_fPull = 1.8f;            // ...and the aim moves this much more than the finger (sTouchPlaySettings::m_fBowPull)
constexpr float g_fOff = 55.0f;            // the aim starts this far off the target: steering it is the player's part
constexpr float g_fSteer = 0.16f;          // px per ms
constexpr float g_fTurnPerMs = 0.013f;     // the directions' circle: radians per ms
constexpr float g_fStickOn = 0.55f;
constexpr float g_fPi = 3.14159265f;
}  // namespace

void cKeyFinger::f_Idle(const sKeyFingerFrame& l_oF) {
    m_bConfirmWas = l_oF.m_bConfirm;
    m_v2DirWas = l_oF.m_v2Dir;
    m_iGatherMs = -1;
    m_bDown = m_bRing = false;
    m_iRing = -1;
}

cKeyFinger::sPress cKeyFinger::f_Edges(const sKeyFingerFrame& l_oF) {
    sPress l_oE;
    l_oE.m_bConfirm = l_oF.m_bConfirm && !m_bConfirmWas;
    l_oE.m_bLetGo = !l_oF.m_bConfirm && m_bConfirmWas;
    m_bConfirmWas = l_oF.m_bConfirm;
    const bool l_bNew = (l_oF.m_v2Dir.x != 0 && l_oF.m_v2Dir.x != m_v2DirWas.x) || (l_oF.m_v2Dir.y != 0 && l_oF.m_v2Dir.y != m_v2DirWas.y);
    m_v2DirWas = l_oF.m_v2Dir;
    if (l_bNew && m_iGatherMs < 0) { m_iGatherMs = 0; m_v2Gather = glm::ivec2(0); }
    if (m_iGatherMs < 0) return l_oE;
    if (l_oF.m_v2Dir.x != 0) m_v2Gather.x = l_oF.m_v2Dir.x;
    if (l_oF.m_v2Dir.y != 0) m_v2Gather.y = l_oF.m_v2Dir.y;
    m_iGatherMs += std::max(1, l_oF.m_iDtMs);
    if (m_iGatherMs < g_iGatherMs && !(m_v2Gather.x != 0 && m_v2Gather.y != 0)) return l_oE;
    m_iGatherMs = -1;
    l_oE.m_bWay = true;
    l_oE.m_v2Way = m_v2Gather;
    return l_oE;
}

void cKeyFinger::f_Stroke(const std::vector<glm::vec2>& l_vPts, const tPointer& l_fnPointer) {
    if (l_vPts.empty()) return;
    l_fnPointer(0, l_vPts.front().x, l_vPts.front().y);
    for (size_t l_nI = 1; l_nI < l_vPts.size(); l_nI++)   // each line in small steps, as a finger's
        for (int l_iK = 1; l_iK <= 8; l_iK++) {
            const glm::vec2 l_v2P = glm::mix(l_vPts[l_nI - 1], l_vPts[l_nI], (float)l_iK / 8.0f);
            l_fnPointer(1, l_v2P.x, l_v2P.y);
        }
    l_fnPointer(2, l_vPts.back().x, l_vPts.back().y);
}

void cKeyFinger::f_Swipe(const glm::vec2& l_v2From, const glm::ivec2& l_v2Way, const tPointer& l_fnPointer) {
    if (l_v2Way.x == 0 && l_v2Way.y == 0) return;
    const glm::vec2 l_v2D = glm::normalize(glm::vec2(l_v2Way)) * g_fSwipe;
    f_Stroke({l_v2From - l_v2D * 0.5f, l_v2From + l_v2D * 0.5f}, l_fnPointer);
}

bool cKeyFinger::f_Moment(const sKeyFingerFrame& l_oF, const sAttackMomentState& l_oM, const tPointer& l_fnPointer) {
    const sPress l_oE = f_Edges(l_oF);
    m_bRing = m_bDown = false;
    if (l_oE.m_bWay) f_Swipe(l_oF.m_v2Middle, l_oE.m_v2Way, l_fnPointer);
    if (l_oE.m_bConfirm && l_oM.m_strAnswer == answer::g_pszShape) {
        std::vector<glm::vec2> l_vPts = f_ShapeCorners(l_oM.m_strShape);
        for (glm::vec2& l_v2P : l_vPts) l_v2P = l_oF.m_v2Middle + (l_v2P - 0.5f) * g_fShape;
        f_Stroke(l_vPts, l_fnPointer);
    } else if (l_oE.m_bConfirm) {
        l_fnPointer(0, l_oF.m_v2Middle.x, l_oF.m_v2Middle.y);
        l_fnPointer(2, l_oF.m_v2Middle.x, l_oF.m_v2Middle.y);
    }
    return true;
}

bool cKeyFinger::f_Play(const sKeyFingerFrame& l_oF, const cTouchPlay& l_oP, const tPointer& l_fnPointer) {
    const sPress l_oE = f_Edges(l_oF);
    if (l_oP.f_Type() != ePlayType::eSEQUENCE_CLICK) { m_bRing = false; m_iRing = -1; }
    const glm::vec2 l_v2M = l_oF.m_v2Middle;
    switch (l_oP.f_Type()) {
        case ePlayType::eTRACK: return false;   // its own button (the point track)
        case ePlayType::ePULL_RELEASE: f_Bow(l_oF, l_oE, l_oP, l_fnPointer); return true;
        case ePlayType::eSEQUENCE_CLICK: f_Spots(l_oE, l_oP, l_fnPointer); return true;
        case ePlayType::eSPIN_CIRCLE: f_Spin(l_oF, l_oP, l_fnPointer); return true;
        case ePlayType::eSWIPE_WAY:
        case ePlayType::eSWIPE_GESTURE:
        case ePlayType::eSWIPE_RECALL:
        case ePlayType::eSWIPE_CHAIN: {
            if (l_oE.m_bWay) f_Swipe(l_v2M, l_oE.m_v2Way, l_fnPointer);
            const int l_iCue = f_IsCueTrackSwipe(l_oP.f_Type()) ? l_oP.f_Cues().f_Index() : l_oP.f_Index();
            if (!l_oE.m_bConfirm || l_iCue < 0 || l_iCue >= l_oP.f_Points()) return true;
            std::vector<glm::vec2> l_vPts = f_ShapeCorners(l_oP.f_CueKind(l_iCue));   // (a way has none: its direction is asked for)
            for (glm::vec2& l_v2P : l_vPts) l_v2P = l_v2M + (l_v2P - 0.5f) * g_fShape;
            f_Stroke(l_vPts, l_fnPointer);
            return true;
        }
        case ePlayType::eDRAW_SHAPE: {
            const std::vector<glm::vec2>& l_vC = l_oP.f_Trace().f_Points();
            const size_t l_nNext = (size_t)l_oP.f_Trace().f_Reached();
            if (!l_oE.m_bConfirm || l_nNext >= l_vC.size()) return true;
            l_fnPointer(0, l_vC[l_nNext].x, l_vC[l_nNext].y);
            l_fnPointer(2, l_vC[l_nNext].x, l_vC[l_nNext].y);
            return true;
        }
        case ePlayType::eHINT_BAR:   // a way, or confirm for a click
            if (l_oE.m_bWay) f_Swipe(l_v2M, l_oE.m_v2Way, l_fnPointer);
            else if (l_oE.m_bConfirm) { l_fnPointer(0, l_v2M.x, l_v2M.y); l_fnPointer(2, l_v2M.x, l_v2M.y); }
            return true;
        case ePlayType::eMASH:
        case ePlayType::eFREE_TAP:
            if (l_oE.m_bConfirm) { l_fnPointer(0, l_v2M.x, l_v2M.y); l_fnPointer(2, l_v2M.x, l_v2M.y); }
            return true;
        case ePlayType::eFREE_SWIPE:
        case ePlayType::eFREE_SHOT:
            if (l_oE.m_bWay) f_Swipe(l_v2M, l_oE.m_v2Way, l_fnPointer);
            else if (l_oE.m_bConfirm) f_Swipe(l_v2M, glm::ivec2(1, 0), l_fnPointer);
            return true;
    }
    return false;
}

// Held: pulled, the aim a little off the target; the directions (or the stick) bring it there. The long bow's line grows by
// itself and only needs steering.
void cKeyFinger::f_Bow(const sKeyFingerFrame& l_oF, const sPress& l_oE, const cTouchPlay& l_oP, const tPointer& l_fnPointer) {
    const glm::vec2 l_v2T(l_oP.f_Target().m_fX, l_oP.f_Target().m_fY);
    if (l_oE.m_bConfirm) {
        m_bDown = true;
        m_v2From = l_oP.f_GrowMode() ? l_oP.f_BowOrigin() : l_v2T + glm::vec2(0.0f, g_fPullBack);
        const float l_fA = (float)(l_oP.f_Index() * 2 + 1) * 2.1f;   // another side each arrow
        m_v2Steer = l_oP.f_GrowMode() ? glm::vec2(0.0f) : glm::vec2(std::cos(l_fA), std::sin(l_fA)) * g_fOff;
        l_fnPointer(0, m_v2From.x, m_v2From.y);
    }
    if (!m_bDown) return;
    glm::vec2 l_v2Way = glm::vec2(l_oF.m_v2Dir);
    if (glm::length(l_oF.m_v2Stick) > 0.2f) l_v2Way = l_oF.m_v2Stick;
    else if (glm::length(l_v2Way) > 1.0f) l_v2Way = glm::normalize(l_v2Way);
    m_v2Steer += l_v2Way * (g_fSteer * (float)l_oF.m_iDtMs);
    // a slingshot: the finger goes the other way
    m_v2At = l_oP.f_GrowMode() ? m_v2From - m_v2Steer * 0.35f : m_v2From - (l_v2T + m_v2Steer - m_v2From) / g_fPull;
    if (l_oE.m_bLetGo) m_bDown = false;
    l_fnPointer(l_oE.m_bLetGo ? 2 : 1, m_v2At.x, m_v2At.y);
    if (!l_oP.f_Aiming()) m_bDown = false;   // (held to the end: the arrow went by itself)
}

void cKeyFinger::f_Spots(const sPress& l_oE, const cTouchPlay& l_oP, const tPointer& l_fnPointer) {
    m_bRing = l_oP.f_CirclePhase() == cTouchPlay::eCirclePhase::Tap;
    if (!m_bRing) { m_iRing = -1; return; }
    const std::vector<cTouchPlay::sCircle>& l_vC = l_oP.f_Circles();
    const int l_iShown = std::min((int)l_vC.size(), l_oP.f_CirclesShown());
    auto l_fnOpen = [&](int l_iK) { return l_iK >= 0 && l_iK < l_iShown && l_vC[(size_t)l_iK].m_iState == 0; };
    auto l_fnNearest = [&](const glm::vec2& l_v2From, const glm::ivec2& l_v2Way) {
        int l_iBest = -1;
        float l_fBest = 1e9f;
        for (int l_iK = 0; l_iK < l_iShown; l_iK++) {
            if (!l_fnOpen(l_iK) || l_iK == m_iRing) continue;
            const glm::vec2 l_v2D = glm::vec2(l_vC[(size_t)l_iK].m_fX, l_vC[(size_t)l_iK].m_fY) - l_v2From;
            const float l_fFar = glm::length(l_v2D);
            float l_fScore = l_fFar;
            if (l_v2Way.x != 0 || l_v2Way.y != 0) {   // in that direction: how far aside counts double
                const float l_fCos = l_fFar > 0.01f ? glm::dot(l_v2D / l_fFar, glm::normalize(glm::vec2(l_v2Way))) : -1.0f;
                if (l_fCos < 0.35f) continue;
                l_fScore = l_fFar * (3.0f - 2.0f * l_fCos);
            }
            if (l_fScore < l_fBest) { l_fBest = l_fScore; l_iBest = l_iK; }
        }
        return l_iBest;
    };
    if (l_iShown == 0) { m_bRing = false; return; }
    if (m_iRing < 0) {   // it starts in the middle of them, not on the first: the order is for the player to know
        glm::vec2 l_v2Sum(0.0f);
        for (int l_iK = 0; l_iK < l_iShown; l_iK++) l_v2Sum += glm::vec2(l_vC[(size_t)l_iK].m_fX, l_vC[(size_t)l_iK].m_fY);
        m_iRing = l_fnNearest(l_v2Sum / (float)l_iShown, glm::ivec2(0));
    } else if (l_oE.m_bWay) {
        const int l_iNext = l_fnNearest(m_v2Ring, l_oE.m_v2Way);
        if (l_iNext >= 0) m_iRing = l_iNext;
    }
    if (l_fnOpen(m_iRing)) m_v2Ring = glm::vec2(l_vC[(size_t)m_iRing].m_fX, l_vC[(size_t)m_iRing].m_fY);
    else if (m_iRing < 0) { m_bRing = false; return; }   // (one taken: the ring stays where it was until a direction)
    if (l_oE.m_bConfirm && l_fnOpen(m_iRing)) { l_fnPointer(0, m_v2Ring.x, m_v2Ring.y); l_fnPointer(2, m_v2Ring.x, m_v2Ring.y); }
}

// The stick's angle is the finger's; the directions one after another pull it round the shorter way
void cKeyFinger::f_Spin(const sKeyFingerFrame& l_oF, const cTouchPlay& l_oP, const tPointer& l_fnPointer) {
    const bool l_bStick = glm::length(l_oF.m_v2Stick) > g_fStickOn, l_bDir = l_oF.m_v2Dir.x != 0 || l_oF.m_v2Dir.y != 0;
    if (!l_bStick && !l_bDir) {
        if (m_bDown) l_fnPointer(2, m_v2At.x, m_v2At.y);
        m_bDown = false;
        return;
    }
    const glm::vec2 l_v2W = l_bStick ? l_oF.m_v2Stick : glm::vec2(l_oF.m_v2Dir);
    const float l_fWant = std::atan2(l_v2W.y, l_v2W.x);
    if (l_bStick || !m_bDown) m_fAngle = l_fWant;
    else {
        const float l_fD = std::remainder(l_fWant - m_fAngle, 2.0f * g_fPi), l_fMost = g_fTurnPerMs * (float)l_oF.m_iDtMs;
        m_fAngle += std::clamp(l_fD, -l_fMost, l_fMost);
    }
    m_v2At = l_oP.f_SpinCentre() + glm::vec2(std::cos(m_fAngle), std::sin(m_fAngle)) * l_oP.f_SpinRadius();
    l_fnPointer(m_bDown ? 1 : 0, m_v2At.x, m_v2At.y);
    m_bDown = true;
}

}  // namespace toms
