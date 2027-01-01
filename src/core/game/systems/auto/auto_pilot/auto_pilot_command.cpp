// auto_pilot_command.cpp -- what auto-play picks when the battle's command menu opens (docs/gameplay/41; the owner's plan
// answers Q196, Q197), part of cAutoPilot (auto_pilot.h; docs/gameplay/34 §3.3).
#include "auto_pilot_parts.h"

#include "game_names.h"

#include <algorithm>
#include <string>

namespace toms {

// A potion when low; the ultimate when its gauge is full; a spell on a weakness, or any when low, if it does more than an
// attack; Defend against a hard hitter that will stand a while (the profile's "defendAt"); else Attack on the target
sAutoCmd cAutoPilot::f_PickCommand(const sAutoView& l_oV) {
    const sAutoBattle& l_oB = l_oV.m_oBattle;
    sAutoCmd l_oC;
    l_oC.m_eKind = eAutoCmd::Command;
    l_oC.m_iArg = -1;
    const bool l_bLow = l_oB.m_iHeroHp < (int)(m_oP.m_fHpBelow * (float)l_oB.m_iHeroMaxHp);
    if (l_bLow && m_oP.m_strItemUse != item_use::g_pszNever && !l_oB.m_mapHeal.empty()) {
        l_oC.m_eDo = eAutoBattleDo::Item;
        l_oC.m_strItem = f_PotionFor(l_oB.m_mapHeal, l_oB.m_iHeroMaxHp - l_oB.m_iHeroHp);
        m_iItemsUsed++;
        if (!m_vFloors.empty()) m_vFloors.back().m_iItems++;
        f_Line("drink " + l_oC.m_strItem + " in the fight (HP " + std::to_string(l_oB.m_iHeroHp) + "/" + std::to_string(l_oB.m_iHeroMaxHp) + ")");
        return l_oC;
    }
    if (m_oP.m_bUltimate && l_oB.m_bUltimateReady) { l_oC.m_eDo = eAutoBattleDo::Ultimate; return l_oC; }
    const auto l_fnDefends = [&] {
        return m_oP.m_fDefendAt > 0.0f && l_oB.m_bCanDefend && (float)l_oB.m_iFoeHit >= m_oP.m_fDefendAt * (float)l_oB.m_iHeroMaxHp && l_oB.m_iFoesHp > 2 * l_oB.m_iHitDamage;
    };
    if (m_oP.m_bSpells) {
        const sAutoSpell* l_pBest = nullptr;
        for (const sAutoSpell& l_oS : l_oB.m_vSpells)
            if ((l_oS.m_bWeak || l_bLow) && l_oS.m_iDamage > l_oB.m_iHitDamage && (!l_pBest || l_oS.m_iDamage > l_pBest->m_iDamage)) l_pBest = &l_oS;
        if (l_pBest) {
            l_oC.m_eDo = eAutoBattleDo::Spell;
            l_oC.m_strItem = l_pBest->m_strId;
            l_oC.m_iArg = l_pBest->m_iFoe;
            return l_oC;
        }
    }
    l_oC.m_eDo = l_fnDefends() ? eAutoBattleDo::Defend : eAutoBattleDo::Attack;
    return l_oC;
}

}  // namespace toms
