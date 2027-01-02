// weapon_play.cpp -- see weapon_play.h.
#include "trait_names.h"
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "weapon_play.h"
#include "play_names.h"
#include "tower_names.h"
#include "save_system.h"   // readJsonFileSafe

#include <algorithm>
#include <cmath>

namespace toms {

const sComboTier* sWeaponPlay::f_ComboTierAt(int l_iCount) const {
    const sComboTier* l_pBest = nullptr;
    for (const sComboTier& l_oT : m_vComboTiers) if (l_oT.m_iFrom <= l_iCount) l_pBest = &l_oT;
    return l_pBest;
}

std::vector<std::string> sWeaponPlay::f_SwipeCuesAt(int l_iLv) const {
    std::vector<std::string> l_vOut;
    for (const sSwipeCues& l_oC : m_vSwipeCues) if (l_oC.m_iLv <= l_iLv) l_vOut = l_oC.m_vCues;
    return l_vOut;
}

float sWeaponPlay::f_AimGrowAt(int l_iLv) const {
    float l_fOut = 0.0f;
    for (const sAimGrow& l_oR : m_vAimGrow) {
        if (l_oR.m_iLv > l_iLv) break;
        l_fOut = l_oR.m_fPerSec;
    }
    return l_fOut;
}

sWeaponPlay::sRecall sWeaponPlay::f_RecallAt(int l_iLv) const {
    sRecall l_oOut;
    for (const sRecall& l_oR : m_vRecall) {
        if (l_oR.m_iLv > l_iLv) break;
        l_oOut.m_iLv = l_oR.m_iLv;
        if (l_oR.m_iShowMs >= 0) l_oOut.m_iShowMs = l_oR.m_iShowMs;
        if (l_oR.m_iAnswerMs >= 0) l_oOut.m_iAnswerMs = l_oR.m_iAnswerMs;
        if (l_oR.m_iPerCueMs >= 0) l_oOut.m_iPerCueMs = l_oR.m_iPerCueMs;
        if (l_oR.m_fReverse >= 0.0f) l_oOut.m_fReverse = l_oR.m_fReverse;
    }
    return l_oOut;
}

sWeaponPlay f_WeaponPlayFromJson(const std::string& l_strId, const nlohmann::json& l_jJ) {
    sWeaponPlay l_oW;
    l_oW.m_strId = l_strId;
    l_oW.m_fAtkScale = std::max(0.0f, l_jJ.value(toms::field::g_pszAtkScale, l_oW.m_fAtkScale));
    if (!l_jJ.is_object()) return l_oW;
    l_oW.m_iMissWaitMs = std::max(0, l_jJ.value(toms::field::g_pszMissWaitMs, 0));
    l_oW.m_iMissFail = std::max(1, l_jJ.value(toms::field::g_pszMissFail, l_oW.m_iMissFail));
    l_oW.m_strSlash = l_jJ.value(toms::field::g_pszSlash, std::string());
    l_oW.m_fAnswerShare = std::clamp(l_jJ.value(toms::field::g_pszAnswerShare, l_oW.m_fAnswerShare), 0.0f, 1.0f);
    l_oW.m_fComboDamage = std::max(0.0f, l_jJ.value(toms::field::g_pszComboDamage, l_oW.m_fComboDamage));
    if (l_jJ.contains(toms::field::g_pszHintBar) && l_jJ[toms::field::g_pszHintBar].is_object()) {
        const nlohmann::json& l_jB = l_jJ[toms::field::g_pszHintBar];
        sHintBarSettings& l_oB = l_oW.m_oHintBar;
        l_oB.m_iLeadMs = std::max(200, l_jB.value(toms::field::g_pszLeadMs, l_oB.m_iLeadMs));
        l_oB.m_iStepMs = std::max(200, l_jB.value(toms::field::g_pszStepMs, l_oB.m_iStepMs));
        l_oB.m_fQuicken = std::clamp(l_jB.value(toms::field::g_pszQuicken, l_oB.m_fQuicken), 0.5f, 1.0f);
        l_oB.m_iMinStepMs = std::max(100, l_jB.value(toms::field::g_pszMinStepMs, l_oB.m_iMinStepMs));
        l_oB.m_iWindowMs = std::max(20, l_jB.value(toms::field::g_pszWindowMs, l_oB.m_iWindowMs));
        l_oB.m_iPerfectMs = std::max(0, l_jB.value(toms::field::g_pszPerfectMs, l_oB.m_iPerfectMs));
        l_oB.m_fTapShare = std::clamp(l_jB.value(toms::field::g_pszTapShare, l_oB.m_fTapShare), 0.0f, 1.0f);
    }
    l_oW.m_bTapHits = l_jJ.value(toms::field::g_pszTapHits, false);
    if (l_jJ.contains(toms::field::g_pszMissBack) && l_jJ[toms::field::g_pszMissBack].is_array()) {
        for (const auto& l_jR : l_jJ[toms::field::g_pszMissBack]) {
            if (!l_jR.is_object()) continue;
            sMissBackRule l_oRule;
            l_oRule.m_iLv = std::max(1, l_jR.value(toms::field::g_pszLv, 1));
            const auto& l_jB = l_jR.contains(toms::field::g_pszBack) ? l_jR[toms::field::g_pszBack] : nlohmann::json(toms::place::g_pszStart);
            l_oRule.m_iBack = l_jB.is_number_integer() ? std::max(0, l_jB.get<int>()) : -1;   // "start" (or anything else): -1
            l_oW.m_vMissBack.push_back(l_oRule);
        }
        std::stable_sort(l_oW.m_vMissBack.begin(), l_oW.m_vMissBack.end(),
                         [](const sMissBackRule& l_oA, const sMissBackRule& l_oB) { return l_oA.m_iLv < l_oB.m_iLv; });
    }
    if (l_jJ.contains(toms::field::g_pszLevels) && l_jJ[toms::field::g_pszLevels].is_array()) {
        for (const auto& l_jL : l_jJ[toms::field::g_pszLevels]) {
            if (!l_jL.is_object()) continue;
            sWeaponLevel l_oLv;
            l_oLv.m_iLv = std::max(1, l_jL.value(toms::field::g_pszLv, 1));
            l_oLv.m_iPoints = std::max(1, l_jL.value(toms::field::g_pszPoints, 3));
            if (l_jL.contains(toms::field::g_pszStats) && l_jL[toms::field::g_pszStats].is_object())
                for (auto l_oS = l_jL[toms::field::g_pszStats].begin(); l_oS != l_jL[toms::field::g_pszStats].end(); ++l_oS)
                    if (l_oS.value().is_number_integer()) l_oLv.m_mapStats[l_oS.key()] = l_oS.value().get<int>();
            l_oW.m_vLevels.push_back(l_oLv);
        }
        std::stable_sort(l_oW.m_vLevels.begin(), l_oW.m_vLevels.end(), [](const sWeaponLevel& l_oA, const sWeaponLevel& l_oB) { return l_oA.m_iLv < l_oB.m_iLv; });
    }
    if (l_jJ.contains(toms::field::g_pszLevelExp) && l_jJ[toms::field::g_pszLevelExp].is_object()) {
        l_oW.m_iLevelExpFirst = std::max(1, l_jJ[toms::field::g_pszLevelExp].value(toms::field::g_pszFirst, l_oW.m_iLevelExpFirst));
        l_oW.m_fLevelExpScale = std::max(1.0f, l_jJ[toms::field::g_pszLevelExp].value(toms::field::g_pszScale, l_oW.m_fLevelExpScale));
        for (const auto& l_jN : l_jJ[toms::field::g_pszLevelExp].value(toms::field::g_pszMore, nlohmann::json::array()))
            if (l_jN.is_number_integer()) l_oW.m_vLevelExpMore.push_back(std::max(1, l_jN.get<int>()));
    }
    l_oW.m_bTurnBack = l_jJ.value(toms::field::g_pszTurnBack, l_oW.m_bTurnBack);
    l_oW.m_iSweepMs = std::max(200, l_jJ.value(toms::field::g_pszSweepMs, l_oW.m_iSweepMs));
    l_oW.m_iMaxSweeps = std::max(1, l_jJ.value(toms::field::g_pszMaxSweeps, l_oW.m_iMaxSweeps));
    l_oW.m_fQuicken = std::clamp(l_jJ.value(toms::field::g_pszQuicken, l_oW.m_fQuicken), 0.5f, 1.0f);
    l_oW.m_iChargeMs = std::max(1, l_jJ.value(toms::field::g_pszChargeMs, l_oW.m_iChargeMs));
    l_oW.m_fChargeSpeedUp = std::max(0.0f, l_jJ.value(toms::field::g_pszChargeSpeedUp, l_oW.m_fChargeSpeedUp));
    l_oW.m_fChargeDamage = std::max(0.0f, l_jJ.value(toms::field::g_pszChargeDamage, l_oW.m_fChargeDamage));
    l_oW.m_fHitWindow = std::clamp(l_jJ.value(toms::field::g_pszHitWindow, l_oW.m_fHitWindow), 0.01f, 0.25f);
    l_oW.m_iHitWindowMs = std::clamp(l_jJ.value(toms::field::g_pszHitWindowMs, l_oW.m_iHitWindowMs), 0, 1000);
    l_oW.m_iLateMs = std::clamp(l_jJ.value(toms::field::g_pszLateMs, l_oW.m_iLateMs), 0, 500);
    if (l_jJ.contains(toms::field::g_pszFx) && l_jJ[toms::field::g_pszFx].is_array()) {
        for (const auto& l_jF : l_jJ[toms::field::g_pszFx]) {
            if (!l_jF.is_object()) continue;
            sWeaponFx l_oFx;
            l_oFx.m_iLv = std::max(1, l_jF.value(toms::field::g_pszLv, 1));
            l_oFx.m_strRelease = l_jF.value(toms::field::g_pszRelease, std::string());
            l_oFx.m_strHit = l_jF.value(toms::field::g_pszHit, std::string());
            l_oW.m_vFx.push_back(l_oFx);
        }
        std::stable_sort(l_oW.m_vFx.begin(), l_oW.m_vFx.end(), [](const sWeaponFx& l_oA, const sWeaponFx& l_oB) { return l_oA.m_iLv < l_oB.m_iLv; });
    }
    if (l_jJ.contains(toms::field::g_pszResults) && l_jJ[toms::field::g_pszResults].is_array()) {
        for (const auto& l_jR : l_jJ[toms::field::g_pszResults]) {
            if (!l_jR.is_object()) continue;
            sWeaponResult l_oX;
            const nlohmann::json l_jH = l_jR.value(toms::field::g_pszHits, nlohmann::json(0));
            l_oX.m_iHits = l_jH.is_string() ? (l_jH.get<std::string>() == "all" ? -1 : 0) : std::max(0, l_jH.get<int>());   // name-ok
            l_oX.m_strName = l_jR.value(toms::field::g_pszName, std::string());
            l_oX.m_fDamage = std::max(0.0f, l_jR.value(toms::field::g_pszDamage, 1.0f));
            l_oX.m_strFx = l_jR.value(toms::field::g_pszFx, std::string());
            l_oX.m_strAnim = l_jR.value(toms::field::g_pszAnim, std::string());
            l_oX.m_strSound = l_jR.value(toms::field::g_pszSound, std::string());
            l_oX.m_strMove = l_jR.value(toms::field::g_pszMove, std::string());
            l_oX.m_iStunMs = std::max(0, l_jR.value(toms::field::g_pszStunMs, 0));
            l_oX.m_iPushMs = std::max(0, l_jR.value(toms::field::g_pszPushMs, 0));
            l_oX.m_fBreakAdd = std::max(0.0f, l_jR.value(toms::field::g_pszBreakAdd, 0.0f));
            l_oW.m_vResults.push_back(l_oX);
        }
    }
    l_oW.m_strPace = l_jJ.value(toms::field::g_pszPace, std::string());
    l_oW.m_strPlay = l_jJ.value(toms::field::g_pszPlay, std::string("track"));
    l_oW.m_strAround = l_jJ.value(toms::field::g_pszAround, std::string("hero"));
    l_oW.m_strKind = l_jJ.value(toms::field::g_pszWeaponKind, l_oW.m_strKind);
    l_oW.m_strApproach = l_jJ.value(toms::field::g_pszApproach, l_oW.m_strApproach);
    l_oW.m_strUltimate = l_jJ.value(toms::field::g_pszUltimate, std::string());
    l_oW.m_bComboKeep = l_jJ.value(toms::field::g_pszComboKeep, false);
    if (l_jJ.contains(toms::field::g_pszComboTiers) && l_jJ[toms::field::g_pszComboTiers].is_array()) {
        for (const auto& l_jE : l_jJ[toms::field::g_pszComboTiers]) {
            if (!l_jE.is_object()) continue;
            sComboTier l_oT;
            l_oT.m_iFrom = std::max(1, l_jE.value(toms::field::g_pszFrom, 1));
            l_oT.m_strClip = l_jE.value(toms::field::g_pszClip, std::string());
            l_oT.m_strFx = l_jE.value(toms::field::g_pszFx, std::string());
            l_oT.m_strFeel = l_jE.value(toms::field::g_pszFeel, std::string());
            l_oW.m_vComboTiers.push_back(l_oT);
        }
        std::sort(l_oW.m_vComboTiers.begin(), l_oW.m_vComboTiers.end(), [](const sComboTier& l_oA, const sComboTier& l_oB) { return l_oA.m_iFrom < l_oB.m_iFrom; });
    }
    if (l_jJ.contains(toms::field::g_pszSwipeCues) && l_jJ[toms::field::g_pszSwipeCues].is_array()) {
        for (const auto& l_jE : l_jJ[toms::field::g_pszSwipeCues]) {
            if (!l_jE.is_object()) continue;
            sWeaponPlay::sSwipeCues l_oC;
            l_oC.m_iLv = std::max(1, l_jE.value(toms::field::g_pszLv, 1));
            if (l_jE.contains(toms::field::g_pszCues) && l_jE[toms::field::g_pszCues].is_array())
                for (const auto& l_jS : l_jE[toms::field::g_pszCues]) if (l_jS.is_string()) l_oC.m_vCues.push_back(l_jS.get<std::string>());
            l_oW.m_vSwipeCues.push_back(l_oC);
        }
        std::sort(l_oW.m_vSwipeCues.begin(), l_oW.m_vSwipeCues.end(), [](const auto& l_oA, const auto& l_oB) { return l_oA.m_iLv < l_oB.m_iLv; });
    }
    l_oW.m_bChainMemory = l_jJ.value(toms::field::g_pszChainMemory, false);
    if (l_jJ.contains(toms::field::g_pszCueDamage) && l_jJ[toms::field::g_pszCueDamage].is_object())
        for (auto l_oIt = l_jJ[toms::field::g_pszCueDamage].begin(); l_oIt != l_jJ[toms::field::g_pszCueDamage].end(); ++l_oIt)
            if (l_oIt.value().is_number()) l_oW.m_mapCueDamage[l_oIt.key()] = std::max(0.0f, l_oIt.value().get<float>());
    if (l_jJ.contains(toms::field::g_pszAimGrow) && l_jJ[toms::field::g_pszAimGrow].is_array()) {   // the long bow (26 §2)
        for (const auto& l_jE : l_jJ[toms::field::g_pszAimGrow]) {
            if (!l_jE.is_object() || !l_jE.contains(toms::field::g_pszLv)) continue;
            l_oW.m_vAimGrow.push_back({std::max(1, l_jE.value(toms::field::g_pszLv, 1)), std::max(0.0f, l_jE.value(toms::field::g_pszPerSec, 0.0f))});
        }
        std::sort(l_oW.m_vAimGrow.begin(), l_oW.m_vAimGrow.end(), [](const auto& l_oA, const auto& l_oB) { return l_oA.m_iLv < l_oB.m_iLv; });
    }
    if (l_jJ.contains(toms::field::g_pszRecall) && l_jJ[toms::field::g_pszRecall].is_array()) {
        for (const auto& l_jE : l_jJ[toms::field::g_pszRecall]) {
            if (!l_jE.is_object()) continue;
            sWeaponPlay::sRecall l_oR;
            l_oR.m_iLv = std::max(1, l_jE.value(toms::field::g_pszLv, 1));
            if (l_jE.contains(toms::field::g_pszShowMs)) l_oR.m_iShowMs = std::max(100, l_jE.value(toms::field::g_pszShowMs, 500));
            if (l_jE.contains(toms::field::g_pszAnswerMs)) l_oR.m_iAnswerMs = std::max(200, l_jE.value(toms::field::g_pszAnswerMs, 1000));
            if (l_jE.contains(toms::field::g_pszPerCueMs)) l_oR.m_iPerCueMs = std::max(0, l_jE.value(toms::field::g_pszPerCueMs, 0));
            if (l_jE.contains(toms::field::g_pszReverse)) l_oR.m_fReverse = std::clamp(l_jE.value(toms::field::g_pszReverse, 0.0f), 0.0f, 1.0f);
            l_oW.m_vRecall.push_back(l_oR);
        }
        std::sort(l_oW.m_vRecall.begin(), l_oW.m_vRecall.end(), [](const auto& l_oA, const auto& l_oB) { return l_oA.m_iLv < l_oB.m_iLv; });
    }
    return l_oW;
}

const sWeaponResult* f_WeaponResultFor(const sWeaponPlay& l_oW, int l_iHits, int l_iPoints, bool l_bFailed) {
    if (l_bFailed) l_iHits = 0;
    const sWeaponResult* l_pBest = nullptr;
    int l_iBestNeed = -1;
    for (const sWeaponResult& l_oR : l_oW.m_vResults) {
        const int l_iNeed = l_oR.m_iHits < 0 ? std::max(1, l_iPoints) : l_oR.m_iHits;   // "all": every point
        if (l_iHits >= l_iNeed && l_iNeed > l_iBestNeed) { l_pBest = &l_oR; l_iBestNeed = l_iNeed; }
    }
    return l_pBest;
}

const sWeaponFx* f_WeaponFxEntry(const sWeaponPlay& l_oW, int l_iWeaponLevel) {
    const sWeaponFx* l_pBest = nullptr;
    for (const sWeaponFx& l_oF : l_oW.m_vFx)
        if (l_oF.m_iLv <= l_iWeaponLevel) l_pBest = &l_oF;
    return l_pBest ? l_pBest : (l_oW.m_vFx.empty() ? nullptr : &l_oW.m_vFx.front());
}

const sWeaponLevel& f_WeaponLevelEntry(const sWeaponPlay& l_oW, int l_iWeaponLevel) {
    static const sWeaponLevel l_oBuiltIn;
    const sWeaponLevel* l_pBest = nullptr;
    for (const sWeaponLevel& l_oL : l_oW.m_vLevels)
        if (l_oL.m_iLv <= l_iWeaponLevel) l_pBest = &l_oL;
    return l_pBest ? *l_pBest : (l_oW.m_vLevels.empty() ? l_oBuiltIn : l_oW.m_vLevels.front());
}

int f_WeaponMaxLevel(const sWeaponPlay& l_oW) { return l_oW.m_vLevels.empty() ? 1 : std::max(1, l_oW.m_vLevels.back().m_iLv); }

int f_ExpToNextLevel(const sWeaponPlay& l_oW, int l_iWeaponLevel) {
    if (l_iWeaponLevel < 1 || l_iWeaponLevel >= f_WeaponMaxLevel(l_oW)) return 0;
    const int l_iMore = l_iWeaponLevel - (f_WeaponMaxLevel(l_oW) - (int)l_oW.m_vLevelExpMore.size());   // doubling has to stop somewhere: these say their own
    if (l_iMore >= 0) return l_oW.m_vLevelExpMore[(size_t)l_iMore];
    return std::max(1, (int)std::lround((float)l_oW.m_iLevelExpFirst * std::pow(l_oW.m_fLevelExpScale, (float)(l_iWeaponLevel - 1))));
}

int f_WeaponLevelFromExp(const sWeaponPlay& l_oW, int l_iExp) {
    int l_iLv = 1;
    for (int l_iNeed = f_ExpToNextLevel(l_oW, l_iLv); l_iNeed > 0 && l_iExp >= l_iNeed; l_iNeed = f_ExpToNextLevel(l_oW, l_iLv)) {
        l_iExp -= l_iNeed;
        l_iLv++;
    }
    return l_iLv;
}

int f_WeaponExpForLevel(const sWeaponPlay& l_oW, int l_iWeaponLevel) {
    int l_iAll = 0;
    for (int l_iLv = 1; l_iLv < l_iWeaponLevel; l_iLv++) l_iAll += f_ExpToNextLevel(l_oW, l_iLv);
    return l_iAll;
}

sWeaponPlayTable f_LoadWeaponPlay(const std::string& l_strPath) {
    sWeaponPlayTable l_oT;
    const nlohmann::json l_jJ = f_ReadJsonFileSafe(l_strPath);
    if (!l_jJ.is_object()) return l_oT;
    for (auto l_oIt = l_jJ.begin(); l_oIt != l_jJ.end(); ++l_oIt) {
        if (l_oIt.key().empty() || l_oIt.key()[0] == '_' || !l_oIt.value().is_object()) continue;   // "_comment"
        l_oT.m_mapWeapons[l_oIt.key()] = f_WeaponPlayFromJson(l_oIt.key(), l_oIt.value());
    }
    return l_oT;
}

const sWeaponPlay& sWeaponPlayTable::f_Get(const std::string& l_strWeaponId) const {
    static const sWeaponPlay l_oBuiltIn = [] { sWeaponPlay l_oW; l_oW.m_strId = "builtin"; return l_oW; }();
    auto l_itIt = m_mapWeapons.find(l_strWeaponId);
    if (l_itIt != m_mapWeapons.end()) return l_itIt->second;
    l_itIt = m_mapWeapons.find("default");
    return l_itIt != m_mapWeapons.end() ? l_itIt->second : l_oBuiltIn;
}

int f_MissBackPoints(const sWeaponPlay& l_oW, int l_iWeaponLevel) {
    int l_iBack = -1;   // no rule reaches this level: back to the start
    for (const sMissBackRule& l_oR : l_oW.m_vMissBack)
        if (l_oR.m_iLv <= l_iWeaponLevel) l_iBack = l_oR.m_iBack;
    return l_iBack;
}

int f_StepAfterMiss(const sWeaponPlay& l_oW, int l_iWeaponLevel, int l_iStep) {
    const int l_iBack = f_MissBackPoints(l_oW, l_iWeaponLevel);
    if (l_iBack < 0) return 0;
    return std::max(0, l_iStep - l_iBack);
}

} // namespace toms
