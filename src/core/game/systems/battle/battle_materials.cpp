// battle_materials.cpp -- see battle_materials.h.
#include "battle_materials.h"

#include "field_keys.h"   // toms::field: every data field by its constant

void toms::cBattleMaterials::f_SetRules(const nlohmann::json& l_jMaterials, const nlohmann::json& l_jVoices) {
    m_jMaterials = l_jMaterials.is_object() ? l_jMaterials : nlohmann::json::object();
    m_jVoices = l_jVoices.is_object() ? l_jVoices : nlohmann::json::object();
    m_mapNext.clear();
}

const nlohmann::json& toms::cBattleMaterials::f_Row(const nlohmann::json& l_jAll, const std::string& l_strName) {
    static const nlohmann::json l_jNone = nlohmann::json::object();
    auto l_oIt = l_jAll.find(l_strName);
    if (l_oIt == l_jAll.end() || !l_oIt->is_object()) l_oIt = l_jAll.find(l_jAll.value(field::g_pszDefault, std::string()));
    return l_oIt == l_jAll.end() || !l_oIt->is_object() ? l_jNone : *l_oIt;
}

std::string toms::cBattleMaterials::f_Next(const nlohmann::json& l_jRow, const char* l_pszList, const std::string& l_strOf) {
    const auto l_oIt = l_jRow.find(l_pszList);
    if (l_oIt == l_jRow.end() || !l_oIt->is_array() || l_oIt->empty()) return {};
    return (*l_oIt)[m_mapNext[l_strOf + "/" + l_pszList]++ % l_oIt->size()].get<std::string>();
}

toms::sMaterialHit toms::cBattleMaterials::f_Hit(const std::string& l_strMaterial, const std::string& l_strStyle) {
    const nlohmann::json& l_jRow = f_Row(m_jMaterials, l_strMaterial);
    sMaterialHit l_oH;
    l_oH.m_strSound = f_Next(l_jRow, field::g_pszSounds, l_strMaterial);
    l_oH.m_strFx = l_jRow.value(field::g_pszFx, std::string());
    l_oH.m_fVolume = m_jMaterials.value(field::g_pszVolume, nlohmann::json::object()).value(l_strStyle, 1.0f);
    l_oH.m_fScale = m_jMaterials.value(field::g_pszScale, nlohmann::json::object()).value(l_strStyle, 1.0f);
    return l_oH;
}

std::string toms::cBattleMaterials::f_Voice(const std::string& l_strVoice, const std::string& l_strWhat) {
    return f_Next(f_Row(m_jVoices, l_strVoice), l_strWhat.c_str(), l_strVoice);
}
