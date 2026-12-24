// town_people.cpp -- see town_people.h.
#include "town_people.h"

#include "field_keys.h"
#include "game_names.h"

#include <algorithm>

namespace toms {
namespace {

glm::vec2 f_Range(const nlohmann::json& l_jIn, const char* l_pszKey, const glm::vec2& l_v2Else) {
    const auto l_itV = l_jIn.find(l_pszKey);
    if (l_itV == l_jIn.end() || !l_itV->is_array() || l_itV->size() != 2) return l_v2Else;
    const float l_fA = (*l_itV)[0].get<float>(), l_fB = (*l_itV)[1].get<float>();
    return l_fA < l_fB ? glm::vec2(l_fA, l_fB) : glm::vec2(l_fB, l_fA);
}

std::vector<sTownLine> f_Lines(const nlohmann::json& l_jIn, const char* l_pszKey) {
    std::vector<sTownLine> l_vOut;
    const auto l_itV = l_jIn.find(l_pszKey);
    if (l_itV == l_jIn.end() || !l_itV->is_array()) return l_vOut;
    for (const nlohmann::json& l_jL : *l_itV) {   // {"zh_TW": .., "en": ..}, or {"text": {..}, "flag": .., "until": ..}
        sTownLine l_oL;
        l_oL.m_jText = l_jL.contains(field::g_pszText) ? l_jL[field::g_pszText] : l_jL;
        l_oL.m_strFlag = l_jL.contains(field::g_pszText) ? l_jL.value(field::g_pszFlag, std::string()) : std::string();
        l_oL.m_strUntil = l_jL.contains(field::g_pszText) ? l_jL.value(field::g_pszUntil, std::string()) : std::string();
        l_vOut.push_back(std::move(l_oL));
    }
    return l_vOut;
}

}  // namespace

bool sTownPeople::f_Load(const nlohmann::json& l_jFile) {
    m_vPeople.clear();
    m_vChats.clear();
    if (!l_jFile.is_object()) return false;
    m_iMostOut = std::max(0, l_jFile.value(field::g_pszMostOut, 10));
    const nlohmann::json l_jPeople = l_jFile.value(field::g_pszPeople, nlohmann::json::array());
    for (const nlohmann::json& l_jP : l_jPeople) {
        sTownPerson l_oP;
        l_oP.m_strId = l_jP.value(field::g_pszId, std::string());
        l_oP.m_strPlace = l_jP.value(field::g_pszPlace, std::string());
        l_oP.m_strName = l_jP.value(field::g_pszName, std::string());
        l_oP.m_strSprite = l_jP.value(field::g_pszSprite, std::string());
        l_oP.m_strActor = l_jP.value(field::g_pszActor, std::string());
        l_oP.m_vHomes = l_jP.value(field::g_pszHome, std::vector<std::string>());
        l_oP.m_strAloneUntil = l_jP.value(field::g_pszAloneUntil, std::string());
        l_oP.m_vAreas = l_jP.value(field::g_pszAreas, std::vector<std::string>());
        l_oP.m_vLines = f_Lines(l_jP, field::g_pszLines);
        l_oP.m_vGreet = f_Lines(l_jP, field::g_pszGreet);
        l_oP.m_fSpeed = std::max(0.2f, l_jP.value(field::g_pszSpeed, l_oP.m_fSpeed));
        l_oP.m_fHeight = l_jP.value(field::g_pszHeight, l_oP.m_fHeight);
        l_oP.m_fPause = l_jP.value(field::g_pszPause, l_oP.m_fPause);
        l_oP.m_v2Inside = f_Range(l_jP, field::g_pszInside, l_oP.m_v2Inside);
        l_oP.m_v2Trips = f_Range(l_jP, field::g_pszTrips, l_oP.m_v2Trips);
        const nlohmann::json l_jWork = l_jP.value(field::g_pszWork, nlohmann::json::array());
        for (const nlohmann::json& l_jW : l_jWork) {
            sTownWork l_oW;
            l_oW.m_strArea = l_jW.value(field::g_pszArea, std::string());
            l_oW.m_strMotion = l_jW.value(field::g_pszMotion, std::string(town_motion::g_pszLook));
            l_oW.m_v2Seconds = f_Range(l_jW, field::g_pszSeconds, l_oW.m_v2Seconds);
            l_oW.m_vLines = f_Lines(l_jW, field::g_pszLines);
            l_oP.m_vWork.push_back(std::move(l_oW));
        }
        m_vPeople.push_back(std::move(l_oP));
    }
    const nlohmann::json l_jChats = l_jFile.value(field::g_pszChats, nlohmann::json::array());
    for (const nlohmann::json& l_jC : l_jChats) {
        const std::vector<std::string> l_vWho = l_jC.value(field::g_pszWho, std::vector<std::string>());
        m_vChats.push_back({l_vWho.empty() ? std::string() : l_vWho[0], l_vWho.size() < 2 ? std::string() : l_vWho[1], f_Lines(l_jC, field::g_pszLines)});
    }
    return !m_vPeople.empty();
}

std::string cRescueBook::f_MetFlag(const std::string& l_strId) { return key_prefix::g_pszTownMet + l_strId; }

void cRescueBook::f_Read(const sTownPeople& l_oPeople, const std::function<std::string(const std::string&)>& l_fnPlaceFlag, const tFlag& l_fnFlag) {
    m_vRows.assign(l_oPeople.m_vPeople.size(), {});
    m_iRescued = 0;
    for (size_t l_nI = 0; l_nI < m_vRows.size(); l_nI++) {
        const std::string l_strFlag = l_fnPlaceFlag(l_oPeople.m_vPeople[l_nI].m_strPlace);
        sRescued& l_oR = m_vRows[l_nI];
        l_oR.m_bHome = !l_strFlag.empty() && l_fnFlag(l_strFlag);
        l_oR.m_bRescued = l_oR.m_bHome && l_strFlag.rfind(key_prefix::g_pszHome, 0) == 0;
        l_oR.m_bMet = l_fnFlag(f_MetFlag(l_oPeople.m_vPeople[l_nI].m_strId));
        m_iRescued += l_oR.m_bRescued ? 1 : 0;
    }
}

}  // namespace toms
