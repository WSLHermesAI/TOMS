// town_trial.cpp -- see town_trial.h.
#include "town_trial.h"

#include "bond_names.h"
#include "localization.h"
#include "run_state.h"
#include "text_keys.h"
#include "town_bonds.h"
#include "town_work_book.h"
#include "ui_state.h"
#include "work_names.h"

#include <algorithm>

namespace toms {
namespace {

constexpr int g_iRowJobs = 1, g_iRowBeaten = 2;
constexpr int g_iBeaten = 10;   // a press of "monsters beaten"
enum class eAll { AllHome = 1, NoneHome, AllBuilt, AllRuins, Real };

}  // namespace

void cTownTrial::f_Read(const std::function<std::string(const std::string&)>& l_fnPlaceFlag) {
    m_vHomes.clear();
    m_vHouses.clear();
    for (const sTownBond& l_oB : m_oBonds.f_People()) {
        const std::string l_strFlag = l_fnPlaceFlag ? l_fnPlaceFlag(l_oB.m_strPlace) : std::string();
        if (l_strFlag.empty()) continue;
        const auto l_itH = std::find_if(m_vHomes.begin(), m_vHomes.end(), [&](const sHome& l_oH) { return l_oH.m_strFlag == l_strFlag; });
        if (l_itH == m_vHomes.end()) m_vHomes.push_back({l_strFlag, {&l_oB}}); else l_itH->m_vWho.push_back(&l_oB);
    }
    for (const sTownQuest& l_oQ : m_oBook.f_Quests()) if (l_oQ.m_strKind == quest_kind::g_pszRebuild) m_vHouses.push_back(&l_oQ);
}

std::string cTownTrial::f_Section(int l_iRow) const {
    if (l_iRow == 0) return m_oLocale.f_Tr(WORK_TEXT::g_pszTrialSection);
    if (l_iRow == m_iFirst) return m_oLocale.f_Tr(WORK_TEXT::g_pszTrialPeople);
    if (l_iRow == m_iFirst + (int)m_vHomes.size()) return m_oLocale.f_Tr(WORK_TEXT::g_pszTrialHouses);
    return std::string();
}

int cTownTrial::f_HouseNow(const sTownQuest& l_oQ) const {
    return m_oRun.f_Flag(key_prefix::g_pszQuestDone + l_oQ.m_strId) ? 3 : m_oRun.f_Flag(key_prefix::g_pszQuestOn + l_oQ.m_strId) ? 2 : 1;
}

void cTownTrial::f_SetHouse(const sTownQuest& l_oQ, int l_iPick) {
    m_oRun.f_SetTrial(key_prefix::g_pszQuestOn + l_oQ.m_strId, l_iPick >= 2);
    m_oRun.f_SetTrial(key_prefix::g_pszQuestDone + l_oQ.m_strId, l_iPick >= 3);
}

void cTownTrial::f_Fill(int l_iRow, sUiWorkRow& l_oOut) const {
    auto l_fnPicks = [&](std::initializer_list<const char*> l_vKeys, int l_iNow) {
        for (const char* l_pszK : l_vKeys) {
            sUiRow l_oC;
            l_oC.m_strLabel = m_oLocale.f_Tr(l_pszK);
            l_oC.m_bEnabled = true;
            l_oC.m_bSelected = (int)l_oOut.m_vLevels.size() + 1 == l_iNow;
            l_oOut.m_vLevels.push_back(std::move(l_oC));
        }
    };
    l_oOut.m_strLook = work_state::g_pszOpen;
    if (l_iRow == 0) {
        l_oOut.m_strPic = quest_kind::g_pszRebuild;
        l_oOut.m_strTitle = m_oLocale.f_Tr(WORK_TEXT::g_pszTrialAll);
        l_oOut.m_strDesc = m_oLocale.f_Tr(WORK_TEXT::g_pszTrialAllDesc);
        l_fnPicks({WORK_TEXT::g_pszTrialAllHome, WORK_TEXT::g_pszTrialNoneHome, WORK_TEXT::g_pszTrialAllBuilt, WORK_TEXT::g_pszTrialAllRuin, WORK_TEXT::g_pszTrialReal}, m_oRun.f_HasTrial() ? 0 : (int)eAll::Real);
        return;
    }
    if (l_iRow == g_iRowJobs) {
        l_oOut.m_strPic = town_job::g_pszMine;
        l_oOut.m_strTitle = m_oLocale.f_Tr(WORK_TEXT::g_pszTrialJobs);
        l_oOut.m_strDesc = m_oLocale.f_Tr(WORK_TEXT::g_pszTrialJobsDesc);
        l_fnPicks({WORK_TEXT::g_pszTrialReal, WORK_TEXT::g_pszTrialJobsOpen}, m_oBook.f_AllOpen() ? 2 : 1);
        return;
    }
    if (l_iRow == g_iRowBeaten) {
        l_oOut.m_strPic = work_card::g_pszTower;
        l_oOut.m_strTitle = m_oLocale.f_Tr(WORK_TEXT::g_pszTrialBeaten);
        l_oOut.m_strDesc = m_oLocale.f_Tr(WORK_TEXT::g_pszTrialBeatenDesc);
        l_oOut.m_strButton = m_oLocale.f_Tr(WORK_TEXT::g_pszTrialAdd);
        return;
    }
    if (const int l_iHome = l_iRow - m_iFirst; l_iHome < (int)m_vHomes.size()) {
        const sHome& l_oH = m_vHomes[(size_t)l_iHome];
        l_oOut.m_strPic = work_card::g_pszWho + l_oH.m_vWho.front()->m_strWho;
        for (const sTownBond* l_pB : l_oH.m_vWho) l_oOut.m_strTitle += (l_oOut.m_strTitle.empty() ? "" : m_oLocale.f_Tr(WORK_TEXT::g_pszAnd)) + m_oLocale.f_Tr(l_pB->m_strNameKey.c_str());
        l_fnPicks({WORK_TEXT::g_pszTrialAway, WORK_TEXT::g_pszTrialHome}, m_oRun.f_Flag(l_oH.m_strFlag) ? 2 : 1);
        return;
    }
    const size_t l_nHouse = (size_t)(l_iRow - m_iFirst) - m_vHomes.size();
    if (l_nHouse >= m_vHouses.size()) return;
    l_oOut.m_strPic = quest_kind::g_pszRebuild;
    l_oOut.m_strTitle = m_oLocale.f_Field(m_vHouses[l_nHouse]->m_jTitle);
    l_fnPicks({WORK_TEXT::g_pszTrialRuin, WORK_TEXT::g_pszTrialSite, WORK_TEXT::g_pszTrialBuilt}, f_HouseNow(*m_vHouses[l_nHouse]));
}

void cTownTrial::f_Do(int l_iRow, int l_iPick) {
    if (l_iRow == 0) {
        const eAll l_eA = (eAll)l_iPick;
        if (l_eA == eAll::AllHome || l_eA == eAll::NoneHome) for (const sHome& l_oH : m_vHomes) m_oRun.f_SetTrial(l_oH.m_strFlag, l_eA == eAll::AllHome);
        if (l_eA == eAll::AllBuilt || l_eA == eAll::AllRuins) for (const sTownQuest* l_pQ : m_vHouses) f_SetHouse(*l_pQ, l_eA == eAll::AllBuilt ? 3 : 1);
        if (l_eA == eAll::Real) m_oRun.f_ClearTrial();
    } else if (l_iRow == g_iRowJobs) {
        m_oBook.f_OpenAll(l_iPick > 0 ? l_iPick == 2 : !m_oBook.f_AllOpen());
    } else if (l_iRow == g_iRowBeaten) {
        const std::string l_strVar = std::string(key_prefix::g_pszWorkPass) + town_job::g_pszDefeat;
        m_oRun.f_SetVar(l_strVar, m_oRun.f_Var(l_strVar) + g_iBeaten);
    } else if (const int l_iHome = l_iRow - m_iFirst; l_iHome >= 0 && l_iHome < (int)m_vHomes.size()) {
        const std::string& l_strFlag = m_vHomes[(size_t)l_iHome].m_strFlag;
        m_oRun.f_SetTrial(l_strFlag, l_iPick > 0 ? l_iPick == 2 : !m_oRun.f_Flag(l_strFlag));
    } else if (const size_t l_nHouse = (size_t)(l_iRow - m_iFirst) - m_vHomes.size(); l_iRow > 0 && l_nHouse < m_vHouses.size())
        f_SetHouse(*m_vHouses[l_nHouse], l_iPick > 0 ? std::min(l_iPick, 3) : f_HouseNow(*m_vHouses[l_nHouse]) % 3 + 1);
}

}  // namespace toms
