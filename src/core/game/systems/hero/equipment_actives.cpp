#include "field_keys.h"    // toms::field: every data field by its constant
#include "equipment_actives.h"

#include <algorithm>

#include "vfs.h"

#include "json.hpp"

namespace toms {

std::map<std::string, sActiveDefinition> f_LoadActiveDefinitions(const std::string& l_strPath) {
    std::map<std::string, sActiveDefinition> l_mapOut;
    std::string l_strText;
    if (!f_VfsReadAll(l_strPath, l_strText)) return l_mapOut;       // absent table = no actives, not a crash
    try {
        nlohmann::json l_jJ = nlohmann::json::parse(l_strText);
        if (!l_jJ.is_object()) return l_mapOut;
        for (auto l_oIt = l_jJ.begin(); l_oIt != l_jJ.end(); ++l_oIt) {
            const nlohmann::json& l_jV = l_oIt.value();
            sActiveDefinition l_oD;
            l_oD.m_strId = l_jV.value(toms::field::g_pszId, l_oIt.key());
            l_oD.m_strKind = l_jV.value(toms::field::g_pszKind, std::string());
            l_oD.m_fDamageMultiplier = l_jV.value(toms::field::g_pszDamageMultiplier, 1.0f);
            l_oD.m_iUsesPerBattle = l_jV.value(toms::field::g_pszUsesPerBattle, 1);
            l_oD.m_fCooldownSeconds = l_jV.value(toms::field::g_pszCooldownSeconds, 0.0f);
            l_oD.m_iVfxFrames = l_jV.value(toms::field::g_pszVfxFrames, 0);
            const auto l_fnWords = [&](const char* l_pszField, std::map<std::string, std::string>& l_mapTo) {
                const auto l_itWords = l_jV.find(l_pszField);
                if (l_itWords == l_jV.end() || !l_itWords->is_object()) return;
                for (auto l_oWord = l_itWords->begin(); l_oWord != l_itWords->end(); ++l_oWord)
                    if (l_oWord.value().is_string()) l_mapTo[l_oWord.key()] = l_oWord.value().get<std::string>();
            };
            l_fnWords(toms::field::g_pszName, l_oD.m_mapName);
            l_fnWords(toms::field::g_pszDesc, l_oD.m_mapDesc);
            l_mapOut[l_oD.m_strId] = l_oD;
        }
    } catch (const std::exception&) {
        return {};                                  // malformed table behaves like an absent one
    }
    return l_mapOut;
}

std::map<std::string, std::vector<std::string>> f_LoadEquipmentActives(const std::string& l_strPath) {
    std::map<std::string, std::vector<std::string>> l_mapOut;
    std::string l_strText;
    if (!f_VfsReadAll(l_strPath, l_strText)) return l_mapOut;
    try {
        nlohmann::json l_jJ = nlohmann::json::parse(l_strText);
        if (!l_jJ.is_object()) return l_mapOut;
        for (auto l_oIt = l_jJ.begin(); l_oIt != l_jJ.end(); ++l_oIt) {
            std::vector<std::string> l_vIds;
            if (l_oIt.value().contains(toms::field::g_pszActives) && l_oIt.value()[toms::field::g_pszActives].is_array())
                for (const auto& l_jA : l_oIt.value()[toms::field::g_pszActives])
                    if (l_jA.is_string()) l_vIds.push_back(l_jA.get<std::string>());
            l_mapOut[l_oIt.key()] = l_vIds;
        }
    } catch (const std::exception&) {
        return {};
    }
    return l_mapOut;
}

std::vector<std::string> f_ActivesForSet(const std::string& l_strWeaponId,
                                      const std::string& l_strArmorId,
                                      const std::string& l_strTalentId,
                                      const std::map<std::string, std::vector<std::string>>& l_mapByItem) {
    std::vector<std::string> l_vOut;
    const std::string l_arrSlots[3] = { l_strWeaponId, l_strArmorId, l_strTalentId };
    for (const std::string& l_strItemId : l_arrSlots) {
        if (l_strItemId.empty()) continue;
        auto l_itIt = l_mapByItem.find(l_strItemId);
        if (l_itIt == l_mapByItem.end()) continue;
        for (const std::string& l_strActiveId : l_itIt->second)
            if (std::find(l_vOut.begin(), l_vOut.end(), l_strActiveId) == l_vOut.end()) l_vOut.push_back(l_strActiveId);
    }
    return l_vOut;
}

std::map<std::string, sActiveRuntime> f_MakeBattleRuntime(const std::map<std::string, sActiveDefinition>& l_mapDefs) {
    std::map<std::string, sActiveRuntime> l_mapRt;
    for (const auto& l_pairKv : l_mapDefs) {
        sActiveRuntime l_oR;
        l_oR.m_iUsesLeft = l_pairKv.second.m_iUsesPerBattle;
        l_oR.m_fCooldownLeft = 0.0f;
        l_mapRt[l_pairKv.first] = l_oR;
    }
    return l_mapRt;
}

int f_TickActives(std::map<std::string, sActiveRuntime>& l_mapRt, float l_fDt) {
    if (l_fDt <= 0.0f) return 0;
    int l_iReady = 0;
    for (auto& l_pairKv : l_mapRt) {
        sActiveRuntime& l_oR = l_pairKv.second;
        if (l_oR.m_fCooldownLeft <= 0.0f) continue;
        l_oR.m_fCooldownLeft -= l_fDt;
        if (l_oR.m_fCooldownLeft <= 0.0f) { l_oR.m_fCooldownLeft = 0.0f; ++l_iReady; }
    }
    return l_iReady;
}

bool f_CanUseActive(const std::string& l_strId,
                  const std::map<std::string, sActiveDefinition>& l_mapDefs,
                  const std::map<std::string, sActiveRuntime>& l_mapRt,
                  const sActiveStatusEffects& l_oSt) {
    if (l_oSt.m_bSilence) return false;                       // st_silence blocks every active
    if (l_mapDefs.find(l_strId) == l_mapDefs.end()) return false;      // not a real active
    auto l_itIt = l_mapRt.find(l_strId);
    if (l_itIt == l_mapRt.end()) return false;                   // not granted this battle
    if (l_itIt->second.m_iUsesLeft <= 0) return false;         // once-per-battle spent
    if (l_itIt->second.m_fCooldownLeft > 0.0f) return false;   // still cooling
    return true;
}

sActiveEffect f_UseActive(const std::string& l_strId,
                       const std::map<std::string, sActiveDefinition>& l_mapDefs,
                       std::map<std::string, sActiveRuntime>& l_mapRt,
                       sActiveStatusEffects& l_oSt) {
    sActiveEffect l_oEff;
    if (!f_CanUseActive(l_strId, l_mapDefs, l_mapRt, l_oSt)) return l_oEff;

    const sActiveDefinition& l_oD = l_mapDefs.at(l_strId);
    sActiveRuntime& l_oR = l_mapRt.at(l_strId);
    l_oR.m_iUsesLeft -= 1;
    // st_echo: "your next active does NOT go on cooldown" -- consumed by this use.
    if (l_oSt.m_bEchoQueued) l_oSt.m_bEchoQueued = false;
    else if (l_oD.m_fCooldownSeconds > 0.0f) l_oR.m_fCooldownLeft = l_oD.m_fCooldownSeconds;

    l_oEff.m_bFired = true;
    l_oEff.m_strId = l_strId;
    l_oEff.m_fDamageMultiplier = l_oD.m_fDamageMultiplier;
    l_oEff.m_bGuaranteedCrit = (l_oD.m_strKind == "guaranteedCrit");
    l_oEff.m_bSurviveLethal = (l_oD.m_strKind == "surviveLethal");
    return l_oEff;
}

}  // namespace toms
