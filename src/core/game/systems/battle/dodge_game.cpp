// dodge_game.cpp -- see dodge_game.h.
#include "dodge_game.h"

#include "dodge_names.h"
#include "field_keys.h"
#include "ultimate_names.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>

namespace toms {
namespace {
constexpr float g_arrSlots[] = {-2.5f, -1.25f, 1.25f, 2.5f};   // where a rock may stand: never where he stands at first
constexpr float g_fLaneHalf = 3.0f;
constexpr int g_iLaunchMs = 480;                               // a wave leaves the monster so long before it strikes
constexpr float g_fUpPerMs = 1.0f / 450.0f, g_fDownPerMs = 1.0f / 700.0f;
constexpr float g_fLastWave = 2.0f;                            // the ultimate itself weighs as much as so many of the waves before it
}  // namespace

bool cDodgeGame::f_Load(const nlohmann::json& l_jFile) {
    m_mapDefs.clear();
    if (!l_jFile.is_object()) return false;
    const nlohmann::json l_jR = l_jFile.value(field::g_pszDodgeRules, nlohmann::json::object());
    m_iReadMs = std::max(0, l_jR.value(field::g_pszReadMs, m_iReadMs));
    m_iResultMs = std::max(0, l_jR.value(field::g_pszResultMs, m_iResultMs));
    m_fFailShare = std::clamp(l_jR.value(field::g_pszFailShare, m_fFailShare), 0.0f, 1.0f);
    m_fRunSpeed = std::max(0.5f, l_jR.value(field::g_pszRunSpeed, m_fRunSpeed));
    m_fCover = std::max(0.1f, l_jR.value(field::g_pszCover, m_fCover));
    bool l_bOk = true;
    const nlohmann::json l_jAll = l_jFile.value(field::g_pszUltimates, nlohmann::json::object());
    for (const auto& l_oIt : l_jAll.items()) {
        const auto l_itD = l_oIt.value().find(field::g_pszDodge);
        if (l_itD == l_oIt.value().end()) continue;
        const std::string l_strKind = l_itD->value(field::g_pszKind, std::string());
        sDodgeDef l_oD;
        l_oD.m_eKind = l_strKind == dodge_kind::g_pszMash ? eDodgeKind::Mash : l_strKind == dodge_kind::g_pszDraw ? eDodgeKind::Draw : l_strKind == dodge_kind::g_pszHide ? eDodgeKind::Hide : eDodgeKind::None;
        l_oD.m_iTaps = std::max(1, l_itD->value(field::g_pszDodgeTaps, l_oD.m_iTaps));
        l_oD.m_iWaves = std::clamp(l_itD->value(field::g_pszWaves, l_oD.m_iWaves), 1, (int)std::size(g_arrSlots));
        l_oD.m_iMs = std::max(500, l_itD->value(l_oD.m_eKind == eDodgeKind::Hide ? field::g_pszWaveMs : field::g_pszMs, l_oD.m_eKind == eDodgeKind::Hide ? 2600 : l_oD.m_iMs));
        l_oD.m_vShapes = l_itD->value(field::g_pszShapes, std::vector<std::string>());
        bool l_bGood = l_oD.m_eKind != eDodgeKind::None && (l_oD.m_eKind != eDodgeKind::Draw || !l_oD.m_vShapes.empty());
        for (const std::string& l_strS : l_oD.m_vShapes) l_bGood = l_bGood && !f_ShapeCorners(l_strS).empty();
        if (l_bGood) m_mapDefs[l_oIt.key()] = l_oD;
        else std::fprintf(stderr, "[dodge] boss_ultimates.json: \"%s\" has a dodge that cannot be played\n", l_oIt.key().c_str());
        l_bOk = l_bOk && l_bGood;
    }
    return l_bOk;
}

const sDodgeDef* cDodgeGame::f_Find(const std::string& l_strMove) const {
    const auto l_it = m_mapDefs.find(l_strMove);
    return l_it == m_mapDefs.end() ? nullptr : &l_it->second;
}

bool cDodgeGame::f_Start(int l_iFoe, const std::string& l_strMove, uint32_t l_uSeed, int l_iExtraMs) {
    const sDodgeDef* l_pD = f_Find(l_strMove);
    if (!l_pD) return false;
    f_Stop();
    m_oDef = *l_pD;
    m_iFoe = l_iFoe;
    m_ePhase = eDodgePhase::Read;
    m_oDef.m_iMs += m_oDef.m_eKind == eDodgeKind::Hide ? l_iExtraMs / m_oDef.m_iWaves : l_iExtraMs;
    if (m_oDef.m_eKind == eDodgeKind::Draw) f_BeginShape();
    if (m_oDef.m_eKind != eDodgeKind::Hide) return true;
    std::vector<float> l_vSlots(std::begin(g_arrSlots), std::end(g_arrSlots));
    std::mt19937 l_oRng(l_uSeed);
    while ((int)l_vSlots.size() > m_oDef.m_iWaves) l_vSlots.erase(l_vSlots.begin() + (std::ptrdiff_t)(l_oRng() % l_vSlots.size()));
    for (float l_fX : l_vSlots) m_vRocks.push_back({l_fX});
    m_bStays = true;
    return true;
}

void cDodgeGame::f_Stop() {
    m_ePhase = eDodgePhase::Off;
    m_iFoe = -1;
    m_iMs = m_iTotalMs = 0;
    m_fShare = 1.0f;
    m_bConfirmWas = true;   // (held since before: no answer)
    m_iTaps = 0;
    m_iTapMs = 1000;
    m_nShape = 0;
    m_vStroke.clear();
    m_vRocks.clear();
    m_fUp = m_fHeroX = m_fWantX = m_fKeyX = 0.0f;
    m_bWant = m_bStays = m_bLaunched = false;
    m_iWave = m_iHits = m_iMoving = 0;
}

void cDodgeGame::f_SetScreen(const glm::vec2& l_v2Size) {
    if (l_v2Size == m_v2Screen || l_v2Size.x <= 0.0f || l_v2Size.y <= 0.0f) return;
    m_v2Screen = l_v2Size;
    if (f_On() && m_oDef.m_eKind == eDodgeKind::Draw) f_BeginShape();
}

void cDodgeGame::f_BeginShape() {
    m_vStroke.clear();
    if (m_nShape >= m_oDef.m_vShapes.size()) return;
    const float l_fSize = std::min(m_v2Screen.x * 0.66f, m_v2Screen.y * 0.46f);
    m_oTrace = cShapeTrace();
    m_oTrace.f_Start(m_oDef.m_vShapes[m_nShape], {m_v2Screen.x * 0.5f, m_v2Screen.y * 0.54f}, l_fSize, std::max(34.0f, l_fSize * 0.12f));
}

float cDodgeGame::f_Progress() const {
    switch (m_oDef.m_eKind) {
        case eDodgeKind::Mash: return std::min(1.0f, (float)m_iTaps / (float)m_oDef.m_iTaps);
        case eDodgeKind::Draw: {
            if (m_nShape >= m_oDef.m_vShapes.size()) return 1.0f;
            const float l_fPart = m_oTrace.f_StepCount() > 0 ? (float)m_oTrace.f_Steps() / (float)m_oTrace.f_StepCount() : 0.0f;
            return ((float)m_nShape + l_fPart) / (float)m_oDef.m_vShapes.size();
        }
        case eDodgeKind::Hide: return (float)m_iWave / (float)m_oDef.m_iWaves;
        default: return 0.0f;
    }
}

float cDodgeGame::f_TimeLeft() const {
    if (m_ePhase == eDodgePhase::Read) return 1.0f;
    return m_ePhase == eDodgePhase::Play ? std::clamp(1.0f - (float)m_iMs / (float)m_oDef.m_iMs, 0.0f, 1.0f) : 0.0f;
}

void cDodgeGame::f_Finish(float l_fShare) {
    m_fShare = std::clamp(l_fShare, 0.0f, 1.0f);
    m_ePhase = eDodgePhase::Result;
    m_iMs = 0;
    f_Say(eDodgeEvent::Result, m_fShare <= 0.0f ? 1 : 0);
}

// ---- time ----

void cDodgeGame::f_Step(int l_iDtMs) {
    if (l_iDtMs <= 0) return;
    const bool l_bUp = m_bStays && !m_vRocks.empty();
    m_fUp = std::clamp(m_fUp + (l_bUp ? g_fUpPerMs : -g_fDownPerMs) * (float)l_iDtMs, 0.0f, 1.0f);
    for (sDodgeRock& l_oR : m_vRocks) if (l_oR.m_bBroken) l_oR.m_iBrokenMs += l_iDtMs;
    m_iMoving = 0;
    const float l_fReach = m_fRunSpeed * (float)l_iDtMs / 1000.0f;
    if (!m_bStays && m_fHeroX != 0.0f) { m_fWantX = 0.0f; m_bWant = true; f_Run(l_fReach); }
    if (!f_On()) return;
    m_iMs += l_iDtMs;
    m_iTotalMs += l_iDtMs;
    m_iTapMs += l_iDtMs;
    if (f_Hiding() && m_ePhase != eDodgePhase::Result) f_Run(l_fReach);   // (he may run while he reads)
    if (m_ePhase == eDodgePhase::Read) {
        if (m_iMs >= m_iReadMs) { m_ePhase = eDodgePhase::Play; m_iMs = 0; }
    } else if (m_ePhase == eDodgePhase::Play) {
        if (f_Hiding()) f_StepHide(l_iDtMs);
        else if (m_iMs >= m_oDef.m_iMs) f_Finish(1.0f - (1.0f - m_fFailShare) * f_Progress());   // what was done counts
    } else if (m_iMs >= m_iResultMs) {
        m_ePhase = eDodgePhase::Off;
        f_Say(eDodgeEvent::End);
    }
}

void cDodgeGame::f_Run(float l_fMaxM) {
    float l_fGo = 0.0f;
    if (std::fabs(m_fKeyX) > 0.2f) { l_fGo = m_fKeyX * l_fMaxM; m_bWant = false; }
    else if (m_bWant) {
        l_fGo = std::clamp(m_fWantX - m_fHeroX, -l_fMaxM, l_fMaxM);
        if (std::fabs(m_fWantX - m_fHeroX) <= l_fMaxM) m_bWant = false;
    }
    const float l_fWas = m_fHeroX;
    m_fHeroX = std::clamp(m_fHeroX + l_fGo, -g_fLaneHalf, g_fLaneHalf);
    if (!m_bWant && !m_bStays) m_fHeroX = 0.0f;
    m_iMoving = m_fHeroX > l_fWas + 1e-4f ? 1 : m_fHeroX < l_fWas - 1e-4f ? -1 : 0;
}

int cDodgeGame::f_RockAt(float l_fX) const {
    int l_iBest = -1;
    for (int l_iI = 0; l_iI < (int)m_vRocks.size(); l_iI++)
        if (const float l_fD = std::fabs(m_vRocks[(size_t)l_iI].m_fX - l_fX); !m_vRocks[(size_t)l_iI].m_bBroken && l_fD <= m_fCover &&
            (l_iBest < 0 || l_fD < std::fabs(m_vRocks[(size_t)l_iBest].m_fX - l_fX))) l_iBest = l_iI;
    return l_iBest;
}

void cDodgeGame::f_StepHide(int) {
    const bool l_bLast = m_iWave + 1 >= m_oDef.m_iWaves;
    if (!l_bLast && !m_bLaunched && m_iMs >= m_oDef.m_iMs - g_iLaunchMs) { m_bLaunched = true; f_Say(eDodgeEvent::Launch); }
    if (m_iMs < m_oDef.m_iMs) return;
    const int l_iRock = f_RockAt(m_fHeroX);
    if (l_bLast) {   // the ultimate comes now: he stays where he stands
        const float l_fAll = (float)(m_oDef.m_iWaves - 1) + g_fLastWave;
        m_iWave++;
        f_Finish(((float)m_iHits + (l_iRock < 0 ? g_fLastWave : 0.0f)) / l_fAll);
        return;
    }
    m_iWave++;
    m_iMs = 0;
    m_bLaunched = false;
    if (l_iRock < 0) { m_iHits++; f_Say(eDodgeEvent::Struck); return; }
    m_vRocks[(size_t)l_iRock].m_bBroken = true;
    f_Say(eDodgeEvent::Shelter, l_iRock);
}

void cDodgeGame::f_BreakShelter() {
    const int l_iRock = m_bStays ? f_RockAt(m_fHeroX) : -1;
    if (l_iRock < 0) return;
    m_vRocks[(size_t)l_iRock].m_bBroken = true;
    f_Say(eDodgeEvent::Shelter, l_iRock);
}

// ---- his answer ----

void cDodgeGame::f_Steps(int l_iSteps) {
    if (l_iSteps <= 0) return;
    m_iTapMs = 0;
    if (!m_oTrace.f_Done()) { f_Say(eDodgeEvent::Corner, m_oTrace.f_Steps()); return; }
    m_nShape++;
    f_Say(eDodgeEvent::Shape, (int)m_nShape);
    if (m_nShape >= m_oDef.m_vShapes.size()) f_Finish(0.0f);
    else f_BeginShape();
}

void cDodgeGame::f_Pointer(int l_iPhase, float l_fX, float l_fY) {
    if (!f_On() || m_ePhase == eDodgePhase::Result) return;
    if (m_oDef.m_eKind == eDodgeKind::Hide) {   // a tap or a held finger: he runs there
        if (l_iPhase != 2 && m_fLanePx > 1.0f) { m_fWantX = std::clamp((l_fX - m_fLaneX) / m_fLanePx, -g_fLaneHalf, g_fLaneHalf); m_bWant = true; }
        return;
    }
    if (m_oDef.m_eKind == eDodgeKind::Mash) {
        if (l_iPhase == 0) { m_v2Tap = {l_fX, l_fY}; f_Press(); }
        return;
    }
    if (l_iPhase == 0) m_vStroke.clear();
    if (l_iPhase == 2) m_vStroke.clear();
    else if (m_vStroke.size() < 2000) m_vStroke.push_back({l_fX, l_fY});
    m_ePhase = eDodgePhase::Play;   // (he has read it: its time starts now at the latest)
    f_Steps(m_oTrace.f_Pointer(l_iPhase, l_fX, l_fY));
}

void cDodgeGame::f_Keys(const glm::ivec2& l_v2Dir, const glm::vec2& l_v2Stick, bool l_bConfirm) {
    const bool l_bPressed = l_bConfirm && !m_bConfirmWas;
    m_bConfirmWas = l_bConfirm;
    m_fKeyX = l_v2Dir.x != 0 ? (float)l_v2Dir.x : std::clamp(l_v2Stick.x, -1.0f, 1.0f);
    if (l_bPressed) f_Press();
}

void cDodgeGame::f_Press() {
    if (!f_On() || m_ePhase == eDodgePhase::Result) return;
    if (m_oDef.m_eKind == eDodgeKind::Mash) {
        m_iTaps++;
        m_iTapMs = 0;
        f_Say(eDodgeEvent::Tap, m_iTaps);
        if (m_iTaps >= m_oDef.m_iTaps) f_Finish(0.0f);
    } else if (m_oDef.m_eKind == eDodgeKind::Draw) {   // the keys: each press is the next corner
        const std::vector<glm::vec2>& l_vP = m_oTrace.f_Points();
        int l_iSteps = 0;
        if (m_oTrace.f_Reached() == 0) l_iSteps += m_oTrace.f_Pointer(0, l_vP[0].x, l_vP[0].y);
        if (const size_t l_nNext = (size_t)m_oTrace.f_Reached(); l_nNext < l_vP.size()) {
            const glm::vec2 l_v2From = l_vP[l_nNext - 1];
            l_iSteps += m_oTrace.f_Pointer(0, l_v2From.x, l_v2From.y);
            l_iSteps += m_oTrace.f_Pointer(1, l_vP[l_nNext].x, l_vP[l_nNext].y);
            l_iSteps += m_oTrace.f_Pointer(2, l_vP[l_nNext].x, l_vP[l_nNext].y);
        }
        f_Steps(l_iSteps);
    }
}

void cDodgeGame::f_AutoAnswer(bool l_bOk) {
    if (!f_WaitsAnswer()) return;
    if (m_oDef.m_eKind == eDodgeKind::Mash) m_iTaps = l_bOk ? m_oDef.m_iTaps : m_oDef.m_iTaps / 3;
    if (m_oDef.m_eKind == eDodgeKind::Draw && l_bOk) m_nShape = m_oDef.m_vShapes.size();
    if (m_oDef.m_eKind == eDodgeKind::Hide && l_bOk) for (const sDodgeRock& l_oR : m_vRocks) if (!l_oR.m_bBroken) m_fHeroX = l_oR.m_fX;
    f_Finish(l_bOk ? 0.0f : 1.0f - (1.0f - m_fFailShare) / 3.0f);
}

}  // namespace toms
