// downloads.h -- the web build's files downloaded when the game first needs them (docs/engine/26_WEB_DOWNLOAD_ON_DEMAND.md).
//
// The web package (toms_game.data) holds only the core: the data, the UI, what the title and the main screen show.
// Every other file is on the server as itself, listed in files.json (tools/web/file_plan.py): its md5 and size, and
// which files each part of the game needs ("needs": "floor", "battle", "look.<name>", "foe.<enemy id>", "item.<id>").
//
//   Downloads l_oDl;  l_oDl.f_Start(list, "/assets", "/dlcache", std::make_unique<WebSource>(), true);
//   l_oDl.f_Request(l_oDl.f_Missing(l_oDl.f_Need({"floor", "look.forest"})));   // the floor's files
//   ... each frame: l_oDl.f_Update(dt);  while l_oDl.f_Busy(): a box with l_oDl.f_Progress()
//
// A file is used from the cache when the cache holds it with the md5 the list gives; otherwise it is downloaded as
// "assets/<path>?h=<md5>" (the md5 in the URL: the browser's cache cannot hand back an old copy), its size and md5 are
// checked, it is kept in the cache with its md5 (IndexedDB on the web, /dlcache), and it appears at its own path under
// the media root, so every loader reads it unchanged. The cache drops what the list no longer names.
//
// vfs.h asks f_Allow before every read (g_pfnVfsAllow): a listed file that is not here yet fails like a missing file,
// and is downloaded. A read no request asked for is a file the tool missed: it is reported (f_TakeUnlisted).
//
// Main thread only, except f_Allow (any thread: the 3D stages load on a worker).
#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

namespace toms::dl {

struct sFileEntry {
    std::string m_strMd5;
    uint64_t m_u64Bytes = 0;
};

// files.json
struct sFileList {
    int m_iVersion = 0;
    std::map<std::string, sFileEntry> m_mapFiles;                    // a path under the media root ("anim/x.anim")
    std::map<std::string, std::vector<std::string>> m_mapNeeds;     // a part of the game -> the files it needs
    // The files' other copies (docs/engine/32 §7), by quality and device: "small.webp" (every device), "small.astc" and
    // "high.astc" (a GPU that reads ASTC) -> {"atlas/x.webp": "atlas/x.small-astc.ktxz"}. The listed file itself is the
    // high quality one; a file a map does not name is the same there.
    std::map<std::string, std::map<std::string, std::string>> m_mapVariants;
    bool f_Parse(const std::string& l_strJson, std::string* l_pError = nullptr);
    const sFileEntry* f_Find(const std::string& l_strRel) const;
};

// Where the files come from.
class cSource {
public:
    virtual ~cSource() = default;
    using ProgressFn = std::function<void(uint64_t l_u64BytesSoFar)>;
    using DoneFn = std::function<void(bool l_bOk, std::string l_strBytes, std::string l_strError)>;
    // Starts getting one file. Both callbacks run on the main thread: from f_Update, or the browser's event loop.
    virtual void f_Fetch(const std::string& l_strRel, const sFileEntry& l_oE, ProgressFn l_fnProgress, DoneFn l_fnDone) = 0;
    virtual void f_Update(int l_iDtMs) { (void)l_iDtMs; }
};

// A folder laid out like the server (<dir>/assets/<path>), read after a delay as if downloaded: the Windows stream
// test (--stream-test) and the unit test. A file missing there fails like a broken download.
class cFolderSource : public cSource {
public:
    cFolderSource(std::string l_strDir, int l_iMsPerFile, double l_dBytesPerSec);
    void f_Fetch(const std::string& l_strRel, const sFileEntry& l_oE, ProgressFn l_fnProgress, DoneFn l_fnDone) override;
    void f_Update(int l_iDtMs) override;

private:
    struct sJob {
        std::string m_strRel;
        uint64_t m_u64Bytes = 0;
        int m_iMs = 0, m_iTotalMs = 1;
        ProgressFn m_fnProgress;
        DoneFn m_fnDone;
    };
    std::string m_strDir;
    int m_iMsPerFile;
    double m_dBytesPerSec;
    std::vector<sJob> m_vJobs;
};

#if defined(__EMSCRIPTEN__)
// The page's server: emscripten_fetch of "<base>assets/<path>?h=<md5>" (base: the page's folder).
class cWebSource : public cSource {
public:
    explicit cWebSource(std::string l_strBase = std::string()) : m_strBase(std::move(l_strBase)) {}
    void f_Fetch(const std::string& l_strRel, const sFileEntry& l_oE, ProgressFn l_fnProgress, DoneFn l_fnDone) override;

private:
    std::string m_strBase;
};
#endif

struct sProgress {
    int m_iFiles = 0, m_iFilesDone = 0;                 // this batch (since the downloads were last idle)
    uint64_t m_u64Bytes = 0, m_u64BytesDone = 0;
    std::string m_strCurrent;                           // the file on its way now ("" when none)
    uint64_t m_u64CurrentBytes = 0;
    bool m_bFailed = false;                             // a file failed 3 times: f_Retry() tries again
    std::string m_strFailedFile, m_strError;
};

class cDownloads {
public:
    cDownloads();
    ~cDownloads();
    cDownloads(const cDownloads&) = delete;
    cDownloads& operator=(const cDownloads&) = delete;

    // mediaRoot: the folder the game reads assets/media at ("/assets" on the web). cacheDir: where downloads are kept.
    // materialize: write each downloaded file under the media root (the web); false: the file is there already, only
    // its arrival is waited for (the stream test: what is not on disk, a page's ASTC copy, is read from cacheDir).
    // Installs the vfs.h hook; the cache is read by f_LoadCache (the web: once IndexedDB has been loaded).
    void f_Start(sFileList l_oList, std::string l_strMediaRoot, std::string l_strCacheDir, std::unique_ptr<cSource> l_upSource,
                 bool l_bMaterialize);
    void f_Stop();                                       // the hook removed (the game going away)
    // The quality of what is downloaded from now on (Settings > Download quality, docs/engine/32 §7), and whether this
    // GPU reads ASTC: they choose one of the list's "variants". A quality the list has not is the high one. The cache
    // keeps the files of every quality: a choice made again finds the files it has, and only the missing ones come.
    void f_SetQuality(const std::string& l_strQuality, bool l_bAstc);
    bool f_Astc() const { return m_bAstc; }
    // Held: files are asked for but none is started (the title, until its quality question is answered). f_SetQuality
    // drops what was asked for and not started: it was of the quality before, so the game asks again.
    void f_Hold(bool l_bHold) { m_bHeld = l_bHold; }
    // Files here or on their way that the chosen quality reads another copy of (a check: 0 on a first download).
    int f_OtherQualityFiles() const;
    bool f_HasQualities() const { return !m_oList.m_mapVariants.empty(); }
    const std::string& f_VariantName() const { return m_strVariant; }   // "" = the listed files themselves
    // A file as the chosen quality has it (its copy), else itself.
    std::string f_Variant(const std::string& l_strRel) const;
    // vfs.h's redirect (g_pfnVfsRedirect): the file's copy in the chosen quality is read in its place.
    bool f_Redirect(const std::string& l_strPath, std::string& l_strOut) const;
    bool f_Active() const { return m_bActive; }
    // Reads the cache: the files it holds with the list's md5 count as here, the rest is deleted. Then ready.
    void f_LoadCache();
    bool f_Ready() const { return m_bReady; }
    const sFileList& f_List() const { return m_oList; }

    // The files of these parts of the game ("floor", "look.forest", ...), each once; a part the list has not is none.
    std::vector<std::string> f_Need(const std::vector<std::string>& l_vParts) const;
    // Of these files, the listed ones not here yet. Before f_Ready, every listed one.
    std::vector<std::string> f_Missing(const std::vector<std::string>& l_vRels) const;
    bool f_Has(const std::string& l_strRel) const;
    // Starts downloading these (each once; ones already here or on their way are skipped).
    void f_Request(const std::vector<std::string>& l_vRels);
    // The same at once, even while the downloads are held (the player asked for this file himself: the title's song).
    void f_RequestNow(const std::vector<std::string>& l_vRels);
    // Of these files only: how many are here, their bytes, whether one failed.
    sProgress f_ProgressOf(const std::vector<std::string>& l_vRels) const;
    bool f_Busy() const;                                 // something asked for is still on its way (or waiting for ready)
    sProgress f_Progress() const;
    void f_Retry();                                      // the failed files again
    void f_Update(int l_iDtMs);
    // How many files arrived since the last call (the game then retries the resources that failed without them).
    int f_TakeArrived();
    // The reads of a listed file no request had asked for: files the tool did not list for what read them.
    std::vector<std::string> f_TakeUnlisted();

    // vfs.h's hook (g_pfnVfsAllow): false = a listed file not here yet (the read fails; it is requested).
    bool f_Allow(const std::string& l_strPath);
    // A path as a path under the media root ("" when it is not under it). The .png of a page the list has as .webp
    // is that .webp.
    std::string f_RelOf(const std::string& l_strPath) const;

private:
    struct sPending {
        int m_iTries = 0;
        int m_iWaitMs = 0;          // before the next try
        bool m_bInFlight = false;
        uint64_t m_u64Got = 0;
        uint64_t m_u64Serial = 0;   // the order it started in (the newest is "current")
    };
    std::string f_VariantFor(const std::string& l_strQuality) const;   // the "variants" key for it on this device
    void f_StartFetch(const std::string& l_strRel);
    void f_Arrived(const std::string& l_strRel, const std::string& l_strBytes);
    void f_SaveIndex() const;
    void f_RequestLocked(const std::string& l_strRel);

    sFileList m_oList;
    std::string m_strMediaRoot, m_strMediaKey, m_strCacheDir, m_strVariant;
    bool m_bAstc = false, m_bHeld = false;
    std::unique_ptr<cSource> m_upSource;
    bool m_bMaterialize = false, m_bActive = false, m_bReady = false;
    mutable std::mutex m_oMutex;                          // m_setHave, m_mapPending, m_vQueue, m_vUnlisted (f_Allow)
    std::set<std::string> m_setHave;
    std::map<std::string, sPending> m_mapPending;
    std::vector<std::string> m_vQueue;                   // asked for, not started
    std::vector<std::string> m_vUnlisted;
    std::set<std::string> m_setNow;                      // asked for at once: started while the rest is held
    std::set<std::string> m_setFailed;                   // failed 3 times
    std::string m_strFailedError;
    int m_iArrived = 0;
    uint64_t m_u64Serial = 0;
    int m_iBatchFiles = 0, m_iBatchDone = 0;
    uint64_t m_u64BatchBytes = 0, m_u64BatchDoneBytes = 0;
    bool m_bDirty = false;                               // the cache changed: its index and IndexedDB are written when idle
    std::shared_ptr<bool> m_spAlive;                     // callbacks after the object is gone do nothing
};

// The one the vfs hook reads (set by f_Start, cleared by f_Stop).
cDownloads* f_Current();

}  // namespace toms::dl
