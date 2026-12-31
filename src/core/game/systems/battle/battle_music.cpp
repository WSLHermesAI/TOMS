// battle_music.cpp -- see battle_music.h.
#include "battle_music.h"

#include "field_keys.h"   // toms::field: every data field by its constant

#include <algorithm>
#include <vector>

namespace {
std::string f_Key(const nlohmann::json& l_jIn, const char* l_pszList, const std::string& l_strName) {
    const auto l_oItList = l_jIn.find(l_pszList);
    return l_oItList == l_jIn.end() || !l_oItList->is_object() || l_strName.empty() ? std::string() : l_oItList->value(l_strName, std::string());
}
}  // namespace

void toms::cBattleMusic::f_SetRules(const nlohmann::json& l_jMusic) {
    m_jRules = l_jMusic.is_object() ? l_jMusic : nlohmann::json::object();
    const nlohmann::json l_jDuck = m_jRules.value(field::g_pszDuck, nlohmann::json::object()), l_jLow = m_jRules.value(field::g_pszLowHp, nlohmann::json::object());
    m_iFadeMs = m_jRules.value(field::g_pszFadeInMs, 400);
    m_iSecondFadeMs = m_jRules.value(field::g_pszSecondFadeInMs, m_iFadeMs);
    m_fDuck = std::clamp(l_jDuck.value(field::g_pszLevel, 1.0f), 0.0f, 1.0f);
    m_iDuckInMs = std::max(1, l_jDuck.value(field::g_pszInMs, 200));
    m_iDuckOutMs = std::max(1, l_jDuck.value(field::g_pszOutMs, 600));
    m_fLowHp = l_jLow.value(field::g_pszBelow, 0.0f);
    m_strBeat = l_jLow.value(field::g_pszSound, std::string());
    m_iBeatEveryMs = std::max(200, l_jLow.value(field::g_pszEveryMs, 1000));
}

void toms::cBattleMusic::f_Start() {
    m_bSecond = false;
    m_fLevel = 1.0f;
    m_iBeatMs = 0;
}

std::string toms::cBattleMusic::f_Track(const sMusicScene& l_oS) {
    if (l_oS.m_jOwn.is_string()) return l_oS.m_jOwn.get<std::string>();
    if (l_oS.m_jOwn.is_object()) {
        const std::string l_strLow = l_oS.m_jOwn.value(field::g_pszLow, std::string());
        m_bSecond = m_bSecond || (!l_strLow.empty() && l_oS.m_fBossHp <= l_oS.m_jOwn.value(field::g_pszLowAt, 0.5f));
        const std::string l_strOwn = m_bSecond ? l_strLow : l_oS.m_jOwn.value(field::g_pszStart, std::string());
        if (!l_strOwn.empty()) return l_strOwn;
    }
    if (const std::string l_strTier = f_Key(m_jRules, field::g_pszBoss, l_oS.m_strTier); !l_strTier.empty()) return l_strTier;
    if (const std::string l_strLook = f_Key(m_jRules, field::g_pszByLook, l_oS.m_strLook); !l_strLook.empty()) return l_strLook;
    return m_jRules.value(field::g_pszNormal, std::string());
}

toms::sMusicNow toms::cBattleMusic::f_Update(int l_iDtMs, bool l_bIntroduced, float l_fHeroHp, bool l_bFighting) {
    sMusicNow l_oN;
    const float l_fStep = (1.0f - m_fDuck) * (float)l_iDtMs / (float)(l_bIntroduced ? m_iDuckInMs : m_iDuckOutMs);
    m_fLevel = l_bIntroduced ? std::max(m_fDuck, m_fLevel - l_fStep) : std::min(1.0f, m_fLevel + l_fStep);
    l_oN.m_fLevel = m_fLevel;
    l_oN.m_bDull = l_bFighting && l_fHeroHp > 0.0f && l_fHeroHp < m_fLowHp;
    if (!l_oN.m_bDull) m_iBeatMs = 0;   // (the first beat comes at once)
    else {
        m_iBeatMs -= l_iDtMs;
        l_oN.m_bHeartbeat = m_iBeatMs < 0;
        if (l_oN.m_bHeartbeat) m_iBeatMs += m_iBeatEveryMs;
    }
    return l_oN;
}

std::string toms::cBattleMusic::f_Result(bool l_bWon) {
    const nlohmann::json l_jResult = m_jRules.value(field::g_pszResult, nlohmann::json::object());
    const auto l_oIt = l_jResult.find(l_bWon ? field::g_pszWin : field::g_pszLose);
    if (l_oIt == l_jResult.end()) return {};
    if (l_oIt->is_string()) return l_oIt->get<std::string>();
    std::vector<std::string> l_vKeys;
    for (const nlohmann::json& l_jKey : *l_oIt)
        if (l_jKey.is_string() && (l_oIt->size() == 1 || l_jKey.get<std::string>() != m_strLastResult)) l_vKeys.push_back(l_jKey.get<std::string>());
    if (l_vKeys.empty()) return {};
    m_strLastResult = l_vKeys[m_oDice() % l_vKeys.size()];
    return m_strLastResult;
}
