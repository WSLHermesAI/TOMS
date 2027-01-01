// story_system_tower.cpp -- game_tower.cpp's code, part of cStorySystem (see story_system.h).
#include "story_system.h"

#include "Audio.h"
#include "battle_signals.h"
#include "battle_state.h"
#include "battle_system.h"
#include "battle_tuning.h"
#include "dialogue_state.h"
#include "dungeon_run.h"
#include "stage.h"
#include "walk_state.h"
#include "equipment_system.h"
#include "event_bus.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "work_names.h"
#include "game_art.h"
#include "game_content.h"
#include "game_events.h"
#include "game_helpers.h"
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "hero_progress.h"
#include "item_book.h"
#include "localization.h"
#include "menu_state.h"
#include "monster_level.h"
#include "owned_gear.h"
#include "player.h"
#include "player_stats.h"
#include "res_keys.h"
#include "run_state.h"
#include "save_slots.h"
#include "save_state.h"
#include "story_signals.h"
#include "text_keys.h"   // toms::<GROUP>_TEXT: every line of text by its key
#include "tower_run.h"
#include "tower_state.h"
#include "ui_state.h"
#include "weapon_levels.h"
#include "weapon_play.h"
#include "weapon_upgrade.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <vector>

using namespace toms::game_detail;

namespace {
long long f_WallSeconds() { return (long long)std::time(nullptr); }
}  // namespace

// ---- the main screen, drawn ----

void toms::cStorySystem::f_LoadTowerRules() {
    m_oData.m_oTowerRules = toms::f_TowerRunFromJson(f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataTowerRun)));
    m_oDungeon.f_Load(f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataDungeon)));
    m_oData.m_mapChapterFloors.clear();
    for (const toms::sTowerStory& l_oSt : m_oData.m_oTowerRules.m_vStories)
        for (const toms::sTowerChapter& l_oC : l_oSt.m_vChapters) {
            if (m_oData.m_mapChapterFloors.count(l_oC.m_strFloorsOf)) continue;
            if (l_oC.m_iFromFloor > 0 || !l_oC.m_vFloors.empty()) {   // the dungeon tower's: no chapter file
                m_oData.m_mapChapterFloors[l_oC.m_strFloorsOf] = l_oC.m_iFromFloor > 0 ? m_oDungeon.f_Ids(l_oC.m_iFromFloor) : l_oC.m_vFloors;
                continue;
            }
            const nlohmann::json l_jCh = f_ReadJsonFile(m_oArt.f_PathFor(toms::pattern::g_pszChapter, l_oC.m_strFloorsOf));
            std::vector<std::string> l_vF;
            for (const auto& l_jF : l_jCh.value(toms::field::g_pszFloors, nlohmann::json::array())) if (l_jF.is_string()) l_vF.push_back(l_jF.get<std::string>());
            m_oData.m_mapChapterFloors[l_oC.m_strFloorsOf] = l_vF;
            m_oData.m_mapChapterTitle[l_oC.m_strFloorsOf] = l_jCh.value(toms::field::g_pszTitle, std::string());
        }
    m_oTower.m_oStamina = toms::f_StaminaFromJson(f_ReadJsonFile(f_StaminaPath()), m_oData.m_oTowerRules.m_oStamina);
    if (m_oTower.m_oStamina.f_Catch(m_oData.m_oTowerRules.m_oStamina, f_WallSeconds())) f_SaveStamina();   // the time the game was closed
}

std::string toms::cStorySystem::f_StaminaPath() const { return toms::f_DefaultSaveDir() + "/stamina.json"; }

void toms::cStorySystem::f_SaveStamina() {
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    std::ofstream l_oOut(f_StaminaPath(), std::ios::binary);
    if (l_oOut) l_oOut << toms::f_StaminaToJson(m_oTower.m_oStamina).dump(2) << "\n";
}

toms::cStorySystem::cStorySystem(const sData& l_oD) : sStorySystemData(l_oD), m_oClimbStart(l_oD.m_oData.m_oTowerRules, l_oD.m_oRun) {}

// Every frame (a look once a second): the timer's point when its time comes, then the next timer; none when full.
void toms::cStorySystem::f_StepStamina(int l_iDtMs) {
    m_oTower.m_iStaminaLookMs += l_iDtMs;
    if (m_oTower.m_iStaminaLookMs < 1000) return;
    m_oTower.m_iStaminaLookMs = 0;
    if (m_oTower.m_oStamina.f_Catch(m_oData.m_oTowerRules.m_oStamina, f_WallSeconds())) f_SaveStamina();
    if (m_oTower.m_bNoStamina && m_oTower.m_oStamina.m_iNow >= m_oData.m_oTowerRules.m_oStamina.m_iPerFight) m_oTower.m_bNoStamina = false;   // it came back while waiting
}

// A fight starts on the map: during a climb it costs stamina. False: not enough (the box says when the next point comes).
bool toms::cStorySystem::f_PayFight() {
    if (!m_oTower.m_oClimb.m_bOn) return true;
    const int l_iCost = m_oDungeon.f_Has(m_oSt.m_strId) ? m_oDungeon.f_Stamina() : m_oData.m_oTowerRules.m_oStamina.m_iPerFight;
    if (m_oTower.m_oStamina.f_Spend(m_oData.m_oTowerRules.m_oStamina, f_WallSeconds(), l_iCost)) { f_SaveStamina(); return true; }
    m_oTower.m_bNoStamina = true;
    m_oAudio.f_Play(toms::key::g_pszSfxDeny);
    return false;
}

std::vector<std::string> toms::cStorySystem::f_ChapterFloors(const std::string& l_strOf) const {
    const auto l_it = m_oData.m_mapChapterFloors.find(l_strOf);
    return l_it == m_oData.m_mapChapterFloors.end() ? std::vector<std::string>{} : l_it->second;
}

bool toms::cStorySystem::f_ChapterCleared(const std::string& l_strId) const { return m_oRun.f_Flag(std::string(toms::key_prefix::g_pszTowerCleared) + l_strId); }

bool toms::cStorySystem::f_ChapterOpen(const toms::sTowerChapter& l_oC) const {
    if (f_ChapterFloors(l_oC.m_strFloorsOf).empty()) return false;
    if (l_oC.m_strAfter.empty() || f_ChapterCleared(l_oC.m_strAfter)) return true;
    const toms::sTowerStory* l_pSt = nullptr;
    return m_oTower.m_bDeveloper && toms::f_FindChapter(m_oData.m_oTowerRules, l_oC.m_strId, &l_pSt) && l_pSt->m_bDeveloperOpen;   // (Q313)
}

std::string toms::cStorySystem::f_ChapterName(const toms::sTowerChapter& l_oC) const {
    if (!l_oC.m_strTitle.empty()) return m_oLocale.f_Tr(l_oC.m_strTitle);
    const auto l_it = m_oData.m_mapChapterTitle.find(l_oC.m_strFloorsOf);
    return l_it == m_oData.m_mapChapterTitle.end() || l_it->second.empty() ? l_oC.m_strId : m_oLocale.f_Tr(l_it->second);
}

void toms::cStorySystem::f_StartClimb(const std::string& l_strChapter, unsigned l_uSeed, bool l_bHigh) {
    const toms::sTowerStory* l_pSt = nullptr;
    const toms::sTowerChapter* l_pC = toms::f_FindChapter(m_oData.m_oTowerRules, l_strChapter, &l_pSt);
    if (!l_pC || !f_ChapterOpen(*l_pC)) { m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }
    const std::vector<std::string> l_vFloors = f_ChapterFloors(l_pC->m_strFloorsOf);
    if (l_pC->m_iFromFloor > 0) f_BeginDungeon(l_pC->m_iFromFloor, l_uSeed);
    m_oTower.m_oClimb = sClimb{};
    const std::string l_strHigh = l_bHigh ? f_ClimbChoice(*l_pC).m_strHigh : std::string(), l_strFrom = l_strHigh.empty() ? l_vFloors.front() : l_strHigh;
    m_oTower.m_oClimb.m_bHigh = !l_strHigh.empty();
    m_oRun.f_SetFlag(toms::run_flag::g_pszTownRest, false);   // home again, somebody in the town may ask for something (docs/gameplay/40 §6)
    m_oRun.f_SetVar(toms::run_flag::g_pszWorkPaid, 0);   // ... and the jobs are paid again (docs/gameplay/50 §3)
    m_oTower.m_oClimb.m_bOn = true;
    m_oTower.m_oClimb.m_strChapter = l_pC->m_strId;
    m_oTower.m_oClimb.m_vFloors = l_vFloors;
    m_oTower.m_oClimb.m_bChallenge = l_pSt && l_pSt->m_bChallenge;
    m_oTower.m_oClimb.m_fHpX = l_pC->m_fHpX; m_oTower.m_oClimb.m_fAtkX = l_pC->m_fAtkX; m_oTower.m_oClimb.m_fGoldX = l_pC->m_fGoldX;
    m_oTower.m_oClimb.m_fDefX = l_pC->m_fDefX; m_oTower.m_oClimb.m_fExpX = l_pC->m_fExpX;
    if (l_pC->m_iLevel > 0) {   // its monsters follow a strong hero, for this whole climb (docs/gameplay/49 §6.2)
        const toms::sLevelUpRule& l_oUp = m_oStats.f_LevelUp();
        sClimb& l_oC = m_oTower.m_oClimb;
        l_oC.m_iMonsterLv = toms::f_MonsterLevel(l_pC->m_iLevel, m_oPl.m_iLv, m_oData.m_oTowerRules.m_fMonsterFollow, l_oUp.m_iMaxLevel);
        const toms::sMonsterGrowth l_oG = toms::f_MonsterGrowth(l_oUp.m_vTable, {l_pC->m_iFromLevel, l_pC->m_iLevel, l_oC.m_iMonsterLv, m_oPl.m_iLv, m_oData.m_oTowerRules.m_fMonsterFollow});
        l_oC.m_fHpX *= l_oG.m_fHpX; l_oC.m_fAtkX *= l_oG.m_fAtkX; l_oC.m_fDefX *= l_oG.m_fDefX; l_oC.m_fExpX *= l_oG.m_fExpX;
    }
    m_oTower.m_oClimb.m_iGold0 = m_oPl.m_iGold;
    m_oTower.m_oClimb.m_iCrystals0 = m_oPl.m_iCrystals;
    m_oTower.m_oClimb.m_llStart = f_WallSeconds();
    m_oTower.m_oTally = sTally{};
    m_oTower.m_bNoStamina = false;
    m_oBus.f_Publish(sMainScreenAsked{false});
    m_oPl.m_iHp = m_oProgress.f_EffectiveMaxHp();   // a climb starts with full HP
    m_oBus.f_Publish(sFloorAsked{l_strFrom, !l_strHigh.empty()});   // (higher up: at the stairs he came by)
    f_FloorReached(l_strFrom);
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    // the tutorial is chapter 1 (the owner, 2026-11-28): the start story (the morning, the weapon master's trial) on the story's
    // first chapter's first climb of a real game (a scenario has no slot)
    if (l_pSt && !l_pSt->m_bChallenge && l_pC->m_iLevel == 0 && l_pC->m_iFromFloor == 0 && l_pC->m_vFloors.empty() && !l_pSt->m_vChapters.empty() && l_pSt->m_vChapters.front().m_strId == l_pC->m_strId &&
        !m_bSkipStartStory && m_oSave.m_iActiveSlot > 0 && !m_oRun.f_Flag(toms::key_prefix::g_pszTowerPrologue)) {
        m_oRun.f_SetFlag(toms::key_prefix::g_pszTowerPrologue);
        f_StartWeaponTrial();
    }
    m_oBus.f_Publish(toms::sProgressChanged{});
    m_oBus.f_Publish(sSaveAsked{});
}

// Where a climb of this chapter may start (climb_start.h); the dungeon tower has its own starts, above each boss beaten
toms::sClimbChoice toms::cStorySystem::f_ClimbChoice(const toms::sTowerChapter& l_oC) const {
    if (l_oC.m_iFromFloor > 0) return {};
    const bool l_bOwnFloors = l_oC.m_strFloorsOf == l_oC.m_strId;   // (a challenge climbs a story chapter's floors: walked on is not climbed)
    return m_oClimbStart.f_Choice(l_oC.m_strId, f_ChapterFloors(l_oC.m_strFloorsOf), f_ChapterCleared(l_oC.m_strId),
                                    [&](const std::string& l_strF) { return l_bOwnFloors && m_mapFogSeen.count(l_strF) > 0; });
}

void toms::cStorySystem::f_FloorReached(const std::string& l_strFloor) {
    sClimb& l_oC = m_oTower.m_oClimb;
    if (!l_oC.m_bOn) return;
    l_oC.m_setFloors.insert(l_strFloor);
    if (!m_oDungeon.f_Has(l_strFloor)) m_oClimbStart.f_Reached(l_oC.m_strChapter, l_oC.m_vFloors, l_strFloor);
}

// The dungeon tower climbed again: every maze is new, so what was beaten, taken, opened or seen in the last ones is gone.
void toms::cStorySystem::f_BeginDungeon(int l_iFrom, unsigned l_uSeed) {
    m_oDungeon.f_Begin(l_iFrom, l_uSeed ? l_uSeed : (unsigned)std::random_device{}());
    const auto l_fnForget = [](auto& l_mapOf) {
        for (auto l_it = l_mapOf.begin(); l_it != l_mapOf.end();)
            l_it = toms::cDungeonRun::f_FloorOf(l_it->first.substr(0, l_it->first.find('|'))) > 0 ? l_mapOf.erase(l_it) : std::next(l_it);
    };
    l_fnForget(m_mapEntityStatus);
    l_fnForget(m_mapFogSeen);
    l_fnForget(m_mapFogSeenWidth);
    l_fnForget(m_mapWalked);
    l_fnForget(m_mapWalkedWidth);
    m_oWalk.m_strFogFloor.clear();
    const std::string l_strKey = f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataDungeon)).value(toms::field::g_pszTreasureRoom, nlohmann::json::object()).value(toms::field::g_pszKey, std::string());
    m_oPl.m_vInv.erase(std::remove(m_oPl.m_vInv.begin(), m_oPl.m_vInv.end(), l_strKey), m_oPl.m_vInv.end());   // a key left over opens nothing now
}

// The tally's numbers: the climb's stats, its score and rank.
void toms::cStorySystem::f_FillTally(bool l_bCleared) {
    m_oTower.m_oTally = sTally{};
    m_oTower.m_oTally.m_bOpen = true;
    m_oTower.m_oTally.m_bCleared = l_bCleared;
    toms::sClimbStats& l_oS = m_oTower.m_oTally.m_oStats;
    l_oS.m_iFloors = (int)m_oTower.m_oClimb.m_setFloors.size();
    l_oS.m_iMonsters = m_oTower.m_oClimb.m_iMonsters;
    l_oS.m_iBestCombo = m_oTower.m_oClimb.m_iBestCombo;
    l_oS.m_iPerfects = m_oTower.m_oClimb.m_iPerfects;
    l_oS.m_iDamageTaken = m_oTower.m_oClimb.m_iDamage;
    l_oS.m_iSeconds = (int)std::max(0LL, f_WallSeconds() - m_oTower.m_oClimb.m_llStart);
    m_oTower.m_oTally.m_iScore = toms::f_ClimbScore(l_oS, m_oData.m_oTowerRules);
    const toms::sRankRule* l_pRk = toms::f_RankFor(m_oTower.m_oTally.m_iScore, m_oData.m_oTowerRules);
    m_oTower.m_oTally.m_strRank = l_pRk ? l_pRk->m_strRank : std::string();
    m_oTower.m_oTally.m_iGold = std::max(0, m_oPl.m_iGold - m_oTower.m_oClimb.m_iGold0);
    m_oTower.m_oTally.m_iCrystals = std::max(0, m_oPl.m_iCrystals - m_oTower.m_oClimb.m_iCrystals0);
}

void toms::cStorySystem::f_ClimbDied() {
    f_FillTally(false);
    // half of what this climb found is lost (Q134, Q143)
    m_oTower.m_oTally.m_iLostGold = m_oTower.m_oTally.m_iGold - (int)std::lround(m_oTower.m_oTally.m_iGold * m_oData.m_oTowerRules.m_fKeepGoldOnDeath);
    m_oTower.m_oTally.m_iLostCrystals = m_oTower.m_oTally.m_iCrystals - (int)std::lround(m_oTower.m_oTally.m_iCrystals * m_oData.m_oTowerRules.m_fKeepCrystalsOnDeath);
    m_oPl.m_iGold = std::max(0, m_oPl.m_iGold - m_oTower.m_oTally.m_iLostGold);
    m_oPl.m_iCrystals = std::max(0, m_oPl.m_iCrystals - m_oTower.m_oTally.m_iLostCrystals);
    m_oTower.m_oTally.m_iGold -= m_oTower.m_oTally.m_iLostGold;
    m_oTower.m_oTally.m_iCrystals -= m_oTower.m_oTally.m_iLostCrystals;
    m_oPl.m_iHp = m_oProgress.f_EffectiveMaxHp();
    m_oBattleSys.f_BattleEvent(toms::battle_event::g_pszClimbEnd, -1, -1, 0, m_oTower.m_oClimb.m_strChapter);
    m_oBus.f_Publish(toms::sProgressChanged{});
    m_oBus.f_Publish(sSaveAsked{});
}

void toms::cStorySystem::f_ClimbCleared() {
    f_FillTally(true);
    const toms::sTowerChapter* l_pC = toms::f_FindChapter(m_oData.m_oTowerRules, m_oTower.m_oClimb.m_strChapter);
    const toms::sRankRule* l_pRk = toms::f_RankFor(m_oTower.m_oTally.m_iScore, m_oData.m_oTowerRules);
    m_oTower.m_oTally.m_iBonus = (l_pRk ? l_pRk->m_iCrystals : 0) + (l_pC ? l_pC->m_iCrystals : 0);
    m_oPl.m_iCrystals += m_oTower.m_oTally.m_iBonus;
    m_oTower.m_oTally.m_iCrystals += m_oTower.m_oTally.m_iBonus;
    m_oRun.f_SetFlag(std::string(toms::key_prefix::g_pszTowerCleared) + m_oTower.m_oClimb.m_strChapter);
    m_oPl.m_iHp = m_oProgress.f_EffectiveMaxHp();
    m_oBattleSys.f_BattleEvent(toms::battle_event::g_pszClimbEnd, -1, -1, 1, m_oTower.m_oClimb.m_strChapter);
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    m_oBus.f_Publish(toms::sProgressChanged{});
    m_oBus.f_Publish(sSaveAsked{});
}

// The menu's "back to town" (docs/gameplay/30 §5; "give up" until 2026-12-31): the climb ends where it is, everything found kept,
// full HP; the tally (marked so), then the town.
void toms::cStorySystem::f_ClimbGiveUp() {
    if (!m_oTower.m_oClimb.m_bOn) return;
    if (m_oMenuState.m_bInGameMenuOpen) m_oBus.f_Publish(sPlayerMenuCloseAsked{});
    if (m_oDlg.m_bInDialogue) m_oDlg.m_bInDialogue = false;
    f_FillTally(false);
    m_oTower.m_oTally.m_bGaveUp = true;
    m_oPl.m_iHp = m_oProgress.f_EffectiveMaxHp();
    m_oTower.m_bNoStamina = false;
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    m_oBus.f_Publish(toms::sProgressChanged{});
    m_oBus.f_Publish(sSaveAsked{});
}

void toms::cStorySystem::f_TallyContinue() {   // a death: the chapter's first floor again
    const std::string l_strCh = m_oTower.m_oClimb.m_strChapter;
    const bool l_bHigh = m_oTower.m_oClimb.m_bHigh;   // (it began higher up: there again)
    m_oTower.m_oTally = sTally{};
    f_StartClimb(l_strCh, 0, l_bHigh);
}

void toms::cStorySystem::f_TallyHome() {
    const bool l_bTown = m_oTower.m_oTally.m_bGaveUp;
    m_oTower.m_oTally = sTally{};
    m_oTower.m_oClimb = sClimb{};
    m_oTower.m_bNoStamina = false;
    m_oBus.f_Publish(sMainScreenAsked{true, l_bTown});
    m_oBus.f_Publish(sSaveAsked{});
}

// The stairs during a climb: up from the chapter's last floor clears it; never out of the chapter's floors.
bool toms::cStorySystem::f_ClimbStairs(const std::string& l_strTarget, bool l_bIsUp) {
    if (!m_oTower.m_oClimb.m_bOn || m_oTower.m_oClimb.m_vFloors.empty()) return false;
    if (l_bIsUp && m_strCurStage == m_oTower.m_oClimb.m_vFloors.back()) { f_ClimbCleared(); return true; }
    if (std::find(m_oTower.m_oClimb.m_vFloors.begin(), m_oTower.m_oClimb.m_vFloors.end(), l_strTarget) == m_oTower.m_oClimb.m_vFloors.end()) {
        m_vNotifications.push_back({m_oLocale.f_Tr(toms::TOWER_TEXT::g_pszChapterStart), 2500});
        m_oAudio.f_Play(toms::key::g_pszSfxDeny);
        return true;
    }
    return false;
}

void toms::cStorySystem::f_ClimbFightOver(bool l_bWon) {   // its numbers for the tally
    if (!m_oTower.m_oClimb.m_bOn) return;
    if (l_bWon) for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) if (!l_oF.m_bFled) m_oTower.m_oClimb.m_iMonsters++;
    if (l_bWon) f_DungeonBossBeaten();
    m_oTower.m_oClimb.m_iBestCombo = std::max(m_oTower.m_oClimb.m_iBestCombo, m_oCs.m_iBestChain);
    m_oTower.m_oClimb.m_iDamage += m_oCs.m_iDamageTaken;
}

// The boss of a floor of the dungeon tower beaten: the way up is open, and the next climb may start above it (docs/gameplay/38 §5)
void toms::cStorySystem::f_DungeonBossBeaten() {
    const toms::sDungeonFloor* const l_pF = m_oDungeon.f_Has(m_oSt.m_strId) ? m_oDungeon.f_Floor(m_oSt.m_strId) : nullptr;
    if (!l_pF || l_pF->m_strBoss.empty()) return;
    if (std::none_of(m_oCs.m_vFoes.begin(), m_oCs.m_vFoes.end(), [&](const sCombatState::sFoe& l_oF) { return l_oF.m_oEnemy.m_strId == l_pF->m_strBoss; })) return;
    const int l_iFloor = m_oSt.m_iDungeon;
    const std::string l_strFlag = std::string(toms::key_prefix::g_pszTowerCleared) + toms::key_prefix::g_pszDungeonBoss + (l_iFloor < 10 ? "0" : "") + std::to_string(l_iFloor);
    const bool l_bFirst = !m_oRun.f_Flag(l_strFlag), l_bLast = l_iFloor >= m_oDungeon.f_Floors();
    m_oRun.f_SetFlag(l_strFlag);
    std::string l_strText = f_TrParam(m_oLocale.f_Tr(l_bLast ? toms::TOWER_TEXT::g_pszDungeonBossLast : toms::TOWER_TEXT::g_pszDungeonBoss), toms::field::g_pszN, std::to_string(l_iFloor));
    if (l_bFirst && !l_bLast) l_strText += "\n" + f_TrParam(m_oLocale.f_Tr(toms::TOWER_TEXT::g_pszDungeonFrom), toms::field::g_pszN, std::to_string(l_iFloor + 1));
    m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszProgressTitle), l_strText});
}

bool toms::cStorySystem::f_SmithOpen() const { return m_oRun.f_Flag(toms::flag::g_pszSmithHome); }

std::vector<std::string> toms::cStorySystem::f_SmithWeapons() const {   // the weapon worn first, then the others owned
    std::vector<std::string> l_vOut;
    const std::string l_strWorn = m_oGear.f_WeaponKey();
    if (m_oData.m_mapEquipmentDefs.count(l_strWorn)) l_vOut.push_back(l_strWorn);
    for (const std::string& l_strId : m_oGear.f_Owned()) {
        const auto l_itE = m_oData.m_mapEquipmentDefs.find(l_strId);
        if (l_itE == m_oData.m_mapEquipmentDefs.end() || l_itE->second.m_eSlot != toms::eEquipmentSlot::Weapon) continue;
        if (std::find(l_vOut.begin(), l_vOut.end(), l_strId) == l_vOut.end()) l_vOut.push_back(l_strId);
    }
    return l_vOut;
}

std::string toms::cStorySystem::f_WeaponDisplayName(const std::string& l_strKey) const {
    return m_oData.m_mapEquipmentDefs.count(l_strKey) ? m_oItems.f_Name(l_strKey, m_oLocale) : m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszUnarmed);
}

// Raises the weapon one level: it must be ready (its EXP), and the gold and its family's materials are paid.
void toms::cStorySystem::f_UpgradeWeapon(const std::string& l_strKey) {
    const toms::cLocale& l_oL = m_oLocale;
    auto l_fnSay = [&](const std::string& l_strText) { m_vNotifications.push_back({l_strText, 2500}); };
    if (!f_SmithOpen()) { l_fnSay(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithLocked)); m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }
    const toms::sWeaponPlay& l_oWp = m_oTuning.m_oWeaponPlay.f_Get(l_strKey);
    const int l_iLv = m_oWeaponLevels.f_Level(l_strKey);
    if (toms::f_ExpToNextLevel(l_oWp, l_iLv) <= 0) { m_oAudio.f_Play(toms::key::g_pszSfxDeny); return; }   // the top level
    if (!m_oWeaponLevels.f_Ready(l_strKey, m_oTuning.m_oWeaponPlay.f_Get(l_strKey))) {
        const auto l_itE = m_oWeaponLevels.f_Exp().find(l_strKey);
        const int l_iDone = (l_itE == m_oWeaponLevels.f_Exp().end() ? 0 : l_itE->second) - toms::f_WeaponExpForLevel(l_oWp, l_iLv);
        l_fnSay(f_TrParam(f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithNeedExp), toms::field::g_pszN, std::to_string(std::max(0, l_iDone))),
                          toms::field::g_pszM, std::to_string(toms::f_ExpToNextLevel(l_oWp, l_iLv))));
        m_oAudio.f_Play(toms::key::g_pszSfxDeny);
        return;
    }
    const toms::sUpgradeCost l_oC = toms::f_UpgradeCost(m_oData.m_oUpgrade, l_strKey, l_iLv + 1);
    const toms::sUpgradeShort l_oS = toms::f_UpgradeShort(l_oC, m_oPl.m_iGold, m_oPl.m_vInv);
    if (l_oS.m_iGold > 0) {
        l_fnSay(f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithNoGold), toms::field::g_pszN, std::to_string(l_oS.m_iGold)));
        m_oAudio.f_Play(toms::key::g_pszSfxDeny);
        return;
    }
    if (!l_oS.m_vItems.empty()) {
        std::string l_strWhat;
        for (const auto& [l_strId, l_iN] : l_oS.m_vItems) l_strWhat += (l_strWhat.empty() ? "" : ", ") + m_oItems.f_Name(l_strId, m_oLocale) + " x" + std::to_string(l_iN);
        l_fnSay(f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithNoItems), toms::field::g_pszWhat, l_strWhat));
        m_oAudio.f_Play(toms::key::g_pszSfxDeny);
        return;
    }
    toms::f_PayUpgrade(l_oC, m_oPl.m_iGold, m_oPl.m_vInv);
    m_oWeaponLevels.f_Levels()[l_strKey] = l_iLv + 1;
    l_fnSay(f_TrParam(f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithDone), toms::field::g_pszName, f_WeaponDisplayName(l_strKey)), toms::field::g_pszN,
                      std::to_string(l_iLv + 1)));
    m_oAudio.f_Play(toms::key::g_pszSfxGetItem);
    m_oBus.f_Publish(toms::sProgressChanged{});
    m_oBus.f_Publish(sSaveAsked{});
}

std::vector<std::string> toms::cStorySystem::f_VillagePlaces() const {
    std::vector<std::string> l_vIds;
    for (const auto& [l_strId, l_oD] : m_oData.m_mapHubDefs) if (l_oD.m_strUnlockFlag.empty() || m_oRun.f_Flag(l_oD.m_strUnlockFlag)) l_vIds.push_back(l_strId);
    return l_vIds;
}

// The village's places (the main screen's panel 3): their names, what they are
std::vector<toms::sUiTowerRow> toms::cStorySystem::f_VillageRows() const {
    const toms::cLocale& l_oL = m_oLocale;
    std::vector<toms::sUiTowerRow> l_vOut;
    for (const std::string& l_strId : f_VillagePlaces()) {
        const auto l_it = m_oData.m_mapHubDefs.find(l_strId);
        toms::sUiTowerRow l_oR;
        l_oR.m_strLabel = l_oL.f_Field(l_it->second.m_jName);
        l_oR.m_strSub = l_oL.f_Field(l_it->second.m_jDesc);
        l_vOut.push_back(l_oR);
    }
    return l_vOut;
}

// The smith's panel (docs/gameplay/30): each weapon, its next level's cost, or the EXP still missing
std::vector<toms::sUiTowerRow> toms::cStorySystem::f_SmithRows() const {
    const toms::cLocale& l_oL = m_oLocale;
    std::vector<toms::sUiTowerRow> l_vOut;
    for (const std::string& l_strKey : f_SmithWeapons()) {
        const toms::sWeaponPlay& l_oWp = m_oTuning.m_oWeaponPlay.f_Get(l_strKey);
        const int l_iLv = m_oWeaponLevels.f_Level(l_strKey), l_iNeed = toms::f_ExpToNextLevel(l_oWp, l_iLv);
        const std::string l_strName = f_WeaponDisplayName(l_strKey);
        toms::sUiTowerRow l_oR;
        if (l_iNeed <= 0) {
            l_oR.m_strLabel = f_TrParam(f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithMax), toms::field::g_pszName, l_strName), toms::field::g_pszN, std::to_string(l_iLv));
            l_oR.m_bEnabled = false;
            l_vOut.push_back(l_oR);
            continue;
        }
        l_oR.m_strLabel = f_TrParam(f_TrParam(f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithRow), toms::field::g_pszName, l_strName), toms::field::g_pszN,
                                              std::to_string(l_iLv)), toms::field::g_pszM, std::to_string(l_iLv + 1));
        if (!m_oWeaponLevels.f_Ready(l_strKey, m_oTuning.m_oWeaponPlay.f_Get(l_strKey))) {
            const auto l_itE = m_oWeaponLevels.f_Exp().find(l_strKey);
            const int l_iDone = (l_itE == m_oWeaponLevels.f_Exp().end() ? 0 : l_itE->second) - toms::f_WeaponExpForLevel(l_oWp, l_iLv);
            l_oR.m_strSub = f_TrParam(f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithNeedExp), toms::field::g_pszN, std::to_string(std::max(0, l_iDone))),
                                      toms::field::g_pszM, std::to_string(l_iNeed));
            l_oR.m_bEnabled = false;
        } else {
            const toms::sUpgradeCost l_oC = toms::f_UpgradeCost(m_oData.m_oUpgrade, l_strKey, l_iLv + 1);
            l_oR.m_strSub = f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithCost), toms::field::g_pszGold, std::to_string(l_oC.m_iGold));
            for (const auto& [l_strId, l_iN] : l_oC.m_vItems)
                l_oR.m_strSub += "  ·  " + f_TrParam(f_TrParam(f_TrParam(l_oL.f_Tr(toms::TOWER_TEXT::g_pszSmithItem), toms::field::g_pszName, m_oItems.f_Name(l_strId, m_oLocale)),
                                                               toms::field::g_pszN, std::to_string(l_iN)), toms::field::g_pszM, std::to_string(toms::f_CountItem(m_oPl.m_vInv, l_strId)));
            l_oR.m_strState = toms::f_UpgradeShort(l_oC, m_oPl.m_iGold, m_oPl.m_vInv).f_None() ? toms::tower_state::g_pszNext : std::string();
        }
        l_vOut.push_back(l_oR);
    }
    return l_vOut;
}
