// map_icons.cpp -- see map_icons.h. '#' the icon's colour, '+' its second one, 'o' dark, '.' nothing.
#include "map_icons.h"

namespace toms {
namespace {

struct sIcon {
    const char* m_arrRows[g_iMapIconDots];
    float m_arrMain[3], m_arrSecond[3];   // linear
};

const sIcon g_arrIcons[] = {
    // Fight: two swords crossed
    {{"##.......##", "###.....###", ".###...###.", "..###.###..", "...#####...", "....###....", "...#####...", ".+###.###+.", "..++...++..", ".+.+...+.+.", "++.......++"},
     {0.95f, 0.95f, 1.0f}, {1.0f, 0.22f, 0.08f}},
    // Boss: a skull
    {{"..#######..", ".#########.", "###########", "##ooo#ooo##", "##o+o#o+o##", "##ooo#ooo##", "#####o#####", ".####o####.", "..#######..", "..#o#o#o#..", "..#o#o#o#.."},
     {1.0f, 0.82f, 0.72f}, {1.0f, 0.05f, 0.02f}},
    // Treasure: a coin with $
    {{"...#####...", "..#######..", ".####o####.", "####oooo###", "###oo#o####", "####ooo####", "####o#oo###", "###oooo####", ".####o####.", "..#######..", "...#####..."},
     {1.0f, 0.62f, 0.06f}, {1.0f, 0.62f, 0.06f}},
    // Key
    {{"...####....", "..######...", "..##oo##...", "..##oo##...", "..######...", "...####....", "....##.....", "....##.....", "....####...", "....##.....", "....####..."},
     {1.0f, 0.88f, 0.25f}, {1.0f, 0.88f, 0.25f}},
    // Person: head and shoulders
    {{"....###....", "...#####...", "...#####...", "...#####...", "....###....", "...........", "..#######..", ".#########.", ".#########.", ".#########.", ".#########."},
     {0.25f, 0.95f, 0.45f}, {0.25f, 0.95f, 0.45f}},
    // Event: a question
    {{"..#######..", ".#########.", ".###...###.", ".......###.", "......###..", ".....###...", "....###....", "....###....", "...........", "....###....", "....###...."},
     {0.78f, 0.42f, 1.0f}, {0.78f, 0.42f, 1.0f}},
    // Quest: !
    {{"....###....", "....###....", "....###....", "....###....", "....###....", "....###....", "....###....", "...........", "....###....", "....###....", "..........."},
     {1.0f, 0.45f, 0.2f}, {1.0f, 0.45f, 0.2f}},
    // Lock
    {{"...#####...", "..##...##..", "..##...##..", "..##...##..", ".+++++++++.", ".++++o++++.", ".+++ooo+++.", ".++++o++++.", ".++++o++++.", ".+++++++++.", "..........."},
     {0.55f, 0.55f, 0.6f}, {0.9f, 0.6f, 0.15f}},
    // Stairs up: steps rising to the right, an arrow up
    {{"..#......++", ".###.....++", "#####..++++", "..#....++++", "..#..++++++", "..#..++++++", "...++++++++", "...++++++++", ".++++++++++", ".++++++++++", "..........."},
     {1.0f, 0.95f, 0.55f}, {1.0f, 0.62f, 0.10f}},
    // Stairs down: steps falling to the right, an arrow down
    {{"++......#..", "++......#..", "++++....#..", "++++..#####", "++++++.###.", "++++++..#..", "++++++++...", "++++++++...", "++++++++++.", "++++++++++.", "..........."},
     {0.80f, 0.95f, 1.0f}, {0.16f, 0.48f, 1.0f}},
};

}  // namespace

void f_AddMapIcon(std::vector<sQuad>& l_vOut, eMapIcon l_eIcon, float l_fX, float l_fY, float l_fSize, float l_fDim, float l_fAlpha, bool l_bAlert, float l_fArrow) {
    const sIcon& l_oI = g_arrIcons[(int)l_eIcon];
    const bool l_bStairs = l_eIcon == eMapIcon::StairsUp || l_eIcon == eMapIcon::StairsDown;
    const float l_fU = l_fSize / (float)g_iMapIconDots;
    static const float l_arrRed[3] = {1.0f, 0.06f, 0.03f}, l_arrDark[3] = {0.03f, 0.015f, 0.01f};
    for (int l_iY = 0; l_iY < g_iMapIconDots; l_iY++)
        for (int l_iX = 0; l_iX < g_iMapIconDots;) {
            const char l_cC = l_oI.m_arrRows[l_iY][l_iX];
            int l_iEnd = l_iX + 1;
            while (l_iEnd < g_iMapIconDots && l_oI.m_arrRows[l_iY][l_iEnd] == l_cC) l_iEnd++;   // dots of one colour side by side: one square
            if (l_cC != '.') {
                const float* l_pC = l_cC == 'o' ? l_arrDark : l_bAlert ? l_arrRed : l_cC == '+' ? l_oI.m_arrSecond : l_oI.m_arrMain;
                sQuad l_oQ;
                l_oQ.m_arrRect[0] = l_fX + (float)l_iX * l_fU;
                l_oQ.m_arrRect[1] = l_fY + ((float)l_iY + (l_bStairs && l_cC == '#' ? l_fArrow : 0.0f)) * l_fU;
                l_oQ.m_arrRect[2] = (float)(l_iEnd - l_iX) * l_fU;
                l_oQ.m_arrRect[3] = l_fU;
                l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1;
                l_oQ.m_bSolid = true;
                for (int l_iC = 0; l_iC < 3; l_iC++) l_oQ.m_arrTint[l_iC] = l_pC[l_iC] * l_fDim;
                l_oQ.m_arrTint[3] = l_fAlpha;
                l_vOut.push_back(l_oQ);
            }
            l_iX = l_iEnd;
        }
}

}  // namespace toms
