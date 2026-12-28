// attack_tempo.h -- how a monster's blow comes, never twice the same way (the owner, 2026-12-28: "each time a little faster or
// slower, so it is not always the same"; docs/gameplay/27 §2.6): its time a little longer or shorter, and a curve: steady,
// slow then a rush, a rush then slow, or a pause in the middle. The closing ring, the time bar and the monster's wind-up all
// follow it, so what is seen is what counts.
#pragma once

#include "json_fwd.h"

#include <random>

namespace toms {

enum class eTempoCurve { Steady, Rush, Linger, Pause };

struct sTempo {
    eTempoCurve m_eCurve = eTempoCurve::Steady;
    float m_fScale = 1.0f;                     // the time, times this
    float f_At(float l_fT) const;              // 0..1 of its time -> how far the blow has come, 0..1 (always forward, 1 at the end)
};

class cAttackTempo {
public:
    void f_LoadRules(const nlohmann::json& l_jRules);   // battle.json "attackMoment" "tempo": min, max; none: always steady
    // The next blow's; l_bCurve: false: only its time changes (waves answered one by one)
    sTempo f_Roll(std::mt19937& l_oRng, bool l_bCurve);

private:
    bool m_bOn = false;
    float m_fMin = 1.0f, m_fMax = 1.0f;
    eTempoCurve m_eLast = eTempoCurve::Steady;          // never the same twice running
};

}  // namespace toms
