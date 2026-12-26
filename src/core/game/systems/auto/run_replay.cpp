// run_replay.cpp -- an auto-play run played back in the game (run_replay.h; docs/gameplay/34 §6.2)
#include "run_replay.h"
#include "field_keys.h"   // toms::field
#include "game_names.h"   // toms::rec_event
#include <imgui.h>
#include "replay_ui_scale.h"   // the bar drawn larger (x2)
#include <algorithm>
#include <cstdio>
#include <filesystem>

namespace toms {

namespace {
bool f_IsKey(const std::string& l_strKind) {   // what is checked against the record, in order
    return l_strKind == rec_event::g_pszFloor || l_strKind == rec_event::g_pszFight || l_strKind == rec_event::g_pszFightEnd ||
           l_strKind == rec_event::g_pszLevelUp;
}
std::string f_Clock(int l_iMs) {
    char l_szB[32];
    const int l_iS = l_iMs / 1000;
    std::snprintf(l_szB, sizeof l_szB, "%d:%02d:%02d", l_iS / 3600, l_iS / 60 % 60, l_iS % 60);
    return l_szB;
}
}  // namespace

bool cRunReplay::f_Load(const std::string& l_strFolder, const std::string& l_strGameVersion, const nlohmann::json& l_jDataHashes, std::string& l_strErr) {
    cRunRecord l_oRec;
    const std::string l_strPath = (std::filesystem::u8path(l_strFolder) / "run.sqlite").u8string();   // name-ok (the record's file in a run folder)
    if (!l_oRec.f_Open(l_strPath, l_strErr)) return false;
    auto l_fnRestart = std::move(m_fnRestart), l_fnPilot = std::move(m_fnPilot), l_fnClose = std::move(m_fnClose);   // (the game's answers stay)
    auto l_fnRestore = std::move(m_fnRestore);
    const float l_fUiScale = m_fUiScale;
    *this = cRunReplay{};
    m_fnRestart = std::move(l_fnRestart); m_fnPilot = std::move(l_fnPilot); m_fnClose = std::move(l_fnClose); m_fnRestore = std::move(l_fnRestore);
    m_fUiScale = l_fUiScale;
    m_strFolder = l_strFolder;
    m_jRun = l_oRec.f_Run();
    m_iDtMs = std::max(1, m_jRun.value(field::g_pszDtMs, 33));
    for (const sRecInput& l_oI : l_oRec.f_Inputs()) {
        m_mapCmds[l_oI.m_iUpdate].push_back(l_oI.m_oCmd);
        m_iLastUpdate = std::max(m_iLastUpdate, l_oI.m_iUpdate);
    }
    for (const sRecEvent& l_oE : l_oRec.f_Events()) {
        m_iLastUpdate = std::max(m_iLastUpdate, l_oE.m_iUpdate);
        if (f_IsKey(l_oE.m_strKind)) m_vKey.push_back(l_oE);
        if (l_oE.m_strKind == rec_event::g_pszFloor || l_oE.m_strKind == rec_event::g_pszFight || l_oE.m_strKind == rec_event::g_pszTalk ||
            l_oE.m_strKind == rec_event::g_pszStop)
            m_vMarks.push_back({l_oE.m_iUpdate, l_oE.m_strKind, l_oE.m_strFloor + " " + l_oE.m_strText});
    }
    m_oStates.f_Set(l_oRec.f_States());
    m_bRecordStates = m_oStates.f_Count() > 0;
    // what differs from when it was made: said before it plays (Q192), it still plays
    const std::string l_strWas = m_jRun.value(field::g_pszGame, std::string());
    if (l_strWas != l_strGameVersion) m_vWarnings.push_back("made with the game " + l_strWas + ", this is " + l_strGameVersion);
    const nlohmann::json l_jWasHashes = m_jRun.value(field::g_pszDataHashes, nlohmann::json::object());
    if (l_jWasHashes.is_object() && l_jDataHashes.is_object())
        for (auto l_it = l_jDataHashes.begin(); l_it != l_jDataHashes.end(); ++l_it)
            if (l_jWasHashes.value(l_it.key(), std::string()) != l_it.value().get<std::string>())
                m_vWarnings.push_back(l_it.key() + " changed since the run: from where it matters, the game goes its own way");
    m_bActive = true;
    m_bPaused = true;   // it waits for Play (the warnings, if any, are read first)
    return true;
}

void cRunReplay::f_End() {
    m_bActive = false;
    m_mapCmds.clear();
}

nlohmann::json cRunReplay::f_Profile() const { return m_jRun.value(field::g_pszProfile, nlohmann::json::object()); }

int cRunReplay::f_UpdatesWanted(int l_iFrameMs) {
    if (!m_bActive) return 0;
    if (m_iSeekTo >= 0) {
        if (m_iUpdate >= m_iSeekTo) { m_iSeekTo = -1; return 0; }
        return m_iSeekTo - m_iUpdate;
    }
    if (m_bPaused || f_Diverged()) return 0;
    if (m_iUpdate > m_iLastUpdate) { m_bPaused = true; return 0; }   // the end of the run
    m_fCarryMs += (float)std::clamp(l_iFrameMs, 0, 250) * m_fSpeed;
    const int l_iN = (int)(m_fCarryMs / (float)m_iDtMs);
    m_fCarryMs -= (float)(l_iN * m_iDtMs);
    return l_iN;
}

std::vector<sAutoCmd> cRunReplay::f_CommandsAt() {
    std::vector<sAutoCmd> l_vOut;
    if (const auto l_it = m_mapCmds.find(m_iUpdate); l_it != m_mapCmds.end()) l_vOut = l_it->second;
    // a recorded floor or fight whose update went by without it: the game went another way
    if (m_strDiverged.empty() && m_nKeyAt < m_vKey.size() && m_vKey[m_nKeyAt].m_iUpdate < m_iUpdate - 1) {
        const sRecEvent& l_oK = m_vKey[m_nKeyAt];
        m_strDiverged = "at " + f_Clock(l_oK.m_iGameMs) + " the run had " + l_oK.m_strKind + " " + l_oK.m_strFloor + " " + l_oK.m_strText +
                        "; the game did not";
        m_bPaused = true;
        m_iSeekTo = -1;
    }
    m_iUpdate++;
    return l_vOut;
}

void cRunReplay::f_Happened(const sRecEvent& l_oE) {
    if (!m_bActive || !f_IsKey(l_oE.m_strKind) || !m_strDiverged.empty()) return;
    if (m_nKeyAt < m_vKey.size()) {
        const sRecEvent& l_oK = m_vKey[m_nKeyAt];
        if (l_oK.m_strKind == l_oE.m_strKind && l_oK.m_iUpdate == l_oE.m_iUpdate && l_oK.m_strFloor == l_oE.m_strFloor && l_oK.m_strText == l_oE.m_strText) {
            m_nKeyAt++;
            return;
        }
        m_strDiverged = "at " + f_Clock(l_oE.m_iGameMs) + " the game had " + l_oE.m_strKind + " " + l_oE.m_strFloor + " " + l_oE.m_strText +
                        "; the run had " + l_oK.m_strKind + " " + l_oK.m_strFloor + " " + l_oK.m_strText + " (at " + f_Clock(l_oK.m_iGameMs) + ")";
    } else {
        m_strDiverged = "at " + f_Clock(l_oE.m_iGameMs) + " the game had " + l_oE.m_strKind + " " + l_oE.m_strFloor + " " + l_oE.m_strText +
                        ", after the run's end";
    }
    m_bPaused = true;
    m_iSeekTo = -1;
}

void cRunReplay::f_Restarted() {
    m_iUpdate = 0;
    m_nKeyAt = 0;
    m_strDiverged.clear();
    m_fCarryMs = 0.0f;
}

void cRunReplay::f_RestoredTo(int l_iUpdate) {
    m_iUpdate = l_iUpdate;
    // the key events still to come: those of this update on (an update's events are seen at the start of the next, f_AutoTrack)
    m_nKeyAt = (size_t)(std::lower_bound(m_vKey.begin(), m_vKey.end(), l_iUpdate, [](const sRecEvent& l_oE, int l_iU) { return l_oE.m_iUpdate < l_iU; }) - m_vKey.begin());
    m_strDiverged.clear();
    m_fCarryMs = 0.0f;
}

void cRunReplay::f_SeekTo(int l_iUpdate, bool l_bFromState) {
    l_iUpdate = std::clamp(l_iUpdate, 0, m_iLastUpdate + 1);
    const bool l_bBack = l_iUpdate < m_iUpdate || f_Diverged();
    // a saved state at or before it (§6.7): the game put back there, and only the rest run off screen. Taken when the jump
    // goes back, or forward past a state (from the state it is shorter).
    const sRecState* l_pS = l_bFromState ? m_oStates.f_Before(l_iUpdate) : nullptr;
    bool l_bDone = false;
    if (l_pS && m_fnRestore && (l_bBack || l_pS->m_iUpdate > m_iUpdate)) l_bDone = m_fnRestore(*l_pS);
    if (!l_bDone && l_bBack && m_fnRestart) m_fnRestart();   // back (or past a divergence), no state: the run from its start again
    m_iSeekFrom = m_iUpdate;
    m_iSeekTo = l_iUpdate;
}

void cRunReplay::f_DrawJumping(float l_fScreenW, float l_fScreenH, float l_fUiScale) const {
    if (!m_bActive || m_iSeekTo < 0) return;
    const cReplayUiScale l_oScale(l_fUiScale / imgui_scale::f_Screen());
    const float l_fS = l_fUiScale;
    const ImVec2 l_v2Size(300.0f * l_fS, 150.0f * l_fS);
    ImGui::SetNextWindowPos(ImVec2((l_fScreenW - l_v2Size.x) * 0.5f, (l_fScreenH - l_v2Size.y) * 0.4f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(l_v2Size, ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.9f);
    ImGui::Begin("##jumping", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                                       ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoFocusOnAppearing);   // name-ok (ImGui id)
    l_oScale.f_Begun();
    // the waiting circle: an arc going round
    const ImVec2 l_v2Pos = ImGui::GetWindowPos();
    const ImVec2 l_v2C(l_v2Pos.x + 50.0f * l_fS, l_v2Pos.y + 60.0f * l_fS);
    const float l_fR = 24.0f * l_fS, l_fA = (float)ImGui::GetTime() * 6.0f;
    ImDrawList* l_pDl = ImGui::GetWindowDrawList();
    l_pDl->AddCircle(l_v2C, l_fR, IM_COL32(255, 255, 255, 40), 48, 5.0f * l_fS);
    l_pDl->PathArcTo(l_v2C, l_fR, l_fA, l_fA + 4.2f, 32);
    l_pDl->PathStroke(IM_COL32(255, 220, 60, 255), 0, 5.0f * l_fS);
    // where to, and how far it has come
    const float l_fDone = m_iSeekTo > m_iSeekFrom ? std::clamp((float)(m_iUpdate - m_iSeekFrom) / (float)(m_iSeekTo - m_iSeekFrom), 0.0f, 1.0f) : 1.0f;
    ImGui::SetCursorPos(ImVec2(95.0f * l_fS, 30.0f * l_fS));
    ImGui::TextUnformatted("Jumping to");
    ImGui::SetCursorPos(ImVec2(95.0f * l_fS, 60.0f * l_fS));
    ImGui::Text("%s", f_Clock(m_iSeekTo * m_iDtMs).c_str());
    ImGui::SetCursorPos(ImVec2(20.0f * l_fS, 105.0f * l_fS));
    ImGui::ProgressBar(l_fDone, ImVec2(l_v2Size.x - 40.0f * l_fS, 0.0f));
    ImGui::End();
}

void cRunReplay::f_Draw(const sReplayBarFrame& l_oF, float l_fScreenW, float l_fScreenH) {
    if (!m_bActive) return;
    const cReplayUiScale l_oScale(m_fUiScale / imgui_scale::f_Screen());   // (its style pushed until the end of f_Draw, after ImGui::End)
    const float l_fS = m_fUiScale;
    const float l_fH = l_oScale.f_WindowHeight(2.0f + (float)(m_vWarnings.size() + (f_Diverged() ? 2 : 0)), (16.0f + 34.0f) * l_fS + ImGui::GetFontSize() * l_oScale.f_Scale());
    ImGui::SetNextWindowPos(ImVec2(0.0f, l_fScreenH - l_fH), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(l_fScreenW, l_fH), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.85f);
    ImGui::Begin("Replay", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);   // name-ok (an ImGui window)
    l_oScale.f_Begun();
    for (const std::string& l_strW : m_vWarnings) ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "! %s", l_strW.c_str());
    if (f_Diverged()) {
        ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f), "The game went another way: %s", m_strDiverged.c_str());
        if (ImGui::Button("The pilot plays on from here")) f_PilotPlaysOn();
        ImGui::SameLine();
        if (ImGui::Button("Go on with the record anyway")) f_GoOnAnyway();
    }
    // the keys (not while a box takes typing): Space play / pause, Left / Right the floor before / after, + / - the speed
    if (!ImGui::GetIO().WantTextInput) {
        if (ImGui::IsKeyPressed(ImGuiKey_Space, false)) m_bPaused = !m_bPaused;
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, false) || ImGui::IsKeyPressed(ImGuiKey_RightArrow, false)) {
            const bool l_bNext = ImGui::IsKeyPressed(ImGuiKey_RightArrow, false);
            int l_iTo = l_bNext ? -1 : 0;
            for (const sMark& l_oM : m_vMarks) {
                if (l_oM.m_strKind != rec_event::g_pszFloor) continue;
                if (l_bNext && l_oM.m_iUpdate > m_iUpdate + 1) { l_iTo = l_oM.m_iUpdate; break; }
                if (!l_bNext && l_oM.m_iUpdate < m_iUpdate - 30) l_iTo = l_oM.m_iUpdate;   // (just past a floor's start: the one before)
            }
            if (l_iTo >= 0) f_SeekTo(l_iTo);
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Equal, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadAdd, false)) m_fSpeed = std::min(32.0f, m_fSpeed * 2.0f);
        if (ImGui::IsKeyPressed(ImGuiKey_Minus, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadSubtract, false)) m_fSpeed = std::max(0.25f, m_fSpeed * 0.5f);
    }
    if (ImGui::Button(f_Paused() ? "Play" : "Pause", ImVec2(ImGui::CalcTextSize("Pause").x + ImGui::GetStyle().FramePadding.x * 2.0f, 0.0f))) m_bPaused = !m_bPaused;
    ImGui::SameLine();
    ImGui::Text(" %s / %s  %s%s%s", f_Clock(l_oF.m_iGameMs).c_str(), f_Clock((m_iLastUpdate + 1) * m_iDtMs).c_str(), l_oF.m_strFloor.c_str(),
                f_Seeking() ? "  (jumping...)" : "", m_iUpdate > m_iLastUpdate ? "  (the end)" : "");
    ImGui::SameLine(ImGui::GetWindowWidth() - (ImGui::CalcTextSize(m_strCloseLabel.c_str()).x + ImGui::GetStyle().FramePadding.x * 2.0f + ImGui::GetStyle().WindowPadding.x));
    if (ImGui::Button(m_strCloseLabel.c_str()) && m_fnClose) m_fnClose();
    // the game speed (its own row, so it fits at x2): a slider (x0.25 to x32) and its usual steps
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Speed");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(170.0f * l_fS);
    ImGui::SliderFloat("##speed", &m_fSpeed, 0.25f, 32.0f, "x%.2g", ImGuiSliderFlags_Logarithmic);
    static const float l_arrSpeeds[] = {0.5f, 1.0f, 2.0f, 4.0f, 8.0f, 16.0f};
    for (float l_fSp : l_arrSpeeds) {
        ImGui::SameLine();
        char l_szB[16];
        std::snprintf(l_szB, sizeof l_szB, l_fSp < 1.0f ? "x%.1f" : "x%.0f", l_fSp);
        const bool l_bOn = std::abs(l_fSp - m_fSpeed) < 0.001f;
        if (l_bOn) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        if (ImGui::Button(l_szB)) m_fSpeed = l_fSp;
        if (l_bOn) ImGui::PopStyleColor();
    }
    // the timeline: the floors (blue, named), the fights (red), the talks (green), the stop (white). Drag the playhead (or
    // anywhere on it): it shows where and when, and jumps there when let go. A click jumps too.
    const ImVec2 l_v2Top = ImGui::GetCursorScreenPos();
    const float l_fW = ImGui::GetContentRegionAvail().x, l_fLabelH = ImGui::GetFontSize() + 2.0f * l_fS, l_fBarH = 34.0f * l_fS;
    ImGui::InvisibleButton("timeline", ImVec2(l_fW, l_fLabelH + l_fBarH));   // name-ok (ImGui id)
    const ImVec2 l_v2At(l_v2Top.x, l_v2Top.y + l_fLabelH);
    ImDrawList* l_pDl = ImGui::GetWindowDrawList();
    l_pDl->AddRectFilled(l_v2At, ImVec2(l_v2At.x + l_fW, l_v2At.y + l_fBarH), IM_COL32(40, 44, 52, 255), 4.0f);
    const float l_fN = (float)std::max(1, m_iLastUpdate + 1);
    auto f_X = [&](int l_iU) { return l_v2At.x + l_fW * (float)l_iU / l_fN; };
    const ImVec2 l_v2Mouse = ImGui::GetIO().MousePos;
    const int l_iMouseU = std::clamp((int)((l_v2Mouse.x - l_v2At.x) / l_fW * l_fN), 0, m_iLastUpdate + 1);
    const bool l_bHover = ImGui::IsItemHovered(), l_bHeld = ImGui::IsItemActive();
    // the done part
    l_pDl->AddRectFilled(l_v2At, ImVec2(f_X(m_iUpdate), l_v2At.y + l_fBarH), IM_COL32(70, 78, 92, 255), 4.0f);
    const sMark* l_pNear = nullptr;
    float l_fNearD = 6.0f * l_fS, l_fLabelEnd = -1000.0f;
    for (const sMark& l_oM : m_vMarks) {
        const bool l_bFloor = l_oM.m_strKind == rec_event::g_pszFloor, l_bFight = l_oM.m_strKind == rec_event::g_pszFight;
        const ImU32 l_uC = l_bFloor ? IM_COL32(90, 150, 255, 255) : l_bFight ? IM_COL32(230, 80, 70, 200)
                         : l_oM.m_strKind == rec_event::g_pszTalk ? IM_COL32(90, 210, 120, 220) : IM_COL32(255, 255, 255, 255);
        const float l_fX = f_X(l_oM.m_iUpdate);
        const float l_fTop = l_bFloor ? l_v2At.y : l_bFight ? l_v2At.y + l_fBarH * 0.45f : l_v2At.y + l_fBarH * 0.25f;
        l_pDl->AddLine(ImVec2(l_fX, l_fTop), ImVec2(l_fX, l_v2At.y + l_fBarH), l_uC, (l_bFloor ? 2.0f : 1.0f) * l_fS);
        if (l_bFloor && l_fX + 2.0f > l_fLabelEnd) {   // the floor's name above it, where there is room (not over the one before)
            std::string l_strF = l_oM.m_strText.substr(0, l_oM.m_strText.find(' '));
            if (l_strF.empty()) l_strF = l_oM.m_strText;
            l_pDl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(l_fX + 2.0f, l_v2Top.y), IM_COL32(150, 190, 255, 255), l_strF.c_str());
            l_fLabelEnd = l_fX + 2.0f + ImGui::CalcTextSize(l_strF.c_str()).x + 6.0f;
        }
        if ((l_bHover || l_bHeld) && std::abs(l_v2Mouse.x - l_fX) < l_fNearD) { l_fNearD = std::abs(l_v2Mouse.x - l_fX); l_pNear = &l_oM; }
    }
    // dragging: where it would jump (to a mark when it is close)
    if (l_bHeld) m_iDragTo = l_pNear ? l_pNear->m_iUpdate : l_iMouseU;
    const int l_iHead = m_iDragTo >= 0 ? m_iDragTo : m_iUpdate;
    if (m_iDragTo >= 0)   // the run's place now, faint
        l_pDl->AddLine(ImVec2(f_X(m_iUpdate), l_v2At.y), ImVec2(f_X(m_iUpdate), l_v2At.y + l_fBarH), IM_COL32(255, 220, 60, 110), 2.0f);
    if (m_iSeekTo >= 0) l_pDl->AddLine(ImVec2(f_X(m_iSeekTo), l_v2At.y), ImVec2(f_X(m_iSeekTo), l_v2At.y + l_fBarH), IM_COL32(255, 220, 60, 120), 2.0f);
    // the playhead: a line and a handle to take hold of
    const float l_fHx = f_X(l_iHead);
    l_pDl->AddLine(ImVec2(l_fHx, l_v2At.y - 2.0f), ImVec2(l_fHx, l_v2At.y + l_fBarH + 2.0f), IM_COL32(255, 220, 60, 255), 3.0f * l_fS);
    l_pDl->AddTriangleFilled(ImVec2(l_fHx - 7.0f * l_fS, l_v2At.y - 9.0f * l_fS), ImVec2(l_fHx + 7.0f * l_fS, l_v2At.y - 9.0f * l_fS), ImVec2(l_fHx, l_v2At.y - 1.0f), IM_COL32(255, 220, 60, 255));
    if (l_bHover || l_bHeld) {
        const int l_iU = l_bHeld ? m_iDragTo : (l_pNear ? l_pNear->m_iUpdate : l_iMouseU);
        l_oScale.f_Tooltip("%s%s  (update %d)\n%s", l_pNear ? (l_pNear->m_strKind + ": " + l_pNear->m_strText + "\n").c_str() : "",
                          f_Clock(l_iU * m_iDtMs).c_str(), l_iU, l_bHeld ? "let go: jump here" : "click or drag: jump");
    }
    if (ImGui::IsItemDeactivated() && m_iDragTo >= 0) {   // let go: the jump
        f_SeekTo(m_iDragTo);
        m_iDragTo = -1;
    }
    if (!l_bHeld && !ImGui::IsItemDeactivated()) m_iDragTo = -1;
    ImGui::End();
}

}  // namespace toms
