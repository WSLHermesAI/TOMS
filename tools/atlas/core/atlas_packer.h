// atlas_packer.h -- rectangle packing for the atlas tool.
//
//   MaxRects (Jukka Jylänki, "A Thousand Ways to Pack the Bin", 2010) with the five usual
//   placement rules, plus a simple shelf packer (the old PI editor's row layout, done right).
//   packPages() is the front door: fixed rects first (pinned sprites), then the rest, growing the
//   page from small to the maximum size and opening further pages when one is full.
//
// Everything is deterministic: ties go to the lower input index, so the same input gives the same
// atlas on every machine and in the web build.
#pragma once
#include "atlas_image.h"

#include <string>
#include <vector>

namespace atlas {

enum class eHeuristic { Auto, BestShortSideFit, BestLongSideFit, BestAreaFit, BottomLeft, ContactPoint, Shelf };
const char* f_HeuristicName(eHeuristic l_eH);
bool f_ParseHeuristic(const std::string& l_strS, eHeuristic& l_eOut);

class cMaxRectsBin {
public:
    cMaxRectsBin(int l_iW, int l_iH);
    int f_Width() const { return m_iW; }
    int f_Height() const { return m_iH; }
    // Places a w x h rect; returns an empty rect when it does not fit.
    sIRect f_Insert(int l_iW, int l_iH, eHeuristic l_eRule);
    // Reserves an exact rect (a pinned sprite). Returns false if it overlaps something already used
    // or lies outside the bin.
    bool f_Reserve(const sIRect& l_oR);
    // Score of placing w x h under `rule` (lower is better); false if it does not fit.
    bool f_Score(int l_iW, int l_iH, eHeuristic l_eRule, sIRect& l_oPlace, int& l_iS1, int& l_iS2) const;
    void f_Commit(const sIRect& l_oR);
    double f_Occupancy() const;

private:
    int m_iW, m_iH;
    std::vector<sIRect> m_vFree, m_vUsed;
    std::vector<sIRect> m_vNew;    // free pieces cut by the last placement, until prune() merges them
    void f_Split(const sIRect& l_oUsed);
    void f_Prune();
    int f_ContactScore(const sIRect& l_oR) const;
};

struct sPackItem {
    int m_iW = 0, m_iH = 0;        // size including padding/extrude
    bool m_bFixed = false;      // pinned: must go at (fixedPage, fixedX, fixedY)
    int m_iFixedPage = 0, m_iFixedX = 0, m_iFixedY = 0;
};

struct sPackSettings {
    int m_iMaxWidth = 2048, m_iMaxHeight = 2048;
    int m_iMinWidth = 16, m_iMinHeight = 16;
    bool m_bPowerOfTwo = false;
    bool m_bSquare = false;
    bool m_bFixedSize = false;     // always use maxWidth x maxHeight (no shrinking)
    int m_iBorder = 0;             // empty margin along the page edges
    int m_iPadding = 0;            // empty pixels between two items
    eHeuristic m_eHeuristic = eHeuristic::Auto;
};

struct sPackPlacement { int m_iPage = -1; int m_iX = 0, m_iY = 0; };

struct sPackResult {
    std::vector<sPackPlacement> m_vPlacements;   // one per item; page -1 = could not be placed
    std::vector<sIRect> m_vPageSizes;            // w,h per page (x,y unused)
    std::vector<std::string> m_vErrors;
};

sPackResult f_PackPages(const std::vector<sPackItem>& l_vItems, const sPackSettings& l_oS);

}  // namespace atlas
