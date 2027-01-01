// save_parts.h -- a save cut into its categories, a file each, and put together again (docs/gameplay/55 §2): the hero, each
// tower's floors and events, each town, what no single tower owns, what survives a rebirth. Nothing here touches the disk.
// A new system that saves data: its own object in the run, and a row in save_parts.cpp's table that names its file.
#pragma once
#include <json.hpp>

#include <functional>
#include <map>
#include <string>

namespace toms {

using tSaveParts = std::map<std::string, nlohmann::json>;              // file name without ".json" -> what it holds
using tTowerOf = std::function<std::string(const std::string&)>;       // a thing's id -> its tower's (tower_run.json "stories")
struct sTowerOf {                                                      // not set, or "" given back: the first tower's
    tTowerOf m_fnFloor, m_fnEvent, m_fnData;                           // by a floor's id, an event's id, a flag's (variable's, choice's) name
};

// The save's json (save_system.h f_ToJson) as categories. No l_oTowerOf: everything is the first tower's.
tSaveParts f_SplitSave(const nlohmann::json& l_jMeta, const nlohmann::json& l_jRun, const sTowerOf& l_oTowerOf = {});
// The other way round; a category that is not there leaves its fields at their defaults.
void f_JoinSave(const tSaveParts& l_mapParts, nlohmann::json& l_jMeta, nlohmann::json& l_jRun);

}  // namespace toms
