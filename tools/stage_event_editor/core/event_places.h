// event_places.h -- where the maps put events and NPCs, read from assets/data: the tower's floors (a boss floor's map is
// stages/<handAuthoredStage>), the dungeon tower's story maps (stages/*.json with "dungeon") and its random events
// (dungeon.json). An event placed on a map appears in the game whether or not its floor's "events" list names it.
#pragma once

#include <map>
#include <string>
#include <vector>

namespace stage {

inline constexpr const char* g_pszDungeonPlace = "dungeon";   // the place of a random event of the dungeon tower

struct sEventPlaces {
    std::map<std::string, std::vector<std::string>> m_mapNpcs;    // npc id -> the tower floors whose map has it
    std::map<std::string, std::vector<std::string>> m_mapEvents;  // event id -> places: "F01", "M01" or g_pszDungeonPlace

    void f_Read(const std::string& l_strTomsRoot);
};

}  // namespace stage
