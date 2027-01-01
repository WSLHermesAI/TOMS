// dodge_game_ui.cpp -- part of cDodgeGame (dodge_game.h): its marks on the battle's screen (battle.rcss .tp).
#include "dodge_game.h"

#include "dodge_names.h"
#include "text_keys.h"
#include "ui_names.h"
#include "ui_state.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace toms {
namespace {
struct sMarks {
    std::vector<sUiTouchItem>& m_vOut;
    void f_Add(const char* l_pszCls, glm::vec2 l_v2At, float l_fW, float l_fH, float l_fRot = 0.0f, float l_fRadius = 0.0f, float l_fOpacity = 1.0f, std::string l_strText = {}) {
        m_vOut.push_back({l_pszCls, l_v2At.x - l_fW * 0.5f, l_v2At.y - l_fH * 0.5f, l_fW, l_fH, l_fRot, l_fRadius, l_fOpacity, std::move(l_strText)});
    }
    void f_Line(const char* l_pszCls, glm::vec2 l_v2A, glm::vec2 l_v2C, float l_fThick) {
        const glm::vec2 l_v2D = l_v2C - l_v2A;
        const float l_fLen = glm::length(l_v2D);
        if (l_fLen >= 2.0f) f_Add(l_pszCls, (l_v2A + l_v2C) * 0.5f, l_fLen + l_fThick * 0.5f, l_fThick, std::atan2(l_v2D.y, l_v2D.x) * 57.29578f, l_fThick * 0.5f);
    }
    void f_Dots(glm::vec2 l_v2At, int l_iN, int l_iDone) {
        for (int l_iK = 0; l_iK < l_iN; l_iK++)
            f_Add(l_iK < l_iDone ? ui::g_pszMomentDotNow : ui::g_pszMomentDot, {l_v2At.x + ((float)l_iK - (float)(l_iN - 1) * 0.5f) * 34.0f, l_v2At.y}, 34, 34);
    }
};
constexpr int g_iPulseMs = 140;   // a mark jumps with each answer
}  // namespace

void cDodgeGame::f_BuildUi(const sDodgeUiFrame& l_oF, sUiBattle& l_oB) const {
    if (!f_On()) return;
    sMarks l_oM{l_oB.m_vTouch};
    auto l_fnTr = [&](const char* l_pszKey) { return l_oF.m_fnTr ? l_oF.m_fnTr(l_pszKey) : std::string(l_pszKey); };
    const float l_fW = m_v2Screen.x, l_fH = m_v2Screen.y, l_fWide = std::min(560.0f, l_fW - 24.0f);
    const glm::vec2 l_v2Top(l_fW * 0.5f, l_fH * 0.19f);
    const eDodgeKind l_eK = m_oDef.m_eKind;
    const bool l_bOver = m_ePhase == eDodgePhase::Result;
    const float l_fPulse = m_iTapMs < g_iPulseMs ? 1.0f - (float)m_iTapMs / (float)g_iPulseMs : 0.0f;
    if (l_bOver) {
        const bool l_bWon = m_fShare <= 0.0f;
        l_oM.f_Add(l_bWon ? ui::g_pszMomentTextGood : ui::g_pszMomentTextBad, l_v2Top, l_fWide, 48, 0.0f, 0.0f, 1.0f,
                   l_fnTr(l_bWon ? BATTLE_TEXT::g_pszDodgeWon : m_fShare < 0.95f ? BATTLE_TEXT::g_pszDodgePart : BATTLE_TEXT::g_pszDodgeLost));
    } else {
        const char* l_pszWord = l_eK == eDodgeKind::Mash ? BATTLE_TEXT::g_pszDodgeMash : l_eK == eDodgeKind::Draw ? BATTLE_TEXT::g_pszDodgeDraw
                              : m_iWave > 0 ? (m_iWave + 1 >= m_oDef.m_iWaves ? BATTLE_TEXT::g_pszDodgeHideLast : m_iHits < m_iWave ? BATTLE_TEXT::g_pszDodgeHideNext : BATTLE_TEXT::g_pszDodgeHideHit) : BATTLE_TEXT::g_pszDodgeHide;
        const float l_fLeft = f_TimeLeft();
        l_oM.f_Add(ui::g_pszDodgeText, l_v2Top, l_fWide, 48, 0.0f, 10.0f, 1.0f, l_fnTr(l_pszWord));
        l_oM.f_Add(ui::g_pszMomentTimeBack, {l_v2Top.x, l_v2Top.y + 36.0f}, 332, 16, 0.0f, 8.0f);
        l_oM.f_Add(l_fLeft < 0.3f ? ui::g_pszMomentTimeNow : ui::g_pszMomentTime, {l_v2Top.x, l_v2Top.y + 36.0f}, std::max(1.0f, 324.0f * l_fLeft), 9, 0.0f, 4.5f);
    }
    if (l_eK == eDodgeKind::Mash) {   // the shield grows with every tap
        const glm::vec2 l_v2At(l_fW * 0.5f, l_fH * 0.60f);
        const float l_fSize = (110.0f + 130.0f * f_Progress()) * (1.0f + 0.10f * l_fPulse);
        l_oM.f_Add(f_Progress() >= 1.0f ? ui::g_pszMomentRingGood : ui::g_pszMomentRing, l_v2At, l_fSize * 1.45f, l_fSize * 1.45f, (float)m_iTaps * 9.0f, 0.0f, 0.55f + 0.45f * l_fPulse);
        l_oM.f_Add(ui::g_pszMomentShield, l_v2At, l_fSize, l_fSize, 0.0f, 0.0f, 0.55f + 0.45f * f_Progress());
        l_oM.f_Add(ui::g_pszDodgeCount, {l_v2At.x, l_v2At.y + 6.0f}, 220, 56, 0.0f, 0.0f, 1.0f, std::to_string(m_iTaps) + " / " + std::to_string(m_oDef.m_iTaps));
        if (!l_bOver && m_iTaps < 4) {   // the hand shows it until he taps
            const float l_fBeat = std::fabs(std::sin((float)m_iTotalMs * 0.018f));
            l_oM.f_Add(ui::g_pszDodgeHand, {l_v2At.x + 96.0f, l_v2At.y + 96.0f + 16.0f * l_fBeat}, 72, 72);
        }
    } else if (l_eK == eDodgeKind::Draw) {
        if (m_oDef.m_vShapes.size() > 1) l_oM.f_Dots({l_v2Top.x, l_v2Top.y + 66.0f}, (int)m_oDef.m_vShapes.size(), (int)m_nShape);
        const std::vector<glm::vec2>& l_vP = m_oTrace.f_Points();
        const int l_iReached = m_oTrace.f_Reached();
        for (size_t l_nI = 1; l_nI < l_vP.size(); l_nI++) l_oM.f_Line(ui::g_pszMomentShapeEdge, l_vP[l_nI - 1], l_vP[l_nI], 19);
        for (size_t l_nI = 1; l_nI < l_vP.size(); l_nI++) l_oM.f_Line((int)l_nI < l_iReached ? ui::g_pszDodgeLineDone : ui::g_pszMomentShapeLine, l_vP[l_nI - 1], l_vP[l_nI], 9);
        const bool l_bClosed = l_vP.size() > 2 && glm::length(l_vP.front() - l_vP.back()) < 1.0f;
        const size_t l_nMarks = l_vP.size() - (l_bClosed ? 1u : 0u);
        for (size_t l_nI = 0; l_nI < l_nMarks; l_nI++) {   // its corners in their order; the last line goes home to the first
            const bool l_bHome = l_nI == 0 && l_bClosed && l_iReached == (int)l_vP.size() - 1;
            const bool l_bNext = (int)l_nI == l_iReached || l_bHome;
            const float l_fS = l_bNext ? 58.0f + 8.0f * std::sin((float)m_iTotalMs * 0.012f) : 50.0f;
            l_oM.f_Add(l_bNext ? ui::g_pszDodgeNumberNext : (int)l_nI < l_iReached ? ui::g_pszDodgeNumberDone : ui::g_pszDodgeNumber, l_vP[l_nI], l_fS, l_fS, 0.0f, l_fS * 0.5f, 1.0f, std::to_string(l_nI + 1));
        }
        if (!l_bOver && l_iReached < (int)l_vP.size()) {   // a light runs along the next line
            const size_t l_nTo = (size_t)std::max(1, l_iReached);
            l_oM.f_Add(ui::g_pszMomentDotNow, glm::mix(l_vP[l_nTo - 1], l_vP[l_nTo], std::fmod((float)m_iTotalMs / 800.0f, 1.0f)), 34, 34);
        }
        const std::vector<glm::vec2> l_vLine = f_ThinStroke(m_vStroke);
        for (size_t l_nI = 1; l_nI < l_vLine.size(); l_nI++) l_oM.f_Line(ui::g_pszSwipe, l_vLine[l_nI - 1], l_vLine[l_nI], 8);
    } else if (l_eK == eDodgeKind::Hide && !l_bOver) {
        l_oM.f_Dots({l_v2Top.x, l_v2Top.y + 66.0f}, m_oDef.m_iWaves, m_iWave);
        const int l_iHere = f_RockAt(m_fHeroX);
        const float l_fBob = 8.0f * std::sin((float)m_iTotalMs * 0.010f);
        for (size_t l_nI = 0; l_nI < l_oF.m_vRocks.size() && l_nI < m_vRocks.size(); l_nI++) {   // an arrow over each rock that still stands; a shield on his
            if (m_vRocks[l_nI].m_bBroken) continue;
            const glm::vec2 l_v2At = l_oF.m_vRocks[l_nI];
            if ((int)l_nI == l_iHere) l_oM.f_Add(ui::g_pszMomentShield, {l_v2At.x, l_v2At.y - 40.0f}, 72, 72);
            else l_oM.f_Add(ui::g_pszMomentWay, {l_v2At.x, l_v2At.y - 40.0f + l_fBob}, 64, 64, 90.0f);
        }
    }
}

}  // namespace toms
