// event_places.cpp -- see event_places.h.
#include "event_places.h"

#include "stage_project.h"   // Json, f_ReadJson

#include <algorithm>
#include <filesystem>

namespace fs = std::filesystem;

namespace stage {

namespace {

std::vector<std::string> f_JsonNames(const std::string& l_strDir) {
    std::vector<std::string> l_vOut;
    std::error_code l_oEc;
    for (const auto& l_oE : fs::directory_iterator(fs::u8path(l_strDir), l_oEc))
        if (l_oE.is_regular_file(l_oEc) && l_oE.path().extension() == ".json") l_vOut.push_back(l_oE.path().filename().u8string());
    std::sort(l_vOut.begin(), l_vOut.end());
    return l_vOut;
}

void f_AddOnce(std::vector<std::string>& l_vTo, const std::string& l_strPlace) {
    if (std::find(l_vTo.begin(), l_vTo.end(), l_strPlace) == l_vTo.end()) l_vTo.push_back(l_strPlace);
}

// the events of a map: "event:<id>" on a cell, and the events linked to an object
void f_MapEvents(const Json& l_jGrid, const std::string& l_strPlace, sEventPlaces& l_oTo, bool l_bNpcs) {
    std::string l_strCells;
    if (l_jGrid.contains("tiles")) for (const Json& l_jR : l_jGrid["tiles"]) if (l_jR.is_string()) l_strCells += l_jR.get<std::string>();
    if (l_jGrid.contains("legend") && l_jGrid["legend"].is_object())
        for (auto& [l_strCh, l_jSem] : l_jGrid["legend"].items()) {
            if (!l_jSem.is_string() || l_strCh.size() != 1 || l_strCells.find(l_strCh[0]) == std::string::npos) continue;
            const std::string l_strSem = l_jSem.get<std::string>();
            if (l_strSem.rfind("event:", 0) == 0) f_AddOnce(l_oTo.m_mapEvents[l_strSem.substr(6)], l_strPlace);
            if (l_bNpcs && l_strSem.rfind("npc:", 0) == 0) f_AddOnce(l_oTo.m_mapNpcs[l_strSem.substr(4)], l_strPlace);
        }
    if (l_jGrid.contains("objects") && l_jGrid["objects"].is_object())
        for (auto& [l_strAt, l_jO] : l_jGrid["objects"].items()) {
            (void)l_strAt;
            if (!l_jO.is_object() || !l_jO.contains("events") || !l_jO["events"].is_array()) continue;
            for (const Json& l_jId : l_jO["events"]) if (l_jId.is_string()) f_AddOnce(l_oTo.m_mapEvents[l_jId.get<std::string>()], l_strPlace);
        }
}

}  // namespace

void sEventPlaces::f_Read(const std::string& l_strTomsRoot) {
    m_mapNpcs.clear();
    m_mapEvents.clear();
    const std::string l_strA = l_strTomsRoot + "/assets/data/", l_strMapEnd = ".stage.json";
    for (const std::string& l_strName : f_JsonNames(l_strA + "story/floors")) {
        if (l_strName.size() > l_strMapEnd.size() && l_strName.compare(l_strName.size() - l_strMapEnd.size(), std::string::npos, l_strMapEnd) == 0) continue;
        Json l_jSpec, l_jGrid;
        if (!f_ReadJson(l_strA + "story/floors/" + l_strName, l_jSpec) || !l_jSpec.is_object()) continue;
        const std::string l_strHand = l_jSpec.value("handAuthoredStage", std::string());
        const std::string l_strMap = l_strHand.empty() ? "story/floors/" + l_strName.substr(0, l_strName.size() - 5) + l_strMapEnd : "stages/" + l_strHand;
        if (f_ReadJson(l_strA + l_strMap, l_jGrid) && l_jGrid.is_object()) f_MapEvents(l_jGrid, l_jSpec.value("id", std::string()), *this, true);
    }
    for (const std::string& l_strName : f_JsonNames(l_strA + "stages")) {
        Json l_jGrid;
        if (f_ReadJson(l_strA + "stages/" + l_strName, l_jGrid) && l_jGrid.is_object() && l_jGrid.contains("dungeon"))
            f_MapEvents(l_jGrid, l_strName.substr(0, l_strName.size() - 5), *this, false);
    }
    Json l_jDungeon;
    if (f_ReadJson(l_strA + "dungeon.json", l_jDungeon) && l_jDungeon.is_object() && l_jDungeon.contains("events") && l_jDungeon["events"].is_object()
        && l_jDungeon["events"].contains("ids") && l_jDungeon["events"]["ids"].is_array())
        for (const Json& l_jId : l_jDungeon["events"]["ids"]) if (l_jId.is_string()) f_AddOnce(m_mapEvents[l_jId.get<std::string>()], g_pszDungeonPlace);
}

}  // namespace stage
