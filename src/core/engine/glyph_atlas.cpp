// glyph_atlas.cpp -- see glyph_atlas.h.
#include "glyph_atlas.h"

#include <algorithm>
#include <cstdint>

namespace toms {

namespace {
constexpr int g_iGap = 1;   // empty pixels between two characters: smooth sampling takes nothing of the neighbour
}  // namespace

const sGlyphSpot* cGlyphAtlas::f_Find(const std::string& l_strKey) const {
    const auto l_itS = m_mapSpots.find(l_strKey);
    return l_itS == m_mapSpots.end() ? nullptr : &l_itS->second;
}

bool cGlyphAtlas::f_PlaceIn(sPage& l_oPage, sGlyphSpot& l_oSpot) const {
    const int l_iW = l_oSpot.m_iW + g_iGap, l_iH = l_oSpot.m_iH + g_iGap;
    sShelf* l_pBest = nullptr;   // the lowest shelf that is high enough, not much too high
    for (sShelf& l_oS : l_oPage.m_vShelves)
        if (l_oS.m_iH >= l_iH && l_oS.m_iH <= l_iH + l_iH / 3 + 4 && l_oS.m_iUsedW + l_iW <= l_oPage.m_iW && (!l_pBest || l_oS.m_iH < l_pBest->m_iH))
            l_pBest = &l_oS;
    if (!l_pBest) {
        if (l_iW > l_oPage.m_iW || l_oPage.m_iUsedH + l_iH > l_oPage.m_iH) return false;
        l_oPage.m_vShelves.push_back({l_oPage.m_iUsedH, l_iH, 0});
        l_oPage.m_iUsedH += l_iH;
        l_pBest = &l_oPage.m_vShelves.back();
    }
    l_oSpot.m_iX = l_pBest->m_iUsedW;
    l_oSpot.m_iY = l_pBest->m_iY;
    l_pBest->m_iUsedW += l_iW;
    return true;
}

const sGlyphSpot& cGlyphAtlas::f_Add(const std::string& l_strKey, sGlyphSpot l_oSpot) {
    l_oSpot.m_iPage = -1;
    if (l_oSpot.m_iW > 0 && l_oSpot.m_iH > 0) {
        for (size_t l_nI = 0; l_nI < m_vPages.size() && l_oSpot.m_iPage < 0; l_nI++)
            if (f_PlaceIn(m_vPages[l_nI], l_oSpot)) l_oSpot.m_iPage = (int)l_nI;
        if (l_oSpot.m_iPage < 0) {
            sPage l_oPage;
            l_oPage.m_iW = std::max(m_iPageSize, l_oSpot.m_iW + g_iGap);
            // a wide one (a whole Arabic line) makes a low page, not a huge square
            l_oPage.m_iH = l_oPage.m_iW > m_iPageSize ? l_oSpot.m_iH + g_iGap : std::max(m_iPageSize, l_oSpot.m_iH + g_iGap);
            f_PlaceIn(l_oPage, l_oSpot);
            l_oSpot.m_iPage = (int)m_vPages.size();
            m_vPages.push_back(std::move(l_oPage));
        }
    }
    return m_mapSpots.insert_or_assign(l_strKey, l_oSpot).first->second;
}

size_t cGlyphAtlas::f_Bytes() const {
    size_t l_nSum = 0;
    for (const sPage& l_oP : m_vPages) l_nSum += (size_t)l_oP.m_iW * (size_t)l_oP.m_iH;
    return l_nSum;
}

bool cGlyphAtlas::f_ShouldClear() {
    if (m_bCleared) { m_nShownBytes = f_Bytes(); m_bCleared = false; }
    return f_Bytes() > std::max(m_nMaxBytes, 2 * m_nShownBytes);
}

void cGlyphAtlas::f_Clear() {
    m_vPages.clear();
    m_mapSpots.clear();
    m_bCleared = true;
}

bool cGlyphAtlas::f_NeedsWholeRun(std::string_view l_strText) {
    for (size_t l_nI = 0; l_nI < l_strText.size();) {
        const uint8_t l_u8C = (uint8_t)l_strText[l_nI];
        const int l_iLen = l_u8C < 0x80 ? 1 : l_u8C < 0xE0 ? 2 : l_u8C < 0xF0 ? 3 : 4;
        uint32_t l_uCp = l_iLen == 1 ? l_u8C : l_u8C & (0xFFu >> (l_iLen + 1));
        for (int l_iK = 1; l_iK < l_iLen && l_nI + (size_t)l_iK < l_strText.size(); l_iK++) l_uCp = (l_uCp << 6) | ((uint8_t)l_strText[l_nI + (size_t)l_iK] & 0x3Fu);
        l_nI += (size_t)l_iLen;
        if ((l_uCp >= 0x0590 && l_uCp <= 0x109F) ||     // Hebrew, Arabic, Syriac, the Indic scripts, Thai, Lao, Tibetan, Burmese
            (l_uCp >= 0x1780 && l_uCp <= 0x1CFF) ||     // Khmer, Mongolian, Balinese, ...
            (l_uCp >= 0xA800 && l_uCp <= 0xA95F) || (l_uCp >= 0xA980 && l_uCp <= 0xABFF) ||
            (l_uCp >= 0xFB1D && l_uCp <= 0xFDFF) || (l_uCp >= 0xFE70 && l_uCp <= 0xFEFE) ||   // Hebrew and Arabic forms
            (l_uCp >= 0x10800 && l_uCp <= 0x11FFF)) return true;
    }
    return false;
}

}  // namespace toms
