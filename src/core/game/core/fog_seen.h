// fog_seen.h -- the walking floor's fog (docs/gameplay/28_STAGE_FOG.md): which tiles of a floor the hero has seen, as
// the renderer and the save keep them. Pure functions (fog_seen_test.cpp).
//   seen:  one byte a tile, row by row (0 never seen, 255 seen), w x h.
//   text:  "<w>x<h>:<hex>" in the save, a bit a tile, 4 to a hex digit (a digit's high bit the first of its 4).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace toms {

inline std::string f_FogSeenToText(const std::vector<uint8_t>& l_vSeen, int l_iW) {
    if (l_iW <= 0 || l_vSeen.empty() || l_vSeen.size() % (size_t)l_iW != 0) return std::string();
    const int l_iH = (int)(l_vSeen.size() / (size_t)l_iW);
    char l_pszHead[32];
    std::snprintf(l_pszHead, sizeof(l_pszHead), "%dx%d:", l_iW, l_iH);
    std::string l_strOut = l_pszHead;
    static const char l_pszHex[] = "0123456789abcdef";
    for (size_t l_nI = 0; l_nI < l_vSeen.size(); l_nI += 4) {
        int l_iDigit = 0;
        for (size_t l_nK = 0; l_nK < 4; l_nK++)
            if (l_nI + l_nK < l_vSeen.size() && l_vSeen[l_nI + l_nK] >= 128) l_iDigit |= 8 >> l_nK;
        l_strOut += l_pszHex[l_iDigit];
    }
    return l_strOut;
}

// Empty (and w 0) when the text is not one f_FogSeenToText writes.
inline std::vector<uint8_t> f_FogSeenFromText(const std::string& l_strText, int& l_iW) {
    l_iW = 0;
    int l_iWr = 0, l_iHr = 0, l_iUsed = 0;
    if (std::sscanf(l_strText.c_str(), "%dx%d:%n", &l_iWr, &l_iHr, &l_iUsed) < 2 || l_iUsed <= 0) return {};
    if (l_iWr <= 0 || l_iHr <= 0 || l_iWr > 4096 || l_iHr > 4096) return {};
    const size_t l_nTiles = (size_t)l_iWr * (size_t)l_iHr;
    const std::string l_strHex = l_strText.substr((size_t)l_iUsed);
    if (l_strHex.size() != (l_nTiles + 3) / 4) return {};
    std::vector<uint8_t> l_vSeen(l_nTiles, 0);
    for (size_t l_nD = 0; l_nD < l_strHex.size(); l_nD++) {
        const char l_cC = l_strHex[l_nD];
        int l_iDigit = l_cC >= '0' && l_cC <= '9' ? l_cC - '0' : l_cC >= 'a' && l_cC <= 'f' ? l_cC - 'a' + 10 : l_cC >= 'A' && l_cC <= 'F' ? l_cC - 'A' + 10 : -1;
        if (l_iDigit < 0) return {};
        for (size_t l_nK = 0; l_nK < 4; l_nK++)
            if (l_nD * 4 + l_nK < l_nTiles && (l_iDigit & (8 >> l_nK))) l_vSeen[l_nD * 4 + l_nK] = 255;
    }
    l_iW = l_iWr;
    return l_vSeen;
}

// Every tile whose middle is within radius tiles of tile (cx, cy)'s middle becomes seen. True when one was not before.
inline bool f_FogMarkSeen(std::vector<uint8_t>& l_vSeen, int l_iW, int l_iH, int l_iCx, int l_iCy, float l_fRadius) {
    if (l_iW <= 0 || l_iH <= 0 || l_vSeen.size() < (size_t)l_iW * (size_t)l_iH || l_fRadius < 0.0f) return false;
    const int l_iR = (int)std::ceil(l_fRadius);
    bool l_bChanged = false;
    for (int l_iY = std::max(0, l_iCy - l_iR); l_iY <= std::min(l_iH - 1, l_iCy + l_iR); l_iY++)
        for (int l_iX = std::max(0, l_iCx - l_iR); l_iX <= std::min(l_iW - 1, l_iCx + l_iR); l_iX++) {
            const float l_fDx = (float)(l_iX - l_iCx), l_fDy = (float)(l_iY - l_iCy);
            if (l_fDx * l_fDx + l_fDy * l_fDy > l_fRadius * l_fRadius) continue;
            uint8_t& l_u8T = l_vSeen[(size_t)l_iY * (size_t)l_iW + (size_t)l_iX];
            if (l_u8T != 255) { l_u8T = 255; l_bChanged = true; }
        }
    return l_bChanged;
}

// 0..1: in sight at this distance (tiles): 1 to clear, 0 from fade, smooth between (the shader's smoothstep).
inline float f_FogSightAt(float l_fDist, float l_fClear, float l_fFade) {
    if (l_fFade <= l_fClear) return l_fDist <= l_fClear ? 1.0f : 0.0f;
    const float l_fT = std::clamp((l_fDist - l_fClear) / (l_fFade - l_fClear), 0.0f, 1.0f);
    return 1.0f - l_fT * l_fT * (3.0f - 2.0f * l_fT);
}

}  // namespace toms
