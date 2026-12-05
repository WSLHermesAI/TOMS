// entity_status.h — per-stage-tile runtime status for enemies/items/doors/NPCs, persisted via
// RunSaveData::entityStatus (src/game/save_system.h). See
// docs/architecture/GAME_LOGIC_AND_RENDERING_ARCHITECTURE.md §5.2 and docs/architecture/IMPLEMENTATION_ROADMAP.md
// Milestone 3.
//
// Stored as plain strings in the map (not a typed struct) so it round-trips through JSON via
// the exact map<string,string> shape save_system.h already persists — see toString/fromString.
#pragma once
#include <map>
#include <string>

namespace toms {

enum class eEntityStatus {
    Untouched,   // default: renders normally, fully interactive
    Engaged,     // combat or dialogue currently open on this instance
    Defeated,    // enemy killed; tile permanently cleared
    Collected,   // item picked up; tile permanently cleared
    Opened,      // door consumed its key; stays open on revisit
    Hidden,      // not yet visible/interactive -- gated behind a story flag or mission state
};

const char* f_ToString(eEntityStatus l_eS);
// Unrecognized/garbage strings map to Untouched -- fail-safe default, never fail-locked-out.
eEntityStatus f_FromString(const std::string& l_strS);

// key format: "<stageId>|<x>,<y>" -- matches the convention already used by save_test.cpp and
// architecture-doc §5.2.
std::string f_EntityStatusKey(const std::string& l_strStageId, int l_iX, int l_iY);
// With the object's stable id (the stage file's objects."x,y".uid, docs/gameplay/05_SAVE_SYSTEM.md): "<stageId>#<uid>", so the
// status follows the object when a designer moves it. No uid -> the position key above.
std::string f_EntityStatusKey(const std::string& l_strStageId, int l_iX, int l_iY, const std::string& l_strUid);

// Convenience accessors over the plain map RunSaveData::entityStatus already stores.
eEntityStatus f_GetEntityStatus(const std::map<std::string, std::string>& l_mapStatusMap, const std::string& l_strKey);
void f_SetEntityStatus(std::map<std::string, std::string>& l_mapStatusMap, const std::string& l_strKey, eEntityStatus l_eS);

} // namespace toms
