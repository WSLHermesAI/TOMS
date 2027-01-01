// town_work.h -- the town's notice board on the screen (docs/gameplay/50_TOWN_WORK.md): a tab for the town (its jobs, what helps it grow,
// what its people ask for, the materials of a few weapons) and one for each tower's story (its chapters, missions, events),
// a job played, and what it brought.
//
// Made once with the game and handed the bag, the run's record and the language; the rest it asks (f_SetHooks). It says what
// happened over the bus (sProgressChanged, sAnnounce, sWeaponBuildAsked). The rules are town_work_book.h, the plays job_play.h.
#pragma once

#include "game_fwd.h"
#include "town_bonds.h"
#include "town_work_book.h"
#include "town_trial.h"
#include "town_work_state.h"

#include <functional>
#include <memory>
#include <random>
#include <string>
#include <vector>

namespace toms {

class cJobPlay;
struct sJobCue;
struct sJobScene;
struct sUiWork;
struct sUiWorkRow;

struct sWorkTowerRow { std::string m_strSection, m_strTitle, m_strDesc, m_strState; bool m_bDone = false; };
struct sWorkTower { std::string m_strTitle; std::vector<sWorkTowerRow> m_vRows; };   // a tower's story: only to read

struct sWorkHooks {
    std::function<bool(const std::string&)> m_fnCleared;               // a chapter, by its id
    std::function<std::string(const std::string&)> m_fnChapterName;
    std::function<int()> m_fnChapters;                                 // how many of the first story are cleared: the pay
    std::function<std::vector<sWorkTower>()> m_fnTowers;
    std::function<bool(const std::string&)> m_fnPlaceOpen;             // a village place: whoever lives there is home
    std::function<std::string(const std::string&)> m_fnPlaceFlag;      // ... and the run flag that says so
    std::function<std::vector<std::string>(const std::string&)> m_fnStoreSells;   // what the shop sells once this quest is done
    std::function<bool()> m_fnDeveloper;                               // a developer's run: the board has the button that opens everything
};

struct sTownWorkData {
    sPlayer& m_oPl;
    cItemBook& m_oItems;
    cRunStoryState& m_oRun;
    cLocale& m_oLocale;
    sAudio& m_oAudio;
    cEventBus& m_oBus;
    sTownWorkState& m_oState;
};

class cTownWork : private sTownWorkData {
public:
    using sData = sTownWorkData;
    explicit cTownWork(const sData& l_oD);
    ~cTownWork();

    void f_Load(const nlohmann::json& l_jFile, const nlohmann::json& l_jBonds, const nlohmann::json& l_jPeople) { m_oBook.f_Load(l_jFile); m_oBonds.f_Load(l_jBonds, l_jPeople, m_oBook.f_Quests()); }
    void f_SetHooks(sWorkHooks l_oH);
    const cTownWorkBook& f_Book() const { return m_oBook; }
    const cTownBonds& f_Bonds() const { return m_oBonds; }             // the villagers' affinity (docs/gameplay/51)
    std::string f_BondText(const sTownBond& l_oB) const;               // "The Baker 30 / 100"
    bool f_On() const { return m_oState.f_On(); }                      // the board, a job, a result: nothing else is on the screen

    void f_Open(int l_iTab);                                           // 0 the town, 1.. the towers, then the villagers
    void f_Close();
    bool f_Event(const std::string& l_strName, int l_iArg);            // work_*; false: not one of its
    void f_Update(int l_iDtMs);

    // ---- the keys (a direction, Enter / Space, Escape) and a finger on the job's field
    void f_Move(int l_iDx, int l_iDy);
    void f_Confirm();
    void f_Back();
    void f_Steer(int l_iWay);                                          // held
    void f_HoldKey(bool l_bDown);                                      // Enter or Space, every frame: let go is an answer too
    void f_Tilt(bool l_bHas, float l_fAngle);                          // the phone's (tilt_sense.h), radians; level is how it was held as the job began
    bool f_WantsTilt() const;                                          // a job steered by it is on the screen
    void f_ChooseLevel(int l_iLevel);                                  // the chosen row's job
    void f_Pointer(int l_iPhase, float l_fX, float l_fY);              // 0 pressed, 1 moved, 2 let go; on the job's field

    void f_NoteDefeat();                                               // a monster beaten in the tower: the quests that ask for it
    std::string f_RuinText(const std::string& l_strPlace, const std::string& l_strQuest) const;   // why this place is closed: the quest that builds it, and who must be rescued first
    std::string f_News();                                              // the houses that can be built since the last time, told once; "": none

    void f_Build(sUiWork& l_oOut) const;
    sJobScene f_Scene() const;                                         // for the view (job_view.h)
    std::vector<sJobCue> f_TakeShown();                                // what happened since the last call
    void f_DebugLevel(int l_iLevel);                                   // a test: the job played now, again at this level
    void f_DebugFinish(int l_iScore);                                  // a test: the job over with this score

private:
    enum class eRow { Job, Quest, Tower, Friend, Trial };
    struct sRow { eRow m_eKind; int m_iAt; std::string m_strSection; };
    void f_MakeRows();
    void f_StartJob(const std::string& l_strId, int l_iLevel = 0);     // 0: the level chosen
    void f_Begin();                                                    // the first tap
    void f_EndJob(int l_iScore);
    void f_DoRow(int l_iRow);
    void f_Claim(const sTownQuest& l_oQ);
    void f_DoErrand(const sTownBond& l_oB);
    void f_FillFriend(const sTownBond& l_oB, sUiWorkRow& l_oOut) const;
    std::string f_BondGain(const std::string& l_strWho, int l_iPoints) const;
    int f_FriendTab() const { return (int)m_vTowers.size() + 1; }
    int f_LastTab() const { return f_FriendTab() + (f_Developer() ? 1 : 0); }   // a developer's: who is home, what stands (town_trial.h)
    void f_SetPage(eWorkPage l_eP);
    bool f_Developer() const { return m_oHooks.m_fnDeveloper && m_oHooks.m_fnDeveloper(); }
    void f_FillJob(const sTownJob& l_oJ, sUiWorkRow& l_oOut) const;
    void f_FillQuest(const sTownQuest& l_oQ, sUiWorkRow& l_oOut) const;
    std::string f_GoalText(const sTownQuest& l_oQ, const sQuestGoal& l_oG) const;
    std::string f_RewardText(const sTownQuest& l_oQ) const;
    std::string f_StoreMore(const sTownQuest& l_oQ) const;              // "New in the shop: ..."; "": nothing
    std::string f_LevelName(int l_iLevel) const;
    std::string f_LevelNeed(const sTownJob& l_oJ) const;               // what still opens the next one; "": all open
    std::string f_Gold(int l_iN) const;
    std::string f_ItemText(const std::string& l_strId, int l_iCount) const;
    void f_Give(const std::string& l_strId, int l_iCount);
    void f_TakeCues();
    void f_Happens(const sJobCue& l_oC);

    cTownWorkBook m_oBook;
    cTownBonds m_oBonds;
    cTownTrial m_oTrial;
    sWorkHooks m_oHooks;
    std::mt19937 m_oRng{std::random_device{}()};
    std::vector<sWorkTower> m_vTowers;                                 // read as the board opens
    std::vector<sRow> m_vRows;
    int m_iTab = 0, m_iSel = 0;
    // ---- the job
    std::string m_strJob;
    int m_iLevel = 1;
    bool m_bKeyHeld = false, m_bHasTilt = false;
    float m_fTilt = 0.0f, m_fLevelTilt = 0.0f;
    std::unique_ptr<cJobPlay> m_upPlay;
    bool m_bWaits = false;                                             // how it is played, until the first tap
    int m_iEndMs = 0, m_iShoutMs = 0, m_iHoldMs = 0;                   // hold: a hit stops the play a moment
    int m_iStreak = 0;                                                 // caught one after another: the sound goes up
    std::vector<sJobCue> m_vShown;
    std::string m_strShout;
    bool m_bShoutGood = false;
    // ---- what it brought
    int m_iScore = 0;
    bool m_bPassed = false;
    std::vector<std::string> m_vLines;
};

}  // namespace toms
