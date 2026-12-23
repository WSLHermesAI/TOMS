// actor_cast.cpp -- see actor_cast.h.
#include "actor_cast.h"

#include "actor3d.h"

#include <cstdio>
#include <utility>

namespace toms {

void cActorCast::f_Load(const nlohmann::json& l_jFile, std::function<std::string(const std::string&)> l_fnResolve) {
    std::string l_strWhy;
    if (!m_oBook.f_Load(l_jFile, &l_strWhy)) std::fprintf(stderr, "[actor] actors3d.json: %s\n", l_strWhy.c_str());
    m_oModels.f_SetResolve(std::move(l_fnResolve));
}

std::unique_ptr<cActor3D> cActorCast::f_Make(const sActorDef& l_oDef) { return cActor3D::f_Make(l_oDef, m_oModels); }

}  // namespace toms
