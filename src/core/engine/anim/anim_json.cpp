// anim_json.cpp -- a .anim file (or one node of it) read from JSON and written back.
#include "anim_clip.h"

#include <json.hpp>

#include <algorithm>

using nlohmann::json;

namespace toms::anim {

namespace {

json f_Vec(const glm::vec2& l_v2V) { return json::array({l_v2V.x, l_v2V.y}); }
json f_Vec(const glm::vec3& l_v3V) { return json::array({l_v3V.x, l_v3V.y, l_v3V.z}); }
json f_Vec(const glm::vec4& l_v4V) { return json::array({l_v4V.x, l_v4V.y, l_v4V.z, l_v4V.w}); }
json f_EaseToJson(const sEase& l_oE) {
    if (l_oE.m_iKind == sEase::m_iBezier) return json::array({l_oE.m_arrBezier[0], l_oE.m_arrBezier[1], l_oE.m_arrBezier[2], l_oE.m_arrBezier[3]});
    return f_EaseName(l_oE);
}

template <class T, class F> json f_KeysToJson(const std::vector<sKey<T>>& l_vKeys, F l_oValue, bool l_bEased) {
    json l_jA = json::array();
    for (const sKey<T>& l_oK : l_vKeys) {
        json l_jO{{"t", l_oK.m_fT}, {"v", l_oValue(l_oK.m_oV)}};
        if (l_bEased && !l_oK.m_oEase.f_IsLinear()) l_jO["ease"] = f_EaseToJson(l_oK.m_oEase);
        l_jA.push_back(l_jO);
    }
    return l_jA;
}

json f_NodeToJson(const sNode& l_oN) {
    json l_jJ;
    l_jJ["name"] = l_oN.m_strName;
    if (!l_oN.m_strSprite.empty()) l_jJ["sprite"] = l_oN.m_strSprite;
    if (l_oN.m_v3Pos != glm::vec3(0)) l_jJ["pos"] = f_Vec(l_oN.m_v3Pos);
    if (l_oN.m_v3Rot != glm::vec3(0)) l_jJ["rot"] = f_Vec(l_oN.m_v3Rot);
    if (l_oN.m_v3Scale != glm::vec3(1)) l_jJ["scale"] = f_Vec(l_oN.m_v3Scale);
    if (l_oN.m_v4Color != glm::vec4(1)) l_jJ["color"] = f_Vec(l_oN.m_v4Color);
    if (!l_oN.m_bVisible) l_jJ["visible"] = false;
    if (l_oN.m_bHasPivot) l_jJ["pivot"] = f_Vec(l_oN.m_v2Pivot);
    if (l_oN.m_iOrder != 0) l_jJ["order"] = l_oN.m_iOrder;
    if (l_oN.m_eBlend == eBlend::Add) l_jJ["blend"] = "add";
    if (!l_oN.m_bInheritColor) l_jJ["inheritColor"] = false;
    if (l_oN.m_bLoop) l_jJ["loop"] = true;
    if (!l_oN.m_bStayAtLastFrame) l_jJ["stayAtLastFrame"] = false;
    if (l_oN.m_arrLattice[0] >= 2 || l_oN.m_arrLattice[1] >= 2) l_jJ["lattice"] = {l_oN.f_LatticeCols(), l_oN.f_LatticeRows()};
    if (l_oN.f_HasMeshGrid()) l_jJ["meshGrid"] = {l_oN.m_arrMeshGrid[0], l_oN.m_arrMeshGrid[1]};
    if (l_oN.f_HasFx()) {
        json l_jFx{{"shader", f_FxShaderName(l_oN.m_oFx.m_eShader)}};
        if (l_oN.m_oFx.m_v4Params != glm::vec4(0)) l_jFx["params"] = f_Vec(l_oN.m_oFx.m_v4Params);
        if (l_oN.m_oFx.m_v4Color != glm::vec4(1)) l_jFx["color"] = f_Vec(l_oN.m_oFx.m_v4Color);
        l_jJ["fx"] = l_jFx;
    }
    if (l_oN.f_HasTrail()) {
        json l_jTr{{"count", l_oN.m_oTrail.m_iCount}, {"gap", l_oN.m_oTrail.m_fGap}, {"color", f_Vec(l_oN.m_oTrail.m_v4Color)}};
        if (l_oN.m_oTrail.m_bAdditive) l_jTr["blend"] = "add";
        l_jJ["trail"] = l_jTr;
    }
    if (l_oN.f_Skinned()) {
        json l_jSkin{{"bones", l_oN.m_vSkinBones}};
        if (l_oN.m_vSkinWeights.empty()) {
            l_jSkin["weights"] = "auto";
        } else {   // per vertex [bone, weight, ...], the zero weights left out
            json l_jW = json::array();
            for (size_t l_nV = 0; l_nV + 2 * g_iSkinInfluences <= l_oN.m_vSkinWeights.size(); l_nV += 2 * g_iSkinInfluences) {
                json l_jOne = json::array();
                for (int l_iK = 0; l_iK < g_iSkinInfluences; l_iK++)
                    if (l_oN.m_vSkinWeights[l_nV + 2 * l_iK + 1] != 0.0f) { l_jOne.push_back((int)l_oN.m_vSkinWeights[l_nV + 2 * l_iK]); l_jOne.push_back(l_oN.m_vSkinWeights[l_nV + 2 * l_iK + 1]); }
                l_jW.push_back(l_jOne);
            }
            l_jSkin["weights"] = l_jW;
        }
        l_jJ["skin"] = l_jSkin;
    }
    json l_jTr = json::object();
    auto l_fnV3 = [](const glm::vec3& l_v3V) { return f_Vec(l_v3V); };
    auto l_fnV4 = [](const glm::vec4& l_v4V) { return f_Vec(l_v4V); };
    auto l_fnS = [](const std::string& l_strV) { return json(l_strV); };
    auto l_fnB = [](bool l_bV) { return json(l_bV); };
    if (!l_oN.m_vPosKeys.empty()) l_jTr["pos"] = f_KeysToJson(l_oN.m_vPosKeys, l_fnV3, true);
    if (!l_oN.m_vRotKeys.empty()) l_jTr["rot"] = f_KeysToJson(l_oN.m_vRotKeys, l_fnV3, true);
    if (!l_oN.m_vScaleKeys.empty()) l_jTr["scale"] = f_KeysToJson(l_oN.m_vScaleKeys, l_fnV3, true);
    if (!l_oN.m_vColorKeys.empty()) l_jTr["color"] = f_KeysToJson(l_oN.m_vColorKeys, l_fnV4, true);
    if (!l_oN.m_vSpriteKeys.empty()) l_jTr["sprite"] = f_KeysToJson(l_oN.m_vSpriteKeys, l_fnS, false);
    if (!l_oN.m_vVisibleKeys.empty()) l_jTr["visible"] = f_KeysToJson(l_oN.m_vVisibleKeys, l_fnB, false);
    if (!l_oN.m_vEventKeys.empty()) l_jTr["event"] = f_KeysToJson(l_oN.m_vEventKeys, l_fnS, false);
    if (!l_oN.m_vFxKeys.empty()) l_jTr["fx"] = f_KeysToJson(l_oN.m_vFxKeys, l_fnV4, true);
    if (!l_oN.m_vTrailKeys.empty()) l_jTr["trail"] = f_KeysToJson(l_oN.m_vTrailKeys, [](float l_fV) { return json(l_fV); }, true);
    if (!l_oN.m_vDeformKeys.empty()) {   // only the points that move: {"5": [0, -2], ...}
        auto l_fnD = [](const Deform& l_mapV) {
            json l_jO = json::object();
            for (const auto& [l_iI, l_v2Off] : l_mapV) l_jO[std::to_string(l_iI)] = f_Vec(l_v2Off);
            return l_jO;
        };
        l_jTr["deform"] = f_KeysToJson(l_oN.m_vDeformKeys, l_fnD, true);
    }
    if (!l_jTr.empty()) l_jJ["tracks"] = l_jTr;
    if (!l_oN.m_vChildren.empty()) {
        l_jJ["children"] = json::array();
        for (const sNode& l_oC : l_oN.m_vChildren) l_jJ["children"].push_back(f_NodeToJson(l_oC));
    }
    return l_jJ;
}

glm::vec2 f_ToVec2(const json& l_jJ) { return {l_jJ.at(0).get<float>(), l_jJ.at(1).get<float>()}; }
// [x, y, z]; a version 1 [x, y] gets z = `z`.
glm::vec3 f_ToVec3(const json& l_jJ, float l_fZ) {
    return {l_jJ.at(0).get<float>(), l_jJ.at(1).get<float>(), l_jJ.size() > 2 ? l_jJ.at(2).get<float>() : l_fZ};
}
glm::vec3 f_ToPos(const json& l_jJ) { return f_ToVec3(l_jJ, 0.0f); }
glm::vec3 f_ToScale(const json& l_jJ) { return f_ToVec3(l_jJ, 1.0f); }
// [x, y, z] degrees; a version 1 number is the z (screen-plane) rotation.
glm::vec3 f_ToRot(const json& l_jJ) { return l_jJ.is_number() ? glm::vec3(0, 0, l_jJ.get<float>()) : f_ToVec3(l_jJ, 0.0f); }
glm::vec4 f_ToVec4(const json& l_jJ) { return {l_jJ.at(0).get<float>(), l_jJ.at(1).get<float>(), l_jJ.at(2).get<float>(), l_jJ.at(3).get<float>()}; }

void f_EaseFromJson(const json& l_jJ, sEase& l_oE, const std::string& l_strWhere) {
    if (l_jJ.is_string()) {
        if (!f_ParseEase(l_jJ.get<std::string>(), l_oE)) throw std::runtime_error(l_strWhere + ": unknown ease '" + l_jJ.get<std::string>() + "'");
    } else if (l_jJ.is_array() && l_jJ.size() == 4) {
        l_oE.m_iKind = sEase::m_iBezier;
        for (int l_iI = 0; l_iI < 4; l_iI++) l_oE.m_arrBezier[l_iI] = l_jJ[l_iI].get<float>();
    } else {
        throw std::runtime_error(l_strWhere + ": ease must be a name or [x1, y1, x2, y2]");
    }
}

template <class T, class F>
void f_KeysFromJson(const json& l_jTracks, const char* l_pszChannel, std::vector<sKey<T>>& l_vOut, F l_oValue, const std::string& l_strWhere) {
    if (!l_jTracks.contains(l_pszChannel)) return;
    for (const json& l_jK : l_jTracks[l_pszChannel]) {
        sKey<T> l_oKey;
        l_oKey.m_fT = l_jK.at("t").get<float>();
        l_oKey.m_oV = l_oValue(l_jK.at("v"));
        if (l_jK.contains("ease")) f_EaseFromJson(l_jK["ease"], l_oKey.m_oEase, l_strWhere + "." + l_pszChannel);
        l_vOut.push_back(l_oKey);
    }
    std::stable_sort(l_vOut.begin(), l_vOut.end(), [](const sKey<T>& l_oA, const sKey<T>& l_oB) { return l_oA.m_fT < l_oB.m_fT; });
}

void f_NodeFromJson(const json& l_jJ, sNode& l_oN, const std::string& l_strWhere) {
    l_oN.m_strName = l_jJ.value("name", std::string());
    const std::string l_strHere = l_strWhere + "/" + l_oN.m_strName;
    l_oN.m_strSprite = l_jJ.value("sprite", std::string());
    if (l_jJ.contains("pos")) l_oN.m_v3Pos = f_ToPos(l_jJ["pos"]);
    if (l_jJ.contains("rot")) l_oN.m_v3Rot = f_ToRot(l_jJ["rot"]);
    if (l_jJ.contains("scale")) l_oN.m_v3Scale = f_ToScale(l_jJ["scale"]);
    if (l_jJ.contains("color")) l_oN.m_v4Color = f_ToVec4(l_jJ["color"]);
    l_oN.m_bVisible = l_jJ.value("visible", true);
    if (l_jJ.contains("pivot")) { l_oN.m_bHasPivot = true; l_oN.m_v2Pivot = f_ToVec2(l_jJ["pivot"]); }
    l_oN.m_iOrder = l_jJ.value("order", 0);
    const std::string l_strBlend = l_jJ.value("blend", std::string("normal"));
    if (l_strBlend != "normal" && l_strBlend != "add") throw std::runtime_error(l_strHere + ": blend must be normal or add");
    l_oN.m_eBlend = l_strBlend == "add" ? eBlend::Add : eBlend::Normal;
    l_oN.m_bInheritColor = l_jJ.value("inheritColor", true);
    l_oN.m_bLoop = l_jJ.value("loop", false);
    l_oN.m_bStayAtLastFrame = l_jJ.value("stayAtLastFrame", true);
    if (l_jJ.contains("lattice")) {
        const json& l_jL = l_jJ["lattice"];
        if (!l_jL.is_array() || l_jL.size() != 2 || !l_jL[0].is_number_integer() || !l_jL[1].is_number_integer() ||
            l_jL[0].get<int>() < 2 || l_jL[1].get<int>() < 2 || l_jL[0].get<int>() > g_iMaxLattice || l_jL[1].get<int>() > g_iMaxLattice)
            throw std::runtime_error(l_strHere + ": lattice must be [cols, rows], 2 to " + std::to_string(g_iMaxLattice) + " each");
        l_oN.m_arrLattice[0] = l_jL[0].get<int>();
        l_oN.m_arrLattice[1] = l_jL[1].get<int>();
    }
    if (l_jJ.contains("meshGrid")) {
        const json& l_jG = l_jJ["meshGrid"];
        if (!l_jG.is_array() || l_jG.size() != 2 || !l_jG[0].is_number_integer() || !l_jG[1].is_number_integer() ||
            l_jG[0].get<int>() < 1 || l_jG[1].get<int>() < 1 || l_jG[0].get<int>() > g_iMaxMeshGrid || l_jG[1].get<int>() > g_iMaxMeshGrid)
            throw std::runtime_error(l_strHere + ": meshGrid must be [cols, rows], 1 to " + std::to_string(g_iMaxMeshGrid) + " each");
        l_oN.m_arrMeshGrid[0] = l_jG[0].get<int>();
        l_oN.m_arrMeshGrid[1] = l_jG[1].get<int>();
    }
    if (l_jJ.contains("fx")) {
        const json& l_jFx = l_jJ["fx"];
        const std::string l_strName = l_jFx.value("shader", std::string());
        if (!f_ParseFxShader(l_strName, l_oN.m_oFx.m_eShader) || l_oN.m_oFx.m_eShader == eFxShader::None)
            throw std::runtime_error(l_strHere + ": fx shader must be group, motionBlur, glow, flash or outline");
        if (l_jFx.contains("params")) l_oN.m_oFx.m_v4Params = f_ToVec4(l_jFx["params"]);
        if (l_jFx.contains("color")) l_oN.m_oFx.m_v4Color = f_ToVec4(l_jFx["color"]);
    }
    if (l_jJ.contains("trail")) {
        const json& l_jTr = l_jJ["trail"];
        l_oN.m_oTrail.m_iCount = l_jTr.value("count", 0);
        if (l_oN.m_oTrail.m_iCount < 0 || l_oN.m_oTrail.m_iCount > g_iMaxTrail)
            throw std::runtime_error(l_strHere + ": trail count must be 0 to " + std::to_string(g_iMaxTrail));
        l_oN.m_oTrail.m_fGap = l_jTr.value("gap", 0.04f);
        if (!(l_oN.m_oTrail.m_fGap > 0)) throw std::runtime_error(l_strHere + ": trail gap must be above 0");
        if (l_jTr.contains("color")) l_oN.m_oTrail.m_v4Color = f_ToVec4(l_jTr["color"]);
        const std::string l_strBlend = l_jTr.value("blend", std::string("normal"));
        if (l_strBlend != "normal" && l_strBlend != "add") throw std::runtime_error(l_strHere + ": trail blend must be normal or add");
        l_oN.m_oTrail.m_bAdditive = l_strBlend == "add";
    }
    if (l_jJ.contains("skin")) {
        const json& l_jSkin = l_jJ["skin"];
        l_oN.m_vSkinBones = l_jSkin.value("bones", std::vector<std::string>());
        if (l_oN.m_vSkinBones.empty()) throw std::runtime_error(l_strHere + ": a skin needs bones");
        const json l_jW = l_jSkin.value("weights", json("auto"));
        if (l_jW.is_array()) {
            for (const json& l_jOne : l_jW) {
                if (!l_jOne.is_array() || l_jOne.size() % 2 || l_jOne.size() > 2 * g_iSkinInfluences)
                    throw std::runtime_error(l_strHere + ": skin weights are [bone, weight, ...] per vertex, at most " +
                                             std::to_string(g_iSkinInfluences) + " bones");
                for (size_t l_nK = 0; l_nK < (size_t)g_iSkinInfluences; l_nK++) {
                    const bool l_bHas = 2 * l_nK < l_jOne.size();
                    const int l_iBone = l_bHas ? l_jOne[2 * l_nK].get<int>() : 0;
                    if (l_iBone < 0 || l_iBone >= (int)l_oN.m_vSkinBones.size()) throw std::runtime_error(l_strHere + ": skin weight names bone " + std::to_string(l_iBone));
                    l_oN.m_vSkinWeights.push_back((float)l_iBone);
                    l_oN.m_vSkinWeights.push_back(l_bHas ? l_jOne[2 * l_nK + 1].get<float>() : 0.0f);
                }
            }
        } else if (!l_jW.is_string() || l_jW.get<std::string>() != "auto") {
            throw std::runtime_error(l_strHere + ": skin weights must be \"auto\" or a list per vertex");
        }
    }
    if (l_jJ.contains("tracks")) {
        const json& l_jTr = l_jJ["tracks"];
        f_KeysFromJson(l_jTr, "pos", l_oN.m_vPosKeys, f_ToPos, l_strHere);
        f_KeysFromJson(l_jTr, "rot", l_oN.m_vRotKeys, f_ToRot, l_strHere);
        f_KeysFromJson(l_jTr, "scale", l_oN.m_vScaleKeys, f_ToScale, l_strHere);
        f_KeysFromJson(l_jTr, "color", l_oN.m_vColorKeys, f_ToVec4, l_strHere);
        f_KeysFromJson(l_jTr, "sprite", l_oN.m_vSpriteKeys, [](const json& l_jV) { return l_jV.get<std::string>(); }, l_strHere);
        f_KeysFromJson(l_jTr, "visible", l_oN.m_vVisibleKeys, [](const json& l_jV) { return l_jV.get<bool>(); }, l_strHere);
        f_KeysFromJson(l_jTr, "event", l_oN.m_vEventKeys, [](const json& l_jV) { return l_jV.get<std::string>(); }, l_strHere);
        f_KeysFromJson(l_jTr, "fx", l_oN.m_vFxKeys, f_ToVec4, l_strHere);
        f_KeysFromJson(l_jTr, "trail", l_oN.m_vTrailKeys, [](const json& l_jV) { return l_jV.get<float>(); }, l_strHere);
        const int l_iPoints = l_oN.f_LatticeCols() * l_oN.f_LatticeRows();
        f_KeysFromJson(l_jTr, "deform", l_oN.m_vDeformKeys, [&](const json& l_jV) {
            if (!l_jV.is_object()) throw std::runtime_error(l_strHere + ".deform: a key's value is {\"point\": [dx, dy], ...}");
            Deform l_mapD;
            for (auto l_oIt = l_jV.begin(); l_oIt != l_jV.end(); ++l_oIt) {
                int l_iI = -1;
                try { l_iI = std::stoi(l_oIt.key()); } catch (...) {}
                if (l_iI < 0 || l_iI >= l_iPoints)
                    throw std::runtime_error(l_strHere + ".deform: no lattice point " + l_oIt.key() + " (" + std::to_string(l_iPoints) + " points)");
                l_mapD[l_iI] = f_ToVec2(l_oIt.value());
            }
            return l_mapD;
        }, l_strHere);
    }
    for (const json& l_jC : l_jJ.value("children", json::array())) {
        l_oN.m_vChildren.emplace_back();
        f_NodeFromJson(l_jC, l_oN.m_vChildren.back(), l_strHere);
    }
}

}  // namespace

bool f_ParseAnim(const std::string& l_strText, sAnimFile& l_oOut, std::string* l_pErr) {
    try {
        const json l_jJ = json::parse(l_strText);
        sAnimFile l_oF;
        l_oF.m_iVersion = l_jJ.value("version", 1);
        if (l_oF.m_iVersion > g_iAnimVersion)
            throw std::runtime_error("version " + std::to_string(l_oF.m_iVersion) + " is newer than this build reads (" +
                                     std::to_string(g_iAnimVersion) + ")");
        if (l_jJ.contains("atlases")) {
            for (const json& l_jA : l_jJ["atlases"]) {
                sAtlasRef l_oR;
                if (l_jA.is_string()) l_oR.m_strPath = l_jA.get<std::string>();
                else { l_oR.m_strPath = l_jA.at("path").get<std::string>(); l_oR.m_strId = l_jA.value("id", std::string()); }
                if (l_oR.m_strId.empty()) l_oR.m_strId = f_DefaultAtlasId(l_oR.m_strPath);
                for (const sAtlasRef& l_oO : l_oF.m_vAtlases)
                    if (l_oO.m_strId == l_oR.m_strId) throw std::runtime_error("two atlases have the id '" + l_oR.m_strId + "': give one an \"id\"");
                l_oF.m_vAtlases.push_back(l_oR);
            }
        } else if (l_jJ.contains("atlas")) {   // older files: one atlas
            const std::string l_strPath = l_jJ["atlas"].get<std::string>();
            l_oF.m_vAtlases.push_back({f_DefaultAtlasId(l_strPath), l_strPath});
        }
        for (const json& l_jC : l_jJ.value("clips", json::array())) {
            sClip l_oClip;
            l_oClip.m_strName = l_jC.value("name", std::string());
            l_oClip.m_fLength = l_jC.value("length", 0.0f);
            l_oClip.m_iPlayCount = l_jC.value("playCount", 1);
            l_oClip.m_bStayAtLastFrame = l_jC.value("stayAtLastFrame", true);
            if (l_jC.contains("root")) f_NodeFromJson(l_jC["root"], l_oClip.m_oRoot, l_oClip.m_strName);
            l_oF.m_vClips.push_back(std::move(l_oClip));
        }
        l_oOut = std::move(l_oF);
        return true;
    } catch (const std::exception& l_oE) {
        if (l_pErr) *l_pErr = l_oE.what();
        return false;
    }
}

std::string f_NodeToJsonText(const sNode& l_oN) { return f_NodeToJson(l_oN).dump(2) + "\n"; }

bool f_ParseNodeJson(const std::string& l_strText, sNode& l_oOut, std::string* l_pErr) {
    try {
        const json l_jJ = json::parse(l_strText);
        if (!l_jJ.is_object()) throw std::runtime_error("not a node");
        sNode l_oN;
        f_NodeFromJson(l_jJ, l_oN, std::string());
        l_oOut = std::move(l_oN);
        return true;
    } catch (const std::exception& l_oE) {
        if (l_pErr) *l_pErr = l_oE.what();
        return false;
    }
}

namespace {
bool f_AnySkin(const sNode& l_oN) {   // version 3's fields: a skin or a lattice
    if (l_oN.f_Skinned() || l_oN.f_Deformed() || l_oN.m_arrLattice[0] >= 2 || l_oN.m_arrLattice[1] >= 2 || l_oN.f_HasMeshGrid()) return true;
    for (const sNode& l_oC : l_oN.m_vChildren) if (f_AnySkin(l_oC)) return true;
    return false;
}
}  // namespace

std::string f_AnimToJson(const sAnimFile& l_oF) {
    json l_jJ;
    const bool l_bEffects = std::any_of(l_oF.m_vClips.begin(), l_oF.m_vClips.end(), [](const sClip& l_oC) { return f_HasEffects(l_oC); });
    l_jJ["version"] = l_bEffects ? 4 : std::any_of(l_oF.m_vClips.begin(), l_oF.m_vClips.end(), [](const sClip& l_oC) { return f_AnySkin(l_oC.m_oRoot); }) ? 3 : 2;
    if (!l_oF.m_vAtlases.empty()) {
        json l_jA = json::array();
        for (const sAtlasRef& l_oR : l_oF.m_vAtlases) {   // the short form when the id is the default one
            if (l_oR.m_strId == f_DefaultAtlasId(l_oR.m_strPath)) l_jA.push_back(l_oR.m_strPath);
            else l_jA.push_back({{"id", l_oR.m_strId}, {"path", l_oR.m_strPath}});
        }
        l_jJ["atlases"] = l_jA;
    }
    l_jJ["clips"] = json::array();
    for (const sClip& l_oC : l_oF.m_vClips) {
        json l_jCj{{"name", l_oC.m_strName}};
        if (l_oC.m_fLength > 0) l_jCj["length"] = l_oC.m_fLength;
        if (l_oC.m_iPlayCount != 1) l_jCj["playCount"] = l_oC.m_iPlayCount;
        if (!l_oC.m_bStayAtLastFrame) l_jCj["stayAtLastFrame"] = false;
        l_jCj["root"] = f_NodeToJson(l_oC.m_oRoot);
        l_jJ["clips"].push_back(l_jCj);
    }
    return l_jJ.dump(2) + "\n";
}

}  // namespace toms::anim
