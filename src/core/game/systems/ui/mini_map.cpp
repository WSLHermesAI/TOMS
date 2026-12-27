// mini_map.cpp -- see mini_map.h.
#include "mini_map.h"

#include "field_keys.h"   // toms::field
#include "game_names.h"   // toms::key_prefix
#include "door_gate.h"
#include "map_icons.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>

namespace toms {

namespace {

// a square of one colour (linear, as every sprite's tint: the renderer makes it right for the screen)
sQuad f_SolidQuad(float l_fX, float l_fY, float l_fW, float l_fH, float l_fR, float l_fG, float l_fB, float l_fAlpha) {
    sQuad l_oQ;
    l_oQ.m_arrRect[0] = l_fX; l_oQ.m_arrRect[1] = l_fY; l_oQ.m_arrRect[2] = l_fW; l_oQ.m_arrRect[3] = l_fH;
    l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1; l_oQ.m_bSolid = true;
    l_oQ.m_arrTint[0] = l_fR; l_oQ.m_arrTint[1] = l_fG; l_oQ.m_arrTint[2] = l_fB; l_oQ.m_arrTint[3] = l_fAlpha;
    return l_oQ;
}

}  // namespace

void cMiniMap::f_LoadLook(const nlohmann::json& l_jMm) {
    m_oLook = sMiniMapLook{};
    if (l_jMm.is_object()) {
        m_oLook.m_bOn = l_jMm.value(field::g_pszOn, m_oLook.m_bOn);
        m_oLook.m_iRange = std::clamp(l_jMm.value(field::g_pszRadius, m_oLook.m_iRange), m_iRangeMin, m_iSavedRangeMax);
        m_oLook.m_iSplitRange = std::clamp(l_jMm.value(field::g_pszSplitRadius, m_oLook.m_iSplitRange), m_iRangeMin, m_iSavedRangeMax);
        if (const auto l_oIt = l_jMm.find(field::g_pszSplitMargins); l_oIt != l_jMm.end() && l_oIt->is_array() && l_oIt->size() == 2 && (*l_oIt)[0].is_number() && (*l_oIt)[1].is_number()) {
            m_oLook.m_fSplitTop = std::max(0.0f, (*l_oIt)[0].get<float>());
            m_oLook.m_fSplitFoot = std::max(0.0f, (*l_oIt)[1].get<float>());
        }
        m_oLook.m_fSize = std::max(40.0f, l_jMm.value(field::g_pszSize, m_oLook.m_fSize));
        m_oLook.m_fX = l_jMm.value(field::g_pszX, m_oLook.m_fX);
        m_oLook.m_fY = l_jMm.value(field::g_pszY, m_oLook.m_fY);
        m_oLook.m_fAlpha = std::clamp(l_jMm.value(field::g_pszAlpha, m_oLook.m_fAlpha), 0.0f, 1.0f);
        m_oLook.m_bUnseen = l_jMm.value(field::g_pszUnseen, m_oLook.m_bUnseen);
        m_oLook.m_fMinIcon = std::clamp(l_jMm.value(field::g_pszMinIcon, m_oLook.m_fMinIcon), 4.0f, 60.0f);
        const nlohmann::json l_jC = l_jMm.value(field::g_pszWalkedColor, nlohmann::json());
        if (l_jC.is_array() && l_jC.size() >= 3 && l_jC[0].is_number() && l_jC[1].is_number() && l_jC[2].is_number())
            m_oLook.m_v3Walked = glm::vec3(l_jC[0].get<float>(), l_jC[1].get<float>(), l_jC[2].get<float>());
    }
    f_ResetToLook();
}

nlohmann::json cMiniMap::f_SavedJson() const {
    return {{field::g_pszOn, m_bOn}, {field::g_pszRadius, m_iRange}, {field::g_pszSplit, m_bSplit}, {field::g_pszSplitRadius, m_iSplitRange}};
}

void cMiniMap::f_ApplySaved(const nlohmann::json& l_jSaved) {
    if (!l_jSaved.is_object()) return;
    m_bOn = l_jSaved.value(field::g_pszOn, m_bOn);
    m_iRange = std::clamp(l_jSaved.value(field::g_pszRadius, m_iRange), m_iRangeMin, m_iSavedRangeMax);
    m_bSplit = l_jSaved.value(field::g_pszSplit, m_bSplit);
    m_iSplitRange = std::clamp(l_jSaved.value(field::g_pszSplitRadius, m_iSplitRange), m_iRangeMin, m_iSavedRangeMax);
}

void cMiniMap::f_SetRange(int l_iRange) {
    (f_Split() ? m_iSplitRange : m_iRange) = std::clamp(l_iRange, m_iRangeMin, m_iRangeMax);
}

// ---- the split screen ----

namespace {
constexpr float g_fSplitButton = 52.0f, g_fSplitGap = 9.0f, g_fSplitEdge = 16.0f, g_fCameraWidth = 78.0f;   // (a finger's size)
}

void cMiniMap::f_SetSplit(bool l_bOn) {
    m_bSplit = l_bOn;
    if (l_bOn) m_bOn = true;
}

void cMiniMap::f_ToggleSplit() {
    f_SetSplit(!(m_bOn && m_bSplit));
    if (m_fnToggled) m_fnToggled(m_bOn);
}

glm::vec4 cMiniMap::f_GameArea() const {
    if (!f_Split()) return glm::vec4(0.0f, 0.0f, m_v2Screen);
    if (f_Tall()) return glm::vec4(0.0f, m_v2Screen.y * 0.5f, m_v2Screen.x, m_v2Screen.y * 0.5f);
    return glm::vec4(m_v2Screen.x * 0.5f, 0.0f, m_v2Screen.x * 0.5f, m_v2Screen.y);
}

glm::vec2 cMiniMap::f_LensShift() const {
    if (!f_Split()) return glm::vec2(0.0f);
    return f_Tall() ? glm::vec2(0.0f, -0.5f) : glm::vec2(0.5f, 0.0f);
}

glm::vec2 cMiniMap::f_BesideAt() const {
    const std::vector<sButton> l_vB = f_Buttons();
    return glm::vec2(l_vB[0].m_fX + l_vB[0].m_fS + 12.0f, l_vB[0].m_fY + (l_vB[0].m_fS - 32.0f) * 0.5f);
}

cMiniMap::sArea cMiniMap::f_Area() const {
    if (!f_Split()) {
        const int l_iR = std::clamp(m_iRange, m_iRangeMin, m_iSavedRangeMax);
        return {m_oLook.m_fX, m_oLook.m_fY, m_oLook.m_fSize, m_oLook.m_fSize, m_oLook.m_fSize / (float)(2 * l_iR + 1), l_iR, l_iR};
    }
    const float l_fHalfW = f_Tall() ? m_v2Screen.x : m_v2Screen.x * 0.5f, l_fHalfH = f_Tall() ? m_v2Screen.y * 0.5f : m_v2Screen.y;
    const float l_fFoot = g_fSplitButton + 2.0f * g_fSplitGap + (f_Tall() ? 0.0f : m_oLook.m_fSplitFoot);
    sArea l_oA{g_fSplitEdge, m_oLook.m_fSplitTop, std::max(60.0f, l_fHalfW - 2.0f * g_fSplitEdge), std::max(60.0f, l_fHalfH - m_oLook.m_fSplitTop - l_fFoot), 0.0f, 0, 0};
    l_oA.m_fCell = std::min(l_oA.m_fW, l_oA.m_fH) / (float)(2 * std::clamp(m_iSplitRange, m_iRangeMin, m_iSavedRangeMax) + 1);
    l_oA.m_iAcross = (int)std::floor((l_oA.m_fW / l_oA.m_fCell - 1.0f) * 0.5f + 0.001f);   // (whole tiles, the longer way more of them)
    l_oA.m_iDown = (int)std::floor((l_oA.m_fH / l_oA.m_fCell - 1.0f) * 0.5f + 0.001f);
    return l_oA;
}

glm::ivec2 cMiniMap::f_TileAt(float l_fPx, float l_fPy) const {
    const sArea l_oA = f_Area();
    const float l_fU = (l_fPx - l_oA.m_fX - 0.5f * l_oA.m_fW) / l_oA.m_fCell, l_fV = (l_fPy - l_oA.m_fY - 0.5f * l_oA.m_fH) / l_oA.m_fCell;
    const float l_fCos = std::cos(glm::radians(m_fYawAt)), l_fSin = std::sin(glm::radians(m_fYawAt));   // (turned back)
    return m_v2HeroAt + glm::ivec2((int)std::lround(l_fU * l_fCos - l_fV * l_fSin), (int)std::lround(l_fV * l_fCos + l_fU * l_fSin));
}

std::vector<cMiniMap::sButton> cMiniMap::f_Buttons() const {
    if (f_Split()) {   // a row under the map: back to the small map at the left end, - then + at the right end
        const sArea l_oA = f_Area();
        const float l_fY = l_oA.m_fY + l_oA.m_fH + g_fSplitGap, l_fRight = l_oA.m_fX + l_oA.m_fW;
        return {{l_oA.m_fX, l_fY, g_fSplitButton, m_iStepSplit},
                {l_fRight - 2.0f * g_fSplitButton - g_fSplitGap, l_fY, g_fSplitButton, -1},
                {l_fRight - g_fSplitButton, l_fY, g_fSplitButton, 1}};
    }
    // squares under the map: its on / off at the left end (in the same place while off), - then + at the right end
    const float l_fS = std::max(24.0f, m_oLook.m_fSize * 0.16f), l_fGap = 6.0f;
    const float l_fY = m_oLook.m_fY + m_oLook.m_fSize + 3.0f + l_fGap;
    const float l_fRight = m_oLook.m_fX + m_oLook.m_fSize + 3.0f;
    std::vector<sButton> l_vB{{m_oLook.m_fX - 3.0f, l_fY, l_fS, 0}};
    if (m_bOn) {
        l_vB.push_back({l_fRight - 2.0f * l_fS - l_fGap, l_fY, l_fS, -1});
        l_vB.push_back({l_fRight - l_fS, l_fY, l_fS, 1});
        l_vB.push_back({l_fRight + l_fGap, l_fY, l_fS, m_iStepSplit});   // half the screen
    }
    return l_vB;
}

bool cMiniMap::f_Press(float l_fPx, float l_fPy) {
    const std::vector<sButton> l_vB = f_Buttons();
    for (size_t l_nI = 0; l_nI < l_vB.size(); l_nI++) {
        const sButton& l_oB = l_vB[l_nI];
        if (l_fPx < l_oB.m_fX || l_fPy < l_oB.m_fY || l_fPx > l_oB.m_fX + l_oB.m_fS || l_fPy > l_oB.m_fY + l_oB.m_fS) continue;
        m_iLit = (int)l_nI;
        m_iLitMs = 160;
        if (l_oB.m_iStep == 0) {   // on / off
            m_bOn = !m_bOn;
            if (m_fnToggled) m_fnToggled(m_bOn);
            return true;
        }
        if (l_oB.m_iStep == m_iStepSplit) { f_ToggleSplit(); return true; }
        f_SetRange(f_Range() + l_oB.m_iStep);
        if (m_fnRangeChanged) m_fnRangeChanged(f_Range());
        return true;
    }
    if (!m_bOn) return false;
    if (f_Split()) {   // its half is the map's: a tile there is told, the rest of it taken
        const glm::vec4 l_v4G = f_GameArea();
        if (l_fPx >= l_v4G.x && l_fPy >= l_v4G.y) return false;
        const sArea l_oA = f_Area();
        if (m_fnTile && l_fPx >= l_oA.m_fX && l_fPy >= l_oA.m_fY && l_fPx <= l_oA.m_fX + l_oA.m_fW && l_fPy <= l_oA.m_fY + l_oA.m_fH) {
            const glm::ivec2 l_v2T = f_TileAt(l_fPx, l_fPy);
            m_fnTile(l_v2T.x, l_v2T.y);
        }
        return true;
    }
    // on the map itself: taken, so a click there does not walk to the floor tile behind it
    const float l_fX0 = m_oLook.m_fX - 3.0f, l_fY0 = m_oLook.m_fY - 3.0f, l_fS = m_oLook.m_fSize + 6.0f;
    return l_fPx >= l_fX0 && l_fPy >= l_fY0 && l_fPx <= l_fX0 + l_fS && l_fPy <= l_fY0 + l_fS;
}

void cMiniMap::f_Update(int l_iDtMs) {
    if (m_iLitMs > 0) m_iLitMs = std::max(0, m_iLitMs - l_iDtMs);
}

void cMiniMap::f_Draw(cIRenderer* l_pRen, const sMiniMapFrame& l_oF) {
    f_Build(l_oF, m_vQuads);
    if (!l_pRen) return;
    for (const sQuad& l_oQ : m_vQuads) l_pRen->f_DrawSprite(l_oQ);
}

void cMiniMap::f_Build(const sMiniMapFrame& l_oF, std::vector<sQuad>& l_vOut) {
    l_vOut.clear();
    m_iMarks = 0;
    m_iQuestMarks = 0;
    m_iUnseenMarks = m_iStairMarks = 0;
    const sStage* l_pSt = l_oF.m_pStage;
    if (!l_pSt || l_pSt->m_iWidth <= 0 || l_pSt->m_iHeight <= 0) return;
    const sStage& l_oSt = *l_pSt;
    const float l_fA = m_oLook.m_fAlpha;
    auto l_fnSolid = [&](float l_fX, float l_fY, float l_fW, float l_fH, float l_fR, float l_fG, float l_fB, float l_fAlpha) {
        l_vOut.push_back(f_SolidQuad(l_fX, l_fY, l_fW, l_fH, l_fR, l_fG, l_fB, l_fAlpha));
    };
    if (!m_bOn) {   // off: only its on / off button
        f_BuildButtons(l_vOut);
        return;
    }
    const int l_iHx = l_oF.m_iHeroX, l_iHy = l_oF.m_iHeroY;
    m_v2HeroAt = glm::ivec2(l_iHx, l_iHy);
    m_fYawAt = l_oF.m_fYaw;
    const sArea l_oArea = f_Area();
    const int l_iRx = l_oArea.m_iAcross, l_iRy = l_oArea.m_iDown;
    const float l_fW = l_oArea.m_fW, l_fH = l_oArea.m_fH, l_fX0 = l_oArea.m_fX, l_fY0 = l_oArea.m_fY;
    const float l_fC = l_oArea.m_fCell;   // a tile's side
    if (f_Split()) {   // its half of the screen, dark, a gold line between the two
        const glm::vec4 l_v4G = f_GameArea();
        const float l_fMw = l_v4G.x > 0.0f ? l_v4G.x : m_v2Screen.x, l_fMh = l_v4G.y > 0.0f ? l_v4G.y : m_v2Screen.y;
        l_fnSolid(0.0f, 0.0f, l_fMw, l_fMh, 0.004f, 0.004f, 0.008f, 1.0f);
        if (f_Tall()) l_fnSolid(0.0f, l_fMh - 3.0f, l_fMw, 3.0f, 0.62f, 0.50f, 0.28f, 1.0f);
        else l_fnSolid(l_fMw - 3.0f, 0.0f, 3.0f, l_fMh, 0.62f, 0.50f, 0.28f, 1.0f);
    }
    // the gold frame: four strips round it (one square under it would show through its see-through dark)
    l_fnSolid(l_fX0 - 3.0f, l_fY0 - 3.0f, l_fW + 6.0f, 3.0f, 0.62f, 0.50f, 0.28f, l_fA);
    l_fnSolid(l_fX0 - 3.0f, l_fY0 + l_fH, l_fW + 6.0f, 3.0f, 0.62f, 0.50f, 0.28f, l_fA);
    l_fnSolid(l_fX0 - 3.0f, l_fY0, 3.0f, l_fH, 0.62f, 0.50f, 0.28f, l_fA);
    l_fnSolid(l_fX0 + l_fW, l_fY0, 3.0f, l_fH, 0.62f, 0.50f, 0.28f, l_fA);
    // (the colours are linear, as the sprites blend: 0.2 reads as about half grey on the screen)
    l_fnSolid(l_fX0, l_fY0, l_fW, l_fH, 0.0f, 0.0f, 0.004f, l_fA);                                // never seen: dark
    const size_t l_nTiles = (size_t)l_oSt.m_iWidth * (size_t)l_oSt.m_iHeight;
    auto l_fnFlag = [&](const std::vector<uint8_t>* l_pV, int l_iX, int l_iY, bool l_bMissing) {
        if (!l_pV || l_pV->size() < l_nTiles) return l_bMissing;
        return (*l_pV)[(size_t)l_iY * (size_t)l_oSt.m_iWidth + (size_t)l_iX] >= 128;
    };
    auto l_fnOnMap = [&](int l_iX, int l_iY) {   // on the map and in the range
        if (l_iX < 0 || l_iY < 0 || l_iX >= l_oSt.m_iWidth || l_iY >= l_oSt.m_iHeight) return false;
        if (l_oF.m_fYaw != 0.0f) {   // turned: its whole square inside the frame
            const float l_fDx = (float)(l_iX - l_iHx), l_fDy = (float)(l_iY - l_iHy), l_fT = glm::radians(l_oF.m_fYaw);
            const float l_fLess = 0.5f - 0.5f * (std::fabs(std::cos(l_fT)) + std::fabs(std::sin(l_fT)));
            return std::fabs(l_fDx * std::cos(l_fT) + l_fDy * std::sin(l_fT)) <= (float)l_iRx + l_fLess && std::fabs(l_fDy * std::cos(l_fT) - l_fDx * std::sin(l_fT)) <= (float)l_iRy + l_fLess;
        }
        return std::abs(l_iX - l_iHx) <= l_iRx && std::abs(l_iY - l_iHy) <= l_iRy;
    };
    auto l_fnIn = [&](int l_iX, int l_iY) { return l_fnOnMap(l_iX, l_iY) && l_fnFlag(l_oF.m_pSeen, l_iX, l_iY, true); };   // ... and seen
    // a tile's square: its top left corner. A turned map (l_oF.m_fYaw): the tile's middle goes round the hero's, the marks
    // stay upright there, and the tile itself is drawn turned (l_fnTile)
    const bool l_bTurned = l_oF.m_fYaw != 0.0f;
    const float l_fCos = std::cos(glm::radians(l_oF.m_fYaw)), l_fSin = std::sin(glm::radians(l_oF.m_fYaw));
    auto l_fnRight = [&](int l_iX, int l_iY) { return (float)(l_iX - l_iHx) * l_fCos + (float)(l_iY - l_iHy) * l_fSin; };   // tiles right of the hero
    auto l_fnDown = [&](int l_iX, int l_iY) { return (float)(l_iY - l_iHy) * l_fCos - (float)(l_iX - l_iHx) * l_fSin; };    // ... below him
    const float l_fMidX = l_fX0 + 0.5f * l_fW, l_fMidY = l_fY0 + 0.5f * l_fH;   // the hero's tile: its middle
    auto l_fnCellX = [&](int l_iX, int l_iY) { return l_fMidX + ((l_bTurned ? l_fnRight(l_iX, l_iY) : (float)(l_iX - l_iHx)) - 0.5f) * l_fC; };
    auto l_fnCellY = [&](int l_iX, int l_iY) { return l_fMidY + ((l_bTurned ? l_fnDown(l_iX, l_iY) : (float)(l_iY - l_iHy)) - 0.5f) * l_fC; };
    auto l_fnTile = [&](int l_iX, int l_iY, float l_fR, float l_fG, float l_fB) {
        const float l_fX = l_fnCellX(l_iX, l_iY), l_fY = l_fnCellY(l_iX, l_iY);
        l_fnSolid(l_fX, l_fY, l_fC, l_fC, l_fR, l_fG, l_fB, l_fA);
        if (!l_bTurned) return;
        sQuad& l_oQ = l_vOut.back();
        l_oQ.m_bHasCorners = true;
        for (int l_iK = 0; l_iK < 4; l_iK++) {   // its corners, about its middle: top left, top right, bottom right, bottom left
            const float l_fU = (l_iK == 1 || l_iK == 2 ? 0.5f : -0.5f) * l_fC, l_fV = (l_iK >= 2 ? 0.5f : -0.5f) * l_fC;
            l_oQ.m_arrCorners[l_iK * 2] = l_fX + 0.5f * l_fC + l_fU * l_fCos + l_fV * l_fSin;
            l_oQ.m_arrCorners[l_iK * 2 + 1] = l_fY + 0.5f * l_fC + l_fV * l_fCos - l_fU * l_fSin;
        }
    };
    // a triangle of bars in a cell (a stair's way, the hero's arrow): way 0 north, 1 east, 2 south, 3 west
    auto l_fnTriangle = [&](float l_fX, float l_fY, int l_iWay, float l_fR, float l_fG, float l_fB) {
        const int l_iBars = 5;
        const float l_fU = l_fC * 0.12f;
        for (int l_iK = 0; l_iK < l_iBars; l_iK++) {
            const float l_fLen = l_fC * 0.7f * (float)(l_iK + 1) / (float)l_iBars, l_fOff = l_fC * 0.2f + l_fU * (float)l_iK;
            if (l_iWay == 0) l_fnSolid(l_fX + (l_fC - l_fLen) * 0.5f, l_fY + l_fOff, l_fLen, l_fU, l_fR, l_fG, l_fB, l_fA);
            else if (l_iWay == 2) l_fnSolid(l_fX + (l_fC - l_fLen) * 0.5f, l_fY + l_fC - l_fOff - l_fU, l_fLen, l_fU, l_fR, l_fG, l_fB, l_fA);
            else if (l_iWay == 3) l_fnSolid(l_fX + l_fOff, l_fY + (l_fC - l_fLen) * 0.5f, l_fU, l_fLen, l_fR, l_fG, l_fB, l_fA);
            else l_fnSolid(l_fX + l_fC - l_fOff - l_fU, l_fY + (l_fC - l_fLen) * 0.5f, l_fU, l_fLen, l_fR, l_fG, l_fB, l_fA);
        }
    };
    const bool l_bUnseen = m_oLook.m_bUnseen && l_oF.m_bShowUnseen;   // (the floor is cleared)
    // the tiles
    const int l_iCorner = (int)std::ceil(std::sqrt((float)(l_iRx * l_iRx + l_iRy * l_iRy)));   // (turned: a corner of the frame may be that far)
    const int l_iAcross = l_bTurned ? l_iCorner : l_iRx, l_iDown = l_bTurned ? l_iCorner : l_iRy;
    for (int l_iY = l_iHy - l_iDown; l_iY <= l_iHy + l_iDown; l_iY++)
        for (int l_iX = l_iHx - l_iAcross; l_iX <= l_iHx + l_iAcross; l_iX++) {
            if (!l_fnIn(l_iX, l_iY)) {   // not seen yet: dimmer, once the whole floor may be seen
                if (l_bUnseen && l_fnOnMap(l_iX, l_iY)) {
                    const bool l_bWall = l_oSt.f_At(l_iX, l_iY) == '#';
                    l_fnTile(l_iX, l_iY, l_bWall ? 0.075f : 0.014f, l_bWall ? 0.07f : 0.014f, l_bWall ? 0.075f : 0.018f);
                }
                continue;
            }
            const char l_cC = l_oSt.f_At(l_iX, l_iY);
            const float l_fX = l_fnCellX(l_iX, l_iY), l_fY = l_fnCellY(l_iX, l_iY);
            if (l_cC == '#') { l_fnTile(l_iX, l_iY, 0.30f, 0.25f, 0.19f); continue; }   // a wall: light stone
            if (l_fnFlag(l_oF.m_pWalked, l_iX, l_iY, false))   // where he has been: green (the owner, 2026-12-02)
                l_fnTile(l_iX, l_iY, m_oLook.m_v3Walked.r, m_oLook.m_v3Walked.g, m_oLook.m_v3Walked.b);
            else l_fnTile(l_iX, l_iY, 0.035f, 0.028f, 0.022f);                        // the ground: dark
            if (f_IsDoorTile(l_cC)) {   // a door: a bar in its key's colour, one for a whole gate (door_gate.h)
                const float l_fDr = l_cC == 'b' ? 0.35f : 0.95f, l_fDg = l_cC == 'y' ? 0.80f : l_cC == 'b' ? 0.55f : 0.30f, l_fDb = l_cC == 'b' ? 1.0f : 0.25f;
                const sDoorGate l_oG = f_DoorGateAt(l_oSt, l_iX, l_iY);
                const int l_iK = l_oG.m_bAlongX ? l_iX - l_oG.m_iX : l_iY - l_oG.m_iY;
                const float l_fFrom = l_iK > 0 ? 0.0f : 0.15f, l_fTo = l_iK < l_oG.m_iLength - 1 ? 1.0f : 0.85f;   // (to its next tile: no gap)
                if (l_oG.m_bAlongX) l_fnSolid(l_fX + l_fC * l_fFrom, l_fY + l_fC * 0.35f, l_fC * (l_fTo - l_fFrom), l_fC * 0.3f, l_fDr, l_fDg, l_fDb, l_fA);
                else l_fnSolid(l_fX + l_fC * 0.35f, l_fY + l_fC * l_fFrom, l_fC * 0.3f, l_fC * (l_fTo - l_fFrom), l_fDr, l_fDg, l_fDb, l_fA);
            }
        }
    // every thing by its kind's picture (map_icons.h), on a dark plate; one still in the fog dimmer, without the plate
    const float l_fI = std::max(l_fC, std::min(m_oLook.m_fMinIcon, l_fW * 0.2f));
    auto l_fnIcon = [&](eMapIcon l_eIcon, float l_fMidX, float l_fMidY, float l_fSide, bool l_bSeen, bool l_bAlert) {   // its middle, kept inside the frame
        const float l_fX = std::clamp(l_fMidX - l_fSide * 0.5f, l_fX0, l_fX0 + l_fW - l_fSide), l_fY = std::clamp(l_fMidY - l_fSide * 0.5f, l_fY0, l_fY0 + l_fH - l_fSide);
        if (l_bSeen) l_fnSolid(l_fX, l_fY, l_fSide, l_fSide, 0.02f, 0.012f, 0.012f, l_fA);
        f_AddMapIcon(l_vOut, l_eIcon, l_fX + l_fSide * 0.08f, l_fY + l_fSide * 0.08f, l_fSide * 0.84f, l_bSeen ? 1.0f : 0.35f, l_fA, l_bAlert);
    };
    for (size_t l_nE = 0; l_nE < l_oSt.m_vEntities.size(); l_nE++) {
        const sEntity& l_oE = l_oSt.m_vEntities[l_nE];
        if (l_oE.m_bConsumed) continue;
        auto l_fnIs = [&](const char* l_pszPrefix) { return l_oE.m_strKind.rfind(l_pszPrefix, 0) == 0; };
        if (l_oE.m_strKind.substr(0, l_oE.m_strKind.find(':')) == field::g_pszDoor) continue;   // (doors are drawn with the tiles)
        if (l_fnIs(key_prefix::g_pszCage)) continue;   // (a cage's bars: its villager is the mark)
        const int l_iX = l_oE.m_iX + (std::max(1, l_oE.m_oFp.m_iW) - 1) / 2, l_iY = l_oE.m_iY + (std::max(1, l_oE.m_oFp.m_iH) - 1) / 2;
        // a monster whose behaviour says "miniMap": "always" (one carrying treasure, docs/gameplay/31): as if seen
        const bool l_bQuest = l_oF.m_fnQuestTarget && l_oF.m_fnQuestTarget((int)l_nE);
        const bool l_bAlways = l_bQuest || (l_oF.m_fnAlwaysShown && l_oF.m_fnAlwaysShown((int)l_nE));
        if (!l_fnOnMap(l_iX, l_iY)) continue;
        const bool l_bSeen = l_bAlways || l_fnIn(l_iX, l_iY);
        if (!l_bSeen && !l_bUnseen) continue;
        eMapIcon l_eIcon = eMapIcon::Treasure;   // an item, a chest
        if (l_bQuest) l_eIcon = eMapIcon::Quest;
        else if (l_fnIs(key_prefix::g_pszMonster)) l_eIcon = l_oE.m_oFp.m_iW > 1 ? eMapIcon::Boss : eMapIcon::Fight;
        else if (l_fnIs(key_prefix::g_pszNpc)) l_eIcon = eMapIcon::Person;
        else if (l_fnIs(key_prefix::g_pszEventTile)) l_eIcon = eMapIcon::Event;
        else if (l_fnIs(key_prefix::g_pszGate)) l_eIcon = eMapIcon::Lock;
        else if (l_oE.m_strId.rfind(key_prefix::g_pszKeyItem, 0) == 0 || l_oE.m_strKind.substr(0, l_oE.m_strKind.find(':')) == item_type::g_pszKey) l_eIcon = eMapIcon::Key;
        const bool l_bJoin = l_oF.m_fnWouldJoin && l_oF.m_fnWouldJoin((int)l_nE);
        l_fnIcon(l_eIcon, l_fnCellX(l_iX, l_iY) + 0.5f * l_fC, l_fnCellY(l_iX, l_iY) + 0.5f * l_fC, l_fI, l_bSeen, l_bJoin);
        (l_bSeen ? m_iMarks : m_iUnseenMarks)++;
        if (l_bQuest) m_iQuestMarks++;
    }
    // the stairs last and larger, over everything: a staircase and its arrow (a padlock on it while locked). One out of the range
    // lies at the frame, on its side, with a bright edge there
    for (size_t l_nS = 0; l_nS < l_oSt.m_vStairs.size(); l_nS++) {
        const sStairLink& l_oL = l_oSt.m_vStairs[l_nS];
        if (l_oL.m_iX < 0) continue;
        const bool l_bOn = l_fnOnMap(l_oL.m_iX, l_oL.m_iY), l_bSeen = l_fnFlag(l_oF.m_pSeen, l_oL.m_iX, l_oL.m_iY, true);
        if (!l_bSeen && !l_bUnseen) continue;
        const bool l_bLocked = l_oF.m_fnStairLocked && l_oF.m_fnStairLocked((int)l_nS);
        const float l_fMx = l_fnCellX(l_oL.m_iX, l_oL.m_iY) + 0.5f * l_fC, l_fMy = l_fnCellY(l_oL.m_iX, l_oL.m_iY) + 0.5f * l_fC;
        const float l_fSide = std::max(l_fI * 1.4f, 24.0f);
        l_fnIcon(l_oL.m_bUp ? eMapIcon::StairsUp : eMapIcon::StairsDown, l_fMx, l_fMy, l_fSide, true, false);
        if (l_bLocked) {   // its padlock, in the corner
            const float l_fLx = std::clamp(l_fMx - l_fSide * 0.5f, l_fX0, l_fX0 + l_fW - l_fSide), l_fLy = std::clamp(l_fMy - l_fSide * 0.5f, l_fY0, l_fY0 + l_fH - l_fSide);
            l_fnSolid(l_fLx + l_fSide * 0.42f, l_fLy + l_fSide * 0.42f, l_fSide * 0.58f, l_fSide * 0.58f, 0.02f, 0.012f, 0.012f, 1.0f);
            f_AddMapIcon(l_vOut, eMapIcon::Lock, l_fLx + l_fSide * 0.45f, l_fLy + l_fSide * 0.44f, l_fSide * 0.54f, 1.0f, 1.0f);
        }
        m_iStairMarks++;
        if (l_bOn) continue;
        const float l_fR = l_oL.m_bUp ? 1.0f : 0.16f, l_fG = l_oL.m_bUp ? 0.62f : 0.48f, l_fB = l_oL.m_bUp ? 0.10f : 1.0f, l_fThick = 4.0f;
        const float l_fEx = std::clamp(l_fMx - l_fSide * 0.5f, l_fX0, l_fX0 + l_fW - l_fSide), l_fEy = std::clamp(l_fMy - l_fSide * 0.5f, l_fY0, l_fY0 + l_fH - l_fSide);
        if (l_fMx < l_fX0) l_fnSolid(l_fX0 - l_fThick, l_fEy, l_fThick, l_fSide, l_fR, l_fG, l_fB, 1.0f);
        else if (l_fMx > l_fX0 + l_fW) l_fnSolid(l_fX0 + l_fW, l_fEy, l_fThick, l_fSide, l_fR, l_fG, l_fB, 1.0f);
        if (l_fMy < l_fY0) l_fnSolid(l_fEx, l_fY0 - l_fThick, l_fSide, l_fThick, l_fR, l_fG, l_fB, 1.0f);
        else if (l_fMy > l_fY0 + l_fH) l_fnSolid(l_fEx, l_fY0 + l_fH, l_fSide, l_fThick, l_fR, l_fG, l_fB, 1.0f);
    }
    // the hero, in the middle: his way in first person, a dot from above
    const float l_fHx = l_fnCellX(l_iHx, l_iHy), l_fHy = l_fnCellY(l_iHx, l_iHy);
    if (l_oF.m_bFirstPerson) l_fnTriangle(l_fHx, l_fHy, l_oF.m_iFacing, 0.4f, 1.0f, 0.55f);
    else l_fnSolid(l_fHx + l_fC * 0.25f, l_fHy + l_fC * 0.25f, l_fC * 0.5f, l_fC * 0.5f, 0.4f, 1.0f, 0.55f, l_fA);
    f_BuildButtons(l_vOut);
}

void cMiniMap::f_BuildButtons(std::vector<sQuad>& l_vOut) const {
    // each a gold edge and a dark plate; on it a light sign: - a bar, + a cross, on / off a little map (a 3 x 3 grid of
    // squares), dim while the map is off. The one pressed last lit gold a moment.
    const float l_fA = m_oLook.m_fAlpha;
    auto l_fnSolid = [&](float l_fX, float l_fY, float l_fW, float l_fH, float l_fR, float l_fG, float l_fB, float l_fAlpha) {
        l_vOut.push_back(f_SolidQuad(l_fX, l_fY, l_fW, l_fH, l_fR, l_fG, l_fB, l_fAlpha));
    };
    const std::vector<sButton> l_vB = f_Buttons();
    for (size_t l_nI = 0; l_nI < l_vB.size(); l_nI++) {
        const sButton& l_oB = l_vB[l_nI];
        const bool l_bLit = (int)l_nI == m_iLit && m_iLitMs > 0;
        const bool l_bEnd = (l_oB.m_iStep == -1 && f_Range() <= m_iRangeMin) || (l_oB.m_iStep == 1 && f_Range() >= m_iRangeMax);   // nothing more that way
        l_fnSolid(l_oB.m_fX, l_oB.m_fY, l_oB.m_fS, l_oB.m_fS, 0.62f, 0.50f, 0.28f, l_fA);                                  // its gold edge
        l_fnSolid(l_oB.m_fX + 2.0f, l_oB.m_fY + 2.0f, l_oB.m_fS - 4.0f, l_oB.m_fS - 4.0f, 0.01f, 0.01f, 0.015f, l_fA);   // its plate
        const float l_fGr = l_bLit ? 1.0f : 0.85f, l_fGg = l_bLit ? 0.82f : 0.85f, l_fGb = l_bLit ? 0.35f : 0.82f;
        if (l_oB.m_iStep == m_iStepSplit) { f_BuildSign(l_vOut, l_oB, l_bLit); continue; }
        if (l_oB.m_iStep == 0) {   // on / off: a little map
            const float l_fGa = m_bOn ? 1.0f : 0.45f, l_fCell = l_oB.m_fS * 0.17f, l_fStep = l_oB.m_fS * 0.22f;
            const float l_fX0 = l_oB.m_fX + (l_oB.m_fS - (2.0f * l_fStep + l_fCell)) * 0.5f, l_fY0 = l_oB.m_fY + (l_oB.m_fS - (2.0f * l_fStep + l_fCell)) * 0.5f;
            for (int l_iRow = 0; l_iRow < 3; l_iRow++)
                for (int l_iCol = 0; l_iCol < 3; l_iCol++) {
                    const bool l_bHero = l_iRow == 1 && l_iCol == 1 && m_bOn;   // its middle green while on, as the hero
                    l_fnSolid(l_fX0 + (float)l_iCol * l_fStep, l_fY0 + (float)l_iRow * l_fStep, l_fCell, l_fCell,
                              l_bHero ? 0.4f : l_fGr, l_bHero ? 1.0f : l_fGg, l_bHero ? 0.55f : l_fGb, l_fGa);
                }
            continue;
        }
        const float l_fGa = l_bEnd ? 0.3f : 1.0f;
        const float l_fBar = l_oB.m_fS * 0.56f, l_fThick = std::max(2.0f, l_oB.m_fS * 0.14f);
        l_fnSolid(l_oB.m_fX + (l_oB.m_fS - l_fBar) * 0.5f, l_oB.m_fY + (l_oB.m_fS - l_fThick) * 0.5f, l_fBar, l_fThick, l_fGr, l_fGg, l_fGb, l_fGa);
        if (l_oB.m_iStep > 0) l_fnSolid(l_oB.m_fX + (l_oB.m_fS - l_fThick) * 0.5f, l_oB.m_fY + (l_oB.m_fS - l_fBar) * 0.5f, l_fThick, l_fBar, l_fGr, l_fGg, l_fGb, l_fGa);
    }
}

// The split button's picture: a screen in two halves, the map's green (split already: the whole of it light, one screen again)
void cMiniMap::f_BuildSign(std::vector<sQuad>& l_vOut, const sButton& l_oB, bool l_bLit) const {
    const float l_fW = l_oB.m_fS * 0.62f, l_fH = l_oB.m_fS * 0.5f, l_fX = l_oB.m_fX + (l_oB.m_fS - l_fW) * 0.5f, l_fY = l_oB.m_fY + (l_oB.m_fS - l_fH) * 0.5f;
    const glm::vec3 l_v3Light = l_bLit ? glm::vec3(1.0f, 0.82f, 0.35f) : glm::vec3(0.85f, 0.85f, 0.82f), l_v3Map(0.4f, 1.0f, 0.55f);
    l_vOut.push_back(f_SolidQuad(l_fX, l_fY, l_fW, l_fH, l_v3Light.r, l_v3Light.g, l_v3Light.b, 1.0f));
    if (f_Split()) {
        l_vOut.push_back(f_SolidQuad(l_fX + l_fW * 0.1f, l_fY + l_fH * 0.12f, l_fW * 0.34f, l_fH * 0.4f, 0.03f, 0.22f, 0.06f, 1.0f));   // the small map in its corner
        return;
    }
    const float l_fEdge = std::max(1.5f, l_oB.m_fS * 0.05f);
    const bool l_bTall = f_Tall();
    const float l_fHw = l_bTall ? l_fW - 2.0f * l_fEdge : l_fW * 0.5f - 1.5f * l_fEdge, l_fHh = l_bTall ? l_fH * 0.5f - 1.5f * l_fEdge : l_fH - 2.0f * l_fEdge;
    l_vOut.push_back(f_SolidQuad(l_fX + l_fEdge, l_fY + l_fEdge, l_fHw, l_fHh, l_v3Map.r, l_v3Map.g, l_v3Map.b, 1.0f));
    l_vOut.push_back(f_SolidQuad(l_bTall ? l_fX + l_fEdge : l_fX + l_fW * 0.5f + 0.5f * l_fEdge, l_bTall ? l_fY + l_fH * 0.5f + 0.5f * l_fEdge : l_fY + l_fEdge, l_fHw, l_fHh, 0.02f, 0.02f, 0.03f, 1.0f));
}

}  // namespace toms
