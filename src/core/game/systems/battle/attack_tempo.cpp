// attack_tempo.cpp -- see attack_tempo.h
#include "attack_tempo.h"

#include "field_keys.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>

namespace toms {

float sTempo::f_At(float l_fT) const {
    l_fT = std::clamp(l_fT, 0.0f, 1.0f);
    switch (m_eCurve) {
        case eTempoCurve::Rush: return 0.35f * l_fT + 0.65f * l_fT * l_fT * l_fT;
        case eTempoCurve::Linger: return 0.45f * l_fT + 0.55f * (1.0f - (1.0f - l_fT) * (1.0f - l_fT));
        case eTempoCurve::Pause:   // most of the way, held there, then the rest
            if (l_fT < 0.35f) return 0.55f * l_fT / 0.35f;
            if (l_fT < 0.60f) return 0.55f + 0.03f * (l_fT - 0.35f) / 0.25f;
            return 0.58f + 0.42f * (l_fT - 0.60f) / 0.40f;
        default: return l_fT;
    }
}

void cAttackTempo::f_LoadRules(const nlohmann::json& l_jRules) {
    m_bOn = l_jRules.is_object() && !l_jRules.empty();
    m_fMin = m_bOn ? std::clamp(l_jRules.value(field::g_pszMin, 1.0f), 0.3f, 3.0f) : 1.0f;
    m_fMax = m_bOn ? std::clamp(l_jRules.value(field::g_pszMax, 1.0f), m_fMin, 3.0f) : 1.0f;
}

sTempo cAttackTempo::f_Roll(std::mt19937& l_oRng, bool l_bCurve) {
    sTempo l_oT;
    if (!m_bOn) return l_oT;
    l_oT.m_fScale = std::uniform_real_distribution<float>(m_fMin, m_fMax)(l_oRng);
    if (!l_bCurve) return l_oT;
    const int l_iStep = std::uniform_int_distribution<int>(1, 3)(l_oRng);   // one of the three others
    m_eLast = l_oT.m_eCurve = (eTempoCurve)(((int)m_eLast + l_iStep) % 4);
    return l_oT;
}

}  // namespace toms
