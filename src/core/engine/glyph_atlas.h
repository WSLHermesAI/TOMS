// glyph_atlas.h -- where each drawn character sits in the text textures (docs/gameplay/01_RMLUI.md, "Fonts").
//
// A character (with its font and size: the key) is placed once; every text that has it draws from the same spot. The
// pages are filled shelf by shelf; a full page is followed by a new one. Only the places are kept here, no pixels and no
// GPU: the web's font engine (src/engine/src/rml_canvas_font.cpp) draws the characters and owns the textures.
//
// Nothing already placed ever moves or goes away, except by f_Clear -- called between two frames only (f_ShouldClear):
// a text being built still points at the characters it has got so far.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace toms {

struct sGlyphSpot {
    int m_iPage = -1;   // -1: nothing to draw (a space)
    int m_iX = 0, m_iY = 0, m_iW = 0, m_iH = 0;   // texture pixels in the page
    float m_fOffX = 0, m_fOffY = 0;               // from the pen on the baseline to the spot's top left, in texture pixels
};

class cGlyphAtlas {
public:
    struct sShelf { int m_iY = 0, m_iH = 0, m_iUsedW = 0; };
    struct sPage { int m_iW = 0, m_iH = 0, m_iUsedH = 0; std::vector<sShelf> m_vShelves; };

    // l_iPageSize: a page's side in pixels. l_nMaxBytes: about what all pages may hold (one byte a pixel).
    cGlyphAtlas(int l_iPageSize, size_t l_nMaxBytes) : m_iPageSize(l_iPageSize), m_nMaxBytes(l_nMaxBytes) {}

    const sGlyphSpot* f_Find(const std::string& l_strKey) const;
    // A new character: gives l_oSpot (its size and offsets filled in) a page and a place, and keeps it under the
    // key. A size of 0 takes no room. One bigger than a page gets a page of its own.
    const sGlyphSpot& f_Add(const std::string& l_strKey, sGlyphSpot l_oSpot);

    const std::vector<sPage>& f_Pages() const { return m_vPages; }
    size_t f_Count() const { return m_mapSpots.size(); }
    size_t f_Bytes() const;

    // Once a frame, before anything is built: true = the pages hold too much, clear them now. A screen that needs more
    // than the limit by itself is not cleared again every frame.
    bool f_ShouldClear();
    void f_Clear();

    // A text whose letters change shape with their neighbours (Arabic, Hebrew's direction, Thai, the Indic scripts, ...):
    // it cannot be put together from single characters, the browser draws it whole.
    static bool f_NeedsWholeRun(std::string_view l_strText);

private:
    bool f_PlaceIn(sPage& l_oPage, sGlyphSpot& l_oSpot) const;

    int m_iPageSize;
    size_t m_nMaxBytes;
    size_t m_nShownBytes = 0;   // what the screen itself needed after the last clear
    bool m_bCleared = false;
    std::vector<sPage> m_vPages;
    std::unordered_map<std::string, sGlyphSpot> m_mapSpots;
};

}  // namespace toms
