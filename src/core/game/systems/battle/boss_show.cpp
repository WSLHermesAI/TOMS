// boss_show.cpp -- see boss_show.h.
#include "boss_show.h"

#include "field_keys.h"   // toms::field: every data field by its constant

#include <algorithm>
#include <utility>

namespace {
glm::vec3 f_Vec3(const nlohmann::json& l_jIn, const char* l_pszField) {
    const auto l_oIt = l_jIn.find(l_pszField);
    if (l_oIt == l_jIn.end() || !l_oIt->is_array() || l_oIt->size() < 3) return glm::vec3(0.0f);
    return {(*l_oIt)[0].get<float>(), (*l_oIt)[1].get<float>(), (*l_oIt)[2].get<float>()};
}
}  // namespace

void toms::cBossShow::f_SetRules(const nlohmann::json& l_jBossIntro) {
    m_jEntrances = l_jBossIntro.value(field::g_pszEntrances, nlohmann::json::object());
    const nlohmann::json l_jAgain = l_jBossIntro.value(field::g_pszAgain, nlohmann::json::object());
    m_iAgainMs = l_jAgain.value(field::g_pszMs, 0);
    m_iAgainRevealMs = l_jAgain.value(field::g_pszRevealMs, 0);
}

void toms::cBossShow::f_Start() {
    m_jRow = m_jPhase = nullptr;
    m_bAgain = false;
    m_iFoe = -1;
    m_oLook = sPhaseLook{};
}

void toms::cBossShow::f_Meet(const std::string& l_strBoss, const std::string& l_strEntrance) {
    m_bAgain = !m_setMet.insert(l_strBoss).second;
    const auto l_oIt = m_jEntrances.find(l_strEntrance);
    m_jRow = l_oIt != m_jEntrances.end() && l_oIt->is_object() ? *l_oIt : nlohmann::json();
}

bool toms::cBossShow::f_Falls(const std::string& l_strEntrance) const {
    const auto l_oIt = m_jEntrances.find(l_strEntrance);
    return l_oIt != m_jEntrances.end() && l_oIt->is_object() && l_oIt->value(field::g_pszFall, false);
}

int toms::cBossShow::f_IntroMs(int l_iMs) const { return m_bAgain && m_iAgainMs > 0 ? std::min(l_iMs, m_iAgainMs) : l_iMs; }

int toms::cBossShow::f_RevealMs(int l_iMs) const { return m_bAgain && m_iAgainRevealMs > 0 ? std::min(l_iMs, m_iAgainRevealMs) : l_iMs; }

toms::sEntrancePose toms::cBossShow::f_Pose(float l_fT) const {
    sEntrancePose l_oP;
    if (!m_jRow.is_object()) return l_oP;
    const float l_fLand = std::max(0.05f, m_jRow.value(field::g_pszLandAt, 1.0f)), l_fDone = std::clamp(l_fT / l_fLand, 0.0f, 1.0f);
    const float l_fLeft = m_jRow.value(field::g_pszFall, false) ? 1.0f - l_fDone * l_fDone : (1.0f - l_fDone) * (1.0f - l_fDone);
    l_oP.m_v3Off = f_Vec3(m_jRow, field::g_pszFrom) * l_fLeft;
    l_oP.m_fLeanDeg = m_jRow.value(field::g_pszLeanDeg, 0.0f) * l_fLeft;
    return l_oP;
}

const nlohmann::json* toms::cBossShow::f_Lands(float l_fBefore, float l_fAfter) const {
    if (!m_jRow.is_object()) return nullptr;
    const float l_fLand = std::clamp(m_jRow.value(field::g_pszLandAt, 1.0f), 0.05f, 1.0f);
    return l_fBefore < l_fLand && l_fAfter >= l_fLand ? &m_jRow : nullptr;
}

void toms::cBossShow::f_Queue(int l_iFoe, const nlohmann::json& l_jPhase) {
    m_iFoe = l_iFoe;
    m_jPhase = l_jPhase;
}

nlohmann::json toms::cBossShow::f_Take() {
    m_iFoe = -1;
    m_oLook.m_bOn = true;
    m_oLook.m_v3Glow = f_Vec3(m_jPhase, field::g_pszGlow);
    m_oLook.m_fMoon = m_jPhase.value(field::g_pszMoon, 1.0f);
    return std::exchange(m_jPhase, nlohmann::json());
}
