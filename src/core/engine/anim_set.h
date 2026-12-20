// anim_set.h -- an animation set (.animset): a character and the weapons it holds, as one animation (the owner,
// 2026-12-20: "the hero is the same with every weapon; the weapon is not part of the character: import the character and
// the weapon in the anim editor and make them one animation set"). docs/engine/05_ANIMATION.md "Animation sets".
//
//   {"version": 1, "character": "../hero_swing.anim", "held": "../weapon_sword.anim", "heldFar": ""}
//
// character: the body's motion (its `hand` node, and `hand_far` for a second weapon). held: the weapon drawn at `hand`,
// in front of the body; heldFar: one drawn at `hand_far`, behind it (twin daggers). Clips of the same name play together
// (cCharacterRig). Paths are relative to the .animset; f_Resolved gives them from the set's own path.
#pragma once

#include <string>

namespace toms::anim {

// The clip a weapon holds in a state it has no clip of (its picture still, the hand moving it).
inline constexpr const char g_pszHeldIdleClip[] = "idle";

struct sAnimSet {
    std::string m_strCharacter, m_strHeld, m_strHeldFar;
};

// False (and `err`) on a file that is not one; a missing member is "" (that part is not drawn).
bool f_ParseAnimSet(const std::string& l_strJson, sAnimSet& l_oOut, std::string* l_pErr = nullptr);
// The set's JSON text (the anim editor saves it; paths as given).
std::string f_AnimSetToJson(const sAnimSet& l_oSet);
// Its paths joined to the folder of `setPath` ("anim/sets/sword.animset" + "../hero.anim" -> "anim/hero.anim").
sAnimSet f_Resolved(const sAnimSet& l_oSet, const std::string& l_strSetPath);
// `path` written relative to the folder of `setPath` (both relative to the same root, or both absolute).
std::string f_RelativeTo(const std::string& l_strPath, const std::string& l_strSetPath);

}  // namespace toms::anim
