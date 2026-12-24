// town_crowd.cpp -- see town_crowd.h.
#include "town_crowd.h"

#include "field_keys.h"
#include "game_art.h"
#include "game_helpers.h"
#include "game_names.h"
#include "localization.h"
#include "render_iface.h"
#include "text_keys.h"
#include "town_labels.h"
#include "town_plan.h"
#include "ui_state.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace toms {
namespace {
constexpr float g_fNameNear = 7.0f, g_fSayNear = 16.0f;   // metres from the hero, behind him
constexpr int g_iMostSaid = 4;                            // words shown at one time: more is noise
constexpr float g_fPx = 32.0f;                            // a picture's side, in the units it is drawn in
// From far off a little bigger than life, or the whole town shows only dots
float f_Grown(const glm::vec3& l_v3At, const glm::vec3& l_v3Eye) { return glm::clamp(glm::length(l_v3At - l_v3Eye) / 28.0f, 1.0f, 1.7f); }
}  // namespace

void cTownCrowd::f_Load(const nlohmann::json& l_jFile) {
    m_oPeople.f_Load(l_jFile);
    m_oFavors.f_Load(l_jFile);
    m_pOpen = nullptr;
    m_iAsking = -1;
    m_oFigures.f_Count(m_oPeople.m_vPeople.size());
    m_oBook = cRescueBook();
}

void cTownCrowd::f_SetRecord(std::function<std::string(const std::string&)> l_fnPlaceFlag, cRescueBook::tFlag l_fnFlag) {
    m_fnPlaceFlag = std::move(l_fnPlaceFlag);
    m_fnFlag = std::move(l_fnFlag);
    m_oFolk.f_SetFlag(m_fnFlag);
}

bool cTownCrowd::f_Read() {
    if (!m_fnPlaceFlag || !m_fnFlag) return false;
    const std::vector<sRescued> l_vOld = m_oBook.f_Rows();
    m_oBook.f_Read(m_oPeople, m_fnPlaceFlag, m_fnFlag);
    m_pOpen = m_oFavors.f_Open(m_oPeople, m_oBook, m_fnFlag);
    m_iAsking = -1;
    for (size_t l_nI = 0; m_pOpen && l_nI < m_oPeople.m_vPeople.size(); l_nI++) if (m_oPeople.m_vPeople[l_nI].m_strId == m_pOpen->m_strWho) m_iAsking = (int)l_nI;
    m_oFolk.f_SetAsking(m_iAsking);
    if (l_vOld.size() != m_oBook.f_Rows().size()) return true;
    for (size_t l_nI = 0; l_nI < l_vOld.size(); l_nI++) if (l_vOld[l_nI].m_bHome != m_oBook.f_Rows()[l_nI].m_bHome) return true;
    return false;
}

void cTownCrowd::f_Enter(const cTownPlan& l_oPlan, bool l_bFresh, bool l_bNewMap, const glm::vec2& l_v2Meet) {
    if (l_bNewMap) m_oMap.f_Build(l_oPlan);
    m_oFolk.f_Enter(m_oPeople, m_oBook, l_oPlan, m_oMap, l_bFresh, l_v2Meet);
}

bool cTownCrowd::f_Dress(nlohmann::json& l_jTalk, const std::string& l_strWho) {
    if (!m_fnFlag) return false;
    bool l_bRescued = false;
    for (size_t l_nI = 0; l_nI < m_oBook.f_Rows().size(); l_nI++) l_bRescued |= m_oPeople.m_vPeople[l_nI].m_strId == l_strWho && m_oBook.f_Rows()[l_nI].m_bRescued;
    sTownFavorLabels l_oL;
    l_oL.m_strThanks = m_oLocale.f_Tr(TOWER_TEXT::g_pszTownGiftOk);
    l_oL.m_strLater = m_oLocale.f_Tr(TOWER_TEXT::g_pszTownAskLater);
    l_oL.m_strOk = m_oLocale.f_Tr(TOWER_TEXT::g_pszTownAskOk);
    if (m_pOpen && m_fnItemName)
        l_oL.m_strGive = game_detail::f_TrParam(game_detail::f_TrParam(m_oLocale.f_Tr(TOWER_TEXT::g_pszTownAskGive), field::g_pszItem, m_fnItemName(m_pOpen->m_strItem)), field::g_pszCount, std::to_string(m_pOpen->m_iCount));
    return m_oFavors.f_Dress(l_jTalk, l_strWho, l_bRescued, m_pOpen, m_fnFlag, l_oL);
}

std::string cTownCrowd::f_Name(int l_iWho) const { return m_oLocale.f_Tr(f_Person(l_iWho).m_strName.c_str()); }

int cTownCrowd::f_Under(const glm::vec2& l_v2Px, const sTownLook& l_oLook) const {
    int l_iBest = -1;
    float l_fBest = 1e9f;
    for (size_t l_nI = 0; l_nI < m_oFolk.f_Walkers().size(); l_nI++) {
        const sTownWalker& l_oW = m_oFolk.f_Walkers()[l_nI];
        const float l_fTall = f_Person((int)l_nI).m_fHeight;
        glm::vec2 l_v2Feet, l_v2Head;
        if (!l_oW.f_Out() || !l_oLook.m_fnToScreen(glm::vec3(l_oW.m_v2At.x, 0.0f, l_oW.m_v2At.y), l_v2Feet) || !l_oLook.m_fnToScreen(glm::vec3(l_oW.m_v2At.x, l_fTall, l_oW.m_v2At.y), l_v2Head)) continue;
        const float l_fHigh = std::max(24.0f, l_v2Feet.y - l_v2Head.y);   // (a finger is not smaller than that)
        const glm::vec2 l_v2Off = glm::abs(l_v2Px - (l_v2Feet + l_v2Head) * 0.5f);
        const glm::vec3 l_v3Head(l_oW.m_v2At.x, l_fTall, l_oW.m_v2At.y);
        const float l_fFar = glm::length(l_v3Head - l_oLook.m_v3Eye);
        if (l_v2Off.x < l_fHigh * 0.5f && l_v2Off.y < l_fHigh * 0.6f && l_fFar < l_fBest && l_oLook.m_pPlan->f_Clear(l_oLook.m_v3Eye, l_v3Head) >= 1.0f) { l_fBest = l_fFar; l_iBest = (int)l_nI; }
    }
    return l_iBest;
}

void cTownCrowd::f_FillUi(sUiMain& l_oM, const sTownLook& l_oLook, const glm::vec2& l_v2Hero, cTownLabels& l_oLabels) const {
    if (m_pOpen && m_iAsking >= 0 && m_fnFlag && m_fnHeld && m_fnItemName && cTownFavors::f_Asked(*m_pOpen, m_fnFlag)) {   // the request heard: what is still to find
        std::string l_strAsk = game_detail::f_TrParam(m_oLocale.f_Tr(TOWER_TEXT::g_pszTownAsk), field::g_pszName, f_Name(m_iAsking));
        l_strAsk = game_detail::f_TrParam(l_strAsk, field::g_pszItem, m_fnItemName(m_pOpen->m_strItem));
        l_strAsk = game_detail::f_TrParam(l_strAsk, field::g_pszHave, std::to_string(m_fnHeld(m_pOpen->m_strItem)));
        l_oM.m_strTownAsk = game_detail::f_TrParam(l_strAsk, field::g_pszCount, std::to_string(m_pOpen->m_iCount));
    }
    std::vector<std::pair<float, sUiTownPerson>> l_vAll;   // the nearest to the hero first
    for (size_t l_nI = 0; l_nI < m_oFolk.f_Walkers().size(); l_nI++) {
        const sTownWalker& l_oW = m_oFolk.f_Walkers()[l_nI];
        if (!l_oW.f_Out() || l_oW.m_fAlpha < 0.5f) continue;
        const float l_fFar = glm::length(l_oW.m_v2At - l_v2Hero);
        const bool l_bSay = l_oW.m_pSay && (!l_oLook.m_bNear || l_fFar < g_fSayNear), l_bAsks = (int)l_nI == m_iAsking, l_bName = l_oW.m_bNew || l_bAsks || (l_oLook.m_bNear && l_fFar < g_fNameNear);
        if (!l_bSay && !l_bName) continue;
        const float l_fGrown = f_Grown(glm::vec3(l_oW.m_v2At.x, 0.0f, l_oW.m_v2At.y), l_oLook.m_v3Eye);
        const glm::vec3 l_v3Head(l_oW.m_v2At.x, f_Person((int)l_nI).m_fHeight * l_fGrown + 0.15f, l_oW.m_v2At.y);
        glm::vec2 l_v2At;
        if (!l_oLook.m_fnToScreen(l_v3Head, l_v2At) || l_oLook.m_pPlan->f_Clear(l_oLook.m_v3Eye, l_v3Head) < 1.0f) continue;   // (behind a house)
        sUiTownPerson l_oP;
        l_oP.m_strName = l_bName ? (l_oW.m_bNew ? "! " : l_bAsks ? "? " : "") + f_Name((int)l_nI) : std::string();
        if (l_bSay) l_oP.m_strSay = m_oLocale.f_Field(l_oW.m_pSay->m_jText);
        l_oP.m_fX = l_v2At.x;
        l_oP.m_fY = l_v2At.y;
        l_oP.m_iWho = (int)l_nI;
        l_oP.m_bNew = l_oW.m_bNew || l_bAsks;
        l_vAll.push_back({l_oP.m_bNew ? l_fFar - 1000.0f : l_fFar, std::move(l_oP)});   // (one waiting for the hero before all)
    }
    std::sort(l_vAll.begin(), l_vAll.end(), [](const auto& l_oA, const auto& l_oB) { return l_oA.first < l_oB.first; });
    int l_iSaid = 0;
    for (auto& [l_fFar, l_oP] : l_vAll) {   // the nearer one is read
        glm::vec2 l_v2At(l_oP.m_fX, l_oP.m_fY);
        if (!l_oP.m_strSay.empty() && (l_iSaid >= g_iMostSaid || !l_oLabels.f_Say(l_v2At))) l_oP.m_strSay.clear();
        if (!l_oP.m_strSay.empty()) l_iSaid++;
        else if (l_oP.m_strName.empty() || !l_oLabels.f_Name(l_v2At, l_oP.m_bNew)) continue;
        l_oP.m_fX = l_v2At.x;
        l_oP.m_fY = l_v2At.y;
        l_oM.m_vTownPeople.push_back(std::move(l_oP));
    }
}

void cTownCrowd::f_AddShadows(std::vector<glm::vec4>& l_vOut) const {
    for (const sTownWalker& l_oW : m_oFolk.f_Walkers()) if (l_oW.f_Out() && l_oW.m_fAlpha > 0.4f) l_vOut.push_back(glm::vec4(l_oW.m_v2At.x, 0.05f, l_oW.m_v2At.y, 0.36f * l_oW.m_fAlpha));
}

// Each a picture standing on the ground, turned to the camera: it bobs with their steps and moves as their work does
void cTownCrowd::f_Draw(const sTownLook& l_oLook, double l_dClockMs) {
    glm::vec3 l_v3Right(l_oLook.m_mat4ViewProj[0][0], 0.0f, l_oLook.m_mat4ViewProj[2][0]);
    l_v3Right = glm::length(l_v3Right) > 1e-6f ? glm::normalize(l_v3Right) : glm::vec3(1.0f, 0.0f, 0.0f);
    const glm::vec3 l_v3Toward(-l_v3Right.z, 0.0f, l_v3Right.x);
    std::vector<std::pair<float, size_t>> l_vOrder;   // the far ones first
    for (size_t l_nI = 0; l_nI < m_oFolk.f_Walkers().size(); l_nI++) {
        const sTownWalker& l_oW = m_oFolk.f_Walkers()[l_nI];
        if (l_oW.f_Out() && l_oW.m_fAlpha > 0.01f) l_vOrder.push_back({-glm::length(glm::vec3(l_oW.m_v2At.x, 0.0f, l_oW.m_v2At.y) - l_oLook.m_v3Eye), l_nI});
    }
    std::sort(l_vOrder.begin(), l_vOrder.end());
    m_iOn3D = 0;
    l_vOrder.erase(std::remove_if(l_vOrder.begin(), l_vOrder.end(), [&](const auto& l_oOne) {   // those with a 3D figure
        const sTownWalker& l_oW = m_oFolk.f_Walkers()[l_oOne.second];
        const sTownPerson& l_oP = f_Person((int)l_oOne.second);
        const bool l_bDone = m_oFigures.f_Draw(m_oCast, m_pRen, l_oOne.second, l_oP.m_strActor, l_oW, l_oP.m_fHeight * f_Grown(glm::vec3(l_oW.m_v2At.x, 0.0f, l_oW.m_v2At.y), l_oLook.m_v3Eye), l_dClockMs);
        m_iOn3D += l_bDone ? 1 : 0;
        return l_bDone;
    }), l_vOrder.end());
    for (const auto& [l_fFar, l_nI] : l_vOrder) {
        const sTownWalker& l_oW = m_oFolk.f_Walkers()[l_nI];
        const float l_fT = (float)std::fmod(l_dClockMs * 0.001 + (double)l_nI * 0.37, 1000.0);
        float l_fTilt = 0.0f, l_fUp = 0.0f, l_fTall = 1.0f + 0.012f * std::sin(l_fT * 2.2f);   // (breathing)
        bool l_bLeft = std::sin(l_oW.m_fFace) * l_v3Right.x - std::cos(l_oW.m_fFace) * l_v3Right.z < -0.05f;   // the way they look, on the screen
        if (l_oW.m_eDoing == eTownDoing::Walk) {
            l_fUp = std::fabs(std::sin(l_oW.m_fStep * 4.2f)) * 0.06f;
            l_fTilt = std::sin(l_oW.m_fStep * 4.2f) * 0.05f;
        } else if (l_oW.m_eDoing == eTownDoing::Pause || l_oW.m_strMotion == town_motion::g_pszLook) l_bLeft = std::sin(l_fT * 1.3f) < 0.0f;
        else if (l_oW.m_strMotion == town_motion::g_pszNod) { const float l_fN = std::max(0.0f, std::sin(l_fT * 5.0f)); l_fTall = 1.0f - 0.12f * l_fN; l_fTilt = (l_bLeft ? -0.14f : 0.14f) * l_fN; }
        else if (l_oW.m_strMotion == town_motion::g_pszSway) l_fTilt = std::sin(l_fT * 3.4f) * 0.12f;
        else if (l_oW.m_strMotion == town_motion::g_pszHop) l_fUp = std::fabs(std::sin(l_fT * 5.0f)) * 0.22f;
        const sTownPerson& l_oP = f_Person((int)l_nI);
        const float l_fMpp = l_oP.m_fHeight * f_Grown(glm::vec3(l_oW.m_v2At.x, 0.0f, l_oW.m_v2At.y), l_oLook.m_v3Eye) / g_fPx;
        const glm::vec3 l_v3Up(0.0f, 1.0f, 0.0f);
        const glm::vec3 l_v3X = l_v3Right * std::cos(l_fTilt) - l_v3Up * std::sin(l_fTilt), l_v3Y = l_v3Up * std::cos(l_fTilt) + l_v3Right * std::sin(l_fTilt);
        glm::mat4 l_mat4M(1.0f);   // (0, 0): their feet; y of the picture goes down
        l_mat4M[0] = glm::vec4(l_v3X * l_fMpp, 0.0f);
        l_mat4M[1] = glm::vec4(-l_v3Y * (l_fMpp * l_fTall), 0.0f);
        l_mat4M[2] = glm::vec4(l_v3Toward, 0.0f);
        l_mat4M[3] = glm::vec4(l_oW.m_v2At.x, 0.05f + l_fUp, l_oW.m_v2At.y, 1.0f);
        const float l_arrTint[4] = {1.0f, 1.0f, 1.0f, l_oW.m_fAlpha};
        sQuad l_oQ = m_oArt.f_SpriteQuad(-g_fPx * 0.5f, -g_fPx, g_fPx, g_fPx, m_oArt.f_SpriteLayer(l_oP.m_strSprite), l_arrTint);
        if (l_bLeft) std::swap(l_oQ.m_arrUv[0], l_oQ.m_arrUv[2]);
        m_pRen->f_BeginWorld(&l_mat4M[0][0], true);
        m_pRen->f_DrawSprite(l_oQ);
        m_pRen->f_EndWorld();
    }
}

}  // namespace toms
