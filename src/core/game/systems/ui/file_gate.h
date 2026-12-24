// file_gate.h -- the web's files downloaded when needed, as one object (docs/project/14 §9; docs/engine/26): the gate
// that holds a floor or a battle until its files are in ("讀取資料中…請稍候", the download box), the next floor fetched
// ahead, Settings > Download format, debug.json's switches. Made once by the game and handed the downloads (null on the
// desktop), the gate's state and the settings; it asks the game for the rest on the bus.
#pragma once

#include "game_fwd.h"   // every type below by name only; the .cpp includes what it looks into

#include <memory>
#include <string>
#include <vector>

namespace toms {

// The data cFileGate works on, owned by the game (or its nodes): handed in once, when the game makes it.
struct sFileGateData {
    toms::sGameContent& m_oData;
    toms::cTitleScreen& m_oTitle;
    toms::dl::cDownloads*& m_pDownloads;
    toms::sGameSettings& m_oSettings;
    cIRenderer*& m_pRen;
    bool& m_bEmulatedFormats;
    toms::sMenuState& m_oMenuState;
    sFileGate& m_oGate;
    toms::cOverlays& m_oOverlays;
    toms::cGameArt& m_oArt;
    toms::cOwnedGear& m_oGear;
    sStage& m_oSt;
    std::unique_ptr<toms::res::cResourceManager>& m_upRes;
    toms::cBattleNode& m_oBattle;
    toms::cActorCast& m_oCast;
    toms::sBattleViewState& m_oBView;
    toms::sTravelState& m_oTravel;
    toms::cLocale& m_oLocale;
    sAudio& m_oAudio;
    toms::cEventBus& m_oBus;

};

class cFileGate : private sFileGateData {
public:
    using sData = sFileGateData;
    explicit cFileGate(const sData& l_oD) : sFileGateData(l_oD) {}

    bool f_FileGateOn() const;
    // debug.json: is this debug tool on (toms::field::g_pszF4Perf, ...; a switch missing there is on)
    bool f_DebugOn(const char* l_pszSwitch) const;
    std::vector<std::string> f_FloorParts(const sStage& l_oSt) const;
    void f_GateOn(const std::vector<std::string>& l_vParts, bool l_bBattle);
    bool f_GateShown() const;
    bool f_UpdateFileGate(int l_iDtMs);
    void f_AfterFilesArrived(bool l_bGateOpened);
    void f_PrefetchNextFloor();
    void f_AskAhead(const std::vector<std::string>& l_vParts);   // files needed soon: downloaded in the background, nothing waits
    void f_AskWornWeapon();   // another weapon put on: its files (its 3D hero's too) at once, in the background
    void f_BuildDownloadUi(toms::sUiOverlay& l_oO) const;
    bool f_FileGateEvent(const std::string& l_strName);
    // Settings > Download format (the web, docs/engine/26 §4.6): its rows (none on the desktop), the formats in their
    // order, which one is on, whether this device's GPU can use one, choosing one (saved, then the game relaunches)
    int f_SettingsDownloadRowCount() const;
    // The formats the rows show, as f_DownloadFormats() indices: WebP and each one this GPU can use (the owner, 2026-11-30:
    // a format the device cannot use is not shown); empty when that leaves WebP alone (nothing to choose).
    std::vector<int> f_DownloadRows() const;
    static const std::vector<std::string>& f_DownloadFormats();
    int f_DownloadFormatIndex() const;
    bool f_DownloadFormatUsable(int l_iIdx) const;
    void f_ApplyDownloadFormat(int l_iIdx);
    void f_RefreshTitleFormats();

private:
    std::string m_strWeaponAsked;   // the weapon f_AskWornWeapon asked for last

};

}  // namespace toms
