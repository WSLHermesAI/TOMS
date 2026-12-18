// skill_picker.h -- the battle's skill picker (Q37, the owner 2026-12-18; docs/gameplay/15 §9 R6): the Skills button opens
// a list of the moves the hero has with the weapon he holds; one picked plays as the ultimate does (its introduction,
// then its play: the special-attack rundown, docs/gameplay/22 §4.2) and spends the super gauge. While the list is open the
// monsters cannot attack, but their power bars fill on (cBattleSystem; game.cpp), so the choice costs no waiting.
#pragma once

#include <string>
#include <vector>

namespace toms {

struct sSpecialMoveTable;
struct sSpecialMove;

// The moves the picker lists for a weapon, in order: the one bound to the weapon first (weapon_play.json "ultimate", or a
// scenario's), then every other special_moves.json entry of that weapon whose "use" is "ultimate" or "skill", by id.
// A guard move is never listed (a monster's special guard asks for it). A bound id not in the table is left out.
std::vector<const sSpecialMove*> f_SkillPickMoves(const sSpecialMoveTable& l_oTable, const std::string& l_strWeapon,
                                                  const std::string& l_strBound);

}  // namespace toms
