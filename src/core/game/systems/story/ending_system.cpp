#include "field_keys.h"    // toms::field: every data field by its constant
#include "ending_system.h"
#include "save_system.h"   // toms::readJsonFileSafe

namespace toms {

nlohmann::json f_ToJson(const sEndingDefinition& l_oD) {
    nlohmann::json l_jJ;
    l_jJ[toms::field::g_pszId] = l_oD.m_strId; l_jJ[toms::field::g_pszName] = l_oD.m_strNameKey; l_jJ[toms::field::g_pszText] = l_oD.m_strTextKey; l_jJ[toms::field::g_pszTone] = l_oD.m_strTone;
    l_jJ[toms::field::g_pszUnlocksHint] = l_oD.m_strUnlocksHint; l_jJ[toms::field::g_pszAllowsRebirth] = l_oD.m_bAllowsRebirth;
    l_jJ[toms::field::g_pszRequires] = l_oD.m_jRequires;
    if (!l_oD.m_strChapter.empty()) l_jJ[toms::field::g_pszChapter] = l_oD.m_strChapter;
    if (!l_oD.m_strScene.empty()) l_jJ[toms::field::g_pszScene] = l_oD.m_strScene;
    return l_jJ;
}

sEndingDefinition f_EndingFromJson(const nlohmann::json& l_jJ) {
    sEndingDefinition l_oD;
    if (!l_jJ.is_object()) return l_oD;
    l_oD.m_strId = l_jJ.value(toms::field::g_pszId, std::string());
    l_oD.m_strNameKey = l_jJ.value(toms::field::g_pszName, std::string());
    l_oD.m_strTextKey = l_jJ.value(toms::field::g_pszText, std::string());
    l_oD.m_strTone = l_jJ.value(toms::field::g_pszTone, std::string());
    l_oD.m_strUnlocksHint = l_jJ.value(toms::field::g_pszUnlocksHint, std::string());
    l_oD.m_strChapter = l_jJ.value(toms::field::g_pszChapter, std::string());
    l_oD.m_strScene = l_jJ.value(toms::field::g_pszScene, std::string());
    l_oD.m_bAllowsRebirth = l_jJ.value(toms::field::g_pszAllowsRebirth, false);
    l_oD.m_jRequires = l_jJ.contains(toms::field::g_pszRequires) ? l_jJ[toms::field::g_pszRequires] : nlohmann::json();
    return l_oD;
}

sEndingsTable f_LoadEndings(const std::string& l_strPath) {
    sEndingsTable l_oT;
    nlohmann::json l_jJ = f_ReadJsonFileSafe(l_strPath);
    if (!l_jJ.is_object()) return l_oT;
    l_oT.m_strFallback = l_jJ.value(toms::field::g_pszFallback, std::string());
    if (l_jJ.contains(toms::field::g_pszEndings) && l_jJ[toms::field::g_pszEndings].is_array())
        for (auto& l_jE : l_jJ[toms::field::g_pszEndings]) {
            sEndingDefinition l_oD = f_EndingFromJson(l_jE);
            if (!l_oD.m_strId.empty()) l_oT.m_vEndings.push_back(l_oD);
        }
    return l_oT;
}

static const sEndingDefinition* f_FindEnding(const sEndingsTable& l_oTable, const std::string& l_strId) {
    for (auto& l_oE : l_oTable.m_vEndings) if (l_oE.m_strId == l_strId) return &l_oE;
    return nullptr;
}

const sEndingDefinition* f_JudgeEnding(const sEndingsTable& l_oTable, const cConditionContext& l_oCtx) {
    for (auto& l_oE : l_oTable.m_vEndings)
        if (f_Evaluate(l_oE.m_jRequires, l_oCtx)) return &l_oE;
    return f_FindEnding(l_oTable, l_oTable.m_strFallback);
}

const sEndingDefinition* f_CheckNamedEndings(const sEndingsTable& l_oTable, const std::vector<std::string>& l_vOrder,
                                           const cConditionContext& l_oCtx) {
    for (auto& l_strId : l_vOrder) {
        const sEndingDefinition* l_pE = f_FindEnding(l_oTable, l_strId);
        if (l_pE && f_Evaluate(l_pE->m_jRequires, l_oCtx)) return l_pE;
    }
    return nullptr;
}

} // namespace toms
