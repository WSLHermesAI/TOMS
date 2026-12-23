// actor_panels.cpp -- see actor_panels.h.
#include "actor_panels.h"

#include "game_names.h"

#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cstdio>

namespace toms::next {

namespace {
const ImVec4 g_v4Soft(0.62f, 0.68f, 0.78f, 1.0f), g_v4Gold(1.0f, 0.82f, 0.42f, 1.0f), g_v4Bad(1.0f, 0.45f, 0.4f, 1.0f);
constexpr ImGuiWindowFlags g_iFixed = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings;
}  // namespace

void cActorPanels::f_Help(const char* l_pszText) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 24.0f);
    ImGui::TextUnformatted(l_pszText);
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

void cActorPanels::f_Draw(float l_fScale, uint32_t l_uW, uint32_t l_uH) {
    m_fScale = l_fScale;
    const float l_fW = (float)l_uW, l_fH = (float)l_uH;
    const float l_fLeft = std::min(250.0f * l_fScale, l_fW * 0.22f), l_fRight = std::min(400.0f * l_fScale, l_fW * 0.34f), l_fLow = 150.0f * l_fScale;
    m_oFree = {l_fLeft, l_fW - l_fLeft - l_fRight, l_fH - l_fLow};
    f_Left(l_fLeft, l_fH);
    f_Right(l_fW - l_fRight, l_fRight, l_fH);
    f_Bottom(l_fLeft, l_fW - l_fLeft - l_fRight, l_fH - l_fLow, l_fLow);
    f_Marks();
    f_QuitBox();
    if (!ImGui::IsAnyItemActive() && !ImGui::IsMouseDown(0)) m_oEd.f_File().f_EndEdit();   // one drag is one step of undo
}

// ---- left: who, on what, which clip ----

void cActorPanels::f_Left(float l_fW, float l_fH) {
    ImGui::SetNextWindowPos({0, 0});
    ImGui::SetNextWindowSize({l_fW, l_fH});
    ImGui::Begin("##left", nullptr, g_iFixed);
    cActorFile& l_oF = m_oEd.f_File();
    ImGui::BeginDisabled(!l_oF.f_Changed());
    if (ImGui::Button("Save")) f_Save();
    ImGui::EndDisabled();
    f_Help("Write assets/data/actors3d.json (Ctrl+S). The game reads it at its next start.");
    ImGui::SameLine();
    ImGui::BeginDisabled(!l_oF.f_CanUndo());
    if (ImGui::Button("Undo") && l_oF.f_Undo()) m_oEd.f_ReloadDef();
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(!l_oF.f_CanRedo());
    if (ImGui::Button("Redo") && l_oF.f_Redo()) m_oEd.f_ReloadDef();
    ImGui::EndDisabled();
    if (l_oF.f_Changed()) ImGui::TextColored(g_v4Gold, "not saved");
    else ImGui::TextColored(g_v4Soft, "%s", m_strSaid.empty() ? "no changes" : m_strSaid.c_str());

    ImGui::SeparatorText("Fighter");
    ImGui::SetNextItemWidth(-1);
    const std::vector<sWho>& l_vWho = m_oEd.f_Everyone();
    if (ImGui::BeginCombo("##who", l_vWho[(size_t)m_oEd.f_Who()].m_strLabel.c_str(), ImGuiComboFlags_HeightLarge)) {
        for (int l_iI = 0; l_iI < (int)l_vWho.size(); l_iI++)
            if (ImGui::Selectable(l_vWho[(size_t)l_iI].m_strLabel.c_str(), l_iI == m_oEd.f_Who())) { m_iPicked = -1; m_oEd.f_Pick(l_iI); }
        ImGui::EndCombo();
    }
    const sActorDef& l_oD = m_oEd.f_Def();
    ImGui::TextColored(g_v4Soft, "saved as \"%s\"", l_oD.m_strName.c_str());
    if (!l_oD.m_strBase.empty()) {
        ImGui::TextColored(g_v4Soft, "based on \"%s\"", l_oD.m_strBase.c_str());
        f_Help("What is not changed here follows its base: a change to the base changes this one too.");
    }
    if (!m_oEd.f_LoadError().empty()) { ImGui::PushStyleColor(ImGuiCol_Text, g_v4Bad); ImGui::TextWrapped("%s", m_oEd.f_LoadError().c_str()); ImGui::PopStyleColor(); }

    ImGui::SeparatorText("Target");
    ImGui::SetNextItemWidth(-1);
    const std::vector<std::string>& l_vT = m_oEd.f_Targets();
    if (ImGui::BeginCombo("##target", m_oEd.m_iTarget == 0 ? "Practice post" : l_vT[(size_t)m_oEd.m_iTarget - 1].c_str())) {
        for (int l_iI = 0; l_iI <= (int)l_vT.size(); l_iI++)
            if (ImGui::Selectable(l_iI == 0 ? "Practice post" : l_vT[(size_t)l_iI - 1].c_str(), l_iI == m_oEd.m_iTarget)) m_oEd.m_iTarget = l_iI;
        ImGui::EndCombo();
    }
    if (!l_vWho[(size_t)m_oEd.f_Who()].m_strWeapon.empty()) {
        ImGui::SetNextItemWidth(-90.0f * m_fScale);
        ImGui::SliderInt("weapon level", &m_oEd.m_iWeaponLevel, 1, 20);
        f_Help("The weapon's own effects grow with its level (weapon_play.json): \"@release\" and the hit show this level's.");
    }

    ImGui::SeparatorText("Camera");
    if (ImGui::Button("Battle")) m_oEd.f_GameCamera();
    f_Help("As the game shows it");
    ImGui::SameLine();
    if (ImGui::Button("Side")) m_oEd.f_ViewFrom(235.0f, 8.0f);
    ImGui::SameLine();
    if (ImGui::Button("Front")) m_oEd.f_ViewFrom(147.0f, 8.0f);
    ImGui::SameLine();
    if (ImGui::Button("Back")) m_oEd.f_ViewFrom(327.0f, 12.0f);
    ImGui::TextColored(g_v4Soft, "drag: turn, wheel: closer");
    ImGui::TextColored(g_v4Soft, "right drag: move");
    ImGui::Checkbox("show the places", &m_bShowPlaces);
    f_Help("Every bone and weapon point an effect or a weapon can be bound to");

    ImGui::SeparatorText("Clips");
    if (ImGui::BeginChild("clips") && m_oEd.f_Actor()) {
        for (const std::string& l_strC : m_oEd.f_Actor()->f_ClipNames()) {
            const auto l_itE = l_oD.m_mapEvents.find(l_strC);
            const size_t l_nE = l_itE == l_oD.m_mapEvents.end() ? 0 : l_itE->second.size();
            char l_szLine[160];
            std::snprintf(l_szLine, sizeof l_szLine, "%s%s", l_strC.c_str(), l_nE ? ("  (" + std::to_string(l_nE) + " bound)").c_str() : "");
            if (ImGui::Selectable(l_szLine, l_strC == m_oEd.f_ClipName())) { m_iPicked = -1; m_oEd.f_Play(l_strC); }
        }
    }
    ImGui::EndChild();
    ImGui::End();
}

// ---- right: what is bound ----

void cActorPanels::f_Right(float l_fX, float l_fW, float l_fH) {
    ImGui::SetNextWindowPos({l_fX, 0});
    ImGui::SetNextWindowSize({l_fW, l_fH});
    ImGui::Begin("##right", nullptr, g_iFixed);
    if (m_oEd.f_Actor()) {
        const std::string l_strClip = m_oEd.f_ClipName();
        ImGui::TextColored(g_v4Gold, "During \"%s\"", l_strClip.c_str());
        f_ClipNumbers();
        f_Events();
        ImGui::Spacing();
        if (ImGui::CollapsingHeader("Weapon in the hand", ImGuiTreeNodeFlags_DefaultOpen)) f_WeaponPart();
        if (!m_oEd.f_Def().m_oShot.m_strModel.empty() && ImGui::CollapsingHeader("Arrow", ImGuiTreeNodeFlags_DefaultOpen)) f_ArrowPart();
    }
    if (ImGui::CollapsingHeader("The whole fighter")) f_FighterPart();
    ImGui::End();
}

std::vector<sActorEvent> cActorPanels::f_ClipEvents() const {
    const auto l_itE = m_oEd.f_Def().m_mapEvents.find(m_oEd.f_ClipName());
    return l_itE == m_oEd.f_Def().m_mapEvents.end() ? std::vector<sActorEvent>() : l_itE->second;
}

// In time order; the one picked stays picked
void cActorPanels::f_SetClipEvents(std::vector<sActorEvent> l_vE) {
    std::vector<int> l_vAt(l_vE.size());
    for (size_t l_nI = 0; l_nI < l_vAt.size(); l_nI++) l_vAt[l_nI] = (int)l_nI;
    std::stable_sort(l_vAt.begin(), l_vAt.end(), [&](int l_iA, int l_iB) { return l_vE[(size_t)l_iA].m_iMs < l_vE[(size_t)l_iB].m_iMs; });
    std::vector<sActorEvent> l_vSorted;
    int l_iPicked = -1, l_iDragged = m_iDragged;
    for (size_t l_nI = 0; l_nI < l_vAt.size(); l_nI++) {
        l_vSorted.push_back(l_vE[(size_t)l_vAt[l_nI]]);
        if (l_vAt[l_nI] == m_iPicked) l_iPicked = (int)l_nI;
        if (l_vAt[l_nI] == m_iDragged) l_iDragged = (int)l_nI;
    }
    m_iPicked = l_iPicked;
    m_iDragged = l_iDragged;
    sActorDef l_oD = m_oEd.f_Def();
    l_oD.m_mapEvents[m_oEd.f_ClipName()] = std::move(l_vSorted);
    m_oEd.f_SetDef(l_oD);
}

void cActorPanels::f_ClipNumbers() {
    sActorDef l_oD = m_oEd.f_Def();
    const std::string l_strClip = m_oEd.f_ClipName();
    ImGui::PushItemWidth(120.0f * m_fScale);
    bool l_bBlow = l_oD.f_HitMs(l_strClip) >= 0;
    if (ImGui::Checkbox("a blow lands", &l_bBlow)) {
        if (l_bBlow) l_oD.m_mapHitMs[l_strClip] = m_oEd.f_LengthMs() / 2;
        else l_oD.m_mapHitMs.erase(l_strClip);
        m_oEd.f_SetDef(l_oD);
    }
    f_Help("The damage number, the hit effect and the monster's flinch come at this moment (and a monster's attack is started so that this moment is its hit).");
    if (l_bBlow) {
        ImGui::SameLine();
        int l_iMs = l_oD.f_HitMs(l_strClip);
        if (ImGui::DragInt("ms##blow", &l_iMs, 2.0f, 0, m_oEd.f_LengthMs())) { l_oD.m_mapHitMs[l_strClip] = std::max(0, l_iMs); m_oEd.f_SetDef(l_oD); }
        const int l_iArrow = m_oEd.f_ArrowLandsMs();
        if (l_iArrow >= 0 && std::abs(l_iArrow - l_iMs) > 20) {
            ImGui::TextColored(g_v4Bad, "the arrow lands at %d ms", l_iArrow);
            ImGui::SameLine();
            if (ImGui::SmallButton("use that")) { l_oD.m_mapHitMs[l_strClip] = l_iArrow; m_oEd.f_SetDef(l_oD); }
        }
    }
    const auto l_itStep = l_oD.m_mapStepM.find(l_strClip);
    float l_fStep = l_itStep == l_oD.m_mapStepM.end() ? 0.0f : l_itStep->second;
    if (ImGui::DragFloat("metres to the target and back", &l_fStep, 0.02f, 0.0f, 5.0f, "%.2f")) {
        if (l_fStep > 0.0f) l_oD.m_mapStepM[l_strClip] = l_fStep; else l_oD.m_mapStepM.erase(l_strClip);
        m_oEd.f_SetDef(l_oD);
    }
    ImGui::PopItemWidth();
}

// A list of names with a box to find one in it
bool cActorPanels::f_Name(const char* l_pszLabel, std::string& l_strValue, const std::vector<std::string>& l_vNames, const char* l_pszEmpty) {
    bool l_bChanged = false;
    if (!ImGui::BeginCombo(l_pszLabel, l_strValue.empty() ? l_pszEmpty : l_strValue.c_str(), ImGuiComboFlags_HeightLarge)) return false;
    char l_szFind[64];
    std::snprintf(l_szFind, sizeof l_szFind, "%s", m_strFind.c_str());
    if (ImGui::IsWindowAppearing()) { l_szFind[0] = 0; ImGui::SetKeyboardFocusHere(); }
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##find", "type to find", l_szFind, sizeof l_szFind);
    m_strFind = l_szFind;
    if (l_pszEmpty[0] && ImGui::Selectable(l_pszEmpty, l_strValue.empty())) { l_strValue.clear(); l_bChanged = true; }
    for (const std::string& l_strN : l_vNames) {
        if (l_strN.find(m_strFind) == std::string::npos) continue;
        if (ImGui::Selectable(l_strN.c_str(), l_strN == l_strValue)) { l_strValue = l_strN; l_bChanged = true; }
    }
    ImGui::EndCombo();
    return l_bChanged;
}

void cActorPanels::f_Events() {
    std::vector<sActorEvent> l_vE = f_ClipEvents();
    bool l_bChanged = false;
    int l_iGone = -1;
    for (int l_iI = 0; l_iI < (int)l_vE.size(); l_iI++) {
        bool l_bDelete = false;
        ImGui::PushID(l_iI);
        l_bChanged |= f_EventRow(l_vE[(size_t)l_iI], l_iI, l_bDelete);
        ImGui::PopID();
        if (l_bDelete) l_iGone = l_iI;
    }
    if (l_vE.empty()) ImGui::TextColored(g_v4Soft, "Nothing is bound to this clip yet.");
    auto l_fnAdd = [&](const char* l_pszDo, const char* l_pszName) {
        sActorEvent l_oE;
        l_oE.m_iMs = (int)m_oEd.f_TimeMs();
        l_oE.m_strDo = l_pszDo;
        l_oE.m_strName = l_pszName;
        l_vE.push_back(l_oE);
        m_iPicked = (int)l_vE.size() - 1;
        l_bChanged = true;
    };
    if (ImGui::Button("+ effect")) l_fnAdd(actor_do::g_pszFx, actor_fx::g_pszWeaponRelease);
    f_Help("At the time shown on the time line");
    ImGui::SameLine();
    if (ImGui::Button("+ sound")) l_fnAdd(actor_do::g_pszSound, m_oEd.f_SoundKeys().empty() ? "" : m_oEd.f_SoundKeys().front().c_str());
    if (!m_oEd.f_Def().m_oShot.m_strModel.empty()) {
        ImGui::SameLine();
        if (ImGui::Button("+ arrow on string")) l_fnAdd(actor_do::g_pszNock, "");
        ImGui::SameLine();
        if (ImGui::Button("+ arrow away")) l_fnAdd(actor_do::g_pszRelease, "");
    }
    if (l_iGone >= 0) { l_vE.erase(l_vE.begin() + l_iGone); m_iPicked = -1; l_bChanged = true; }
    if (l_bChanged) f_SetClipEvents(l_vE);
}

bool cActorPanels::f_EventRow(sActorEvent& l_oE, int l_iAt, bool& l_bDelete) {
    bool l_bChanged = false;
    const bool l_bFx = l_oE.m_strDo == actor_do::g_pszFx, l_bSound = l_oE.m_strDo == actor_do::g_pszSound, l_bPicked = l_iAt == m_iPicked;
    const std::string l_strWhat = l_bFx ? "effect " + l_oE.m_strName : l_bSound ? "sound " + l_oE.m_strName : l_oE.m_strDo == actor_do::g_pszNock ? "arrow on the string" : "arrow away";
    char l_szLine[200];
    std::snprintf(l_szLine, sizeof l_szLine, "%5d ms   %s###row", l_oE.m_iMs, l_strWhat.c_str());
    if (ImGui::Selectable(l_szLine, l_bPicked)) m_iPicked = l_bPicked ? -1 : l_iAt;
    if (!l_bPicked) return false;
    ImGui::Indent();
    ImGui::PushItemWidth(170.0f * m_fScale);
    l_bChanged |= ImGui::DragInt("ms", &l_oE.m_iMs, 2.0f, 0, m_oEd.f_LengthMs());
    if (l_bFx) l_bChanged |= f_Name("effect", l_oE.m_strName, m_oEd.f_EffectNames(), "");
    if (l_bSound) l_bChanged |= f_Name("sound", l_oE.m_strName, m_oEd.f_SoundKeys(), "");
    if (l_bFx) {
        f_Help("\"@release\": the weapon's own effect for its level. The others are battle.particle's (the particle editor).");
        l_bChanged |= f_Name("at", l_oE.m_strOn, m_oEd.f_Actor()->f_Places(), "(the fighter's usual place)");
        l_bChanged |= ImGui::DragFloat3("moved by", &l_oE.m_v3At.x, 0.005f, -2.0f, 2.0f, "%.3f");
        f_Help("From that place, in its own directions; 1 is the fighter's height. Along a weapon is the second number.");
        l_bChanged |= ImGui::DragFloat("size", &l_oE.m_fScale, 0.01f, 0.05f, 10.0f, "x %.2f");
        l_bChanged |= ImGui::DragFloat("turned", &l_oE.m_fTurn, 1.0f, -360.0f, 360.0f, "%.0f deg");
        l_bChanged |= ImGui::Checkbox("moves with it", &l_oE.m_bFollow);
        f_Help("Off: it stays where it started.");
    }
    if ((l_bFx || l_bSound) && ImGui::Button("Try")) m_oEd.f_Try(l_oE);
    if (l_bFx || l_bSound) ImGui::SameLine();
    if (ImGui::Button("Remove")) l_bDelete = true;
    ImGui::PopItemWidth();
    ImGui::Unindent();
    return l_bChanged;
}

void cActorPanels::f_WeaponPart() {
    sActorDef l_oD = m_oEd.f_Def();
    bool l_bChanged = false;
    if (l_oD.m_vAttach.empty()) ImGui::TextColored(g_v4Soft, "Nothing is held.");
    ImGui::PushItemWidth(190.0f * m_fScale);
    std::vector<std::string> l_vBones;
    for (const std::string& l_strP : m_oEd.f_Actor()->f_Places()) if (l_strP.find(':') == std::string::npos) l_vBones.push_back(l_strP);
    for (size_t l_nI = 0; l_nI < l_oD.m_vAttach.size(); l_nI++) {
        sActorAttach& l_oA = l_oD.m_vAttach[l_nI];
        ImGui::PushID((int)l_nI);
        ImGui::TextColored(g_v4Soft, "%s: %s", l_oA.m_strName.c_str(), l_oA.m_strModel.c_str());
        l_bChanged |= f_Name("in", l_oA.m_strBone, l_vBones, "");
        l_bChanged |= ImGui::DragFloat3("moved by", &l_oA.m_v3At.x, 0.002f, -1.0f, 1.0f, "%.3f");
        f_Help("In the hand's own directions; 1 is the fighter's height.");
        l_bChanged |= ImGui::DragFloat3("turned", &l_oA.m_v3Turn.x, 0.5f, -360.0f, 360.0f, "%.0f deg");
        l_bChanged |= ImGui::DragFloat("size", &l_oA.m_fScale, 0.005f, 0.1f, 5.0f, "x %.2f");
        ImGui::PopID();
    }
    ImGui::PopItemWidth();
    if (l_bChanged) m_oEd.f_SetDef(l_oD);
}

void cActorPanels::f_ArrowPart() {
    sActorDef l_oD = m_oEd.f_Def();
    sActorShot& l_oS = l_oD.m_oShot;
    bool l_bChanged = false;
    const std::vector<std::string> l_vFx = m_oEd.f_EffectNames(), l_vPlaces = m_oEd.f_Actor()->f_Places();
    ImGui::PushItemWidth(170.0f * m_fScale);
    ImGui::PushStyleColor(ImGuiCol_Text, g_v4Soft);
    ImGui::TextWrapped("%s: the program holds it and sends it off", l_oS.m_strModel.c_str());
    ImGui::PopStyleColor();
    l_bChanged |= f_Name("its end on", l_oS.m_strOn, l_vPlaces, "");
    l_bChanged |= f_Name("points to", l_oS.m_strToward, l_vPlaces, "");
    l_bChanged |= ImGui::DragFloat3("moved by", &l_oS.m_v3At.x, 0.002f, -1.0f, 1.0f, "%.3f");
    l_bChanged |= ImGui::DragFloat("size", &l_oS.m_fScale, 0.005f, 0.1f, 5.0f, "x %.2f");
    l_bChanged |= ImGui::DragInt("ms in the air", &l_oS.m_iFlightMs, 2.0f, 20, 3000);
    l_bChanged |= ImGui::DragFloat("metres of arc", &l_oS.m_fArc, 0.01f, 0.0f, 3.0f, "%.2f");
    l_bChanged |= f_Name("trail effect", l_oS.m_strTrailFx, l_vFx, "(none)");
    if (!l_oS.m_strTrailFx.empty()) l_bChanged |= ImGui::DragInt("ms between trails", &l_oS.m_iTrailEveryMs, 1.0f, 5, 500);
    l_bChanged |= f_Name("effect as it lands", l_oS.m_strHitFx, l_vFx, "(none)");
    f_Help("Besides the weapon's own hit effect, which comes with the damage number.");
    l_bChanged |= f_Name("sound as it lands", l_oS.m_strHitSound, m_oEd.f_SoundKeys(), "(none)");
    ImGui::PopItemWidth();
    if (l_bChanged) m_oEd.f_SetDef(l_oD);
}

void cActorPanels::f_FighterPart() {
    sActorDef l_oD = m_oEd.f_Def();
    bool l_bChanged = false;
    ImGui::PushItemWidth(170.0f * m_fScale);
    ImGui::TextColored(g_v4Soft, "model: %s", l_oD.m_strModel.c_str());
    ImGui::TextColored(g_v4Soft, "clips: %s", l_oD.m_strClips.c_str());
    l_bChanged |= ImGui::DragInt("ms from clip to clip", &l_oD.m_iBlendMs, 1.0f, 0, 1000);
    l_bChanged |= ImGui::DragFloat("size", &l_oD.m_fScale, 0.005f, 0.1f, 5.0f, "x %.2f");
    l_bChanged |= ImGui::DragFloat("turned", &l_oD.m_fTurn, 0.5f, -180.0f, 180.0f, "%.0f deg");
    l_bChanged |= ImGui::DragInt("ms to fade when dead", &l_oD.m_iFadeMs, 5.0f, 0, 5000);
    if (m_oEd.f_Actor()) l_bChanged |= f_Name("usual effect place", l_oD.m_strFxAt, m_oEd.f_Actor()->f_Places(), "");
    const std::string l_strClip = m_oEd.f_ClipName();
    if (!l_strClip.empty()) {
        bool l_bLoops = l_oD.f_Loops(l_strClip);
        if (ImGui::Checkbox(("\"" + l_strClip + "\" repeats in the game").c_str(), &l_bLoops)) {
            if (l_bLoops) l_oD.m_vLoops.push_back(l_strClip);
            else l_oD.m_vLoops.erase(std::remove(l_oD.m_vLoops.begin(), l_oD.m_vLoops.end(), l_strClip), l_oD.m_vLoops.end());
            l_bChanged = true;
        }
    }
    ImGui::PopItemWidth();
    if (l_bChanged) m_oEd.f_SetDef(l_oD);
}

// ---- the places, in the scene ----

void cActorPanels::f_Marks() {
    cActor3D* l_pA = m_oEd.f_Actor();
    if (!l_pA) return;
    ImDrawList* l_pDraw = ImGui::GetBackgroundDrawList();
    auto l_fnMark = [&](const std::string& l_strPlace, const glm::vec3& l_v3Off, ImU32 l_uColor, const char* l_pszText, float l_fR) {
        glm::vec3 l_v3P;
        glm::vec2 l_v2S;
        if (!l_pA->f_Point(l_strPlace, l_v3Off, l_v3P) || !m_oEd.f_ToScreen(l_v3P, l_v2S)) return;
        l_pDraw->AddCircle({l_v2S.x, l_v2S.y}, l_fR * m_fScale, l_uColor, 0, 1.5f * m_fScale);
        l_pDraw->AddText({l_v2S.x + (l_fR + 3.0f) * m_fScale, l_v2S.y - ImGui::GetFontSize() * 0.5f}, l_uColor, l_pszText);
    };
    if (m_bShowPlaces) for (const std::string& l_strP : l_pA->f_Places()) l_fnMark(l_strP, glm::vec3(0.0f), IM_COL32(150, 215, 255, 220), l_strP.c_str(), 2.5f);
    const std::vector<sActorEvent> l_vE = f_ClipEvents();
    if (m_iPicked >= 0 && m_iPicked < (int)l_vE.size() && l_vE[(size_t)m_iPicked].m_strDo == actor_do::g_pszFx) {
        const sActorEvent& l_oE = l_vE[(size_t)m_iPicked];
        l_fnMark(l_oE.m_strOn.empty() ? m_oEd.f_Def().m_strFxAt : l_oE.m_strOn, l_oE.m_v3At, IM_COL32(255, 210, 100, 255), l_oE.m_strName.c_str(), 7.0f);
    }
}

// ---- keys, saving, leaving ----

void cActorPanels::f_Shortcuts() {
    if (ImGui::GetIO().WantTextInput) return;
    const bool l_bCtrl = ImGui::GetIO().KeyCtrl;
    if (l_bCtrl && ImGui::IsKeyPressed(ImGuiKey_S, false)) f_Save();
    if (l_bCtrl && ImGui::IsKeyPressed(ImGuiKey_Z) && m_oEd.f_File().f_Undo()) m_oEd.f_ReloadDef();
    if (l_bCtrl && ImGui::IsKeyPressed(ImGuiKey_Y) && m_oEd.f_File().f_Redo()) m_oEd.f_ReloadDef();
    if (l_bCtrl) return;
    if (ImGui::IsKeyPressed(ImGuiKey_Space, false)) { if (m_oEd.f_Paused()) m_oEd.f_SetPaused(false); else m_oEd.f_SetPaused(true); }
    if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) m_oEd.f_Seek(m_oEd.f_TimeMs() - 1000.0f / 60.0f);
    if (ImGui::IsKeyPressed(ImGuiKey_RightArrow)) m_oEd.f_Seek(m_oEd.f_TimeMs() + 1000.0f / 60.0f);
}

void cActorPanels::f_Save() {
    std::string l_strWhy;
    m_strSaid = m_oEd.f_File().f_Save(l_strWhy) ? "saved" : l_strWhy;
    std::fprintf(stderr, "[actor] %s\n", m_strSaid.c_str());
}

void cActorPanels::f_QuitBox() {
    if (m_bAskQuit) { ImGui::OpenPopup("Save the changes?"); m_bAskQuit = false; }
    const ImVec2 l_v2S = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos({l_v2S.x * 0.5f, l_v2S.y * 0.5f}, ImGuiCond_Always, {0.5f, 0.5f});
    if (!ImGui::BeginPopupModal("Save the changes?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;
    ImGui::TextUnformatted("The bindings were changed and not saved.");
    if (ImGui::Button("Save and close")) { f_Save(); if (!m_oEd.f_File().f_Changed()) m_bQuit = true; ImGui::CloseCurrentPopup(); }
    ImGui::SameLine();
    if (ImGui::Button("Close without saving")) { m_bQuit = true; ImGui::CloseCurrentPopup(); }
    ImGui::SameLine();
    if (ImGui::Button("Stay")) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}

}  // namespace toms::next
