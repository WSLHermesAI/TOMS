// story_village.cpp -- skills, the forge and the village's places, part of cStorySystem (story_system.h).
#include "story_system.h"

#include "Audio.h"
#include "event_bus.h"
#include "field_keys.h"
#include "forge_system.h"
#include "game_content.h"
#include "game_events.h"
#include "game_names.h"
#include "hero_progress.h"
#include "hub_system.h"
#include "player.h"
#include "res_keys.h"
#include "run_state.h"
#include "save_system.h"
#include "skill_system.h"
#include "story_signals.h"

#include <algorithm>
#include <map>
#include <string>
#include <vector>


// S4: the one path that can spend a skill point. Re-checks canUnlockSkill itself (see the
// declaration in game.h) -- never trusts that a caller already validated it.
bool toms::cStorySystem::f_TryUnlockSkill(const std::string& l_strSkillId) {
    if (!toms::f_CanUnlockSkill(m_oData.m_mapSkillDefs, m_oRun.f_SkillsOwned(), m_oRun.f_SkillPoints(), l_strSkillId)) return false;
    m_oRun.f_UnlockSkill(l_strSkillId, m_oData.m_mapSkillDefs.at(l_strSkillId).m_iCost);
    m_oBus.f_Publish(toms::sProgressChanged{});
    m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick);
    return true;
}

std::vector<std::string> toms::cStorySystem::f_SkillMenuOrder() const {
    static const std::map<std::string, int> l_mapLineageOrder = { {toms::field::g_pszYinqi, 0}, {toms::field::g_pszYuqi, 1}, {toms::field::g_pszFaqi, 2} };
    std::vector<std::string> l_vIds;
    l_vIds.reserve(m_oData.m_mapSkillDefs.size());
    for (auto& [l_strId, l_oDef] : m_oData.m_mapSkillDefs) l_vIds.push_back(l_strId);
    std::sort(l_vIds.begin(), l_vIds.end(), [&](const std::string& l_strA, const std::string& l_strB) {
        const auto& l_oDa = m_oData.m_mapSkillDefs.at(l_strA); const auto& l_oDb = m_oData.m_mapSkillDefs.at(l_strB);
        auto l_fnRank = [&](const std::string& l_strLineage) {
            auto l_itIt = l_mapLineageOrder.find(l_strLineage);
            return l_itIt == l_mapLineageOrder.end() ? (int)l_mapLineageOrder.size() : l_itIt->second;
        };
        int l_iRa = l_fnRank(l_oDa.m_strLineage), l_iRb = l_fnRank(l_oDb.m_strLineage);
        if (l_iRa != l_iRb) return l_iRa < l_iRb;
        if (l_oDa.m_iTier != l_oDb.m_iTier) return l_oDa.m_iTier < l_oDb.m_iTier;
        return l_strA < l_strB;   // stable tie-break for two nodes at the same lineage+tier
    });
    return l_vIds;
}

// S5: the forge sub-page's row order. There's no lineage grouping concept for recipes the way
// skills have, so plain id order (stable, deterministic, matches data/forge.json's own key order
// for the map's iteration) is all a 3-recipe list needs -- add a real sort key if that ever stops
// being enough.
std::vector<std::string> toms::cStorySystem::f_ForgeMenuOrder() const {
    std::vector<std::string> l_vIds;
    l_vIds.reserve(m_oData.m_mapForgeDefs.size());
    for (auto& [l_strId, l_oDef] : m_oData.m_mapForgeDefs) l_vIds.push_back(l_strId);
    std::sort(l_vIds.begin(), l_vIds.end());
    return l_vIds;
}

// S5: the one path that can spend gold/materials on a craft. Re-checks canCraft itself (same
// "never trust the caller" rule as tryUnlockSkill) -- deducts cost and equips the result in one
// atomic step, so a UI bug can never spend materials without getting the item.
bool toms::cStorySystem::f_TryCraft(const std::string& l_strRecipeId) {
    if (!toms::f_CanCraft(m_oData.m_mapForgeDefs, m_oMeta.m_vForgeRecipesKnown, m_oPl.m_vInv, m_oPl.m_iGold, l_strRecipeId)) return false;
    const toms::sForgeRecipeDefinition& l_oDef = m_oData.m_mapForgeDefs.at(l_strRecipeId);
    m_oPl.m_iGold -= l_oDef.m_iCostGold;
    for (auto& [l_strItemId, l_iNeed] : l_oDef.m_mapMaterials) {
        int l_iRemoved = 0;
        for (auto l_itIt = m_oPl.m_vInv.begin(); l_itIt != m_oPl.m_vInv.end() && l_iRemoved < l_iNeed; ) {
            if (*l_itIt == l_strItemId) { l_itIt = m_oPl.m_vInv.erase(l_itIt); ++l_iRemoved; }
            else ++l_itIt;
        }
    }
    m_oProgress.f_OwnGear(l_oDef.m_strResultEquipmentId, true);   // forged gear is owned and worn at once
    m_oBus.f_Publish(toms::sProgressChanged{});
    m_oAudio.f_Play(toms::key::g_pszSfxGetItem);
    return true;
}

// S6: the hub sub-page's row order. Same reasoning as forgeMenuOrder() -- no lineage-style
// grouping concept for a handful of named places, so plain id order is enough.
std::vector<std::string> toms::cStorySystem::f_HubMenuOrder() const {
    std::vector<std::string> l_vIds;
    l_vIds.reserve(m_oData.m_mapHubDefs.size());
    for (auto& [l_strId, l_oDef] : m_oData.m_mapHubDefs) l_vIds.push_back(l_strId);
    std::sort(l_vIds.begin(), l_vIds.end());
    return l_vIds;
}

// S6: the one path that can activate a hub location. Re-checks hubLocationUnlocked itself (same
// "never trust the caller" rule as tryUnlockSkill/tryCraft) -- an already-locked row is a silent,
// safe no-op rather than something the UI needs to pre-check. Only "talk" is implemented today
// (see hub_system.h's own comment on actionKind); an unrecognized kind is also a safe no-op so a
// future content typo never crashes, just silently does nothing.
bool toms::cStorySystem::f_ActivateHubLocation(const std::string& l_strLocationId, const tDress& l_fnDress) {
    auto l_fnHasFlag = [this](const std::string& l_strF) { return m_oRun.f_Flag(l_strF); };
    if (!toms::f_HubLocationUnlocked(m_oData.m_mapHubDefs, l_fnHasFlag, l_strLocationId)) return false;
    const toms::sHubLocationDefinition& l_oDef = m_oData.m_mapHubDefs.at(l_strLocationId);
    if (l_oDef.m_strActionKind == toms::hub_action::g_pszTalk && !l_oDef.m_strActionNpc.empty()) {
        m_oBus.f_Publish(sInGameMenuCloseAsked{});       // the dialogue UI and the pause menu were never designed to overlap
        f_StartDialogue(l_oDef.m_strActionNpc, l_fnDress);
        return true;
    }
    return false;
}
