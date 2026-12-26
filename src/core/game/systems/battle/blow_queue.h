// blow_queue.h -- the hero's blows on their way (docs/gameplay/42 §6.1; the owner, 2026-12-25: "the sword is hit on the monster at
// same time monster show a damage with animation at perfect timing"). The rules take the HP when the player swipes or lets go; what
// says "hit" (sparks, sound, number, recoil, freeze, the HP bar) waits here until the blade touches or the arrow arrives, and is let
// go in one call. It knows nothing of the battle: a blow is a time, a monster, its damage and what to do as it lands.
#pragma once

#include <functional>
#include <vector>

namespace toms {

class cBlowQueue {
public:
    // Lands after l_iMs; 0 or less: now
    void f_Add(int l_iFoe, int l_iDamage, int l_iMs, std::function<void()> l_fnLand);
    // One more thing with the last blow on its way to this monster (a break, a word); none on its way: now
    void f_With(int l_iFoe, std::function<void()> l_fnToo);
    void f_Update(int l_iMs);                  // those due land, the earliest first
    void f_Clear() { m_vBlows.clear(); }       // the fight is over: none lands
    bool f_Any() const { return !m_vBlows.empty(); }
    int f_Foe() const { return m_vBlows.empty() ? -1 : m_vBlows.back().m_iFoe; }   // whom the last one goes to
    int f_Held(int l_iFoe) const;              // damage taken by the rules that nobody has seen yet

private:
    struct sBlow { int m_iFoe = -1, m_iDamage = 0, m_iLeftMs = 0; std::vector<std::function<void()>> m_vLand; };
    std::vector<sBlow> m_vBlows;               // as they were made
};

}  // namespace toms
