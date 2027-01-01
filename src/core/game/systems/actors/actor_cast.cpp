// actor_cast.cpp -- see actor_cast.h.
#include "actor_cast.h"

#include "actor3d.h"

#include <algorithm>
#include <cstdio>
#include <utility>

namespace toms {

void cActorCast::f_Load(const nlohmann::json& l_jFile, std::function<std::string(const std::string&)> l_fnResolve) {
    std::string l_strWhy;
    if (!m_oBook.f_Load(l_jFile, &l_strWhy)) std::fprintf(stderr, "[actor] actors3d.json: %s\n", l_strWhy.c_str());
    m_oModels.f_SetResolve(std::move(l_fnResolve));
}

std::unique_ptr<cActor3D> cActorCast::f_Make(const sActorDef& l_oDef) { return cActor3D::f_Make(l_oDef, m_oModels); }

bool cActorCast::f_Coming(const sActorDef* l_pDef) {
    if (!l_pDef || f_Ready(l_pDef)) return false;
    const std::vector<std::string> l_vFiles = l_pDef->f_Files();
    return std::none_of(l_vFiles.begin(), l_vFiles.end(), [&](const std::string& l_strF) { return m_oModels.f_Failed(l_strF); });
}

void cActorCast::f_Ahead(const sActorDef* l_pDef) {
    if (!l_pDef) return;
    for (const std::string& l_strF : l_pDef->f_Files()) {
        m_setScene.insert(l_strF);
        if (std::find(m_vAhead.begin(), m_vAhead.end(), l_strF) == m_vAhead.end()) m_vAhead.push_back(l_strF);
    }
}

void cActorCast::f_StepAhead() {
    const auto l_itF = std::find_if(m_vAhead.begin(), m_vAhead.end(), [&](const std::string& l_strF) { return m_oModels.f_Here(l_strF); });
    if (l_itF == m_vAhead.end()) return;   // none, or all still on their way
    m_oModels.f_Get(*l_itF);
    m_vAhead.erase(l_itF);
}

}  // namespace toms
