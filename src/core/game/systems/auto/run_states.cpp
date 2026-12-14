// run_states.cpp -- an auto-play run's saved states (run_states.h; docs/gameplay/34 §6.7)
#include "run_states.h"
#include <algorithm>

namespace toms {

void cRunStates::f_Set(std::vector<sRecState> l_vStates) {
    m_vStates = std::move(l_vStates);
    std::stable_sort(m_vStates.begin(), m_vStates.end(), [](const sRecState& l_oA, const sRecState& l_oB) { return l_oA.m_iUpdate < l_oB.m_iUpdate; });
}

void cRunStates::f_Add(sRecState l_oS) {
    auto l_it = std::lower_bound(m_vStates.begin(), m_vStates.end(), l_oS.m_iUpdate, [](const sRecState& l_oA, int l_iU) { return l_oA.m_iUpdate < l_iU; });
    if (l_it != m_vStates.end() && l_it->m_iUpdate == l_oS.m_iUpdate) *l_it = std::move(l_oS);
    else m_vStates.insert(l_it, std::move(l_oS));
}

const sRecState* cRunStates::f_Before(int l_iUpdate) const {
    auto l_it = std::upper_bound(m_vStates.begin(), m_vStates.end(), l_iUpdate, [](int l_iU, const sRecState& l_oA) { return l_iU < l_oA.m_iUpdate; });
    return l_it == m_vStates.begin() ? nullptr : &*std::prev(l_it);
}

const sRecState* cRunStates::f_At(int l_iUpdate) const {
    const sRecState* l_pS = f_Before(l_iUpdate);
    return l_pS && l_pS->m_iUpdate == l_iUpdate ? l_pS : nullptr;
}

namespace {
std::string f_Short(const nlohmann::json& l_jV) {
    std::string l_strS = l_jV.dump();
    return l_strS.size() > 60 ? l_strS.substr(0, 57) + "..." : l_strS;
}
void f_DiffAt(const nlohmann::json& l_jA, const nlohmann::json& l_jB, const std::string& l_strPath, const std::vector<std::string>& l_vIgnore,
              size_t l_nMax, std::vector<std::string>& l_vOut) {
    if (l_vOut.size() >= l_nMax || l_jA == l_jB) return;
    if (l_jA.is_object() && l_jB.is_object()) {
        auto f_Ignored = [&](const std::string& l_strK) { return std::find(l_vIgnore.begin(), l_vIgnore.end(), l_strK) != l_vIgnore.end(); };
        for (auto l_it = l_jA.begin(); l_it != l_jA.end(); ++l_it) {
            if (f_Ignored(l_it.key())) continue;
            const std::string l_strP = l_strPath.empty() ? l_it.key() : l_strPath + "." + l_it.key();
            const auto l_itB = l_jB.find(l_it.key());
            if (l_itB == l_jB.end()) { if (l_vOut.size() < l_nMax) l_vOut.push_back(l_strP + ": " + f_Short(l_it.value()) + " / (none)"); continue; }
            f_DiffAt(l_it.value(), *l_itB, l_strP, l_vIgnore, l_nMax, l_vOut);
        }
        for (auto l_it = l_jB.begin(); l_it != l_jB.end(); ++l_it)
            if (!f_Ignored(l_it.key()) && !l_jA.contains(l_it.key()) && l_vOut.size() < l_nMax)
                l_vOut.push_back((l_strPath.empty() ? l_it.key() : l_strPath + "." + l_it.key()) + ": (none) / " + f_Short(l_it.value()));
        return;
    }
    if (l_jA.is_array() && l_jB.is_array() && l_jA.size() == l_jB.size()) {
        for (size_t l_nI = 0; l_nI < l_jA.size(); l_nI++) f_DiffAt(l_jA[l_nI], l_jB[l_nI], l_strPath + "[" + std::to_string(l_nI) + "]", l_vIgnore, l_nMax, l_vOut);
        return;
    }
    l_vOut.push_back(l_strPath + ": " + f_Short(l_jA) + " / " + f_Short(l_jB));
}
}  // namespace

std::vector<std::string> cRunStates::f_Diff(const nlohmann::json& l_jA, const nlohmann::json& l_jB, const std::vector<std::string>& l_vIgnore, size_t l_nMax) {
    std::vector<std::string> l_vOut;
    f_DiffAt(l_jA, l_jB, std::string(), l_vIgnore, l_nMax, l_vOut);
    return l_vOut;
}

}  // namespace toms
