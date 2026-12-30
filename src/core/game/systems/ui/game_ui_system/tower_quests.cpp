// tower_quests.cpp -- the board's tabs of the towers (docs/gameplay/50 §5), part of cGameUi (game_ui_system.h): each story's
// chapters, and what the Events tab lists of it (event_log.cpp).
#include "game_ui_system.h"

#include "game_content.h"
#include "localization.h"
#include "menu_rows.h"
#include "story_system.h"
#include "text_keys.h"
#include "tower_run.h"
#include "town_work.h"

#include <json.hpp>

#include <string>
#include <vector>

std::vector<toms::sWorkTower> toms::cGameUi::f_TowerQuests() const {
    std::vector<sWorkTower> l_vOut;
    const std::vector<sTowerStory>& l_vStories = m_oData.m_oTowerRules.m_vStories;
    const std::vector<sLogEntry> l_vLog = f_EventLog(true);
    auto l_fnStoryOf = [&](const std::string& l_strEvent) -> size_t {   // by its folder; else the first story's
        const auto l_itD = m_oData.m_mapEventDefs.find(l_strEvent);
        if (l_itD != m_oData.m_mapEventDefs.end())
            for (size_t l_nS = 0; l_nS < l_vStories.size(); l_nS++)
                for (const std::string& l_strF : l_vStories[l_nS].m_vEventFolders) if (l_itD->second.m_strFolder.rfind(l_strF, 0) == 0) return l_nS;
        return 0;
    };
    for (size_t l_nS = 0; l_nS < l_vStories.size(); l_nS++) {
        sWorkTower l_oT;
        l_oT.m_strTitle = m_oLocale.f_Tr(l_vStories[l_nS].m_strTitle);
        for (const sTowerChapter& l_oC : l_vStories[l_nS].m_vChapters) {
            const bool l_bCleared = m_oStory.f_ChapterCleared(l_oC.m_strId), l_bOpen = m_oStory.f_ChapterOpen(l_oC);
            sWorkTowerRow l_oR;
            l_oR.m_strSection = m_oLocale.f_Tr(WORK_TEXT::g_pszSectionChapters);
            l_oR.m_strTitle = m_oStory.f_ChapterName(l_oC);
            l_oR.m_strState = m_oLocale.f_Tr(l_bCleared ? WORK_TEXT::g_pszStateCleared : l_bOpen ? WORK_TEXT::g_pszStateOpen : WORK_TEXT::g_pszStateLocked);
            l_oR.m_bDone = l_bCleared;
            for (const sLogEntry& l_oE : l_vLog) if (l_oE.m_iKind == 0 && l_oE.m_strId == l_oC.m_strId) l_oR.m_strDesc = l_oE.m_strDesc;
            l_oT.m_vRows.push_back(std::move(l_oR));
            if (!l_bCleared && !l_bOpen) break;   // the next one shut is enough to look forward to
        }
        for (const int l_iKind : {1, 2})   // the missions taken (the first story's), the events met
            for (const sLogEntry& l_oE : l_vLog) {
                if (l_oE.m_iKind != l_iKind || (l_iKind == 1 ? 0 : l_fnStoryOf(l_oE.m_strId)) != l_nS) continue;
                l_oT.m_vRows.push_back({m_oLocale.f_Tr(l_iKind == 1 ? WORK_TEXT::g_pszSectionMissions : WORK_TEXT::g_pszSectionEvents), l_oE.m_strTitle, l_oE.m_strDesc,
                                        m_oLocale.f_Tr(l_oE.m_bDone ? WORK_TEXT::g_pszStateDone : WORK_TEXT::g_pszStateTaken), l_oE.m_bDone});
            }
        l_vOut.push_back(std::move(l_oT));
    }
    return l_vOut;
}
