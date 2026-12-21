// chest_book.h -- the tower's locked chests (data/chests.json; the owner, 2026-12-18; docs/gameplay/14 §5 Q32): on every
// fifth floor a chest appears once the floor's boss is beaten (an event with the trigger "defeated" reveals it: a sound
// and a dialog), and opens only with one of the keys its data lists (a key from the store, or a key found in the tower).
// It gives gold: its own "gold", else the floor's number times "goldPerFloor" (100: floor 5 gives 500), and the items of
// its level. The levels (the owner, 2026-12-18): bronze, iron, silver, gold, diamond, each with its own key (sold in the
// store) and its own items; a chest's own "keys" replace its level's key (a special chest's key found in the tower).
// Plain data and rules, no game: cFloorRules puts the chests on their floor and opens them (floor_rules_chests.cpp).
#pragma once

#include "json_fwd.h"

#include <map>
#include <string>
#include <vector>

namespace toms {

struct sChestItem { std::string m_strItem; int m_iCount = 1; };

// A chest level (chests.json "levels"): its name (a text key), its key, what it gives besides the gold, its metal's colour.
struct sChestLevel {
    int m_iLevel = 0;
    std::string m_strNameKey;
    std::string m_strKey;
    std::vector<sChestItem> m_vItems;
    float m_arrColor[3] = {0.80f, 0.52f, 0.10f};   // the bands and straps (linear), gold unless said
};

struct sChestDef {
    std::string m_strId;
    std::string m_strFloor;            // "F05"
    int m_iX = -1, m_iY = -1;          // its tile
    int m_iLevel = 1;                  // 1 bronze ... 5 diamond (its "level")
    std::vector<std::string> m_vKeys;  // the item ids that open it (any one of them), taken when it opens: its own "keys", else its level's key
    int m_iGold = 0;                   // what it gives
    std::vector<sChestItem> m_vItems;  // and these (its level's)
    std::string m_strNameKey;          // its level's name (a text key)
    float m_arrColor[3] = {0.80f, 0.52f, 0.10f};
    bool m_bShown = false;             // a maze's own chest (f_SetFloor): on its tile from the start, no event reveals it
    std::string m_strSpot;             // what kind of place: "corner", "deadEnd" or "openFloor" (toms::chest_spot), for the dialog
};

class cChestBook {
public:
    // chests.json: {"goldPerFloor": 100, "sound": "<sfx key>", "levels": [{"level", "name", "key", "items": [{"item",
    // "count"}], "color": [r, g, b]}], "chests": {"<id>": {"floor", "at": [x, y], "level", "spot", "keys"?, "gold"?}}}.
    // A chest with no floor, no tile or no key (of its own or its level's) is left out (said on stderr).
    void f_Load(const nlohmann::json& l_jJ);
    // The open floor's own chests (a stage file's "chests", the same fields; docs/gameplay/38 §4): they take the last floor's
    // place, stand there from the start, and open without a key when "keys" is an empty list. "items": in place of its level's.
    void f_SetFloor(const std::string& l_strFloor, const nlohmann::json& l_jChests);
    const sChestDef* f_Find(const std::string& l_strId) const;
    std::vector<const sChestDef*> f_OnFloor(const std::string& l_strFloor) const;   // by id
    int f_Count() const { return (int)m_mapChests.size(); }
    const std::map<std::string, sChestDef>& f_All() const { return m_mapChests; }   // by id
    const std::vector<sChestLevel>& f_Levels() const { return m_vLevels; }
    const sChestLevel* f_Level(int l_iLevel) const;
    const std::string& f_RevealSound() const { return m_strSound; }   // the hint sound when one appears

    // The first of the chest's keys the bag holds, or "" (the bag: item ids, one per item).
    static std::string f_KeyHeld(const sChestDef& l_oC, const std::vector<std::string>& l_vInv);
    // Where a tile is on a floor of w x h tiles, in thirds: 0 north-west, 1 north, 2 north-east, 3 west, 4 the middle,
    // 5 east, 6 south-west, 7 south, 8 south-east (the dialog says it).
    static int f_Region(int l_iX, int l_iY, int l_iW, int l_iH);
    // A floor id's number: "F05" -> 5, "F70" -> 70; 0 when it has none.
    static int f_FloorNumber(const std::string& l_strFloor);
    // The run flag set when the chest has appeared (the reveal action); the save keeps it.
    static std::string f_RevealFlag(const std::string& l_strId);
    static std::string f_OpenedFlag(const std::string& l_strId);   // "chest.opened.<id>": set when it is opened
    // The entity kind of a chest on the floor: "chest:<id>".
    static std::string f_Kind(const std::string& l_strId);

private:
    bool f_Read(const std::string& l_strId, const nlohmann::json& l_jC, sChestDef& l_oC) const;
    std::map<std::string, sChestDef> m_mapChests, m_mapFloorChests;
    int m_iGoldPerFloor = 100;
    std::vector<sChestLevel> m_vLevels;
    std::string m_strSound;
};

}  // namespace toms
