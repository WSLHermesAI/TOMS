// job_moment.cpp -- see job_moment.h.
#include "job_moment.h"

#include "cinema_names.h"   // field "good"
#include "field_keys.h"
#include "work_names.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>

namespace toms {
namespace {

constexpr float g_fEarly = 0.18f;   // so near before the green part a press is an answer, too early
constexpr float g_fBarW = 372.0f;

}  // namespace

void cJobMoment::f_Load(const nlohmann::json& l_jRules, float l_fSeconds, float l_fTail, std::mt19937& l_oRng) {
    m_vRuns.clear();
    if (!l_jRules.is_object()) return;
    m_bHold = l_jRules.value(field::g_pszHold, false);
    m_fHalf = l_jRules.value(field::g_pszGood, 0.2f) * 0.5f;
    m_fPerfect = l_jRules.value(field::g_pszPerfect, 0.4f);
    const float l_fEvery = std::max(400, l_jRules.value(field::g_pszEveryMs, 3000)) / 1000.0f;
    const auto l_itRun = l_jRules.find(field::g_pszRunMs);   // [slowest, fastest]
    const float l_fSlow = l_itRun != l_jRules.end() ? l_itRun->at(0).get<float>() / 1000.0f : 1.3f, l_fFast = l_itRun != l_jRules.end() ? l_itRun->at(1).get<float>() / 1000.0f : 1.3f;
    for (float l_fFrom = l_jRules.value(field::g_pszFirstMs, 1500) / 1000.0f;;) {
        sRun l_oR{l_fFrom, std::uniform_real_distribution<float>(std::min(l_fSlow, l_fFast), std::max(l_fSlow, l_fFast) + 1e-4f)(l_oRng)};
        if (l_oR.m_fFrom + l_oR.m_fS + l_fTail > l_fSeconds) break;
        m_vRuns.push_back(l_oR);
        l_fFrom += std::max(l_fEvery, l_oR.m_fS + 0.3f);
    }
}

bool cJobMoment::f_Runs() const { return m_nNow < m_vRuns.size() && m_fTime >= m_vRuns[m_nNow].m_fFrom; }

float cJobMoment::f_Mark() const { return f_Runs() ? std::clamp((m_fTime - m_vRuns[m_nNow].m_fFrom) / m_vRuns[m_nNow].m_fS, 0.0f, 1.0f) : 0.0f; }

eMoment cJobMoment::f_Judge() {
    if (!f_Waits()) return eMoment::None;
    const float l_fOff = f_Mark() - m_fAt;
    if (l_fOff < -m_fHalf - g_fEarly) return eMoment::None;
    m_bDone = true;
    return std::fabs(l_fOff) <= m_fHalf * m_fPerfect ? eMoment::Perfect : std::fabs(l_fOff) <= m_fHalf ? eMoment::Good : eMoment::Miss;
}

eMoment cJobMoment::f_Press() {
    m_bHeld = true;
    return m_bHold ? eMoment::None : f_Judge();
}

eMoment cJobMoment::f_Release() {
    const bool l_bWas = m_bHeld;
    m_bHeld = false;
    return m_bHold && l_bWas ? f_Judge() : eMoment::None;
}

eMoment cJobMoment::f_Step(float l_fDt) {
    m_fTime += l_fDt;
    if (!f_Runs()) return eMoment::None;
    eMoment l_eOut = eMoment::None;
    if (!m_bDone && f_Mark() > m_fAt + m_fHalf) { m_bDone = true; l_eOut = eMoment::Miss; }
    if (f_Mark() >= 1.0f) { m_nNow++; m_bDone = false; }
    return l_eOut;
}

void cJobMoment::f_Draw(std::vector<sJobSprite>& l_vOut, float l_fY) const {
    if (!f_Runs()) return;
    const float l_fA = m_bDone ? 0.35f : 1.0f, l_fX0 = 350.0f - g_fBarW * 0.5f;
    l_vOut.push_back({work_art::g_pszTrack, 350.0f, l_fY, g_fBarW + 10.0f, 28.0f, 0.0f, l_fA});
    l_vOut.push_back({work_art::g_pszGood, l_fX0 + m_fAt * g_fBarW, l_fY, m_fHalf * 2.0f * g_fBarW, 20.0f, 0.0f, l_fA});
    l_vOut.push_back({work_art::g_pszPerfect, l_fX0 + m_fAt * g_fBarW, l_fY, m_fHalf * 2.0f * m_fPerfect * g_fBarW, 20.0f, 0.0f, l_fA});
    if (!m_bDone) l_vOut.push_back({work_art::g_pszMark, l_fX0 + f_Mark() * g_fBarW, l_fY, m_bHold && m_bHeld ? 13.0f : 8.0f, 40.0f});
}

}  // namespace toms
