// battle_node.cpp -- see battle_node.h (docs/project/14_GAME_NODES.md).
#include "battle_node.h"

#include "game_names.h"   // toms::node
#include "resource.h"     // toms::res::cResourceManager

#include <cstdio>

namespace toms {

cBattleNode::cBattleNode() : cGameNode(node::g_pszBattle, eNodeKeep::Keep) {}

bool cBattleNode::f_LoadFx(res::cResourceManager& l_oRm, const char* l_pszKey) {
    if (m_spFx) return true;
    if (m_bFxTried) return false;   // once: without the file the battle has no particles
    m_bFxTried = true;
    auto l_spF = l_oRm.f_Get<res::cParticleRes>(l_pszKey);
    if (!l_spF->f_Ok()) { std::fprintf(stderr, "[battle] %s: %s\n", l_pszKey, l_spF->f_Error().c_str()); return false; }
    m_spFx = l_spF;
    return true;
}

void cBattleNode::f_OnUnload() {
    m_spFx.reset();
    m_bFxTried = false;
    m_spBackdrop.reset();
}

}  // namespace toms
