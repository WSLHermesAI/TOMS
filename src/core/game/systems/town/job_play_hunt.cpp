// job_play_hunt.cpp -- see job_play_hunt.h.
#include "job_play_hunt.h"

#include "field_keys.h"
#include "work_names.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>

namespace toms {
namespace {

constexpr float g_fPi = 3.14159265f;
constexpr float g_fRustleS = 0.45f, g_fFallS = 0.75f;   // the bush before it comes out; the animal hit
constexpr float g_fShort = 0.45f;                                        // drawn less than this, the arrow falls short
constexpr float g_fAimSpeed = 560.0f;                                    // pixels a second, with the arrow keys
constexpr float g_fEdge = 90.0f;                                         // so far outside the field it begins and ends
constexpr float g_fSpare = 20.0f;                                        // an arrow so near still hits
const glm::vec2 g_v2Bow(350.0f, 372.0f);

const sHuntAnimal g_arrAnimals[] = {
    {work_art::g_pszRabbit, 112.0f, 75.0f, 26.0f, 3.4f}, {work_art::g_pszPheasant, 126.0f, 91.0f, 9.0f, 5.0f},
    {work_art::g_pszDeer, 174.0f, 165.0f, 26.0f, 2.4f},  {work_art::g_pszFox, 172.0f, 68.0f, 13.0f, 3.6f},
    {work_art::g_pszBoar, 164.0f, 100.0f, 10.0f, 4.2f},  {work_art::g_pszWolf, 180.0f, 98.0f, 15.0f, 3.4f},
};

float f_Pair(const nlohmann::json& l_jRules, const char* l_pszKey, size_t l_nAt, float l_fElse) {   // milliseconds -> seconds
    const auto l_it = l_jRules.find(l_pszKey);
    return (l_it != l_jRules.end() && l_it->is_array() && l_it->size() > l_nAt ? (*l_it)[l_nAt].get<float>() : l_fElse) / 1000.0f;
}

}  // namespace

cHuntPlay::cHuntPlay(const nlohmann::json& l_jR, uint32_t l_uSeed) : m_oRng(l_uSeed) {
    m_iCount = std::max(1, l_jR.value(field::g_pszCount, 8));
    m_fStand0 = f_Pair(l_jR, field::g_pszStandMs, 0, 0.0f);
    m_fStand1 = f_Pair(l_jR, field::g_pszStandMs, 1, 0.0f);
    m_fRun0 = f_Pair(l_jR, field::g_pszCrossMs, 0, 1600.0f);
    m_fRun1 = f_Pair(l_jR, field::g_pszCrossMs, 1, 1200.0f);
    m_fWait0 = f_Pair(l_jR, field::g_pszWaitMs, 0, 500.0f);
    m_fWait1 = std::max(m_fWait0 + 0.01f, f_Pair(l_jR, field::g_pszWaitMs, 1, 1300.0f));
    m_fQuick = l_jR.value(field::g_pszQuickMs, 900) / 1000.0f;
    m_fDrawS = std::max(50, l_jR.value(field::g_pszDrawMs, 650)) / 1000.0f;
    m_fFly0 = f_Pair(l_jR, field::g_pszFlyMs, 0, 300.0f);
    m_fFly1 = f_Pair(l_jR, field::g_pszFlyMs, 1, 800.0f);
    m_fReload = l_jR.value(field::g_pszReloadMs, 350) / 1000.0f;
    if (const auto l_it = l_jR.find(field::g_pszAnimals); l_it != l_jR.end())
        for (const nlohmann::json& l_j : *l_it) for (const sHuntAnimal& l_oA : g_arrAnimals) if (l_j == l_oA.m_pszName) m_vKinds.push_back(&l_oA);
    if (m_vKinds.empty()) m_vKinds.push_back(&g_arrAnimals[0]);
    f_Next();
}

void cHuntPlay::f_Next() {
    const float l_fT = m_iCount > 1 ? (float)m_iDone / (float)(m_iCount - 1) : 0.0f;   // the last ones are the quickest
    const auto l_fnIn = [&](float l_fA, float l_fB) { return std::uniform_real_distribution<float>(l_fA, l_fB)(m_oRng); };
    m_pNow = m_vKinds[m_oRng() % m_vKinds.size()];
    m_iWay = m_oRng() & 1u ? 1 : -1;
    m_fStand = m_fStand0 + (m_fStand1 - m_fStand0) * l_fT;
    m_fStopX = m_fStand > 0.0f ? l_fnIn(150.0f, 550.0f) : 350.0f;
    m_fY = l_fnIn(268.0f, 322.0f);
    const float l_fCross = m_fRun0 + (m_fRun1 - m_fRun0) * l_fT, l_fShare = (m_iWay > 0 ? m_fStopX + g_fEdge : m_fFieldW + g_fEdge - m_fStopX) / (m_fFieldW + 2.0f * g_fEdge);
    m_fRunIn = l_fCross * l_fShare;
    m_fRunOut = l_fCross * (1.0f - l_fShare);
    m_fOut = -g_fRustleS - l_fnIn(m_fWait0, m_fWait1);
    m_bRustled = false;
}

void cHuntPlay::f_End() {
    m_iDone++;
    if (m_iDone < m_iCount) f_Next();
}

glm::vec2 cHuntPlay::f_At() const {
    const float l_fFrom = m_iWay > 0 ? -g_fEdge : m_fFieldW + g_fEdge, l_fTo = m_fFieldW - l_fFrom;
    const float l_fX = m_fOut < m_fRunIn ? l_fFrom + (m_fStopX - l_fFrom) * std::max(0.0f, m_fOut) / m_fRunIn
                     : m_fOut < m_fRunIn + m_fStand ? m_fStopX : m_fStopX + (l_fTo - m_fStopX) * std::min(1.0f, (m_fOut - m_fRunIn - m_fStand) / m_fRunOut);
    return {l_fX, m_fY - m_pNow->m_fH * 0.5f - (f_Runs() ? std::fabs(std::sin(m_fOut * m_pNow->m_fSteps * g_fPi)) * m_pNow->m_fHop : 0.0f)};
}

// ---- the player ----

void cHuntPlay::f_AimAt(float l_fX, float l_fY) { m_v2Aim = {std::clamp(l_fX, 0.0f, m_fFieldW), std::clamp(l_fY, 0.0f, g_v2Bow.y - 30.0f)}; }

void cHuntPlay::f_Tap(float l_fX, float l_fY) {
    m_bHeld = true;
    m_bKeys = false;
    f_AimAt(l_fX, l_fY);
}

void cHuntPlay::f_Finger(bool l_bDown, float l_fX, float l_fY) { if (l_bDown && m_bHeld && !m_bKeys) f_AimAt(l_fX, l_fY); }

void cHuntPlay::f_Press() { m_bHeld = m_bKeys = true; }

void cHuntPlay::f_Release() {
    const float l_fK = f_Drawn();
    const bool l_bShoots = m_bDraws && m_iDone < m_iCount;
    m_bHeld = m_bDraws = m_bFull = false;
    if (!l_bShoots) return;
    m_bShort = l_fK < g_fShort;
    m_v2To = m_bShort ? g_v2Bow + (m_v2Aim - g_v2Bow) * (0.25f + 0.5f * l_fK) : m_v2Aim;
    m_fFly = m_fFly0 + (m_fFly1 - m_fFly0) * (1.0f - l_fK);
    m_fShot = 0.0f;
    m_bFlies = true;
    m_bHit = false;
    f_Cue(eJobCue::Shoot, g_v2Bow.x, g_v2Bow.y);
}

void cHuntPlay::f_Land() {
    m_bFlies = false;
    const glm::vec2 l_v2At = f_Out() ? f_At() : glm::vec2(-9999.0f);
    if (m_bShort || std::fabs(m_v2To.x - l_v2At.x) > m_pNow->m_fW * 0.5f + g_fSpare || std::fabs(m_v2To.y - l_v2At.y) > m_pNow->m_fH * 0.5f + g_fSpare) {
        f_Cue(eJobCue::Stray, m_v2To.x, m_v2To.y);
        return;
    }
    const bool l_bQuick = m_fOut <= m_fQuick;
    m_bHit = true;
    m_iPoints += l_bQuick ? 100 : 70;
    m_v2Fell = l_v2At;
    m_pFell = m_pNow;
    m_iFellWay = m_iWay;
    m_fFalls = 0.0f;
    f_Cue(l_bQuick ? eJobCue::Perfect : eJobCue::Good, std::clamp(l_v2At.x, 0.0f, m_fFieldW), l_v2At.y);
    f_End();
}

// ---- time ----

float cHuntPlay::f_Left() const { return f_Out() ? std::clamp(1.0f - m_fOut / f_Stays(), 0.0f, 1.0f) : m_iDone < m_iCount ? 1.0f : 0.0f; }
std::string cHuntPlay::f_Count() const { return std::to_string(std::min(m_iDone + 1, m_iCount)) + "/" + std::to_string(m_iCount); }

void cHuntPlay::f_Step(float l_fDt) {
    m_fClock += l_fDt;
    m_fShot += l_fDt;
    if (m_fFalls >= 0.0f && (m_fFalls += l_fDt) > g_fFallS) m_fFalls = -1.0f;
    if (m_bFlies && m_fShot >= m_fFly) f_Land();
    if (m_iDone >= m_iCount) { m_bDraws = false; return; }
    if (m_bHeld && !m_bDraws && !m_bFlies && m_fShot >= m_fReload) {
        m_bDraws = true;
        m_fDraw = 0.0f;
        f_Cue(eJobCue::Charge, g_v2Bow.x, g_v2Bow.y);
    }
    if (m_bDraws) m_fDraw += l_fDt;
    if (m_bDraws && !m_bFull && m_fDraw >= m_fDrawS) { m_bFull = true; f_Cue(eJobCue::Tap, m_v2Aim.x, m_v2Aim.y); }
    if (m_iSteer != 0) m_bKeys = true;
    if (m_bKeys) f_AimAt(m_v2Aim.x + (float)m_iSteer * g_fAimSpeed * l_fDt, m_fY - m_pNow->m_fH * 0.5f);
    const bool l_bWasRunning = f_Out() && f_Runs();
    const int l_iWas = (int)(m_fOut * m_pNow->m_fSteps);
    m_fOut += l_fDt;
    if (!m_bRustled && m_fOut >= -g_fRustleS) { m_bRustled = true; f_Cue(eJobCue::Rustle, m_iWay > 0 ? 20.0f : 680.0f, m_fY - 40.0f, m_iWay); }
    if (l_bWasRunning && (int)(m_fOut * m_pNow->m_fSteps) != l_iWas) if (const float l_fX = f_At().x; l_fX > 0.0f && l_fX < m_fFieldW) f_Cue(eJobCue::Run, l_fX, m_fY, m_iWay);
    if (m_fOut < f_Stays()) return;
    f_Cue(eJobCue::Flee, m_iWay > 0 ? 660.0f : 40.0f, m_fY - 30.0f, m_iWay);
    f_End();
}

// ---- its pictures ----

void cHuntPlay::f_Draw(std::vector<sJobSprite>& l_vOut) const {
    if (f_Out()) {
        const glm::vec2 l_v2At = f_At();
        const float l_fUp = (m_fY - m_pNow->m_fH * 0.5f - l_v2At.y) / m_pNow->m_fHop;
        const float l_fTurn = f_Runs() ? std::cos(m_fOut * m_pNow->m_fSteps * 2.0f * g_fPi) * -5.0f * (float)m_iWay : std::sin(m_fClock * 5.0f) * 1.2f;   // it leaps; standing it breathes
        l_vOut.push_back({work_art::g_pszShadow, l_v2At.x, m_fY + 2.0f, m_pNow->m_fW * (1.0f - 0.2f * l_fUp), 24.0f, 0.0f, 0.75f - 0.3f * l_fUp});
        l_vOut.push_back({m_pNow->m_pszName, l_v2At.x, l_v2At.y, m_pNow->m_fW * (float)m_iWay, m_pNow->m_fH, l_fTurn});
    }
    if (m_fFalls >= 0.0f) {   // hit: it goes down with the arrow in it, and fades
        const float l_fT = m_fFalls / g_fFallS;
        l_vOut.push_back({work_art::g_pszGlow, m_v2Fell.x, m_v2Fell.y - 40.0f * l_fT, 150.0f, 150.0f, 0.0f, 0.8f * (1.0f - l_fT)});
        const float l_fDown = std::min(1.0f, l_fT * 2.4f), l_fTurn = (float)m_iFellWay * 80.0f * l_fDown * l_fDown, l_fAlpha = std::clamp((1.0f - l_fT) * 2.5f, 0.0f, 1.0f);
        l_vOut.push_back({m_pFell->m_pszName, m_v2Fell.x, m_v2Fell.y + 24.0f * l_fDown, m_pFell->m_fW * (float)m_iFellWay, m_pFell->m_fH, l_fTurn, l_fAlpha});
        l_vOut.push_back({work_art::g_pszShaft, m_v2Fell.x, m_v2Fell.y + 24.0f * l_fDown - 18.0f, 74.0f, 8.0f, 90.0f + l_fTurn, l_fAlpha});
    }
    const glm::vec2 l_v2Way = m_v2To - g_v2Bow, l_v2Aims = m_v2Aim - g_v2Bow;
    const float l_fTurn = std::atan2(l_v2Way.y, l_v2Way.x) * 180.0f / g_fPi, l_fBow = std::atan2(l_v2Aims.y, l_v2Aims.x) * 180.0f / g_fPi;   // of the arrow on its way, of the bow: 0 to the right
    if (m_fShot < m_fFly + (m_bHit ? 0.0f : 0.5f)) {   // on its way, smaller far off; beside the animal it sticks in the ground
        const float l_fT = std::min(1.0f, m_fShot / m_fFly), l_fSize = 1.0f - 0.45f * l_fT;
        const glm::vec2 l_v2 = g_v2Bow + l_v2Way * l_fT - glm::vec2(0.0f, std::sin(l_fT * g_fPi) * 90.0f * m_fFly);   // in a bow
        l_vOut.push_back({work_art::g_pszShaft, l_v2.x, l_v2.y, 130.0f * l_fSize, 13.0f * l_fSize, l_fTurn + (l_fT >= 1.0f ? std::sin(m_fShot * 60.0f) * 4.0f * std::max(0.0f, 0.4f - m_fShot) : 0.0f), m_fShot > m_fFly ? std::max(0.0f, 1.0f - (m_fShot - m_fFly) / 0.5f) : 1.0f});
    }
    const float l_fLaid = std::clamp((m_fShot - m_fReload * 0.4f) / (m_fReload * 0.6f), 0.0f, 1.0f);   // the bow, and the next arrow on it
    const float l_fK = f_Drawn(), l_fShake = l_fK >= 1.0f ? std::sin(m_fClock * 47.0f) * 1.2f : 0.0f;
    if (m_bDraws || (m_bKeys && m_iDone < m_iCount)) {   // where the arrow will come down: the ring closes as the bow is drawn
        const float l_fW = 92.0f - 40.0f * l_fK;
        l_vOut.push_back({work_art::g_pszRing, m_v2Aim.x, m_v2Aim.y, l_fW, l_fW, 0.0f, 0.55f + 0.45f * l_fK});
        if (l_fK >= 1.0f) l_vOut.push_back({work_art::g_pszSparkle, m_v2Aim.x, m_v2Aim.y, 30.0f, 30.0f, m_fClock * 120.0f});
    }
    l_vOut.push_back({work_art::g_pszBow, g_v2Bow.x, g_v2Bow.y + 8.0f, 49.0f * (1.0f + 0.35f * l_fK), 216.0f * (1.0f - 0.1f * l_fK), l_fBow + l_fShake});
    if (l_fLaid > 0.0f && m_iDone < m_iCount && !m_bFlies) { const float l_fA = l_fBow * g_fPi / 180.0f, l_fOut = 38.0f - 46.0f * l_fK; l_vOut.push_back({work_art::g_pszShaft, g_v2Bow.x + std::cos(l_fA) * l_fOut, g_v2Bow.y + 8.0f + std::sin(l_fA) * l_fOut, 130.0f, 13.0f, l_fBow + l_fShake, l_fLaid}); }
    if (m_bDraws) {   // how far it is drawn: red falls short, green flies, gold is the quickest
        const float l_fWide = 150.0f, l_fIs = l_fWide * l_fK;
        l_vOut.push_back({work_art::g_pszTrack, g_v2Bow.x + 130.0f, g_v2Bow.y + 26.0f, l_fWide + 6.0f, 15.0f});
        if (l_fIs > 1.0f) l_vOut.push_back({l_fK < g_fShort ? work_art::g_pszHot : l_fK < 1.0f ? work_art::g_pszGood : work_art::g_pszPerfect, g_v2Bow.x + 130.0f - (l_fWide - l_fIs) * 0.5f, g_v2Bow.y + 26.0f, l_fIs, 10.0f});
    }
}

}  // namespace toms
