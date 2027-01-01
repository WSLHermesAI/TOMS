// battle_places.h -- where a fight takes place (docs/gameplay/42_MODERN_BATTLE.md section 4): battle.json "stages3d", one row a
// 3D place. A fight is in the place of its floor's look (the stage file's "theme"); a boss may name its own.
//
//   "id":    the row's name; an enemy's "place" names it
//   "base":  another row's id: this one is that row with its own fields over it (a boss's version of a place: other light, one
//            big thing more). "moreProps": props after the base's own
//   "looks": the floor looks fought in it
//   "real":  its fields with Settings > Graphics > Realistic look on (real_look.h); a row made from it has them too, under its own
//   "from", "to": else by the floor's number, as before
//
// Pure logic: no drawing, no files. The battle makes it once and gives it the rows when battle.json is read.
#pragma once

#include <json.hpp>

#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace toms {

class cBattlePlaces {
public:
    void f_SetRows(const nlohmann::json& l_jRows);
    void f_SetReal(std::function<bool()> l_fnReal) { m_fnReal = std::move(l_fnReal); }   // which version f_Pick gives
    // own: the place a boss names ("": none). The first that fits: own, the look, the floor's number; null: no 3D place
    const nlohmann::json* f_Pick(const std::string& l_strLook, int l_iFloor, const std::string& l_strOwn) const;

private:
    static std::vector<nlohmann::json> f_Whole(const nlohmann::json& l_jRows, bool l_bReal);
    std::vector<nlohmann::json> m_vRows, m_vRealRows;   // each complete: its base's fields under its own; the same with the realistic look
    std::function<bool()> m_fnReal;
};

}  // namespace toms
