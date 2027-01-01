// defend_stance.h -- the Defend command's guard (docs/gameplay/41 §3; the owner, 2027-01-01: no charge, and "one defence stay for
// a specific seconds, 10s-20s, also affected by equipment"): once chosen it lasts a number of seconds while the hero goes on
// choosing and attacking; each monster's hit does less and a perfect guard is easier until it is over.
// Made once by the battle, told the time that passes. No game, no drawing.
#pragma once

#include "json_fwd.h"

namespace toms {

struct sDefendRules {
    float m_fDamage = 0.5f;      // a monster's hit, times this
    float m_fParry = 1.5f;       // the perfect guard's window, times this
    int m_iSeconds = 10;         // how long it lasts, without equipment ...
    int m_iMaxSeconds = 20;      // ... and with the best
};

sDefendRules f_DefendRulesFromJson(const nlohmann::json& l_jDefend);   // battle.json "commands" "defend"

class cDefendStance {
public:
    void f_SetRules(const sDefendRules& l_oR) { m_oRules = l_oR; }
    void f_Reset() { m_iLeftMs = m_iWholeMs = 0; }     // a new fight
    void f_Start(int l_iMoreSeconds);                  // more: what he wears adds
    void f_Update(int l_iDtMs);

    bool f_On() const { return m_iLeftMs > 0; }
    int f_SecondsLeft() const { return (m_iLeftMs + 999) / 1000; }
    int f_WholeSeconds() const { return m_iWholeMs / 1000; }
    float f_Share() const { return m_iWholeMs > 0 ? (float)m_iLeftMs / (float)m_iWholeMs : 0.0f; }   // 1 -> 0
    int f_Damage(int l_iDmg) const;                    // what a hit does to him now
    float f_ParryMul() const { return f_On() ? m_oRules.m_fParry : 1.0f; }

private:
    sDefendRules m_oRules;
    int m_iLeftMs = 0, m_iWholeMs = 0;
};

}  // namespace toms
