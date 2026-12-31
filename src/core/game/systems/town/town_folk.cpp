// town_folk.cpp -- see town_folk.h.
#include "town_folk.h"

#include "game_names.h"
#include "town_names.h"
#include "town_plan.h"
#include "town_walk_map.h"

#include <algorithm>
#include <cmath>

namespace toms {
namespace {
constexpr float g_fFadeS = 0.6f;             // through the door
constexpr float g_fSayS = 3.6f;              // a line is read this long
constexpr float g_fHeroSees = 2.6f;          // the hero this near: they look at him
constexpr float g_fMeet = 2.0f;              // two this near may chat
constexpr float g_fApart = 0.75f;            // they step round each other
constexpr float g_fPi = 3.1415927f;
}  // namespace

void cTownFolk::f_Enter(const sTownPeople& l_oPeople, const cRescueBook& l_oBook, const cTownPlan& l_oPlan, const cTownWalkMap& l_oMap, bool l_bFresh, const glm::vec2& l_v2Meet) {
    m_pPeople = &l_oPeople;
    m_pMap = &l_oMap;
    m_iHeld = -1;
    if (l_bFresh || m_vWalkers.size() != l_oPeople.m_vPeople.size()) { m_vWalkers.assign(l_oPeople.m_vPeople.size(), {}); l_bFresh = true; }
    std::vector<size_t> l_vHere;
    for (size_t l_nI = 0; l_nI < m_vWalkers.size(); l_nI++) {
        sTownWalker& l_oW = m_vWalkers[l_nI];
        const sRescued& l_oR = l_oBook.f_Rows()[l_nI];
        const sTownPlot* l_pHome = nullptr;
        for (const std::string& l_strHome : f_Person(l_nI).m_vHomes)
            for (const sTownPlot& l_oP : l_oPlan.f_Plots()) if (!l_pHome && l_oP.m_bBuilt && l_oP.m_strId == l_strHome) l_pHome = &l_oP;
        for (const sTownPlot& l_oP : l_oPlan.f_Plots()) if (!l_pHome && l_oP.m_strId == town_plot::g_pszCastle) l_pHome = &l_oP;   // none of theirs stands: the castle takes them in
        if (!l_oR.m_bHome || !l_pHome) { l_oW = sTownWalker(); continue; }
        l_oW.m_v2Door = l_pHome->m_v2Door;
        l_oW.m_bNew = l_oR.m_bRescued && !l_oR.m_bMet;
        if (l_oW.m_eDoing == eTownDoing::Away) {   // new here: at home, soon out
            l_oW.m_eDoing = eTownDoing::Inside;
            l_oW.m_v2At = l_oW.m_v2Door;
            l_oW.m_fWait = l_oW.m_bNew ? 0.5f : f_Rand(1.0f, f_Person(l_nI).m_v2Inside.y);
            l_oW.m_fPace = f_Rand(0.9f, 1.1f);
        } else if (l_oW.f_Out()) {   // the town changed round them: another way from where they are
            if (l_oW.m_iWith >= 0) f_EndChat(l_nI);
            if (!l_oMap.f_Free(l_oW.m_v2At)) l_oW.m_v2At = l_oW.m_v2Door;
            f_NextTrip(l_nI);
        }
        l_vHere.push_back(l_nI);
    }
    if (!l_bFresh) return;
    // a town that lives already: the new ones wait for the hero near the start, about half of the others are on their way
    std::shuffle(l_vHere.begin(), l_vHere.end(), m_oRng);
    std::stable_partition(l_vHere.begin(), l_vHere.end(), [this](size_t l_nI) { return (int)l_nI == m_iAsks; });
    std::stable_partition(l_vHere.begin(), l_vHere.end(), [this](size_t l_nI) { return m_vWalkers[l_nI].m_bNew; });
    int l_iOut = 0;
    for (size_t l_nI : l_vHere) {
        sTownWalker& l_oW = m_vWalkers[l_nI];
        if (l_iOut >= m_pPeople->m_iMostOut || (!l_oW.m_bNew && (int)l_nI != m_iAsks && l_iOut * 2 > (int)l_vHere.size())) break;
        const std::vector<std::string>& l_vAreas = f_Person(l_nI).m_vAreas;
        glm::vec2 l_v2Spot = l_oW.m_v2Door;
        auto l_fnRoom = [this, l_nI](const glm::vec2& l_v2P) {   // nobody stands there
            for (size_t l_nK = 0; l_nK < m_vWalkers.size(); l_nK++) if (l_nK != l_nI && m_vWalkers[l_nK].f_Out() && glm::length(m_vWalkers[l_nK].m_v2At - l_v2P) < 1.3f) return false;
            return true;
        };
        if (l_oW.m_bNew && l_iOut < 3) {
            for (int l_iTry = 0; l_iTry < 60; l_iTry++) {   // (a wall there: a wider circle)
                l_v2Spot = l_v2Meet + glm::vec2(f_Rand(-1.0f, 1.0f), f_Rand(-1.0f, 1.0f)) * (1.6f + 0.1f * (float)l_iTry);
                if (m_pMap->f_Free(l_v2Spot) && l_fnRoom(l_v2Spot)) break;
            }
            if (!m_pMap->f_Free(l_v2Spot)) l_v2Spot = l_oW.m_v2Door;
        } else if (!l_vAreas.empty())
            for (int l_iTry = 0; l_iTry < 8; l_iTry++) if (m_pMap->f_Spot(l_vAreas[m_oRng() % l_vAreas.size()], m_oRng, l_v2Spot) && l_fnRoom(l_v2Spot)) break;
        l_oW.m_v2At = l_v2Spot;
        l_oW.m_fAlpha = 1.0f;
        l_oW.m_fFace = f_Rand(-g_fPi, g_fPi);
        l_oW.m_iTrips = (int)std::lround(f_Rand(f_Person(l_nI).m_v2Trips.x, f_Person(l_nI).m_v2Trips.y));
        l_oW.m_eDoing = eTownDoing::Pause;
        l_oW.m_fWait = l_oW.m_bNew ? 15.0f : f_Rand(0.2f, 3.0f);
        l_iOut++;
    }
}

int cTownFolk::f_Out() const {
    int l_iN = 0;
    for (const sTownWalker& l_oW : m_vWalkers) l_iN += l_oW.f_Out() ? 1 : 0;
    return l_iN;
}

int cTownFolk::f_Near(const glm::vec2& l_v2Hero) const {
    int l_iBest = -1;
    float l_fBest = m_fTalkNear;
    for (size_t l_nI = 0; l_nI < m_vWalkers.size(); l_nI++) {
        const float l_fFar = glm::length(m_vWalkers[l_nI].m_v2At - l_v2Hero);
        if (m_vWalkers[l_nI].f_Out() && m_vWalkers[l_nI].m_eDoing != eTownDoing::GoIn && l_fFar < l_fBest) { l_fBest = l_fFar; l_iBest = (int)l_nI; }
    }
    return l_iBest;
}

void cTownFolk::f_Hold(int l_iWho) { m_iHeld = l_iWho; }

void cTownFolk::f_Met(int l_iWho) {
    m_iHeld = -1;
    if (l_iWho < 0 || l_iWho >= (int)m_vWalkers.size()) return;
    m_vWalkers[(size_t)l_iWho].m_bNew = false;
    m_vWalkers[(size_t)l_iWho].m_fNoGreet = 40.0f;
    m_vWalkers[(size_t)l_iWho].m_pSay = nullptr;
}

// ---- what comes next ----

void cTownFolk::f_NextTrip(size_t l_nI) {
    sTownWalker& l_oW = m_vWalkers[l_nI];
    const sTownPerson& l_oP = f_Person(l_nI);
    l_oW.m_iWork = -1;
    l_oW.m_strMotion.clear();
    if (l_oW.m_iTrips-- <= 0 && (int)l_nI != m_iAsks) { f_GoHome(l_nI); return; }
    l_oW.m_iTrips = std::max(l_oW.m_iTrips, 0);   // (one who asks stays out: below 0 is on the way home)
    glm::vec2 l_v2To;
    bool l_bFound = false;
    if (!l_oP.m_vWork.empty() && (l_oP.m_vAreas.empty() || m_oRng() % 100 < 55)) {   // to work, or a stroll
        l_oW.m_iWork = (int)(m_oRng() % l_oP.m_vWork.size());
        l_bFound = m_pMap->f_Spot(l_oP.m_vWork[(size_t)l_oW.m_iWork].m_strArea, m_oRng, l_v2To);
        if (!l_bFound) l_oW.m_iWork = -1;   // (that part of the town is not there yet)
    }
    if (!l_bFound && !l_oP.m_vAreas.empty()) l_bFound = m_pMap->f_Spot(l_oP.m_vAreas[m_oRng() % l_oP.m_vAreas.size()], m_oRng, l_v2To);
    if (l_bFound) l_oW.m_vWay = m_pMap->f_Way(l_oW.m_v2At, l_v2To, (uint32_t)m_oRng());
    if (!l_bFound || l_oW.m_vWay.empty()) { l_oW.m_iWork = -1; l_oW.m_eDoing = eTownDoing::Pause; l_oW.m_fWait = f_Rand(1.0f, 3.0f); return; }
    l_oW.m_eDoing = eTownDoing::Walk;
    l_oW.m_fStuck = 0.0f;
    float l_fLong = 0.0f;
    glm::vec2 l_v2Prev = l_oW.m_v2At;
    for (const glm::vec2& l_v2C : l_oW.m_vWay) { l_fLong += glm::length(l_v2C - l_v2Prev); l_v2Prev = l_v2C; }
    l_oW.m_fPauseIn = l_fLong > 5.0f && f_Rand(0.0f, 1.0f) < l_oP.m_fPause ? f_Rand(0.25f, 0.75f) * l_fLong : -1.0f;   // a stop on the way: something to look at
}

void cTownFolk::f_GoHome(size_t l_nI) {
    sTownWalker& l_oW = m_vWalkers[l_nI];
    l_oW.m_iTrips = -1;
    l_oW.m_iWork = -1;
    l_oW.m_fPauseIn = -1.0f;
    l_oW.m_fStuck = 0.0f;
    l_oW.m_vWay = m_pMap->f_Way(l_oW.m_v2At, l_oW.m_v2Door, (uint32_t)m_oRng());
    l_oW.m_eDoing = l_oW.m_vWay.empty() ? eTownDoing::GoIn : eTownDoing::Walk;
}

void cTownFolk::f_Arrive(size_t l_nI) {
    sTownWalker& l_oW = m_vWalkers[l_nI];
    if (l_oW.m_iTrips < 0) { l_oW.m_eDoing = eTownDoing::GoIn; l_oW.m_pSay = nullptr; return; }
    if (l_oW.m_iWork >= 0) {
        const sTownWork& l_oJob = f_Person(l_nI).m_vWork[(size_t)l_oW.m_iWork];
        l_oW.m_eDoing = eTownDoing::Work;
        l_oW.m_strMotion = l_oJob.m_strMotion;
        l_oW.m_fWait = f_Rand(l_oJob.m_v2Seconds.x, l_oJob.m_v2Seconds.y);
        return;
    }
    l_oW.m_eDoing = eTownDoing::Pause;
    l_oW.m_fWait = f_Rand(1.5f, 6.0f);
}

// ---- words ----

void cTownFolk::f_Say(size_t l_nI, const std::vector<sTownLine>& l_vLines) {
    sTownWalker& l_oW = m_vWalkers[l_nI];
    std::vector<size_t> l_vCan;
    for (size_t l_nL = 0; l_nL < l_vLines.size(); l_nL++) {
        const sTownLine& l_oL = l_vLines[l_nL];
        if (!m_fnFlag || ((l_oL.m_strFlag.empty() || m_fnFlag(l_oL.m_strFlag)) && (l_oL.m_strUntil.empty() || !m_fnFlag(l_oL.m_strUntil)))) l_vCan.push_back(l_nL);
    }
    if (l_vCan.empty()) return;
    size_t l_nPick = l_vCan[m_oRng() % l_vCan.size()];
    if (l_vCan.size() > 1 && &l_vLines[l_nPick] == l_oW.m_pSay) l_nPick = l_vCan[(l_nPick + 1) % l_vCan.size()];
    if (l_vCan.size() > 1 && l_nPick == l_oW.m_nLastLine) l_nPick = l_vCan[(size_t)(std::find(l_vCan.begin(), l_vCan.end(), l_nPick) - l_vCan.begin() + 1) % l_vCan.size()];   // not the same twice
    l_oW.m_nLastLine = l_nPick;
    l_oW.m_pSay = &l_vLines[l_nPick];
    l_oW.m_fSayLeft = g_fSayS;
    l_oW.m_fQuiet = f_Rand(9.0f, 22.0f);
}

void cTownFolk::f_TryChat(size_t l_nI) {
    sTownWalker& l_oA = m_vWalkers[l_nI];
    auto l_fnCan = [this](const sTownWalker& l_oW) {
        const std::string& l_strAlone = f_Person((size_t)(&l_oW - m_vWalkers.data())).m_strAloneUntil;
        return (l_strAlone.empty() || (m_fnFlag && m_fnFlag(l_strAlone))) && (l_oW.m_eDoing == eTownDoing::Walk || l_oW.m_eDoing == eTownDoing::Pause) && l_oW.m_iTrips >= 0 && l_oW.m_fNoChat <= 0.0f && l_oW.m_iWith < 0 && l_oW.m_fAlpha >= 1.0f;
    };
    if (!l_fnCan(l_oA)) return;
    for (size_t l_nK = 0; l_nK < m_vWalkers.size(); l_nK++) {
        sTownWalker& l_oB = m_vWalkers[l_nK];
        if (l_nK == l_nI || (int)l_nK == m_iHeld || !l_fnCan(l_oB) || glm::length(l_oA.m_v2At - l_oB.m_v2At) > g_fMeet) continue;
        std::vector<int> l_vFit, l_vOwn;   // the chats these two can have; their own before the ones for anyone
        for (size_t l_nC = 0; l_nC < m_pPeople->m_vChats.size(); l_nC++) {
            const sTownChat& l_oC = m_pPeople->m_vChats[l_nC];
            if (l_oC.m_vLines.empty()) continue;
            if (l_oC.m_strA.empty()) l_vFit.push_back((int)l_nC);
            else if (l_oC.m_strA == f_Person(l_nI).m_strId && l_oC.m_strB == f_Person(l_nK).m_strId) l_vOwn.push_back((int)l_nC);
        }
        l_oA.m_fNoChat = l_oB.m_fNoChat = f_Rand(6.0f, 12.0f);   // (asked again later when they only pass by)
        const std::vector<int>& l_vPick = l_vOwn.empty() ? l_vFit : l_vOwn;
        if (l_vPick.empty() || m_oRng() % 100 >= (l_vOwn.empty() ? 45u : 85u)) return;
        l_oA.m_eDoing = l_oB.m_eDoing = eTownDoing::Chat;
        l_oA.m_iWith = (int)l_nK;
        l_oB.m_iWith = (int)l_nI;
        l_oA.m_iChat = l_vPick[m_oRng() % l_vPick.size()];   // A speaks first and leads
        l_oB.m_iChat = -1;
        l_oA.m_iChatLine = 0;
        l_oA.m_fWait = 0.4f;
        l_oA.m_pSay = l_oB.m_pSay = nullptr;
        return;
    }
}

void cTownFolk::f_EndChat(size_t l_nI) {
    const int l_iWith = m_vWalkers[l_nI].m_iWith;
    for (int l_iW : {(int)l_nI, l_iWith}) {
        if (l_iW < 0) continue;
        sTownWalker& l_oW = m_vWalkers[(size_t)l_iW];
        l_oW.m_iWith = l_oW.m_iChat = -1;
        l_oW.m_pSay = nullptr;
        l_oW.m_fNoChat = f_Rand(25.0f, 50.0f);
        l_oW.m_eDoing = l_oW.m_vWay.empty() ? eTownDoing::Pause : eTownDoing::Walk;   // on where they were going
        l_oW.m_fWait = 0.6f;
    }
}

void cTownFolk::f_StepChat(size_t l_nI, float l_fDt) {
    sTownWalker& l_oW = m_vWalkers[l_nI];
    if (l_oW.m_iWith < 0) { l_oW.m_eDoing = eTownDoing::Pause; return; }
    sTownWalker& l_oB = m_vWalkers[(size_t)l_oW.m_iWith];
    f_TurnTo(l_oW, l_oB.m_v2At, l_fDt);
    if (l_oW.m_iChat < 0) return;   // the other one leads
    if ((l_oW.m_fWait -= l_fDt) > 0.0f) return;
    const std::vector<sTownLine>& l_vLines = m_pPeople->m_vChats[(size_t)l_oW.m_iChat].m_vLines;
    if (l_oW.m_iChatLine >= (int)l_vLines.size()) { f_EndChat(l_nI); return; }
    sTownWalker& l_oNow = l_oW.m_iChatLine % 2 == 0 ? l_oW : l_oB;
    (l_oW.m_iChatLine % 2 == 0 ? l_oB : l_oW).m_pSay = nullptr;
    l_oNow.m_pSay = &l_vLines[(size_t)l_oW.m_iChatLine++];
    l_oNow.m_fSayLeft = g_fSayS;
    l_oW.m_fWait = g_fSayS - 0.4f;
}

// ---- a frame ----

void cTownFolk::f_TurnTo(sTownWalker& l_oW, const glm::vec2& l_v2At, float l_fDt) const {
    const glm::vec2 l_v2D = l_v2At - l_oW.m_v2At;
    if (glm::dot(l_v2D, l_v2D) < 1e-6f) return;
    const float l_fOff = std::remainder(std::atan2(l_v2D.x, -l_v2D.y) - l_oW.m_fFace, 2.0f * g_fPi);
    l_oW.m_fFace += l_fOff * std::min(1.0f, l_fDt * 7.0f);
}

void cTownFolk::f_Walk(size_t l_nI, float l_fDt, const glm::vec2& l_v2Hero) {
    sTownWalker& l_oW = m_vWalkers[l_nI];
    while (!l_oW.m_vWay.empty() && glm::length(l_oW.m_vWay.front() - l_oW.m_v2At) < (l_oW.m_vWay.size() > 1 ? 0.3f : 0.12f)) l_oW.m_vWay.erase(l_oW.m_vWay.begin());   // (a corner is cut a little: rounder)
    if (l_oW.m_vWay.empty()) { f_Arrive(l_nI); return; }
    const glm::vec2 l_v2To = l_oW.m_vWay.front() - l_oW.m_v2At;
    const glm::vec2 l_v2Dir = l_v2To / glm::length(l_v2To);
    const glm::vec2 l_v2Right(-l_v2Dir.y, l_v2Dir.x);   // x east, z south: their right hand
    glm::vec2 l_v2Go = l_v2Dir;
    float l_fSlow = 1.0f;
    auto l_fnRound = [&](const glm::vec2& l_v2Other) {   // somebody in the way: a step to the right, slower
        const glm::vec2 l_v2D = l_v2Other - l_oW.m_v2At;
        const float l_fFar = glm::length(l_v2D);
        if (l_fFar > g_fApart * 1.8f || l_fFar < 1e-3f || glm::dot(l_v2D, l_v2Dir) < 0.0f) return;
        l_v2Go += l_v2Right * (glm::dot(l_v2D, l_v2Right) > 0.25f ? -1.0f : 1.0f) * (1.0f - l_fFar / (g_fApart * 1.8f)) * 1.8f;
        if (l_fFar < g_fApart) l_fSlow = 0.5f;
    };
    for (size_t l_nK = 0; l_nK < m_vWalkers.size(); l_nK++) if (l_nK != l_nI && m_vWalkers[l_nK].f_Out()) l_fnRound(m_vWalkers[l_nK].m_v2At);
    l_fnRound(l_v2Hero);
    const float l_fStep = std::min(f_Person(l_nI).m_fSpeed * l_oW.m_fPace * l_fSlow * l_fDt, glm::length(l_v2To));
    glm::vec2 l_v2New = l_oW.m_v2At + glm::normalize(l_v2Go) * l_fStep;
    if (!m_pMap->f_Free(l_v2New)) l_v2New = l_oW.m_v2At + l_v2Dir * l_fStep;
    if (!m_pMap->f_Free(l_v2New)) {   // pushed off the line, a wall's corner is before them: another way from here
        if ((l_oW.m_fStuck += l_fDt) > 0.2f) { l_oW.m_vWay = m_pMap->f_Way(l_oW.m_v2At, l_oW.m_vWay.back(), (uint32_t)m_oRng()); l_oW.m_fStuck = 0.0f; }
        return;
    }
    f_TurnTo(l_oW, l_v2New, l_fDt);
    const float l_fNear = glm::length(l_v2To) - glm::length(l_oW.m_vWay.front() - l_v2New);
    l_oW.m_v2At = l_v2New;
    l_oW.m_fStep += l_fStep;
    l_oW.m_fStuck = l_fNear < l_fStep * 0.2f ? l_oW.m_fStuck + l_fDt : 0.0f;
    if (l_oW.m_fStuck > 1.5f) { l_oW.m_vWay = m_pMap->f_Way(l_oW.m_v2At, l_oW.m_vWay.back(), (uint32_t)m_oRng()); l_oW.m_fStuck = 0.0f; }   // another way round
    if (l_oW.m_fPauseIn > 0.0f && (l_oW.m_fPauseIn -= l_fStep) <= 0.0f) { l_oW.m_eDoing = eTownDoing::Pause; l_oW.m_fWait = f_Rand(2.0f, 5.0f); }
}

void cTownFolk::f_Update(float l_fDt, const glm::vec2& l_v2Hero) {
    if (!m_pPeople || !m_pMap) return;
    l_fDt = std::clamp(l_fDt, 0.0f, 0.1f);
    int l_iOut = f_Out();
    const bool l_bWaited = m_iAsks >= 0 && m_iAsks < (int)m_vWalkers.size() && m_vWalkers[(size_t)m_iAsks].m_eDoing == eTownDoing::Inside;   // the next place in the streets is theirs
    if (l_bWaited) m_vWalkers[(size_t)m_iAsks].m_fWait = std::min(m_vWalkers[(size_t)m_iAsks].m_fWait, 1.0f);
    for (size_t l_nI = 0; l_nI < m_vWalkers.size(); l_nI++) {
        sTownWalker& l_oW = m_vWalkers[l_nI];
        if (l_oW.m_eDoing == eTownDoing::Away) continue;
        const sTownPerson& l_oP = f_Person(l_nI);
        for (float* l_pT : {&l_oW.m_fNoChat, &l_oW.m_fNoGreet, &l_oW.m_fQuiet}) *l_pT = std::max(0.0f, *l_pT - l_fDt);
        if (l_oW.m_pSay && (l_oW.m_fSayLeft -= l_fDt) <= 0.0f) l_oW.m_pSay = nullptr;
        if (l_oW.m_eDoing == eTownDoing::Inside) {
            if ((l_oW.m_fWait -= l_fDt) > 0.0f) continue;
            if (l_bWaited && (int)l_nI != m_iAsks) { l_oW.m_fWait = 1.5f; continue; }
            if ((int)l_nI == m_iAsks && l_iOut >= m_pPeople->m_iMostOut) { l_oW.m_fWait = 0.5f; continue; }
            if (l_iOut >= m_pPeople->m_iMostOut) { l_oW.m_fWait = f_Rand(4.0f, 10.0f); continue; }
            l_iOut++;
            l_oW.m_v2At = l_oW.m_v2Door;
            l_oW.m_iTrips = (int)std::lround(f_Rand(l_oP.m_v2Trips.x, l_oP.m_v2Trips.y));
            f_NextTrip(l_nI);
        }
        if (l_oW.m_eDoing == eTownDoing::GoIn) {
            if ((l_oW.m_fAlpha -= l_fDt / g_fFadeS) > 0.0f) continue;
            l_oW.m_fAlpha = 0.0f;
            l_oW.m_eDoing = eTownDoing::Inside;
            l_oW.m_fWait = f_Rand(l_oP.m_v2Inside.x, l_oP.m_v2Inside.y);
            l_iOut--;
            continue;
        }
        l_oW.m_fAlpha = std::min(1.0f, l_oW.m_fAlpha + l_fDt / g_fFadeS);

        // the hero near: they stop and look at him; he goes on, they too
        const float l_fHero = glm::length(l_v2Hero - l_oW.m_v2At);
        const bool l_bHero = (int)l_nI == m_iHeld || (l_oW.m_eDoing != eTownDoing::Chat && l_fHero < g_fHeroSees && (l_oW.m_fNoGreet <= 0.0f || l_fHero < m_fTalkNear) && l_oW.m_iTrips >= 0);
        if (l_bHero) {
            if (l_oW.m_iWith >= 0) f_EndChat(l_nI);
            l_oW.m_eDoing = eTownDoing::Hero;
            f_TurnTo(l_oW, l_v2Hero, l_fDt);
            if (l_oW.m_fNoGreet <= 0.0f && l_fHero < g_fHeroSees + 1.0f) { f_Say(l_nI, l_oP.m_vGreet.empty() ? l_oP.m_vLines : l_oP.m_vGreet); l_oW.m_fNoGreet = 40.0f; }
            continue;
        }
        if (l_oW.m_eDoing == eTownDoing::Hero) { l_oW.m_eDoing = l_oW.m_vWay.empty() ? eTownDoing::Pause : eTownDoing::Walk; l_oW.m_fWait = f_Rand(0.5f, 1.5f); }

        if (l_oW.m_eDoing == eTownDoing::Chat) { f_StepChat(l_nI, l_fDt); continue; }
        if (l_oW.m_eDoing == eTownDoing::Walk) f_Walk(l_nI, l_fDt, l_v2Hero);
        else if ((l_oW.m_fWait -= l_fDt) <= 0.0f) {
            l_oW.m_strMotion.clear();
            if (l_oW.m_eDoing == eTownDoing::Pause && !l_oW.m_vWay.empty()) l_oW.m_eDoing = eTownDoing::Walk;   // a stop on the way is over
            else f_NextTrip(l_nI);
        }
        if (l_oW.m_fQuiet <= 0.0f && l_oW.m_iTrips >= 0) f_Say(l_nI, l_oW.m_eDoing == eTownDoing::Work && !l_oP.m_vWork[(size_t)l_oW.m_iWork].m_vLines.empty() ? l_oP.m_vWork[(size_t)l_oW.m_iWork].m_vLines : l_oP.m_vLines);
        f_TryChat(l_nI);
    }
}

}  // namespace toms
