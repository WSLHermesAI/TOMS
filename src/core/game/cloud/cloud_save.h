// cloud_save.h -- the saves in the player's own Google Drive (docs/gameplay/59_CLOUD_SAVE.md; the owner, 2027-01-02), as one object.
// The saves on this device are the real ones and always stay; the cloud holds a copy of each slot, sent 5 minutes after the first
// change (cloud_clock.h), or at once after a save by hand. Before anything is sent it looks what the cloud has: when both sides
// went on, the player is shown the two and picks (f_Choice, f_Choose); the one not picked is kept. What the game does (reads and
// writes a slot, loads the run again) comes in through hooks, so it runs without the game (cloud_save_test).
//
// The network is on a thread of its own, which gets copies; everything here is called, and answered (f_Update), on the game's.
#pragma once
#include "cloud_clock.h"
#include "cloud_pack.h"
#include "google_drive.h"

#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace toms {

class cCloudPlatform;

enum class eCloudState { Off, SignedOut, SigningIn, Ready, Syncing };   // Off: this platform has none, or the game has no Google ID yet

struct sCloudHooks {
    std::function<sStoredSave(int)> m_fnRead;                       // a slot as it is on the disk
    std::function<bool(int, const sStoredSave&)> m_fnWrite;         // the cloud's save into the slot
    std::function<void(int, const sStoredSave&)> m_fnKeep;          // the one not picked, put aside
    std::function<bool(int)> m_fnInUse;                             // the run being played is this slot's: never replaced unasked
    std::function<void(int)> m_fnTaken;                             // the slot holds the cloud's save now
};

struct sCloudChoice {
    int m_iSlot = 0;
    sStoredSave m_oHere, m_oCloud;
    std::string m_strCloudPrint;
    static int f_PlaySec(const sStoredSave& l_oS);
    bool f_CloudLonger() const { return f_PlaySec(m_oCloud) > f_PlaySec(m_oHere); }   // played longer (the owner, 2027-01-02)
};

class cCloudSave {
public:
    cCloudSave();
    ~cCloudSave();   // what runs is broken off
    cCloudSave(const cCloudSave&) = delete;
    cCloudSave& operator=(const cCloudSave&) = delete;

    // l_jRules: data/cloud.json. l_strDir: the save folder (its cloud.json: the sign-in, what was last the same).
    void f_Start(const nlohmann::json& l_jRules, const std::string& l_strPageHtml, int l_iSlots, const std::string& l_strDir, std::unique_ptr<cCloudPlatform> l_upPlatform, sCloudHooks l_oHooks);
    eCloudState f_State() const { return m_eState; }
    eCloudError f_LastError() const { return m_eError; }
    const std::string& f_LastSync() const { return m_strLastSync; }   // "2027-01-02 09:08:00"; "": not since the start
    bool f_NewerThere() const { return m_bNewerThere; }               // a slot there is from a newer version of the game: left alone

    void f_SignIn();
    void f_StopSignIn();                       // the browser was closed, the player does not want to wait
    void f_SignOut();                          // both sides keep their saves
    void f_SlotSaved(int64_t l_i64NowMs, bool l_bByHand);
    void f_Update(int64_t l_i64NowMs);
    void f_Close(int l_iMaxMs);                // the game ends: what waits is sent now, as far as the time goes

    const sCloudChoice* f_Choice() const { return m_vChoices.empty() ? nullptr : &m_vChoices.front(); }
    void f_Choose(int64_t l_i64NowMs, bool l_bCloud);
    void f_Later();                            // not decided: nothing of this slot is sent or taken; asked again at the next sync

private:
    void f_Do(std::function<std::function<void()>()> l_fnWork);   // on the thread; what it gives back runs here (f_Update)
    void f_Run();
    void f_Answers();
    void f_Sync();
    void f_OnList(eCloudError l_eE, const std::vector<sCloudFile>& l_vFiles);
    void f_Upload(int l_iSlot, const sStoredSave& l_oHere, const std::string& l_strPrint, const std::string& l_strId);
    void f_Download(int l_iSlot, const sCloudFile& l_oFile, bool l_bAsk);
    bool f_Take(int l_iSlot, const sStoredSave& l_oCloud, const std::string& l_strPrint);
    void f_Done(eCloudError l_eE);             // one slot's work
    void f_SaveState() const;
    std::string& f_Base(int l_iSlot) { return m_vBase[(size_t)l_iSlot]; }

    std::unique_ptr<cCloudPlatform> m_upPlatform;
    std::unique_ptr<cGoogleDrive> m_upDrive;   // the thread's, while m_bBusy
    sCloudHooks m_oHooks;
    cCloudClock m_oClock;
    std::string m_strDir, m_strSealed, m_strLastSync;
    int m_iSlots = 0;
    std::vector<std::string> m_vBase;          // by slot: the print both sides had when they were last the same
    std::deque<sCloudChoice> m_vChoices;
    eCloudState m_eState = eCloudState::Off;
    eCloudError m_eError = eCloudError::None, m_eRound = eCloudError::None;
    bool m_bNewerThere = false;
    int m_iLeft = 0;                           // slots of this sync still at work
    int64_t m_i64NowMs = 0;

    std::thread m_oThread;
    std::mutex m_oLock;
    std::condition_variable m_oWake;
    std::deque<std::function<std::function<void()>()>> m_vWork;
    std::deque<std::function<void()>> m_vAnswers;
    bool m_bEnd = false;
};

}  // namespace toms
