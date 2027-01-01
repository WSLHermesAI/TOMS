// actor_models.h -- the .glb files the 3D fighters are made of, read once each and shared (docs/engine/29_3D_HERO.md §4).
//
// Reading never stops the game: f_Get starts a file on a worker thread and answers null until it is there (the fighter is drawn in
// 2D meanwhile). A scripted run waits (f_SetWait), so its pictures never depend on the disk's speed.
#pragma once

#include <functional>
#include <future>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace toms {
namespace gltf { struct sModel; }

class cActorModels {
public:
    using Model = std::shared_ptr<const gltf::sModel>;
    ~cActorModels();
    // How a path under assets/media becomes a file's
    void f_SetResolve(std::function<std::string(const std::string&)> l_fnResolve) { m_fnResolve = std::move(l_fnResolve); }
    void f_SetWait(bool l_bWait) { m_bWait = l_bWait; }
    Model f_Get(const std::string& l_strPath);                 // null: still on its way, or it does not load (f_Failed)
    bool f_Ready(const std::vector<std::string>& l_vPaths);    // every one there (asked for, if not yet)
    bool f_Failed(const std::string& l_strPath) const;         // (its reason once in the log)
    bool f_Here(const std::string& l_strPath) const;           // on the disk (the web: downloaded)
    void f_RetryFailed();                                      // those that did not load are read again when next asked for (the web: their files arrived)

    // The files no actor holds and nobody asked for during the last l_dIdleS seconds, but those of l_setKeep (the scene's own); how many.
    // Call it about once a second (engine/memory_keeper.h; docs/engine/33_MEMORY.md)
    int f_ReleaseIdle(double l_dNowS, double l_dIdleS, const std::set<std::string>& l_setKeep);

private:
    struct sFile {
        std::future<Model> m_oComing;
        Model m_spModel;
        bool m_bFailed = false;
        bool m_bAsked = true;       // since the last f_ReleaseIdle
        double m_dUsedS = 0.0;
    };
    static Model f_Read(const std::string& l_strFile);
    std::function<std::string(const std::string&)> m_fnResolve;
    std::map<std::string, sFile> m_mapFiles;
    bool m_bWait = false;
};

}  // namespace toms
