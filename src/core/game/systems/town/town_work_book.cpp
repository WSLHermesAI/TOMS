// town_work_book.cpp -- see town_work_book.h.
#include "town_work_book.h"

#include "bond_names.h"
#include "field_keys.h"
#include "tower_names.h"
#include "town_names.h"
#include "work_names.h"

#include <algorithm>
#include <cmath>

namespace toms {
namespace {

std::vector<sWorkFind> f_Finds(const nlohmann::json& l_jIn, const char* l_pszKey) {
    std::vector<sWorkFind> l_vOut;
    const nlohmann::json l_jList = l_jIn.value(l_pszKey, nlohmann::json::array());
    for (const nlohmann::json& l_jF : l_jList)
        l_vOut.push_back({l_jF.value(field::g_pszItem, std::string()), std::max(1, l_jF.value(field::g_pszCount, 1)), l_jF.value(field::g_pszMinScore, 0), l_jF.value(field::g_pszWeight, 1.0f)});
    return l_vOut;
}

std::string f_LevelVar(const char* l_pszPrefix, const sTownJob& l_oJ, int l_iLevel) { return l_pszPrefix + l_oJ.m_strId + "." + std::to_string(l_iLevel); }
std::string f_FromVar(const sTownQuest& l_oQ, const std::string& l_strJob) { return key_prefix::g_pszQuestFrom + l_oQ.m_strId + "." + l_strJob; }

}  // namespace

void cTownWorkBook::f_Load(const nlohmann::json& l_jFile) {
    m_vJobs.clear();
    m_vQuests.clear();
    if (!l_jFile.is_object()) return;
    m_iPaidTimes = l_jFile.value(field::g_pszPaidTimes, 5);
    m_iPass = l_jFile.value(field::g_pszPassScore, 50);
    m_iLevelScore = l_jFile.value(field::g_pszLevelScore, 80);
    m_iLevelGood = l_jFile.value(field::g_pszLevelGood, 3);
    m_iLevelPlays = l_jFile.value(field::g_pszLevelPlays, 30);
    m_fPerChapter = l_jFile.value(field::g_pszPerChapter, 0.0f);
    const nlohmann::json l_jJobs = l_jFile.value(field::g_pszJobs, nlohmann::json::array()), l_jQuests = l_jFile.value(field::g_pszQuests, nlohmann::json::array()), l_jNone = nlohmann::json::object();
    for (const nlohmann::json& l_jJ : l_jJobs) {
        sTownJob l_oJ;
        l_oJ.m_strId = l_jJ.value(field::g_pszId, std::string());
        l_oJ.m_strPlay = l_jJ.value(field::g_pszPlay, l_oJ.m_strId);
        l_oJ.m_jTitle = l_jJ.value(field::g_pszTitle, l_jNone);
        l_oJ.m_jDesc = l_jJ.value(field::g_pszDesc, l_jNone);
        const nlohmann::json l_jLevels = l_jJ.value(field::g_pszLevels, nlohmann::json::array());
        for (const nlohmann::json& l_jL : l_jLevels) {
            sJobLevel l_oL;
            l_oL.m_jHow = l_jL.value(field::g_pszHow, l_jNone);
            const nlohmann::json l_jGold = l_jL.value(field::g_pszGold, nlohmann::json::array({0, 0}));
            l_oL.m_iGoldLow = l_jGold.at(0).get<int>();
            l_oL.m_iGoldHigh = l_jGold.at(1).get<int>();
            l_oL.m_jRules = l_jL.value(field::g_pszRules, l_jNone);
            l_oL.m_vFinds = f_Finds(l_jL, field::g_pszFinds);
            l_oL.m_iFindCount = std::max(0, l_jL.value(field::g_pszFindCount, 1));
            l_oJ.m_vLevels.push_back(std::move(l_oL));
        }
        if (l_oJ.m_vLevels.empty()) l_oJ.m_vLevels.emplace_back();
        m_vJobs.push_back(std::move(l_oJ));
    }
    for (const nlohmann::json& l_jQ : l_jQuests) {
        sTownQuest l_oQ;
        l_oQ.m_strId = l_jQ.value(field::g_pszId, std::string());
        l_oQ.m_strKind = l_jQ.value(field::g_pszKind, std::string(quest_kind::g_pszHelp));
        l_oQ.m_jTitle = l_jQ.value(field::g_pszTitle, l_jNone);
        l_oQ.m_jDesc = l_jQ.value(field::g_pszDesc, l_jNone);
        const nlohmann::json l_jGoals = l_jQ.value(field::g_pszGoals, nlohmann::json::array());
        for (const nlohmann::json& l_jG : l_jGoals) l_oQ.m_vGoals.push_back({l_jG.value(field::g_pszJob, std::string()), l_jG.value(field::g_pszItem, std::string()), std::max(1, l_jG.value(field::g_pszCount, 1))});
        l_oQ.m_iGold = l_jQ.value(field::g_pszGold, 0);
        l_oQ.m_vItems = f_Finds(l_jQ, field::g_pszItems);
        l_oQ.m_strWeapon = l_jQ.value(field::g_pszWeapon, std::string());
        l_oQ.m_strMaterial = l_jQ.value(field::g_pszMaterial, std::string());
        l_oQ.m_strAfter = l_jQ.value(field::g_pszAfter, std::string());
        l_oQ.m_strAfterQuest = l_jQ.value(field::g_pszAfterQuest, std::string());
        l_oQ.m_strOpens = l_jQ.value(field::g_pszOpens, std::string());
        l_oQ.m_strRescued = l_jQ.value(field::g_pszRescued, std::string());
        l_oQ.m_strFriend = l_jQ.value(field::g_pszFriend, std::string());
        l_oQ.m_iAffinity = l_jQ.value(field::g_pszAffinity, 0);
        m_vQuests.push_back(std::move(l_oQ));
    }
}

const sTownJob* cTownWorkBook::f_Job(const std::string& l_strId) const {
    for (const sTownJob& l_oJ : m_vJobs) if (l_oJ.m_strId == l_strId) return &l_oJ;
    return nullptr;
}

// ---- jobs ----

int cTownWorkBook::f_PaidLeft() const { return m_bAllOpen ? m_iPaidTimes : std::max(0, m_iPaidTimes - m_oRec.m_fnVar(run_flag::g_pszWorkPaid)); }

int cTownWorkBook::f_Pay(const sJobLevel& l_oL, int l_iScore, int l_iChapters) const {
    if (l_iScore < m_iPass) return 0;
    const float l_fT = m_iPass >= 100 ? 1.0f : (float)(l_iScore - m_iPass) / (float)(100 - m_iPass);
    return (int)std::lround(((float)l_oL.m_iGoldLow + (float)(l_oL.m_iGoldHigh - l_oL.m_iGoldLow) * l_fT) * (1.0f + m_fPerChapter * (float)std::max(0, l_iChapters)));
}

const sWorkFind* cTownWorkBook::f_Find(const sJobLevel& l_oL, int l_iScore, std::mt19937& l_oRng) const {
    if (l_iScore < m_iPass) return nullptr;
    float l_fAll = 0.0f;
    for (const sWorkFind& l_oF : l_oL.m_vFinds) if (l_iScore >= l_oF.m_iMinScore) l_fAll += l_oF.m_fWeight;
    float l_fAt = std::uniform_real_distribution<float>(0.0f, 1.0f)(l_oRng) * l_fAll;
    const sWorkFind* l_pLast = nullptr;
    for (const sWorkFind& l_oF : l_oL.m_vFinds) {
        if (l_iScore < l_oF.m_iMinScore) continue;
        l_pLast = &l_oF;
        if ((l_fAt -= l_oF.m_fWeight) <= 0.0f) break;
    }
    return l_pLast;
}

bool cTownWorkBook::f_NoteJob(const sTownJob& l_oJ, int l_iLevel, int l_iScore) {
    const int l_iWere = f_LevelsOpen(l_oJ);
    const std::string l_strPlays = f_LevelVar(key_prefix::g_pszWorkPlays, l_oJ, l_iLevel), l_strHigh = f_LevelVar(key_prefix::g_pszWorkHigh, l_oJ, l_iLevel);
    m_oRec.m_fnSetVar(l_strPlays, m_oRec.m_fnVar(l_strPlays) + 1);
    if (l_iScore > m_iLevelScore) m_oRec.m_fnSetVar(l_strHigh, m_oRec.m_fnVar(l_strHigh) + 1);
    const bool l_bOpened = f_LevelsOpen(l_oJ) > l_iWere;
    if (l_iScore < m_iPass) return l_bOpened;   // (badly done: nothing paid, nothing used up)
    m_oRec.m_fnSetVar(key_prefix::g_pszWorkPass + l_oJ.m_strId, m_oRec.m_fnVar(key_prefix::g_pszWorkPass + l_oJ.m_strId) + 1);
    if (!m_bAllOpen && f_PaidLeft() > 0) m_oRec.m_fnSetVar(run_flag::g_pszWorkPaid, m_oRec.m_fnVar(run_flag::g_pszWorkPaid) + 1);
    return l_bOpened;
}

// ---- the levels ----

int cTownWorkBook::f_HighsLeft(const sTownJob& l_oJ, int l_iLevel) const { return std::max(0, m_iLevelGood - m_oRec.m_fnVar(f_LevelVar(key_prefix::g_pszWorkHigh, l_oJ, l_iLevel))); }
int cTownWorkBook::f_PlaysLeft(const sTownJob& l_oJ, int l_iLevel) const { return std::max(0, m_iLevelPlays - m_oRec.m_fnVar(f_LevelVar(key_prefix::g_pszWorkPlays, l_oJ, l_iLevel))); }

int cTownWorkBook::f_LevelsOpen(const sTownJob& l_oJ) const {
    if (m_bAllOpen) return (int)l_oJ.m_vLevels.size();
    int l_iOpen = 1;
    while (l_iOpen < (int)l_oJ.m_vLevels.size() && (f_HighsLeft(l_oJ, l_iOpen) == 0 || f_PlaysLeft(l_oJ, l_iOpen) == 0)) l_iOpen++;
    return l_iOpen;
}

int cTownWorkBook::f_LevelNow(const sTownJob& l_oJ) const { return std::clamp(m_oRec.m_fnVar(key_prefix::g_pszWorkLevel + l_oJ.m_strId), 1, f_LevelsOpen(l_oJ)); }

bool cTownWorkBook::f_ChooseLevel(const sTownJob& l_oJ, int l_iLevel) const {
    if (l_iLevel < 1 || l_iLevel > f_LevelsOpen(l_oJ)) return false;
    m_oRec.m_fnSetVar(key_prefix::g_pszWorkLevel + l_oJ.m_strId, l_iLevel);
    return true;
}

// ---- quests ----

int cTownWorkBook::f_Have(const sTownQuest& l_oQ, const sQuestGoal& l_oG) const {
    if (!l_oG.m_strItem.empty()) return std::min(l_oG.m_iCount, m_oRec.m_fnHeld(l_oG.m_strItem));
    return std::clamp(m_oRec.m_fnVar(key_prefix::g_pszWorkPass + l_oG.m_strJob) - m_oRec.m_fnVar(f_FromVar(l_oQ, l_oG.m_strJob)), 0, l_oG.m_iCount);
}

eQuestState cTownWorkBook::f_State(const sTownQuest& l_oQ) const {
    if (m_oRec.m_fnFlag(key_prefix::g_pszQuestDone + l_oQ.m_strId)) return eQuestState::Done;
    if (!m_oRec.m_fnFlag(key_prefix::g_pszQuestOn + l_oQ.m_strId)) {
        if (m_bAllOpen) return eQuestState::Open;
        if (!l_oQ.m_strAfter.empty() && !m_oRec.m_fnCleared(l_oQ.m_strAfter)) return eQuestState::Locked;
        if (!l_oQ.m_strRescued.empty() && m_oRec.m_fnHome && !m_oRec.m_fnHome(l_oQ.m_strRescued)) return eQuestState::Locked;
        if (!l_oQ.m_strAfterQuest.empty() && !m_oRec.m_fnFlag(key_prefix::g_pszQuestDone + l_oQ.m_strAfterQuest)) return eQuestState::Locked;
        return eQuestState::Open;
    }
    for (const sQuestGoal& l_oG : l_oQ.m_vGoals) if (f_Have(l_oQ, l_oG) < l_oG.m_iCount) return eQuestState::Taken;
    if (!l_oQ.m_strMaterial.empty() && m_oRec.m_fnHeld(l_oQ.m_strMaterial) > 0) return eQuestState::Taken;   // (he has one already: it waits until that one is used)
    return eQuestState::Ready;
}

void cTownWorkBook::f_Take(const sTownQuest& l_oQ) const {
    for (const sQuestGoal& l_oG : l_oQ.m_vGoals) if (!l_oG.m_strJob.empty()) m_oRec.m_fnSetVar(f_FromVar(l_oQ, l_oG.m_strJob), m_oRec.m_fnVar(key_prefix::g_pszWorkPass + l_oG.m_strJob));
    m_oRec.m_fnSetFlag(key_prefix::g_pszQuestOn + l_oQ.m_strId, true);
}

void cTownWorkBook::f_Finish(const sTownQuest& l_oQ) { m_oRec.m_fnSetFlag(key_prefix::g_pszQuestDone + l_oQ.m_strId, true); }

int cTownWorkBook::f_Beaten(const sTownQuest& l_oQ) const { return m_oRec.m_fnVar(std::string(key_prefix::g_pszWorkPass) + town_job::g_pszDefeat) - m_oRec.m_fnVar(f_FromVar(l_oQ, town_job::g_pszDefeat)); }

void cTownWorkBook::f_NoteDefeat() const {
    const std::string l_strVar = std::string(key_prefix::g_pszWorkPass) + town_job::g_pszDefeat;
    m_oRec.m_fnSetVar(l_strVar, m_oRec.m_fnVar(l_strVar) + 1);
}

// ---- what the quests built ----

nlohmann::json cTownWorkBook::f_BuiltTown(const nlohmann::json& l_jTown, const std::function<bool(const std::string&)>& l_fnFlag) {
    nlohmann::json l_jOut = l_jTown;
    for (const char* l_pszList : {field::g_pszProps, field::g_pszTrees}) {
        const auto l_itL = l_jOut.find(l_pszList);
        if (l_itL == l_jOut.end() || !l_itL->is_array()) continue;
        nlohmann::json l_jStand = nlohmann::json::array();
        for (const nlohmann::json& l_jP : *l_itL) {
            const std::string l_strQuest = l_jP.value(field::g_pszQuest, std::string());
            const std::string l_strUntil = l_jP.value(field::g_pszUntilQuest, std::string());
            if (!l_strUntil.empty() && l_fnFlag && l_fnFlag(key_prefix::g_pszQuestDone + l_strUntil)) continue;
            if (l_strQuest.empty() || (l_fnFlag && l_fnFlag(key_prefix::g_pszQuestDone + l_strQuest))) l_jStand.push_back(l_jP);
        }
        *l_itL = std::move(l_jStand);
    }
    const auto l_itPlots = l_jOut.find(field::g_pszPlots);
    if (l_itPlots == l_jOut.end() || !l_itPlots->is_array()) return l_jOut;
    for (nlohmann::json& l_jP : *l_itPlots) {
        const std::string l_strQuest = l_jP.value(field::g_pszBuildQuest, std::string());
        if (l_strQuest.empty() || (l_fnFlag && l_fnFlag(key_prefix::g_pszQuestDone + l_strQuest))) continue;
        l_jP[field::g_pszBuilt] = false;
        const nlohmann::json l_jRuin = l_jP.value(field::g_pszRuin, nlohmann::json::object());
        const bool l_bSite = l_fnFlag && l_fnFlag(key_prefix::g_pszQuestOn + l_strQuest);
        if (l_bSite) {
            const std::vector<float> l_vBlock = l_jP.value(field::g_pszBlock, std::vector<float>{town_model::g_fSiteWide});
            const float l_fScale = *std::max_element(l_vBlock.begin(), l_vBlock.end()) / town_model::g_fSiteWide;
            l_jP[field::g_pszModel] = town_model::g_pszSite;
            l_jP[field::g_pszScale] = l_fScale;
            l_jP[field::g_pszHeight] = l_fScale * town_model::g_fSiteHigh;
            continue;
        }
        l_jP[field::g_pszModel] = l_jRuin.value(field::g_pszModel, std::string());
        l_jP[field::g_pszScale] = l_jRuin.value(field::g_pszScale, 1.0f);
        l_jP[field::g_pszHeight] = l_jRuin.value(field::g_pszHeight, l_jP.value(field::g_pszHeight, 4.0f));
    }
    return l_jOut;
}

const nlohmann::json* cTownWorkBook::f_RuinOf(const nlohmann::json& l_jTown, const std::string& l_strAct, const std::function<bool(const std::string&)>& l_fnFlag) {
    const auto l_itPlots = l_jTown.is_object() ? l_jTown.find(field::g_pszPlots) : l_jTown.end();
    if (l_strAct.empty() || l_itPlots == l_jTown.end()) return nullptr;
    for (const nlohmann::json& l_jP : *l_itPlots) {
        if (l_jP.value(field::g_pszAct, std::string()) != l_strAct) continue;
        const std::string l_strQuest = l_jP.value(field::g_pszBuildQuest, std::string());
        return l_strQuest.empty() || (l_fnFlag && l_fnFlag(key_prefix::g_pszQuestDone + l_strQuest)) ? nullptr : &l_jP;
    }
    return nullptr;
}

std::string cTownWorkBook::f_BuiltKey(const nlohmann::json& l_jTown, const std::function<bool(const std::string&)>& l_fnFlag) {
    std::string l_strOut;
    const nlohmann::json l_jPlots = l_jTown.value(field::g_pszPlots, nlohmann::json::array());
    for (const nlohmann::json& l_jP : l_jPlots)
        if (const std::string l_strQuest = l_jP.value(field::g_pszBuildQuest, std::string()); !l_strQuest.empty() && l_fnFlag)
            if (const bool l_bDone = l_fnFlag(key_prefix::g_pszQuestDone + l_strQuest); l_bDone || l_fnFlag(key_prefix::g_pszQuestOn + l_strQuest)) l_strOut += "," + l_strQuest + (l_bDone ? "," : "?,");
    for (const char* l_pszList : {field::g_pszProps, field::g_pszTrees}) {
        const auto l_itL = l_jTown.find(l_pszList);
        if (l_itL == l_jTown.end() || !l_itL->is_array()) continue;
        for (const nlohmann::json& l_jP : *l_itL) {
            const std::string l_strQuest = l_jP.value(field::g_pszQuest, l_jP.value(field::g_pszUntilQuest, std::string()));
            if (!l_strQuest.empty() && l_strOut.find("," + l_strQuest + ",") == std::string::npos && l_fnFlag && l_fnFlag(key_prefix::g_pszQuestDone + l_strQuest)) l_strOut += "," + l_strQuest + ",";
        }
    }
    return l_strOut;
}

}  // namespace toms
