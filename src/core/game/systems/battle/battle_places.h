// battle_places.h -- where a fight takes place (docs/gameplay/42_MODERN_BATTLE.md section 4): battle.json "stages3d", one row a
// 3D place. A fight is in the place of its floor's look (the stage file's "theme"); a boss may name its own.
//
//   "id":    the row's name; an enemy's "place" names it
//   "base":  another row's id: this one is that row with its own fields over it (a boss's version of a place: other light, one
//            big thing more). "moreProps": props after the base's own
//   "looks": the floor looks fought in it
//   "from", "to": else by the floor's number, as before
//
// Pure logic: no drawing, no files. The battle makes it once and gives it the rows when battle.json is read.
#pragma once

#include <json.hpp>

#include <string>
#include <vector>

namespace toms {

class cBattlePlaces {
public:
    void f_SetRows(const nlohmann::json& l_jRows);
    // own: the place a boss names ("": none). The first that fits: own, the look, the floor's number; null: no 3D place
    const nlohmann::json* f_Pick(const std::string& l_strLook, int l_iFloor, const std::string& l_strOwn) const;

private:
    const nlohmann::json* f_ById(const std::string& l_strId) const;
    std::vector<nlohmann::json> m_vRows;   // each complete: its base's fields under its own
};

}  // namespace toms
