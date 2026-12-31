// shop_state.h -- the store: its items, tabs, the unlock popup, its toast (cGame::m_oShop).
// One of cGame's state groups (docs/project/14_GAME_NODES.md §8).
#pragma once

#include <string>
#include <vector>
#include <json.hpp>

#include "store_build.h"

// A store entry, parsed from data/store.json: which item of data/items.json it sells and how its
// price grows. cost = the item's "price" * growth^purchases (growth 2 doubles it each time, 1 keeps it).
struct sStoreItemDef {
    std::string m_strId;            // an id in data/items.json (a consumable, or a weapon/armor/talent)
    int m_iPrice = 2;             // the item's "price", copied when the store loads
    int m_iGrowth = 2;
    int m_iPurchases = 0;         // how many times already bought (drives the price growth)
    toms::sStoreBuild m_oBuild;   // a weapon built from a material: locked until the bag has it (store.json "build")
    std::string m_strTown;          // the quest of the town's board that has to be done first (store.json "town"; docs/gameplay/53)
    nlohmann::json m_jTownTitle;    // ... its title, {language: text}
    int f_LiveCost() const { int l_iC = m_iPrice; for (int l_iI = 0; l_iI < m_iPurchases; l_iI++) l_iC *= m_iGrowth; return l_iC; }
};

namespace toms {

struct sShopState {
    std::vector<sStoreItemDef> m_vStoreItems;
    int m_iStoreUnlockStage = 3;   // stage index at which the shop unlocks (from store.json)
    bool m_bStoreUnlocked = false;
    bool m_bStoreUnlockDlg = false; // "shop unlocked!" popup showing (with confirm button)
    bool m_bStoreOpen = false;      // store overlay open
    int m_iStoreSel = 0;           // selected card index (keyboard nav), local to the current tab
    int m_iStoreTab = 0;           // 0=potions,1=weapons,2=armor,3=talents (see storeTabIndices())
    bool m_bStoreFromMenu = false;   // the store was opened from the System tab: closing it goes back there
    std::string m_strToastMsg;        // transient message ("金錢不足")
    std::string m_strToastGood;       // the last good news (green): the toast is green while it is this one
    int m_iDebugBuy = -1;          // a developer's run: "get it for free?" is asked about this item (-1: not)
    int m_iToastTimer = 0;         // ms remaining for toast
    int m_iShakeTimer = 0;         // ms remaining for "not enough gold" shake
    // Raw json (string or {code:text}) from store.json, resolved via Locale::field() at draw
    // time -- loadStore() runs before the title phase sets locale_ to the player's saved
    // language, so resolving here (instead of once at load) is what makes it show correctly.
    nlohmann::json m_jStoreTitle = "道具商店";
};

}  // namespace toms
