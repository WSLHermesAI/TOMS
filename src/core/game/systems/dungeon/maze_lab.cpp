// maze_lab.cpp -- see maze_lab.h.
#include "maze_lab.h"

#include "game_names.h"

#include <imgui.h>
#include <json.hpp>

#include <algorithm>
#include <chrono>

namespace toms {

bool cMazeLab::f_Load(const nlohmann::json& l_jDungeon) {
    const bool l_bOk = m_oMaker.f_Load(l_jDungeon);
    m_oFiller.f_Load(l_jDungeon);
    m_oFillRules = m_oFiller.f_Rules();
    f_Pick(0);
    return l_bOk;
}

void cMazeLab::f_Pick(int l_iShape) {
    m_iShape = std::clamp(l_iShape, 0, std::max(0, (int)m_oMaker.f_Shapes().size() - 1));
    if (!m_oMaker.f_Shapes().empty()) m_oShape = m_oMaker.f_Shapes()[(size_t)m_iShape];
}

bool cMazeLab::f_MakeNow() {
    m_oMaze = m_oMaker.f_Make(m_oShape, m_uSeed);
    if (!m_oMaze.m_bOk) return false;
    m_oFill = m_oFiller.f_Fill(m_oMaze, m_oFillRules, m_fnMonsters ? m_fnMonsters(m_iMonsterFloor) : std::vector<std::string>{}, m_uSeed);
    m_strSaved.clear();
    if (m_fnWalk) m_fnWalk(f_StageNow(m_pszStageId, true));
    return true;
}

nlohmann::json cMazeLab::f_StageNow(const std::string& l_strId, bool l_bTest) const {
    sMazeStage l_oStage;
    l_oStage.m_strId = l_strId;
    l_oStage.m_bTest = l_bTest;
    nlohmann::json l_jStage = m_oMaker.f_ToStage(m_oMaze, m_oShape, l_oStage);
    m_oFiller.f_AddTo(l_jStage, m_oFill, m_oFillRules, m_uSeed);
    return l_jStage;
}

bool cMazeLab::f_Walk(const std::string& l_strShape, uint32_t l_uSeed) {
    const std::vector<sMazeShape>& l_vS = m_oMaker.f_Shapes();
    for (size_t l_nI = 0; l_nI < l_vS.size(); l_nI++)
        if (l_vS[l_nI].m_strId == l_strShape) {
            f_Pick((int)l_nI);
            m_uSeed = l_uSeed;
            return f_MakeNow();
        }
    return false;
}

void cMazeLab::f_DrawShape() {
    sMazeShape& l_oS = m_oShape;
    ImGui::SliderInt("Width (tiles)", &l_oS.m_iWidth, 24, 128);
    ImGui::SliderInt("Height (tiles)", &l_oS.m_iHeight, 24, 128);
    if (l_oS.m_eType == eMazeType::Rooms) {
        ImGui::DragIntRange2("Rooms", &l_oS.m_oRooms.m_iLow, &l_oS.m_oRooms.m_iHigh, 0.2f, 2, 60);
        ImGui::DragIntRange2("Room size (tiles)", &l_oS.m_oRoomSize.m_iLow, &l_oS.m_oRoomSize.m_iHigh, 0.1f, 4, 24);
        static const char* const l_arrNames[4] = {room_shape::g_pszCut, room_shape::g_pszRound, room_shape::g_pszDiamond, room_shape::g_pszCross};   // eRoomShape's order
        for (int l_iK = 0; l_iK < 4; l_iK++) {
            const auto l_itAt = std::find(l_oS.m_vRoomShapes.begin(), l_oS.m_vRoomShapes.end(), (eRoomShape)l_iK);
            bool l_bOn = l_itAt != l_oS.m_vRoomShapes.end();
            if (l_iK > 0) ImGui::SameLine();
            if (!ImGui::Checkbox(l_arrNames[l_iK], &l_bOn)) continue;
            if (l_bOn) l_oS.m_vRoomShapes.push_back((eRoomShape)l_iK);
            else if (l_oS.m_vRoomShapes.size() > 1) l_oS.m_vRoomShapes.erase(l_itAt);   // (never none)
        }
        ImGui::SliderInt("Loops", &l_oS.m_iLoops, 0, 20);
    } else {
        ImGui::SliderFloat("Rock", &l_oS.m_fRock, 0.35f, 0.55f, "%.3f");
        ImGui::SliderInt("Smoothing", &l_oS.m_iSmooth, 0, 12);
    }
    ImGui::SliderFloat("Passage width", &l_oS.m_fPassageWidth, 1.5f, 6.0f, "%.1f");
    ImGui::SliderFloat("Wander", &l_oS.m_fWander, 0.0f, 3.0f, "%.1f");
    ImGui::SliderInt("Hall at the way up (radius)", &l_oS.m_iHall, 0, 10);
}

void cMazeLab::f_DrawFill(int l_iFloors) {
    sMazePackRules& l_oP = m_oFillRules.m_oPacks;
    ImGui::DragIntRange2("Packs of monsters", &l_oP.m_oCount.m_iLow, &l_oP.m_oCount.m_iHigh, 0.1f, 0, 40);
    ImGui::DragIntRange2("Monsters in a pack", &l_oP.m_oSize.m_iLow, &l_oP.m_oSize.m_iHigh, 0.05f, 1, 4);
    ImGui::SliderInt("Monsters of floor", &m_iMonsterFloor, 0, std::max(0, l_iFloors), m_iMonsterFloor == 0 ? "where you came from" : "%d");
    ImGui::SliderInt("Joins a fight within (steps)", &m_oFillRules.m_iJoinSteps, 0, 12);
    ImGui::SliderInt("Fights in a row, at most", &m_oFillRules.m_iJoinMax, 1, 8);
    ImGui::DragIntRange2("Elites", &m_oFillRules.m_oElites.m_oCount.m_iLow, &m_oFillRules.m_oElites.m_oCount.m_iHigh, 0.05f, 0, 6);
    ImGui::DragIntRange2("Chests", &m_oFillRules.m_oChests.m_oCount.m_iLow, &m_oFillRules.m_oChests.m_oCount.m_iHigh, 0.05f, 0, 12);
    ImGui::DragIntRange2("Treasure room", &m_oFillRules.m_oRoom.m_iLow, &m_oFillRules.m_oRoom.m_iHigh, 0.02f, 0, 1);
    ImGui::DragIntRange2("Event", &m_oFillRules.m_oEvent.m_iLow, &m_oFillRules.m_oEvent.m_iHigh, 0.02f, 0, 1);
    ImGui::DragIntRange2("Spring", &m_oFillRules.m_oSpring.m_iLow, &m_oFillRules.m_oSpring.m_iHigh, 0.02f, 0, 1);
    ImGui::DragIntRange2("Treasure runner", &m_oFillRules.m_oRunner.m_iLow, &m_oFillRules.m_oRunner.m_iHigh, 0.02f, 0, 1);
}

void cMazeLab::f_DrawControls(bool l_bOnMaze, int l_iFloors) {
    if (!ImGui::CollapsingHeader("Random maze (the dungeon tower, docs/gameplay/38)")) return;
    const std::vector<sMazeShape>& l_vS = m_oMaker.f_Shapes();
    if (l_vS.empty()) { ImGui::TextDisabled("data/dungeon.json has no shapes"); return; }
    ImGui::PushID("maze");
    for (size_t l_nI = 0; l_nI < l_vS.size(); l_nI++) {   // a shape: its numbers as in the file
        if (l_nI > 0) ImGui::SameLine();
        if (ImGui::RadioButton(l_vS[l_nI].m_strId.c_str(), m_iShape == (int)l_nI)) f_Pick((int)l_nI);
    }
    if (ImGui::Button("Make a new one and walk it")) {
        m_uSeed = (uint32_t)std::chrono::steady_clock::now().time_since_epoch().count() % 1000000u;
        f_MakeNow();
    }
    ImGui::SameLine();
    if (ImGui::Button("This seed again")) f_MakeNow();
    int l_iSeed = (int)m_uSeed;
    if (ImGui::InputInt("Seed", &l_iSeed)) m_uSeed = (uint32_t)std::max(0, l_iSeed);
    if (l_bOnMaze && ImGui::Button("Back to the tower") && m_fnLeave) m_fnLeave();
    if (l_bOnMaze && m_oMaze.m_bOk) {
        ImGui::SameLine();
        if (ImGui::Button("Save as a stage") && m_fnSave) m_strSaved = m_fnSave(f_StageNow(std::string(maze::g_pszSavedStage) + m_oShape.m_strId + "_" + std::to_string(m_uSeed), false));
        if (!m_strSaved.empty()) ImGui::TextWrapped("%s", m_strSaved.c_str());
    }
    if (m_oMaze.m_bOk)
        ImGui::TextDisabled("%d%% open, %d steps to the way up, %d rooms, %d packs (%d elite), %d chests%s, try %d", m_oMaze.m_iOpen * 100 / std::max(1, m_oMaze.m_iWidth * m_oMaze.m_iHeight),
                            m_oMaze.m_iSteps, (int)m_oMaze.m_vRooms.size(), (int)m_oFill.m_vPacks.size(), m_oFill.f_Elites(), (int)m_oFill.m_vChests.size(),
                            m_oFill.m_bRoom ? ", a treasure room" : "", m_oMaze.m_iTries);
    else if (m_oMaze.m_iTries > 0)
        ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.4f, 1.0f), "none of %d kept the rules: %s", m_oMaze.m_iTries, m_oMaze.m_strWhy.c_str());
    f_DrawFill(l_iFloors);
    f_DrawShape();
    if (ImGui::Button("Numbers back to dungeon.json")) { f_Pick(m_iShape); m_oFillRules = m_oFiller.f_Rules(); }
    ImGui::PopID();
}

}  // namespace toms
