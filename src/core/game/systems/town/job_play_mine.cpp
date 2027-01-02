// job_play_mine.cpp -- see job_play_mine.h.
#include "job_play_mine.h"

#include "field_keys.h"
#include "work_names.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>

namespace toms {
namespace {

constexpr float g_fPi = 3.14159265f;
constexpr float g_fRestS = 0.6f;                      // left alone so long, a rock begins to close again
constexpr float g_fHot = 0.62f;                       // from here on it glows, shakes and says so
constexpr float g_fSpot = 60.0f, g_fKegR = 62.0f;     // so near a tap counts
constexpr float g_fNextS = 0.45f, g_fInS = 0.18f, g_fFlyS = 0.36f, g_fStunS = 0.9f, g_fBlowS = 0.13f;   // seconds: until the next rock, its fall, the halves', nothing to be done after an explosion, a blow
const glm::vec2 g_v2Keg(69.0f, 104.0f);

struct sPlaces { std::vector<glm::vec2> m_vRocks, m_vKegs; float m_fWide; };   // the kegs stand where no rock is
const sPlaces g_arrPlaces[] = {
    {{{140, 262}, {350, 236}, {560, 262}}, {{245, 356}, {455, 356}}, 158.0f},
    {{{118, 288}, {275, 208}, {425, 288}, {582, 208}}, {{275, 352}, {582, 352}}, 144.0f},
    {{{98, 208}, {228, 300}, {350, 200}, {472, 300}, {602, 208}}, {{98, 352}, {602, 352}}, 132.0f},
};

}  // namespace

cMinePlay::cMinePlay(const nlohmann::json& l_jR, uint32_t l_uSeed) : m_oRng(l_uSeed) {
    const sPlaces& l_oP = g_arrPlaces[std::clamp(l_jR.value(field::g_pszRocks, 3), 3, 5) - 3];
    m_iTapsEach = std::max(1, l_jR.value(field::g_pszTaps, 7));
    m_iSpotTaps = l_jR.value(field::g_pszSpotTaps, 0);
    m_iGoal = std::max(1, l_jR.value(field::g_pszOpened, 8));
    m_fHeatEach = 1.0f / (float)std::max(2, l_jR.value(field::g_pszHeatTaps, 9));
    m_fCool = l_jR.value(field::g_pszCool, 0.4f);
    m_fDecay = std::max(0.0f, l_jR.value(field::g_pszDecay, 0.0f));
    m_fSeconds = std::max(1.0f, l_jR.value(field::g_pszSeconds, 22.0f));
    m_fKegEvery = std::max(1000, l_jR.value(field::g_pszKegMs, 7000)) / 1000.0f;
    m_fKegStay = std::max(500, l_jR.value(field::g_pszKegStayMs, 2600)) / 1000.0f;
    m_fKegIn = m_fKegEvery * 0.7f;
    m_vKegAt = l_oP.m_vKegs;
    m_v2Size = {l_oP.m_fWide, l_oP.m_fWide * 0.82f};
    for (const glm::vec2& l_v2 : l_oP.m_vRocks) {
        sRock l_oR;
        l_oR.m_v2At = l_v2;
        l_oR.m_fIn = 1.0f;   // (the first ones stand already)
        f_MoveSpot(l_oR);
        m_vRocks.push_back(l_oR);
    }
    m_iAim = (int)m_vRocks.size() / 2;
}

int cMinePlay::f_Score() const { return std::clamp(m_iGot * 100 / m_iGoal, 0, 100); }
float cMinePlay::f_Left() const { return std::clamp(1.0f - m_fTime / m_fSeconds, 0.0f, 1.0f); }
std::string cMinePlay::f_Count() const { return std::to_string(std::min(m_iGot, m_iGoal)) + "/" + std::to_string(m_iGoal); }

void cMinePlay::f_MoveSpot(sRock& l_oR) {
    const float l_fA = std::uniform_real_distribution<float>(0.0f, 2.0f * g_fPi)(m_oRng);
    l_oR.m_v2Spot = {std::cos(l_fA) * m_v2Size.x * 0.24f, std::sin(l_fA) * m_v2Size.y * 0.2f};
}

// ---- the player ----

void cMinePlay::f_Tap(float l_fX, float l_fY) {
    if (f_Over() || m_fStun > 0.0f) return;
    const glm::vec2 l_v2(l_fX, l_fY);
    if (m_fKeg >= 0.0f && glm::distance(l_v2, m_vKegAt[m_nKeg]) < g_fKegR) { f_LightKeg(); return; }
    int l_iBest = -1;
    float l_fBest = g_fSpot;
    for (size_t l_nI = 0; l_nI < m_vRocks.size(); l_nI++)
        if (const float l_fD = glm::distance(l_v2, m_vRocks[l_nI].m_v2At + m_vRocks[l_nI].m_v2Spot); m_vRocks[l_nI].f_Stands() && l_fD < l_fBest) { l_fBest = l_fD; l_iBest = (int)l_nI; }
    if (l_iBest >= 0) f_Hit((size_t)l_iBest);
}

void cMinePlay::f_Press() {
    if (f_Over() || m_fStun > 0.0f) return;
    if (m_iAim < 0) { if (m_fKeg >= 0.0f) f_LightKeg(); }
    else if (m_vRocks[(size_t)m_iAim].f_Stands()) f_Hit((size_t)m_iAim);
}

void cMinePlay::f_Choose(int l_iWay) {
    const float l_fFrom = m_iAim < 0 ? m_vKegAt[m_nKeg].x : m_vRocks[(size_t)m_iAim].m_v2At.x;
    float l_fBest = 1e9f;
    int l_iTo = m_iAim;
    const auto l_fnTry = [&](int l_iWho, float l_fX) { if (const float l_fD = (l_fX - l_fFrom) * (float)l_iWay; l_iWho != m_iAim && l_fD > 0.0f && l_fD < l_fBest) { l_fBest = l_fD; l_iTo = l_iWho; } };
    for (size_t l_nI = 0; l_nI < m_vRocks.size(); l_nI++) l_fnTry((int)l_nI, m_vRocks[l_nI].m_v2At.x);
    if (m_fKeg >= 0.0f) l_fnTry(-1, m_vKegAt[m_nKeg].x + (float)l_iWay * 2.0f);   // (it may stand just under a rock)
    m_iAim = l_iTo;
}

void cMinePlay::f_Hit(size_t l_nRock) {
    sRock& l_oR = m_vRocks[l_nRock];
    m_iAim = (int)l_nRock;
    m_fStruck = 0.0f;
    l_oR.m_iTaps++;
    l_oR.m_fDone += 1.0f;
    l_oR.m_fSince = 0.0f;
    l_oR.m_fHeat += m_fHeatEach;
    const glm::vec2 l_v2At = l_oR.m_v2At + l_oR.m_v2Spot;
    f_Cue(eJobCue::Hit, l_v2At.x, l_v2At.y);
    if (l_oR.m_fDone >= (float)m_iTapsEach - 0.01f) { f_Open(l_oR, false); return; }
    if (l_oR.m_fHeat >= 0.999f) {   // too long at it: the rock and its ore are lost, and one more
        f_Cue(eJobCue::Boom, l_oR.m_v2At.x, l_oR.m_v2At.y);
        m_iGot = std::max(0, m_iGot - 1);
        m_fStun = g_fStunS;
        l_oR.m_fIn = -g_fNextS - g_fStunS;
        return;
    }
    if (l_oR.m_fHeat >= g_fHot && !l_oR.m_bWarned) { l_oR.m_bWarned = true; f_Cue(eJobCue::Hot, l_oR.m_v2At.x, l_oR.m_v2At.y - m_v2Size.y * 0.4f); }
    if (m_iSpotTaps > 0 && l_oR.m_iTaps % m_iSpotTaps == 0) f_MoveSpot(l_oR);
}

void cMinePlay::f_Open(sRock& l_oR, bool l_bByKeg) {
    m_iGot++;
    l_oR.m_fHalves = 0.0f;
    l_oR.m_fIn = -g_fNextS;
    f_Cue(l_bByKeg ? eJobCue::Land : eJobCue::Good, l_oR.m_v2At.x, l_oR.m_v2At.y);
}

void cMinePlay::f_LightKeg() {
    f_Cue(eJobCue::Blast, m_vKegAt[m_nKeg].x, m_vKegAt[m_nKeg].y - 20.0f);
    m_fKeg = -1.0f;
    m_fKegIn = m_fKegEvery;
    if (m_iAim < 0) m_iAim = (int)m_vRocks.size() / 2;
    for (sRock& l_oR : m_vRocks) if (l_oR.f_Stands()) f_Open(l_oR, true);
}

// ---- time ----

void cMinePlay::f_Step(float l_fDt) {
    m_fStruck += l_fDt;
    for (sRock& l_oR : m_vRocks) if (l_oR.m_fHalves >= 0.0f && (l_oR.m_fHalves += l_fDt) > 1.0f) l_oR.m_fHalves = -1.0f;
    if (f_Over()) return;
    m_fTime += l_fDt;
    m_fStun = std::max(0.0f, m_fStun - l_fDt);
    for (sRock& l_oR : m_vRocks) {
        const bool l_bStood = l_oR.f_Stands(), l_bDown = l_oR.m_fIn >= g_fInS;
        l_oR.m_fIn += l_fDt;
        if (!l_bStood && l_oR.f_Stands()) { l_oR.m_iTaps = 0; l_oR.m_fDone = 0.0f; l_oR.m_fHeat = 0.0f; l_oR.m_bWarned = false; f_MoveSpot(l_oR); }
        if (!l_bDown && l_oR.m_fIn >= g_fInS) f_Cue(eJobCue::LogIn, l_oR.m_v2At.x, l_oR.m_v2At.y + m_v2Size.y * 0.45f);
        if ((l_oR.m_fSince += l_fDt) > 0.25f) l_oR.m_fHeat = std::max(0.0f, l_oR.m_fHeat - m_fCool * l_fDt);   // left alone
        if (l_oR.m_fSince > g_fRestS) l_oR.m_fDone = std::max(0.0f, l_oR.m_fDone - m_fDecay * l_fDt);
        if (l_oR.m_fHeat < g_fHot * 0.7f) l_oR.m_bWarned = false;
    }
    if (m_fKeg >= 0.0f) {
        if ((m_fKeg += l_fDt) > m_fKegStay) { m_fKeg = -1.0f; m_fKegIn = m_fKegEvery; if (m_iAim < 0) m_iAim = (int)m_vRocks.size() / 2; }   // its fuse went out
    } else if ((m_fKegIn -= l_fDt) <= 0.0f && m_fTime + 1.2f < m_fSeconds) {
        m_nKeg = m_oRng() % m_vKegAt.size();
        m_fKeg = 0.0f;
        f_Cue(eJobCue::Keg, m_vKegAt[m_nKeg].x, m_vKegAt[m_nKeg].y);
    }
    if (m_iSteer != 0 && m_iSteer != m_iWasSteer) f_Choose(m_iSteer);
    m_iWasSteer = m_iSteer;
}

// ---- its pictures ----

glm::vec2 cMinePlay::f_AimAt() const { return m_iAim < 0 ? m_vKegAt[m_nKeg] : m_vRocks[(size_t)m_iAim].m_v2At + m_vRocks[(size_t)m_iAim].m_v2Spot; }

void cMinePlay::f_DrawBar(std::vector<sJobSprite>& l_vOut, glm::vec2 l_v2At, float l_fShare, const char* l_pszArt) const {
    const float l_fWide = m_v2Size.x * 0.72f, l_fIs = l_fWide * std::clamp(l_fShare, 0.0f, 1.0f);
    l_vOut.push_back({work_art::g_pszTrack, l_v2At.x, l_v2At.y, l_fWide + 6.0f, 13.0f});
    if (l_fIs > 1.0f) l_vOut.push_back({l_pszArt, l_v2At.x - (l_fWide - l_fIs) * 0.5f, l_v2At.y, l_fIs, 8.0f});
}

void cMinePlay::f_DrawRock(std::vector<sJobSprite>& l_vOut, const sRock& l_oR) const {
    const float l_fW = m_v2Size.x, l_fH = m_v2Size.y;
    if (l_oR.m_fHalves >= 0.0f) {   // the one before: its halves fly apart, its ore to be seen, and fade
        const float l_fT = std::min(1.0f, l_oR.m_fHalves / g_fFlyS), l_fAlpha = std::clamp((0.95f - l_oR.m_fHalves) / 0.35f, 0.0f, 1.0f);
        for (const float l_fSide : {-1.0f, 1.0f})
            l_vOut.push_back({l_fSide < 0 ? work_art::g_pszRockLeft : work_art::g_pszRockRight, l_oR.m_v2At.x + l_fSide * (14.0f + l_fT * 62.0f), l_oR.m_v2At.y - std::sin(l_fT * g_fPi) * 40.0f + l_fT * 26.0f, l_fW * 0.42f, l_fW * 0.7f, l_fSide * l_fT * 80.0f, l_fAlpha});
    }
    if (!l_oR.f_Stands()) return;
    const float l_fIn = std::min(1.0f, l_oR.m_fIn / g_fInS), l_fHot = std::clamp((l_oR.m_fHeat - 0.25f) / 0.75f, 0.0f, 1.0f);
    const float l_fShake = (l_oR.m_fSince < 0.2f ? std::sin(l_oR.m_fSince * 70.0f) * 5.0f * (1.0f - l_oR.m_fSince * 5.0f) : 0.0f) + (l_oR.m_fHeat >= g_fHot ? std::sin(m_fTime * 58.0f) * 3.5f * l_fHot : 0.0f);
    const glm::vec2 l_v2At(l_oR.m_v2At.x + l_fShake, l_oR.m_v2At.y - (1.0f - l_fIn * l_fIn) * 90.0f);
    l_vOut.push_back({work_art::g_pszShadow, l_oR.m_v2At.x, l_oR.m_v2At.y + l_fH * 0.46f, l_fW * 1.25f, l_fH * 0.3f, 0.0f, 0.8f * l_fIn});
    l_vOut.push_back({work_art::g_pszRock, l_v2At.x, l_v2At.y, l_fW, l_fH, l_fShake * 0.5f, 0.3f + 0.7f * l_fIn});
    if (l_fHot > 0.0f) l_vOut.push_back({work_art::g_pszGlow, l_v2At.x, l_v2At.y, l_fW * 1.5f, l_fH * 1.6f, 0.0f, std::min(1.0f, l_fHot * (l_oR.m_fHeat >= g_fHot ? 1.0f + 0.25f * std::sin(m_fTime * 22.0f) : 0.8f))});
    if (l_oR.m_fHeat >= g_fHot) l_vOut.push_back({work_art::g_pszGlow, l_v2At.x, l_v2At.y, l_fW * 1.1f, l_fH * 1.2f, 0.0f, l_fHot});
    const float l_fPulse = 1.0f + 0.12f * std::sin(m_fTime * 9.0f);
    l_vOut.push_back({work_art::g_pszRing, l_v2At.x + l_oR.m_v2Spot.x, l_v2At.y + l_oR.m_v2Spot.y, 58.0f * l_fPulse, 58.0f * l_fPulse, 0.0f, l_fIn});
    l_vOut.push_back({work_art::g_pszSparkle, l_v2At.x + l_oR.m_v2Spot.x, l_v2At.y + l_oR.m_v2Spot.y, 34.0f, 34.0f, 0.0f, 0.9f * l_fIn});
    if (l_oR.m_fDone > 0.05f) f_DrawBar(l_vOut, {l_oR.m_v2At.x, l_oR.m_v2At.y + l_fH * 0.5f + 8.0f}, l_oR.m_fDone / (float)m_iTapsEach, l_oR.m_fSince > g_fRestS && std::sin(m_fTime * 16.0f) < 0.0f ? work_art::g_pszGood : work_art::g_pszPerfect);
    if (l_oR.m_fHeat > 0.02f) f_DrawBar(l_vOut, {l_oR.m_v2At.x, l_oR.m_v2At.y + l_fH * 0.5f + 23.0f}, l_oR.m_fHeat, work_art::g_pszHot);
}

void cMinePlay::f_Draw(std::vector<sJobSprite>& l_vOut) const {
    for (const sRock& l_oR : m_vRocks) f_DrawRock(l_vOut, l_oR);
    if (m_fKeg >= 0.0f) {   // it drops in, its fuse burns; it blinks before it goes
        const glm::vec2 l_v2At = m_vKegAt[m_nKeg];
        const float l_fIn = std::min(1.0f, m_fKeg / 0.2f), l_fLeft = m_fKegStay - m_fKeg, l_fAlpha = l_fLeft < 0.7f && std::sin(l_fLeft * 30.0f) < 0.0f ? 0.45f : 1.0f;
        l_vOut.push_back({work_art::g_pszShadow, l_v2At.x, l_v2At.y + 48.0f, 96.0f, 24.0f, 0.0f, 0.8f * l_fAlpha});
        l_vOut.push_back({work_art::g_pszGlow, l_v2At.x, l_v2At.y, 170.0f, 170.0f, 0.0f, (0.55f + 0.25f * std::sin(m_fTime * 10.0f)) * l_fAlpha});
        l_vOut.push_back({work_art::g_pszKeg, l_v2At.x, l_v2At.y - (1.0f - l_fIn * l_fIn) * 80.0f, g_v2Keg.x, g_v2Keg.y, std::sin(m_fTime * 11.0f) * 3.0f, l_fAlpha});
        l_vOut.push_back({work_art::g_pszSparkle, l_v2At.x + 2.0f, l_v2At.y - 48.0f, 34.0f + 12.0f * std::sin(m_fTime * 31.0f), 34.0f + 12.0f * std::sin(m_fTime * 31.0f), m_fTime * 200.0f, l_fAlpha});
    }
    const float l_fUp = std::clamp(m_fStruck / g_fBlowS - 0.3f, 0.0f, 1.0f);   // down at once with the tap, then up again
    const float l_fTurn = -28.0f + 58.0f * l_fUp + std::sin(m_fTime * 2.6f) * 2.0f, l_fA = l_fTurn * g_fPi / 180.0f;
    const glm::vec2 l_v2Hand = f_AimAt() + glm::vec2(74.0f, 74.0f);
    if (m_fStun <= 0.0f) l_vOut.push_back({work_art::g_pszPickaxe, l_v2Hand.x + std::sin(l_fA) * 62.0f, l_v2Hand.y - std::cos(l_fA) * 62.0f, 58.0f, 124.0f, l_fTurn});
}

}  // namespace toms
