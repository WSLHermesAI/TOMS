// floor_rules_behaviors.cpp -- game_behaviors.cpp's code, part of cFloorRules (see floor_rules.h).
#include "floor_rules.h"

#include "field_keys.h"   // toms::field: every data field by its constant
#include "game_art.h"
#include "game_content.h"
#include "game_names.h"   // toms::behavior, toms::carry, ...
#include "overlays.h"
#include "player.h"
#include "render_iface.h"
#include "res_keys.h"
#include "run_away.h"
#include "save_system.h"
#include "stage.h"

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

void toms::cFloorRules::f_LoadBehaviors() {
    m_oData.m_mapRunAwayDefs = toms::f_RunAwayBehaviorsFromJson(toms::f_ReadJsonFileSafe(m_oArt.f_PathOf(toms::key::g_pszDataMonsterBehaviors)));
    fprintf(stderr, "[assets] monster_behaviors.json: %d behaviour(s)\n", (int)m_oData.m_mapRunAwayDefs.size());
}

std::string toms::cFloorRules::f_BehaviorOf(const sEntity& l_oE) const {
    if (l_oE.m_strKind.rfind(toms::key_prefix::g_pszMonster, 0) != 0) return std::string();
    if (!l_oE.m_strBehavior.empty()) return l_oE.m_strBehavior;   // the stage file's object wins
    auto l_itT = m_oData.m_mapEnemyTpl.find(l_oE.m_strId);
    if (l_itT == m_oData.m_mapEnemyTpl.end() || !l_itT->second.is_object()) return std::string();
    return l_itT->second.value(toms::field::g_pszBehavior, std::string());
}

void toms::cFloorRules::f_StartBehaviors() {
    m_vRunAways.clear();
    m_vMarked.clear();
    for (int l_iI = 0; l_iI < (int)m_oSt.m_vEntities.size(); ++l_iI) {
        const sEntity& l_oE = m_oSt.m_vEntities[(size_t)l_iI];
        if (l_oE.m_bConsumed || l_oE.m_oFp.f_Big()) continue;   // (a big one is a roamer's, roamer.h)
        const std::string l_strB = f_BehaviorOf(l_oE);
        if (l_strB.empty()) continue;
        auto l_itB = m_oData.m_mapRunAwayDefs.find(l_strB);
        if (l_itB == m_oData.m_mapRunAwayDefs.end()) {
            fprintf(stderr, "[behavior] %s at (%d,%d): no behaviour \"%s\" in monster_behaviors.json (it stands still)\n",
                    l_oE.m_strId.c_str(), l_oE.m_iX, l_oE.m_iY, l_strB.c_str());
            continue;
        }
        // the seed from the floor and the entity, never the clock: the same floor walks the same way (tests, replays)
        uint32_t l_uH = 2166136261u;
        for (char l_cCh : m_oSt.m_strId) { l_uH ^= (unsigned char)l_cCh; l_uH *= 16777619u; }
        m_vRunAways.emplace_back(l_iI, toms::cRunAway(l_oE.m_iX, l_oE.m_iY, l_itB->second, l_uH ^ (uint32_t)((l_iI + 1) * 2246822519u)));
        fprintf(stderr, "[behavior] %s at (%d,%d): %s\n", l_oE.m_strId.c_str(), l_oE.m_iX, l_oE.m_iY, l_strB.c_str());
    }
}

struct toms::cFloorRules::sGrid : toms::cBehaviorGrid {
    const toms::cFloorRules& m_oG; int m_iSelf;
    sGrid(const toms::cFloorRules& l_oG, int l_iSelf) : m_oG(l_oG), m_iSelf(l_iSelf) {}
    int f_Width() const override { return m_oG.m_oSt.m_iWidth; }
    int f_Height() const override { return m_oG.m_oSt.m_iHeight; }
    bool f_EightWay() const override { return m_oG.m_oSt.f_EightWay(); }
    bool f_Open(int l_iX, int l_iY) const override {
        const char l_cC = m_oG.m_oSt.f_At(l_iX, l_iY);
        return l_cC != '#' && !f_IsDoorCell(l_cC);
    }
    bool f_Free(int l_iX, int l_iY) const override {
        if (l_iX == m_oG.m_oPl.m_iX && l_iY == m_oG.m_oPl.m_iY) return false;
        const char l_cC = m_oG.m_oSt.f_At(l_iX, l_iY);
        if (l_cC == '#' || l_cC == 'U' || l_cC == 'D' || f_IsDoorCell(l_cC)) return false;   // name-ok: the tile letters
        for (int l_iI = 0; l_iI < (int)m_oG.m_oSt.m_vEntities.size(); ++l_iI) {   // anything else on it (itself aside)
            const sEntity& l_oO = m_oG.m_oSt.m_vEntities[(size_t)l_iI];
            if (l_iI != m_iSelf && !l_oO.m_bConsumed && f_EntityCovers(l_oO, l_iX, l_iY)) return false;
        }
        return true;
    }
};

std::vector<int> toms::cFloorRules::f_PacksNear() const {
    std::vector<int> l_vOut;
    if (m_oSt.m_iJoinSteps <= 0 || m_oSt.m_iWidth <= 0 || m_oSt.m_iHeight <= 0) return l_vOut;
    const std::vector<int> l_vSteps = cRunAway::f_StepsFrom(sGrid(*this, -1), m_oPl.m_iX, m_oPl.m_iY, m_oSt.m_iJoinSteps);
    auto l_fnSteps = [&](int l_iI) { const sEntity& l_oE = m_oSt.m_vEntities[(size_t)l_iI]; return l_vSteps[(size_t)(l_oE.m_iY * m_oSt.m_iWidth + l_oE.m_iX)]; };
    for (int l_iI = 0; l_iI < (int)m_oSt.m_vEntities.size(); ++l_iI) {
        const sEntity& l_oE = m_oSt.m_vEntities[(size_t)l_iI];
        if (l_oE.m_bConsumed || l_oE.m_strKind.rfind(toms::key_prefix::g_pszMonster, 0) != 0 || l_fnSteps(l_iI) < 0) continue;
        const toms::cRunAway* l_pB = f_RunAwayOf(l_iI);
        if (l_pB && l_pB->f_Params().m_iFleeWithin > 0) continue;   // one that runs from him joins no fight
        l_vOut.push_back(l_iI);
    }
    std::stable_sort(l_vOut.begin(), l_vOut.end(), [&](int l_iA, int l_iB) { return l_fnSteps(l_iA) < l_fnSteps(l_iB); });
    return l_vOut;
}

bool toms::cFloorRules::f_PackMarked(int l_iEntityIndex) const {
    const auto l_itEnd = m_vMarked.begin() + std::min((int)m_vMarked.size(), std::max(0, m_oSt.m_iJoinMax));
    return m_vMarked.size() >= 2 && std::find(m_vMarked.begin(), l_itEnd, l_iEntityIndex) != l_itEnd;
}

void toms::cFloorRules::f_UpdateBehaviors(int l_iDtMs) {
    if (m_vRunAways.empty() || m_oOverlays.f_ModalActive() || m_oSt.m_iWidth <= 0 || m_oSt.m_iHeight <= 0) return;   // a battle, a talk, a menu: it waits too
    int l_iReached = -1;
    for (auto& [l_iIdx, l_oBrain] : m_vRunAways) {
        if (l_iIdx < 0 || l_iIdx >= (int)m_oSt.m_vEntities.size()) continue;
        sEntity& l_oE = m_oSt.m_vEntities[(size_t)l_iIdx];
        if (l_oE.m_bConsumed) continue;   // caught and beaten
        const sGrid l_oGrid(*this, l_iIdx);
        l_oBrain.f_Update(l_iDtMs, l_oGrid, m_oPl.m_iX, m_oPl.m_iY);
        l_oE.m_iX = l_oBrain.f_X();   // the entity is where its brain is: blocking, the bump to fight, the mini map
        l_oE.m_iY = l_oBrain.f_Y();
        if (!l_oBrain.f_Reached()) continue;
        if (l_iReached < 0) l_iReached = l_iIdx;   // (the first: the others beside him join its fight)
        l_oBrain.f_LetGo();
    }
    m_vMarked = f_PacksNear();
    if (l_iReached >= 0) f_EngageMonster(m_oSt.m_vEntities[(size_t)l_iReached]);
}

const toms::cRunAway* toms::cFloorRules::f_RunAwayOf(int l_iEntityIndex) const {
    for (const auto& [l_iIdx, l_oBrain] : m_vRunAways)
        if (l_iIdx == l_iEntityIndex) return &l_oBrain;
    return nullptr;
}

glm::vec2 toms::cFloorRules::f_BehaviorDrawOffset(int l_iEntityIndex) const {
    const toms::cRunAway* l_pB = f_RunAwayOf(l_iEntityIndex);
    if (!l_pB) return glm::vec2(0.0f);
    return glm::vec2(l_pB->f_DrawX() - (float)l_pB->f_X(), l_pB->f_DrawY() - (float)l_pB->f_Y());
}

float toms::cFloorRules::f_BehaviorHop(int l_iEntityIndex) const {
    const toms::cRunAway* l_pB = f_RunAwayOf(l_iEntityIndex);
    if (!l_pB) return 0.0f;
    const float l_fT = l_pB->f_StepT();
    return l_fT >= 1.0f ? 0.0f : std::sin(l_fT * 3.14159265f) * l_pB->f_Params().m_fHop;
}

// A treasure box held over its head: flat colours in the object's rect (in 3D: standing with it, map pixels up).
void toms::cFloorRules::f_DrawCarried(int l_iEntityIndex, float l_fX, float l_fY, float l_fW, float l_fH) {
    const toms::cRunAway* l_pB = f_RunAwayOf(l_iEntityIndex);
    if (!l_pB || !m_pRen || l_pB->f_Params().m_strCarry != toms::carry::g_pszChest) return;
    (void)l_fH;
    // its size from the sprite's width, over its head; it sways a little with the steps
    const float l_fCw = l_fW * 0.56f, l_fCh = l_fW * 0.40f;
    const float l_fSway = l_pB->f_StepT() < 1.0f ? std::sin(l_pB->f_StepT() * 6.2831853f) * l_fW * 0.03f : 0.0f;
    f_DrawChest(l_fX + (l_fW - l_fCw) * 0.5f + l_fSway, l_fY - l_fCh * 0.55f, l_fCw, l_fCh);
}

void toms::cFloorRules::f_DrawChest(float l_fCx, float l_fCy, float l_fCw, float l_fCh, const float* l_pBand) {
    if (!m_pRen) return;
    static const float l_arrGold[3] = {0.80f, 0.52f, 0.10f};
    const float* l_pB = l_pBand ? l_pBand : l_arrGold;
    auto l_fnSolid = [&](float l_fQx, float l_fQy, float l_fQw, float l_fQh, float l_fR, float l_fG, float l_fB) {
        sQuad l_oQ; l_oQ.m_arrRect[0] = l_fQx; l_oQ.m_arrRect[1] = l_fQy; l_oQ.m_arrRect[2] = l_fQw; l_oQ.m_arrRect[3] = l_fQh;
        l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1; l_oQ.m_bSolid = true;
        l_oQ.m_arrTint[0] = l_fR; l_oQ.m_arrTint[1] = l_fG; l_oQ.m_arrTint[2] = l_fB; l_oQ.m_arrTint[3] = 1.0f;
        m_pRen->f_DrawSprite(l_oQ);
    };
    // (the colours are linear, as the sprites blend)
    const float l_fE = std::max(1.0f, l_fCw * 0.06f);                        // its dark edge
    const float l_fLid = l_fCh * 0.40f;
    l_fnSolid(l_fCx, l_fCy, l_fCw, l_fCh, 0.035f, 0.012f, 0.004f);                                   // the edge
    l_fnSolid(l_fCx + l_fE, l_fCy + l_fE, l_fCw - 2 * l_fE, l_fLid - l_fE, 0.34f, 0.14f, 0.04f);       // the lid
    l_fnSolid(l_fCx + l_fE, l_fCy + l_fLid + l_fE * 0.5f, l_fCw - 2 * l_fE, l_fCh - l_fLid - l_fE * 1.5f, 0.22f, 0.08f, 0.02f);   // the box
    l_fnSolid(l_fCx, l_fCy + l_fLid - l_fE * 0.5f, l_fCw, l_fE * 1.2f, l_pB[0], l_pB[1], l_pB[2]);   // the band (a chest's level: its metal)
    l_fnSolid(l_fCx + l_fCw * 0.18f, l_fCy, l_fE * 1.3f, l_fCh, l_pB[0], l_pB[1], l_pB[2]);          // two straps
    l_fnSolid(l_fCx + l_fCw * 0.82f - l_fE * 1.3f, l_fCy, l_fE * 1.3f, l_fCh, l_pB[0], l_pB[1], l_pB[2]);
    const float l_fLock = l_fCw * 0.16f;
    l_fnSolid(l_fCx + (l_fCw - l_fLock) * 0.5f, l_fCy + l_fLid - l_fLock * 0.35f, l_fLock, l_fLock * 1.1f, 1.0f, 0.80f, 0.30f);   // the lock
    l_fnSolid(l_fCx + (l_fCw - l_fLock * 0.3f) * 0.5f, l_fCy + l_fLid + l_fLock * 0.2f, l_fLock * 0.3f, l_fLock * 0.4f, 0.05f, 0.02f, 0.0f);
}
