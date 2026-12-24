// town_labels.cpp -- see town_labels.h.
#include "town_labels.h"

#include <algorithm>

namespace toms {
namespace {
constexpr float g_fGap = 3.0f;
}  // namespace

cTownLabels::cTownLabels(const glm::vec2& l_v2Canvas, bool l_bPhone) : m_v2Canvas(l_v2Canvas), m_fBig(l_bPhone ? 1.5f : 1.0f) {
    const float l_fW = l_v2Canvas.x, l_fH = l_v2Canvas.y;
    // the hero's panel and the request under it; the money; the buttons under that; the two at the bottom, + and - over the right one
    if (l_bPhone) m_vTaken = {{{0.0f, 0.0f}, {390.0f, 262.0f}}, {{l_fW - 306.0f, 0.0f}, {l_fW, 262.0f}}, {{l_fW - 182.0f, 262.0f}, {l_fW, 412.0f}}, {{0.0f, l_fH - 100.0f}, {216.0f, l_fH}}, {{l_fW - 326.0f, l_fH - 100.0f}, {l_fW, l_fH}}, {{l_fW - 100.0f, l_fH - 280.0f}, {l_fW, l_fH - 100.0f}}};
    else m_vTaken = {{{0.0f, 0.0f}, {264.0f, 190.0f}}, {{l_fW - 214.0f, 0.0f}, {l_fW, 184.0f}}, {{l_fW - 130.0f, 184.0f}, {l_fW, 296.0f}}, {{0.0f, l_fH - 76.0f}, {162.0f, l_fH}}, {{l_fW - 242.0f, l_fH - 76.0f}, {l_fW, l_fH}}, {{l_fW - 76.0f, l_fH - 206.0f}, {l_fW, l_fH - 76.0f}}};
}

// Up and down from where it is wanted, the nearest first; then the same a little aside
bool cTownLabels::f_Place(glm::vec2& l_v2At, const glm::vec2& l_v2Size, int l_iSteps, bool l_bAside, bool l_bDown) {
    for (float l_fAside : {0.0f, -0.4f, 0.4f, -0.8f, 0.8f}) {
        if (l_fAside != 0.0f && !l_bAside) break;
        for (int l_iTry = 0; l_iTry <= l_iSteps * 2; l_iTry++) {
            if (!l_bDown && l_iTry % 2 == 0 && l_iTry > 0) continue;   // (a person's words never go down over their own face)
            const float l_fUp = (float)((l_iTry + 1) / 2) * (l_iTry % 2 == 1 ? -0.5f : 0.5f);
            glm::vec2 l_v2P = l_v2At + glm::vec2(l_fAside * l_v2Size.x, l_fUp * (l_v2Size.y + g_fGap));
            l_v2P.x = std::clamp(l_v2P.x, l_v2Size.x * 0.5f + g_fGap, std::max(l_v2Size.x * 0.5f + g_fGap, m_v2Canvas.x - l_v2Size.x * 0.5f - g_fGap));
            l_v2P.y = std::clamp(l_v2P.y, l_v2Size.y + g_fGap, m_v2Canvas.y - g_fGap);
            const sBox l_oB{{l_v2P.x - l_v2Size.x * 0.5f, l_v2P.y - l_v2Size.y}, {l_v2P.x + l_v2Size.x * 0.5f, l_v2P.y}};
            const bool l_bFree = std::none_of(m_vTaken.begin(), m_vTaken.end(), [&](const sBox& l_oT) {
                return l_oB.m_v2From.x < l_oT.m_v2To.x && l_oB.m_v2To.x > l_oT.m_v2From.x && l_oB.m_v2From.y < l_oT.m_v2To.y && l_oB.m_v2To.y > l_oT.m_v2From.y;
            });
            if (!l_bFree) continue;
            l_v2At = l_v2P;
            m_vTaken.push_back(l_oB);
            return true;
        }
    }
    return false;
}

bool cTownLabels::f_Sign(glm::vec2& l_v2At) { return f_Place(l_v2At, m_fBig > 1.0f ? glm::vec2(202.0f, 48.0f) : glm::vec2(182.0f, 34.0f), 12, true, true); }
bool cTownLabels::f_Mark(glm::vec2& l_v2At) { return f_Place(l_v2At, glm::vec2(m_fBig > 1.0f ? 82.0f : 62.0f, 28.0f * m_fBig), 3, true, true); }
bool cTownLabels::f_Name(glm::vec2& l_v2At, bool l_bMust) { return f_Place(l_v2At, glm::vec2(136.0f, 28.0f) * m_fBig, l_bMust ? 5 : 2, l_bMust, false); }
bool cTownLabels::f_Say(glm::vec2& l_v2At) { return f_Place(l_v2At, glm::vec2(240.0f, 38.0f) * m_fBig, 4, false, false); }

}  // namespace toms
