// player.h -- the hero: HP, ATK, DEF, gold, EXP, keys, the backpack, the attributes, his tile (cGame::m_oPl).
#pragma once

#include "object.h"   // cTrackable, TOMS_OBJECT
#include <map>
#include <string>
#include <vector>

struct sPlayer : public cTrackable {
    int m_iHp, m_iMaxhp, m_iAtk, m_iDef, m_iGold, m_iExp, m_iLv;
    int m_iKeyYellow = 0, m_iKeyBlue = 0, m_iKeyRed = 0;
    int m_iCrystals = 0;   // the second currency (docs/gameplay/07 phase 6): earned by the reward events (mini_game.h)
    int m_iX = 1, m_iY = 1;
    // inventory: list of item ids (a 9-grid, extendable UI). Keys/coins are NOT
    // stored here (they apply immediately); usable items (gems/potions/exp/scroll) are.
    std::vector<std::string> m_vInv;
    // The attributes of data/stats.json (str, dex, agi, ...) by id: base + level-ups + items used.
    // Worn equipment adds on top (Game::attrValue). Nothing in battle reads them yet.
    std::map<std::string, int> m_mapAttrs;
    int m_iAttrPoints = 0;   // attribute points not placed yet (stats.json levelUp.freePoints a level)
    int m_iMp = -1;          // the magic points left (docs/gameplay/33 §2); -1 = full (the max is from the level and INT)
    sPlayer() : m_iHp(100), m_iMaxhp(100), m_iAtk(10), m_iDef(5), m_iGold(0), m_iExp(0), m_iLv(1) {}
    TOMS_OBJECT(Player)
};
