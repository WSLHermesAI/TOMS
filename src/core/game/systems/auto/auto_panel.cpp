// auto_panel.cpp -- the Auto-play panel (auto_panel.h)
#include "auto_panel.h"
#include "field_keys.h"   // toms::field
#include "game_names.h"   // toms::item_use

#include "imgui_scale.h"

#include <imgui.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace toms {

namespace {
const char* const g_arrItemUse[] = {item_use::g_pszNever, item_use::g_pszLowHp, item_use::g_pszAlways};

nlohmann::json f_ReadJson(const std::filesystem::path& l_oP) {
    std::ifstream l_oF(l_oP);
    if (!l_oF) return nlohmann::json();
    try { return nlohmann::json::parse(l_oF); } catch (...) { return nlohmann::json(); }
}

std::string f_RampText(const sAutoProfile& l_oP) {   // "8:0.6, 16:0.7"
    std::string l_strOut;
    char l_pszB[32];
    for (const auto& l_oR : l_oP.m_vSuccessRamp) {
        std::snprintf(l_pszB, sizeof l_pszB, "%s%d:%.2f", l_strOut.empty() ? "" : ", ", l_oR.first, l_oR.second);
        l_strOut += l_pszB;
    }
    return l_strOut;
}
std::vector<std::pair<int, float>> f_ParseRamp(const char* l_pszText) {
    std::vector<std::pair<int, float>> l_vOut;
    std::string l_strS(l_pszText);
    std::replace(l_strS.begin(), l_strS.end(), ',', ' ');
    std::istringstream l_oIn(l_strS);
    std::string l_strTok;
    while (l_oIn >> l_strTok) {
        int l_iF = 0;
        float l_fS = 0.0f;
        if (std::sscanf(l_strTok.c_str(), "%d:%f", &l_iF, &l_fS) == 2) l_vOut.push_back({l_iF, std::clamp(l_fS, 0.0f, 1.0f)});
    }
    std::sort(l_vOut.begin(), l_vOut.end());
    return l_vOut;
}
std::string f_StepsText(const std::vector<int>& l_vS) {
    std::string l_strOut;
    for (int l_i : l_vS) l_strOut += (l_strOut.empty() ? "" : ", ") + std::to_string(l_i);
    return l_strOut;
}
std::vector<int> f_ParseSteps(const char* l_pszText) {
    std::vector<int> l_vOut;
    std::string l_strS(l_pszText);
    std::replace(l_strS.begin(), l_strS.end(), ',', ' ');
    std::istringstream l_oIn(l_strS);
    int l_i = 0;
    while (l_oIn >> l_i) if (l_i > 0) l_vOut.push_back(l_i);
    return l_vOut.empty() ? std::vector<int>{12} : l_vOut;
}
void f_CopyText(char* l_pDst, size_t l_nSize, const std::string& l_strS) {
    std::snprintf(l_pDst, l_nSize, "%s", l_strS.c_str());
}
std::string f_Num(const nlohmann::json& l_jJ, const char* l_pszKey, int l_iDecimals = 0) {
    if (!l_jJ.is_object() || !l_jJ.contains(l_pszKey)) return "-";
    const nlohmann::json& l_jV = l_jJ[l_pszKey];
    char l_pszB[48];
    if (l_jV.is_number_float()) { std::snprintf(l_pszB, sizeof l_pszB, "%.*f", l_iDecimals, l_jV.get<double>()); return l_pszB; }
    if (l_jV.is_number()) return std::to_string(l_jV.get<long long>());
    if (l_jV.is_boolean()) return l_jV.get<bool>() ? "yes" : "no";
    if (l_jV.is_string()) return l_jV.get<std::string>();
    if (l_jV.is_array()) {
        std::string l_strOut;
        for (const auto& l_jE : l_jV) {
            if (!l_strOut.empty()) l_strOut += ", ";
            if (l_jE.is_object()) l_strOut += std::to_string(l_jE.value(field::g_pszFloor, 0)) + ":" + f_Num(l_jE, field::g_pszSuccess, 2);
            else l_strOut += l_jE.dump();
        }
        return l_strOut.empty() ? "-" : l_strOut;
    }
    return l_jV.dump();
}
std::string f_Pct(const nlohmann::json& l_jR, const char* l_pszOk, const char* l_pszAll) {
    const int l_iAll = l_jR.is_object() ? l_jR.value(l_pszAll, 0) : 0;
    if (l_iAll <= 0) return "-";
    char l_pszB[16];
    std::snprintf(l_pszB, sizeof l_pszB, "%d%%", (int)std::lround(100.0 * l_jR.value(l_pszOk, 0) / l_iAll));
    return l_pszB;
}
}  // namespace

std::string cAutoPanel::f_Hms(int l_iMs) {
    const int l_iS = std::max(0, l_iMs) / 1000;
    char l_pszB[24];
    std::snprintf(l_pszB, sizeof l_pszB, "%d:%02d:%02d", l_iS / 3600, l_iS / 60 % 60, l_iS % 60);
    return l_pszB;
}

void cAutoPanel::f_SetPresets(const nlohmann::json& l_jAutoplay) {
    m_jPresets = nlohmann::json::array();
    if (!l_jAutoplay.is_object()) return;
    m_oDefaults = f_AutoProfileFromJson(l_jAutoplay.value(field::g_pszDefaults, nlohmann::json::object()));
    m_fOffscreenSpeed = l_jAutoplay.value(field::g_pszOffscreenSpeed, m_fOffscreenSpeed);
    if (l_jAutoplay.contains(field::g_pszProfiles) && l_jAutoplay[field::g_pszProfiles].is_array()) m_jPresets = l_jAutoplay[field::g_pszProfiles];
    if (m_iPreset < 0 && !m_jPresets.empty()) {
        m_iPreset = std::min<int>(2, (int)m_jPresets.size() - 1);   // the average player first
        m_oEdit = f_AutoProfileFromJson(m_jPresets[(size_t)m_iPreset], m_oDefaults);
    } else if (m_iPreset < 0) m_oEdit = m_oDefaults;
    f_CopyText(m_arrRamp, sizeof m_arrRamp, f_RampText(m_oEdit));
    f_CopyText(m_arrSteps, sizeof m_arrSteps, f_StepsText(m_oEdit.m_vDetourSteps));
    f_CopyText(m_arrName, sizeof m_arrName, m_oEdit.m_strName);
    f_CopyText(m_arrStopAt, sizeof m_arrStopAt, m_oEdit.m_strStopAt);
}

sAutoRunRow cAutoPanel::f_ReadRun(const std::string& l_strDir) {
    namespace fs = std::filesystem;
    sAutoRunRow l_oR;
    l_oR.m_strDir = l_strDir;
    l_oR.m_strFolder = fs::path(l_strDir).filename().string();
    const nlohmann::json l_jRes = f_ReadJson(fs::path(l_strDir) / "result.json");   // name-ok (cGame::f_AutoWriteResult's file)
    if (l_jRes.is_object()) {
        l_oR.m_jParams = l_jRes.value(field::g_pszParams, nlohmann::json::object());
        l_oR.m_jResult = l_jRes.value(field::g_pszResult, nlohmann::json::object());
        l_oR.m_bFinished = !l_oR.m_jResult.value(field::g_pszStop, std::string()).empty();   // (written each game minute too: no stop yet)
        l_oR.m_jFloors = l_jRes.value(field::g_pszFloors, nlohmann::json::array());
    } else {
        l_oR.m_jParams = f_ReadJson(fs::path(l_strDir) / "profile.json");   // name-ok (auto_launch.cpp's file): still running
    }
    std::error_code l_oEc;
    l_oR.m_bRecord = fs::is_regular_file(fs::path(l_strDir) / "run.sqlite", l_oEc);   // name-ok (cRunRecord's file)
    fs::file_time_type l_oNewest = fs::file_time_type::min();
    for (const fs::directory_entry& l_oE : fs::directory_iterator(fs::path(l_strDir), l_oEc))
        if (l_oE.is_regular_file(l_oEc)) l_oNewest = std::max(l_oNewest, l_oE.last_write_time(l_oEc));
    if (l_oNewest != fs::file_time_type::min())
        l_oR.m_llQuietS = std::chrono::duration_cast<std::chrono::seconds>(fs::file_time_type::clock::now() - l_oNewest).count();
    return l_oR;
}

eAutoRunState cAutoPanel::f_State(const sAutoRunRow& l_oR, bool l_bOurs) {
    if (l_oR.m_bFinished) return eAutoRunState::Done;
    if (l_bOurs || (l_oR.m_llQuietS >= 0 && l_oR.m_llQuietS < g_iQuietS)) return eAutoRunState::Running;
    return l_oR.m_bRecord ? eAutoRunState::Stopped : eAutoRunState::NotStarted;
}

const char* cAutoPanel::f_StateShort(eAutoRunState l_eS) {
    switch (l_eS) {
        case eAutoRunState::Running: return "(running)";
        case eAutoRunState::NotStarted: return "(did not start)";
        case eAutoRunState::Stopped: return "(stopped)";
        default: return "";
    }
}

const char* cAutoPanel::f_StateWhy(eAutoRunState l_eS) {
    switch (l_eS) {
        case eAutoRunState::NotStarted: return "its game never started (see run.log in its folder)";
        case eAutoRunState::Stopped: return "ended with no result: closed, stopped or crashed (see run.log in its folder)";
        default: return "";
    }
}

void cAutoPanel::f_Rescan() {
    namespace fs = std::filesystem;
    m_vRuns.clear();
    m_bScanned = true;
    std::error_code l_oEc;
    if (!fs::is_directory(m_strRoot, l_oEc)) return;
    for (const fs::directory_entry& l_oE : fs::directory_iterator(m_strRoot, l_oEc))
        if (l_oE.is_directory()) m_vRuns.push_back(f_ReadRun(l_oE.path().string()));
    std::sort(m_vRuns.begin(), m_vRuns.end(), [](const sAutoRunRow& l_oA, const sAutoRunRow& l_oB) { return l_oA.m_strFolder > l_oB.m_strFolder; });   // newest first
}

std::vector<std::pair<std::string, std::vector<std::string>>> cAutoPanel::f_CompareLines(const std::vector<const sAutoRunRow*>& l_vRuns) {
    std::vector<std::pair<std::string, std::vector<std::string>>> l_vOut;
    auto l_fnLine = [&](const std::string& l_strLabel, const std::function<std::string(const sAutoRunRow&)>& l_fnValue) {
        std::vector<std::string> l_vV;
        for (const sAutoRunRow* l_pR : l_vRuns) l_vV.push_back(l_fnValue(*l_pR));
        l_vOut.push_back({l_strLabel, l_vV});
    };
    // the settings
    for (const char* l_pszK : {field::g_pszName, field::g_pszSuccess, field::g_pszSuccessRamp, field::g_pszDetour, field::g_pszLoot, field::g_pszThinkMs, field::g_pszPlayMs,
                               field::g_pszStepMs, field::g_pszDetourSteps, field::g_pszRetries, field::g_pszItemUse, field::g_pszHpBelow, field::g_pszUseUltimate, field::g_pszUseSpells,
                               field::g_pszOpenGates, field::g_pszStopOnDeath, field::g_pszMaxMinutes, field::g_pszStopAt, field::g_pszUntil, field::g_pszSeed})
        l_fnLine(std::string("set: ") + l_pszK, [l_pszK](const sAutoRunRow& l_oR) { return f_Num(l_oR.m_jParams, l_pszK, 2); });
    // what happened
    l_fnLine("game time", [](const sAutoRunRow& l_oR) { return l_oR.m_bFinished ? f_Hms(l_oR.m_jResult.value(field::g_pszGameMs, 0)) : std::string(f_StateShort(f_State(l_oR, false))); });
    l_fnLine("highest floor", [](const sAutoRunRow& l_oR) { return f_Num(l_oR.m_jResult, field::g_pszMaxFloor); });
    l_fnLine("last floor", [](const sAutoRunRow& l_oR) { return f_Num(l_oR.m_jResult, field::g_pszFloor); });
    l_fnLine("Lv", [](const sAutoRunRow& l_oR) { return f_Num(l_oR.m_jResult, field::g_pszLv); });
    l_fnLine("ATK / DEF / max HP", [](const sAutoRunRow& l_oR) { return f_Num(l_oR.m_jResult, field::g_pszAtk) + " / " + f_Num(l_oR.m_jResult, field::g_pszDef) + " / " + f_Num(l_oR.m_jResult, field::g_pszMaxhp); });
    l_fnLine("fights", [](const sAutoRunRow& l_oR) { return f_Num(l_oR.m_jResult, field::g_pszFights); });
    l_fnLine("time in fights", [](const sAutoRunRow& l_oR) { return l_oR.m_bFinished ? f_Hms(l_oR.m_jResult.value(field::g_pszMs, 0)) : std::string("-"); });
    l_fnLine("deaths", [](const sAutoRunRow& l_oR) { return f_Num(l_oR.m_jResult, field::g_pszDeaths); });
    l_fnLine("HP lost", [](const sAutoRunRow& l_oR) { return f_Num(l_oR.m_jResult, field::g_pszHpLost); });
    l_fnLine("attacks done right", [](const sAutoRunRow& l_oR) { return f_Pct(l_oR.m_jResult, field::g_pszHits, field::g_pszAttacks); });
    l_fnLine("answers done right", [](const sAutoRunRow& l_oR) { return f_Pct(l_oR.m_jResult, field::g_pszAnswersOk, field::g_pszAnswers); });
    l_fnLine("items used", [](const sAutoRunRow& l_oR) { return f_Num(l_oR.m_jResult, field::g_pszItemsUsed); });
    l_fnLine("steps", [](const sAutoRunRow& l_oR) { return f_Num(l_oR.m_jResult, field::g_pszSteps); });
    l_fnLine("tries at no way on", [](const sAutoRunRow& l_oR) { return f_Num(l_oR.m_jResult, field::g_pszRetries); });
    l_fnLine("stopped", [](const sAutoRunRow& l_oR) { return f_Num(l_oR.m_jResult, field::g_pszStop); });
    return l_vOut;
}

// ---------------------------------------------------------------- drawing
void cAutoPanel::f_Draw(const sAutoPanelFrame& l_oF) {
    if (!m_bShown) return;
    m_oLaunch.f_Poll();
    const int l_iRunning = m_oLaunch.f_Running();
    if (!m_bScanned || l_iRunning != m_iLastRunning) f_Rescan();   // a run ended: its result
    m_iLastRunning = l_iRunning;
    ImGui::SetNextWindowSize(imgui_scale::f_WindowSize(760.0f, 640.0f), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Auto-play (F7)", &m_bShown)) { ImGui::End(); return; }
    if (ImGui::CollapsingHeader("Settings", ImGuiTreeNodeFlags_DefaultOpen)) f_DrawSettings();
    if (ImGui::CollapsingHeader("Here (on screen)", ImGuiTreeNodeFlags_DefaultOpen)) f_DrawHere(l_oF);
    if (ImGui::CollapsingHeader("Offscreen runs", ImGuiTreeNodeFlags_DefaultOpen)) f_DrawOffscreen(l_oF);
    m_strAssets = l_oF.m_strAssetDir;
    if (ImGui::CollapsingHeader("Results", ImGuiTreeNodeFlags_DefaultOpen)) f_DrawResults();
    ImGui::End();
}

void cAutoPanel::f_DrawSettings() {
    // a ready-made one
    std::string l_strPreview = m_iPreset >= 0 && m_iPreset < (int)m_jPresets.size() ? m_jPresets[(size_t)m_iPreset].value(field::g_pszName, std::string("?")) : std::string("(by hand)");
    if (ImGui::BeginCombo("ready-made", l_strPreview.c_str())) {
        for (int l_i = 0; l_i < (int)m_jPresets.size(); l_i++) {
            const std::string l_strN = m_jPresets[(size_t)l_i].value(field::g_pszName, std::string("?"));
            if (ImGui::Selectable(l_strN.c_str(), l_i == m_iPreset)) {
                m_iPreset = l_i;
                m_oEdit = f_AutoProfileFromJson(m_jPresets[(size_t)l_i], m_oDefaults);
                f_CopyText(m_arrRamp, sizeof m_arrRamp, f_RampText(m_oEdit));
                f_CopyText(m_arrSteps, sizeof m_arrSteps, f_StepsText(m_oEdit.m_vDetourSteps));
                f_CopyText(m_arrName, sizeof m_arrName, m_oEdit.m_strName);
                f_CopyText(m_arrStopAt, sizeof m_arrStopAt, m_oEdit.m_strStopAt);
                f_CopyText(m_arrUntil, sizeof m_arrUntil, m_oEdit.m_strUntil);
            }
        }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("data/autoplay.json \"profiles\"; any change below is by hand");
    bool l_bChanged = false;
    l_bChanged |= ImGui::InputText("name", m_arrName, sizeof m_arrName);
    l_bChanged |= ImGui::SliderFloat("success", &m_oEdit.m_fSuccess, 0.0f, 1.0f, "%.2f");
    ImGui::SetItemTooltip("the chance each battle command is done right: an attack's play, the answer to a monster's beat, a guard, a dodge");
    l_bChanged |= ImGui::InputText("success by floor", m_arrRamp, sizeof m_arrRamp);
    ImGui::SetItemTooltip("floor:success from that floor on, e.g. \"8:0.6, 16:0.7\" (empty: success everywhere)");
    l_bChanged |= ImGui::SliderFloat("detour (monsters)", &m_oEdit.m_fDetour, 0.0f, 1.0f, "%.2f");
    ImGui::SetItemTooltip("the chance it goes for a monster it can reach safely (0: only those in its way)");
    l_bChanged |= ImGui::SliderFloat("loot (items)", &m_oEdit.m_fLoot, 0.0f, 1.0f, "%.2f");
    l_bChanged |= ImGui::SliderInt("think ms", &m_oEdit.m_iThinkMs, 0, 2000);
    ImGui::SetItemTooltip("its reaction: before each decision and each attack");
    l_bChanged |= ImGui::SliderInt("play ms", &m_oEdit.m_iPlayMs, 0, 4000);
    ImGui::SetItemTooltip("an attack's play: how long a person takes over it (a bow's pull, the sword's cuts), after the reaction");
    l_bChanged |= ImGui::SliderInt("step ms", &m_oEdit.m_iStepMs, 30, 400);
    l_bChanged |= ImGui::InputText("detour steps", m_arrSteps, sizeof m_arrSteps);
    ImGui::SetItemTooltip("the detour limit, then its larger tries when there is no way on (Q188, Q189): \"12, 20, 50\"");
    l_bChanged |= ImGui::SliderInt("retries", &m_oEdit.m_iRetries, 1, 20);
    ImGui::SetItemTooltip("failed tries at each limit before the next; after the last limit's it stops");
    int l_iUse = 1;
    for (int l_i = 0; l_i < 3; l_i++) if (m_oEdit.m_strItemUse == g_arrItemUse[l_i]) l_iUse = l_i;
    if (ImGui::Combo("items", &l_iUse, g_arrItemUse, 3)) { m_oEdit.m_strItemUse = g_arrItemUse[l_iUse]; l_bChanged = true; }
    ImGui::SetItemTooltip("never; lowHp: a potion under the line below, in a fight too, and one before a fight it makes safe; always: the same");
    l_bChanged |= ImGui::SliderFloat("HP below", &m_oEdit.m_fHpBelow, 0.0f, 1.0f, "%.2f");
    l_bChanged |= ImGui::SliderFloat("Defend at a hit of", &m_oEdit.m_fDefendAt, 0.0f, 1.0f, "%.2f");   // (a share of his HP; 0: never)
    l_bChanged |= ImGui::Checkbox("the ultimate", &m_oEdit.m_bUltimate);
    ImGui::SetItemTooltip("the ultimate, whenever its gauge is full (Q197)");
    ImGui::SameLine();
    l_bChanged |= ImGui::Checkbox("spells", &m_oEdit.m_bSpells);
    ImGui::SetItemTooltip("a spell on a monster weak to it, or when low on HP (Q197)");
    l_bChanged |= ImGui::Checkbox("gates open", &m_oEdit.m_bOpenGates);
    ImGui::SetItemTooltip("gates an event opens count as open (Q188)");
    ImGui::SameLine();
    l_bChanged |= ImGui::Checkbox("stop on death", &m_oEdit.m_bStopOnDeath);
    l_bChanged |= ImGui::SliderInt("max minutes", &m_oEdit.m_iMaxMinutes, 5, 1200);
    ImGui::SetItemTooltip("of game time");
    l_bChanged |= ImGui::InputText("stop at floor", m_arrStopAt, sizeof m_arrStopAt);
    l_bChanged |= ImGui::InputText("until (target)", m_arrUntil, sizeof m_arrUntil);
    ImGui::SetItemTooltip("a quick check: it stops, done, once the game sets this run flag (\"chest.opened.chest_f05\"; empty: none)");
    if (!m_vTargets.empty()) {
        ImGui::SameLine();
        if (ImGui::BeginCombo("##targets", "pick", ImGuiComboFlags_NoPreview)) {
            if (ImGui::Selectable("(none)")) { m_arrUntil[0] = 0; l_bChanged = true; }
            for (const std::string& l_strT : m_vTargets)
                if (ImGui::Selectable(l_strT.c_str(), l_strT == m_arrUntil)) { f_CopyText(m_arrUntil, sizeof m_arrUntil, l_strT); l_bChanged = true; }
            ImGui::EndCombo();
        }
    }
    l_bChanged |= ImGui::Checkbox("chest keys", &m_oEdit.m_bChestKeys);
    ImGui::SetItemTooltip("each chest's key given at the start (one a chest in data/chests.json), so it opens every chest it is shown");
    int l_iSeed = (int)m_oEdit.m_uSeed;
    if (ImGui::InputInt("seed", &l_iSeed)) { m_oEdit.m_uSeed = (uint32_t)std::max(0, l_iSeed); l_bChanged = true; }
    if (l_bChanged) m_iPreset = -1;   // changed by hand
    m_oEdit.m_strName = m_arrName;
    m_oEdit.m_strStopAt = m_arrStopAt;
    m_oEdit.m_strUntil = m_arrUntil;
    m_oEdit.m_vSuccessRamp = f_ParseRamp(m_arrRamp);
    m_oEdit.m_vDetourSteps = f_ParseSteps(m_arrSteps);
}

const std::vector<float>& cAutoPanel::f_Speeds() {
    static const std::vector<float> l_vSpeeds = {0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 8.0f, 16.0f, 32.0f};
    return l_vSpeeds;
}

void cAutoPanel::f_DrawHere(const sAutoPanelFrame& l_oF) {
    if (!l_oF.m_bRunning) {
        if (ImGui::Button("Start here")) { sAutoProfile l_oP = m_oEdit; l_oP.m_fSpeed = m_fHereSpeed; if (m_fnStart) m_fnStart(l_oP); }
        ImGui::SetItemTooltip("auto-play takes over this game from where it is (a new game first, from the title)");
    } else {
        if (ImGui::Button(l_oF.m_bPaused ? "Continue" : "Pause") && m_fnPause) m_fnPause(!l_oF.m_bPaused);
        ImGui::SetItemTooltip("the game waits where it is, then goes on (also the Pause key)");
        ImGui::SameLine();
        if (ImGui::Button("Stop") && m_fnStop) m_fnStop();
    }
    ImGui::SameLine();
    const float l_fNow = l_oF.m_bRunning ? l_oF.m_fSpeed : m_fHereSpeed;
    for (float l_fS : f_Speeds()) {
        char l_pszB[12];
        if (l_fS < 1.0f) std::snprintf(l_pszB, sizeof l_pszB, "x%.2g", l_fS); else std::snprintf(l_pszB, sizeof l_pszB, "x%d", (int)l_fS);
        if (ImGui::RadioButton(l_pszB, std::fabs(l_fNow - l_fS) < 0.01f)) {
            m_fHereSpeed = l_fS;
            if (l_oF.m_bRunning && m_fnSpeed) m_fnSpeed(l_fS);
        }
        ImGui::SameLine();
    }
    ImGui::NewLine();
    if (!l_oF.m_strUntil.empty()) ImGui::Text("target: %s", l_oF.m_strUntil.c_str());
    ImGui::Text("%s  %s  floor %s (highest %d)  fights %d  detour limit %d", l_oF.m_bRunning ? (l_oF.m_bPaused ? "PAUSED" : "RUNNING") : "stopped",
                f_Hms(l_oF.m_iGameMs).c_str(), l_oF.m_strFloor.c_str(), l_oF.m_iMaxFloor, l_oF.m_iFights, l_oF.m_iDetour);
    if (!l_oF.m_strGoal.empty()) ImGui::TextWrapped("going for: %s", l_oF.m_strGoal.c_str());
    if (!l_oF.m_strStop.empty()) ImGui::TextWrapped("stopped: %s", l_oF.m_strStop.c_str());
    if (l_oF.m_pLog && !l_oF.m_pLog->empty() && ImGui::BeginChild("autolog", ImVec2(0, 110), ImGuiChildFlags_Border)) {
        const size_t l_nFrom = l_oF.m_pLog->size() > 200 ? l_oF.m_pLog->size() - 200 : 0;
        for (size_t l_n = l_nFrom; l_n < l_oF.m_pLog->size(); l_n++) ImGui::TextUnformatted((*l_oF.m_pLog)[l_n].c_str());
        if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 4.0f) ImGui::SetScrollHereY(1.0f);
    }
    if (l_oF.m_pLog && !l_oF.m_pLog->empty()) ImGui::EndChild();
}

void cAutoPanel::f_LaunchOne(const sAutoProfile& l_oP, const std::string& l_strAssets) {
    sAutoProfile l_oRun = l_oP;
    l_oRun.m_fSpeed = m_fOffscreenSpeed;
    std::string l_strErr;
    if (!m_oLaunch.f_Launch(f_AutoProfileToJson(l_oRun), m_strRoot, l_strAssets, l_strErr)) m_strMessage = l_strErr;
}

void cAutoPanel::f_DrawOffscreen(const sAutoPanelFrame& l_oF) {
    ImGui::SetNextItemWidth(120);
    ImGui::SliderInt("runs", &m_iRuns, 1, 10);
    ImGui::SetItemTooltip("this many runs of the settings, seeds seed, seed+1, ... (success is a chance: more runs, a truer picture)");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(120);
    ImGui::SliderFloat("speed", &m_fOffscreenSpeed, 1.0f, 32.0f, "x%.0f");
    ImGui::SetItemTooltip("game updates a frame in an offscreen run");
    if (ImGui::Button("Run offscreen")) {
        m_strMessage.clear();
        for (int l_i = 0; l_i < m_iRuns; l_i++) {
            sAutoProfile l_oP = m_oEdit;
            l_oP.m_uSeed = m_oEdit.m_uSeed + (uint32_t)l_i;
            f_LaunchOne(l_oP, l_oF.m_strAssetDir);
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Run every ready-made")) {
        m_strMessage.clear();
        for (const auto& l_jP : m_jPresets) f_LaunchOne(f_AutoProfileFromJson(l_jP, m_oDefaults), l_oF.m_strAssetDir);
    }
    ImGui::SameLine();
    if (m_oLaunch.f_Running() > 0 && ImGui::Button("Stop all")) m_oLaunch.f_StopAll();
    ImGui::Text("%d running, %d started here", m_oLaunch.f_Running(), (int)m_oLaunch.f_Jobs().size());
    for (const sAutoJob& l_oJ : m_oLaunch.f_Jobs())
        if (l_oJ.m_bDone && l_oJ.m_iExit != 0) ImGui::TextColored(ImVec4(1, 0.5f, 0.4f, 1), "%s ended with %d (see run.log in its folder)", l_oJ.m_strName.c_str(), l_oJ.m_iExit);
    if (!m_strMessage.empty()) ImGui::TextColored(ImVec4(1, 0.5f, 0.4f, 1), "%s", m_strMessage.c_str());
    ImGui::TextDisabled("results go to %s", m_strRoot.c_str());
}

void cAutoPanel::f_DrawResults() {
    if (ImGui::Button("Read again")) f_Rescan();
    ImGui::SameLine();
    if (ImGui::Button("Untick all")) m_setTicked.clear();
    ImGui::SameLine();
    if (ImGui::Button("Replays...")) {   // the list of runs to play back, in its own window (docs/gameplay/34 §6.5)
        std::string l_strErr;
        m_strReplayMsg = cAutoLaunch::f_LaunchReplay(m_strRoot, m_strAssets, l_strErr) ? "the list of runs opens in its own window" : l_strErr;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("%d runs; tick two or more to compare them", (int)m_vRuns.size());
    const ImGuiTableFlags l_eFlags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_ScrollX | ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingFixedFit;
    if (ImGui::BeginTable("autoruns", 16, l_eFlags, ImVec2(0, 220))) {
        ImGui::TableSetupScrollFreeze(2, 1);
        for (const char* l_pszH : {"", "run", "success", "ramp", "detour", "loot", "think", "steps", "items", "time", "floor", "Lv", "fights", "deaths", "answers", "stopped"})   // name-ok
            ImGui::TableSetupColumn(l_pszH);
        ImGui::TableHeadersRow();
        for (const sAutoRunRow& l_oR : m_vRuns) {
            ImGui::TableNextRow();
            ImGui::PushID(l_oR.m_strFolder.c_str());
            ImGui::TableNextColumn();
            bool l_bTick = m_setTicked.count(l_oR.m_strFolder) > 0;
            if (ImGui::Checkbox("##t", &l_bTick)) { if (l_bTick) m_setTicked.insert(l_oR.m_strFolder); else m_setTicked.erase(l_oR.m_strFolder); }
            ImGui::TableNextColumn();
            if (ImGui::Selectable(l_oR.m_jParams.value(field::g_pszName, l_oR.m_strFolder).c_str(), m_strOpen == l_oR.m_strFolder)) m_strOpen = m_strOpen == l_oR.m_strFolder ? std::string() : l_oR.m_strFolder;
            ImGui::SetItemTooltip("%s", l_oR.m_strFolder.c_str());
            const nlohmann::json& l_jP = l_oR.m_jParams;
            const nlohmann::json& l_jR = l_oR.m_jResult;
            for (const std::string& l_strV : {f_Num(l_jP, field::g_pszSuccess, 2), f_Num(l_jP, field::g_pszSuccessRamp), f_Num(l_jP, field::g_pszDetour, 2),
                                             f_Num(l_jP, field::g_pszLoot, 2), f_Num(l_jP, field::g_pszThinkMs), f_Num(l_jP, field::g_pszDetourSteps), f_Num(l_jP, field::g_pszItemUse)}) {
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(l_strV.c_str());
            }
            ImGui::TableNextColumn();
            bool l_bOurs = false;
            for (const sAutoJob& l_oJ : m_oLaunch.f_Jobs()) l_bOurs = l_bOurs || (!l_oJ.m_bDone && std::filesystem::path(l_oJ.m_strDir).filename().string() == l_oR.m_strFolder);
            const eAutoRunState l_eState = f_State(l_oR, l_bOurs);
            ImGui::TextUnformatted(l_oR.m_bFinished ? f_Hms(l_jR.value(field::g_pszGameMs, 0)).c_str() : f_StateShort(l_eState));
            for (const std::string& l_strV : {f_Num(l_jR, field::g_pszMaxFloor), f_Num(l_jR, field::g_pszLv), f_Num(l_jR, field::g_pszFights), f_Num(l_jR, field::g_pszDeaths),
                                             f_Pct(l_jR, field::g_pszAnswersOk, field::g_pszAnswers), l_oR.m_bFinished ? f_Num(l_jR, field::g_pszStop) : std::string(f_StateWhy(l_eState))}) {
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(l_strV.c_str());
            }
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    // a run's floors
    for (const sAutoRunRow& l_oR : m_vRuns) {
        if (l_oR.m_strFolder != m_strOpen) continue;
        ImGui::Text("%s: its floors", l_oR.m_strFolder.c_str());
        ImGui::SameLine();
        if (ImGui::Button("Replay")) {   // its record played back, in its own window (docs/gameplay/34 §6)
            std::string l_strErr;
            m_strReplayMsg = cAutoLaunch::f_LaunchReplay(l_oR.m_strDir, m_strAssets, l_strErr) ? "the replay starts in its own window" : l_strErr;
        }
        if (!m_strReplayMsg.empty()) { ImGui::SameLine(); ImGui::TextDisabled("%s", m_strReplayMsg.c_str()); }
        if (ImGui::BeginTable("autofloors", 9, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit, ImVec2(0, 180))) {
            for (const char* l_pszH : {"floor", "time", "fights", "EXP", "gold", "Lv", "HP lost", "items", "deaths"}) ImGui::TableSetupColumn(l_pszH);
            ImGui::TableHeadersRow();
            for (const auto& l_jF : l_oR.m_jFloors) {
                ImGui::TableNextRow();
                const std::string l_arrV[] = {f_Num(l_jF, field::g_pszFloor), f_Hms(l_jF.value(field::g_pszMs, 0)), f_Num(l_jF, field::g_pszFights), f_Num(l_jF, field::g_pszExp),
                                              f_Num(l_jF, field::g_pszGold), f_Num(l_jF, field::g_pszLvStart) + " > " + f_Num(l_jF, field::g_pszLvEnd), f_Num(l_jF, field::g_pszHpLost),
                                              f_Num(l_jF, field::g_pszItemsUsed), f_Num(l_jF, field::g_pszDeaths)};
                for (const std::string& l_strV : l_arrV) { ImGui::TableNextColumn(); ImGui::TextUnformatted(l_strV.c_str()); }
            }
            ImGui::EndTable();
        }
    }
    // the ticked side by side
    std::vector<const sAutoRunRow*> l_vTicked;
    for (const sAutoRunRow& l_oR : m_vRuns) if (m_setTicked.count(l_oR.m_strFolder)) l_vTicked.push_back(&l_oR);
    if (l_vTicked.size() < 2) return;
    ImGui::Text("Compare (%d runs; what differs in yellow)", (int)l_vTicked.size());
    const auto l_vLines = f_CompareLines(l_vTicked);
    if (ImGui::BeginTable("autocompare", 1 + (int)l_vTicked.size(), ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollX | ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("");
        for (const sAutoRunRow* l_pR : l_vTicked) ImGui::TableSetupColumn(l_pR->m_strFolder.c_str());
        ImGui::TableHeadersRow();
        for (const auto& [l_strLabel, l_vV] : l_vLines) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(l_strLabel.c_str());
            const bool l_bDiffers = std::any_of(l_vV.begin(), l_vV.end(), [&](const std::string& l_strV) { return l_strV != l_vV.front(); });
            for (const std::string& l_strV : l_vV) {
                ImGui::TableNextColumn();
                if (l_bDiffers) ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.3f, 1.0f), "%s", l_strV.c_str());
                else ImGui::TextUnformatted(l_strV.c_str());
            }
        }
        ImGui::EndTable();
    }
}

}  // namespace toms
