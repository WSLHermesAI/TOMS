// game_auto.cpp -- the game and auto-play (docs/gameplay/34 §3, §8; auto_pilot.h, auto_panel.h): each update the pilot
// is shown what a player would see (the screen, the floor, the hero, the battle) and its one command is carried out by
// the game's own rules, as a player's input; when it stops, its result is written. The Auto-play panel's events.
#include "game.h"
#include "floor_rules.h"
#include "game_art.h"
#include "hero_progress.h"
#include "story_system.h"
#include "battle_system.h"
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_names.h"    // toms::item_type, toms::key_prefix
#include "game_internal.h"
#include "map_objects.h"
#include "chest_book.h"    // cChestBook: the chests, auto-play's targets and goals

#include "md5.h"           // toms::f_Md5Hex: the data a run depends on
#include "game_ui_system.h"
#include "save_system.h"   // toms::f_ToJson (a snapshot: the run's save)

#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>

// ---- the panel (F7): made once, with the game's data (game_assets.cpp)
void cGame::f_SetUpAutoPanel() {
    m_oAutoPanel.f_SetPresets(toms::game_detail::f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataAutoplay)));
    m_oAutoPanel.f_SetOnStart([this](const toms::sAutoProfile& l_oP) { f_AutoBegin(l_oP, std::string(), false); });
    m_oAutoPanel.f_SetOnStop([this]() { m_oAutoPilot.f_Stop("stopped by hand"); });
    m_oAutoPanel.f_SetOnSpeed([this](float l_fSpeed) { m_oAutoPilot.f_MutableProfile().m_fSpeed = l_fSpeed; });
    m_oAutoPanel.f_SetOnPause([this](bool l_bOn) { m_bAutoPaused = l_bOn; });
    m_oAutoPanel.f_SetTargets(f_AutoTargets());
    m_bAutoPanelSet = true;
}

std::vector<std::string> cGame::f_AutoTargets() const {
    std::vector<std::string> l_vTargets;   // the quick checks offered: each chest revealed, opened
    for (const auto& [l_strId, l_oC] : m_oFloorRules.f_Chests().f_All())
        for (const std::string& l_strF : {toms::cChestBook::f_RevealFlag(l_strId), toms::cChestBook::f_OpenedFlag(l_strId)}) l_vTargets.push_back(l_strF);
    return l_vTargets;
}

void cGame::f_DrawAutoPanel() {
    if (!m_bAutoPanelSet || !m_bHostTools) return;
    m_oAutoPanel.f_Draw(f_AutoPanelFrame());
}

toms::sAutoPanelFrame cGame::f_AutoPanelFrame() const {
    toms::sAutoPanelFrame l_oF;
    l_oF.m_bRunning = m_oAutoPilot.f_Running();
    l_oF.m_bPaused = f_AutoPaused();
    l_oF.m_strUntil = m_oAutoPilot.f_Profile().m_strUntil;
    l_oF.m_strStop = m_oAutoPilot.f_StopReason();
    l_oF.m_strGoal = m_oAutoPilot.f_Running() ? m_oAutoPilot.f_Goal() : std::string();
    l_oF.m_strFloor = m_oSt.m_strId;
    const nlohmann::json l_jR = m_oAutoPilot.f_ResultJson();
    l_oF.m_iGameMs = l_jR[toms::field::g_pszResult].value(toms::field::g_pszGameMs, 0);
    l_oF.m_iFights = m_oAutoPilot.f_Fights();
    l_oF.m_iMaxFloor = m_oAutoPilot.f_MaxFloor();
    l_oF.m_iDetour = m_oAutoPilot.f_DetourLimit();
    l_oF.m_fSpeed = m_oAutoPilot.f_Profile().m_fSpeed;
    l_oF.m_pLog = &m_oAutoPilot.f_Log();
    l_oF.m_strAssetDir = m_strDataDir;
    return l_oF;
}

bool cGame::f_AutoBegin(const toms::sAutoProfile& l_oP, const std::string& l_strOutDir, bool l_bNewGame) {
    if (m_oReplay.f_Active()) m_oReplay.f_End();
    m_strAutoOut = l_strOutDir;
    m_bAutoWritten = false;
    m_iAutoFlushMs = 0;
    if (l_bNewGame || m_oTitle.f_IsOpen()) m_oUi.f_NewGame(-1);   // a run of its own: no save slot, nothing written
    m_oAutoRunProfile = l_oP;
    f_AutoTrackReset();
    m_oAutoStates.f_ResetSchedule();
    m_oAutoRecord.f_Close();
    if (!l_strOutDir.empty()) {   // its record (docs/gameplay/34 §6.1): run.sqlite beside result.json
        std::error_code l_oEc;
        std::filesystem::create_directories(std::filesystem::u8path(l_strOutDir), l_oEc);
        nlohmann::json l_jRun = {{toms::field::g_pszGame, m_strVersionLabel}, {toms::field::g_pszProfile, toms::f_AutoProfileToJson(l_oP)},
                                 {toms::field::g_pszSeed, l_oP.m_uSeed}, {toms::field::g_pszDataHashes, f_AutoDataHashes()}};
        std::string l_strErr;
        if (!m_oAutoRecord.f_Create((std::filesystem::u8path(l_strOutDir) / "run.sqlite").u8string(), l_jRun, l_strErr))   // name-ok (the record's file in a run folder)
            std::fprintf(stderr, "[autoplay] no record: %s\n", l_strErr.c_str());
    }
    m_oMover.f_Cancel();
    m_bAutoPaused = false;
    m_bAutoWasFighting = m_oCs.m_bActive;
    m_bAutoWasWon = m_oCs.m_bWon;
    m_iAutoDeaths = m_oRun.f_DeathsTotal();
    f_AutoSeed(l_oP.m_uSeed);
    f_AutoGrant(l_oP.m_jGrant);
    if (l_oP.m_bChestKeys)   // each chest's key (its first): it opens every chest it is shown
        for (const auto& [l_strId, l_oC] : m_oFloorRules.f_Chests().f_All()) if (!l_oC.m_vKeys.empty()) m_oStory.f_DebugGive(l_oC.m_vKeys.front());
    m_oAutoPilot.f_Start(l_oP);
    m_oAutoProgress.f_Open(l_strOutDir);   // its simple log, read by the battle editor while it plays
    return true;
}

// The game's dice from the run's seed (docs/gameplay/34 §4): each fight's plays and rolls (from the seed and the fight's
// number), the drops, the cards, the chat lines. The monsters' moves are seeded each fight already; the screen shake is
// only drawn.
void cGame::f_AutoSeed(uint32_t l_uSeed) {
    std::seed_seq l_oSeq{l_uSeed, 20261214u};
    uint32_t l_arrS[4];
    l_oSeq.generate(l_arrS, l_arrS + 4);
    m_oBattleSys.f_SetRollSeed(l_arrS[0] | 1u);   // (never 0: 0 is "no seed")
    m_oTower.m_oDropRng.seed(l_arrS[1]);
    m_oMenuState.m_oCardRng.seed(l_arrS[2]);
    m_oDlg.m_oTalkRng.seed(l_arrS[3]);
}

void cGame::f_AutoGrant(const nlohmann::json& l_jGrant) {
    if (!l_jGrant.is_object()) return;
    if (const auto l_it = l_jGrant.find(toms::field::g_pszFlags); l_it != l_jGrant.end() && l_it->is_array())
        for (const auto& l_jF : *l_it) if (l_jF.is_string()) m_oRun.f_SetFlag(l_jF.get<std::string>());
    if (const auto l_it = l_jGrant.find(toms::field::g_pszItems); l_it != l_jGrant.end() && l_it->is_array())
        for (const auto& l_jI : *l_it) if (l_jI.is_string()) m_oStory.f_DebugGive(l_jI.get<std::string>());
}

// ---- each update
void cGame::f_AutoUpdate(int l_iDtMs) {
    if (m_oReplay.f_Active()) {
        if (m_bStateChecking) f_StateCheckAt();   // the check: the record's saved state here against the game's
        else f_StateMaybeKeep();                  // a record made before saved states: the replay keeps its own (§6.7 C)
        f_ReplayStep();
        m_iAutoUpdate++;
        m_iAutoGameMs += l_iDtMs;
        return;
    }
    if (!m_oAutoPilot.f_Running()) {
        if (m_oAutoPilot.f_Done() && !m_bAutoWritten) f_AutoWriteResult();
        return;
    }
    if (m_iAutoUpdate == 0) m_oAutoRecord.f_SetRun(toms::field::g_pszDtMs, l_iDtMs);
    f_StateMaybeMake();   // the game's whole state, every 5 game minutes (§6.7): before this update, as a replay restores it
    f_AutoTrack();   // what the last update did: into the record
    toms::sAutoView l_oV;
    f_AutoBuildView(l_oV);
    const toms::sAutoCmd l_oC = m_oAutoPilot.f_Step(l_oV, l_iDtMs);
    m_oAutoProgress.f_Follow(m_oAutoPilot.f_Progress());
    if (m_oAutoPilot.f_Running()) {
        if (l_oC.m_eKind != toms::eAutoCmd::None) m_oAutoRecord.f_Input(m_iAutoUpdate, m_iAutoGameMs, l_oC);
        f_AutoApply(l_oC);
        if ((m_iAutoSnapMs += l_iDtMs) >= 30000) f_AutoSnapshot();         // the state every 30 s of game time
        if ((m_iAutoFlushMs += l_iDtMs) >= 60000) f_AutoWriteResult(false);   // the files so far, each game minute
    } else f_AutoWriteResult();
    m_iAutoUpdate++;
    m_iAutoGameMs += l_iDtMs;
}

// ---- the record (docs/gameplay/34 §6.1): what happened, seen after each update; a replay checks the same against it
void cGame::f_AutoTrackReset() {
    m_iAutoUpdate = m_iAutoGameMs = m_iAutoSnapMs = 0;
    m_strAutoFloorSeen.clear();
    m_bAutoFightSeen = m_bAutoTalkSeen = false;
    m_nAutoBattleEvents = 0;
    m_iAutoLvSeen = m_oPl.m_iLv;
    m_iAutoFightHp0 = m_iAutoFightExp0 = 0;
}

void cGame::f_AutoEmit(const toms::sRecEvent& l_oE) {
    if (m_oReplay.f_Active()) m_oReplay.f_Happened(l_oE);
    else m_oAutoRecord.f_Event(l_oE);
}

void cGame::f_AutoTrack() {
    toms::sRecEvent l_oE;
    l_oE.m_iUpdate = m_iAutoUpdate;
    l_oE.m_iGameMs = m_iAutoGameMs;
    l_oE.m_strFloor = m_oSt.m_strId;
    if (m_oTitle.f_IsOpen()) return;
    if (m_oSt.m_strId != m_strAutoFloorSeen && !m_oCs.m_bActive) {   // a floor entered
        m_strAutoFloorSeen = m_oSt.m_strId;
        toms::sRecEvent l_oF = l_oE;
        l_oF.m_strKind = toms::rec_event::g_pszFloor; l_oF.m_iX = m_oPl.m_iX; l_oF.m_iY = m_oPl.m_iY; l_oF.m_iA = m_oPl.m_iHp;
        f_AutoEmit(l_oF);
        if (!m_oReplay.f_Active()) f_AutoSnapshot();
    }
    if (m_oCs.m_bActive && !m_bAutoFightSeen) {   // a fight began
        m_bAutoFightSeen = true;
        m_nAutoBattleEvents = 0;
        m_iAutoFightHp0 = m_oPl.m_iHp;
        m_iAutoFightExp0 = m_oPl.m_iExp;
        toms::sRecEvent l_oF = l_oE;
        l_oF.m_strKind = toms::rec_event::g_pszFight;
        for (const sCombatState::sFoe& l_oFoe : m_oCs.m_vFoes) l_oF.m_strText += (l_oF.m_strText.empty() ? "" : ",") + l_oFoe.m_oEnemy.m_strId;
        if (!m_oCs.m_vFoes.empty()) { l_oF.m_iX = m_oCs.m_vFoes[0].m_oEnemy.m_iX; l_oF.m_iY = m_oCs.m_vFoes[0].m_oEnemy.m_iY; }
        l_oF.m_iA = m_oPl.m_iHp;
        f_AutoEmit(l_oF);
    }
    if (m_bAutoFightSeen) {   // its hits and other battle events
        for (; m_nAutoBattleEvents < m_oCs.m_vEvents.size(); m_nAutoBattleEvents++) {
            const toms::sBattleEvent& l_oB = m_oCs.m_vEvents[m_nAutoBattleEvents];
            toms::sRecEvent l_oH = l_oE;
            const bool l_bHit = l_oB.m_strType == toms::battle_event::g_pszHit;
            l_oH.m_strKind = l_bHit ? toms::rec_event::g_pszHit : toms::rec_event::g_pszBattle;
            l_oH.m_iA = l_oB.m_iValue;
            auto f_Who = [&](int l_iI) { return l_iI < 0 ? std::string("hero") : l_iI < (int)m_oCs.m_vFoes.size() ? m_oCs.m_vFoes[(size_t)l_iI].m_oEnemy.m_strId : std::string("?"); };   // name-ok (record text)
            l_oH.m_strText = (l_bHit ? std::string() : l_oB.m_strType + " ") + f_Who(l_oB.m_iWho) + ">" + f_Who(l_oB.m_iWhom) + (l_oB.m_strNote.empty() ? "" : " " + l_oB.m_strNote);
            if (l_bHit) l_oH.m_iB = l_oB.m_iWhom < 0 ? m_oCs.m_iPlayerHP : l_oB.m_iWhom < (int)m_oCs.m_vFoes.size() ? m_oCs.m_vFoes[(size_t)l_oB.m_iWhom].m_iHp : 0;
            f_AutoEmit(l_oH);
        }
        if (!m_oCs.m_bActive || m_oCs.m_bWon) {   // it ended
            m_bAutoFightSeen = false;
            toms::sRecEvent l_oF = l_oE;
            l_oF.m_strKind = toms::rec_event::g_pszFightEnd;
            l_oF.m_strText = m_oCs.m_bWon ? "won" : "over";   // name-ok (record text)
            l_oF.m_iA = m_iAutoFightHp0 - (m_oCs.m_bActive ? m_oCs.m_iPlayerHP : m_oPl.m_iHp);
            l_oF.m_iB = m_oPl.m_iExp - m_iAutoFightExp0;
            f_AutoEmit(l_oF);
        }
    }
    if (m_oPl.m_iLv != m_iAutoLvSeen) {
        m_iAutoLvSeen = m_oPl.m_iLv;
        toms::sRecEvent l_oL = l_oE;
        l_oL.m_strKind = toms::rec_event::g_pszLevelUp; l_oL.m_iA = m_oPl.m_iLv;
        f_AutoEmit(l_oL);
    }
    if (m_oDlg.m_bInDialogue != m_bAutoTalkSeen) {
        m_bAutoTalkSeen = m_oDlg.m_bInDialogue;
        if (m_bAutoTalkSeen) {
            toms::sRecEvent l_oT = l_oE;
            l_oT.m_strKind = toms::rec_event::g_pszTalk; l_oT.m_iX = m_oPl.m_iX; l_oT.m_iY = m_oPl.m_iY; l_oT.m_strText = m_oDlg.m_strDlgNode;
            f_AutoEmit(l_oT);
        }
    }
}

void cGame::f_AutoSnapshot() {
    m_iAutoSnapMs = 0;
    if (!m_oAutoRecord.f_Writing()) return;
    nlohmann::json l_jS = toms::f_ToJson(m_oUi.f_RunSaveFromState());
    if (m_oCs.m_bActive) {   // and the fight it is in
        nlohmann::json l_jFoes = nlohmann::json::array();
        for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) l_jFoes.push_back({{toms::field::g_pszId, l_oF.m_oEnemy.m_strId}, {toms::field::g_pszHp, l_oF.m_iHp}});
        l_jS[toms::field::g_pszBattle] = {{toms::field::g_pszEnemies, l_jFoes}, {toms::field::g_pszHp, m_oCs.m_iPlayerHP}};
    }
    m_oAutoRecord.f_Snapshot(m_iAutoUpdate, m_iAutoGameMs, m_oSt.m_strId, l_jS);
}

nlohmann::json cGame::f_AutoDataHashes() const {
    nlohmann::json l_jH = nlohmann::json::object();
    for (const char* l_pszKey : {toms::key::g_pszDataEnemies, toms::key::g_pszDataStats, toms::key::g_pszDataBattle, toms::key::g_pszDataItems, toms::key::g_pszDataMagic}) {
        std::ifstream l_oF(std::filesystem::u8path(m_oArt.f_PathOf(l_pszKey)), std::ios::binary);
        std::ostringstream l_oS;
        l_oS << l_oF.rdbuf();
        l_jH[l_pszKey] = toms::f_Md5Hex(l_oS.str());
    }
    return l_jH;
}

// ---- a run played back (docs/gameplay/34 §6.2)
bool cGame::f_ReplayBegin(const std::string& l_strFolder, std::string& l_strErr) {
    if (m_oAutoPilot.f_Running()) m_oAutoPilot.f_Stop("a replay began");
    if (!m_oReplay.f_Load(l_strFolder, m_strVersionLabel, f_AutoDataHashes(), l_strErr)) return false;
    if (!m_bReplaySet) {
        m_bReplaySet = true;
        m_oReplay.f_SetOnRestart([this]() { f_ReplayRestart(); });
        m_oReplay.f_SetOnRestore([this](const toms::sRecState& l_oS) { return f_StateRestore(l_oS); });
        m_oReplay.f_SetOnClose([this]() {
            m_oReplay.f_End();
            if (m_bReplayFromBrowser) { m_oReplayBrowser.f_Rescan(); m_oReplayBrowser.f_Show(true); }   // back to the list
        });
        m_oReplay.f_SetOnPilot([this]() {   // the pilot plays on from here, with the run's settings
            toms::sAutoProfile l_oP = m_oAutoRunProfile;
            l_oP.m_fSpeed = 1.0f;
            m_oReplay.f_End();
            f_AutoBegin(l_oP, std::string(), false);
        });
    }
    m_oReplay.f_SetCloseLabel(m_bReplayFromBrowser ? "Runs..." : "Close");   // name-ok (shown text)
    f_ReplayRestart();
    return true;
}

void cGame::f_ReplayBrowserOpen(const std::string& l_strRoot) {
    if (!m_bReplayBrowserSet) {
        m_bReplayBrowserSet = true;
        m_oReplayBrowser.f_SetOnPick([this](const std::string& l_strDir, float l_fSpeed) {
            std::string l_strErr;
            m_bReplayFromBrowser = true;
            if (!f_ReplayBegin(l_strDir, l_strErr)) {
                std::fprintf(stderr, "[replay] %s: %s\n", l_strDir.c_str(), l_strErr.c_str());
                m_oReplayBrowser.f_SetMessage("could not play it: " + l_strErr);   // name-ok (shown text)
                return;   // (the list stays; it says why)
            }
            m_oReplayBrowser.f_Show(false);
            m_oReplay.f_SetSpeed(l_fSpeed);
            m_oReplay.f_SetPaused(false);
        });
    }
    if (m_oReplay.f_Active()) m_oReplay.f_End();
    m_bReplayFromBrowser = true;
    m_oReplayBrowser.f_SetRoot(l_strRoot);
    m_oReplayBrowser.f_Show(true);
}

void cGame::f_ReplayRestart() {
    m_oUi.f_NewGame(-1);
    m_oMover.f_Cancel();
    m_bTunePaused = false;
    m_oAutoRunProfile = toms::f_AutoProfileFromJson(m_oReplay.f_Profile());
    f_AutoSeed(m_oAutoRunProfile.m_uSeed);
    f_AutoGrant(m_oAutoRunProfile.m_jGrant);
    f_AutoTrackReset();
    m_oReplay.f_Restarted();
}

void cGame::f_ReplayStep() {
    f_AutoTrack();   // what happened: checked against the record
    for (const toms::sAutoCmd& l_oC : m_oReplay.f_CommandsAt()) f_AutoApply(l_oC);
}

void cGame::f_DrawReplayBar(float l_fW, float l_fH) {
    if (!m_bHostTools) return;   // (the battle editor has its own)
    if (m_oReplayBrowser.f_Shown()) m_oReplayBrowser.f_Draw(l_fW, l_fH);
    if (!m_oReplay.f_Active()) return;
    toms::sReplayBarFrame l_oF;
    l_oF.m_iGameMs = m_iAutoGameMs;
    l_oF.m_strFloor = m_oSt.m_strId;
    l_oF.m_bInBattle = m_oCs.m_bActive;
    m_oReplay.f_Draw(l_oF, l_fW, l_fH);
}

// ---- the tuning pause (docs/gameplay/34 §6.3)
void cGame::f_ToggleTunePause() {
    if (m_oReplay.f_Active()) { m_oReplay.f_SetPaused(!m_oReplay.f_Paused()); return; }   // a replay: its own pause
    m_bTunePaused = !m_bTunePaused;
}

void cGame::f_DrawTuner() {
    const bool l_bPaused = m_bTunePaused || (m_oReplay.f_Active() && m_oReplay.f_Paused());
    // (the switch f9TunePause, off since the battle editor has the Tuning tab: no panel on a replay's pause either)
    if (!l_bPaused || !m_oCs.m_bActive || !m_bHostTools || !f_DebugOn(toms::field::g_pszF9TunePause)) return;
    if (!m_bTunerSet) {
        m_bTunerSet = true;
        m_oTuner.f_SetOnApply([this](int l_iFoe, const toms::tTuneValues& l_mapV) { f_TuneApply(l_iFoe, l_mapV); });
        m_oTuner.f_SetOnSave([this](const std::string& l_strId, const toms::tTuneValues& l_mapV, const std::string& l_strWhy) { f_TuneSave(l_strId, l_mapV, l_strWhy); });
    }
    m_oTuner.f_Draw(f_TuneFrame());
}

toms::sTuneFrame cGame::f_TuneFrame() {
    toms::sTuneFrame l_oF;
    l_oF.m_bPaused = m_bTunePaused || (m_oReplay.f_Active() && m_oReplay.f_Paused());
    l_oF.m_bInBattle = m_oCs.m_bActive;
    if (!m_oCs.m_bActive) { l_oF.m_strLastSave = m_strTuneLastSave; return l_oF; }
    l_oF.m_strLastSave = m_strTuneLastSave;
    for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size(); l_nI++) {
        const sCombatState::sFoe& l_oFoe = m_oCs.m_vFoes[l_nI];
        const sEnemyInst& l_oE = l_oFoe.m_oEnemy;
        toms::sTuneFoe l_oT;
        l_oT.m_iIndex = (int)l_nI; l_oT.m_strId = l_oE.m_strId; l_oT.m_strName = l_oE.m_strName; l_oT.m_iHpNow = l_oFoe.m_iHp; l_oT.m_bDown = l_oFoe.f_Down();
        std::vector<std::string> l_vEl;
        for (const auto& [l_strEl, l_fMul] : l_oE.m_oMagic.m_mapMul) l_vEl.push_back(l_strEl);
        const auto l_it = m_oData.m_mapEnemyTpl.find(l_oE.m_strId);
        const nlohmann::json l_jFile = l_it != m_oData.m_mapEnemyTpl.end() ? l_it->second : nlohmann::json::object();
        if (l_jFile.is_object() && l_jFile.contains(toms::field::g_pszMagic) && l_jFile[toms::field::g_pszMagic].is_object()) {
            // (kept in a local: in a range-for, .items() of value()'s temporary walked a destroyed object, 2026-12-14 crash)
            const nlohmann::json l_jResist = l_jFile[toms::field::g_pszMagic].value(toms::field::g_pszResist, nlohmann::json::object());
            for (const auto& [l_strEl, l_jV] : l_jResist.items())
                if (std::find(l_vEl.begin(), l_vEl.end(), l_strEl) == l_vEl.end()) l_vEl.push_back(l_strEl);
        }
        l_oT.m_mapFile = toms::cMonsterTuner::f_ValuesOf(l_jFile, l_vEl);
        nlohmann::json l_jFight = {{toms::field::g_pszHp, l_oE.m_iHp}, {toms::field::g_pszAtk, l_oE.m_iAtk}, {toms::field::g_pszDef, l_oE.m_iDef},
                                   {toms::field::g_pszExp, l_oE.m_iExp}, {toms::field::g_pszGold, l_oE.m_iGold}, {toms::field::g_pszAtkIntervalMs, l_oE.m_iAtkIntervalMs},
                                   {toms::field::g_pszEva, l_oE.m_fEva}, {toms::field::g_pszDex, l_oE.m_iDex}};
        nlohmann::json l_jRes = nlohmann::json::object();
        for (const auto& [l_strEl, l_fMul] : l_oE.m_oMagic.m_mapMul) l_jRes[l_strEl] = l_fMul;
        l_jFight[toms::field::g_pszMagic] = {{toms::field::g_pszInt, l_oE.m_oMagic.m_iInt}, {toms::field::g_pszResist, l_jRes}};
        l_oT.m_mapFight = toms::cMonsterTuner::f_ValuesOf(l_jFight, l_vEl);
        l_oF.m_vFoes.push_back(std::move(l_oT));
    }
    return l_oF;
}

void cGame::f_TuneApply(int l_iFoe, const toms::tTuneValues& l_mapV) {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    sCombatState::sFoe& l_oFoe = m_oCs.m_vFoes[(size_t)l_iFoe];
    sEnemyInst& l_oE = l_oFoe.m_oEnemy;
    auto f_Get = [&](const std::string& l_strF, double l_dElse) { const auto l_it = l_mapV.find(l_strF); return l_it != l_mapV.end() ? l_it->second : l_dElse; };
    const int l_iMaxWas = l_oE.m_iHp;
    l_oE.m_iHp = std::max(1, (int)std::lround(f_Get(toms::field::g_pszHp, l_oE.m_iHp)));
    if (!l_oFoe.f_Down()) l_oFoe.m_iHp = std::clamp(l_oFoe.m_iHp + (l_oE.m_iHp - l_iMaxWas), 1, l_oE.m_iHp);   // its HP moves with its top
    l_oE.m_iAtk = (int)std::lround(f_Get(toms::field::g_pszAtk, l_oE.m_iAtk));
    l_oE.m_iDef = (int)std::lround(f_Get(toms::field::g_pszDef, l_oE.m_iDef));
    l_oE.m_iExp = (int)std::lround(f_Get(toms::field::g_pszExp, l_oE.m_iExp));
    l_oE.m_iGold = (int)std::lround(f_Get(toms::field::g_pszGold, l_oE.m_iGold));
    l_oE.m_iAtkIntervalMs = std::max(100, (int)std::lround(f_Get(toms::field::g_pszAtkIntervalMs, l_oE.m_iAtkIntervalMs)));
    l_oE.m_fEva = (float)f_Get(toms::field::g_pszEva, l_oE.m_fEva);
    l_oE.m_iDex = (int)std::lround(f_Get(toms::field::g_pszDex, l_oE.m_iDex));
    const std::string l_strMagic = std::string(toms::field::g_pszMagic) + ".", l_strRes = l_strMagic + toms::field::g_pszResist + ".";
    l_oE.m_oMagic.m_iInt = (int)std::lround(f_Get(l_strMagic + toms::field::g_pszInt, l_oE.m_oMagic.m_iInt));
    for (const auto& [l_strF, l_dV] : l_mapV)
        if (l_strF.rfind(l_strRes, 0) == 0) l_oE.m_oMagic.m_mapMul[l_strF.substr(l_strRes.size())] = (float)l_dV;
    m_strTuneLastSave = "Applied to " + l_oE.m_strId + " in this fight.";
}

void cGame::f_TuneSave(const std::string& l_strId, const toms::tTuneValues& l_mapV, const std::string& l_strWhy) {
    const std::string l_strPath = m_oArt.f_PathOf(toms::key::g_pszDataEnemies);
    std::string l_strText;
    { std::ifstream l_oF(std::filesystem::u8path(l_strPath), std::ios::binary); std::ostringstream l_oS; l_oS << l_oF.rdbuf(); l_strText = l_oS.str(); }
    std::vector<toms::sTuneChange> l_vCh;
    std::string l_strErr;
    if (l_strText.empty() || !toms::cMonsterTuner::f_SetFields(l_strText, l_strId, l_mapV, l_vCh, l_strErr)) {
        m_strTuneLastSave = "Not saved: " + (l_strText.empty() ? "cannot read " + l_strPath : l_strErr);
        return;
    }
    if (l_vCh.empty()) { m_strTuneLastSave = l_strId + ": nothing differs from enemies.json."; return; }
    { std::ofstream l_oF(std::filesystem::u8path(l_strPath), std::ios::binary); l_oF << l_strText; }
    // the game's own copy too, so the next fight with it has the new numbers
    if (const nlohmann::json l_jAll = nlohmann::json::parse(l_strText, nullptr, false); l_jAll.is_object() && l_jAll.contains(l_strId))
        m_oData.m_mapEnemyTpl[l_strId] = l_jAll[l_strId];
    // the tuning log (Q193)
    const std::string l_strLog = m_oArt.f_PathOf(toms::key::g_pszBalanceAdjustable);
    std::string l_strLogText;
    { std::ifstream l_oF(std::filesystem::u8path(l_strLog), std::ios::binary); std::ostringstream l_oS; l_oS << l_oF.rdbuf(); l_strLogText = l_oS.str(); }
    const std::time_t l_tNow = std::time(nullptr);
    std::tm l_oTm{};
#ifdef _WIN32
    localtime_s(&l_oTm, &l_tNow);
#else
    localtime_r(&l_tNow, &l_oTm);
#endif
    char l_szDate[16];
    std::strftime(l_szDate, sizeof l_szDate, "%Y-%m-%d", &l_oTm);
    const std::string l_strWhyText = l_strWhy.empty() ? std::string("tuned in a paused fight on ") + m_oSt.m_strId : l_strWhy;
    l_strLogText = toms::cMonsterTuner::f_AppendLog(l_strLogText, l_szDate, "the game's battle pause panel (monster_tuner.h)",
                                                     "a monster tuned in a paused fight (docs/gameplay/34 §6.3)", l_vCh, l_strWhyText);
    std::error_code l_oEc;
    std::filesystem::create_directories(std::filesystem::u8path(l_strLog).parent_path(), l_oEc);
    { std::ofstream l_oF(std::filesystem::u8path(l_strLog), std::ios::binary); l_oF << l_strLogText; }
    m_strTuneLastSave = "Saved " + std::to_string(l_vCh.size()) + " change(s) of " + l_strId + " to enemies.json and the tuning log.";
}

void cGame::f_AutoBuildView(toms::sAutoView& l_oV) {
    using toms::eAutoScreen;
    const std::string& l_strUntil = m_oAutoPilot.f_Profile().m_strUntil;   // the quick check's target: a run flag
    l_oV.m_bTargetMet = !l_strUntil.empty() && m_oRun.f_Flag(l_strUntil);
    // the screen (in the order Enter answers them: session_keys.cpp f_KeysConfirm)
    if (f_EndingActive()) l_oV.m_eScreen = eAutoScreen::Ending;
    else if (m_oTitle.f_IsOpen()) l_oV.m_eScreen = eAutoScreen::Title;
    else if (f_NoticeOpen()) l_oV.m_eScreen = eAutoScreen::Notice;
    else if (f_PlayerMenuOpen()) l_oV.m_eScreen = eAutoScreen::Menu;
    else if (f_StairsConfirmOpen()) { l_oV.m_eScreen = eAutoScreen::StairsConfirm; l_oV.m_bStairsUp = m_oTravel.m_bStairsConfirmIsUp; }
    else if (f_MiniGameOpen()) l_oV.m_eScreen = eAutoScreen::MiniGame;
    else if (m_oCs.m_bWon) l_oV.m_eScreen = eAutoScreen::Victory;
    else if (m_oCs.m_bActive) l_oV.m_eScreen = eAutoScreen::Battle;
    else if (m_oDlg.m_bInDialogue) { l_oV.m_eScreen = eAutoScreen::Dialogue; l_oV.m_iChoices = (int)m_oDlg.m_vDlgChoices.size(); }
    else if (f_StoreModal()) l_oV.m_eScreen = eAutoScreen::Store;
    else if (f_StageSelectOpen() || f_ModalActive()) l_oV.m_eScreen = eAutoScreen::Other;
    // a fight's end: won (its rising edge) or lost (over, not won)
    l_oV.m_bWon = m_oCs.m_bWon && !m_bAutoWasWon;
    l_oV.m_bLost = m_oRun.f_DeathsTotal() > m_iAutoDeaths;   // (a monster that fled is not a loss)
    m_iAutoDeaths = m_oRun.f_DeathsTotal();
    // the hero
    toms::sAutoHero& l_oH = l_oV.m_oHero;
    l_oH.m_iX = m_oPl.m_iX; l_oH.m_iY = m_oPl.m_iY;
    l_oH.m_iHp = m_oPl.m_iHp; l_oH.m_iMaxHp = m_oProgress.f_EffectiveMaxHp();
    l_oH.m_iAtk = m_oProgress.f_EffectiveAtk(); l_oH.m_iDef = m_oProgress.f_EffectiveDef();
    l_oH.m_iLv = m_oPl.m_iLv; l_oH.m_iExp = m_oPl.m_iExp; l_oH.m_iGold = m_oPl.m_iGold;
    l_oH.m_iMp = m_oProgress.f_Mp(); l_oH.m_iMaxMp = m_oProgress.f_MaxMp(); l_oH.m_iCrystals = m_oPl.m_iCrystals;
    l_oH.m_strWeapon = m_oGear.f_Equipped().m_strWeaponId; l_oH.m_strArmor = m_oGear.f_Equipped().m_strArmorId; l_oH.m_strTalent = m_oGear.f_Equipped().m_strTalentId;
    l_oH.m_vInv = m_oPl.m_vInv;   // (a gate's key is a bag item; the door keys are counters)
    l_oH.m_vInv.insert(l_oH.m_vInv.end(), (size_t)std::max(0, m_oPl.m_iKeyYellow), toms::field::g_pszKeyYellow);
    l_oH.m_vInv.insert(l_oH.m_vInv.end(), (size_t)std::max(0, m_oPl.m_iKeyBlue), toms::field::g_pszKeyBlue);
    l_oH.m_vInv.insert(l_oH.m_vInv.end(), (size_t)std::max(0, m_oPl.m_iKeyRed), toms::field::g_pszKeyRed);
    for (const std::string& l_strId : m_oPl.m_vInv) {
        if (m_oItems.f_Type(l_strId) != toms::item_type::g_pszConsumable || !m_oItems.f_WarpTo(l_strId).empty()) continue;
        const nlohmann::json& l_jS = m_oItems.f_Stats(l_strId);
        if (!l_jS.is_object() || l_jS.empty()) continue;
        const bool l_bStat = l_jS.contains(toms::field::g_pszAtk) || l_jS.contains(toms::field::g_pszDef) || l_jS.contains(toms::field::g_pszMaxhp) || l_jS.contains(toms::field::g_pszExp);
        if (!l_bStat && l_jS.contains(toms::field::g_pszHp)) l_oH.m_mapHeal[l_strId] = l_jS.value(toms::field::g_pszHp, 0);   // a potion
        else if (l_bStat && std::find(l_oH.m_vStatItems.begin(), l_oH.m_vStatItems.end(), l_strId) == l_oH.m_vStatItems.end()) l_oH.m_vStatItems.push_back(l_strId);
    }
    // the floor (only while walking)
    if (l_oV.m_eScreen == eAutoScreen::None) {
        toms::sAutoFloor& l_oF = l_oV.m_oFloor;
        l_oF.m_strId = m_oSt.m_strId;
        l_oF.m_iN = m_oSt.m_iIndex;
        l_oF.m_iH = (int)m_oSt.m_vTiles.size();
        for (const std::string& l_strRow : m_oSt.m_vTiles) l_oF.m_iW = std::max(l_oF.m_iW, (int)l_strRow.size());
        l_oF.m_vWall.assign((size_t)(l_oF.m_iW * l_oF.m_iH), 0);
        for (int l_iY = 0; l_iY < l_oF.m_iH; l_iY++)
            for (int l_iX = 0; l_iX < l_oF.m_iW; l_iX++) {
                const char l_cC = m_oSt.f_At(l_iX, l_iY);
                if (l_cC == '#') { l_oF.m_vWall[(size_t)(l_iY * l_oF.m_iW + l_iX)] = 1; continue; }
                const char* l_pszKey = l_cC == 'y' ? toms::field::g_pszKeyYellow : l_cC == 'b' ? toms::field::g_pszKeyBlue : l_cC == 'r' ? toms::field::g_pszKeyRed : nullptr;
                if (!l_pszKey) continue;
                toms::sAutoThing l_oT;   // a door: its tile; its key
                l_oT.m_eKind = toms::eAutoThing::Door; l_oT.m_iX = l_iX; l_oT.m_iY = l_iY; l_oT.m_strId = l_pszKey;
                l_oF.m_vThings.push_back(l_oT);
            }
        for (const auto& l_spO : m_oFloor.f_Objects()) {
            const sEntity* l_pE = l_spO->f_Entity();
            if (!l_pE || l_pE->m_bConsumed) continue;
            toms::sAutoThing l_oT;
            l_oT.m_iX = l_pE->m_iX; l_oT.m_iY = l_pE->m_iY; l_oT.m_iW = l_pE->m_oFp.m_iW; l_oT.m_iH = l_pE->m_oFp.m_iH;
            l_oT.m_strId = l_pE->m_strId;
            l_oT.m_bChallenge = l_pE->m_bChallenge;
            const cMapObject* l_pO = l_spO.get();
            if (dynamic_cast<const cMonsterObject*>(l_pO)) {
                l_oT.m_eKind = toms::eAutoThing::Monster;
                const auto l_it = m_oData.m_mapEnemyTpl.find(l_pE->m_strId);
                if (l_it != m_oData.m_mapEnemyTpl.end() && l_it->second.is_object()) {
                    const nlohmann::json& l_jE = l_it->second;
                    l_oT.m_iHp = l_jE.value(toms::field::g_pszHp, 0); l_oT.m_iAtk = l_jE.value(toms::field::g_pszAtk, 0); l_oT.m_iDef = l_jE.value(toms::field::g_pszDef, 0);
                    l_oT.m_iExp = l_jE.value(toms::field::g_pszExp, 0); l_oT.m_iIntervalMs = l_jE.value(toms::field::g_pszAtkIntervalMs, 4000);
                    l_oT.m_bBoss = l_jE.value(toms::field::g_pszBoss, false);
                    l_oT.m_bChallenge = l_oT.m_bChallenge || l_jE.value(toms::field::g_pszChallenge, false);
                }
            } else if (dynamic_cast<const cItemObject*>(l_pO)) {
                if (m_oItems.f_Type(l_pE->m_strId) == toms::item_type::g_pszSpring) continue;   // it stays: not a goal
                l_oT.m_eKind = l_pE->m_strId.rfind(toms::key_prefix::g_pszKeyItem, 0) == 0 ? toms::eAutoThing::Key : toms::eAutoThing::Item;
            } else if (dynamic_cast<const cEventObject*>(l_pO)) l_oT.m_eKind = toms::eAutoThing::Event;
            else if (dynamic_cast<const cNpcObject*>(l_pO)) l_oT.m_eKind = toms::eAutoThing::Npc;
            else if (dynamic_cast<const cGateObject*>(l_pO)) l_oT.m_eKind = toms::eAutoThing::Gate;
            else if (dynamic_cast<const cCageObject*>(l_pO)) l_oT.m_eKind = toms::eAutoThing::Cage;
            else if (dynamic_cast<const cChestObject*>(l_pO)) {   // a revealed locked chest (data/chests.json): its keys
                const toms::sChestDef* l_pC = m_oFloorRules.f_Chests().f_Find(l_pE->m_strUid);
                if (!l_pC) continue;
                l_oT.m_eKind = toms::eAutoThing::Chest; l_oT.m_strId = l_pC->m_strId; l_oT.m_vKeys = l_pC->m_vKeys;
            }
            else continue;   // (doors from their tiles above; stairs below)
            l_oF.m_vThings.push_back(l_oT);
        }
        for (const toms::sStairLink& l_oS : m_oSt.m_vStairs) {
            if (l_oS.m_iX < 0 || l_oS.m_strTo.empty()) continue;
            toms::sAutoThing l_oT;
            l_oT.m_eKind = l_oS.m_bUp ? toms::eAutoThing::StairsUp : toms::eAutoThing::StairsDown;
            l_oT.m_iX = l_oS.m_iX; l_oT.m_iY = l_oS.m_iY; l_oT.m_strId = l_oS.m_strTo;
            l_oT.m_bLocked = m_oFloorRules.f_StairLocked(l_oS);
            l_oF.m_vThings.push_back(l_oT);
        }
    }
    if (l_oV.m_eScreen == eAutoScreen::Battle) m_oBattleSys.f_AutoView(l_oV.m_oBattle);
    m_bAutoWasFighting = m_oCs.m_bActive;
    m_bAutoWasWon = m_oCs.m_bWon;
}

void cGame::f_AutoApply(const toms::sAutoCmd& l_oC) {
    using toms::eAutoCmd;
    switch (l_oC.m_eKind) {
        case eAutoCmd::None: break;
        case eAutoCmd::Step: {
            m_oMover.f_Cancel();
            if (m_oAutoRunProfile.m_bOpenGates) {   // a gate an event opens counts as open: its key given (Q188)
                const int l_iX = m_oPl.m_iX + l_oC.m_iDx, l_iY = m_oPl.m_iY + l_oC.m_iDy;
                for (const auto& l_spO : m_oFloor.f_Objects()) {
                    const sEntity* l_pE = l_spO->f_Entity();
                    if (!l_pE || l_pE->m_bConsumed || l_pE->m_iX != l_iX || l_pE->m_iY != l_iY || !dynamic_cast<const cGateObject*>(l_spO.get())) continue;
                    if (std::find(m_oPl.m_vInv.begin(), m_oPl.m_vInv.end(), l_pE->m_strId) == m_oPl.m_vInv.end()) m_oPl.m_vInv.push_back(l_pE->m_strId);
                }
            }
            m_oFloorRules.f_MovePlayer(l_oC.m_iDx, l_oC.m_iDy);
            break;
        }
        case eAutoCmd::Confirm:
            if (f_NoticeOpen()) f_DismissNotice();
            else if (f_PlayerMenuOpen()) f_ClosePlayerMenu();
            else if (f_StairsConfirmOpen()) f_ConfirmStageTransition();
            else if (m_oCs.m_bWon) f_DismissVictory();
            else if (m_oDlg.m_bInDialogue) f_ChooseDialogue(f_DialogueSel());
            else if (!f_ModalActive()) f_Interact();
            break;
        case eAutoCmd::Cancel:
            if (f_MiniGameOpen()) f_CloseMiniGame();
            else if (f_StoreModal()) f_StoreKey(27);
            else if (f_StairsConfirmOpen()) f_CancelStageTransition();
            else if (f_StageSelectOpen()) f_CloseStageSelect();
            else if (f_PlayerMenuOpen()) f_ClosePlayerMenu();
            break;
        case eAutoCmd::Choose:
            if (m_oDlg.m_bInDialogue) f_ChooseDialogue(l_oC.m_iArg);
            break;
        case eAutoCmd::UseItem: {   // as the bag's Use (player_menu.cpp): its last copy
            auto l_it = std::find(m_oPl.m_vInv.rbegin(), m_oPl.m_vInv.rend(), l_oC.m_strItem);
            if (l_it == m_oPl.m_vInv.rend()) break;
            m_oPl.m_vInv.erase(std::next(l_it).base());
            toms::sRecEvent l_oE;
            l_oE.m_iUpdate = m_iAutoUpdate; l_oE.m_iGameMs = m_iAutoGameMs; l_oE.m_strFloor = m_oSt.m_strId;
            l_oE.m_strKind = toms::rec_event::g_pszItem; l_oE.m_strText = l_oC.m_strItem; l_oE.m_iA = m_oPl.m_iHp;
            f_AutoEmit(l_oE);
            m_oStory.f_ApplyItem(l_oC.m_strItem);
            m_oBus.f_Publish(toms::sProgressChanged{});
            break;
        }
        case eAutoCmd::Command: m_oBattleSys.f_AutoCommand(l_oC.m_eDo, l_oC.m_strItem, l_oC.m_iArg); break;
        case eAutoCmd::Attack: m_oBattleSys.f_AutoAttack(l_oC.m_bOk); break;
        case eAutoCmd::Answer: m_oBattleSys.f_AutoAnswer(l_oC.m_bOk); break;
        case eAutoCmd::Guard: m_oBattleSys.f_BattleTapDefense(); break;
        case eAutoCmd::MoveCell: m_oBattleSys.f_BattleMoveToCell(l_oC.m_iArg); break;
        case eAutoCmd::SkillPlay: m_oBattleSys.f_AutoSkillPlay(l_oC.m_bOk); break;
    }
}

// ---- the result (docs/gameplay/34 §6.1): result.json (the settings it ran with and what happened) and run.txt
void cGame::f_AutoWriteResult(bool l_bFinal) {
    if (l_bFinal) {
        m_bAutoWritten = true;
        m_oAutoProgress.f_Follow(m_oAutoPilot.f_Progress());   // (stopped from outside: its last line)
        m_oAutoProgress.f_Close();
    }
    m_iAutoFlushMs = 0;
    if (m_strAutoOut.empty()) return;
    namespace fs = std::filesystem;
    std::error_code l_oEc;
    fs::create_directories(m_strAutoOut, l_oEc);
    nlohmann::json l_jR = m_oAutoPilot.f_ResultJson();
    l_jR[toms::field::g_pszVersion] = 1;   // the result file's own version
    l_jR[toms::field::g_pszGame] = m_strVersionLabel;
    {
        std::ofstream l_oF(fs::path(m_strAutoOut) / "result.json");   // name-ok (an output file, read by auto_panel.cpp)
        l_oF << l_jR.dump(1);
    }
    std::ofstream l_oT(fs::path(m_strAutoOut) / "run.txt");   // name-ok (an output file: the run as text)
    for (const std::string& l_strL : m_oAutoPilot.f_Log()) l_oT << l_strL << "\n";
    // the record: the floors' summary, committed; at the end its stop, and closed
    m_oAutoRecord.f_Summary(l_jR.value(toms::field::g_pszFloors, nlohmann::json::array()));
    if (l_bFinal) {
        toms::sRecEvent l_oE;
        l_oE.m_iUpdate = m_iAutoUpdate; l_oE.m_iGameMs = m_iAutoGameMs; l_oE.m_strFloor = m_oSt.m_strId;
        l_oE.m_strKind = toms::rec_event::g_pszStop; l_oE.m_strText = m_oAutoPilot.f_StopReason();
        m_oAutoRecord.f_Event(l_oE);
        m_oAutoRecord.f_SetRun(toms::field::g_pszStop, m_oAutoPilot.f_StopReason());
        m_oAutoRecord.f_Close();
    } else m_oAutoRecord.f_Flush();
    if (l_bFinal) std::fprintf(stderr, "[autoplay] %s: %s\n", m_strAutoOut.c_str(), m_oAutoPilot.f_StopReason().c_str());
}
