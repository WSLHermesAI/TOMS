// file_gate.h -- the web's files downloaded when needed, as one object (docs/project/14 §9; docs/engine/26): the gate
// that holds a floor or a battle until its files are in ("讀取資料中…請稍候", the download box), the next floor fetched
// ahead, which quality is downloaded, debug.json's switches. Made once by the game and handed the downloads (null on the
// desktop), the gate's state and the settings; it asks the game for the rest on the bus.
#pragma once

#include "file_gate_state.h"   // it holds one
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
    bool& m_bPhone;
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
    // the 3D town over the main screen (docs/engine/26 §4.7): a wait of its own, so a floor's never holds it up
    bool f_TownComes() const;   // the town is one of the parts this build downloads
    bool f_TownHere() const;
    void f_GateTown();
    bool f_UpdateFileGate(int l_iDtMs);
    void f_AfterFilesArrived(bool l_bGateOpened);
    void f_PrefetchNextFloor();
    void f_AskAhead(const std::vector<std::string>& l_vParts);   // files needed soon: downloaded in the background, nothing waits
    void f_AskWornWeapon();   // another weapon put on: its files (its 3D hero's too) at once, in the background
    void f_BuildDownloadUi(toms::sUiOverlay& l_oO) const;
    bool f_FileGateEvent(const std::string& l_strName);
    // What is downloaded (the web, docs/engine/32 §7): the qualities to choose from (none on the desktop), in the order of
    // toms::gfx::eLevel (high, medium, low: cGraphicsLevel asks for them), and the one in use.
    int f_SettingsDownloadRowCount() const;
    static const std::vector<std::string>& f_DownloadQualities();
    int f_DownloadQualityIndex() const;
    bool f_DownloadUnchosen() const;   // the player has not said yet which: asked before the first download
    // The quality of the files from now on; whoever waits for files waits for that quality's (the saved one is read after the title
    // is up on the web, when the floor behind it was already asked for in another).
    void f_UseQuality(const std::string& l_strQuality);
    // Chosen: saved; the first choice (on the title, before any download) counts at once, a later one relaunches the game.
    void f_ApplyDownloadQuality(int l_iIdx);

private:
    const sFileGate& f_Waiting() const;   // the one the box is about
    bool f_FloorGateShown() const;
    bool f_TownGateShown() const;
    bool f_UpdateTownGate();
    void f_AskAgain(const toms::sFileGate& l_oWaiting);   // files waited for, not here and not on their way: asked for again              // true: still waiting

    sFileGate m_oTownGate;
    std::string m_strWeaponAsked;   // the weapon f_AskWornWeapon asked for last

};

}  // namespace toms
