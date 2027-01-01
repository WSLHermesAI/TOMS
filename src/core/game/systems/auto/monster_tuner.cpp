// monster_tuner.cpp -- pause a fight and tune its monsters (monster_tuner.h; docs/gameplay/34 §6.3)
#include "monster_tuner.h"
#include "field_keys.h"   // toms::field
#include "imgui_scale.h"
#include "magic_book.h"   // g_iPlainInt

#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <regex>
#include <set>

namespace toms {

namespace {
const std::string g_strMagicDot = std::string(field::g_pszMagic) + ".";
const std::string g_strMagicInt = g_strMagicDot + field::g_pszInt;
const std::string g_strResistDot = g_strMagicDot + field::g_pszResist + ".";

// A number as the data writes it: a whole number without a point, else at most 4 decimals
nlohmann::json f_Num(double l_dV) {
    const double l_dR = std::round(l_dV);
    if (std::fabs(l_dV - l_dR) < 1e-9 && std::fabs(l_dR) < 2e9) return (long long)l_dR;
    return std::round(l_dV * 10000.0) / 10000.0;
}

// {"a": 1, "b": {"c": 2}}: one line, a space after each colon and comma (the data's own style)
std::string f_Inline(const nlohmann::ordered_json& l_jV) {
    if (l_jV.is_object()) {
        std::string l_strS = "{";
        bool l_bFirst = true;
        for (auto l_it = l_jV.begin(); l_it != l_jV.end(); ++l_it) {
            l_strS += (l_bFirst ? "" : ", ") + nlohmann::json(l_it.key()).dump() + ": " + f_Inline(l_it.value());
            l_bFirst = false;
        }
        return l_strS + "}";
    }
    if (l_jV.is_array()) {
        std::string l_strS = "[";
        for (size_t l_nI = 0; l_nI < l_jV.size(); l_nI++) l_strS += (l_nI ? ", " : "") + f_Inline(l_jV[l_nI]);
        return l_strS + "]";
    }
    return l_jV.dump();
}

std::vector<std::string> f_Split(const std::string& l_strText, const std::string& l_strNl) {
    std::vector<std::string> l_vOut;
    size_t l_nPos = 0;
    for (;;) {
        const size_t l_nAt = l_strText.find(l_strNl, l_nPos);
        if (l_nAt == std::string::npos) { l_vOut.push_back(l_strText.substr(l_nPos)); break; }
        l_vOut.push_back(l_strText.substr(l_nPos, l_nAt - l_nPos));
        l_nPos = l_nAt + l_strNl.size();
    }
    return l_vOut;
}

double f_Default(const std::string& l_strF) {
    if (l_strF == field::g_pszAtkIntervalMs) return 4000.0;   // (sEnemyInst's default)
    if (l_strF.rfind(g_strResistDot, 0) == 0) return 1.0;      // no resistance: full damage
    if (l_strF == g_strMagicInt) return g_iPlainInt;
    return 0.0;
}
}  // namespace

const std::vector<std::string>& cMonsterTuner::f_Fields() {
    static const std::vector<std::string> l_vF{field::g_pszHp, field::g_pszAtk, field::g_pszDef, field::g_pszExp, field::g_pszGold,
                                               field::g_pszAtkIntervalMs, field::g_pszEva, field::g_pszDex, g_strMagicInt};
    return l_vF;
}

tTuneValues cMonsterTuner::f_ValuesOf(const nlohmann::json& l_jM, const std::vector<std::string>& l_vElements) {
    tTuneValues l_mapV;
    for (const std::string& l_strF : f_Fields()) {
        if (l_strF == g_strMagicInt) continue;
        l_mapV[l_strF] = l_jM.is_object() && l_jM.contains(l_strF) && l_jM[l_strF].is_number() ? l_jM[l_strF].get<double>() : f_Default(l_strF);
    }
    const nlohmann::json l_jMagic = l_jM.is_object() ? l_jM.value(field::g_pszMagic, nlohmann::json::object()) : nlohmann::json::object();
    l_mapV[g_strMagicInt] = l_jMagic.is_object() ? l_jMagic.value(field::g_pszInt, (double)g_iPlainInt) : (double)g_iPlainInt;
    const nlohmann::json l_jRes = l_jMagic.is_object() ? l_jMagic.value(field::g_pszResist, nlohmann::json::object()) : nlohmann::json::object();
    for (const std::string& l_strE : l_vElements)
        l_mapV[g_strResistDot + l_strE] = l_jRes.is_object() && l_jRes.contains(l_strE) && l_jRes[l_strE].is_number() ? l_jRes[l_strE].get<double>() : 1.0;
    return l_mapV;
}

bool cMonsterTuner::f_SetFields(std::string& l_strText, const std::string& l_strId, const tTuneValues& l_mapNew,
                                std::vector<sTuneChange>& l_vChanges, std::string& l_strErr) {
    const std::string l_strNl = l_strText.find("\r\n") != std::string::npos ? "\r\n" : "\n";
    std::vector<std::string> l_vL = f_Split(l_strText, l_strNl);
    const std::string l_strHead = "  " + nlohmann::json(l_strId).dump() + ": {";
    const auto l_itStart = std::find(l_vL.begin(), l_vL.end(), l_strHead);
    if (l_itStart == l_vL.end()) { l_strErr = "enemies.json has no " + l_strId; return false; }
    const size_t l_nStart = (size_t)(l_itStart - l_vL.begin());
    auto f_End = [&]() {
        size_t l_nE = l_nStart + 1;
        while (l_nE < l_vL.size() && l_vL[l_nE].rfind("  }", 0) != 0) l_nE++;
        return l_nE;
    };
    auto f_HpLine = [&]() -> size_t {
        for (size_t l_nI = l_nStart + 1; l_nI < f_End(); l_nI++)
            if (l_vL[l_nI].rfind(std::string("    \"") + field::g_pszHp + "\":", 0) == 0) return l_nI;   // the line its own "hp" begins
        return l_nStart;   // (no hp line: right after the head)
    };
    std::vector<sTuneChange> l_vMine;
    nlohmann::ordered_json l_jMagic;
    bool l_bMagicTouched = false;
    for (const auto& [l_strF, l_dV] : l_mapNew) {
        if (l_strF.rfind(g_strMagicDot, 0) == 0) { l_bMagicTouched = true; continue; }
        const std::regex l_oRe("(^    |, )\"" + l_strF + "\":\\s*(-?\\d+(?:\\.\\d+)?(?:[eE][-+]?\\d+)?)");
        bool l_bDone = false;
        for (size_t l_nI = l_nStart + 1; l_nI < f_End() && !l_bDone; l_nI++) {
            std::string& l_strLine = l_vL[l_nI];
            if (l_strLine.rfind("    \"", 0) != 0) continue;
            if (std::count(l_strLine.begin(), l_strLine.end(), '{') != std::count(l_strLine.begin(), l_strLine.end(), '}')) continue;
            std::smatch l_oM;
            if (!std::regex_search(l_strLine, l_oM, l_oRe)) continue;
            if (l_strLine.substr(0, (size_t)l_oM.position(2)).find('[') != std::string::npos) continue;
            const nlohmann::json l_jOld = nlohmann::json::parse(l_oM.str(2), nullptr, false);
            const nlohmann::json l_jNew = f_Num(l_dV);
            if (l_jOld != l_jNew) {
                l_strLine = l_strLine.substr(0, (size_t)l_oM.position(2)) + l_jNew.dump() + l_strLine.substr((size_t)(l_oM.position(2) + l_oM.length(2)));
                l_vMine.push_back({l_strId, l_strF, l_jOld, l_jNew});
            }
            l_bDone = true;
        }
        if (!l_bDone) {   // not there: its own line after the hp line
            const nlohmann::json l_jNew = f_Num(l_dV);
            l_vL.insert(l_vL.begin() + (long long)f_HpLine() + 1, "    " + nlohmann::json(l_strF).dump() + ": " + l_jNew.dump() + ",");
            l_vMine.push_back({l_strId, l_strF, nullptr, l_jNew});
        }
    }
    if (l_bMagicTouched) {
        const std::string l_strKey = "    \"" + std::string(field::g_pszMagic) + "\": ";
        size_t l_nLine = 0;
        for (size_t l_nI = l_nStart + 1; l_nI < f_End(); l_nI++) if (l_vL[l_nI].rfind(l_strKey, 0) == 0) { l_nLine = l_nI; break; }
        bool l_bComma = true;
        if (l_nLine) {
            std::string l_strV = l_vL[l_nLine].substr(l_strKey.size());
            l_bComma = !l_strV.empty() && l_strV.back() == ',';
            if (l_bComma) l_strV.pop_back();
            l_jMagic = nlohmann::ordered_json::parse(l_strV, nullptr, false);
            if (!l_jMagic.is_object()) { l_strErr = l_strId + "'s \"magic\" is over several lines: change it by hand"; return false; }
        } else l_jMagic = nlohmann::ordered_json::object();
        const nlohmann::ordered_json l_jWas = l_jMagic;
        for (const auto& [l_strF, l_dV] : l_mapNew) {
            if (l_strF == g_strMagicInt) {
                const nlohmann::json l_jOld = l_jMagic.contains(field::g_pszInt) ? nlohmann::json(l_jMagic[field::g_pszInt]) : nlohmann::json();
                if (l_jOld != f_Num(l_dV) && !(l_jOld.is_null() && l_dV == 0.0)) {
                    l_jMagic[field::g_pszInt] = f_Num(l_dV);
                    l_vMine.push_back({l_strId, l_strF, l_jOld, f_Num(l_dV)});
                }
            } else if (l_strF.rfind(g_strResistDot, 0) == 0) {
                const std::string l_strE = l_strF.substr(g_strResistDot.size());
                nlohmann::ordered_json& l_jRes = l_jMagic[field::g_pszResist];
                if (!l_jRes.is_object()) l_jRes = nlohmann::ordered_json::object();
                const nlohmann::json l_jOld = l_jRes.contains(l_strE) ? nlohmann::json(l_jRes[l_strE]) : nlohmann::json();
                if (l_jOld != f_Num(l_dV) && !(l_jOld.is_null() && l_dV == 1.0)) {
                    l_jRes[l_strE] = f_Num(l_dV);
                    l_vMine.push_back({l_strId, l_strF, l_jOld, f_Num(l_dV)});
                }
                if (l_jRes.empty()) l_jMagic.erase(field::g_pszResist);
            }
        }
        if (l_jMagic != l_jWas) {
            const std::string l_strLine = l_strKey + f_Inline(l_jMagic) + (l_bComma ? "," : "");
            if (l_nLine) l_vL[l_nLine] = l_strLine;
            else l_vL.insert(l_vL.begin() + (long long)f_HpLine() + 1, l_strLine);
        }
    }
    std::string l_strOut;
    for (size_t l_nI = 0; l_nI < l_vL.size(); l_nI++) l_strOut += (l_nI ? l_strNl : "") + l_vL[l_nI];
    if (nlohmann::json::parse(l_strOut, nullptr, false).is_discarded()) { l_strErr = "the edit would break enemies.json (nothing written)"; return false; }
    l_strText = std::move(l_strOut);
    l_vChanges.insert(l_vChanges.end(), l_vMine.begin(), l_vMine.end());
    return true;
}

std::string cMonsterTuner::f_AppendLog(const std::string& l_strLogText, const std::string& l_strDate, const std::string& l_strTool,
                                       const std::string& l_strWhat, const std::vector<sTuneChange>& l_vChanges, const std::string& l_strWhy) {
    nlohmann::ordered_json l_jLog = nlohmann::ordered_json::parse(l_strLogText, nullptr, false);
    if (!l_jLog.is_object()) {
        l_jLog = nlohmann::ordered_json::object();
        l_jLog[field::g_pszUnderComment] = "Every change of a tunable number (monster stats, the hero's level table, later the battle pause "
                                           "panel): what, old -> new, when, by which tool and why. For the progress reports (docs/gameplay/34 "
                                           "§10, Q193). Newest last.";
    }
    if (!l_jLog.contains(field::g_pszEntries) || !l_jLog[field::g_pszEntries].is_array()) l_jLog[field::g_pszEntries] = nlohmann::ordered_json::array();
    nlohmann::ordered_json l_jE = nlohmann::ordered_json::object();
    l_jE[field::g_pszDate] = l_strDate;
    l_jE[field::g_pszTool] = l_strTool;
    l_jE[field::g_pszWhat] = l_strWhat;
    nlohmann::ordered_json l_jCh = nlohmann::ordered_json::array();
    for (const sTuneChange& l_oC : l_vChanges) {
        nlohmann::ordered_json l_jC = nlohmann::ordered_json::object();
        l_jC[field::g_pszFile] = "assets/data/enemies.json";   // name-ok (the log's own words: the file changed)
        l_jC[field::g_pszId] = l_oC.m_strId;
        l_jC[field::g_pszField] = l_oC.m_strField;
        l_jC[field::g_pszOld] = l_oC.m_jOld;
        l_jC[field::g_pszNew] = l_oC.m_jNew;
        l_jC[field::g_pszWhy] = l_strWhy;
        l_jCh.push_back(l_jC);
    }
    l_jE[field::g_pszChanges] = l_jCh;
    l_jLog[field::g_pszEntries].push_back(l_jE);
    // the layout apply_dq3_curve.py writes (f_LogText): an entry's head a line a field, then one change a line
    std::string l_strS = "{\n  " + nlohmann::json(field::g_pszUnderComment).dump() + ": " + nlohmann::ordered_json(l_jLog[field::g_pszUnderComment]).dump() + ",\n  \"" +
                         std::string(field::g_pszEntries) + "\": [\n";
    const nlohmann::ordered_json& l_jEntries = l_jLog[field::g_pszEntries];
    for (size_t l_nI = 0; l_nI < l_jEntries.size(); l_nI++) {
        const nlohmann::ordered_json& l_jX = l_jEntries[l_nI];
        l_strS += "    {\n";
        for (auto l_it = l_jX.begin(); l_it != l_jX.end(); ++l_it)
            if (l_it.key() != field::g_pszChanges) l_strS += "      " + nlohmann::json(l_it.key()).dump() + ": " + f_Inline(l_it.value()) + ",\n";
        l_strS += "      \"" + std::string(field::g_pszChanges) + "\": [\n";
        const nlohmann::ordered_json l_jC = l_jX.value(field::g_pszChanges, nlohmann::ordered_json::array());
        for (size_t l_nJ = 0; l_nJ < l_jC.size(); l_nJ++) l_strS += "        " + f_Inline(l_jC[l_nJ]) + (l_nJ + 1 < l_jC.size() ? ",\n" : "\n");
        l_strS += "      ]\n    }" + std::string(l_nI + 1 < l_jEntries.size() ? ",\n" : "\n");
    }
    return l_strS + "  ]\n}\n";
}

void cMonsterTuner::f_Draw(const sTuneFrame& l_oF) {
    if (!l_oF.m_bPaused || !l_oF.m_bInBattle || l_oF.m_vFoes.empty()) return;
    std::string l_strKey;
    for (const sTuneFoe& l_oFoe : l_oF.m_vFoes) l_strKey += l_oFoe.m_strId + ",";
    if (l_strKey != m_strFightKey) {   // another fight: the panel starts from its numbers
        m_strFightKey = l_strKey;
        m_mapEdit.clear();
    }
    ImGui::SetNextWindowSize(imgui_scale::f_WindowSize(430.0f, 520.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(20, 60), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Monster tuning (paused)")) { ImGui::End(); return; }   // name-ok (an ImGui window title)
    ImGui::TextWrapped("The fight waits. Change a number, then Apply (this fight) or Save (enemies.json and the tuning log).");
    ImGui::InputText("why", m_szWhy, sizeof m_szWhy);   // name-ok (an ImGui label)
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Written with each change into docs/gameplay/balance/adjustableParameters.json");
    for (const sTuneFoe& l_oFoe : l_oF.m_vFoes) {
        ImGui::PushID(l_oFoe.m_iIndex);
        tTuneValues& l_mapE = m_mapEdit.emplace(l_oFoe.m_strId, l_oFoe.m_mapFight).first->second;
        const std::string l_strHead = l_oFoe.m_strName + " (" + l_oFoe.m_strId + ")  HP " + std::to_string(l_oFoe.m_iHpNow) + (l_oFoe.m_bDown ? "  down" : "");
        if (ImGui::CollapsingHeader(l_strHead.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
            if (ImGui::BeginTable("t", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {   // name-ok (ImGui id)
                ImGui::TableSetupColumn("field");    // name-ok (a column title)
                ImGui::TableSetupColumn("value");    // name-ok
                ImGui::TableSetupColumn("in the file");
                ImGui::TableHeadersRow();
                for (auto& [l_strF, l_dV] : l_mapE) {
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn(); ImGui::TextUnformatted(l_strF.c_str());
                    ImGui::TableNextColumn();
                    ImGui::SetNextItemWidth(-1);
                    const bool l_bFrac = l_strF == field::g_pszEva || l_strF.rfind(g_strResistDot, 0) == 0;
                    ImGui::InputDouble(("##" + l_strF).c_str(), &l_dV, l_bFrac ? 0.05 : 1.0, l_bFrac ? 0.25 : 10.0, l_bFrac ? "%.2f" : "%.0f");
                    ImGui::TableNextColumn();
                    const auto l_it = l_oFoe.m_mapFile.find(l_strF);
                    const double l_dFile = l_it != l_oFoe.m_mapFile.end() ? l_it->second : l_dV;
                    if (std::fabs(l_dFile - l_dV) > 1e-6) ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.3f, 1.0f), l_bFrac ? "%.2f" : "%.0f", l_dFile);
                    else ImGui::TextDisabled(l_bFrac ? "%.2f" : "%.0f", l_dFile);
                }
                ImGui::EndTable();
            }
            if (ImGui::Button("Apply to this fight") && m_fnApply) m_fnApply(l_oFoe.m_iIndex, l_mapE);
            ImGui::SameLine();
            if (ImGui::Button("Save to enemies.json") && m_fnSave) { if (m_fnApply) m_fnApply(l_oFoe.m_iIndex, l_mapE); m_fnSave(l_oFoe.m_strId, l_mapE, m_szWhy); }
            ImGui::SameLine();
            if (ImGui::Button("Reset")) l_mapE = l_oFoe.m_mapFight;
        }
        ImGui::PopID();
    }
    if (!l_oF.m_strLastSave.empty()) ImGui::TextWrapped("%s", l_oF.m_strLastSave.c_str());
    ImGui::End();
}

}  // namespace toms
