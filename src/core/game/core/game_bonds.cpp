// game_bonds.cpp -- the villagers' affinity in the game (systems/town/town_bonds.h, docs/gameplay/51_TOWN_BONDS.md): a step reached plays its scene in
// the town, then gives its reward. A scene left in the middle (the title, the game closed) comes again: nothing is
// marked before its end.
#include "game.h"

#include "actor_cast.h"
#include "cinema_system.h"
#include "event_bus.h"
#include "game_events.h"
#include "localization.h"
#include "overlays.h"
#include "story_system.h"
#include "text_keys.h"
#include "title_screen.h"
#include "town_view.h"
#include "town_work.h"

#include <json.hpp>

void cGame::f_StepBonds(int l_iDtMs) {
    if (m_oBondRun.m_iWho >= 0) {
        if (m_oTitle.f_IsOpen()) m_oBondRun = toms::sBondRun{};
        else if (!m_oCinema.f_On()) f_GiveBond();
        return;
    }
    if ((m_oBondRun.m_iLookMs -= l_iDtMs) > 0) return;
    m_oBondRun.m_iLookMs = 250;
    if (m_oRun.f_HasTrial()) return;   // (a developer's trial of the town: no friendship and no reward from houses that are not real)
    if (!m_oOverlays.f_MainOpen() || m_oTitle.f_IsOpen() || m_oCinema.f_On() || m_oOverlays.f_NewsOpen()) return;
    if (m_oWorkState.m_ePage != toms::eWorkPage::Board && m_oOverlays.f_OverMain()) return;   // (a talk, a shop, a job: after it)
    const toms::sBondStep l_oS = m_oWork.f_Bonds().f_Pending();
    if (l_oS.m_iWho < 0) return;
    m_oBondRun.m_iWho = l_oS.m_iWho;
    m_oBondRun.m_iStep = l_oS.m_iStep;
    m_oTown.f_LookAgain();   // (the house that brought it stands in the scene)
    if (!f_StartScene(m_oWork.f_Bonds().f_Scene(l_oS), std::string())) f_GiveBond();   // (3D switched off: the reward without its scene)
}

void cGame::f_GiveBond() {
    const toms::sBondStep l_oS{m_oBondRun.m_iWho, m_oBondRun.m_iStep};
    m_oBondRun = toms::sBondRun{};
    const toms::sTownBond& l_oB = m_oWork.f_Bonds().f_People()[(size_t)l_oS.m_iWho];
    m_oWork.f_Bonds().f_Given(l_oS);
    // one dialog for all of it: what the reward's actions announce (items: dialogs; numbers: passing lines) joins it
    std::vector<toms::sNotice> l_vBefore;
    l_vBefore.swap(m_oTravel.m_vNotices);
    const size_t l_nLines = m_vNotifications.size();
    if ((size_t)l_oS.m_iStep < l_oB.m_vRewards.size()) m_oStory.f_RunStoryActions(l_oB.m_vRewards[(size_t)l_oS.m_iStep]);
    std::string l_strBody = m_oWork.f_BondText(l_oB);
    for (const toms::sNotice& l_oN : m_oTravel.m_vNotices) l_strBody += "\n" + l_oN.m_strBody;
    for (size_t l_nI = l_nLines; l_nI < m_vNotifications.size(); l_nI++) l_strBody += "\n" + m_vNotifications[l_nI].first;
    m_vNotifications.resize(std::min(l_nLines, m_vNotifications.size()));
    m_oTravel.m_vNotices = std::move(l_vBefore);
    m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::WORK_TEXT::g_pszBondTitle), l_strBody});
    m_oBus.f_Publish(toms::sProgressChanged{});
}
