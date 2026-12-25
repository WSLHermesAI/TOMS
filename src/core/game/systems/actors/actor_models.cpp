// actor_models.cpp -- see actor_models.h.
#include "actor_models.h"

#include "gltf_model.h"
#include "vfs.h"

#include <chrono>
#include <cstdio>
#include <iterator>

namespace toms {

cActorModels::~cActorModels() {
    for (auto& l_pairF : m_mapFiles) if (l_pairF.second.m_oComing.valid()) l_pairF.second.m_oComing.wait();
}

cActorModels::Model cActorModels::f_Read(const std::string& l_strFile) {
    std::string l_strBytes, l_strWhy = "cannot read it";
    auto l_spM = std::make_shared<gltf::sModel>();
    if (f_VfsReadAll(l_strFile, l_strBytes) && gltf::f_LoadModelFromMemory(l_strBytes.data(), l_strBytes.size(), std::string(), *l_spM, &l_strWhy)) return l_spM;
    std::fprintf(stderr, "[actor] %s: %s\n", l_strFile.c_str(), l_strWhy.c_str());
    return nullptr;
}

cActorModels::Model cActorModels::f_Get(const std::string& l_strPath) {
    if (l_strPath.empty()) return nullptr;
    sFile& l_oF = m_mapFiles[l_strPath];
    if (l_oF.m_spModel || l_oF.m_bFailed) return l_oF.m_spModel;
    if (!l_oF.m_oComing.valid()) {
        if (!f_Here(l_strPath)) { l_oF.m_bFailed = true; return nullptr; }   // (the web: tried again when files arrive, f_RetryFailed)
        const std::string l_strFile = m_fnResolve ? m_fnResolve(l_strPath) : l_strPath;
#if defined(__EMSCRIPTEN__) && !defined(__EMSCRIPTEN_PTHREADS__)
        l_oF.m_oComing = std::async(std::launch::deferred, &cActorModels::f_Read, l_strFile);   // (no threads there: read now)
#else
        l_oF.m_oComing = std::async(std::launch::async, &cActorModels::f_Read, l_strFile);
#endif
    }
    if (!m_bWait && l_oF.m_oComing.wait_for(std::chrono::seconds(0)) == std::future_status::timeout) return nullptr;
    l_oF.m_spModel = l_oF.m_oComing.get();
    l_oF.m_bFailed = !l_oF.m_spModel;
    return l_oF.m_spModel;
}

bool cActorModels::f_Ready(const std::vector<std::string>& l_vPaths) {
    bool l_bAll = !l_vPaths.empty();
    for (const std::string& l_strP : l_vPaths) l_bAll = f_Get(l_strP) != nullptr && l_bAll;
    return l_bAll;
}

bool cActorModels::f_Here(const std::string& l_strPath) const { return f_VfsExists(m_fnResolve ? m_fnResolve(l_strPath) : l_strPath); }

void cActorModels::f_RetryFailed() {
    for (auto l_itF = m_mapFiles.begin(); l_itF != m_mapFiles.end();) l_itF = l_itF->second.m_bFailed ? m_mapFiles.erase(l_itF) : std::next(l_itF);
}

bool cActorModels::f_Failed(const std::string& l_strPath) const {
    const auto l_itF = m_mapFiles.find(l_strPath);
    return l_itF != m_mapFiles.end() && l_itF->second.m_bFailed;
}

}  // namespace toms
