// floor_rules_chests.cpp -- the locked chests (data/chests.json; chest_book.h), part of cFloorRules (see floor_rules.h):
// put on their floor when it loads, shown by their event (LevelNMonsterBossDiedEvent, linked to the floor's boss, trigger
// "monsterDied": once the battle that beat it is left, "revealChest": a hint sound and a dialog saying where), opened by
// walking into them with one of their keys.
#include "floor_rules.h"

#include "Audio.h"
#include "chest_book.h"
#include "entity_status.h"
#include "event_bus.h"
#include "field_keys.h"
#include "game_art.h"
#include "game_events.h"
#include "game_helpers.h"
#include "game_names.h"
#include "item_book.h"
#include "localization.h"
#include "player.h"
#include "res_keys.h"
#include "run_state.h"
#include "save_system.h"
#include "stage.h"
#include "stair_links.h"
#include "text_keys.h"
#include "travel_state.h"

#include <json.hpp>

#include <algorithm>
#include <cstdio>
#include <memory>
#include <string>

toms::cFloorRules::cFloorRules(const sData& l_oD) : sFloorRulesData(l_oD), m_upChests(std::make_unique<cChestBook>()) {}

toms::cFloorRules::~cFloorRules() = default;

void toms::cFloorRules::f_LoadChests() {
    m_upChests->f_Load(toms::f_ReadJsonFileSafe(m_oArt.f_PathOf(toms::key::g_pszDataChests)));
    std::fprintf(stderr, "[assets] chests.json: %d chest(s)\n", m_upChests->f_Count());
}

void toms::cFloorRules::f_PlaceChests() {
    m_upChests->f_SetFloor(m_oSt.m_strId, m_oSt.m_jChests);   // a maze's own
    for (const sChestDef* l_pC : m_upChests->f_OnFloor(m_oSt.m_strId)) {
        if (l_pC->m_iY >= (int)m_oSt.m_vTiles.size() || l_pC->m_iX >= (int)m_oSt.m_vTiles[(size_t)l_pC->m_iY].size()) {
            std::fprintf(stderr, "[chests] %s: tile %d,%d is off floor %s\n", l_pC->m_strId.c_str(), l_pC->m_iX, l_pC->m_iY, m_oSt.m_strId.c_str());
            continue;
        }
        sEntity l_oE{};
        l_oE.m_iX = l_pC->m_iX;
        l_oE.m_iY = l_pC->m_iY;
        l_oE.m_strKind = cChestBook::f_Kind(l_pC->m_strId);
        l_oE.m_strId = l_pC->m_strId;
        l_oE.m_strUid = l_pC->m_strId;   // its save key
        l_oE.m_iHomeX = l_oE.m_iX;
        l_oE.m_iHomeY = l_oE.m_iY;
        const bool l_bOpened = toms::f_GetEntityStatus(m_mapEntityStatus, toms::f_EntityStatusKey(m_oSt.m_strId, l_oE.m_iX, l_oE.m_iY, l_oE.m_strUid)) == toms::eEntityStatus::Opened;
        l_oE.m_bConsumed = l_bOpened || (!l_pC->m_bShown && !m_oRun.f_Flag(cChestBook::f_RevealFlag(l_pC->m_strId)));   // hidden until revealed
        m_oSt.m_vEntities.push_back(l_oE);
    }
}

// The keys' names, for a line of text: "Chest Key" or "Chest Key / Silver Key".
static std::string f_KeyNames(const toms::sChestDef& l_oC, const toms::cItemBook& l_oItems, const toms::cLocale& l_oLocale) {
    std::string l_strOut;
    for (const std::string& l_strK : l_oC.m_vKeys) l_strOut += (l_strOut.empty() ? "" : " / ") + l_oItems.f_Name(l_strK, l_oLocale);
    return l_strOut;
}

void toms::cFloorRules::f_RevealChest(const std::string& l_strChestId) {
    const sChestDef* l_pC = m_upChests->f_Find(l_strChestId);
    if (!l_pC) { std::fprintf(stderr, "[chests] revealChest: no chest '%s' in chests.json\n", l_strChestId.c_str()); return; }
    const std::string l_strFlag = cChestBook::f_RevealFlag(l_strChestId);
    if (m_oRun.f_Flag(l_strFlag)) return;
    m_oRun.f_SetFlag(l_strFlag, true);
    if (l_pC->m_strFloor == m_oSt.m_strId)
        for (sEntity& l_oE : m_oSt.m_vEntities)
            if (l_oE.m_strKind == cChestBook::f_Kind(l_strChestId) &&
                toms::f_GetEntityStatus(m_mapEntityStatus, toms::f_EntityStatusKey(m_oSt.m_strId, l_oE.m_iX, l_oE.m_iY, l_oE.m_strUid)) != toms::eEntityStatus::Opened)
                l_oE.m_bConsumed = false;   // it shows on its tile now
    if (!m_upChests->f_RevealSound().empty()) m_oAudio.f_Play(m_upChests->f_RevealSound().c_str());
    // where it is: the part of the floor (its thirds; the floor it is on is the one open: its boss was just beaten) and the kind of spot
    static const char* const l_arrWhere[9] = {toms::CHEST_TEXT::g_pszWhereNw, toms::CHEST_TEXT::g_pszWhereN, toms::CHEST_TEXT::g_pszWhereNe,
                                              toms::CHEST_TEXT::g_pszWhereW,  toms::CHEST_TEXT::g_pszWhereC, toms::CHEST_TEXT::g_pszWhereE,
                                              toms::CHEST_TEXT::g_pszWhereSw, toms::CHEST_TEXT::g_pszWhereS, toms::CHEST_TEXT::g_pszWhereSe};
    const int l_iH = (int)m_oSt.m_vTiles.size(), l_iW = l_iH > 0 ? (int)m_oSt.m_vTiles[0].size() : 0;
    const int l_iRegion = cChestBook::f_Region(l_pC->m_iX, l_pC->m_iY, l_iW, l_iH);
    const char* l_pszSpot = l_pC->m_strSpot == toms::chest_spot::g_pszCorner ? toms::CHEST_TEXT::g_pszSpotCorner
                          : l_pC->m_strSpot == toms::chest_spot::g_pszDeadEnd ? toms::CHEST_TEXT::g_pszSpotDeadEnd : toms::CHEST_TEXT::g_pszSpotOpen;
    const std::map<std::string, std::string> l_mapVars = {{toms::field::g_pszFloor, toms::f_FloorLabel(l_pC->m_strFloor)},
                                                          {toms::field::g_pszWhere, m_oLocale.f_Tr(l_arrWhere[l_iRegion])},
                                                          {toms::field::g_pszSpot, m_oLocale.f_Tr(l_pszSpot)},
                                                          {toms::field::g_pszKeys, f_KeyNames(*l_pC, m_oItems, m_oLocale)},
                                                          {toms::field::g_pszChest, m_oLocale.f_Tr(l_pC->m_strNameKey)}};
    m_oTravel.m_vNotices.push_back({m_oLocale.f_Tr(toms::CHEST_TEXT::g_pszAppearedTitle), toms::f_FillText(m_oLocale.f_Tr(toms::CHEST_TEXT::g_pszAppearedBody), l_mapVars)});
    m_oBus.f_Publish(toms::sProgressChanged{});
}

const toms::sChestDef* toms::cFloorRules::f_BumpChest(sEntity& l_oChest) {
    const sChestDef* l_pC = m_upChests->f_Find(l_oChest.m_strId);
    if (!l_pC) return nullptr;
    const std::string l_strKey = cChestBook::f_KeyHeld(*l_pC, m_oPl.m_vInv);
    if (l_strKey.empty() && !l_pC->m_vKeys.empty()) {   // each level opens only with its own key
        const std::string l_strMsg = toms::f_FillText(m_oLocale.f_Tr(toms::CHEST_TEXT::g_pszLocked),
                                                      {{toms::field::g_pszKeys, f_KeyNames(*l_pC, m_oItems, m_oLocale)}, {toms::field::g_pszChest, m_oLocale.f_Tr(l_pC->m_strNameKey)}});
        if (m_vNotifications.empty() || m_vNotifications.back().first != l_strMsg) m_vNotifications.push_back({l_strMsg, 3200});
        m_oAudio.f_Play(toms::key::g_pszSfxDeny);
        return nullptr;
    }
    if (!l_strKey.empty()) m_oPl.m_vInv.erase(std::find(m_oPl.m_vInv.begin(), m_oPl.m_vInv.end(), l_strKey));   // the key goes into the lock
    l_oChest.m_bConsumed = true;
    toms::f_SetEntityStatus(m_mapEntityStatus, toms::f_EntityStatusKey(m_oSt.m_strId, l_oChest.m_iX, l_oChest.m_iY, l_oChest.m_strUid), toms::eEntityStatus::Opened);
    m_oRun.f_SetFlag(cChestBook::f_OpenedFlag(l_pC->m_strId), true);   // (auto-play's target "until": chest.opened.<id>)
    m_oPl.m_iGold += l_pC->m_iGold;
    m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszItemTitle),   // a dialog; its items join it (announce.h)
                                     toms::f_FillText(m_oLocale.f_Tr(l_strKey.empty() ? toms::CHEST_TEXT::g_pszOpenedFree : toms::CHEST_TEXT::g_pszOpened),
                                                      {{toms::field::g_pszItem, m_oItems.f_Name(l_strKey, m_oLocale)}, {toms::field::g_pszGold, std::to_string(l_pC->m_iGold)},
                                                       {toms::field::g_pszChest, m_oLocale.f_Tr(l_pC->m_strNameKey)}})});
    m_oAudio.f_Play(toms::key::g_pszSfxGetItem);
    m_oBus.f_Publish(toms::sProgressChanged{});
    return l_pC;
}
