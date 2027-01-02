// quick_kill.cpp -- see quick_kill.h.
#include "quick_kill.h"

#include "field_keys.h"
#include "names/quick_names.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>

namespace toms {
namespace {
constexpr float g_fSlashMs = 200.0f;   // the slash crosses it in this long
float f_Share(float l_fAtMs, float l_fWholeMs) { return std::clamp(l_fAtMs / std::max(1.0f, l_fWholeMs), 0.0f, 1.0f); }
}  // namespace

void cQuickKill::f_Load(const nlohmann::json& l_jQuickKill) {
    m_oR = sQuickKillRules{};
    if (!l_jQuickKill.is_object()) return;
    m_oR.m_bOn = l_jQuickKill.value(field::g_pszOn, m_oR.m_bOn);
    m_oR.m_fHits = std::max(0.0f, l_jQuickKill.value(field::g_pszQuickHits, m_oR.m_fHits));
    m_oR.m_fHurt = std::max(0.0f, l_jQuickKill.value(field::g_pszQuickHurt, m_oR.m_fHurt));
    m_oR.m_iCutMs = std::max(1, l_jQuickKill.value(field::g_pszQuickCutMs, m_oR.m_iCutMs));
    m_oR.m_iGoneMs = std::max(1, l_jQuickKill.value(field::g_pszQuickGoneMs, m_oR.m_iGoneMs));
}

bool cQuickKill::f_Easy(const std::vector<sQuickFoe>& l_vFoes, int l_iHeroHp) const {
    if (!m_oR.m_bOn || l_vFoes.empty()) return false;
    float l_fHits = 0.0f;
    for (const sQuickFoe& l_oF : l_vFoes) {
        if (l_oF.m_bSpecial || (float)l_oF.m_iDeals > m_oR.m_fHurt * (float)l_iHeroHp) return false;
        l_fHits += (float)l_oF.m_iHp / (float)std::max(1, l_oF.m_iTakes);
    }
    return l_fHits <= m_oR.m_fHits;
}

void cQuickKill::f_Start(int l_iEntity) {
    m_iEntity = l_iEntity;
    m_iMs = 0;
}

void cQuickKill::f_Update(int l_iDtMs) {
    if (!f_On() || l_iDtMs <= 0) return;
    const int l_iWas = m_iMs;
    m_iMs += l_iDtMs;
    if (l_iWas < m_oR.m_iCutMs && m_iMs >= m_oR.m_iCutMs && m_fnCut) m_fnCut();
    if (m_iMs < m_oR.m_iCutMs + m_oR.m_iGoneMs) return;
    if (m_fnOver) m_fnOver();   // (still on: the win is given for its monster)
    m_iEntity = -1;
}

float cQuickKill::f_Lunge() const {
    if (!f_On()) return 0.0f;
    const float l_fCut = (float)m_oR.m_iCutMs;
    return m_iMs < m_oR.m_iCutMs ? f_Share((float)m_iMs, l_fCut) : 1.0f - f_Share((float)m_iMs - l_fCut, 0.7f * (float)m_oR.m_iGoneMs);
}

cQuickKill::sFoeLook cQuickKill::f_FoeLook() const {
    sFoeLook l_oL;
    const float l_fAfter = (float)(m_iMs - m_oR.m_iCutMs);
    if (!f_On() || l_fAfter < 0.0f) return l_oL;
    const float l_fT = f_Share(l_fAfter, (float)m_oR.m_iGoneMs);
    l_oL.m_fSlash = l_fAfter < g_fSlashMs ? l_fAfter / g_fSlashMs : -1.0f;
    l_oL.m_fFlash = 1.0f - f_Share(l_fAfter, 160.0f);
    l_oL.m_fSide = 0.10f * std::sin(l_fAfter * 0.09f) * (1.0f - l_fT);   // struck: it shakes, then sinks and fades
    l_oL.m_fHigh = 1.0f - 0.65f * l_fT * l_fT;
    l_oL.m_fWide = 1.0f + 0.25f * l_fT;
    l_oL.m_fAlpha = l_fT < 0.35f ? 1.0f : (1.0f - l_fT) / 0.65f;
    return l_oL;
}

}  // namespace toms
