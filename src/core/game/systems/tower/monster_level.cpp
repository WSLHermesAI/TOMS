// monster_level.cpp -- see monster_level.h (docs/gameplay/49 §6.2).
#include "monster_level.h"

#include <algorithm>
#include <cmath>

namespace toms {

int f_MonsterLevel(int l_iChapterLv, int l_iHeroLv, float l_fFollow, int l_iMaxLv) {
    const int l_iAbove = std::max(0, l_iHeroLv - l_iChapterLv);
    const int l_iLv = l_iChapterLv + (int)std::floor((float)l_iAbove * std::clamp(l_fFollow, 0.0f, 1.0f) + 0.001f);
    return std::clamp(l_iLv, 1, std::max(1, l_iMaxLv));
}

sMonsterGrowth f_MonsterGrowth(const std::vector<sLevelRow>& l_vTable, const sMonsterGrowthIn& l_oIn) {
    sMonsterGrowth l_oG;
    if (l_vTable.empty() || l_oIn.m_iFromLv <= 0 || l_oIn.m_iChapterLv <= 0) return l_oG;
    const auto l_fnRow = [&](int l_iLv) -> const sLevelRow& { return l_vTable[(size_t)std::clamp(l_iLv, 1, (int)l_vTable.size()) - 1]; };
    const sLevelRow &l_oFrom = l_fnRow(l_oIn.m_iFromLv), &l_oCh = l_fnRow(l_oIn.m_iChapterLv), &l_oFoe = l_fnRow(l_oIn.m_iMonsterLv), &l_oHero = l_fnRow(l_oIn.m_iHeroLv);
    const auto l_fnX = [](int l_iTo, int l_iWas) { return l_iWas > 0 && l_iTo > 0 ? (float)l_iTo / (float)l_iWas : 1.0f; };
    const auto l_fnGrow = [&](int sLevelRow::* l_pStat) {
        const float l_fMost = 1.0f + l_oIn.m_fFollow * std::max(0.0f, l_fnX(l_oHero.*l_pStat, l_oCh.*l_pStat) - 1.0f);
        const float l_fUp = l_fnX(l_oFoe.*l_pStat, l_oCh.*l_pStat);
        return l_fnX(l_oCh.*l_pStat, l_oFrom.*l_pStat) * (l_fUp < l_fMost ? l_fUp : l_fMost);
    };
    l_oG.m_fHpX = l_oG.m_fDefX = l_fnGrow(&sLevelRow::m_iAtk);
    l_oG.m_fAtkX = l_fnGrow(&sLevelRow::m_iMaxhp);
    l_oG.m_fExpX = l_fnX(l_oFoe.m_iNext, l_oFrom.m_iNext);   // (the last level costs nothing: x1)
    return l_oG;
}

}  // namespace toms
