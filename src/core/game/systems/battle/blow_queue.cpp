// blow_queue.cpp -- see blow_queue.h.
#include "blow_queue.h"

#include <algorithm>
#include <utility>

namespace toms {

void cBlowQueue::f_Add(int l_iFoe, int l_iDamage, int l_iMs, std::function<void()> l_fnLand) {
    if (l_iMs <= 0) { l_fnLand(); return; }
    sBlow l_oB;
    l_oB.m_iFoe = l_iFoe;
    l_oB.m_iDamage = l_iDamage;
    l_oB.m_iLeftMs = l_iMs;
    l_oB.m_vLand.push_back(std::move(l_fnLand));
    m_vBlows.push_back(std::move(l_oB));
}

void cBlowQueue::f_With(int l_iFoe, std::function<void()> l_fnToo) {
    for (size_t l_nI = m_vBlows.size(); l_nI-- > 0;)
        if (m_vBlows[l_nI].m_iFoe == l_iFoe) { m_vBlows[l_nI].m_vLand.push_back(std::move(l_fnToo)); return; }
    l_fnToo();
}

void cBlowQueue::f_Update(int l_iMs) {
    if (l_iMs <= 0) return;
    std::vector<sBlow> l_vDue;   // (taken out first: what lands may add a blow or end the fight)
    for (sBlow& l_oB : m_vBlows) l_oB.m_iLeftMs -= l_iMs;
    for (sBlow& l_oB : m_vBlows) if (l_oB.m_iLeftMs <= 0) l_vDue.push_back(std::move(l_oB));
    m_vBlows.erase(std::remove_if(m_vBlows.begin(), m_vBlows.end(), [](const sBlow& l_oB) { return l_oB.m_iLeftMs <= 0; }), m_vBlows.end());
    std::stable_sort(l_vDue.begin(), l_vDue.end(), [](const sBlow& l_oA, const sBlow& l_oB) { return l_oA.m_iLeftMs < l_oB.m_iLeftMs; });
    for (sBlow& l_oB : l_vDue) for (auto& l_fnLand : l_oB.m_vLand) l_fnLand();
}

int cBlowQueue::f_Held(int l_iFoe) const {
    int l_iSum = 0;
    for (const sBlow& l_oB : m_vBlows) if (l_oB.m_iFoe == l_iFoe) l_iSum += l_oB.m_iDamage;
    return l_iSum;
}

}  // namespace toms
