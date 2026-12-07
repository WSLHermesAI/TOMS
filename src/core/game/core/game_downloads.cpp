// game_downloads.cpp -- the web's files downloaded when the game first needs them (docs/engine/26_WEB_DOWNLOAD_ON_DEMAND.md
// §4.2-4.5): the gate every floor change and a battle wait behind, the download box, the next floor asked for ahead, and
// debug.json's switches.
//
// The game's own loading stays as it was (synchronous, f_LoadStage / f_StartCombat): a file of the server's list that is
// not here yet reads as missing. So the gate freezes the game (no update, no input, nothing of the world drawn) until
// the files are here, then loads again what failed without them (f_AfterFilesArrived).
#include "game_internal.h"   // game.h, game_helpers.h (f_TrParam)
#include "downloads.h"
#include "resource.h"
#include "ui_names.h"

#include <cstdio>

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

bool cGame::f_DebugOn(const char* l_pszSwitch) const {
    if (!m_oData.m_jDebug.is_object() || !m_oData.m_jDebug.contains(l_pszSwitch)) return true;
    const nlohmann::json& l_jV = m_oData.m_jDebug[l_pszSwitch];
    return !l_jV.is_boolean() || l_jV.get<bool>();
}

bool cGame::f_FileGateOn() const { return f_GateShown(); }

void cGame::f_SetDownloads(toms::dl::cDownloads* l_pDl) {
    m_pDownloads = l_pDl;
    f_RefreshTitleFormats();
}

void cGame::f_RefreshTitleFormats() {
    const std::vector<int> l_vRows = f_DownloadRows();
    int l_iCurrent = 0;
    for (size_t l_nR = 0; l_nR < l_vRows.size(); l_nR++) if (l_vRows[l_nR] == f_DownloadFormatIndex()) l_iCurrent = (int)l_nR;
    m_oTitle.f_SetFormatRows((int)l_vRows.size(), l_iCurrent);
}

// ---- Settings > Download format (docs/engine/26 §4.6) ----

const std::vector<std::string>& cGame::f_DownloadFormats() {
    static const std::vector<std::string> l_vFormats = {toms::download_format::g_pszWebp, toms::download_format::g_pszAstc8x8,
                                                        toms::download_format::g_pszAstc6x6};
    return l_vFormats;
}

std::vector<int> cGame::f_DownloadRows() const {
    // only where the game downloads (the web), and only when the build made the other formats (texturec was found)
    std::vector<int> l_vRows;
    if (!m_pDownloads || !m_pDownloads->f_Active() || m_pDownloads->f_List().m_mapVariants.empty()) return l_vRows;
    for (int l_iI = 0; l_iI < (int)f_DownloadFormats().size(); l_iI++)
        if (f_DownloadFormatUsable(l_iI)) l_vRows.push_back(l_iI);
    if (l_vRows.size() < 2) l_vRows.clear();   // WebP alone: the section is not shown
    return l_vRows;
}

int cGame::f_SettingsDownloadRowCount() const { return (int)f_DownloadRows().size(); }

int cGame::f_DownloadFormatIndex() const {   // the one in use: the saved one, or WebP when this GPU cannot use it
    const auto& l_vF = f_DownloadFormats();
    for (size_t l_nI = 0; l_nI < l_vF.size(); l_nI++)
        if (l_vF[l_nI] == m_oSettings.m_strDownloadFormat) return f_DownloadFormatUsable((int)l_nI) ? (int)l_nI : 0;
    return 0;
}

bool cGame::f_DownloadFormatUsable(int l_iIdx) const {
    const auto& l_vF = f_DownloadFormats();
    if (l_iIdx <= 0) return true;   // WebP: everywhere
    if (l_iIdx >= (int)l_vF.size() || !m_pDownloads || !m_pRen) return false;
    return m_pDownloads->f_List().m_mapVariants.count(l_vF[(size_t)l_iIdx]) &&
           m_pRen->f_SupportsTextureFormat(l_vF[(size_t)l_iIdx], m_bEmulatedFormats);
}

void cGame::f_ApplyDownloadFormat(int l_iIdx) {
    const auto& l_vF = f_DownloadFormats();
    if (l_iIdx < 0 || l_iIdx >= (int)l_vF.size()) return;
    m_oSettings.m_strDownloadFormat = l_vF[(size_t)l_iIdx];
    toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
    toms::f_SaveGameSettings(toms::f_SettingsPath(), m_oSettings);
    f_FlushSave();   // the run as it is now, before the game starts again
    m_oMenuState.m_bRelaunchRequest = true;
    std::fprintf(stderr, "[download] download format set to %s: relaunching\n", m_oSettings.m_strDownloadFormat.c_str());
}

bool cGame::f_GateShown() const { return m_oGate.m_bOn && !m_oTitle.f_IsOpen() && !f_MainOpen(); }

std::string cGame::f_LookOf(const sStage& l_oSt) const {
    return m_oS3.m_mapLooks.count(l_oSt.m_strTheme) ? l_oSt.m_strTheme : m_oS3.m_strDefaultLook;   // (stage3d.json, read once: f_LoadStage3DView)
}

std::vector<std::string> cGame::f_FloorParts(const sStage& l_oSt) const {
    std::vector<std::string> l_vParts = {toms::download_part::g_pszWalk, toms::download_part::g_pszFight,
                                         std::string(toms::download_part::g_pszLook) + f_LookOf(l_oSt)};
    if (!m_oGear.f_Equipped().m_strWeaponId.empty()) l_vParts.push_back(std::string(toms::download_part::g_pszGear) + m_oGear.f_Equipped().m_strWeaponId);
    static const std::string l_strMonster = "monster:";   // name-ok: the map's kind prefix, as the stage loader reads it
    for (const auto& l_oE : l_oSt.m_vEntities)   // its monsters: their battle clips come before the floor shows (Q150)
        if (!l_oE.m_bConsumed && l_oE.m_strKind.rfind(l_strMonster, 0) == 0)
            l_vParts.push_back(std::string(toms::download_part::g_pszFoe) + l_oE.m_strKind.substr(l_strMonster.size()));
    return l_vParts;
}

std::vector<std::string> cGame::f_CombatParts(const sEnemyInst& l_oE, const std::vector<sEnemyInst>& l_vParty) const {
    std::vector<std::string> l_vParts = {toms::download_part::g_pszFight, std::string(toms::download_part::g_pszFoe) + l_oE.m_strId};
    for (const sEnemyInst& l_oM : l_vParty) l_vParts.push_back(std::string(toms::download_part::g_pszFoe) + l_oM.m_strId);
    if (!m_oGear.f_Equipped().m_strWeaponId.empty()) l_vParts.push_back(std::string(toms::download_part::g_pszGear) + m_oGear.f_Equipped().m_strWeaponId);
    return l_vParts;
}

void cGame::f_GateOn(const std::vector<std::string>& l_vParts, bool l_bBattle) {
    if (!m_pDownloads || !m_pDownloads->f_Active()) return;
    const std::vector<std::string> l_vFiles = m_pDownloads->f_Need(l_vParts);
    const std::vector<std::string> l_vMissing = m_pDownloads->f_Missing(l_vFiles);
    m_pDownloads->f_Request(l_vMissing);
    if (l_bBattle && l_vMissing.empty()) return;   // a battle waits only for what it lacks
    if (m_oGate.m_bOn) {   // already waiting (a floor, then its battle at once): both
        m_oGate.m_vFiles.insert(m_oGate.m_vFiles.end(), l_vFiles.begin(), l_vFiles.end());
        m_oGate.m_bBattle = m_oGate.m_bBattle && l_bBattle;
        return;
    }
    m_oGate = sFileGate{};
    m_oGate.m_bOn = true;
    m_oGate.m_bBattle = l_bBattle;
    m_oGate.m_vFiles = l_vFiles;
    if (!l_vMissing.empty())
        std::fprintf(stderr, "[download] %s: %zu of its %zu files to download\n", l_bBattle ? "the battle" : m_oSt.m_strId.c_str(),
                     l_vMissing.size(), l_vFiles.size());
}

bool cGame::f_UpdateFileGate(int l_iDtMs) {
    if (!m_pDownloads || !m_pDownloads->f_Active()) return false;
    m_pDownloads->f_Update(l_iDtMs);
    if (!m_oGate.m_bOn) {
        if (m_pDownloads->f_TakeArrived() > 0) f_AfterFilesArrived(false);   // ahead, or a file read before it was asked for
        f_PrefetchNextFloor();
        return false;
    }
    const bool l_bShown = f_GateShown();
    if (l_bShown) m_oGate.m_iShownMs += std::max(0, l_iDtMs);
    const bool l_bHere = m_pDownloads->f_Ready() && m_pDownloads->f_Missing(m_oGate.m_vFiles).empty();
    const int l_iMinMs = m_oGate.m_bBattle ? 0 : m_oData.m_jStage3D.value(toms::field::g_pszFileCheckMs, g_iDefaultCheckMs);
    if (l_bHere && (!l_bShown || m_oGate.m_iShownMs >= l_iMinMs)) {
        m_oGate = sFileGate{};
        m_pDownloads->f_TakeArrived();
        f_AfterFilesArrived(true);
        return false;
    }
    return l_bShown;
}

void cGame::f_AfterFilesArrived(bool l_bGateOpened) {
    if (m_upRes) m_upRes->f_RetryFailed();   // what was read before its file was here, loaded again in place
    m_oBattle.f_RetryFx();
    if (!l_bGateOpened) return;
    // the battle's views were made (or tried) while the game waited: made again from the files now here
    m_oBView.m_strBattleRigWeapon.clear();
    for (sFoeRig& l_oFr : m_oBView.m_vFoeRigs) l_oFr.m_upView.reset();
    m_oBView.m_strBackdropAnim.clear();   // its backdrop, its music, its 3D stage picked again (f_UpdateBattleBackdrop)
}

void cGame::f_PrefetchNextFloor() {
    // Q153: once this floor's files are here, the next floor's (the first stair up) download in the background
    if (m_oTitle.f_IsOpen() || f_MainOpen() || m_oSt.m_strId.empty() || m_oTravel.m_strPrefetchedFor == m_oSt.m_strId) return;
    if (m_pDownloads->f_Busy()) return;
    m_oTravel.m_strPrefetchedFor = m_oSt.m_strId;
    if (m_oSt.m_strUp.empty()) return;
    const std::string l_strPath = f_StagePathFor(m_oSt.m_strUp);
    if (!toms::f_VfsExists(l_strPath)) return;
    const sStage l_oNext = f_ParseStage(l_strPath, m_oLocale);
    const std::vector<std::string> l_vMissing = m_pDownloads->f_Missing(m_pDownloads->f_Need(f_FloorParts(l_oNext)));
    if (l_vMissing.empty()) return;
    std::fprintf(stderr, "[download] ahead: %zu files of %s\n", l_vMissing.size(), m_oSt.m_strUp.c_str());
    m_pDownloads->f_Request(l_vMissing);
}

void cGame::f_BuildDownloadUi(toms::sUiOverlay& l_oO) const {
    if (!f_GateShown() || !m_pDownloads) return;
    const toms::cLocale& l_oL = m_oLocale;
    l_oO.m_bLoad = true;
    const toms::dl::sProgress l_oP = m_pDownloads->f_Progress();
    const std::vector<std::string> l_vMissing = m_pDownloads->f_Missing(m_oGate.m_vFiles);
    if (l_vMissing.empty() || l_oP.m_iFiles == 0) {   // only checking: "讀取資料中…請稍候" (a battle: "準備戰鬥…")
        l_oO.m_strLoadTitle = l_oL.f_Tr(m_oGate.m_bBattle ? toms::DOWNLOAD_TEXT::g_pszBattle : toms::DOWNLOAD_TEXT::g_pszChecking);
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

bool cGame::f_FileGateEvent(const std::string& l_strName) {
    if (l_strName == toms::ui::g_pszDlRetry) {
        if (m_pDownloads) m_pDownloads->f_Retry();
        m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
        return true;
    }
    if (l_strName == toms::ui::g_pszDlBack) {   // give up waiting: back to the title (the run is saved on every floor change)
        m_oGate = sFileGate{};
        if (m_pDownloads) m_pDownloads->f_Retry();   // what failed is tried again in the background
        f_ReturnToTitle();
        return true;
    }
    return false;
}
