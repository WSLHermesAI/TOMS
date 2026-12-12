// item_book.h -- data/items.json, the all-item file, as an object of its own (the owner, 2026-12-07: "game_inventory.cpp
// ... should have its own class to interact with [the] game, not all put under cGame"; docs/project/12 §8).
//
// It keeps every item's definition and answers about them: its type, name and description (in the language it is
// handed), price, whether it is important, its stats, where it warps to. What an item's stats change on the player it
// works out (f_StatChange); the game applies the change to the player.
//
// Made once with the game; the game hands it items.json's entries at load (f_Set).
#pragma once

#include "localization.h"   // toms::cLocale

#include <json.hpp>
#include <map>
#include <string>
#include <vector>

namespace toms {

// What an item's stats (items.json "stats") add to the player; each m_bHas* says whether the field is there
struct sStatChange {
    bool m_bHasHp = false, m_bHasMaxhp = false, m_bHasExp = false, m_bWarp = false, m_bHasMp = false;
    int m_iMp = 0;   // MP back (a magic potion, docs/gameplay/33 §2)
    int m_iHp = 0, m_iMaxhp = 0, m_iAtk = 0, m_iDef = 0, m_iGold = 0, m_iExp = 0;
    int m_iKeyYellow = 0, m_iKeyBlue = 0, m_iKeyRed = 0;
    std::map<std::string, int> m_mapAttrs;   // by attribute id (stats.json): only those the stats name
};

class cItemBook {
public:
    void f_Clear() { m_mapDefs.clear(); }
    void f_Set(const std::string& l_strId, const nlohmann::json& l_jDef) { m_mapDefs[l_strId] = l_jDef; }
    const std::map<std::string, nlohmann::json>& f_All() const { return m_mapDefs; }

    const nlohmann::json* f_Def(const std::string& l_strId) const;    // null: no such item
    std::string f_Type(const std::string& l_strId) const;             // its "type" ("key_..." ids: key; else consumable); "" unknown
    bool f_Important(const std::string& l_strId) const;
    int f_Price(const std::string& l_strId) const;                    // -1: none
    const nlohmann::json& f_Stats(const std::string& l_strId) const;  // its "stats" (or the old "effect"); {} none
    bool f_AutoUse(const std::string& l_strId) const;                 // used as soon as it is got
    std::string f_WarpTo(const std::string& l_strId) const;           // the stage it warps to ("" none)
    std::string f_Name(const std::string& l_strId, const cLocale& l_oLocale) const;   // its id when it has none
    std::string f_Desc(const std::string& l_strId, const cLocale& l_oLocale) const;

    // A data text: a text.json key (an unknown key reads as itself), or a { "en": ..., "zh_TW": ... } field
    static std::string f_Text(const nlohmann::json& l_jJ, const cLocale& l_oLocale);
    // What stats add (l_vAttrIds: the attributes stats.json has)
    static sStatChange f_StatChange(const nlohmann::json& l_jStats, const std::vector<std::string>& l_vAttrIds);

private:
    std::map<std::string, nlohmann::json> m_mapDefs;
};

}  // namespace toms
