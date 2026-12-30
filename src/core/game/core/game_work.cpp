// game_work.cpp -- the game feeds the town's board and jobs (systems/town/town_work.h, docs/gameplay/50) and hands them the input.
#include "game.h"

#include "battle_state.h"
#include "field_keys.h"
#include "game_art.h"
#include "game_helpers.h"
#include "game_ui_system.h"
#include "job_view.h"
#include "overlays.h"
#include "res_keys.h"
#include "story_system.h"
#include "title_screen.h"
#include "tower_run.h"
#include "town_view.h"
#include "town_work.h"

#include <json.hpp>

#include <algorithm>

void cGame::f_SetUpWork() {
    m_oWork.f_Load(toms::game_detail::f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataTownWork)), toms::game_detail::f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataTownBonds)),
                   toms::game_detail::f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataTownPeople)));
    toms::sWorkHooks l_oH;
    l_oH.m_fnCleared = [this](const std::string& l_strC) { return m_oStory.f_ChapterCleared(l_strC); };
    l_oH.m_fnChapterName = [this](const std::string& l_strC) { const toms::sTowerChapter* l_pC = toms::f_FindChapter(m_oData.m_oTowerRules, l_strC); return l_pC ? m_oStory.f_ChapterName(*l_pC) : l_strC; };
    l_oH.m_fnChapters = [this] {
        if (m_oData.m_oTowerRules.m_vStories.empty()) return 0;
        const auto& l_vC = m_oData.m_oTowerRules.m_vStories.front().m_vChapters;
        return (int)std::count_if(l_vC.begin(), l_vC.end(), [this](const toms::sTowerChapter& l_oC) { return m_oStory.f_ChapterCleared(l_oC.m_strId); });
    };
    l_oH.m_fnTowers = [this] { return m_oUi.f_TowerQuests(); };
    l_oH.m_fnPlaceOpen = [this](const std::string& l_strPlace) { const auto l_itP = m_oData.m_mapHubDefs.find(l_strPlace); return l_itP != m_oData.m_mapHubDefs.end() && m_oRun.f_Flag(l_itP->second.m_strUnlockFlag); };
    m_oWork.f_SetHooks(std::move(l_oH));
}

void cGame::f_StepWork(int l_iDtMs) {
    const bool l_bMain = m_oOverlays.f_MainOpen() && !m_oTitle.f_IsOpen();
    if (m_oWorkState.f_On() && !l_bMain) m_oWork.f_Close();   // a climb began, back to the title
    if (!m_oWorkState.f_On()) {
        m_oJobView.f_Close();
        if (!l_bMain) return;
        std::vector<std::string> l_vPlays;
        for (const toms::sTownJob& l_oJ : m_oWork.f_Book().f_Jobs()) l_vPlays.push_back(l_oJ.m_strPlay);
        m_oJobView.f_Ahead(l_vPlays);
        return;
    }
    if (!m_oOverlays.f_NewsOpen()) m_oWork.f_Update(l_iDtMs);
    m_oJobView.f_Update(l_iDtMs, m_oWork.f_Scene(), m_oWork.f_TakeShown());
}

bool cGame::f_WorkOn() const { return m_oWorkState.f_On() && !m_oTitle.f_IsOpen() && !m_oOverlays.f_NewsOpen(); }   // (its news first)
toms::cTownWork& cGame::f_Work() { return m_oWork; }

bool cGame::f_WorkPointer(int l_iPhase, float l_fX, float l_fY) {
    if (!f_WorkOn()) return false;
    const glm::vec2 l_v2At = m_oJobView.f_ToField(l_fX, l_fY);
    m_oWork.f_Pointer(l_iPhase, l_v2At.x, l_v2At.y);
    return true;
}
