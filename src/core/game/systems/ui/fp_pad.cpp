// fp_pad.cpp -- the first-person view's arrows on the screen (fp_pad.h; docs/gameplay/29 §1)
#include "fp_pad.h"

#include "field_keys.h"   // toms::field
#include "game_names.h"   // toms::walk_action

#include <json.hpp>
#include <algorithm>

namespace toms {

void cFpPad::f_LoadLook(const nlohmann::json& l_jPad) {
    m_oLook = sFpPadLook{};
    if (!l_jPad.is_object()) return;
    m_oLook.m_fSize = std::max(m_fMinSize, l_jPad.value(field::g_pszSize, m_oLook.m_fSize));
    m_oLook.m_fPhoneSize = std::max(m_fMinSize, l_jPad.value(field::g_pszPhoneSize, m_oLook.m_fPhoneSize));
}

std::vector<sFpPadButton> cFpPad::f_Buttons(const sFpPadScreen& l_oScr) const {
    std::vector<sFpPadButton> l_vOut;
    if (l_oScr.m_fWidth <= 0.0f || l_oScr.m_fHeight <= 0.0f) return l_vOut;
    const float l_fS = l_oScr.m_bPhone ? m_oLook.m_fPhoneSize : m_oLook.m_fSize;
    const float l_fGap = l_fS * 0.12f;
    // a cross at the bottom right, its middle a little over two buttons in from the edges (clear of the footer line)
    const float l_fCx = l_oScr.m_fWidth - l_fS * 2.2f, l_fCy = l_oScr.m_fHeight - l_fS * 2.6f;
    l_vOut.push_back({l_fCx - l_fS * 0.5f, l_fCy - l_fS * 1.5f - l_fGap, l_fS, 0, -1, 0, walk_action::g_pszForward});
    l_vOut.push_back({l_fCx - l_fS * 0.5f, l_fCy + l_fS * 0.5f + l_fGap, l_fS, 0, 1, 0, walk_action::g_pszBack});
    l_vOut.push_back({l_fCx - l_fS * 1.5f - l_fGap, l_fCy - l_fS * 0.5f, l_fS, -1, 0, 0, walk_action::g_pszLeft});    // a step aside
    l_vOut.push_back({l_fCx + l_fS * 0.5f + l_fGap, l_fCy - l_fS * 0.5f, l_fS, 1, 0, 0, walk_action::g_pszRight});
    if (!l_oScr.m_bTurns) return l_vOut;
    // the two turns in the cross's top corners, beside forward (as Q and E sit beside W)
    l_vOut.push_back({l_fCx - l_fS * 1.5f - l_fGap, l_fCy - l_fS * 1.5f - l_fGap, l_fS, 0, 0, -1, walk_action::g_pszTurnLeft});
    l_vOut.push_back({l_fCx + l_fS * 0.5f + l_fGap, l_fCy - l_fS * 1.5f - l_fGap, l_fS, 0, 0, 1, walk_action::g_pszTurnRight});
    return l_vOut;
}

bool cFpPad::f_Press(const sFpPadScreen& l_oScr, float l_fPx, float l_fPy) {
    const std::vector<sFpPadButton> l_vB = f_Buttons(l_oScr);
    for (size_t l_nI = 0; l_nI < l_vB.size(); l_nI++) {
        const sFpPadButton& l_oB = l_vB[l_nI];
        if (l_fPx < l_oB.m_fX || l_fPy < l_oB.m_fY || l_fPx > l_oB.m_fX + l_oB.m_fS || l_fPy > l_oB.m_fY + l_oB.m_fS) continue;
        m_iLit = (int)l_nI;
        m_iLitMs = cFpPad::m_iLightMs;
        if (l_oB.m_iTurn != 0) {   // a turn: one quarter a press
            if (m_fnTurn) m_fnTurn(l_oB.m_iTurn);
        } else {                   // a step: at once, then again and again while held, as a held key (f_HeldDir)
            m_iHeld = (int)l_nI;
            m_iHeldDx = l_oB.m_iDx;
            m_iHeldDy = l_oB.m_iDy;
            if (m_fnStep) m_fnStep(l_oB.m_iDx, l_oB.m_iDy);
        }
        return true;
    }
    return false;
}

void cFpPad::f_HeldDir(int& l_iDx, int& l_iDy) const {
    l_iDx = l_iDy = 0;
    if (m_iHeld < 0) return;
    l_iDx = m_iHeldDx;
    l_iDy = m_iHeldDy;
}

void cFpPad::f_LightAction(const sFpPadScreen& l_oScr, const std::string& l_strAction) {
    const std::vector<sFpPadButton> l_vB = f_Buttons(l_oScr);
    for (size_t l_nI = 0; l_nI < l_vB.size(); l_nI++)
        if (l_strAction == l_vB[l_nI].m_pszAction) { m_iLit = (int)l_nI; m_iLitMs = cFpPad::m_iLightMs; }
}

void cFpPad::f_Update(int l_iDtMs) {
    if (m_iLitMs > 0) m_iLitMs = std::max(0, m_iLitMs - l_iDtMs);
}

// Each arrow: a dark plate with cut corners, its arrow head in light bars (as the stair badge's); the one pressed last
// lit gold a moment. A step's arrow has a straight shaft, a turn's a tail curling down (its plate a little bluer).
void cFpPad::f_Build(const sFpPadScreen& l_oScr, std::vector<sQuad>& l_vOut) const {
    auto l_fnSolid = [&](float l_fX, float l_fY, float l_fW, float l_fH, float l_fR, float l_fG, float l_fB, float l_fA) {
        sQuad l_oQ; l_oQ.m_arrRect[0] = l_fX; l_oQ.m_arrRect[1] = l_fY; l_oQ.m_arrRect[2] = l_fW; l_oQ.m_arrRect[3] = l_fH;
        l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1; l_oQ.m_bSolid = true;
        l_oQ.m_arrTint[0] = l_fR; l_oQ.m_arrTint[1] = l_fG; l_oQ.m_arrTint[2] = l_fB; l_oQ.m_arrTint[3] = l_fA;
        l_vOut.push_back(l_oQ);
    };
    const std::vector<sFpPadButton> l_vB = f_Buttons(l_oScr);
    for (size_t l_nI = 0; l_nI < l_vB.size(); l_nI++) {
        const sFpPadButton& l_oB = l_vB[l_nI];
        const bool l_bLit = ((int)l_nI == m_iLit && m_iLitMs > 0) || (int)l_nI == m_iHeld;   // (gold while held)
        const float l_fS = l_oB.m_fS, l_fR = l_fS * 0.12f;
        const float l_fPb = l_oB.m_iTurn != 0 ? 0.16f : 0.09f;   // (a turn's plate bluer: it does not move him)
        l_fnSolid(l_oB.m_fX + l_fR, l_oB.m_fY, l_fS - 2 * l_fR, l_fS, 0.05f, 0.06f, l_fPb, 0.62f);
        l_fnSolid(l_oB.m_fX, l_oB.m_fY + l_fR, l_fR, l_fS - 2 * l_fR, 0.05f, 0.06f, l_fPb, 0.62f);
        l_fnSolid(l_oB.m_fX + l_fS - l_fR, l_oB.m_fY + l_fR, l_fR, l_fS - 2 * l_fR, 0.05f, 0.06f, l_fPb, 0.62f);
        const int l_iHx = l_oB.m_iTurn != 0 ? l_oB.m_iTurn : l_oB.m_iDx;   // the head's way: left / right (a step aside, a turn)
        const float l_fCr = l_bLit ? 1.0f : 0.92f, l_fCg = l_bLit ? 0.82f : 0.92f, l_fCb = l_bLit ? 0.35f : 0.88f, l_fCa = l_bLit ? 1.0f : 0.85f;
        const int l_iBars = 7;
        const float l_fU = l_fS * 0.055f, l_fMid = l_fS * 0.5f;
        for (int l_iK = 0; l_iK < l_iBars; l_iK++) {   // the head: bars narrowing toward its point
            const float l_fLen = l_fS * 0.56f * (1.0f - (float)l_iK / (float)l_iBars);
            const float l_fOff = l_fS * 0.30f + l_fU * (float)l_iK;
            if (l_oB.m_iDy != 0) {
                const float l_fY = l_oB.m_iDy < 0 ? l_oB.m_fY + l_fS - l_fOff - l_fU : l_oB.m_fY + l_fOff;
                l_fnSolid(l_oB.m_fX + l_fMid - l_fLen * 0.5f, l_fY, l_fLen, l_fU, l_fCr, l_fCg, l_fCb, l_fCa);
            } else {
                const float l_fX = l_iHx < 0 ? l_oB.m_fX + l_fS - l_fOff - l_fU : l_oB.m_fX + l_fOff;
                l_fnSolid(l_fX, l_oB.m_fY + l_fMid - l_fLen * 0.5f, l_fU, l_fLen, l_fCr, l_fCg, l_fCb, l_fCa);
            }
        }
        if (l_oB.m_iDy != 0) {   // a step forward / back: a straight shaft behind the head
            const float l_fY = l_oB.m_iDy < 0 ? l_oB.m_fY + l_fS * 0.70f - l_fU : l_oB.m_fY + l_fS * 0.12f;
            l_fnSolid(l_oB.m_fX + l_fMid - l_fU, l_fY, l_fU * 2.0f, l_fS * 0.18f, l_fCr, l_fCg, l_fCb, l_fCa);
        } else if (l_oB.m_iTurn == 0) {   // a step aside: the same, lying
            const float l_fX = l_oB.m_iDx < 0 ? l_oB.m_fX + l_fS * 0.70f - l_fU : l_oB.m_fX + l_fS * 0.12f;
            l_fnSolid(l_fX, l_oB.m_fY + l_fMid - l_fU, l_fS * 0.18f, l_fU * 2.0f, l_fCr, l_fCg, l_fCb, l_fCa);
        } else {                 // a turn: a tail curling down behind the head
            const float l_fSide = l_iHx < 0 ? 1.0f : -1.0f;
            const float l_fX0 = l_iHx < 0 ? l_oB.m_fX + l_fS * 0.70f : l_oB.m_fX + l_fS * 0.30f - l_fU * 2.0f;
            l_fnSolid(l_fX0, l_oB.m_fY + l_fMid - l_fU, l_fU * 2.0f, l_fU * 2.0f, l_fCr, l_fCg, l_fCb, l_fCa);
            l_fnSolid(l_fX0 + l_fSide * l_fU * 1.5f, l_oB.m_fY + l_fMid + l_fU, l_fU * 2.0f, l_fU * 2.0f, l_fCr, l_fCg, l_fCb, l_fCa);
            l_fnSolid(l_fX0 + l_fSide * l_fU * 2.5f, l_oB.m_fY + l_fMid + l_fU * 3.0f, l_fU * 2.0f, l_fU * 2.5f, l_fCr, l_fCg, l_fCb, l_fCa);
        }
    }
}

void cFpPad::f_Draw(cIRenderer* l_pRen, const sFpPadScreen& l_oScr) {
    if (!l_pRen) return;
    m_vQuads.clear();
    f_Build(l_oScr, m_vQuads);
    for (const sQuad& l_oQ : m_vQuads) l_pRen->f_DrawSprite(l_oQ);
}

}  // namespace toms
