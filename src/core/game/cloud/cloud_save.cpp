// cloud_save.cpp -- see cloud_save.h.
#include "cloud_save.h"

#include "cloud_platform.h"
#include "field_keys.h"
#include "names/cloud_names.h"
#include "save_slots.h"    // f_NowStamp
#include "save_system.h"   // f_ReadJsonFileSafe, f_WriteJsonAtomic
#include "sha256.h"

#include <chrono>
#include <utility>

namespace toms {

namespace {

constexpr int g_iSignInMaxMs = 300000;   // the browser's page waits this long for the player
std::string f_NameOf(int l_iSlot) { return cloud::g_pszFileStart + std::to_string(l_iSlot) + cloud::g_pszFileEnd; }

}  // namespace

int sCloudChoice::f_PlaySec(const sStoredSave& l_oS) { return l_oS.m_jIndex.is_object() ? l_oS.m_jIndex.value(field::g_pszPlayTimeSec, 0) : 0; }

cCloudSave::cCloudSave() = default;

cCloudSave::~cCloudSave() {
    if (!m_oThread.joinable()) return;
    { std::lock_guard<std::mutex> l_oL(m_oLock); m_bEnd = true; m_vWork.clear(); }
    m_upPlatform->f_Cancel();
    m_oWake.notify_all();
    m_oThread.join();
}

void cCloudSave::f_Start(const nlohmann::json& l_jRules, const std::string& l_strPageHtml, int l_iSlots, const std::string& l_strDir,
                         std::unique_ptr<cCloudPlatform> l_upPlatform, sCloudHooks l_oHooks) {
    if (m_eState != eCloudState::Off || !l_jRules.is_object() || !l_upPlatform) return;
    sGoogleRules l_oR;
    l_oR.m_strClientId = l_jRules.value(field::g_pszCloudClientId, std::string());
    l_oR.m_strClientKey = l_jRules.value(field::g_pszCloudClientKey, std::string());
    l_oR.m_strAuthUrl = l_jRules.value(field::g_pszCloudAuthUrl, std::string());
    l_oR.m_strTokenUrl = l_jRules.value(field::g_pszCloudTokenUrl, std::string());
    l_oR.m_strRevokeUrl = l_jRules.value(field::g_pszCloudRevokeUrl, std::string());
    l_oR.m_strDriveUrl = l_jRules.value(field::g_pszCloudDriveUrl, std::string());
    l_oR.m_strPageHtml = l_strPageHtml;
    if (l_oR.m_strClientId.empty()) return;   // the game is not registered with Google yet: no cloud saves
    m_upPlatform = std::move(l_upPlatform);
    m_upDrive = std::make_unique<cGoogleDrive>(*m_upPlatform, std::move(l_oR));
    m_oHooks = std::move(l_oHooks);
    m_oClock.f_Set(l_jRules.value(field::g_pszSyncMinutes, 5.0));
    m_iSlots = l_iSlots;
    m_strDir = l_strDir;
    m_vBase.assign((size_t)l_iSlots + 1, std::string());
    m_eState = eCloudState::SignedOut;
    m_oThread = std::thread([this] { f_Run(); });

    const nlohmann::json l_jState = f_ReadJsonFileSafe(m_strDir + "/" + cloud::g_pszStateFile);
    if (!l_jState.is_object()) return;
    std::string l_strBytes;
    if (f_FromBase64Url(l_jState.value(field::g_pszCloudLogin, std::string()), l_strBytes) && !l_strBytes.empty()) l_strBytes = m_upPlatform->f_Unseal(l_strBytes);
    if (l_strBytes.empty()) return;           // never signed in, or the file comes from another computer
    m_strSealed = l_jState.value(field::g_pszCloudLogin, std::string());
    const nlohmann::json l_jSlots = l_jState.value(field::g_pszCloudSlots, nlohmann::json::object());
    for (int l_iI = 1; l_iI <= m_iSlots; l_iI++) if (l_jSlots.is_object()) f_Base(l_iI) = l_jSlots.value(std::to_string(l_iI), std::string());
    m_upDrive->f_SetKey(l_strBytes);
    m_eState = eCloudState::Ready;
    m_oClock.f_AtOnce(0);                     // what the other devices did since
}

void cCloudSave::f_SaveState() const {
    nlohmann::json l_jState = {{field::g_pszCloudLogin, m_strSealed}, {field::g_pszCloudSlots, nlohmann::json::object()}};
    for (int l_iI = 1; l_iI <= m_iSlots; l_iI++) if (!m_vBase[(size_t)l_iI].empty()) l_jState[field::g_pszCloudSlots][std::to_string(l_iI)] = m_vBase[(size_t)l_iI];
    f_EnsureSaveDir(m_strDir);
    f_WriteJsonAtomic(m_strDir + "/" + cloud::g_pszStateFile, l_jState);
}

// ---- the thread ----

void cCloudSave::f_Do(std::function<std::function<void()>()> l_fnWork) {
    { std::lock_guard<std::mutex> l_oL(m_oLock); m_vWork.push_back(std::move(l_fnWork)); }
    m_oWake.notify_one();
}

void cCloudSave::f_Run() {
    std::unique_lock<std::mutex> l_oL(m_oLock);
    for (;;) {
        m_oWake.wait(l_oL, [this] { return m_bEnd || !m_vWork.empty(); });
        if (m_bEnd) return;
        const std::function<std::function<void()>()> l_fnWork = std::move(m_vWork.front());
        m_vWork.pop_front();
        l_oL.unlock();
        std::function<void()> l_fnAnswer = l_fnWork();
        l_oL.lock();
        m_vAnswers.push_back(std::move(l_fnAnswer));
    }
}

void cCloudSave::f_Answers() {
    for (;;) {
        std::function<void()> l_fnAnswer;
        {
            std::lock_guard<std::mutex> l_oL(m_oLock);
            if (m_vAnswers.empty()) return;
            l_fnAnswer = std::move(m_vAnswers.front());
            m_vAnswers.pop_front();
        }
        l_fnAnswer();
    }
}

// ---- the sign-in ----

void cCloudSave::f_SignIn() {
    if (m_eState != eCloudState::SignedOut) return;
    m_eState = eCloudState::SigningIn;
    m_eError = eCloudError::None;
    m_upPlatform->f_Resume();
    f_Do([this]() -> std::function<void()> {
        const eCloudError l_eE = m_upDrive->f_SignIn(g_iSignInMaxMs);
        const std::string l_strSealed = l_eE == eCloudError::None ? f_Base64Url(m_upPlatform->f_Seal(m_upDrive->f_Key())) : std::string();
        return [this, l_eE, l_strSealed] {
            m_upPlatform->f_Resume();
            m_eError = l_eE;
            m_eState = l_eE == eCloudError::None ? eCloudState::Ready : eCloudState::SignedOut;
            if (l_eE != eCloudError::None) return;
            m_strSealed = l_strSealed;        // ("": it could not be kept safely: signed in until the game ends)
            m_vBase.assign(m_vBase.size(), std::string());   // perhaps another account
            f_SaveState();
            m_oClock.f_AtOnce(0);
        };
    });
}

void cCloudSave::f_StopSignIn() { if (m_eState == eCloudState::SigningIn) m_upPlatform->f_Cancel(); }

void cCloudSave::f_SignOut() {
    if (m_eState != eCloudState::Ready) return;   // (a sync runs: in a moment)
    m_eState = eCloudState::SignedOut;
    m_eError = eCloudError::None;
    m_strSealed.clear();
    m_strLastSync.clear();
    m_vBase.assign(m_vBase.size(), std::string());
    m_vChoices.clear();
    m_oClock.f_Stop();
    f_SaveState();
    f_Do([this]() -> std::function<void()> { m_upDrive->f_SignOut(); return [] {}; });
}

// ---- the sync ----

void cCloudSave::f_SlotSaved(int64_t l_i64NowMs, bool l_bByHand) {
    if (m_eState != eCloudState::Ready && m_eState != eCloudState::Syncing) return;   // (signing in compares everything anyway)
    if (l_bByHand) m_oClock.f_AtOnce(l_i64NowMs);
    else m_oClock.f_Changed(l_i64NowMs);
}

void cCloudSave::f_Update(int64_t l_i64NowMs) {
    if (m_eState == eCloudState::Off) return;
    m_i64NowMs = l_i64NowMs;
    f_Answers();
    if (m_eState == eCloudState::Ready && m_oClock.f_Take(l_i64NowMs)) f_Sync();
}

void cCloudSave::f_Sync() {
    m_eState = eCloudState::Syncing;
    m_eRound = eCloudError::None;
    f_Do([this]() -> std::function<void()> {
        std::vector<sCloudFile> l_vFiles;
        const eCloudError l_eE = m_upDrive->f_List(l_vFiles);
        return [this, l_eE, l_vFiles] { f_OnList(l_eE, l_vFiles); };
    });
}

void cCloudSave::f_OnList(eCloudError l_eE, const std::vector<sCloudFile>& l_vFiles) {
    m_iLeft = 1;                              // this round itself, done at the end
    m_bNewerThere = false;
    for (int l_iSlot = 1; l_eE == eCloudError::None && l_iSlot <= m_iSlots; l_iSlot++) {
        bool l_bAsked = false;
        for (const sCloudChoice& l_oC : m_vChoices) l_bAsked = l_bAsked || l_oC.m_iSlot == l_iSlot;
        if (l_bAsked) continue;               // the player has not decided yet
        sCloudFile l_oFile;                   // (the first of its name is the newest)
        for (const sCloudFile& l_oF : l_vFiles) if (l_oFile.m_strId.empty() && l_oF.m_strName == f_NameOf(l_iSlot)) l_oFile = l_oF;
        if (l_oFile.m_iSaveVersion > g_iSlotSaveVersion) { m_bNewerThere = true; continue; }
        if (l_oFile.m_iSaveVersion < g_iSlotSaveVersion) l_oFile.m_strPrint.clear();   // an older format cannot be read: this device's goes over it
        const sStoredSave l_oHere = m_oHooks.m_fnRead(l_iSlot);
        if (l_oHere.m_bDamaged || l_oHere.m_bNewer || l_oHere.m_bOld) continue;        // not ours to send, nor to write over
        const std::string l_strHere = l_oHere.m_bFound ? f_PrintOf(l_oHere) : std::string();
        if (!l_strHere.empty() && l_strHere == l_oFile.m_strPrint) f_Base(l_iSlot) = l_strHere;
        const eCloudStep l_eStep = f_CloudStep(l_strHere, l_oFile.m_strPrint, f_Base(l_iSlot));
        if (l_eStep == eCloudStep::Nothing) continue;
        m_iLeft++;
        if (l_eStep == eCloudStep::Upload) f_Upload(l_iSlot, l_oHere, l_strHere, l_oFile.m_strId);
        else f_Download(l_iSlot, l_oFile, l_eStep == eCloudStep::Ask);
    }
    f_Done(l_eE);
}

void cCloudSave::f_Upload(int l_iSlot, const sStoredSave& l_oHere, const std::string& l_strPrint, const std::string& l_strId) {
    f_Do([this, l_iSlot, l_strPrint, l_strId, l_strPack = f_PackSave(l_oHere)]() -> std::function<void()> {
        const eCloudError l_eE = m_upDrive->f_Put({l_strId, f_NameOf(l_iSlot), l_strPrint, g_iSlotSaveVersion}, l_strPack);
        return [this, l_eE, l_iSlot, l_strPrint] {
            if (l_eE == eCloudError::None) f_Base(l_iSlot) = l_strPrint;
            f_Done(l_eE);
        };
    });
}

void cCloudSave::f_Download(int l_iSlot, const sCloudFile& l_oFile, bool l_bAsk) {
    f_Do([this, l_iSlot, l_oFile, l_bAsk]() -> std::function<void()> {
        std::string l_strText;
        const eCloudError l_eE = m_upDrive->f_Get(l_oFile.m_strId, l_strText);
        return [this, l_eE, l_iSlot, l_oFile, l_bAsk, l_strText] {
            sCloudChoice l_oC;
            l_oC.m_iSlot = l_iSlot;
            l_oC.m_strCloudPrint = l_oFile.m_strPrint;
            if (l_eE != eCloudError::None) { f_Done(l_eE); return; }
            if (!f_UnpackSave(l_strText, l_oC.m_oCloud) || f_PrintOf(l_oC.m_oCloud) != l_oFile.m_strPrint) {
                fprintf(stderr, "[cloud] slot %d in the cloud is damaged\n", l_iSlot);
                f_Done(eCloudError::Refused);
                return;
            }
            l_oC.m_oHere = m_oHooks.m_fnRead(l_iSlot);
            const bool l_bWentOn = l_oC.m_oHere.m_bFound && f_PrintOf(l_oC.m_oHere) != f_Base(l_iSlot);   // also while it was downloaded
            eCloudError l_eTaken = eCloudError::None;
            if (l_bAsk || l_bWentOn || m_oHooks.m_fnInUse(l_iSlot)) m_vChoices.push_back(std::move(l_oC));
            else if (!f_Take(l_iSlot, l_oC.m_oCloud, l_oC.m_strCloudPrint)) l_eTaken = eCloudError::Refused;
            f_Done(l_eTaken);
        };
    });
}

// The cloud's save into the slot, the one that was there put aside
bool cCloudSave::f_Take(int l_iSlot, const sStoredSave& l_oCloud, const std::string& l_strPrint) {
    if (const sStoredSave l_oHere = m_oHooks.m_fnRead(l_iSlot); l_oHere.m_bFound) m_oHooks.m_fnKeep(l_iSlot, l_oHere);
    if (!m_oHooks.m_fnWrite(l_iSlot, l_oCloud)) return false;
    f_Base(l_iSlot) = l_strPrint;
    m_oHooks.m_fnTaken(l_iSlot);
    return true;
}

void cCloudSave::f_Done(eCloudError l_eE) {
    if (l_eE != eCloudError::None) m_eRound = l_eE;
    if (--m_iLeft > 0) return;
    m_eError = m_eRound;
    m_eState = m_eRound == eCloudError::SignedOut ? eCloudState::SignedOut : eCloudState::Ready;
    if (m_eRound == eCloudError::SignedOut) { m_strSealed.clear(); m_oClock.f_Stop(); }   // (what was last the same stays known: the same account again asks nothing)
    else if (m_eRound == eCloudError::None) m_strLastSync = f_NowStamp();
    else m_oClock.f_Changed(m_i64NowMs);      // later again
    f_SaveState();
}

// ---- the two sides went on apart ----

void cCloudSave::f_Choose(int64_t l_i64NowMs, bool l_bCloud) {
    if (m_vChoices.empty()) return;
    const sCloudChoice l_oC = std::move(m_vChoices.front());
    m_vChoices.pop_front();
    if (l_bCloud) { if (!f_Take(l_oC.m_iSlot, l_oC.m_oCloud, l_oC.m_strCloudPrint)) m_eError = eCloudError::Refused; }
    else {
        m_oHooks.m_fnKeep(l_oC.m_iSlot, l_oC.m_oCloud);
        f_Base(l_oC.m_iSlot) = l_oC.m_strCloudPrint;   // the cloud's is known and passed by: this device's goes over it now
        m_oClock.f_AtOnce(l_i64NowMs);
    }
    f_SaveState();
}

void cCloudSave::f_Later() { if (!m_vChoices.empty()) m_vChoices.pop_front(); }

void cCloudSave::f_Close(int l_iMaxMs) {
    const auto l_oStart = std::chrono::steady_clock::now();
    const auto l_fnLeft = [&] { return std::chrono::steady_clock::now() - l_oStart < std::chrono::milliseconds(l_iMaxMs); };
    if (m_eState == eCloudState::Syncing || (m_eState == eCloudState::Ready && m_oClock.f_Waits())) {
        if (m_oClock.f_Waits()) m_oClock.f_AtOnce(0);
        do {
            f_Update(m_i64NowMs);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        } while (l_fnLeft() && m_eError == eCloudError::None && (m_eState == eCloudState::Syncing || m_oClock.f_Waits()));
    }
}

}  // namespace toms
