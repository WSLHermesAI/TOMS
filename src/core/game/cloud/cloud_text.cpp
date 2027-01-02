// cloud_text.cpp -- see cloud_text.h.
#include "cloud_text.h"

#include "cloud_save.h"
#include "field_keys.h"
#include "localization.h"
#include "names/cloud_names.h"
#include "save_slots.h"
#include "stair_links.h"   // f_FillText
#include "text_keys.h"
#include "time_text.h"

namespace toms {

std::string f_CloudStatus(const cLocale& l_oL, const cCloudSave& l_oCloud) {
    switch (l_oCloud.f_State()) {
        case eCloudState::Off: return {};
        case eCloudState::SigningIn: return l_oL.f_Tr(CLOUD_TEXT::g_pszSigningIn);
        case eCloudState::Syncing: return l_oL.f_Tr(CLOUD_TEXT::g_pszSyncing);
        case eCloudState::SignedOut:
        case eCloudState::Ready: break;
    }
    switch (l_oCloud.f_LastError()) {
        case eCloudError::Network: return l_oL.f_Tr(CLOUD_TEXT::g_pszErrorNetwork);
        case eCloudError::Full: return l_oL.f_Tr(CLOUD_TEXT::g_pszErrorFull);
        case eCloudError::Refused: return l_oL.f_Tr(CLOUD_TEXT::g_pszErrorRefused);
        case eCloudError::SignedOut: return l_oL.f_Tr(CLOUD_TEXT::g_pszErrorSignedOut);
        case eCloudError::None:
        case eCloudError::Cancelled: break;
    }
    if (l_oCloud.f_State() == eCloudState::SignedOut) return l_oL.f_Tr(CLOUD_TEXT::g_pszSignedOut);
    if (l_oCloud.f_NewerThere()) return l_oL.f_Tr(CLOUD_TEXT::g_pszNewer);
    if (l_oCloud.f_LastSync().empty()) return l_oL.f_Tr(CLOUD_TEXT::g_pszReady);
    return f_FillText(l_oL.f_Tr(CLOUD_TEXT::g_pszSynced), {{field::g_pszTime, l_oCloud.f_LastSync().substr(11, 5)}});   // the hour and minute
}

sCloudQuestion f_CloudQuestion(const cLocale& l_oL, const sCloudChoice* l_pChoice) {
    if (!l_pChoice) return {l_oL.f_Tr(CLOUD_TEXT::g_pszOutTitle), l_oL.f_Tr(CLOUD_TEXT::g_pszOutBody), l_oL.f_Tr(MENU_TEXT::g_pszYes), l_oL.f_Tr(MENU_TEXT::g_pszNo)};
    const int l_iHere = sCloudChoice::f_PlaySec(l_pChoice->m_oHere), l_iCloud = sCloudChoice::f_PlaySec(l_pChoice->m_oCloud);
    const auto l_fnSide = [&](const char* l_pszName, const sStoredSave& l_oSave, bool l_bLonger) {
        const sSlotSummary l_oS = f_SummaryOf(l_oSave, l_pChoice->m_iSlot);
        return f_FillText(l_oL.f_Tr(CLOUD_TEXT::g_pszSide), {{field::g_pszName, l_oL.f_Tr(l_pszName)}, {field::g_pszTime, f_HourMinSec(l_oS.m_iPlayTimeSec)},
                          {field::g_pszLonger, l_bLonger ? l_oL.f_Tr(CLOUD_TEXT::g_pszLonger) : std::string()}, {field::g_pszFloor, l_oS.m_strStageName.empty() ? l_oS.m_strStageId : l_oS.m_strStageName},
                          {field::g_pszLevel, std::to_string(l_oS.m_iLv)}, {field::g_pszSaved, l_oS.m_strSavedAt.substr(0, 16)}});
    };
    const std::string l_strGap = "\n\xC2\xA0\n";   // (an empty line would be dropped; one with a hard space stays)
    sCloudQuestion l_oQ;
    l_oQ.m_strTitle = f_FillText(l_oL.f_Tr(CLOUD_TEXT::g_pszAskTitle), {{field::g_pszSlot, std::to_string(l_pChoice->m_iSlot)}});
    l_oQ.m_strBody = l_oL.f_Tr(CLOUD_TEXT::g_pszAskBody) + l_strGap + l_fnSide(CLOUD_TEXT::g_pszThere, l_pChoice->m_oCloud, l_iCloud > l_iHere) + l_strGap +
                     l_fnSide(CLOUD_TEXT::g_pszHere, l_pChoice->m_oHere, l_iHere > l_iCloud);
    l_oQ.m_strYes = l_oL.f_Tr(CLOUD_TEXT::g_pszUseCloud);
    l_oQ.m_strNo = l_oL.f_Tr(CLOUD_TEXT::g_pszUseHere);
    return l_oQ;
}

}  // namespace toms
