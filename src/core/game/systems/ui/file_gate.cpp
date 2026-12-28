// file_gate.cpp -- see file_gate.h.
#include "file_gate.h"

#include "Audio.h"
#include "actor_cast.h"
#include "battle_node.h"
#include "battle_view_state.h"
#include "cinema_names.h"
#include "downloads.h"
#include "event_bus.h"
#include "field_keys.h"
#include "file_gate_state.h"
#include "game_art.h"
#include "game_content.h"
#include "game_events.h"
#include "game_helpers.h"
#include "game_names.h"
#include "game_settings.h"
#include "localization.h"
#include "menu_state.h"
#include "overlays.h"
#include "owned_gear.h"
#include "render_iface.h"
#include "res_keys.h"
#include "resource.h"
#include "save_slots.h"
#include "scene_book.h"
#include "stage.h"
#include "text_keys.h"
#include "title_screen.h"
#include "tower_names.h"
#include "tower_run.h"
#include "travel_state.h"
#include "ui_names.h"
#include "ui_state.h"
#include "vfs.h"

#include <json.hpp>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

using namespace toms::game_detail;

namespace {

std::string f_Size(uint64_t l_u64Bytes) {
    char l_pszBuf[32];
    if (l_u64Bytes >= 1024ull * 1024ull) std::snprintf(l_pszBuf, sizeof l_pszBuf, "%.1f MB", l_u64Bytes / (1024.0 * 1024.0));
    else std::snprintf(l_pszBuf, sizeof l_pszBuf, "%d KB", (int)((l_u64Bytes + 1023) / 1024));
    return l_pszBuf;
}

std::string f_FileName(const std::string& l_strRel) {
    const size_t l_nSlash = l_strRel.find_last_of('/');
    return l_nSlash == std::string::npos ? l_strRel : l_strRel.substr(l_nSlash + 1);
}

constexpr int g_iDefaultCheckMs = 300;   // stage3d.json "fileCheckMs" missing

}  // namespace

bool toms::cFileGate::f_DebugOn(const char* l_pszSwitch) const {
    if (!m_oData.m_jDebug.is_object() || !m_oData.m_jDebug.contains(l_pszSwitch)) return true;
    const nlohmann::json& l_jV = m_oData.m_jDebug[l_pszSwitch];
    return !l_jV.is_boolean() || l_jV.get<bool>();
}

bool toms::cFileGate::f_FileGateOn() const { return f_GateShown(); }

bool toms::cFileGate::f_DownloadUnchosen() const { return f_SettingsDownloadRowCount() > 0 && m_oSettings.m_strDownloadQuality.empty(); }

const std::vector<std::string>& toms::cFileGate::f_DownloadQualities() {
    static const std::vector<std::string> l_vQualities = {toms::download_quality::g_pszFull, toms::download_quality::g_pszHigh, toms::download_quality::g_pszSmall};
    return l_vQualities;
}

int toms::cFileGate::f_SettingsDownloadRowCount() const {
    // only where the game downloads (the web), and only when the build made the small copies
    return m_pDownloads && m_pDownloads->f_Active() && m_pDownloads->f_HasQualities() ? (int)f_DownloadQualities().size() : 0;
}

int toms::cFileGate::f_DownloadQualityIndex() const {   // the one in use
    return m_oSettings.m_strDownloadQuality == toms::download_quality::g_pszFull ? 0 : m_oSettings.m_strDownloadQuality == toms::download_quality::g_pszSmall ? 2 : 1;
}

void toms::cFileGate::f_UseQuality(const std::string& l_strQuality) {
    if (!m_pDownloads || l_strQuality.empty()) return;
    m_pDownloads->f_SetQuality(l_strQuality, m_pDownloads->f_Astc());   // drops what was asked for in the quality before
    for (toms::sFileGate* l_pGate : {&m_oGate, &m_oTownGate}) {
        if (!l_pGate->m_bOn) continue;
        l_pGate->m_vFiles = m_pDownloads->f_Need(l_pGate->m_vParts);    // whoever waits, waits for this quality's copies
        m_pDownloads->f_Request(m_pDownloads->f_Missing(l_pGate->m_vFiles));
    }
    m_strWeaponAsked.clear();   // asked for again, too
    m_oTravel.m_strPrefetchedFor.clear();
}

void toms::cFileGate::f_AskAgain(const toms::sFileGate& l_oWaiting) {
    if (!m_pDownloads->f_Ready() || m_pDownloads->f_Busy() || m_pDownloads->f_Progress().m_bFailed) return;
    const std::vector<std::string> l_vMissing = m_pDownloads->f_Missing(l_oWaiting.m_vFiles);
    if (l_vMissing.empty()) return;
    std::fprintf(stderr, "[download] %zu files waited for and not on their way: asked for again\n", l_vMissing.size());
    m_pDownloads->f_Request(l_vMissing);
}

void toms::cFileGate::f_ApplyDownloadQuality(int l_iIdx) {
    if (l_iIdx < 0 || l_iIdx >= (int)f_DownloadQualities().size()) return;
    const bool l_bFirst = m_oSettings.m_strDownloadQuality.empty() && m_oTitle.f_IsOpen();
    m_oSettings.m_strDownloadQuality = f_DownloadQualities()[(size_t)l_iIdx];
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
    if (l_bFirst) {   // nothing was downloaded yet: from here on in this quality
        f_UseQuality(m_oSettings.m_strDownloadQuality);   // the floor behind the title waits for these copies
        return;
    }
    m_oBus.f_Publish(sFlushSaveAsked{});   // the run as it is now, before the game starts again
    m_oMenuState.m_bRelaunchRequest = true;
    std::fprintf(stderr, "[download] download quality set to %s: relaunching\n", m_oSettings.m_strDownloadQuality.c_str());
}

bool toms::cFileGate::f_FloorGateShown() const { return m_oGate.m_bOn && !m_oTitle.f_IsOpen() && !m_oOverlays.f_MainOpen(); }
bool toms::cFileGate::f_TownGateShown() const { return m_oTownGate.m_bOn && !m_oTitle.f_IsOpen() && m_oOverlays.f_MainOpen(); }
bool toms::cFileGate::f_GateShown() const { return f_FloorGateShown() || f_TownGateShown(); }
const toms::sFileGate& toms::cFileGate::f_Waiting() const { return f_TownGateShown() ? m_oTownGate : m_oGate; }

bool toms::cFileGate::f_TownComes() const {
    return m_pDownloads && m_pDownloads->f_Active() && !m_pDownloads->f_Need({toms::download_part::g_pszTown}).empty();
}

bool toms::cFileGate::f_TownHere() const {
    return !m_pDownloads || !m_pDownloads->f_Active() ||
           (m_pDownloads->f_Ready() && m_pDownloads->f_Missing(m_pDownloads->f_Need({toms::download_part::g_pszTown})).empty());
}

void toms::cFileGate::f_GateTown() {
    if (f_TownHere()) return;
    m_oTownGate = sFileGate{};
    m_oTownGate.m_bOn = true;
    m_oTownGate.m_vParts = {toms::download_part::g_pszTown};
    m_oTownGate.m_vFiles = m_pDownloads->f_Need(m_oTownGate.m_vParts);
    const std::vector<std::string> l_vMissing = m_pDownloads->f_Missing(m_oTownGate.m_vFiles);
    m_pDownloads->f_Request(l_vMissing);
    std::fprintf(stderr, "[download] the town: %zu of its %zu files to download\n", l_vMissing.size(), m_oTownGate.m_vFiles.size());
}

bool toms::cFileGate::f_UpdateTownGate() {
    if (!f_TownGateShown()) { m_oTownGate.m_bOn = false; return false; }
    if (!m_pDownloads->f_Missing(m_oTownGate.m_vFiles).empty()) { f_AskAgain(m_oTownGate); return true; }
    m_oTownGate = sFileGate{};
    return false;
}

std::vector<std::string> toms::cFileGate::f_FloorParts(const sStage& l_oSt) const {
    std::vector<std::string> l_vParts = {toms::download_part::g_pszWalk, toms::download_part::g_pszFight,
                                         std::string(toms::download_part::g_pszLook) + m_oArt.f_LookOf(l_oSt)};
    l_vParts.push_back(std::string(toms::download_part::g_pszGear) + m_oGear.f_WeaponKey());
    const toms::sTowerStory* l_pStory = nullptr;   // a story with its own figure of him (docs/gameplay/49)
    if (toms::f_ChapterOfFloor(m_oData.m_oTowerRules, l_oSt.m_strId, &l_pStory) && l_pStory) l_vParts.push_back(toms::download_part::g_pszStory + l_pStory->m_strId);
    static const std::string l_strMonster = "monster:";   // name-ok: the map's kind prefix, as the stage loader reads it
    for (const auto& l_oE : l_oSt.m_vEntities)   // its monsters: their battle clips come before the floor shows (Q150)
        if (!l_oE.m_bConsumed && l_oE.m_strKind.rfind(l_strMonster, 0) == 0)
            l_vParts.push_back(std::string(toms::download_part::g_pszFoe) + l_oE.m_strKind.substr(l_strMonster.size()));
    for (const auto& l_oE : l_oSt.m_vEntities) {   // its story scenes (docs/gameplay/48): one starts as soon as the hero steps there
        const auto l_itD = l_oE.m_bConsumed ? m_oData.m_mapEventDefs.end() : m_oData.m_mapEventDefs.find(l_oE.m_strId);
        if (l_itD == m_oData.m_mapEventDefs.end()) continue;
        const nlohmann::json l_jA = toms::cSceneBook::f_ActionIn(l_itD->second.m_jActions);
        if (l_jA.is_object()) l_vParts.push_back(toms::download_part::g_pszScene + l_jA.value(toms::field::g_pszScene, std::string()));
    }
    return l_vParts;
}

void toms::cFileGate::f_GateOn(const std::vector<std::string>& l_vParts, bool l_bBattle) {
    if (!m_pDownloads || !m_pDownloads->f_Active()) return;
    const std::vector<std::string> l_vFiles = m_pDownloads->f_Need(l_vParts);
    const std::vector<std::string> l_vMissing = m_pDownloads->f_Missing(l_vFiles);
    m_pDownloads->f_Request(l_vMissing);
    if (l_bBattle && l_vMissing.empty()) return;   // a battle waits only for what it lacks
    if (m_oGate.m_bOn) {   // already waiting (a floor, then its battle at once): both
        m_oGate.m_vFiles.insert(m_oGate.m_vFiles.end(), l_vFiles.begin(), l_vFiles.end());
        m_oGate.m_vParts.insert(m_oGate.m_vParts.end(), l_vParts.begin(), l_vParts.end());
        m_oGate.m_bBattle = m_oGate.m_bBattle && l_bBattle;
        return;
    }
    m_oGate = sFileGate{};
    m_oGate.m_bOn = true;
    m_oGate.m_bBattle = l_bBattle;
    m_oGate.m_vFiles = l_vFiles;
    m_oGate.m_vParts = l_vParts;
    if (!l_vMissing.empty())
        std::fprintf(stderr, "[download] %s: %zu of its %zu files to download\n", l_bBattle ? "the battle" : m_oSt.m_strId.c_str(),
                     l_vMissing.size(), l_vFiles.size());
}

bool toms::cFileGate::f_UpdateFileGate(int l_iDtMs) {
    if (!m_pDownloads || !m_pDownloads->f_Active()) return false;
    // no download before the player chose its quality (docs/engine/32 §7); the title gone without an answer (a test): high
    m_pDownloads->f_Hold(m_oTitle.f_IsOpen() && f_DownloadUnchosen());
    m_pDownloads->f_Update(l_iDtMs);
    if (m_oTownGate.m_bOn && f_UpdateTownGate()) return true;
    if (!m_oGate.m_bOn) {
        if (m_pDownloads->f_TakeArrived() > 0) f_AfterFilesArrived(false);   // ahead, or a file read before it was asked for
        f_AskWornWeapon();
        f_PrefetchNextFloor();
        return false;
    }
    const bool l_bShown = f_FloorGateShown();
    if (l_bShown) m_oGate.m_iShownMs += std::max(0, l_iDtMs);
    const bool l_bHere = m_pDownloads->f_Ready() && m_pDownloads->f_Missing(m_oGate.m_vFiles).empty();
    const int l_iMinMs = m_oGate.m_bBattle ? 0 : m_oData.m_jStage3D.value(toms::field::g_pszFileCheckMs, g_iDefaultCheckMs);
    if (l_bHere && (!l_bShown || m_oGate.m_iShownMs >= l_iMinMs)) {
        m_oGate = sFileGate{};
        m_pDownloads->f_TakeArrived();
        f_AfterFilesArrived(true);
        return false;
    }
    if (!l_bHere) f_AskAgain(m_oGate);   // never a wait for files that nobody fetches
    return l_bShown;
}

void toms::cFileGate::f_AfterFilesArrived(bool l_bGateOpened) {
    if (m_upRes) m_upRes->f_RetryFailed();   // what was read before its file was here, loaded again in place
    m_oBattle.f_RetryFx();
    m_oCast.f_RetryFailed();
    m_oAudio.f_RetryMusic();
    if (!l_bGateOpened) return;
    // the fighters were made (or tried) while the game waited: made again from the files now here
    m_oBView.m_strBattleRigWeapon.clear();
    for (sFoeRig& l_oFr : m_oBView.m_vFoeRigs) l_oFr.m_upActor.reset();
    m_oBView.m_bStageAsked = false;
    m_oBView.m_bPlacePicked = false;   // its place, its air, its music picked again (f_UpdatePlace)
}

void toms::cFileGate::f_AskWornWeapon() {
    const std::string& l_strWeapon = m_oGear.f_Equipped().m_strWeaponId;
    if (l_strWeapon == m_strWeaponAsked || m_oTitle.f_IsOpen()) return;
    m_strWeaponAsked = l_strWeapon;
    if (l_strWeapon.empty()) return;
    f_AskAhead({std::string(toms::download_part::g_pszGear) + l_strWeapon});
}

void toms::cFileGate::f_AskAhead(const std::vector<std::string>& l_vParts) {
    if (m_pDownloads && m_pDownloads->f_Active()) m_pDownloads->f_Request(m_pDownloads->f_Missing(m_pDownloads->f_Need(l_vParts)));
}

void toms::cFileGate::f_PrefetchNextFloor() {
    // Q153: once this floor's files are here, the next floor's (the first stair up) download in the background
    if (m_oTitle.f_IsOpen() || m_oOverlays.f_MainOpen() || m_oSt.m_strId.empty() || m_oTravel.m_strPrefetchedFor == m_oSt.m_strId) return;
    if (m_pDownloads->f_Busy()) return;
    m_oTravel.m_strPrefetchedFor = m_oSt.m_strId;
    if (m_oSt.m_strUp.empty()) return;
    std::string l_strPath;
    m_oBus.f_Publish(sStagePathAsked{m_oSt.m_strUp, &l_strPath});
    if (!toms::f_VfsExists(l_strPath)) return;
    const sStage l_oNext = f_ParseStage(l_strPath, m_oLocale);
    const std::vector<std::string> l_vMissing = m_pDownloads->f_Missing(m_pDownloads->f_Need(f_FloorParts(l_oNext)));
    if (l_vMissing.empty()) return;
    std::fprintf(stderr, "[download] ahead: %zu files of %s\n", l_vMissing.size(), m_oSt.m_strUp.c_str());
    m_pDownloads->f_Request(l_vMissing);
}

void toms::cFileGate::f_BuildDownloadUi(toms::sUiOverlay& l_oO) const {
    if (!f_GateShown() || !m_pDownloads) return;
    const toms::cLocale& l_oL = m_oLocale;
    l_oO.m_bLoad = true;
    const toms::dl::sProgress l_oP = m_pDownloads->f_Progress();
    const std::vector<std::string> l_vMissing = m_pDownloads->f_Missing(f_Waiting().m_vFiles);
    if (!m_pDownloads->f_Ready() || l_vMissing.empty() || l_oP.m_iFiles == 0) {   // only checking: "讀取資料中…請稍候" (a battle: "準備戰鬥…")
        l_oO.m_strLoadTitle = l_oL.f_Tr(f_Waiting().m_bBattle ? toms::DOWNLOAD_TEXT::g_pszBattle : toms::DOWNLOAD_TEXT::g_pszChecking);
        return;
    }
    // Q152: no question, the whole download and the file on its way
    l_oO.m_strLoadTitle = f_TrParam(f_TrParam(l_oL.f_Tr(toms::DOWNLOAD_TEXT::g_pszFiles), toms::field::g_pszN, std::to_string(l_oP.m_iFiles)),
                                    toms::field::g_pszSize, f_Size(l_oP.m_u64Bytes));
    if (!l_oP.m_strCurrent.empty())
        l_oO.m_strLoadFile = f_TrParam(f_TrParam(l_oL.f_Tr(toms::DOWNLOAD_TEXT::g_pszCurrent), toms::field::g_pszFile, f_FileName(l_oP.m_strCurrent)),
                                       toms::field::g_pszSize, f_Size(l_oP.m_u64CurrentBytes));
    const int l_iPercent = l_oP.m_u64Bytes ? (int)(l_oP.m_u64BytesDone * 100 / l_oP.m_u64Bytes) : 0;
    l_oO.m_strLoadBytes = f_TrParam(f_TrParam(l_oL.f_Tr(toms::DOWNLOAD_TEXT::g_pszDone), toms::field::g_pszDone, f_Size(l_oP.m_u64BytesDone)),
                                    toms::field::g_pszTotal, f_Size(l_oP.m_u64Bytes)) + "   " + std::to_string(l_iPercent) + " %";
    l_oO.m_strLoadWidth = std::to_string(l_iPercent) + "%";
    if (l_oP.m_bFailed) {
        l_oO.m_bLoadFailed = true;
        l_oO.m_strLoadError = f_TrParam(f_TrParam(l_oL.f_Tr(toms::DOWNLOAD_TEXT::g_pszFailed), toms::field::g_pszFile, f_FileName(l_oP.m_strFailedFile)),
                                        toms::field::g_pszWhy, l_oP.m_strError);
        l_oO.m_strRetryLabel = l_oL.f_Tr(toms::DOWNLOAD_TEXT::g_pszRetry);
        l_oO.m_strBackLabel = l_oL.f_Tr(toms::DOWNLOAD_TEXT::g_pszBack);
    }
}

bool toms::cFileGate::f_FileGateEvent(const std::string& l_strName) {
    if (l_strName == toms::ui::g_pszDlRetry) {
        if (m_pDownloads) m_pDownloads->f_Retry();
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        return true;
    }
    if (l_strName == toms::ui::g_pszDlBack && f_TownGateShown()) {   // the town given up: the main screen again
        m_oTownGate = sFileGate{};
        if (m_pDownloads) m_pDownloads->f_Retry();
        m_oBus.f_Publish(sTownCloseAsked{});
        return true;
    }
    if (l_strName == toms::ui::g_pszDlBack) {   // give up waiting: back to the title (the run is saved on every floor change)
        m_oGate = sFileGate{};
        if (m_pDownloads) m_pDownloads->f_Retry();   // what failed is tried again in the background
        m_oBus.f_Publish(sTitleAsked{});
        return true;
    }
    return false;
}
