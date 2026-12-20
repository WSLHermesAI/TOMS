// anim_set.cpp -- .animset files (anim_set.h).
#include "anim_set.h"

#include <json.hpp>

#include <vector>

namespace toms::anim {

namespace {
const char* const g_pszVersion = "version";
const char* const g_pszCharacter = "character";
const char* const g_pszHeld = "held";
const char* const g_pszHeldFar = "heldFar";

std::string f_Slashes(std::string l_strP) {
    for (char& l_c : l_strP) if (l_c == '\\') l_c = '/';
    return l_strP;
}

std::vector<std::string> f_Split(const std::string& l_strP) {
    std::vector<std::string> l_vOut;
    std::string l_strCur;
    for (char l_c : l_strP) {
        if (l_c == '/') { l_vOut.push_back(l_strCur); l_strCur.clear(); }
        else l_strCur += l_c;
    }
    l_vOut.push_back(l_strCur);
    return l_vOut;
}

std::string f_DirOf(const std::string& l_strP) {
    const size_t l_nS = l_strP.find_last_of('/');
    return l_nS == std::string::npos ? std::string() : l_strP.substr(0, l_nS + 1);
}

bool f_IsAbsolute(const std::string& l_strP) {
    return !l_strP.empty() && (l_strP[0] == '/' || (l_strP.size() > 1 && l_strP[1] == ':'));
}

// "a/b/../c/./d" -> "a/c/d" (a leading ".." stays)
std::string f_Clean(const std::string& l_strP) {
    std::vector<std::string> l_vOut;
    for (const std::string& l_strS : f_Split(l_strP)) {
        if (l_strS == "." || (l_strS.empty() && !l_vOut.empty())) continue;
        if (l_strS == ".." && !l_vOut.empty() && l_vOut.back() != ".." && !l_vOut.back().empty()) { l_vOut.pop_back(); continue; }
        l_vOut.push_back(l_strS);
    }
    std::string l_strR;
    for (size_t l_nI = 0; l_nI < l_vOut.size(); l_nI++) l_strR += (l_nI ? "/" : "") + l_vOut[l_nI];
    return l_strR;
}
}  // namespace

bool f_ParseAnimSet(const std::string& l_strJson, sAnimSet& l_oOut, std::string* l_pErr) {
    const nlohmann::json l_j = nlohmann::json::parse(l_strJson, nullptr, false);
    if (!l_j.is_object() || !l_j.contains(g_pszCharacter)) {
        if (l_pErr) *l_pErr = "not an animation set (an object with \"character\")";
        return false;
    }
    sAnimSet l_oS;
    l_oS.m_strCharacter = l_j.value(g_pszCharacter, std::string());
    l_oS.m_strHeld = l_j.value(g_pszHeld, std::string());
    l_oS.m_strHeldFar = l_j.value(g_pszHeldFar, std::string());
    l_oOut = l_oS;
    return true;
}

std::string f_AnimSetToJson(const sAnimSet& l_oSet) {
    nlohmann::ordered_json l_j;
    l_j[g_pszVersion] = 1;
    l_j[g_pszCharacter] = l_oSet.m_strCharacter;
    l_j[g_pszHeld] = l_oSet.m_strHeld;
    if (!l_oSet.m_strHeldFar.empty()) l_j[g_pszHeldFar] = l_oSet.m_strHeldFar;
    return l_j.dump(2) + "\n";
}

sAnimSet f_Resolved(const sAnimSet& l_oSet, const std::string& l_strSetPath) {
    const std::string l_strDir = f_DirOf(f_Slashes(l_strSetPath));
    auto l_fnJoin = [&](const std::string& l_strP) {
        if (l_strP.empty()) return std::string();
        const std::string l_strS = f_Slashes(l_strP);
        return f_IsAbsolute(l_strS) ? l_strS : f_Clean(l_strDir + l_strS);
    };
    return {l_fnJoin(l_oSet.m_strCharacter), l_fnJoin(l_oSet.m_strHeld), l_fnJoin(l_oSet.m_strHeldFar)};
}

std::string f_RelativeTo(const std::string& l_strPath, const std::string& l_strSetPath) {
    if (l_strPath.empty()) return std::string();
    const std::vector<std::string> l_vTo = f_Split(f_Clean(f_Slashes(l_strPath)));
    std::vector<std::string> l_vFrom = f_Split(f_Clean(f_DirOf(f_Slashes(l_strSetPath)) + "x"));
    l_vFrom.pop_back();   // the folder's parts
    size_t l_nSame = 0;
    while (l_nSame < l_vFrom.size() && l_nSame + 1 < l_vTo.size() && l_vFrom[l_nSame] == l_vTo[l_nSame]) l_nSame++;
    if (l_nSame == 0 && f_IsAbsolute(l_vTo.empty() ? std::string() : l_strPath)) {
        const bool l_bSameDrive = !l_vFrom.empty() && !l_vTo.empty() && l_vFrom[0] == l_vTo[0];
        if (!l_bSameDrive) return f_Slashes(l_strPath);   // another drive: as it is
    }
    std::string l_strR;
    for (size_t l_nI = l_nSame; l_nI < l_vFrom.size(); l_nI++) l_strR += "../";
    for (size_t l_nI = l_nSame; l_nI < l_vTo.size(); l_nI++) l_strR += l_vTo[l_nI] + (l_nI + 1 < l_vTo.size() ? "/" : "");
    return l_strR;
}

}  // namespace toms::anim
