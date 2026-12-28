// game_dungeon.cpp -- the dungeon tower and the debug page's random maze as the game sees them (docs/gameplay/38_DUNGEON_TOWER.md):
// the mazes come from their own objects (systems/dungeon: cDungeonRun, cMazeLab); here their floors are written to the
// save folder's cache and loaded like any other, and what the hero had before a test maze is put back.
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_names.h"
#include "game_internal.h"
#include "game_art.h"
#include "game_ui_system.h"
#include "walk_view3d.h"
#include "floor_rules.h"
#include "hero_progress.h"
#include "maze_visit.h"
#include "story_system.h"

#include <algorithm>
#include <cstdio>
#include <fstream>

using namespace toms::game_detail;

namespace {
// A made floor as a file: loaded, downloaded for and drawn as any other
bool f_WriteStage(const std::string& l_strPath, const nlohmann::json& l_jStage) {
    std::ofstream l_oOut(l_strPath, std::ios::binary);
    l_oOut << l_jStage.dump(1);
    if (!l_oOut) std::fprintf(stderr, "[maze] cannot write %s\n", l_strPath.c_str());
    return (bool)l_oOut;
}
}  // namespace

void cGame::f_SetUpDungeon() {
    m_oDungeon.f_SetOnMonsters([this](int l_iFloor) { return f_MazeMonsters(l_iFloor); });
    // the random maze (docs/gameplay/38_DUNGEON_TOWER.md, D1)
    m_oMazeLab.f_Load(f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataDungeon)));
    m_oGameplayDebug.f_SetOnExtraRows([this]() { m_oMazeLab.f_DrawControls(m_oSt.m_bTest, m_oFloors.size()); });
    m_oMazeLab.f_SetOnMonsters([this](int l_iFloor) { return f_MazeMonsters(l_iFloor); });
    m_oMazeLab.f_SetOnWalk([this](const nlohmann::json& l_jStage) { f_WalkMaze(l_jStage); });
    m_oMazeLab.f_SetOnLeave([this]() { if (m_spMazeVisit) f_LoadStage(m_spMazeVisit->m_strFloor); });
    m_oMazeLab.f_SetOnSave([this](const nlohmann::json& l_jStage) {   // a maze to keep, then to edit by hand (docs/gameplay/38 §5b)
        const std::string l_strId = l_jStage.value(toms::field::g_pszId, std::string());
        const std::string l_strPath = m_oArt.f_PathFor(toms::pattern::g_pszStage, l_strId);
        return f_WriteStage(l_strPath, l_jStage) ? "Saved: " + l_strPath : "Not saved: cannot write " + l_strPath;
    });
}

// A floor of the climb begun, as a file: made when he first goes there, then always the same
std::string cGame::f_DungeonStageFile(const std::string& l_strId) const {
    const std::string l_strDir = toms::f_DefaultSaveDir() + "/cache", l_strPath = l_strDir + "/" + l_strId + ".stage.json";
    const nlohmann::json* const l_pStage = m_oDungeon.f_Stage(l_strId);
    toms::f_EnsureSaveDir(l_strDir);
    if (l_pStage) f_WriteStage(l_strPath, *l_pStage);
    return l_strPath;
}

// The plain monsters of a floor of the tower (1..; 0: the floor he came from), for a maze's packs: no boss, no big one, none
// that runs away with a treasure.
std::vector<std::string> cGame::f_MazeMonsters(int l_iFloor) {
    const std::string l_strFloor = l_iFloor >= 1 && l_iFloor <= m_oFloors.size() ? m_oFloors.f_At(l_iFloor).m_strId : m_spMazeVisit ? m_spMazeVisit->m_strFloor : m_strCurStage;
    std::vector<std::string> l_vOut;
    for (const sEntity& l_oE : f_ParseStage(f_StagePathFor(l_strFloor), m_oLocale).m_vEntities) {
        if (l_oE.m_strKind.rfind(toms::key_prefix::g_pszMonster, 0) != 0 || !m_oFloorRules.f_BehaviorOf(l_oE).empty() || m_oFloorRules.f_IsGauntletBoss(l_oE.m_strId)) continue;
        const auto l_itF = m_oData.m_mapTypeFootprints.find(l_oE.m_strKind);
        if (l_itF != m_oData.m_mapTypeFootprints.end() && l_itF->second.m_oFp.f_Big()) continue;
        sEnemyInst l_oEn;
        if (!m_oFloorRules.f_EnemyFromData(l_oE.m_strId, nlohmann::json::object(), l_oEn) || l_oEn.m_bBoss) continue;
        if (std::find(l_vOut.begin(), l_vOut.end(), l_oE.m_strId) == l_vOut.end()) l_vOut.push_back(l_oE.m_strId);
    }
    const toms::sFloorInfo* const l_pF = m_oFloors.f_Find(l_strFloor);   // a floor with only its boss: the one below
    return l_vOut.empty() && l_pF && l_pF->m_iSeq > 1 ? f_MazeMonsters(l_pF->m_iSeq - 1) : l_vOut;
}

// The maze is written as a stage file and loaded like any other. Both its stairs lead back to the floor the hero came from.
void cGame::f_WalkMaze(const nlohmann::json& l_jStage) {
    if (!m_oSt.m_bTest) {
        f_FlushSave();   // the run as it is; nothing is saved while he walks the maze
        m_spMazeVisit = std::make_shared<toms::sMazeVisit>(toms::sMazeVisit{m_strCurStage, m_oPl.m_iX, m_oPl.m_iY, m_oUi.f_RunSaveFromState(), m_oMeta, m_oTower});
        m_oSave.m_bTestVisit = true;
        m_oTower.m_oClimb = sClimb{};   // its fights are no climb's: they cost no stamina, and a loss starts the maze again
    }
    m_oPl.m_iHp = m_oProgress.f_EffectiveMaxHp();   // each maze from full HP
    nlohmann::json l_jS = l_jStage;
    if (m_spMazeVisit) l_jS[toms::field::g_pszConnect] = {{toms::field::g_pszUp, m_spMazeVisit->m_strFloor}, {toms::field::g_pszDown, m_spMazeVisit->m_strFloor}};
    const std::string l_strMine = std::string(toms::cMazeLab::m_pszStageId) + "|";   // the last maze's beaten monsters are not this one's
    for (auto l_it = m_mapEntityStatus.begin(); l_it != m_mapEntityStatus.end();) l_it = l_it->first.rfind(l_strMine, 0) == 0 ? m_mapEntityStatus.erase(l_it) : std::next(l_it);
    const std::string l_strDir = toms::f_DefaultSaveDir() + "/cache", l_strPath = l_strDir + "/" + toms::maze::g_pszTestFile;
    toms::f_EnsureSaveDir(l_strDir);
    if (f_WriteStage(l_strPath, l_jS)) f_LoadStage(l_strPath);
}

void cGame::f_ArriveOnFloor() {
    if (m_spMazeVisit && !m_oSt.m_bTest) {   // out of the test maze: the run as it was before, on the tile he left (unless another run was loaded)
        const std::shared_ptr<toms::sMazeVisit> l_spV = std::move(m_spMazeVisit);
        if (m_oSave.m_bTestVisit) {
            m_oUi.f_ApplyLoadedRun(l_spV->m_oMeta, l_spV->m_oRun, m_oSave.m_iActiveSlot, m_oSave.m_iPlayTimeSec, false);
            m_oTower = l_spV->m_oTower;
            if (m_strCurStage == l_spV->m_strFloor) { m_oPl.m_iX = l_spV->m_iX; m_oPl.m_iY = l_spV->m_iY; }
            m_oTravel.m_fChapterCardMs = 0.0f;   // (he has not just come to this chapter)
        }
    }
    if (const toms::sDungeonFloor* const l_pF = m_oDungeon.f_Has(m_oSt.m_strId) ? m_oDungeon.f_Floor(m_oSt.m_strId) : nullptr) {   // a floor of the dungeon tower
        m_oDungeon.f_Reached(m_oSt.m_strId);
        m_oTower.m_oClimb.m_bChallenge = true;   // its monsters' strength is this floor's
        m_oTower.m_oClimb.m_fHpX = l_pF->m_fHpX; m_oTower.m_oClimb.m_fAtkX = l_pF->m_fAtkX; m_oTower.m_oClimb.m_fGoldX = l_pF->m_fGoldX;
    }
    if (m_oSt.m_iDungeon > 0) {                  // the HUD's "n/total"
        m_oSt.m_iIndex = m_oSt.m_iDungeon;
        const std::vector<std::string>& l_vClimb = m_oTower.m_oClimb.m_vFloors;   // a chapter with its own floors: this one's place among them
        if (const auto l_itF = std::find(l_vClimb.begin(), l_vClimb.end(), m_oSt.m_strId); !m_oDungeon.f_Has(m_oSt.m_strId) && l_itF != l_vClimb.end()) m_oSt.m_iIndex = (int)(l_itF - l_vClimb.begin()) + 1;
        m_iTotalStages = m_oDungeon.f_Has(m_oSt.m_strId) ? m_oDungeon.f_Floors() : std::max(1, (int)m_oTower.m_oClimb.m_vFloors.size());
    }
    // a test maze starts unseen each time, and leaves nothing in the run
    for (auto* l_pMap : {&m_mapFogSeen, &m_mapWalked}) l_pMap->erase(toms::cMazeLab::m_pszStageId);
    for (auto* l_pMap : {&m_mapFogSeenWidth, &m_mapWalkedWidth}) l_pMap->erase(toms::cMazeLab::m_pszStageId);
    m_oFloorRules.f_NoteStairReached(toms::cMazeLab::m_pszStageId, false);
    m_oWalk.m_strFogFloor.clear();
    m_oWalkView.f_ApplyView();
    if (m_oTower.m_oClimb.m_bOn) m_oStory.f_FireFloorEntered(m_oSt.m_strId);
}
