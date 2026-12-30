// town_work_book.h -- the town's jobs and quests by their rules (docs/gameplay/50_TOWN_WORK.md; assets/data/town_work.json): what a job
// pays and finds, which quests are open, taken, ready or done, what each still needs. What was done is the run's flags and
// variables, read through sWorkRecord. No game, no window (unit.town_work_test).
#pragma once

#include <json.hpp>

#include <functional>
#include <random>
#include <string>
#include <vector>

namespace toms {

struct sWorkFind { std::string m_strItem; int m_iCount = 1, m_iMinScore = 0; float m_fWeight = 1.0f; };
struct sTownJob {
    std::string m_strId, m_strPlay;
    nlohmann::json m_jTitle, m_jDesc, m_jHow;          // {language: text}
    int m_iGoldLow = 0, m_iGoldHigh = 0;               // at the pass score, at 100
    nlohmann::json m_jRules;
    std::vector<sWorkFind> m_vFinds;
};

struct sQuestGoal { std::string m_strJob, m_strItem; int m_iCount = 1; };   // a job done well enough, or an item handed in
struct sTownQuest {
    std::string m_strId, m_strKind;                    // quest_kind
    nlohmann::json m_jTitle, m_jDesc;
    std::vector<sQuestGoal> m_vGoals;
    int m_iGold = 0;
    std::vector<sWorkFind> m_vItems;                   // the reward's
    std::string m_strWeapon, m_strMaterial;            // a weapon the store can build then, by this material
    std::string m_strAfter, m_strAfterQuest;           // open once this chapter was cleared, that quest done
    std::string m_strFriend;                           // a villager whose affinity it raises (town_bonds.h)
    int m_iAffinity = 0;
};
enum class eQuestState { Locked, Open, Taken, Ready, Done };

struct sWorkRecord {                                   // the run as the book reads and writes it
    std::function<bool(const std::string&)> m_fnFlag;
    std::function<void(const std::string&, bool)> m_fnSetFlag;
    std::function<int(const std::string&)> m_fnVar;
    std::function<void(const std::string&, int)> m_fnSetVar;
    std::function<int(const std::string&)> m_fnHeld;   // how many of an item are in the bag
    std::function<bool(const std::string&)> m_fnCleared;   // a chapter, by its id
};

class cTownWorkBook {
public:
    void f_Load(const nlohmann::json& l_jFile);
    void f_SetRecord(sWorkRecord l_oR) { m_oRec = std::move(l_oR); }
    const std::vector<sTownJob>& f_Jobs() const { return m_vJobs; }
    const std::vector<sTownQuest>& f_Quests() const { return m_vQuests; }
    const sTownJob* f_Job(const std::string& l_strId) const;

    int f_PassScore() const { return m_iPass; }
    int f_PaidLeft() const;                                             // jobs still paid before the next climb
    int f_Pay(const sTownJob& l_oJ, int l_iScore, int l_iChapters) const;   // the gold for a score (0 under the pass score)
    const sWorkFind* f_Find(const sTownJob& l_oJ, int l_iScore, std::mt19937& l_oRng) const;   // null: nothing found
    void f_NoteJob(const sTownJob& l_oJ, int l_iScore);                 // counted for the quests, and one paid job less

    eQuestState f_State(const sTownQuest& l_oQ) const;
    int f_Have(const sTownQuest& l_oQ, const sQuestGoal& l_oG) const;   // so far, at most the goal's count
    void f_Take(const sTownQuest& l_oQ) const;
    void f_Finish(const sTownQuest& l_oQ);                              // (its items are taken and its reward given by the caller)

    // The town file with only what stands: a prop or a tree with "quest" once that quest is done
    static nlohmann::json f_BuiltTown(const nlohmann::json& l_jTown, const std::function<bool(const std::string&)>& l_fnFlag);
    static std::string f_BuiltKey(const nlohmann::json& l_jTown, const std::function<bool(const std::string&)>& l_fnFlag);   // another town: another key

private:
    std::vector<sTownJob> m_vJobs;
    std::vector<sTownQuest> m_vQuests;
    sWorkRecord m_oRec;
    int m_iPaidTimes = 5, m_iPass = 50;
    float m_fPerChapter = 0.0f;
};

}  // namespace toms
