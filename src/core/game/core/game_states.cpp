// game_states.cpp -- an auto-play run's saved states (docs/gameplay/34 §6.7; run_states.h): every 5 minutes of game time,
// at a quiet moment, the game's whole state goes into the record; a replay's jump puts the game back to the last one before
// the moment asked for and runs off screen only from there. The check (--replay-check) makes the state again at each saved
// one and says what differs.
//
// A state is the run's save (save_system.h) and what a save leaves out because a load starts the floor afresh: the hero's
// tile, the floor's tiles and things as they are now, the monsters' brains, every die of the game, the clocks that count
// on (the MP steps, the event log's look), the climb, and what the record has seen so far (f_AutoTrack).
#include "game.h"
#include "floor_rules.h"
#include "hero_progress.h"
#include "battle_system.h"
#include "field_keys.h"    // toms::field
#include "game_names.h"    // toms::state_key
#include "game_internal.h"
#include "game_ui_system.h"
#include "save_system.h"   // toms::f_ToJson, f_RunFromJson, f_MetaFromJson

#include <chrono>
#include <sstream>

namespace {
constexpr int g_iStateVersion = 1;   // a state's own format: another is not restored (the jump goes the long way)

std::string f_RngText(const std::mt19937& l_oR) {
    std::ostringstream l_oS;
    l_oS << l_oR;
    return l_oS.str();
}
void f_RngRead(std::mt19937& l_oR, const nlohmann::json& l_jRng, const char* l_pszKey) {
    const auto l_it = l_jRng.find(l_pszKey);
    if (l_it == l_jRng.end() || !l_it->is_string()) return;
    std::istringstream l_oS(l_it->get<std::string>());
    l_oS >> l_oR;
}
std::string f_Clock(int l_iMs) {
    char l_szB[32];
    const int l_iS = l_iMs / 1000;
    std::snprintf(l_szB, sizeof l_szB, "%d:%02d:%02d", l_iS / 3600, l_iS / 60 % 60, l_iS % 60);
    return l_szB;
}
}  // namespace

// Nothing half done: walking a floor, no fight (nor its end), no dialogue or screen open, nothing waiting on a timer, the
// hero not on a route, and the record has seen what the last update did.
bool cGame::f_StateQuiet() const {
    return !m_oTitle.f_IsOpen() && !f_ModalActive() && !m_oCs.m_bActive && !m_oCs.m_bWon && !m_oCs.m_bWinPending && !m_oDlg.m_bInDialogue &&
           m_oTimers.f_Pending() == 0 && !m_oMover.f_Walking() && !m_bHasPendingEncounter && !m_oGate.m_bOn && !m_oGauntlet.m_bOn &&
           !m_oArena.m_bOn && !m_oMiniGame.m_bOpen && m_strActiveEndingId.empty() && m_oTravel.m_vNotices.empty() &&
           m_oSt.m_strId == m_strAutoFloorSeen && !m_bAutoFightSeen && !m_oSt.m_strId.empty();
}

nlohmann::json cGame::f_StateCapture() {
    namespace k = toms::state_key;
    nlohmann::json l_jS = nlohmann::json::object();
    l_jS[k::g_pszVersion] = g_iStateVersion;
    l_jS[k::g_pszRun] = toms::f_ToJson(m_oUi.f_RunSaveFromState());
    l_jS[k::g_pszMeta] = toms::f_ToJson(m_oMeta);
    l_jS[k::g_pszX] = m_oPl.m_iX;
    l_jS[k::g_pszY] = m_oPl.m_iY;
    l_jS[k::g_pszStage] = m_oSt.m_strId;
    l_jS[k::g_pszCurStage] = m_strCurStage;
    l_jS[k::g_pszTiles] = m_oSt.m_vTiles;
    nlohmann::json l_jEnts = nlohmann::json::array();
    for (const sEntity& l_oE : m_oSt.m_vEntities) l_jEnts.push_back({l_oE.m_iX, l_oE.m_iY, l_oE.m_bConsumed, l_oE.m_strKind, l_oE.m_strId});
    l_jS[k::g_pszEntities] = std::move(l_jEnts);
    nlohmann::json l_jRoam = nlohmann::json::array(), l_jRun = nlohmann::json::array();
    for (const auto& [l_iI, l_oR] : m_vRoamers) l_jRoam.push_back({l_iI, l_oR.f_StateJson()});
    for (const auto& [l_iI, l_oR] : m_vRunAways) l_jRun.push_back({l_iI, l_oR.f_StateJson()});
    l_jS[k::g_pszRoamers] = std::move(l_jRoam);
    l_jS[k::g_pszRunAways] = std::move(l_jRun);
    l_jS[k::g_pszRng] = {{k::g_pszShake, f_RngText(m_oShakeRng)}, {k::g_pszMove, f_RngText(m_oMoveRng)}, {k::g_pszPlay, f_RngText(m_oPlayRng)},
                         {k::g_pszDamage, f_RngText(m_oBattleSys.f_DamageRng())}, {k::g_pszDrop, f_RngText(m_oTower.m_oDropRng)},
                         {k::g_pszCard, f_RngText(m_oMenuState.m_oCardRng)}, {k::g_pszTalk, f_RngText(m_oDlg.m_oTalkRng)}};
    l_jS[k::g_pszRollSeed] = m_oBattleSys.f_RollSeed();
    l_jS[k::g_pszRollFights] = m_oBattleSys.f_RollFights();
    l_jS[k::g_pszMpSteps] = m_oProgress.f_MpSteps();
    l_jS[k::g_pszComboCount] = m_oCs.m_iComboCount;   // (the one thing of a fight that a fight's start keeps: f_StartCombat)
    l_jS[k::g_pszBossesMet] = m_oBattleSys.f_BossShow().f_Met();
    nlohmann::json l_jSpots = nlohmann::json::object();
    for (const auto& [l_strK, l_oXY] : m_oTravel.m_mapStairSpots) l_jSpots[l_strK] = {l_oXY.first, l_oXY.second};
    l_jS[k::g_pszTravel] = {{k::g_pszStoryTurns, m_oTravel.m_iStoryTurns}, {k::g_pszCurFloorId, m_oTravel.m_strCurFloorId},
                            {k::g_pszStairSpots, std::move(l_jSpots)}, {k::g_pszLookMs, m_oTravel.m_fChapterCardMs}};
    const sClimb& l_oC = m_oTower.m_oClimb;
    l_jS[k::g_pszTower] = {{k::g_pszStamina, toms::f_StaminaToJson(m_oTower.m_oStamina)}, {k::g_pszLookMs, m_oTower.m_iStaminaLookMs},
                           {k::g_pszNoStamina, m_oTower.m_bNoStamina},
                           {k::g_pszClimb, {{k::g_pszOn, l_oC.m_bOn}, {k::g_pszChapter, l_oC.m_strChapter}, {k::g_pszFloors, l_oC.m_vFloors},
                                            {k::g_pszChallenge, l_oC.m_bChallenge}, {k::g_pszMul, {l_oC.m_fHpX, l_oC.m_fAtkX, l_oC.m_fGoldX, l_oC.m_fDefX, l_oC.m_fExpX, l_oC.m_iMonsterLv}},
                                            {k::g_pszCounts, {l_oC.m_iGold0, l_oC.m_iCrystals0, l_oC.m_iMonsters, l_oC.m_iBestCombo, l_oC.m_iPerfects, l_oC.m_iDamage}},
                                            {k::g_pszStart, l_oC.m_llStart}, {k::g_pszSeen, l_oC.m_setFloors}}}};
    l_jS[k::g_pszMenu] = {{k::g_pszLogSeen, m_oMenuState.m_nEventLogSeen}, {k::g_pszLogCheckMs, m_oMenuState.m_iEventLogCheckMs},
                          {k::g_pszNews, {m_oMenuState.m_bNewsCards, m_oMenuState.m_bNewsStore, m_oMenuState.m_bNewsGear, m_oMenuState.m_bNewsEvents}}};
    l_jS[k::g_pszStoreUnlocked] = m_oShop.m_bStoreUnlocked;
    l_jS[k::g_pszTutorialSeen] = m_setTutorialSeen;
    const toms::sArena& l_oA = m_oArena;
    l_jS[k::g_pszArena] = {l_oA.m_nNext, l_oA.m_iFights, l_oA.m_iWins, l_oA.m_iLosses, l_oA.m_bTrial, l_oA.m_bTraining, l_oA.m_iFightsMax, l_oA.m_iHpBefore,
                           l_oA.m_iExpGained, l_oA.m_iWeaponExpGained, l_oA.m_iTutorialStep, l_oA.m_iTutorialCount, l_oA.m_iTutorialPopMs};
    nlohmann::json l_jNotes = nlohmann::json::array();
    for (const auto& [l_strT, l_iMs] : m_vNotifications) l_jNotes.push_back({l_strT, l_iMs});
    l_jS[k::g_pszNotes] = std::move(l_jNotes);
    l_jS[k::g_pszPlaySec] = m_oSave.m_iPlayTimeSec;
    // (the pilot's own view, m_bAutoWasWon and the deaths it saw, is not the game's: a replay has no pilot, f_AutoBegin sets it)
    l_jS[k::g_pszTrack] = {m_iAutoUpdate, m_iAutoGameMs, m_strAutoFloorSeen, m_bAutoFightSeen, m_bAutoTalkSeen, m_iAutoLvSeen,
                           m_nAutoBattleEvents, m_iAutoFightHp0, m_iAutoFightExp0};
    return l_jS;
}

bool cGame::f_StateRestore(const toms::sRecState& l_oState) {
    namespace k = toms::state_key;
    const nlohmann::json& l_jS = l_oState.m_jState;
    if (!l_jS.is_object() || l_jS.value(k::g_pszVersion, 0) != g_iStateVersion) return false;
    const auto l_oT0 = std::chrono::steady_clock::now();
    try {
        const toms::sRunSaveData l_oRun = toms::f_RunFromJson(l_jS.at(k::g_pszRun));
        const toms::sMetaSaveData l_oMeta = toms::f_MetaFromJson(l_jS.at(k::g_pszMeta));
        // 1. the start of the run, as a replay's start again (f_ReplayRestart): a new game, the run's dice
        m_oUi.f_NewGame(-1);
        m_oMover.f_Cancel();
        m_oTimers.f_Clear();
        m_bTunePaused = false;
        m_oAutoRunProfile = toms::f_AutoProfileFromJson(m_oReplay.f_Profile());
        f_AutoSeed(m_oAutoRunProfile.m_uSeed);
        // 2. the run's save, then its floor loaded as a load does (the things taken stay taken, the doors open)
        m_oUi.f_ApplyLoadedRun(l_oMeta, l_oRun, 0, l_jS.value(k::g_pszPlaySec, 0), false);
        f_LoadStageNow(l_jS.value(k::g_pszCurStage, l_oRun.m_strCurrentStageId), eStageArrival::Fresh);
        // the floor's first entry did what it does (a quest started, the story's beat, the store's news): the save again over it
        m_oUi.f_ApplyLoadedRun(l_oMeta, l_oRun, 0, l_jS.value(k::g_pszPlaySec, 0), false);
        // 3. the floor as it was: its tiles, its things, the hero, the monsters' brains
        if (l_jS.value(k::g_pszStage, std::string()) != m_oSt.m_strId) {
            std::fprintf(stderr, "[replay] the state's floor %s loaded as %s\n", l_jS.value(k::g_pszStage, std::string()).c_str(), m_oSt.m_strId.c_str());
            return false;
        }
        m_oSt.m_vTiles = l_jS.at(k::g_pszTiles).get<std::vector<std::string>>();
        const nlohmann::json& l_jEnts = l_jS.at(k::g_pszEntities);
        if (!l_jEnts.is_array() || l_jEnts.size() != m_oSt.m_vEntities.size()) {
            std::fprintf(stderr, "[replay] the state's floor %s has %zu things, the floor %zu\n", m_oSt.m_strId.c_str(), l_jEnts.size(), m_oSt.m_vEntities.size());
            return false;
        }
        for (size_t l_nI = 0; l_nI < l_jEnts.size(); l_nI++) {
            sEntity& l_oE = m_oSt.m_vEntities[l_nI];
            const nlohmann::json& l_jE = l_jEnts[l_nI];
            l_oE.m_iX = l_jE[0].get<int>(); l_oE.m_iY = l_jE[1].get<int>(); l_oE.m_bConsumed = l_jE[2].get<bool>();
            l_oE.m_strKind = l_jE[3].get<std::string>(); l_oE.m_strId = l_jE[4].get<std::string>();
        }
        m_oPl.m_iX = l_jS.at(k::g_pszX).get<int>();
        m_oPl.m_iY = l_jS.at(k::g_pszY).get<int>();
        m_oFloor.f_Clear();
        m_oFloor.f_Build(*this);   // its things' objects, from the things as they are now
        m_vRoamers.clear();
        for (const nlohmann::json& l_jR : l_jS.at(k::g_pszRoamers)) {
            const int l_iI = l_jR[0].get<int>();
            if (l_iI < 0 || l_iI >= (int)m_oSt.m_vEntities.size()) continue;
            toms::cRoamer l_oR(0, 0, m_oSt.m_vEntities[(size_t)l_iI].m_oFp, 1u);
            l_oR.f_SetState(l_jR[1]);
            m_vRoamers.emplace_back(l_iI, l_oR);
        }
        // the run-away monsters: the brains the state has, in its order, each with its behaviour's params (a monster just
        // caught still has its brain a moment: the floor would not make it), then where they are and what they do
        {
            std::vector<std::pair<int, toms::cRunAway>> l_vBrains;
            for (const nlohmann::json& l_jR : l_jS.at(k::g_pszRunAways)) {
                const int l_iI = l_jR[0].get<int>();
                if (l_iI < 0 || l_iI >= (int)m_oSt.m_vEntities.size()) continue;
                const auto l_itB = m_oData.m_mapRunAwayDefs.find(m_oFloorRules.f_BehaviorOf(m_oSt.m_vEntities[(size_t)l_iI]));
                if (l_itB == m_oData.m_mapRunAwayDefs.end()) continue;
                toms::cRunAway l_oR(0, 0, l_itB->second, 1u);
                l_oR.f_SetState(l_jR[1]);
                l_vBrains.emplace_back(l_iI, std::move(l_oR));
            }
            m_vRunAways = std::move(l_vBrains);
        }
        // 4. the dice and the clocks
        const nlohmann::json& l_jRng = l_jS.at(k::g_pszRng);
        f_RngRead(m_oShakeRng, l_jRng, k::g_pszShake);
        f_RngRead(m_oMoveRng, l_jRng, k::g_pszMove);
        f_RngRead(m_oPlayRng, l_jRng, k::g_pszPlay);
        f_RngRead(m_oBattleSys.f_DamageRng(), l_jRng, k::g_pszDamage);
        f_RngRead(m_oTower.m_oDropRng, l_jRng, k::g_pszDrop);
        f_RngRead(m_oMenuState.m_oCardRng, l_jRng, k::g_pszCard);
        f_RngRead(m_oDlg.m_oTalkRng, l_jRng, k::g_pszTalk);
        m_oBattleSys.f_SetRollSeed(l_jS.value(k::g_pszRollSeed, 0u));
        m_oBattleSys.f_SetRollFights(l_jS.value(k::g_pszRollFights, 0u));
        m_oProgress.f_SetMpSteps(l_jS.value(k::g_pszMpSteps, 0));
        m_oCs.m_iComboCount = l_jS.value(k::g_pszComboCount, 0);
        m_oBattleSys.f_BossShow().f_SetMet(l_jS.value(k::g_pszBossesMet, std::set<std::string>()));
        const nlohmann::json& l_jTr = l_jS.at(k::g_pszTravel);
        m_oTravel.m_iStoryTurns = l_jTr.value(k::g_pszStoryTurns, 0);
        m_oTravel.m_strCurFloorId = l_jTr.value(k::g_pszCurFloorId, std::string());
        m_oTravel.m_fChapterCardMs = l_jTr.value(k::g_pszLookMs, 0.0f);
        m_oTravel.m_mapStairSpots.clear();
        for (const auto& [l_strK, l_jXY] : l_jTr.at(k::g_pszStairSpots).items()) m_oTravel.m_mapStairSpots[l_strK] = {l_jXY[0].get<int>(), l_jXY[1].get<int>()};
        const nlohmann::json& l_jTw = l_jS.at(k::g_pszTower);
        m_oTower.m_oStamina = toms::f_StaminaFromJson(l_jTw.at(k::g_pszStamina), m_oData.m_oTowerRules.m_oStamina);
        m_oTower.m_iStaminaLookMs = l_jTw.value(k::g_pszLookMs, 0);
        m_oTower.m_bNoStamina = l_jTw.value(k::g_pszNoStamina, false);
        const nlohmann::json& l_jC = l_jTw.at(k::g_pszClimb);
        sClimb& l_oC = m_oTower.m_oClimb;
        l_oC = sClimb{};
        l_oC.m_bOn = l_jC.value(k::g_pszOn, false);
        l_oC.m_strChapter = l_jC.value(k::g_pszChapter, std::string());
        l_oC.m_vFloors = l_jC.at(k::g_pszFloors).get<std::vector<std::string>>();
        l_oC.m_bChallenge = l_jC.value(k::g_pszChallenge, false);
        const nlohmann::json& l_jMul = l_jC.at(k::g_pszMul);
        l_oC.m_fHpX = l_jMul[0].get<float>(); l_oC.m_fAtkX = l_jMul[1].get<float>(); l_oC.m_fGoldX = l_jMul[2].get<float>();
        if (l_jMul.size() >= 6) { l_oC.m_fDefX = l_jMul[3].get<float>(); l_oC.m_fExpX = l_jMul[4].get<float>(); l_oC.m_iMonsterLv = l_jMul[5].get<int>(); }   // (an older record has three)
        const nlohmann::json& l_jN = l_jC.at(k::g_pszCounts);
        l_oC.m_iGold0 = l_jN[0].get<int>(); l_oC.m_iCrystals0 = l_jN[1].get<int>(); l_oC.m_iMonsters = l_jN[2].get<int>();
        l_oC.m_iBestCombo = l_jN[3].get<int>(); l_oC.m_iPerfects = l_jN[4].get<int>(); l_oC.m_iDamage = l_jN[5].get<int>();
        l_oC.m_llStart = l_jC.value(k::g_pszStart, 0LL);
        l_oC.m_setFloors = l_jC.at(k::g_pszSeen).get<std::set<std::string>>();
        m_oTower.m_oTally = sTally{};
        const nlohmann::json& l_jM = l_jS.at(k::g_pszMenu);
        m_oMenuState.m_nEventLogSeen = l_jM.value(k::g_pszLogSeen, (size_t)0);
        m_oMenuState.m_iEventLogCheckMs = l_jM.value(k::g_pszLogCheckMs, 0);
        const nlohmann::json& l_jNews = l_jM.at(k::g_pszNews);
        m_oMenuState.m_bNewsCards = l_jNews[0].get<bool>(); m_oMenuState.m_bNewsStore = l_jNews[1].get<bool>();
        m_oMenuState.m_bNewsGear = l_jNews[2].get<bool>(); m_oMenuState.m_bNewsEvents = l_jNews[3].get<bool>();
        m_oShop.m_bStoreUnlocked = l_jS.value(k::g_pszStoreUnlocked, false);
        m_oShop.m_bStoreUnlockDlg = false;
        m_setTutorialSeen = l_jS.at(k::g_pszTutorialSeen).get<std::set<int>>();
        const nlohmann::json& l_jA = l_jS.at(k::g_pszArena);
        toms::sArena& l_oA = m_oArena;
        l_oA.m_bOn = false;
        l_oA.m_nNext = l_jA[0].get<size_t>(); l_oA.m_iFights = l_jA[1].get<int>(); l_oA.m_iWins = l_jA[2].get<int>(); l_oA.m_iLosses = l_jA[3].get<int>();
        l_oA.m_bTrial = l_jA[4].get<bool>(); l_oA.m_bTraining = l_jA[5].get<bool>(); l_oA.m_iFightsMax = l_jA[6].get<int>(); l_oA.m_iHpBefore = l_jA[7].get<int>();
        l_oA.m_iExpGained = l_jA[8].get<int>(); l_oA.m_iWeaponExpGained = l_jA[9].get<int>(); l_oA.m_iTutorialStep = l_jA[10].get<int>();
        l_oA.m_iTutorialCount = l_jA[11].get<int>(); l_oA.m_iTutorialPopMs = l_jA[12].get<int>();
        m_oGauntlet = sGauntlet{};
        m_bHasPendingEncounter = false;
        m_strActiveEndingId.clear();
        m_vNotifications.clear();
        for (const nlohmann::json& l_jN2 : l_jS.at(k::g_pszNotes)) m_vNotifications.push_back({l_jN2[0].get<std::string>(), l_jN2[1].get<int>()});
        m_oTravel.m_vNotices.clear();
        // 5. what the record has seen so far, and the replay's place
        const nlohmann::json& l_jK = l_jS.at(k::g_pszTrack);
        m_iAutoUpdate = l_jK[0].get<int>(); m_iAutoGameMs = l_jK[1].get<int>(); m_strAutoFloorSeen = l_jK[2].get<std::string>();
        m_bAutoFightSeen = l_jK[3].get<bool>(); m_bAutoTalkSeen = l_jK[4].get<bool>(); m_iAutoLvSeen = l_jK[5].get<int>();
        m_nAutoBattleEvents = l_jK[6].get<size_t>(); m_iAutoFightHp0 = l_jK[7].get<int>(); m_iAutoFightExp0 = l_jK[8].get<int>();
        m_iAutoSnapMs = 0;
    } catch (const std::exception& l_oE) {
        std::fprintf(stderr, "[replay] the state at %s cannot be restored: %s\n", f_Clock(l_oState.m_iGameMs).c_str(), l_oE.what());
        return false;
    }
    m_oReplay.f_RestoredTo(l_oState.m_iUpdate);
    const double l_dMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - l_oT0).count();
    std::fprintf(stderr, "[replay] the state at %s (%s) restored in %.0f ms\n", f_Clock(l_oState.m_iGameMs).c_str(), l_oState.m_strFloor.c_str(), l_dMs);
    return true;
}

// In f_AutoUpdate, before the update runs: one state every 5 minutes of game time, at the first quiet moment after
void cGame::f_StateMaybeMake() {
    if (!m_oAutoRecord.f_Writing() || !m_oAutoStates.f_Due(m_iAutoGameMs) || !f_StateQuiet()) return;
    toms::sRecState l_oS;
    l_oS.m_iUpdate = m_iAutoUpdate;
    l_oS.m_iGameMs = m_iAutoGameMs;
    l_oS.m_strFloor = m_oSt.m_strId;
    l_oS.m_jState = f_StateCapture();
    m_oAutoRecord.f_State(l_oS);
    m_oAutoStates.f_Made(m_iAutoGameMs);
}

// A replay of a record made before saved states (§6.7 C): the game makes them as it plays (a jump's updates too), at the same
// quiet moments every 5 game minutes, and keeps them in memory: after the first long jump, a jump back or over that part
// starts from one. Never in the check (it compares the record's own).
void cGame::f_StateMaybeKeep() {
    if (m_oReplay.f_RecordHasStates()) return;
    const toms::sRecState* l_pLast = m_oReplay.f_States().f_Before(m_iAutoUpdate);
    if (l_pLast && m_iAutoGameMs - l_pLast->m_iGameMs < toms::cRunStates::g_iEveryMs) return;
    if (!l_pLast && m_iAutoGameMs < toms::cRunStates::g_iEveryMs) return;
    if (!f_StateQuiet()) return;
    toms::sRecState l_oS;
    l_oS.m_iUpdate = m_iAutoUpdate;
    l_oS.m_iGameMs = m_iAutoGameMs;
    l_oS.m_strFloor = m_oSt.m_strId;
    l_oS.m_jState = f_StateCapture();
    m_oReplay.f_States().f_Add(std::move(l_oS));
}

// ---- the check (--replay-check): at each of the record's states the game's own state is made and compared
namespace {
// what may differ without the game going another way: the stamina's clock (the wall clock's time), the play time, a climb's
// start (the wall clock's)
const std::vector<std::string> g_vStateCheckIgnore = {toms::state_key::g_pszStamina, toms::state_key::g_pszPlaySec, toms::state_key::g_pszStart};
}  // namespace

void cGame::f_StateCheckAt() {
    const toms::sRecState* l_pS = m_oReplay.f_States().f_At(m_iAutoUpdate);
    if (!l_pS) return;
    m_iStateChecks++;
    const std::vector<std::string> l_vD = toms::cRunStates::f_Diff(l_pS->m_jState, f_StateCapture(), g_vStateCheckIgnore);
    if (l_vD.empty()) return;
    std::string l_strWhy = "the state at " + f_Clock(l_pS->m_iGameMs) + " differs (record / game):";
    for (const std::string& l_strD : l_vD) l_strWhy += "\n    " + l_strD;
    std::fprintf(stderr, "[replay] %s\n", l_strWhy.c_str());
    m_vStateCheckFails.push_back(l_strWhy);
}

void cGame::f_ReplayCheckStart(bool l_bFromEachState) {
    m_bStateChecking = true;
    m_iStateChecks = 0;
    m_vStateCheckFails.clear();
    m_bStateCheckEach = l_bFromEachState && m_oReplay.f_States().f_Count() > 0;
    m_nStateCheckAt = 0;
    m_oReplay.f_SetPaused(false);
    if (l_bFromEachState && !m_bStateCheckEach) std::fprintf(stderr, "[replay] the record has no saved states: checked from its start\n");
    if (m_bStateCheckEach) f_StateCheckFrom(0);
    else m_oReplay.f_SeekTo(m_oReplay.f_Updates(), false);   // the long way: the whole record from its start
}

void cGame::f_StateCheckFrom(size_t l_nI) {
    const toms::sRecState& l_oS = m_oReplay.f_States().f_All()[l_nI];
    std::fprintf(stderr, "[replay] from the state at %s (%zu of %zu)\n", f_Clock(l_oS.m_iGameMs).c_str(), l_nI + 1, m_oReplay.f_States().f_Count());
    if (!f_StateRestore(l_oS)) m_vStateCheckFails.push_back("the state at " + f_Clock(l_oS.m_iGameMs) + " could not be restored");
    m_oReplay.f_SetPaused(false);
    m_oReplay.f_SeekTo(m_oReplay.f_Updates(), false);
}

bool cGame::f_ReplayCheckStep() {
    const bool l_bPassDone = !m_oReplay.f_Active() || m_oReplay.f_Diverged() || (!m_oReplay.f_Seeking() && m_oReplay.f_Update() >= m_oReplay.f_Updates());
    if (!l_bPassDone) return false;
    if (!m_bStateCheckEach) return true;
    const toms::sRecState& l_oS = m_oReplay.f_States().f_All()[m_nStateCheckAt];
    if (m_oReplay.f_Diverged()) m_vStateCheckFails.push_back("from the state at " + f_Clock(l_oS.m_iGameMs) + ": " + m_oReplay.f_DivergedWhy());
    std::fprintf(stderr, "[replay] from the state at %s: %s\n", f_Clock(l_oS.m_iGameMs).c_str(),
                 m_oReplay.f_Diverged() ? ("another way: " + m_oReplay.f_DivergedWhy()).c_str() : "the same way to the end");
    if (++m_nStateCheckAt >= m_oReplay.f_States().f_Count()) return true;
    f_StateCheckFrom(m_nStateCheckAt);
    return false;
}

std::string cGame::f_ReplayCheckResult() const {
    std::string l_strWhy;
    if (!m_bStateCheckEach && m_oReplay.f_Diverged()) l_strWhy = m_oReplay.f_DivergedWhy();
    for (const std::string& l_strF : m_vStateCheckFails) l_strWhy += (l_strWhy.empty() ? "" : "\n") + l_strF;
    std::fprintf(stderr, "[replay] %d saved state(s) compared, %zu problem(s)\n", m_iStateChecks, m_vStateCheckFails.size());
    return l_strWhy;
}
