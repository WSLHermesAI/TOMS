// file_gate.h -- the web's files downloaded when needed, as one object (docs/project/14 §9; docs/engine/26): the gate
// that holds a floor or a battle until its files are in ("讀取資料中…請稍候", the download box), the next floor fetched
// ahead, Settings > Download format, debug.json's switches. Made once by the game and handed the downloads (null on the
// desktop), the gate's state and the settings; it asks the game for the rest on the bus.
#pragma once

#include "game_types.h"   // the game's types (everything game.h knew before cGame)
#include "game_art.h"
#include "overlays.h"

namespace toms {

class cFileGate {
public:
    // The data it works on, owned by the game (or its nodes): handed in once, when the game makes it.
    struct sData {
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
        toms::sBattleViewState& m_oBView;
        toms::sTravelState& m_oTravel;
        toms::cLocale& m_oLocale;
        sAudio& m_oAudio;
        toms::cEventBus& m_oBus;
    };
    explicit cFileGate(const sData& l_oD)
        : m_oData(l_oD.m_oData), m_oTitle(l_oD.m_oTitle), m_pDownloads(l_oD.m_pDownloads), m_oSettings(l_oD.m_oSettings), m_pRen(l_oD.m_pRen), m_bEmulatedFormats(l_oD.m_bEmulatedFormats), m_oMenuState(l_oD.m_oMenuState), m_oGate(l_oD.m_oGate), m_oOverlays(l_oD.m_oOverlays), m_oArt(l_oD.m_oArt), m_oGear(l_oD.m_oGear), m_oSt(l_oD.m_oSt), m_upRes(l_oD.m_upRes), m_oBattle(l_oD.m_oBattle), m_oBView(l_oD.m_oBView), m_oTravel(l_oD.m_oTravel), m_oLocale(l_oD.m_oLocale), m_oAudio(l_oD.m_oAudio), m_oBus(l_oD.m_oBus) {}

    bool f_FileGateOn() const;
    // debug.json: is this debug tool on (toms::field::g_pszF4Perf, ...; a switch missing there is on)
    bool f_DebugOn(const char* l_pszSwitch) const;
      // its 3D look: its theme where stage3d.json has it, else the default
    std::vector<std::string> f_FloorParts(const sStage& l_oSt) const;
    void f_GateOn(const std::vector<std::string>& l_vParts, bool l_bBattle);
    bool f_GateShown() const;
    bool f_UpdateFileGate(int l_iDtMs);
    void f_AfterFilesArrived(bool l_bGateOpened);
    void f_PrefetchNextFloor();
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
    toms::sBattleViewState& m_oBView;
    toms::sTravelState& m_oTravel;
    toms::cLocale& m_oLocale;
    sAudio& m_oAudio;
    toms::cEventBus& m_oBus;
};

}  // namespace toms
