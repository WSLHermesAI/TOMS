// auto_pilot_result.cpp -- the run's result.json, part of cAutoPilot (auto_pilot.h; docs/gameplay/34 §3).
#include "auto_pilot.h"

#include "field_keys.h"   // toms::field

#include <json.hpp>

#include <string>

namespace toms {

// The hero's status as a record: the numbers, the gear worn, what is carried (by id, with counts; the door keys too)
static nlohmann::json f_HeroJson(const sAutoHero& l_oH) {
    nlohmann::json l_jItems = nlohmann::json::object();
    for (const std::string& l_strId : l_oH.m_vInv) l_jItems[l_strId] = l_jItems.value(l_strId, 0) + 1;
    return {{field::g_pszLv, l_oH.m_iLv}, {field::g_pszExp, l_oH.m_iExp}, {field::g_pszHp, l_oH.m_iHp}, {field::g_pszMaxhp, l_oH.m_iMaxHp},
            {field::g_pszMp, l_oH.m_iMp}, {field::g_pszMaxmp, l_oH.m_iMaxMp}, {field::g_pszAtk, l_oH.m_iAtk}, {field::g_pszDef, l_oH.m_iDef},
            {field::g_pszGold, l_oH.m_iGold}, {field::g_pszCrystals, l_oH.m_iCrystals}, {field::g_pszWeapon, l_oH.m_strWeapon},
            {field::g_pszArmor, l_oH.m_strArmor}, {field::g_pszTalent, l_oH.m_strTalent}, {field::g_pszItems, l_jItems}};
}

// a side's attacks by kind: {"normal", "special", "magic"}
static nlohmann::json f_KindsJson(int l_iNormal, int l_iSpecial, int l_iMagic) {
    return {{field::g_pszNormal, l_iNormal}, {field::g_pszSpecial, l_iSpecial}, {field::g_pszMagic, l_iMagic}};
}

nlohmann::json cAutoPilot::f_ResultJson() const {
    nlohmann::json l_jFloors = nlohmann::json::array(), l_jFights = nlohmann::json::array();
    int l_iFights = 0, l_iAttacks = 0, l_iAttacksOk = 0, l_iAnswers = 0, l_iAnswersOk = 0, l_iHpLost = 0, l_iFightMs = 0;
    int l_vKinds[6] = {0, 0, 0, 0, 0, 0};   // the hero's normal, special, magic; the monsters' the same
    for (const sFloorRecord& l_oR : m_vFloors)
        l_jFloors.push_back({{field::g_pszFloor, l_oR.m_strId}, {field::g_pszN, l_oR.m_iN}, {field::g_pszStart, l_oR.m_iEnterMs}, {field::g_pszMs, l_oR.m_iMs},
                             {field::g_pszFights, l_oR.m_iFights}, {field::g_pszExp, l_oR.m_iExp}, {field::g_pszGold, l_oR.m_iGold},
                             {field::g_pszLvStart, l_oR.m_iLvStart}, {field::g_pszLvEnd, l_oR.m_iLvEnd}, {field::g_pszHpLost, l_oR.m_iHpLost},
                             {field::g_pszSteps, l_oR.m_iSteps}, {field::g_pszItemsUsed, l_oR.m_iItems}, {field::g_pszDeaths, l_oR.m_iDeaths},
                             {field::g_pszHeroIn, f_HeroJson(l_oR.m_oHeroIn)}, {field::g_pszHeroOut, f_HeroJson(l_oR.m_oHeroOut)}});
    for (const sFightRecord& l_oF : m_vFights) {
        l_iFights++;
        l_iAttacks += l_oF.m_iAttacks; l_iAttacksOk += l_oF.m_iAttacksOk; l_iAnswers += l_oF.m_iAnswers; l_iAnswersOk += l_oF.m_iAnswersOk;
        l_iHpLost += std::max(0, l_oF.m_iHpBefore - l_oF.m_iHpLow);
        l_iFightMs += l_oF.m_iMs;
        l_vKinds[0] += l_oF.m_iHeroNormal; l_vKinds[1] += l_oF.m_iHeroSpecial; l_vKinds[2] += l_oF.m_iHeroMagic;
        l_vKinds[3] += l_oF.m_iFoeNormal; l_vKinds[4] += l_oF.m_iFoeSpecial; l_vKinds[5] += l_oF.m_iFoeMagic;
        l_jFights.push_back({{field::g_pszFloor, l_oF.m_strFloor}, {field::g_pszMonsters, l_oF.m_strFoes}, {field::g_pszStart, l_oF.m_iStartMs},
                             {field::g_pszMs, l_oF.m_iMs}, {field::g_pszLv, l_oF.m_iLv}, {field::g_pszHpLost, std::max(0, l_oF.m_iHpBefore - l_oF.m_iHpLow)},
                             {field::g_pszHp, l_oF.m_iHpAfter}, {field::g_pszExp, l_oF.m_iExp}, {field::g_pszAttacks, l_oF.m_iAttacks},
                             {field::g_pszHits, l_oF.m_iAttacksOk}, {field::g_pszAnswers, l_oF.m_iAnswers}, {field::g_pszAnswersOk, l_oF.m_iAnswersOk},
                             {field::g_pszWon, l_oF.m_bWon}, {field::g_pszHero, f_KindsJson(l_oF.m_iHeroNormal, l_oF.m_iHeroSpecial, l_oF.m_iHeroMagic)},
                             {field::g_pszFoes, f_KindsJson(l_oF.m_iFoeNormal, l_oF.m_iFoeSpecial, l_oF.m_iFoeMagic)}});
        if (l_oF.m_bChallenge) l_jFights.back()[field::g_pszChallenge] = true;
    }
    nlohmann::json l_jChal = nlohmann::json::array();
    for (const sChallengeRecord& l_oR : m_vChallenges)
        l_jChal.push_back({{field::g_pszKind, l_oR.m_strKind}, {field::g_pszId, l_oR.m_strId}, {field::g_pszFloor, l_oR.m_strFloor},
                           {field::g_pszX, l_oR.m_iX}, {field::g_pszY, l_oR.m_iY}, {field::g_pszStart, l_oR.m_iMs}, {field::g_pszLv, l_oR.m_iLv},
                           {field::g_pszHp, l_oR.m_iHp}, {field::g_pszHpLost, l_oR.m_iLoss}, {field::g_pszOutcome, l_oR.m_strOutcome}});
    const sAutoHero& l_oH = m_oLastHero;
    nlohmann::json l_jR = {{field::g_pszStop, m_strStop}, {field::g_pszGameMs, m_iGameMs}, {field::g_pszMaxFloor, m_iMaxFloorN},
                           {field::g_pszFloor, m_strFloor}, {field::g_pszLv, l_oH.m_iLv}, {field::g_pszAtk, l_oH.m_iAtk}, {field::g_pszDef, l_oH.m_iDef},
                           {field::g_pszHp, l_oH.m_iHp}, {field::g_pszMaxhp, l_oH.m_iMaxHp}, {field::g_pszGold, l_oH.m_iGold},
                           {field::g_pszFights, l_iFights}, {field::g_pszMs, l_iFightMs}, {field::g_pszDeaths, m_iDeaths},
                           {field::g_pszAttacks, l_iAttacks}, {field::g_pszHits, l_iAttacksOk}, {field::g_pszAnswers, l_iAnswers},
                           {field::g_pszAnswersOk, l_iAnswersOk}, {field::g_pszHpLost, l_iHpLost}, {field::g_pszItemsUsed, m_iItemsUsed},
                           {field::g_pszSteps, m_iSteps}, {field::g_pszRetries, m_iTries}, {field::g_pszReason, m_strStop.rfind("no way on", 0) == 0 ? m_strStuckWhy : std::string()}};
    l_jR[field::g_pszHeroOut] = f_HeroJson(l_oH);   // the hero at the stop
    l_jR[field::g_pszHero] = f_KindsJson(l_vKinds[0], l_vKinds[1], l_vKinds[2]);   // every fight's attacks by kind, added up
    l_jR[field::g_pszFoes] = f_KindsJson(l_vKinds[3], l_vKinds[4], l_vKinds[5]);
    return {{field::g_pszParams, f_AutoProfileToJson(m_oP)}, {field::g_pszResult, l_jR}, {field::g_pszFloors, l_jFloors}, {field::g_pszFights, l_jFights},
            {field::g_pszChallenges, l_jChal}};
}

}  // namespace toms
