// town_work.cpp -- see town_work.h.
#include "town_work.h"

#include "Audio.h"
#include "bond_names.h"
#include "event_bus.h"
#include "field_keys.h"
#include "game_events.h"
#include "game_helpers.h"
#include "item_book.h"
#include "job_play.h"
#include "localization.h"
#include "player.h"
#include "res_keys.h"
#include "run_state.h"
#include "stair_links.h"   // f_FillText
#include "story_signals.h"
#include "text_keys.h"
#include "tilt_sense.h"
#include "ui_names.h"
#include "ui_state.h"
#include "work_names.h"

#include <algorithm>

namespace toms {
namespace {

using game_detail::f_TrParam;

constexpr int g_iEndMs = 1400, g_iShoutMs = 700, g_iPopMs = 130;   // a job's last picture; a word over the field, coming up big

}  // namespace

cTownWork::cTownWork(const sData& l_oD) : sTownWorkData(l_oD), m_oTrial({m_oRun, m_oBook, m_oBonds, m_oLocale}) {}
cTownWork::~cTownWork() = default;

void cTownWork::f_SetHooks(sWorkHooks l_oH) {
    m_oHooks = std::move(l_oH);
    const sWorkRecord l_oRec = {[this](const std::string& l_strF) { return m_oRun.f_Flag(l_strF); },
                         [this](const std::string& l_strF, bool l_bOn) { m_oRun.f_SetFlag(l_strF, l_bOn); },
                         [this](const std::string& l_strV) { return m_oRun.f_Var(l_strV); },
                         [this](const std::string& l_strV, int l_iV) { m_oRun.f_SetVar(l_strV, l_iV); },
                         [this](const std::string& l_strI) { return (int)std::count(m_oPl.m_vInv.begin(), m_oPl.m_vInv.end(), l_strI); },
                         [this](const std::string& l_strC) { return m_oHooks.m_fnCleared && m_oHooks.m_fnCleared(l_strC); },
                         [this](const std::string& l_strWho) { const sTownBond* l_pB = m_oBonds.f_Of(l_strWho); return !l_pB || m_oBonds.f_Home(*l_pB); }};
    m_oBook.f_SetRecord(l_oRec);
    m_oBonds.f_SetRecord(l_oRec, m_oHooks.m_fnPlaceOpen);
}

// ---- the board ----

void cTownWork::f_SetPage(eWorkPage l_eP) {
    m_oState.m_ePage = l_eP;
    if (l_eP != eWorkPage::Play) m_upPlay.reset();
}

void cTownWork::f_Open(int l_iTab) {
    m_vTowers = m_oHooks.m_fnTowers ? m_oHooks.m_fnTowers() : std::vector<sWorkTower>();
    m_iTab = std::clamp(l_iTab, 0, f_LastTab());
    m_iSel = 0;
    f_SetPage(eWorkPage::Board);
    f_MakeRows();
    m_oAudio.f_Play(key::g_pszSfxConfirmClick);
}

void cTownWork::f_Close() {
    if (!m_oState.f_On()) return;
    f_SetPage(eWorkPage::None);
    m_oAudio.f_Play(key::g_pszSfxCloseUi);
}

void cTownWork::f_MakeRows() {
    m_vRows.clear();
    if (m_iTab > f_FriendTab()) {
        m_oTrial.f_Read(m_oHooks.m_fnPlaceFlag);
        for (int l_iI = 0; l_iI < m_oTrial.f_Rows(); l_iI++) m_vRows.push_back({eRow::Trial, l_iI, m_oTrial.f_Section(l_iI)});
    } else if (m_iTab == f_FriendTab()) {   // whoever is home
        for (size_t l_nI = 0; l_nI < m_oBonds.f_People().size(); l_nI++) if (m_oBook.f_AllOpen() || m_oBonds.f_Home(m_oBonds.f_People()[l_nI])) m_vRows.push_back({eRow::Friend, (int)l_nI, std::string()});
        if (!m_vRows.empty()) m_vRows.front().m_strSection = m_oLocale.f_Tr(WORK_TEXT::g_pszSectionFriends);
    } else if (m_iTab > 0) {
        const std::vector<sWorkTowerRow>& l_vR = m_vTowers[(size_t)m_iTab - 1].m_vRows;
        for (size_t l_nI = 0; l_nI < l_vR.size(); l_nI++) m_vRows.push_back({eRow::Tower, (int)l_nI, l_nI == 0 || l_vR[l_nI].m_strSection != l_vR[l_nI - 1].m_strSection ? l_vR[l_nI].m_strSection : std::string()});
    } else {
        const int l_iLeft = m_oBook.f_PaidLeft();
        std::string l_strSection;
        auto l_fnQuests = [&](const char* l_pszKind, int l_iPart) {   // of this kind: 0 what can be done, 1 what is not open yet, 2 the finished ones
            for (size_t l_nI = 0; l_nI < m_oBook.f_Quests().size(); l_nI++) {
                const sTownQuest& l_oQ = m_oBook.f_Quests()[l_nI];
                if (l_oQ.m_strKind != l_pszKind) continue;
                if (const eQuestState l_eS = m_oBook.f_State(l_oQ); (l_eS == eQuestState::Done ? 2 : l_eS == eQuestState::Locked ? 1 : 0) != l_iPart) continue;
                m_vRows.push_back({eRow::Quest, (int)l_nI, l_strSection});
                l_strSection.clear();
            }
        };
        l_strSection = m_oLocale.f_Tr(WORK_TEXT::g_pszSectionRebuild);
        l_fnQuests(quest_kind::g_pszRebuild, 0);   // the houses that can be built now stand first of all
        l_strSection = m_oLocale.f_Tr(WORK_TEXT::g_pszSectionJobs) + "　" + (l_iLeft > 0 ? f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszPaidLeft), field::g_pszN, std::to_string(l_iLeft)) : m_oLocale.f_Tr(WORK_TEXT::g_pszPaidNone));
        for (size_t l_nI = 0; l_nI < m_oBook.f_Jobs().size(); l_nI++) { m_vRows.push_back({eRow::Job, (int)l_nI, l_strSection}); l_strSection.clear(); }
        const struct { const char* m_pszKind; const char* m_pszText; } l_arrKinds[] = {{quest_kind::g_pszRebuild, WORK_TEXT::g_pszSectionRebuild},
            {quest_kind::g_pszBuild, WORK_TEXT::g_pszSectionBuild}, {quest_kind::g_pszHelp, WORK_TEXT::g_pszSectionHelp}, {quest_kind::g_pszWeapon, WORK_TEXT::g_pszSectionWeapon}};
        for (const auto& l_oK : l_arrKinds) {
            l_strSection = m_oLocale.f_Tr(l_oK.m_pszText);
            for (const int l_iPart : {0, 1, 2}) if (l_iPart > 0 || l_oK.m_pszKind != quest_kind::g_pszRebuild) l_fnQuests(l_oK.m_pszKind, l_iPart);
        }
    }
    m_iSel = std::clamp(m_iSel, 0, std::max(0, (int)m_vRows.size() - 1));
}

void cTownWork::f_DoRow(int l_iRow) {
    if (l_iRow < 0 || l_iRow >= (int)m_vRows.size()) return;
    m_iSel = l_iRow;
    const sRow& l_oR = m_vRows[(size_t)l_iRow];
    if (l_oR.m_eKind == eRow::Job) { f_StartJob(m_oBook.f_Jobs()[(size_t)l_oR.m_iAt].m_strId); return; }
    if (l_oR.m_eKind == eRow::Friend) { f_DoErrand(m_oBonds.f_People()[(size_t)l_oR.m_iAt]); return; }
    if (l_oR.m_eKind == eRow::Trial) { m_oTrial.f_Do(l_oR.m_iAt, 0); m_oAudio.f_Play(key::g_pszSfxConfirmClick); return; }
    if (l_oR.m_eKind != eRow::Quest) return;
    const sTownQuest& l_oQ = m_oBook.f_Quests()[(size_t)l_oR.m_iAt];
    const eQuestState l_eS = m_oBook.f_State(l_oQ);
    if (l_eS == eQuestState::Open) {
        m_oBook.f_Take(l_oQ);
        m_oAudio.f_Play(key::g_pszSfxConfirmClick);
        m_oBus.f_Publish(sNotify{f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszTakenLine), field::g_pszName, m_oLocale.f_Field(l_oQ.m_jTitle))});
        m_oBus.f_Publish(sProgressChanged{});
    } else if (l_eS == eQuestState::Ready) f_Claim(l_oQ);
    else m_oAudio.f_Play(key::g_pszSfxDeny);
}

void cTownWork::f_Give(const std::string& l_strId, int l_iCount) { m_oPl.m_vInv.insert(m_oPl.m_vInv.end(), (size_t)std::max(0, l_iCount), l_strId); }

void cTownWork::f_Claim(const sTownQuest& l_oQ) {
    for (const sQuestGoal& l_oG : l_oQ.m_vGoals)
        for (int l_iK = 0; l_iK < l_oG.m_iCount && !l_oG.m_strItem.empty(); l_iK++) {
            const auto l_it = std::find(m_oPl.m_vInv.begin(), m_oPl.m_vInv.end(), l_oG.m_strItem);
            if (l_it != m_oPl.m_vInv.end()) m_oPl.m_vInv.erase(l_it);
        }
    m_oBook.f_Finish(l_oQ);
    m_oPl.m_iGold += l_oQ.m_iGold;
    for (const sWorkFind& l_oF : l_oQ.m_vItems) f_Give(l_oF.m_strItem, l_oF.m_iCount);
    m_oAudio.f_Play(key::g_pszSfxBattleWin);
    const std::string l_strGot = f_RewardText(l_oQ);
    std::string l_strLine = m_oLocale.f_Field(l_oQ.m_jTitle);
    if (!l_strGot.empty()) l_strLine += "\n" + f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszRewardLine), field::g_pszLines, l_strGot);
    if (const std::string l_strGain = f_BondGain(l_oQ.m_strFriend, l_oQ.m_iAffinity); !l_strGain.empty()) l_strLine += "\n" + l_strGain;
    if (l_oQ.m_strKind == quest_kind::g_pszRebuild) l_strLine += "\n" + m_oLocale.f_Tr(WORK_TEXT::g_pszHouseBuilt);
    if (const std::string l_strMore = f_StoreMore(l_oQ); !l_strMore.empty()) l_strLine += "\n" + l_strMore;
    if (!l_oQ.m_strOpens.empty()) l_strLine += "\n" + m_oLocale.f_Tr(l_oQ.m_strOpens.c_str());
    if (l_oQ.m_strKind == quest_kind::g_pszBuild) l_strLine += "\n" + m_oLocale.f_Tr(WORK_TEXT::g_pszTownGrew);
    m_oBus.f_Publish(sAnnounce{m_oLocale.f_Tr(WORK_TEXT::g_pszDoneTitle), l_strLine});
    if (!l_oQ.m_strWeapon.empty()) m_oBus.f_Publish(sWeaponBuildAsked{l_oQ.m_strWeapon});   // its material into the bag, with its own dialog
    m_oBus.f_Publish(sProgressChanged{});
    m_oBus.f_Publish(sSaveAsked{});   // a reward is kept at once
    f_MakeRows();
}

void cTownWork::f_NoteDefeat() {
    m_oBook.f_NoteDefeat();
    for (const sTownQuest& l_oQ : m_oBook.f_Quests()) {   // the last one a quest asked for: said once
        if (m_oBook.f_State(l_oQ) != eQuestState::Taken && m_oBook.f_State(l_oQ) != eQuestState::Ready) continue;
        for (const sQuestGoal& l_oG : l_oQ.m_vGoals)
            if (l_oG.m_strJob == town_job::g_pszDefeat && m_oBook.f_Beaten(l_oQ) == l_oG.m_iCount) m_oBus.f_Publish(sNotify{f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszDefeatDone), field::g_pszName, m_oLocale.f_Field(l_oQ.m_jTitle))});
    }
}

std::string cTownWork::f_StoreMore(const sTownQuest& l_oQ) const {
    std::string l_strItems;
    if (m_oHooks.m_fnStoreSells) for (const std::string& l_strI : m_oHooks.m_fnStoreSells(l_oQ.m_strId)) l_strItems += (l_strItems.empty() ? "" : m_oLocale.f_Tr(WORK_TEXT::g_pszAnd)) + m_oItems.f_Name(l_strI, m_oLocale);
    return l_strItems.empty() ? l_strItems : f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszStoreMore), field::g_pszItems, l_strItems);
}

std::string cTownWork::f_News() {
    if (m_oRun.f_HasTrial() || m_oBook.f_AllOpen()) return std::string();   // (a developer's test: what it opens is no news)
    std::string l_strLines;
    for (const sTownQuest& l_oQ : m_oBook.f_Quests()) {
        const std::string l_strTold = key_prefix::g_pszQuestTold + l_oQ.m_strId;
        if (l_oQ.m_strKind != quest_kind::g_pszRebuild || m_oRun.f_Flag(l_strTold) || m_oBook.f_State(l_oQ) != eQuestState::Open) continue;
        m_oRun.f_SetFlag(l_strTold);
        l_strLines += (l_strLines.empty() ? "・" : "\n・") + m_oLocale.f_Field(l_oQ.m_jTitle);
    }
    if (l_strLines.empty()) return l_strLines;
    const bool l_bFirst = !m_oRun.f_Flag(run_flag::g_pszWorkNews);
    m_oRun.f_SetFlag(run_flag::g_pszWorkNews);
    return l_bFirst ? m_oLocale.f_Tr(WORK_TEXT::g_pszNewsFirst) : f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszNewsBody), field::g_pszLines, l_strLines);
}

// ---- the villagers' affinity (town_bonds.h, docs/gameplay/51); its scenes and rewards: game_bonds.cpp ----

std::string cTownWork::f_BondText(const sTownBond& l_oB) const {
    return f_FillText(m_oLocale.f_Tr(WORK_TEXT::g_pszBondNow), {{field::g_pszName, m_oLocale.f_Tr(l_oB.m_strNameKey.c_str())}, {field::g_pszN, std::to_string(m_oBonds.f_Points(l_oB))}});
}

std::string cTownWork::f_BondGain(const std::string& l_strWho, int l_iPoints) const {
    const sTownBond* l_pB = m_oBonds.f_Of(l_strWho);
    if (!l_pB || l_iPoints <= 0) return std::string();
    return f_FillText(m_oLocale.f_Tr(WORK_TEXT::g_pszBondGain), {{field::g_pszName, m_oLocale.f_Tr(l_pB->m_strNameKey.c_str())}, {field::g_pszN, std::to_string(l_iPoints)}});
}

void cTownWork::f_DoErrand(const sTownBond& l_oB) {
    const sTownQuest* l_pE = m_oBonds.f_Errand(l_oB);
    const eQuestState l_eS = l_pE ? m_oBook.f_State(*l_pE) : eQuestState::Done;
    if (l_eS == eQuestState::Open) {
        m_oBonds.f_TakeErrand(m_oBook, l_oB);
        m_oAudio.f_Play(key::g_pszSfxConfirmClick);
        m_oBus.f_Publish(sNotify{f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszTakenLine), field::g_pszName, m_oLocale.f_Tr(l_oB.m_strNameKey.c_str()))});
        m_oBus.f_Publish(sProgressChanged{});
    } else if (l_eS == eQuestState::Taken) f_StartJob(l_pE->m_vGoals.front().m_strJob);   // straight to the work
    else if (l_eS == eQuestState::Ready) {
        m_oBonds.f_FinishErrand(l_oB);
        m_oAudio.f_Play(key::g_pszSfxGetItem);
        m_oBus.f_Publish(sNotify{f_BondGain(l_oB.m_strWho, m_oBonds.f_ErrandPoints()) + "　" + f_BondText(l_oB)});
        m_oBus.f_Publish(sProgressChanged{});
    } else m_oAudio.f_Play(key::g_pszSfxDeny);
}

void cTownWork::f_FillFriend(const sTownBond& l_oB, sUiWorkRow& l_oOut) const {
    const sTownQuest* l_pE = m_oBonds.f_Errand(l_oB);
    const int l_iNext = m_oBonds.f_Next(l_oB);
    l_oOut.m_strPic = work_card::g_pszWho + l_oB.m_strWho;
    l_oOut.m_strTitle = f_BondText(l_oB);
    l_oOut.m_strBar = std::to_string(m_oBonds.f_Points(l_oB)) + "%";
    l_oOut.m_strReward = l_iNext > 0 ? f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszBondNext), field::g_pszN, std::to_string(l_iNext)) : m_oLocale.f_Tr(WORK_TEXT::g_pszBondFull);
    l_oOut.m_strLook = work_state::g_pszDone;
    if (!l_pE) return;
    l_oOut.m_strDesc = m_oLocale.f_Field(l_pE->m_jDesc);
    l_oOut.m_strGoal = f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszGoalLine), field::g_pszLines, f_GoalText(*l_pE, l_pE->m_vGoals.front()));
    const eQuestState l_eS = m_oBook.f_State(*l_pE);
    l_oOut.m_strLook = l_eS == eQuestState::Ready ? work_state::g_pszReady : l_eS == eQuestState::Taken ? work_state::g_pszTaken : work_state::g_pszOpen;
    l_oOut.m_strButton = m_oLocale.f_Tr(l_eS == eQuestState::Ready ? WORK_TEXT::g_pszBtnHandIn : l_eS == eQuestState::Taken ? WORK_TEXT::g_pszBtnWork : WORK_TEXT::g_pszBtnTake);
}

// ---- a job ----

void cTownWork::f_StartJob(const std::string& l_strId, int l_iLevel) {
    const sTownJob* l_pJ = m_oBook.f_Job(l_strId);
    if (!l_pJ) return;
    f_SetPage(eWorkPage::Play);
    m_strJob = l_strId;
    m_iLevel = l_iLevel > 0 ? l_iLevel : m_oBook.f_LevelNow(*l_pJ);
    m_upPlay = cJobPlay::f_Make(l_pJ->m_strPlay, l_pJ->f_Level(m_iLevel).m_jRules, m_oRng());
    if (!m_upPlay) { f_SetPage(eWorkPage::Board); return; }
    m_bWaits = true;
    m_iEndMs = m_iShoutMs = m_iHoldMs = m_iStreak = 0;
    m_vShown.clear();
    m_strShout.clear();
    m_oAudio.f_Play(key::g_pszSfxConfirmClick);
}

void cTownWork::f_EndJob(int l_iScore) {
    const sTownJob* l_pJ = m_oBook.f_Job(m_strJob);
    if (!l_pJ) { f_SetPage(eWorkPage::Board); return; }
    const sJobLevel& l_oL = l_pJ->f_Level(m_iLevel);
    m_iScore = l_iScore;
    m_bPassed = l_iScore >= m_oBook.f_PassScore();
    m_vLines.clear();
    if (m_bPassed) {
        if (m_oBook.f_PaidLeft() > 0) {
            const int l_iPay = m_oBook.f_Pay(l_oL, l_iScore, m_oHooks.m_fnChapters ? m_oHooks.m_fnChapters() : 0);
            m_oPl.m_iGold += l_iPay;
            m_vLines.push_back("+" + f_Gold(l_iPay));
            std::vector<std::pair<std::string, int>> l_vFound;   // the same thing twice: one entry
            for (int l_iK = 0; l_iK < l_oL.m_iFindCount; l_iK++)
                if (const sWorkFind* l_pF = m_oBook.f_Find(l_oL, l_iScore, m_oRng)) {
                    f_Give(l_pF->m_strItem, l_pF->m_iCount);
                    const auto l_itF = std::find_if(l_vFound.begin(), l_vFound.end(), [&](const auto& l_oP) { return l_oP.first == l_pF->m_strItem; });
                    if (l_itF == l_vFound.end()) l_vFound.emplace_back(l_pF->m_strItem, l_pF->m_iCount); else l_itF->second += l_pF->m_iCount;
                }
            std::string l_strFound;
            for (const auto& [l_strItem, l_iN] : l_vFound) l_strFound += (l_strFound.empty() ? "" : m_oLocale.f_Tr(WORK_TEXT::g_pszAnd)) + f_ItemText(l_strItem, l_iN);
            if (!l_strFound.empty()) m_vLines.push_back(f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszFound), field::g_pszName, l_strFound));
        } else m_vLines.push_back(m_oLocale.f_Tr(WORK_TEXT::g_pszUnpaid));
    } else m_vLines.push_back(f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszNeedScore), field::g_pszN, std::to_string(m_oBook.f_PassScore())));
    const bool l_bOpened = m_oBook.f_NoteJob(*l_pJ, m_iLevel, l_iScore);
    if (m_bPassed) {
        for (const sTownQuest& l_oQ : m_oBook.f_Quests()) {   // the quests it counted for
            const eQuestState l_eS = m_oBook.f_State(l_oQ);
            if (l_eS != eQuestState::Taken && l_eS != eQuestState::Ready) continue;
            for (const sQuestGoal& l_oG : l_oQ.m_vGoals)
                if (l_oG.m_strJob == m_strJob) m_vLines.push_back(m_oLocale.f_Field(l_oQ.m_jTitle) + "　" + std::to_string(m_oBook.f_Have(l_oQ, l_oG)) + " / " + std::to_string(l_oG.m_iCount));
        }
        for (const sTownBond& l_oB : m_oBonds.f_People()) {   // the errand it counted for
            const sTownQuest* l_pE = m_oBonds.f_Errand(l_oB);
            const eQuestState l_eS = l_pE ? m_oBook.f_State(*l_pE) : eQuestState::Done;
            if ((l_eS == eQuestState::Taken || l_eS == eQuestState::Ready) && l_pE->m_vGoals.front().m_strJob == m_strJob) m_vLines.push_back(m_oLocale.f_Tr(l_oB.m_strNameKey.c_str()) + "　" + std::to_string(m_oBook.f_Have(*l_pE, l_pE->m_vGoals.front())) + " / " + std::to_string(l_pE->m_vGoals.front().m_iCount));
        }
    }
    if (const std::string l_strNeed = m_iLevel == m_oBook.f_LevelsOpen(*l_pJ) ? f_LevelNeed(*l_pJ) : std::string(); !l_strNeed.empty()) m_vLines.push_back(l_strNeed);
    if (l_bOpened) m_oBus.f_Publish(sAnnounce{m_oLocale.f_Tr(WORK_TEXT::g_pszLevelOpenTitle), f_FillText(m_oLocale.f_Tr(WORK_TEXT::g_pszLevelOpen), {{field::g_pszName, m_oLocale.f_Field(l_pJ->m_jTitle)}, {field::g_pszN, std::to_string(m_oBook.f_LevelsOpen(*l_pJ))}})});
    m_oBus.f_Publish(sProgressChanged{});   // (a bad go counts too, for the next level)
    m_oAudio.f_Play(m_bPassed ? key::g_pszSfxGetItem : key::g_pszSfxDeny);
    f_SetPage(eWorkPage::Result);
}

void cTownWork::f_DebugLevel(int l_iLevel) { if (m_oState.m_ePage == eWorkPage::Play) f_StartJob(m_strJob, l_iLevel); }
void cTownWork::f_DebugFinish(int l_iScore) { if (m_oState.m_ePage == eWorkPage::Play) f_EndJob(l_iScore); }

// What a cue says and plays; its effect: job_view.cpp
void cTownWork::f_Happens(const sJobCue& l_oC) {
    struct sSaid { eJobCue m_eCue; const char* m_pszSound; float m_fPitch, m_fVolume; const char* m_pszText; bool m_bGood; int m_iHoldMs; const char* m_pszSound2; };
    static const sSaid l_arrSaid[] = {
        {eJobCue::Good, key::g_pszSfxHitWood1, 1.0f, 1.0f, WORK_TEXT::g_pszShoutGood, true, 45, nullptr},
        {eJobCue::Perfect, key::g_pszSfxHitWood2, 0.9f, 1.0f, WORK_TEXT::g_pszShoutPerfect, true, 85, key::g_pszSfxBattlePerfect},
        {eJobCue::Miss, key::g_pszSfxHitWood3, 0.7f, 0.6f, WORK_TEXT::g_pszShoutMiss, false, 0, key::g_pszSfxBattleMiss},
        {eJobCue::Get, key::g_pszSfxConfirmClick, 1.0f, 1.0f, WORK_TEXT::g_pszShoutGet, true, 0, nullptr},
        {eJobCue::Golden, key::g_pszSfxGetItem, 1.0f, 1.0f, WORK_TEXT::g_pszShoutGolden, true, 55, key::g_pszSfxBattlePerfect},
        {eJobCue::Bad, key::g_pszSfxHitJelly2, 0.8f, 1.0f, WORK_TEXT::g_pszShoutBad, false, 40, key::g_pszSfxBattleMiss},
        {eJobCue::Drop, key::g_pszSfxHitJelly1, 1.2f, 0.9f, WORK_TEXT::g_pszShoutDrop, false, 0, nullptr},
        {eJobCue::Swing, key::g_pszSfxSwordSlash, 0.8f, 0.6f, nullptr, true, 0, nullptr},
        {eJobCue::LogIn, key::g_pszSfxHitWood3, 1.1f, 0.5f, nullptr, true, 0, nullptr},
        {eJobCue::Land, key::g_pszSfxHitWood3, 0.8f, 0.4f, nullptr, true, 0, nullptr},
        {eJobCue::Step, key::g_pszSfxWalk, 1.0f, 0.4f, nullptr, true, 0, nullptr},
        {eJobCue::Ground, key::g_pszSfxHitFlesh1, 0.75f, 0.45f, nullptr, true, 0, nullptr},
        {eJobCue::Hit, key::g_pszSfxHitStone1, 1.1f, 0.8f, nullptr, true, 0, nullptr},
        {eJobCue::Hot, key::g_pszSfxBattleMiss, 1.3f, 1.0f, WORK_TEXT::g_pszShoutHot, false, 0, nullptr},
        {eJobCue::Boom, key::g_pszSfxExplosion, 0.9f, 1.0f, WORK_TEXT::g_pszShoutBoom, false, 85, nullptr},
        {eJobCue::Keg, key::g_pszSfxHitWood3, 1.0f, 0.8f, WORK_TEXT::g_pszShoutKeg, true, 0, nullptr},
        {eJobCue::Rustle, key::g_pszSfxWalk, 1.5f, 0.9f, nullptr, true, 0, nullptr},
        {eJobCue::Shoot, key::g_pszSfxSwordSlash, 1.5f, 0.8f, nullptr, true, 0, nullptr},
        {eJobCue::Stray, key::g_pszSfxHitWood3, 1.2f, 0.7f, WORK_TEXT::g_pszShoutStray, false, 0, nullptr},
        {eJobCue::Flee, key::g_pszSfxBattleMiss, 1.0f, 0.8f, WORK_TEXT::g_pszShoutFlee, false, 0, nullptr},
        {eJobCue::Blast, key::g_pszSfxExplosion, 1.2f, 1.0f, WORK_TEXT::g_pszShoutBlast, true, 85, key::g_pszSfxBattlePerfect},
        {eJobCue::Shake, key::g_pszSfxHitWood1, 0.7f, 0.9f, WORK_TEXT::g_pszShoutShake, true, 40, key::g_pszSfxBattlePerfect},
        {eJobCue::Slip, key::g_pszSfxHitWood3, 1.3f, 0.5f, WORK_TEXT::g_pszShoutSlip, false, 0, key::g_pszSfxBattleMiss},
        {eJobCue::Charge, key::g_pszSfxWalk, 0.7f, 0.6f, nullptr, true, 0, nullptr},
        {eJobCue::Finish, key::g_pszSfxBattleGreat, 1.0f, 0.9f, nullptr, true, 0, nullptr}};
    static const struct { const char* m_pszWood; const char* m_pszMine; } l_arrMine[] = {   // the mine: a pickaxe on stone
        {key::g_pszSfxHitWood1, key::g_pszSfxHitMetal1}, {key::g_pszSfxHitWood2, key::g_pszSfxHitMetal2}, {key::g_pszSfxHitWood3, key::g_pszSfxHitStone2}};
    const sTownJob* l_pJ = m_oBook.f_Job(m_strJob);
    const bool l_bMine = l_pJ && l_pJ->m_strPlay == town_job::g_pszMine;
    m_vShown.push_back(l_oC);
    if (l_oC.m_eKind == eJobCue::Bad || l_oC.m_eKind == eJobCue::Ground) m_iStreak = 0;
    for (const sSaid& l_oS : l_arrSaid) {
        if (l_oS.m_eCue != l_oC.m_eKind) continue;
        if (l_oC.m_eKind == eJobCue::Land && l_oC.m_iWay > 0) return;   // (two halves, one sound)
        const char* l_pszSound = l_oS.m_pszSound;
        for (const auto& l_oM : l_arrMine) if (l_bMine && l_oS.m_pszSound == l_oM.m_pszWood) l_pszSound = l_oM.m_pszMine;
        m_oAudio.f_Play(l_pszSound, l_oS.m_fPitch + (l_oC.m_eKind == eJobCue::Get ? 0.06f * (float)std::min(10, m_iStreak++) : 0.0f), l_oS.m_fVolume);
        if (l_oS.m_pszSound2) m_oAudio.f_Play(l_oS.m_pszSound2);
        m_iHoldMs = std::max(m_iHoldMs, l_oS.m_iHoldMs);
        if (l_oS.m_pszText) { m_strShout = m_oLocale.f_Tr(l_oS.m_pszText); m_bShoutGood = l_oS.m_bGood; m_iShoutMs = g_iShoutMs; }
    }
}

void cTownWork::f_TakeCues() { for (const sJobCue& l_oC : m_upPlay->f_TakeCues()) f_Happens(l_oC); }

std::vector<sJobCue> cTownWork::f_TakeShown() { std::vector<sJobCue> l_v; l_v.swap(m_vShown); return l_v; }

void cTownWork::f_Update(int l_iDtMs) {
    if (m_oState.m_ePage != eWorkPage::Play || !m_upPlay) return;
    m_iShoutMs = std::max(0, m_iShoutMs - l_iDtMs);
    if (m_bWaits) return;
    if (m_iHoldMs > 0) { m_iHoldMs -= l_iDtMs; return; }   // the blow is felt
    const bool l_bWasOver = m_upPlay->f_Over();
    m_upPlay->f_Update(l_iDtMs);
    f_TakeCues();
    if (!m_upPlay->f_Over()) return;
    if (!l_bWasOver && m_upPlay->f_Score() >= m_oBook.f_PassScore()) f_Happens({eJobCue::Finish, cJobPlay::m_fFieldW * 0.5f, 0.0f, 0});
    if ((m_iEndMs += l_iDtMs) >= g_iEndMs) f_EndJob(m_upPlay->f_Score());
}

// ---- the player ----

bool cTownWork::f_Event(const std::string& l_strName, int l_iArg) {
    if (l_strName.rfind(key_prefix::g_pszWorkEvent, 0) != 0) return false;
    if (l_strName.rfind(key_prefix::g_pszWorkJob, 0) == 0) {   // a sign in the town: that job at once
        m_vTowers.clear();
        m_iTab = m_iSel = 0;
        f_MakeRows();
        f_StartJob(l_strName.substr(std::string(key_prefix::g_pszWorkJob).size()));
        return true;
    }
    const eWorkPage l_eP = m_oState.m_ePage;
    if (l_strName == ui::g_pszWorkOpen) f_Open(l_iArg);
    else if (l_strName == ui::g_pszWorkClose) f_Close();
    else if (l_strName == ui::g_pszWorkQuit) { if (l_eP == eWorkPage::Play || l_eP == eWorkPage::Result) f_Back(); }
    else if (l_strName == ui::g_pszWorkAgain) { if (l_eP == eWorkPage::Result) f_StartJob(m_strJob, m_iLevel); }
    else if (l_strName == ui::g_pszWorkNext) {
        const sTownJob* l_pJ = l_eP == eWorkPage::Result ? m_oBook.f_Job(m_strJob) : nullptr;
        if (l_pJ && m_oBook.f_ChooseLevel(*l_pJ, m_iLevel + 1)) f_StartJob(m_strJob);
    }
    else if (l_strName == ui::g_pszWorkTryLevel) {
        const sTownJob* l_pJ = f_Developer() && (l_eP == eWorkPage::Play || l_eP == eWorkPage::Result) ? m_oBook.f_Job(m_strJob) : nullptr;
        if (l_pJ && l_iArg >= 1 && l_iArg <= (int)l_pJ->m_vLevels.size()) f_StartJob(m_strJob, l_iArg);
    }
    else if (l_eP != eWorkPage::Board) return true;
    else if (l_strName == ui::g_pszWorkDebug) {
        if (!f_Developer()) return true;
        m_oBook.f_OpenAll(!m_oBook.f_AllOpen());
        f_MakeRows();
        m_oAudio.f_Play(key::g_pszSfxConfirmClick);
    }
    else if (l_strName == ui::g_pszWorkRow) f_DoRow(l_iArg);
    else if (l_strName == ui::g_pszWorkLevelPick) { if (l_iArg / 10 < (int)m_vRows.size()) { m_iSel = l_iArg / 10; f_ChooseLevel(l_iArg % 10); } }
    else if (l_strName == ui::g_pszWorkHover) { if (l_iArg >= 0 && l_iArg < (int)m_vRows.size()) m_iSel = l_iArg; }
    else if (l_strName == ui::g_pszWorkTab && l_iArg >= 0 && l_iArg <= f_LastTab() && l_iArg != m_iTab) {
        m_iTab = l_iArg;
        m_iSel = 0;
        f_MakeRows();
        m_oAudio.f_Play(key::g_pszSfxConfirmClick);
    }
    return true;
}

void cTownWork::f_Move(int l_iDx, int l_iDy) {
    if (m_oState.m_ePage != eWorkPage::Board) return;
    if (l_iDy != 0 && !m_vRows.empty()) m_iSel = std::clamp(m_iSel + l_iDy, 0, (int)m_vRows.size() - 1);
    const int l_iTabs = f_LastTab() + 1;
    if (l_iDx != 0) f_Event(ui::g_pszWorkTab, (m_iTab + l_iDx + l_iTabs) % l_iTabs);
}

void cTownWork::f_Confirm() {
    if (m_oState.m_ePage == eWorkPage::Board) f_DoRow(m_iSel);
    else if (m_oState.m_ePage == eWorkPage::Result) f_StartJob(m_strJob, m_iLevel);
    else if (m_upPlay && m_bWaits) f_Begin();
    else if (m_upPlay) m_upPlay->f_Press();
}

void cTownWork::f_Back() {
    if (m_oState.m_ePage == eWorkPage::Board) { f_Close(); return; }
    if (!m_oState.f_On()) return;
    if (m_vTowers.empty() && m_oHooks.m_fnTowers) m_vTowers = m_oHooks.m_fnTowers();   // (come from a sign)
    f_SetPage(eWorkPage::Board);
    f_MakeRows();
    m_oAudio.f_Play(key::g_pszSfxCloseUi);
}

void cTownWork::f_Begin() {
    m_bWaits = false;
    m_fLevelTilt = m_fTilt;   // however the phone is held now is level
}

void cTownWork::f_ChooseLevel(int l_iLevel) {
    if (m_oState.m_ePage != eWorkPage::Board || m_iSel >= (int)m_vRows.size()) return;
    if (m_vRows[(size_t)m_iSel].m_eKind == eRow::Trial) { m_oTrial.f_Do(m_vRows[(size_t)m_iSel].m_iAt, l_iLevel); m_oAudio.f_Play(key::g_pszSfxConfirmClick); return; }
    if (m_vRows[(size_t)m_iSel].m_eKind != eRow::Job) return;
    const sTownJob& l_oJ = m_oBook.f_Jobs()[(size_t)m_vRows[(size_t)m_iSel].m_iAt];
    if (l_iLevel < 1 || l_iLevel > (int)l_oJ.m_vLevels.size()) return;
    const bool l_bOpen = m_oBook.f_ChooseLevel(l_oJ, l_iLevel);
    m_oAudio.f_Play(l_bOpen ? key::g_pszSfxConfirmClick : key::g_pszSfxDeny);
    if (!l_bOpen) m_oBus.f_Publish(sNotify{f_LevelNeed(l_oJ)});
}

void cTownWork::f_Steer(int l_iWay) { if (m_upPlay) m_upPlay->f_Steer(l_iWay); }

void cTownWork::f_HoldKey(bool l_bDown) {
    const bool l_bLetGo = m_bKeyHeld && !l_bDown;
    m_bKeyHeld = l_bDown;
    if (l_bLetGo && m_oState.m_ePage == eWorkPage::Play && m_upPlay && !m_bWaits) m_upPlay->f_Release();
}

bool cTownWork::f_WantsTilt() const {
    const sTownJob* l_pJ = m_oState.m_ePage == eWorkPage::Play ? m_oBook.f_Job(m_strJob) : nullptr;
    return l_pJ && l_pJ->m_strPlay == town_job::g_pszWater;
}

void cTownWork::f_Tilt(bool l_bHas, float l_fAngle) {
    if (l_bHas && !m_bHasTilt) m_fLevelTilt = l_fAngle;   // (it answered after the job began)
    m_bHasTilt = l_bHas;
    m_fTilt = l_fAngle;
    if (m_upPlay) m_upPlay->f_Lean(l_bHas ? cTiltSense::f_Way(m_fTilt, m_fLevelTilt) : 0.0f);
}

void cTownWork::f_Pointer(int l_iPhase, float l_fX, float l_fY) {
    if (m_oState.m_ePage != eWorkPage::Play || !m_upPlay) return;
    if (l_iPhase == 0) f_Happens({eJobCue::Tap, l_fX, l_fY, 0});
    if (m_bWaits) { if (l_iPhase == 0) f_Begin(); return; }
    if (l_iPhase == 0) m_upPlay->f_Tap(l_fX, l_fY);
    m_upPlay->f_Finger(l_iPhase != 2, l_fX, l_fY);
    if (l_iPhase == 2) m_upPlay->f_Release();
}

// ---- its words and pictures ----

std::string cTownWork::f_LevelName(int l_iLevel) const { return f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszLevel), field::g_pszN, std::to_string(l_iLevel)); }

std::string cTownWork::f_LevelNeed(const sTownJob& l_oJ) const {
    const int l_iOpen = m_oBook.f_LevelsOpen(l_oJ);
    if (l_iOpen >= (int)l_oJ.m_vLevels.size()) return std::string();
    return f_FillText(m_oLocale.f_Tr(WORK_TEXT::g_pszLevelNeed), {{field::g_pszLevel, std::to_string(l_iOpen + 1)}, {field::g_pszFrom, std::to_string(l_iOpen)}, {field::g_pszScore, std::to_string(m_oBook.f_LevelScore())},
                                                                 {field::g_pszN, std::to_string(m_oBook.f_HighsLeft(l_oJ, l_iOpen))}, {field::g_pszPlays, std::to_string(m_oBook.f_PlaysLeft(l_oJ, l_iOpen))}});
}

std::string cTownWork::f_Gold(int l_iN) const { return f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszGold), field::g_pszN, std::to_string(l_iN)); }

std::string cTownWork::f_ItemText(const std::string& l_strId, int l_iCount) const { return m_oItems.f_Name(l_strId, m_oLocale) + (l_iCount > 1 ? " ×" + std::to_string(l_iCount) : ""); }

std::string cTownWork::f_GoalText(const sTownQuest& l_oQ, const sQuestGoal& l_oG) const {
    const sTownJob* l_pJ = m_oBook.f_Job(l_oG.m_strJob);
    const eQuestState l_eS = m_oBook.f_State(l_oQ);
    const std::string l_strName = l_oG.m_strJob == town_job::g_pszDefeat ? m_oLocale.f_Tr(WORK_TEXT::g_pszDefeat) : l_pJ ? m_oLocale.f_Field(l_pJ->m_jTitle) : m_oItems.f_Name(l_oG.m_strItem, m_oLocale);
    if (l_eS == eQuestState::Done) return l_strName + " ✓";
    if (l_oG.m_strItem.empty() && l_eS != eQuestState::Taken && l_eS != eQuestState::Ready) return l_strName + " ×" + std::to_string(l_oG.m_iCount);
    return l_strName + " " + std::to_string(m_oBook.f_Have(l_oQ, l_oG)) + "/" + std::to_string(l_oG.m_iCount);
}

std::string cTownWork::f_RewardText(const sTownQuest& l_oQ) const {
    std::string l_strOut = l_oQ.m_iGold > 0 ? f_Gold(l_oQ.m_iGold) : std::string();
    const std::string l_strAnd = m_oLocale.f_Tr(WORK_TEXT::g_pszAnd);
    if (const std::string l_strGain = f_BondGain(l_oQ.m_strFriend, l_oQ.m_iAffinity); !l_strGain.empty() && m_oBook.f_State(l_oQ) != eQuestState::Done) l_strOut += (l_strOut.empty() ? "" : l_strAnd) + l_strGain;
    for (const sWorkFind& l_oF : l_oQ.m_vItems) l_strOut += (l_strOut.empty() ? "" : l_strAnd) + f_ItemText(l_oF.m_strItem, l_oF.m_iCount);
    if (!l_oQ.m_strWeapon.empty()) l_strOut += (l_strOut.empty() ? "" : l_strAnd) + f_FillText(m_oLocale.f_Tr(WORK_TEXT::g_pszWeaponReward), {{field::g_pszMaterial, m_oItems.f_Name(l_oQ.m_strMaterial, m_oLocale)}, {field::g_pszWeapon, m_oItems.f_Name(l_oQ.m_strWeapon, m_oLocale)}});
    return l_strOut;
}

void cTownWork::f_FillJob(const sTownJob& l_oJ, sUiWorkRow& l_oOut) const {
    const int l_iChapters = m_oHooks.m_fnChapters ? m_oHooks.m_fnChapters() : 0;
    l_oOut.m_strPic = l_oJ.m_strPlay;
    l_oOut.m_strLook = work_state::g_pszOpen;
    l_oOut.m_strTitle = m_oLocale.f_Field(l_oJ.m_jTitle);
    l_oOut.m_strDesc = m_oLocale.f_Field(l_oJ.m_jDesc);
    const int l_iNow = m_oBook.f_LevelNow(l_oJ), l_iOpen = m_oBook.f_LevelsOpen(l_oJ);
    const sJobLevel& l_oL = l_oJ.f_Level(l_iNow);
    for (int l_iK = 1; l_iK <= (int)l_oJ.m_vLevels.size() && l_oJ.m_vLevels.size() > 1; l_iK++) {
        sUiRow l_oC;
        l_oC.m_strLabel = f_LevelName(l_iK);
        l_oC.m_bSelected = l_iK == l_iNow;
        l_oC.m_bEnabled = l_iK <= l_iOpen;
        l_oOut.m_vLevels.push_back(std::move(l_oC));
    }
    l_oOut.m_strGoal = f_LevelNeed(l_oJ);
    l_oOut.m_strReward = f_FillText(m_oLocale.f_Tr(WORK_TEXT::g_pszPay), {{field::g_pszLow, std::to_string(m_oBook.f_Pay(l_oL, m_oBook.f_PassScore(), l_iChapters))}, {field::g_pszHigh, std::to_string(m_oBook.f_Pay(l_oL, 100, l_iChapters))}, {field::g_pszN, std::to_string(l_oL.m_iFindCount)}});
    l_oOut.m_strButton = m_oLocale.f_Tr(WORK_TEXT::g_pszBtnWork);
}

void cTownWork::f_FillQuest(const sTownQuest& l_oQ, sUiWorkRow& l_oOut) const {
    const eQuestState l_eS = m_oBook.f_State(l_oQ);
    l_oOut.m_strPic = l_oQ.m_strKind;
    l_oOut.m_strTitle = m_oLocale.f_Field(l_oQ.m_jTitle);
    l_oOut.m_strDesc = m_oLocale.f_Field(l_oQ.m_jDesc);
    std::string l_strGoals;
    for (const sQuestGoal& l_oG : l_oQ.m_vGoals) l_strGoals += (l_strGoals.empty() ? "" : "　") + f_GoalText(l_oQ, l_oG);
    l_oOut.m_strGoal = f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszGoalLine), field::g_pszLines, l_strGoals);
    l_oOut.m_strReward = f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszRewardLine), field::g_pszLines, f_RewardText(l_oQ));
    if (const std::string l_strMore = f_StoreMore(l_oQ); !l_strMore.empty()) l_oOut.m_strReward += "　" + l_strMore;
    switch (l_eS) {
        case eQuestState::Open: l_oOut.m_strLook = work_state::g_pszOpen; l_oOut.m_strButton = m_oLocale.f_Tr(WORK_TEXT::g_pszBtnTake); break;
        case eQuestState::Ready: l_oOut.m_strLook = work_state::g_pszReady; l_oOut.m_strButton = m_oLocale.f_Tr(WORK_TEXT::g_pszBtnClaim); break;
        case eQuestState::Taken: l_oOut.m_strLook = work_state::g_pszTaken; l_oOut.m_strState = m_oLocale.f_Tr(WORK_TEXT::g_pszStateTaken); break;
        case eQuestState::Done: l_oOut.m_strLook = work_state::g_pszDone; l_oOut.m_strState = m_oLocale.f_Tr(WORK_TEXT::g_pszStateDone); break;
        case eQuestState::Locked: {   // what opens it, instead of what it asks
            l_oOut.m_strLook = work_state::g_pszLocked;
            l_oOut.m_strState = m_oLocale.f_Tr(WORK_TEXT::g_pszStateLocked);
            const auto l_itQ = std::find_if(m_oBook.f_Quests().begin(), m_oBook.f_Quests().end(), [&](const sTownQuest& l_oO) { return l_oO.m_strId == l_oQ.m_strAfterQuest; });
            const bool l_bChapter = !l_oQ.m_strAfter.empty() && !(m_oHooks.m_fnCleared && m_oHooks.m_fnCleared(l_oQ.m_strAfter));
            const sTownBond* l_pWho = m_oBonds.f_Of(l_oQ.m_strRescued);
            if (l_pWho && !m_oBonds.f_Home(*l_pWho)) l_oOut.m_strGoal = f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszNeedRescued), field::g_pszName, m_oLocale.f_Tr(l_pWho->m_strNameKey.c_str()));
            else if (l_bChapter) l_oOut.m_strGoal = f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszNeedChapter), field::g_pszName, m_oHooks.m_fnChapterName ? m_oHooks.m_fnChapterName(l_oQ.m_strAfter) : l_oQ.m_strAfter);
            else if (l_itQ != m_oBook.f_Quests().end()) l_oOut.m_strGoal = f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszNeedQuest), field::g_pszName, m_oLocale.f_Field(l_itQ->m_jTitle));
            break;
        }
    }
}

std::string cTownWork::f_RuinText(const std::string& l_strPlace, const std::string& l_strQuest) const {
    const auto l_itQ = std::find_if(m_oBook.f_Quests().begin(), m_oBook.f_Quests().end(), [&](const sTownQuest& l_oQ) { return l_oQ.m_strId == l_strQuest; });
    if (l_itQ == m_oBook.f_Quests().end()) return l_strPlace;
    std::string l_strOut = f_TrParam(f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszRuinBody), field::g_pszName, l_strPlace), field::g_pszQuest, m_oLocale.f_Field(l_itQ->m_jTitle));
    const sTownBond* l_pWho = m_oBonds.f_Of(l_itQ->m_strRescued);
    if (l_pWho && !m_oBonds.f_Home(*l_pWho)) l_strOut += "\n" + f_TrParam(m_oLocale.f_Tr(WORK_TEXT::g_pszNeedRescued), field::g_pszName, m_oLocale.f_Tr(l_pWho->m_strNameKey.c_str()));
    return l_strOut;
}

void cTownWork::f_Build(sUiWork& l_oOut) const {
    if (!m_oState.f_On()) return;
    const cLocale& l_oL = m_oLocale;
    l_oOut.m_bVisible = true;
    l_oOut.m_iPage = (int)m_oState.m_ePage;
    l_oOut.m_strCloseText = l_oL.f_Tr(WORK_TEXT::g_pszClose);
    l_oOut.m_strBackText = l_oL.f_Tr(WORK_TEXT::g_pszBoard);
    l_oOut.m_strTitle = l_oL.f_Tr(WORK_TEXT::g_pszTitle);
    if (m_oState.m_ePage == eWorkPage::Board) {
        l_oOut.m_strNoteLine = f_Gold(m_oPl.m_iGold);
        if (f_Developer()) l_oOut.m_strDebugText = l_oL.f_Tr(m_oBook.f_AllOpen() ? WORK_TEXT::g_pszDebugOn : WORK_TEXT::g_pszDebugOff);
        l_oOut.m_bDebugOn = m_oBook.f_AllOpen();
        for (int l_iT = 0; l_iT <= f_LastTab(); l_iT++) {
            sUiRow l_oT;
            l_oT.m_strLabel = l_iT == 0 ? l_oL.f_Tr(WORK_TEXT::g_pszTabTown) : l_iT == f_FriendTab() ? l_oL.f_Tr(WORK_TEXT::g_pszTabFriends) : l_iT > f_FriendTab() ? l_oL.f_Tr(WORK_TEXT::g_pszTabTrial) : m_vTowers[(size_t)l_iT - 1].m_strTitle;
            l_oT.m_bSelected = l_iT == m_iTab;
            l_oOut.m_vTabs.push_back(std::move(l_oT));
        }
        for (size_t l_nI = 0; l_nI < m_vRows.size(); l_nI++) {
            const sRow& l_oR = m_vRows[l_nI];
            sUiWorkRow l_oRow;
            l_oRow.m_strSection = l_oR.m_strSection;
            l_oRow.m_bSelected = (int)l_nI == m_iSel;
            if (l_oR.m_eKind == eRow::Job) f_FillJob(m_oBook.f_Jobs()[(size_t)l_oR.m_iAt], l_oRow);
            else if (l_oR.m_eKind == eRow::Friend) f_FillFriend(m_oBonds.f_People()[(size_t)l_oR.m_iAt], l_oRow);
            else if (l_oR.m_eKind == eRow::Trial) m_oTrial.f_Fill(l_oR.m_iAt, l_oRow);
            else if (l_oR.m_eKind == eRow::Quest) f_FillQuest(m_oBook.f_Quests()[(size_t)l_oR.m_iAt], l_oRow);
            else {
                const sWorkTowerRow& l_oT = m_vTowers[(size_t)m_iTab - 1].m_vRows[(size_t)l_oR.m_iAt];
                l_oRow.m_strPic = work_card::g_pszTower;
                l_oRow.m_strLook = l_oT.m_bDone ? work_state::g_pszDone : work_state::g_pszPlain;
                l_oRow.m_strTitle = l_oT.m_strTitle;
                l_oRow.m_strDesc = l_oT.m_strDesc;
                l_oRow.m_strState = l_oT.m_strState;
            }
            l_oOut.m_vRows.push_back(std::move(l_oRow));
        }
        return;
    }
    const sTownJob* l_pJ = m_oBook.f_Job(m_strJob);
    if (!l_pJ) return;
    l_oOut.m_strTitle = l_oL.f_Field(l_pJ->m_jTitle) + (l_pJ->m_vLevels.size() > 1 ? "　" + f_LevelName(m_iLevel) : "");
    l_oOut.m_strPlace = l_pJ->m_strPlay;
    if (f_Developer()) {
        l_oOut.m_strDebugText = l_oL.f_Tr(WORK_TEXT::g_pszDebugLevels);
        for (int l_iK = 1; l_iK <= (int)l_pJ->m_vLevels.size(); l_iK++) {
            sUiRow l_oC;
            l_oC.m_strLabel = f_LevelName(l_iK);
            l_oC.m_bSelected = l_iK == m_iLevel;
            l_oC.m_bEnabled = true;
            l_oOut.m_vDebugLevels.push_back(std::move(l_oC));
        }
    }
    if (m_oState.m_ePage == eWorkPage::Result) {
        l_oOut.m_strResultTitle = l_oL.f_Tr(m_bPassed ? WORK_TEXT::g_pszResultGood : WORK_TEXT::g_pszResultBad);
        l_oOut.m_strResultScore = f_TrParam(l_oL.f_Tr(WORK_TEXT::g_pszScore), field::g_pszN, std::to_string(m_iScore));
        for (const std::string& l_strLine : m_vLines) l_oOut.m_strResultLines += (l_oOut.m_strResultLines.empty() ? "" : "\n") + l_strLine;
        l_oOut.m_strAgainText = l_oL.f_Tr(WORK_TEXT::g_pszAgain);
        if (m_iLevel < m_oBook.f_LevelsOpen(*l_pJ)) l_oOut.m_strNextText = f_TrParam(l_oL.f_Tr(WORK_TEXT::g_pszLevelNext), field::g_pszN, std::to_string(m_iLevel + 1));
        return;
    }
    if (!m_upPlay) return;
    l_oOut.m_strHowText = l_oL.f_Field(l_pJ->f_Level(m_iLevel).m_jHow);
    if (m_bHasTilt && f_WantsTilt()) l_oOut.m_strHowText += "\n" + l_oL.f_Tr(WORK_TEXT::g_pszHowTilt);
    l_oOut.m_strInfo = m_bWaits ? l_oL.f_Tr(WORK_TEXT::g_pszStart) : std::string();
    l_oOut.m_strCount = m_upPlay->f_Count();
    if (m_iShoutMs > 0) {
        l_oOut.m_strShout = m_strShout;
        l_oOut.m_bShoutGood = m_bShoutGood;
        l_oOut.m_fShoutSize = 1.0f + 0.7f * std::max(0.0f, 1.0f - (float)(g_iShoutMs - m_iShoutMs) / (float)g_iPopMs);
    }
}

sJobScene cTownWork::f_Scene() const {
    sJobScene l_oS;
    const sTownJob* l_pJ = m_oState.m_ePage == eWorkPage::Board || m_oBook.f_Jobs().empty() ? nullptr : m_oBook.f_Job(m_strJob);
    l_oS.m_strPlay = l_pJ ? l_pJ->m_strPlay : m_oBook.f_Jobs().empty() ? std::string() : m_oBook.f_Jobs().front().m_strPlay;   // behind the board: the first job's place
    l_oS.m_bPlaying = m_oState.m_ePage == eWorkPage::Play && m_upPlay;
    if (!l_oS.m_bPlaying) return l_oS;
    l_oS.m_fLeft = m_upPlay->f_Left();
    l_oS.m_fNear = m_upPlay->f_Near();
    m_upPlay->f_Draw(l_oS.m_vSprites);
    return l_oS;
}

}  // namespace toms
