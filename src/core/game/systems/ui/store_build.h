// store_build.h -- weapons the store builds only from a material (data/store.json "build"; the owner, 2026-12-19: "in
// store show the weapons cannt buy, while click buy it will show this weapon lack of some material to build, please
// defeat the specific monster to get ooxx item to build this weapon, once the monster is down popup a dialog show now
// store unlock the ooxx weapon").
//
// Such a weapon shows in the store from the start, locked: "Buy" opens a dialog saying the material it lacks and the
// monster, on its floor, that has it. That monster's event (trigger "monsterDied", action "unlockWeapon",
// events/pool_weapon_unlocks.json; written by tools/make_weapon_unlocks.py) puts the material in the bag with a dialog;
// buying the weapon then uses it. Besides its gold and that material it needs some drops of ordinary monsters ("needs";
// Q221, the owner, 2026-12-20: "make buy weapon need multi items, ex gold and some item form monster"), each with the
// monster and floor the dialog names. Plain rules, no game: cGameUi's store asks them (store.cpp).
#pragma once

#include "json_fwd.h"

#include <string>
#include <utility>
#include <vector>

namespace toms {

// An item a weapon needs: so many of it, and where it is found (the monster that drops it, on its floor).
struct sStoreBuildNeed {
    std::string m_strItem;
    int m_iCount = 1;
    std::string m_strMonster;
    std::string m_strFloor;
};

// An item still short: what is needed and how many the bag holds.
struct sStoreBuildMissing {
    sStoreBuildNeed m_oNeed;
    int m_iHave = 0;
};

struct sStoreBuild {
    std::string m_strMaterial;   // an item id (items.json; an important item: kept, never sold); "" = a weapon bought as any
    std::string m_strMonster;    // the monster that has it (enemies.json), for the dialog
    std::string m_strFloor;      // where it stands ("F12")
    // "ownedGives" [{"item", "count"}]: what the monster gives instead when the weapon is owned already (the trial's pick;
    // Q220, the owner, 2026-12-19: the material strengthens the weapon you have: its smith family's upgrade material)
    std::vector<std::pair<std::string, int>> m_vOwnedGives;
    std::vector<sStoreBuildNeed> m_vNeeds;   // "needs": the other items (Q221)
    bool f_On() const { return !m_strMaterial.empty(); }
};

// A store entry's "build" ({"material", "monster", "floor"}); none, or one with no material: not built from anything.
sStoreBuild f_StoreBuildFromJson(const nlohmann::json& l_jEntry);
// What the bag still lacks for it: the material first (one, from its monster), then each need short of its count.
std::vector<sStoreBuildMissing> f_StoreBuildMissing(const sStoreBuild& l_oB, const std::vector<std::string>& l_vInv);
// Locked: it needs a material, it is not owned yet and the bag lacks something (f_StoreBuildMissing).
bool f_StoreBuildLocked(const sStoreBuild& l_oB, bool l_bOwned, const std::vector<std::string>& l_vInv);
// The monster beaten ("unlockWeapon"): what goes into the bag. Not owned and no material yet: the material; owned: its
// "ownedGives" (each item, count times); else (the material is there already) nothing.
std::vector<std::string> f_StoreBuildReward(const sStoreBuild& l_oB, bool l_bOwned, const std::vector<std::string>& l_vInv);
// Buying it: its material and every need out of the bag (false, taking nothing, when something is short; true when it
// needs none).
bool f_StoreBuildUseMaterial(const sStoreBuild& l_oB, std::vector<std::string>& l_vInv);

}  // namespace toms
