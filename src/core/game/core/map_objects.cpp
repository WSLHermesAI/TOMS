// map_objects.cpp -- see map_objects.h. The rules here moved from Game::movePlayer / interact / openDoor / bumpGate
// and the drawing from Game::draw's object pass, unchanged; they now live with the kind of object they belong to.
#include "field_keys.h"   // toms::field: every data field by its constant
#include "game.h"
#include "floor_rules.h"
#include "walk_view3d.h"
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "map_objects.h"
#include "object.h"
#include "stage.h"

#include <json.hpp>

#include <algorithm>
#include <string>
#include <utility>
#include <vector>


using namespace map_detail;

// ---- LookChain -----------------------------------------------------------------------------------------------------

bool sLookChain::f_Draw(cGame& l_oG, const sMapView& l_oV, const sMapRect& l_oR, int l_iTileX, int l_iTileY, float l_fStatusMs) const {
    for (const auto& l_upL : m_vLooks)
        if (l_upL->f_Draw(l_oG, l_oV, l_oR, l_iTileX, l_iTileY, l_fStatusMs)) return true;
    return false;
}

float sLookChain::f_OnceSeconds() const { return m_vLooks.empty() ? 0.0f : m_vLooks.front()->f_OnceSeconds(); }

// ---- MapObject -----------------------------------------------------------------------------------------------------

cMapObject::cMapObject(cGame& l_oG, int l_iEntityIndex) : m_oG(l_oG), m_iIndex(l_iEntityIndex) {}

sEntity* cMapObject::f_Entity() { return m_iIndex >= 0 && m_iIndex < (int)m_oG.m_oSt.m_vEntities.size() ? &m_oG.m_oSt.m_vEntities[(size_t)m_iIndex] : nullptr; }
const sEntity* cMapObject::f_Entity() const {
    return m_iIndex >= 0 && m_iIndex < (int)m_oG.m_oSt.m_vEntities.size() ? &m_oG.m_oSt.m_vEntities[(size_t)m_iIndex] : nullptr;
}

std::string cMapObject::f_Status() const {
    const sEntity* l_pE = f_Entity();
    if (m_strStatus == toms::state::g_pszIdle && l_pE && l_pE->m_bConsumed) return toms::state::g_pszGone;
    return m_strStatus;
}

void cMapObject::f_SetStatus(const std::string& l_strS) {
    m_strStatus = l_strS;
    m_fStatusMs = 0;
}

bool cMapObject::f_Play(const std::string& l_strS) {
    const sLookChain* l_pC = f_Look(l_strS);
    if (!l_pC || l_pC->f_Empty()) return false;
    f_SetStatus(l_strS);
    return true;
}

const sLookChain* cMapObject::f_Look(const std::string& l_strStatus) const {
    auto l_itIt = m_mapLooks.find(l_strStatus);
    return l_itIt == m_mapLooks.end() ? nullptr : &l_itIt->second;
}

void cMapObject::f_SetLook(const std::string& l_strStatus, sLookChain l_oChain) { m_mapLooks[l_strStatus] = std::move(l_oChain); }

std::vector<std::string> cMapObject::f_LookStatuses() const {
    std::vector<std::string> l_vOut;
    for (const auto& [l_strS, l_oC] : m_mapLooks) l_vOut.push_back(l_strS);
    return l_vOut;
}

const std::vector<std::string>& cMapObject::f_Events() const {
    static const std::vector<std::string> l_vNone;
    const sEntity* l_pE = f_Entity();
    return l_pE ? l_pE->m_vLinks : l_vNone;
}

// A one-shot clip moves to its next status when it has played out (a door: opening -> gone).
void cMapObject::f_Update(int l_iDtMs) {
    m_fStatusMs += (float)l_iDtMs;
    if (const sLookChain* l_pC = f_Look(m_strStatus)) {
        l_pC->f_Update(l_iDtMs / 1000.0f);   // effects in its look move on
        const float l_fOnce = l_pC->f_OnceSeconds();
        if (l_fOnce > 0 && m_fStatusMs / 1000.0f > l_fOnce) f_SetStatus(l_pC->m_strNext.empty() ? toms::state::g_pszGone : l_pC->m_strNext);
    }
}

sMapRect cMapObject::f_Rect(const sMapView& l_oV) const {
    const sEntity* l_pE = f_Entity();
    sMapRect l_oR;
    if (!l_pE) return l_oR;
    l_oR.m_fW = l_pE->m_oFp.m_iW * l_oV.m_fTs - 2.0f * l_oV.m_fInset;
    l_oR.m_fH = l_pE->m_oFp.m_iH * l_oV.m_fTs - 2.0f * l_oV.m_fInset;
    l_oR.m_fX = l_oV.m_fOx + l_pE->m_iX * l_oV.m_fTs + l_oV.m_fInset;
    l_oR.m_fY = l_oV.m_fOy + l_pE->m_iY * l_oV.m_fTs + l_oV.m_fInset;
    return l_oR;
}

int cMapObject::f_SortKey() const {
    const sEntity* l_pE = f_Entity();
    return l_pE ? m_oG.f_FootprintSortKeyT(*l_pE) : 0;
}

int cMapObject::f_TieX() const {
    const sEntity* l_pE = f_Entity();
    return l_pE ? l_pE->m_iX : 0;
}

void cMapObject::f_Render(const sMapView& l_oV) {
    const std::string l_strS = f_Status();
    if (l_strS == toms::state::g_pszGone) return;
    const sLookChain* l_pC = f_Look(l_strS);
    if (!l_pC) l_pC = f_Look(toms::state::g_pszIdle);   // a status with no look of its own looks idle
    const sEntity* l_pE = f_Entity();
    m_bDrawn = l_pC && l_pC->f_Draw(m_oG, l_oV, f_Rect(l_oV), l_pE ? l_pE->m_iX : 0, l_pE ? l_pE->m_iY : 0, m_fStatusMs);
}

bool cMapObject::f_Covers(int l_iX, int l_iY) const {
    const sEntity* l_pE = f_Entity();
    return l_pE && m_oG.f_EntityCovers(*l_pE, l_iX, l_iY);
}

// Anything else on the tile (a stair, an unknown kind): only the stairs have something to say.
cMapObject::eTouch cMapObject::f_OnTouch(int l_iX, int l_iY) { return m_oG.m_oFloorRules.f_StepOntoStairs(l_iX, l_iY) ? eTouch::Stop : eTouch::Pass; }

nlohmann::json cMapObject::f_Details() const {
    nlohmann::json l_jJ = nlohmann::json::object();
    l_jJ[toms::field::g_pszClass] = f_Type();
    l_jJ[toms::field::g_pszStatus] = f_Status();
    if (const sEntity* l_pE = f_Entity()) {
        l_jJ[toms::field::g_pszKind] = l_pE->m_strKind;
        l_jJ[toms::field::g_pszId] = l_pE->m_strId;
        l_jJ[toms::field::g_pszCell] = {l_pE->m_iX, l_pE->m_iY};
        if (l_pE->m_oFp.m_iW != 1 || l_pE->m_oFp.m_iH != 1) l_jJ[toms::field::g_pszFootprint] = {l_pE->m_oFp.m_iW, l_pE->m_oFp.m_iH};
        if (l_pE->m_bRoamer) l_jJ[toms::field::g_pszRoamer] = true;
        if (!l_pE->m_vLinks.empty()) l_jJ[toms::field::g_pszEvents] = l_pE->m_vLinks;
        if (l_pE->m_jLook.is_object()) l_jJ[toms::field::g_pszOwnLook] = l_pE->m_jLook;
    }
    l_jJ[toms::field::g_pszLooks] = f_LookStatuses();
    return l_jJ;
}

// ---- MapFloor ------------------------------------------------------------------------------------------------------

void cMapFloor::f_Clear() {
    m_vObjects.clear();
    m_spPlayer.reset();
    m_vDrawList.clear();
    m_iGeneration++;
}

void cMapFloor::f_Update(int l_iDtMs) {
    for (const auto& l_spO : m_vObjects) l_spO->f_Update(l_iDtMs);
}

cMapObject* cMapFloor::f_ObjectAt(int l_iX, int l_iY, const char* l_pszKindPrefix) {
    for (const auto& l_spO : m_vObjects) {
        const sEntity* l_pE = l_spO->f_Entity();
        if (l_pE && l_pE->m_iX == l_iX && l_pE->m_iY == l_iY && l_pE->m_strKind.rfind(l_pszKindPrefix, 0) == 0) return l_spO.get();
    }
    return nullptr;
}

int cMapFloor::f_DrawnCount(const std::string& l_strKindPrefix) const {
    int l_iN = 0;
    for (const auto& l_spO : m_vObjects) {
        const sEntity* l_pE = l_spO->f_Entity();
        if (l_pE && l_spO->f_Drawn() && l_pE->m_strKind.rfind(l_strKindPrefix, 0) == 0) l_iN++;
    }
    return l_iN;
}

// The underlays (an opening door), then every object of the sorted pass and the player in one pass by the bottom row
// each covers (S1 F5): a 2x2 boss stands behind what is below it, the player behind the monsters below it. The same
// order as before: the stage file's order, then the player, stably sorted.
void cMapFloor::f_Render(const sMapView& l_oV) {
    for (const auto& l_spO : m_vObjects) l_spO->f_ClearDrawn();
    // the floor in 3D (docs/gameplay/24): each object in its own world group, standing on its tile
    if (!m_pGame || !m_pGame->f_Walk3DOn()) return;
    for (const auto& l_spO : m_vObjects) {
        if (!m_pGame->m_oWalkView.f_Walk3DBeginObject(*l_spO, l_oV)) continue;
        l_spO->f_RenderUnderlay(l_oV);
        m_pGame->m_oWalkView.f_Walk3DEndObject();
    }
    m_vDrawList.clear();
    for (const auto& l_spO : m_vObjects)
        if (l_spO->f_Sorted() && l_spO->f_Status() != toms::state::g_pszGone) m_vDrawList.push_back(l_spO.get());
    if (m_spPlayer) m_vDrawList.push_back(m_spPlayer.get());
    std::stable_sort(m_vDrawList.begin(), m_vDrawList.end(), [](const cMapObject* l_pA, const cMapObject* l_pB) {
        const int l_iKa = l_pA->f_SortKey(), l_iKb = l_pB->f_SortKey();
        if (l_iKa != l_iKb) return l_iKa < l_iKb;
        return l_pA->f_TieX() < l_pB->f_TieX();
    });
    for (cMapObject* l_pO : m_vDrawList) {
        if (l_pO == m_spPlayer.get() && m_pGame->m_oWalkView.f_DrawWalk3DHero()) continue;   // his painted battle character
        if (!m_pGame->m_oWalkView.f_Walk3DBeginObject(*l_pO, l_oV)) continue;
        l_pO->f_Render(l_oV);
        m_pGame->m_oWalkView.f_Walk3DEndObject();
    }
}
