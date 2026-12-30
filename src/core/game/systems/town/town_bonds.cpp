// town_bonds.cpp -- see town_bonds.h.
#include "town_bonds.h"

#include "bond_names.h"
#include "field_keys.h"
#include "game_names.h"
#include "work_names.h"

#include <algorithm>

namespace toms {

void cTownBonds::f_Load(const nlohmann::json& l_jFile, const nlohmann::json& l_jPeople, const std::vector<sTownQuest>& l_vQuests) {
    m_vPeople.clear();
    m_vSteps.clear();
    if (!l_jFile.is_object() || !l_jPeople.is_object()) return;
    const nlohmann::json l_jList = nlohmann::json::array(), l_jNone = nlohmann::json::object();
    m_iErrand = l_jFile.value(field::g_pszErrandPoints, 10);
    m_iRequest = l_jFile.value(field::g_pszRequestPoints, 10);
    m_vSteps = l_jFile.value(field::g_pszBondSteps, std::vector<int>());
    const nlohmann::json l_jBonds = l_jFile.value(field::g_pszPeople, l_jNone), l_jFolk = l_jPeople.value(field::g_pszPeople, l_jList), l_jAsks = l_jPeople.value(field::g_pszRequests, l_jList);
    for (const nlohmann::json& l_jP : l_jFolk) {   // (in the order of the town's people)
        sTownBond l_oB;
        l_oB.m_strWho = l_jP.value(field::g_pszId, std::string());
        const auto l_itB = l_jBonds.find(l_oB.m_strWho);
        if (l_itB == l_jBonds.end()) continue;
        l_oB.m_strNameKey = l_jP.value(field::g_pszName, std::string());
        l_oB.m_strPlace = l_jP.value(field::g_pszPlace, std::string());
        const nlohmann::json l_jErrands = l_itB->value(field::g_pszErrands, l_jList), l_jRewards = l_itB->value(field::g_pszRewards, l_jList);
        for (const nlohmann::json& l_jE : l_jErrands) {
            sTownQuest l_oQ;
            l_oQ.m_strId = key_prefix::g_pszErrandQuest + l_oB.m_strWho + "." + std::to_string(l_oB.m_vErrands.size());
            l_oQ.m_strKind = quest_kind::g_pszHelp;
            l_oQ.m_jDesc = l_jE.value(field::g_pszDesc, l_jNone);
            l_oQ.m_vGoals.push_back({l_jE.value(field::g_pszJob, std::string()), std::string(), std::max(1, l_jE.value(field::g_pszCount, 1))});
            l_oB.m_vErrands.push_back(std::move(l_oQ));
        }
        for (const nlohmann::json& l_jR : l_jRewards) l_oB.m_vRewards.push_back(l_jR);
        for (const nlohmann::json& l_jR : l_jAsks) if (l_jR.value(field::g_pszWho, std::string()) == l_oB.m_strWho) l_oB.m_vRequests.push_back(l_jR.value(field::g_pszId, std::string()));
        for (const sTownQuest& l_oQ : l_vQuests) if (l_oQ.m_strFriend == l_oB.m_strWho) l_oB.m_vQuests.push_back({l_oQ.m_strId, l_oQ.m_iAffinity});
        m_vPeople.push_back(std::move(l_oB));
    }
}

const sTownBond* cTownBonds::f_Of(const std::string& l_strWho) const {
    for (const sTownBond& l_oB : m_vPeople) if (l_oB.m_strWho == l_strWho) return &l_oB;
    return nullptr;
}

int cTownBonds::f_Points(const sTownBond& l_oB) const {
    int l_iSum = m_iErrand * m_oRec.m_fnVar(key_prefix::g_pszErrandsDone + l_oB.m_strWho);
    for (const std::string& l_strR : l_oB.m_vRequests) if (m_oRec.m_fnFlag(key_prefix::g_pszTownDone + l_strR)) l_iSum += m_iRequest;
    for (const auto& [l_strQ, l_iPoints] : l_oB.m_vQuests) if (m_oRec.m_fnFlag(key_prefix::g_pszQuestDone + l_strQ)) l_iSum += l_iPoints;
    return std::clamp(l_iSum, 0, m_iMost);
}

int cTownBonds::f_Next(const sTownBond& l_oB) const {
    const int l_iHas = f_Points(l_oB);
    for (const int l_iStep : m_vSteps) if (l_iStep > l_iHas) return l_iStep;
    return 0;
}

// ---- errands ----

const sTownQuest* cTownBonds::f_Errand(const sTownBond& l_oB) const {
    if (l_oB.m_vErrands.empty() || f_Points(l_oB) >= m_iMost) return nullptr;
    return &l_oB.m_vErrands[(size_t)std::max(0, m_oRec.m_fnVar(key_prefix::g_pszErrandsDone + l_oB.m_strWho)) % l_oB.m_vErrands.size()];
}

void cTownBonds::f_TakeErrand(const cTownWorkBook& l_oBook, const sTownBond& l_oB) const {
    const sTownQuest* l_pE = f_Errand(l_oB);
    if (!l_pE) return;
    for (const sTownBond& l_oO : m_vPeople)
        for (const sTownQuest& l_oQ : l_oO.m_vErrands) if (m_oRec.m_fnFlag(key_prefix::g_pszQuestOn + l_oQ.m_strId)) m_oRec.m_fnSetFlag(key_prefix::g_pszQuestOn + l_oQ.m_strId, false);
    l_oBook.f_Take(*l_pE);
}

void cTownBonds::f_FinishErrand(const sTownBond& l_oB) const {
    const sTownQuest* l_pE = f_Errand(l_oB);
    if (!l_pE) return;
    m_oRec.m_fnSetFlag(key_prefix::g_pszQuestOn + l_pE->m_strId, false);
    const std::string l_strVar = key_prefix::g_pszErrandsDone + l_oB.m_strWho;
    m_oRec.m_fnSetVar(l_strVar, m_oRec.m_fnVar(l_strVar) + 1);
}

// ---- the steps ----

std::string cTownBonds::f_Seen(const sTownBond& l_oB, size_t l_nStep) const { return key_prefix::g_pszBondSeen + l_oB.m_strWho + "." + std::to_string(m_vSteps[l_nStep]); }

sBondStep cTownBonds::f_Pending() const {
    for (size_t l_nW = 0; l_nW < m_vPeople.size(); l_nW++) {
        if (!f_Home(m_vPeople[l_nW])) continue;   // (it waits until they are back from the tower)
        const int l_iHas = f_Points(m_vPeople[l_nW]);
        for (size_t l_nS = 0; l_nS < m_vSteps.size() && m_vSteps[l_nS] <= l_iHas; l_nS++)
            if (!m_oRec.m_fnFlag(f_Seen(m_vPeople[l_nW], l_nS))) return {(int)l_nW, (int)l_nS};
    }
    return {};
}

std::string cTownBonds::f_Scene(const sBondStep& l_oS) const { return key_prefix::g_pszBondScene + m_vPeople[(size_t)l_oS.m_iWho].m_strWho + "_" + std::to_string(m_vSteps[(size_t)l_oS.m_iStep]); }
void cTownBonds::f_Given(const sBondStep& l_oS) const { m_oRec.m_fnSetFlag(f_Seen(m_vPeople[(size_t)l_oS.m_iWho], (size_t)l_oS.m_iStep), true); }

}  // namespace toms
