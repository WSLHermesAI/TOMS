#include "gltf_clip_import.h"

#include "gltf_model.h"

#include "json.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace toms::gltf {

namespace fs = std::filesystem;
using nlohmann::json;

namespace {

std::string f_NameOf(const std::string& l_strFile) { return fs::u8path(l_strFile).filename().u8string(); }

// The JSON of a .gltf, or the first chunk of a .glb; discarded when it is neither.
json f_Contents(const std::string& l_strFile) {
    std::ifstream l_oF(fs::u8path(l_strFile), std::ios::binary);
    char l_arrHead[20] = {};
    std::string l_strText;
    if (l_oF.read(l_arrHead, sizeof(l_arrHead)) && std::memcmp(l_arrHead, "glTF", 4) == 0) {
        uint32_t l_uLong = 0;
        std::memcpy(&l_uLong, l_arrHead + 12, 4);
        if (l_uLong > (256u << 20)) return json(json::value_t::discarded);   // no list of contents is that long: a broken file
        l_strText.resize(l_uLong);
        l_oF.read(&l_strText[0], (std::streamsize)l_uLong);
    } else {
        l_oF.clear();
        l_oF.seekg(0);
        l_strText.assign(std::istreambuf_iterator<char>(l_oF), std::istreambuf_iterator<char>());
    }
    return json::parse(l_strText, nullptr, false);
}

bool f_Any(const json& l_jFile, const char* l_pszList) {
    const auto l_itL = l_jFile.find(l_pszList);
    return l_itL != l_jFile.end() && l_itL->is_array() && !l_itL->empty();
}

// A fighter's own field, or the one of the fighter it is based on.
std::string f_Inherited(const json& l_jActors, const std::string& l_strActor, const char* l_pszField) {
    std::string l_strName = l_strActor;
    for (int l_iDeep = 0; l_iDeep < 16; l_iDeep++) {   // (a ring of bases ends here)
        const auto l_itA = l_jActors.find(l_strName);
        if (l_itA == l_jActors.end() || !l_itA->is_object()) break;
        if (const auto l_itF = l_itA->find(l_pszField); l_itF != l_itA->end()) return l_itF->is_string() ? l_itF->get<std::string>() : std::string();
        const auto l_itB = l_itA->find("base");
        if (l_itB == l_itA->end() || !l_itB->is_string()) break;
        l_strName = l_itB->get<std::string>();
    }
    return {};
}

}  // namespace

bool f_ImportClips(const std::string& l_strFile, sModel& l_oModel, sClipImport& l_oImport, std::string& l_strSaid) {
    const std::string l_strName = f_NameOf(l_strFile);
    sModel l_oClips;
    std::string l_strWhy;
    if (!f_LoadModel(l_strFile, l_oClips, &l_strWhy)) {
        l_strSaid = l_strName + ": " + l_strWhy;
        return false;
    }
    if (l_oClips.m_vAnimations.empty()) {
        l_strSaid = l_strName + " has no animation in it.";
        return false;
    }
    std::vector<std::string> l_vMissing;
    std::vector<sAnimation> l_vNew = f_ClipsFor(l_oClips, l_oModel, &l_vMissing);
    l_vNew.erase(std::remove_if(l_vNew.begin(), l_vNew.end(), [](const sAnimation& l_oA) { return l_oA.m_vChannels.empty(); }), l_vNew.end());
    if (l_vNew.empty()) {
        l_strSaid = l_strName + ": this model has none of the bones it moves (they are matched by name).";
        return false;
    }
    if (l_oImport.m_strFile.empty()) l_oImport.m_nOwn = l_oModel.m_vAnimations.size();
    l_oModel.m_vAnimations.resize(l_oImport.m_nOwn);
    l_oImport.m_strFile = l_strFile;
    l_strSaid = std::to_string(l_vNew.size()) + " animations from " + l_strName;
    if (!l_vMissing.empty()) l_strSaid += "; " + std::to_string(l_vMissing.size()) + " of its bones are not in this model (" + l_vMissing[0] + ", ...)";
    for (sAnimation& l_oA : l_vNew) l_oModel.m_vAnimations.push_back(std::move(l_oA));
    return true;
}

bool f_HoldsOnlyClips(const sModel& l_oModel) { return l_oModel.m_vMeshes.empty() && !l_oModel.m_vAnimations.empty(); }

bool f_HoldsOnlyClips(const std::string& l_strFile) {
    const json l_jFile = f_Contents(l_strFile);
    return l_jFile.is_object() && f_Any(l_jFile, "animations") && !f_Any(l_jFile, "meshes");
}

std::vector<std::string> f_ClipFilesFor(const std::string& l_strModelFile) {
    std::vector<std::string> l_vOut;
    std::error_code l_oEc;
    const fs::path l_oModel = fs::absolute(fs::u8path(l_strModelFile), l_oEc).lexically_normal();
    const fs::path l_oMedia = l_oModel.parent_path().parent_path();
    std::ifstream l_oF(l_oMedia.parent_path() / "data" / "actors3d.json", std::ios::binary);
    if (l_oEc || !l_oF) return l_vOut;
    const json l_jBook = json::parse(l_oF, nullptr, false);
    if (!l_jBook.is_object() || !l_jBook.contains("actors") || !l_jBook["actors"].is_object()) return l_vOut;
    const json& l_jActors = l_jBook["actors"];
    const std::string l_strWanted = l_oModel.parent_path().filename().u8string() + "/" + l_oModel.filename().u8string();
    auto l_fnTake = [&](const std::string& l_strModel, const std::string& l_strClips) {
        if (l_strModel != l_strWanted || l_strClips.empty()) return;
        const fs::path l_oClips = (l_oMedia / fs::u8path(l_strClips)).lexically_normal();
        const std::string l_strPath = l_oClips.u8string();
        if (fs::exists(l_oClips, l_oEc) && std::find(l_vOut.begin(), l_vOut.end(), l_strPath) == l_vOut.end()) l_vOut.push_back(l_strPath);
    };
    for (const auto& [l_strActor, l_jA] : l_jActors.items()) {
        l_fnTake(f_Inherited(l_jActors, l_strActor, "model"), f_Inherited(l_jActors, l_strActor, "clips"));
        if (!l_jA.is_object() || !l_jA.contains("attach") || !l_jA["attach"].is_array()) continue;
        for (const json& l_jT : l_jA["attach"])   // what it holds: the bow has clips of its own
            if (l_jT.is_object()) l_fnTake(l_jT.value("model", std::string()), l_jT.value("clips", std::string()));
    }
    return l_vOut;
}

}  // namespace toms::gltf
