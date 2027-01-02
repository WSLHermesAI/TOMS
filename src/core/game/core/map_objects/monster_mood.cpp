// monster_mood.cpp -- see monster_mood.h.
#include "monster_mood.h"

#include "render_iface.h"

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <iterator>

namespace toms {
namespace {

constexpr float g_fTau = 6.2831853f;

struct sSign { const char* m_arrRows[7]; float m_arrColor[3]; };
// ('#' its colour, '.' nothing; a dark edge goes round it)
constexpr sSign g_arrSigns[] = {
    {{".......", "####...", "...#...", "..#.###", ".#...#.", "####.#.", "....###"}, {0.55f, 0.80f, 1.00f}},   // Z z
    {{"...###.", "...#.##", "...#..#", "...#...", ".###...", "####...", ".##...."}, {1.00f, 0.90f, 0.35f}},   // a note
    {{".......", ".##.##.", "#######", "#######", ".#####.", "..###..", "...#..."}, {1.00f, 0.25f, 0.40f}},   // a heart
    {{".......", ".......", ".......", ".......", ".......", "#..#..#", "#..#..#"}, {0.95f, 0.95f, 0.95f}},   // ...
    {{"..#.#..", "..#.#..", "###.###", ".......", "###.###", "..#.#..", "..#.#.."}, {1.00f, 0.20f, 0.10f}},   // a vein
    {{"...#...", "...#...", "..###..", "..###..", ".#####.", ".#####.", "..###.."}, {0.35f, 0.70f, 1.00f}},   // a drop
};

float f_Part(uint32_t l_uHash, int l_iWhich) {   // 0..1, another number for each question
    uint32_t l_uH = l_uHash ^ ((uint32_t)l_iWhich * 0x9E3779B1u);
    l_uH = (l_uH ^ (l_uH >> 16)) * 0x45D9F3Bu;
    l_uH = (l_uH ^ (l_uH >> 16)) * 0x45D9F3Bu;
    return (float)((l_uH ^ (l_uH >> 16)) >> 8) / 16777216.0f;
}

}  // namespace

sMonsterMood f_MonsterMood(uint32_t l_uHash, double l_dClockMs, bool l_bHeroNear) {
    sMonsterMood l_oM;
    l_oM.m_fScale = 0.86f + 0.30f * f_Part(l_uHash, 1);
    static const float l_arrShades[5][3] = {{1.0f, 1.0f, 1.0f}, {1.0f, 0.84f, 0.68f}, {0.74f, 0.92f, 1.0f}, {0.86f, 1.0f, 0.74f}, {1.0f, 0.78f, 0.95f}};
    const float* l_pShade = l_arrShades[(int)(f_Part(l_uHash, 2) * 4.999f)];
    std::copy_n(l_pShade, 3, l_oM.m_arrTint);
    const double l_dPeriod = 1300.0 + 900.0 * f_Part(l_uHash, 3);
    const float l_fBreath = std::sin((float)std::fmod(l_dClockMs + 5000.0 * f_Part(l_uHash, 4), l_dPeriod) / (float)l_dPeriod * g_fTau);
    l_oM.m_fHigh = 1.0f + 0.035f * l_fBreath;
    // every few seconds something happens: two hops, or a sign
    const double l_dRound = 5200.0 + 4200.0 * f_Part(l_uHash, 5), l_dAt = std::fmod(l_dClockMs + l_dRound * f_Part(l_uHash, 6), l_dRound);
    const float l_fHopT = (float)(l_dAt / 760.0);
    const int l_iKind = (int)(f_Part(l_uHash, 7) * 4.999f);   // asleep, singing, in love, thinking, angry
    if (l_fHopT < 1.0f && l_iKind != 0) {   // (the sleeper stays down)
        l_oM.m_fHop = std::fabs(std::sin(l_fHopT * g_fTau)) * 0.16f;
        if (l_oM.m_fHop < 0.03f) l_oM.m_fHigh -= 0.08f;
    }
    l_oM.m_fWide = 2.0f - l_oM.m_fHigh;
    if (l_bHeroNear) {
        l_oM.m_eEmote = eEmote::Sweat;
        l_oM.m_fEmoteT = (float)(std::fmod(l_dClockMs, 900.0) / 900.0);
    } else if (l_dAt > 1500.0 && l_dAt < 3900.0) {
        l_oM.m_eEmote = (eEmote)(l_iKind + 1);
        l_oM.m_fEmoteT = (float)((l_dAt - 1500.0) / 2400.0);
    }
    return l_oM;
}

void f_DrawEmote(cIRenderer* l_pRen, eEmote l_eE, float l_fMidX, float l_fBottomY, float l_fDot, float l_fT) {
    const int l_iSign = (int)l_eE - 1;
    if (!l_pRen || l_iSign < 0 || l_iSign >= (int)std::size(g_arrSigns)) return;
    const sSign& l_oS = g_arrSigns[l_iSign];
    const float l_fAlpha = std::clamp(std::min(l_fT, 1.0f - l_fT) * 6.0f, 0.0f, 1.0f);
    const float l_fX0 = l_fMidX - 3.5f * l_fDot + std::sin(l_fT * g_fTau) * l_fDot, l_fY0 = l_fBottomY - 7.0f * l_fDot - l_fT * 2.0f * l_fDot;
    for (const bool l_bEdge : {true, false})
        for (int l_iR = 0; l_iR < 7; l_iR++)
            for (int l_iC = 0; l_iC < 7; l_iC++) {
                if (l_oS.m_arrRows[l_iR][l_iC] != '#') continue;
                const float l_fMore = l_bEdge ? 0.55f * l_fDot : 0.0f;
                sQuad l_oQ;
                l_oQ.m_arrRect[0] = l_fX0 + (float)l_iC * l_fDot - l_fMore; l_oQ.m_arrRect[1] = l_fY0 + (float)l_iR * l_fDot - l_fMore;
                l_oQ.m_arrRect[2] = l_oQ.m_arrRect[3] = l_fDot + 2.0f * l_fMore;
                l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1; l_oQ.m_bSolid = true;
                for (int l_iK = 0; l_iK < 3; l_iK++) l_oQ.m_arrTint[l_iK] = l_bEdge ? 0.03f : l_oS.m_arrColor[l_iK];
                l_oQ.m_arrTint[3] = l_fAlpha;
                l_pRen->f_DrawSprite(l_oQ);
            }
}

void f_DrawSlash(cIRenderer* l_pRen, float l_fX, float l_fY, float l_fW, float l_fH, float l_fT) {
    if (!l_pRen || l_fT < 0.0f || l_fT > 1.0f) return;
    const glm::vec2 l_v2A(l_fX - 0.15f * l_fW, l_fY + 0.05f * l_fH), l_v2B(l_fX + 1.15f * l_fW, l_fY + 0.85f * l_fH);
    const glm::vec2 l_v2Along = glm::normalize(l_v2B - l_v2A), l_v2Side(-l_v2Along.y, l_v2Along.x);
    const float l_fHead = std::clamp(l_fT * 1.8f, 0.0f, 1.0f), l_fTail = std::clamp(l_fT * 1.8f - 0.8f, 0.0f, 1.0f);
    const glm::vec2 l_v2Tail = glm::mix(l_v2A, l_v2B, l_fTail), l_v2Head = glm::mix(l_v2A, l_v2B, l_fHead), l_v2Mid = (l_v2Tail + l_v2Head) * 0.5f;
    for (const bool l_bCore : {false, true}) {   // a wide glow, then the white edge: pointed at both ends
        const glm::vec2 l_v2Wide = l_v2Side * (l_bCore ? 0.045f : 0.12f) * l_fH;
        sQuad l_oQ;
        l_oQ.m_arrRect[0] = l_fX; l_oQ.m_arrRect[1] = l_fY; l_oQ.m_arrRect[2] = l_fW; l_oQ.m_arrRect[3] = l_fH;
        l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1;
        l_oQ.m_bSolid = true;
        l_oQ.m_bHasCorners = true;
        const glm::vec2 l_arrAt[4] = {l_v2Tail, l_v2Mid - l_v2Wide, l_v2Head, l_v2Mid + l_v2Wide};
        for (int l_iK = 0; l_iK < 4; l_iK++) { l_oQ.m_arrCorners[2 * l_iK] = l_arrAt[l_iK].x; l_oQ.m_arrCorners[2 * l_iK + 1] = l_arrAt[l_iK].y; }
        l_oQ.m_arrTint[0] = 1.0f; l_oQ.m_arrTint[1] = l_bCore ? 1.0f : 0.72f; l_oQ.m_arrTint[2] = l_bCore ? 0.95f : 0.28f;
        l_oQ.m_arrTint[3] = (l_bCore ? 1.0f : 0.55f) * (1.0f - l_fT * l_fT);
        l_pRen->f_DrawSprite(l_oQ);
    }
}

}  // namespace toms
