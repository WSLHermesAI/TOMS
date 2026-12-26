// replay_browser.cpp -- the list of auto-play runs to play back (replay_browser.h)
#include "replay_browser.h"
#include "field_keys.h"   // toms::field

#include <imgui.h>
#include "replay_ui_scale.h"   // the list drawn larger (x2)
#include <json.hpp>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shobjidl.h>
#endif

namespace toms {

namespace fs = std::filesystem;

namespace {
std::string f_Clock(int l_iMs) {
    const int l_iS = std::max(0, l_iMs) / 1000;
    char l_szB[32];
    std::snprintf(l_szB, sizeof l_szB, "%d:%02d:%02d", l_iS / 3600, l_iS / 60 % 60, l_iS % 60);
    return l_szB;
}
std::string f_Lower(std::string l_strS) {
    for (char& l_cC : l_strS) l_cC = (char)std::tolower((unsigned char)l_cC);
    return l_strS;
}
// "20261214_121916_..." -> "2026-12-14 12:19"
std::string f_WhenOf(const std::string& l_strName) {
    if (l_strName.size() < 15 || l_strName[8] != '_') return std::string();
    for (int l_i = 0; l_i < 15; l_i++) if (l_i != 8 && !std::isdigit((unsigned char)l_strName[(size_t)l_i])) return std::string();
    return l_strName.substr(0, 4) + "-" + l_strName.substr(4, 2) + "-" + l_strName.substr(6, 2) + " " + l_strName.substr(9, 2) + ":" + l_strName.substr(11, 2);
}
bool f_ReadRow(const fs::path& l_oDir, sReplayRow& l_oR) {
    std::error_code l_oEc;
    const bool l_bResult = fs::is_regular_file(l_oDir / "result.json", l_oEc);   // name-ok (cGame::f_AutoWriteResult's file)
    l_oR.m_bRecord = fs::is_regular_file(l_oDir / "run.sqlite", l_oEc);          // name-ok (cRunRecord's file)
    if (!l_bResult && !l_oR.m_bRecord) return false;
    l_oR.m_strDir = l_oDir.string();
    l_oR.m_strFolder = l_oDir.filename().string();
    l_oR.m_strWhen = f_WhenOf(l_oR.m_strFolder);
    if (l_bResult) {
        std::ifstream l_oF(l_oDir / "result.json");   // name-ok
        const nlohmann::json l_jR = nlohmann::json::parse(l_oF, nullptr, false);
        if (l_jR.is_object()) {
            const nlohmann::json l_jP = l_jR.value(field::g_pszParams, nlohmann::json::object());
            const nlohmann::json l_jRes = l_jR.value(field::g_pszResult, nlohmann::json::object());
            l_oR.m_strProfile = l_jP.value(field::g_pszName, std::string());
            l_oR.m_iSeed = (int)l_jP.value(field::g_pszSeed, 0u);
            l_oR.m_strStop = l_jRes.value(field::g_pszStop, std::string());
            l_oR.m_iGameMs = l_jRes.value(field::g_pszGameMs, 0);
            l_oR.m_iMaxFloor = l_jRes.value(field::g_pszMaxFloor, 0);
            l_oR.m_iLv = l_jRes.value(field::g_pszLv, 0);
        }
    }
    if (l_oR.m_strProfile.empty()) l_oR.m_strProfile = l_oR.m_strFolder;
    return true;
}
}  // namespace

std::vector<sReplayRow> cReplayBrowser::f_Scan(const std::string& l_strRoot) {
    std::vector<sReplayRow> l_vOut;
    std::error_code l_oEc;
    const fs::path l_oRoot(l_strRoot);
    if (!fs::is_directory(l_oRoot, l_oEc)) return l_vOut;
    sReplayRow l_oSelf;
    if (f_ReadRow(l_oRoot, l_oSelf)) { l_vOut.push_back(l_oSelf); return l_vOut; }   // the folder is itself a run
    for (fs::directory_iterator l_it(l_oRoot, l_oEc), l_itEnd; !l_oEc && l_it != l_itEnd; l_it.increment(l_oEc)) {
        if (!l_it->is_directory(l_oEc)) continue;
        sReplayRow l_oR;
        if (f_ReadRow(l_it->path(), l_oR)) l_vOut.push_back(l_oR);
    }
    std::sort(l_vOut.begin(), l_vOut.end(), [](const sReplayRow& l_oA, const sReplayRow& l_oB) { return l_oA.m_strFolder > l_oB.m_strFolder; });   // newest first
    return l_vOut;
}

void cReplayBrowser::f_SetRoot(const std::string& l_strRoot) {
    m_strRoot = l_strRoot;
    std::snprintf(m_szRoot, sizeof m_szRoot, "%s", m_strRoot.c_str());
    f_Rescan();
    m_bScanned = true;
}

bool cReplayBrowser::f_ChooseFolder() {
#ifdef _WIN32
    bool l_bOk = false;
    const HRESULT l_hInit = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    IFileOpenDialog* l_pDlg = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&l_pDlg)))) {
        DWORD l_uOpts = 0;
        l_pDlg->GetOptions(&l_uOpts);
        l_pDlg->SetOptions(l_uOpts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
        l_pDlg->SetTitle(L"A folder of auto-play runs (or one run)");
        std::error_code l_oEc;
        const fs::path l_oStart = fs::absolute(fs::path(m_strRoot), l_oEc);
        IShellItem* l_pStart = nullptr;
        if (!l_oEc && SUCCEEDED(SHCreateItemFromParsingName(l_oStart.wstring().c_str(), nullptr, IID_PPV_ARGS(&l_pStart)))) {
            l_pDlg->SetFolder(l_pStart);
            l_pStart->Release();
        }
        IShellItem* l_pItem = nullptr;
        if (SUCCEEDED(l_pDlg->Show(nullptr)) && SUCCEEDED(l_pDlg->GetResult(&l_pItem))) {
            PWSTR l_pszPath = nullptr;
            if (SUCCEEDED(l_pItem->GetDisplayName(SIGDN_FILESYSPATH, &l_pszPath))) {
                f_SetRoot(fs::path(l_pszPath).string());
                CoTaskMemFree(l_pszPath);
                l_bOk = true;
            }
            l_pItem->Release();
        }
        l_pDlg->Release();
    }
    if (SUCCEEDED(l_hInit)) CoUninitialize();
    return l_bOk;
#else
    m_strMessage = "the folder dialog is on Windows only: type the folder";
    return false;
#endif
}

void cReplayBrowser::f_Draw(float l_fScreenW, float l_fScreenH) {
    if (!m_bShown) return;
    if (!m_bScanned) f_SetRoot(m_strRoot);
    const cReplayUiScale l_oScale(m_fUiScale / imgui_scale::f_Screen());   // (its style pushed until the end of f_Draw, after ImGui::End)
    const float l_fS = m_fUiScale;
    const ImVec2 l_v2Size(std::min(l_fScreenW - 20.0f, 1200.0f * l_fS), std::min(l_fScreenH - 20.0f, 640.0f * l_fS));
    ImGui::SetNextWindowPos(ImVec2((l_fScreenW - l_v2Size.x) * 0.5f, (l_fScreenH - l_v2Size.y) * 0.5f), ImGuiCond_Appearing);
    ImGui::SetNextWindowSize(l_v2Size, ImGuiCond_Appearing);
    ImGui::SetNextWindowBgAlpha(0.95f);
    ImGui::Begin("Replays", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);   // name-ok (an ImGui window)
    l_oScale.f_Begun();
    // the folder: typed (Enter reads it), or chosen
    ImGui::TextUnformatted("Folder");
    ImGui::SameLine();
    const ImGuiStyle& l_oSt = ImGui::GetStyle();
    const float l_fButtons = ImGui::CalcTextSize("Choose folder...").x + ImGui::CalcTextSize("Read again").x + 4.0f * l_oSt.FramePadding.x + 2.0f * l_oSt.ItemSpacing.x;
    ImGui::SetNextItemWidth(std::max(200.0f, ImGui::GetContentRegionAvail().x - l_fButtons));
    if (ImGui::InputText("##root", m_szRoot, sizeof m_szRoot, ImGuiInputTextFlags_EnterReturnsTrue)) f_SetRoot(m_szRoot);
    ImGui::SameLine();
    if (ImGui::Button("Choose folder...")) f_ChooseFolder();
    ImGui::SameLine();
    if (ImGui::Button("Read again")) f_SetRoot(m_szRoot);
    // the filter and the speed to play at
    ImGui::TextUnformatted("Filter");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(170.0f * l_fS);
    ImGui::InputTextWithHint("##filter", "profile, stop...", m_szFilter, sizeof m_szFilter);
    ImGui::SameLine();
    ImGui::TextUnformatted(" Speed");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(130.0f * l_fS);
    ImGui::SliderFloat("##speed", &m_fSpeed, 0.25f, 32.0f, "x%.2g", ImGuiSliderFlags_Logarithmic);
    for (float l_fSp : {1.0f, 4.0f, 16.0f}) {
        ImGui::SameLine();
        char l_szB[8];
        std::snprintf(l_szB, sizeof l_szB, "x%.0f", l_fSp);
        if (ImGui::SmallButton(l_szB)) m_fSpeed = l_fSp;
    }
    // the runs
    const std::string l_strQ = f_Lower(m_szFilter);
    const float l_fTableH = ImGui::GetContentRegionAvail().y - ImGui::GetFrameHeightWithSpacing() - 4.0f;
    std::string l_strPick;
    if (ImGui::BeginTable("runs", 7, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable,
                          ImVec2(0.0f, l_fTableH))) {   // name-ok (ImGui id)
        ImGui::TableSetupScrollFreeze(0, 1);
        // each column as wide as its longest usual text; how it stopped takes the rest
        const char* l_arrHead[] = {"When", "Profile", "Seed", "Time", "Top", "Lv"};
        const char* l_arrWide[] = {"12-14 12:19", "beginner_50", "Seed", "0:00:00", "F00", "Lv"};
        for (int l_iC = 0; l_iC < 6; l_iC++)
            ImGui::TableSetupColumn(l_arrHead[l_iC], ImGuiTableColumnFlags_WidthFixed, ImGui::CalcTextSize(l_arrWide[l_iC]).x + 4.0f);
        ImGui::TableSetupColumn("How it stopped", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();
        int l_iShown = 0;
        for (int l_i = 0; l_i < (int)m_vRows.size(); l_i++) {
            const sReplayRow& l_oR = m_vRows[(size_t)l_i];
            if (!l_strQ.empty() && f_Lower(l_oR.m_strFolder + " " + l_oR.m_strProfile + " " + l_oR.m_strStop).find(l_strQ) == std::string::npos) continue;
            l_iShown++;
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::PushID(l_i);
            if (!l_oR.m_bRecord) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            if (ImGui::Selectable(l_oR.m_strWhen.empty() ? l_oR.m_strFolder.c_str() : l_oR.m_strWhen.c_str() + std::min<size_t>(5, l_oR.m_strWhen.size()), m_iSel == l_i,
                                  ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick)) {
                m_iSel = l_i;
                if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) l_strPick = l_oR.m_strDir;
            }
            if (ImGui::IsItemHovered()) l_oScale.f_Tooltip("%s\n%s%s", l_oR.m_strDir.c_str(), l_oR.m_strStop.c_str(), l_oR.m_bRecord ? "\n(double-click: play it)" : "\nno record (run.sqlite): it cannot be played back");
            ImGui::TableNextColumn(); ImGui::TextUnformatted(l_oR.m_strProfile.c_str());
            ImGui::TableNextColumn(); ImGui::Text("%d", l_oR.m_iSeed);
            ImGui::TableNextColumn(); ImGui::TextUnformatted(f_Clock(l_oR.m_iGameMs).c_str());
            ImGui::TableNextColumn(); ImGui::Text("F%02d", l_oR.m_iMaxFloor);
            ImGui::TableNextColumn(); ImGui::Text("%d", l_oR.m_iLv);
            ImGui::TableNextColumn(); ImGui::TextUnformatted(l_oR.m_strStop.empty() ? (l_oR.m_bRecord ? "(running or cut off)" : "-") : l_oR.m_strStop.c_str());
            if (!l_oR.m_bRecord) ImGui::PopStyleColor();
            ImGui::PopID();
        }
        if (l_iShown == 0) { ImGui::TableNextRow(); ImGui::TableNextColumn(); ImGui::TextDisabled(m_vRows.empty() ? "no runs in this folder" : "none matches the filter"); }
        ImGui::EndTable();
    }
    // Play the one selected
    const bool l_bCan = m_iSel >= 0 && m_iSel < (int)m_vRows.size() && m_vRows[(size_t)m_iSel].m_bRecord;
    if (!l_bCan) ImGui::BeginDisabled();
    if (ImGui::Button("Play")) l_strPick = m_vRows[(size_t)m_iSel].m_strDir;
    if (!l_bCan) ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::TextDisabled("%d runs. Double-click a run to play it.%s%s", (int)m_vRows.size(), m_strMessage.empty() ? "" : "  ", m_strMessage.c_str());
    ImGui::End();
    if (!l_strPick.empty()) {
        const auto l_it = std::find_if(m_vRows.begin(), m_vRows.end(), [&](const sReplayRow& l_oR) { return l_oR.m_strDir == l_strPick; });
        if (l_it != m_vRows.end() && !l_it->m_bRecord) m_strMessage = "that run has no record (run.sqlite)";
        else if (m_fnPick) m_fnPick(l_strPick, m_fSpeed);
    }
}

}  // namespace toms
