// auto_pilot_test.cpp -- auto-play's mind without the game (auto_pilot.h; docs/gameplay/34 §3): the floor's costs, a key
// then the stairs, the tries at no way on (12 -> 20 -> 50, then a stop; Q188, Q189), a fight's commands on their rising
// edges, the expected loss, the settings to JSON and back, and the panel's comparison (auto_panel.h). Exits 0 on success.
#include "auto_panel.h"
#include "auto_pilot.h"
#include "field_keys.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

namespace {
toms::sAutoFloor f_Floor(int l_iW, int l_iH) {
    toms::sAutoFloor l_oF;
    l_oF.m_strId = "F01"; l_oF.m_iN = 1; l_oF.m_iW = l_iW; l_oF.m_iH = l_iH;
    l_oF.m_vWall.assign((size_t)(l_iW * l_iH), 0);
    return l_oF;
}
toms::sAutoThing f_Thing(toms::eAutoThing l_eK, int l_iX, int l_iY, const std::string& l_strId) {
    toms::sAutoThing l_oT;
    l_oT.m_eKind = l_eK; l_oT.m_iX = l_iX; l_oT.m_iY = l_iY; l_oT.m_strId = l_strId;
    return l_oT;
}
}  // namespace

int main() {
    {   // the costs: a wall cuts the corridor
        toms::sAutoFloor l_oF = f_Floor(5, 1);
        l_oF.m_vWall[2] = 1;
        toms::sAutoHero l_oH;
        const std::vector<int> l_vC = toms::cAutoPilot::f_Costs(l_oF, l_oH, {}, nullptr);
        CHECK(l_vC[0] == 0 && l_vC[1] == 1, "next to the hero: 1 step");
        CHECK(l_vC[3] == -1 && l_vC[4] == -1, "past the wall: not reached");
        l_oF.m_vWall[2] = 0;
        l_oF.m_vThings.push_back(f_Thing(toms::eAutoThing::Monster, 2, 0, "slime"));
        CHECK(toms::cAutoPilot::f_Costs(l_oF, l_oH, {}, nullptr)[4] == -1, "a monster is not walked through");
    }
    {   // a key first, then the stairs up; Enter on the stairs' confirm
        toms::sAutoProfile l_oP;
        l_oP.m_strName = "test"; l_oP.m_iThinkMs = 0; l_oP.m_iStepMs = 10; l_oP.m_fLoot = 1.0f;
        toms::cAutoPilot l_oA;
        l_oA.f_Start(l_oP);
        toms::sAutoView l_oV;
        l_oV.m_oFloor = f_Floor(7, 3);
        l_oV.m_oFloor.m_vThings.push_back(f_Thing(toms::eAutoThing::Key, 3, 2, "key_yellow"));
        l_oV.m_oFloor.m_vThings.push_back(f_Thing(toms::eAutoThing::StairsUp, 6, 1, "F02"));
        l_oV.m_oHero.m_iX = 0; l_oV.m_oHero.m_iY = 1; l_oV.m_oHero.m_iHp = l_oV.m_oHero.m_iMaxHp = 100;
        bool l_bKey = false, l_bStairs = false;
        for (int l_i = 0; l_i < 400 && !l_bStairs; l_i++) {
            const toms::sAutoCmd l_oC = l_oA.f_Step(l_oV, 16);
            if (l_oC.m_eKind != toms::eAutoCmd::Step) continue;
            const int l_iNx = l_oV.m_oHero.m_iX + l_oC.m_iDx, l_iNy = l_oV.m_oHero.m_iY + l_oC.m_iDy;
            if (l_iNx == 6 && l_iNy == 1) { l_bStairs = true; break; }   // bumped the stairs
            l_oV.m_oHero.m_iX = l_iNx; l_oV.m_oHero.m_iY = l_iNy;
            if (l_iNx == 3 && l_iNy == 2) {   // picked up
                l_bKey = true;
                l_oV.m_oFloor.m_vThings.erase(l_oV.m_oFloor.m_vThings.begin());
                l_oV.m_oHero.m_vInv.push_back("key_yellow");
            }
        }
        CHECK(l_bKey, "it took the key");
        CHECK(l_bStairs, "it went to the stairs up");
        l_oV.m_eScreen = toms::eAutoScreen::StairsConfirm;
        l_oV.m_bStairsUp = true;
        toms::sAutoCmd l_oC;
        for (int l_i = 0; l_i < 5 && l_oC.m_eKind == toms::eAutoCmd::None; l_i++) l_oC = l_oA.f_Step(l_oV, 16);
        CHECK(l_oC.m_eKind == toms::eAutoCmd::Confirm, "Enter on the stairs up");
    }
    {   // challenges (docs/gameplay/34 §8): one too strong and a challenge event are left (and written); the stairs taken
        toms::sAutoProfile l_oP;
        l_oP.m_strName = "test"; l_oP.m_iThinkMs = 0; l_oP.m_iStepMs = 10; l_oP.m_fDetour = 1.0f;
        toms::cAutoPilot l_oA;
        l_oA.f_Start(l_oP);
        toms::sAutoView l_oV;
        l_oV.m_oFloor = f_Floor(7, 3);
        toms::sAutoThing l_oBig = f_Thing(toms::eAutoThing::Monster, 3, 0, "dragon");
        l_oBig.m_bChallenge = true; l_oBig.m_iHp = 5000; l_oBig.m_iAtk = 400; l_oBig.m_iDef = 300;
        l_oV.m_oFloor.m_vThings.push_back(l_oBig);
        toms::sAutoThing l_oEv = f_Thing(toms::eAutoThing::Event, 2, 2, "ev_trial");
        l_oEv.m_bChallenge = true;
        l_oV.m_oFloor.m_vThings.push_back(l_oEv);
        l_oV.m_oFloor.m_vThings.push_back(f_Thing(toms::eAutoThing::StairsUp, 6, 1, "F02"));
        l_oV.m_oHero.m_iX = 0; l_oV.m_oHero.m_iY = 1; l_oV.m_oHero.m_iHp = l_oV.m_oHero.m_iMaxHp = 100;
        l_oV.m_oHero.m_iAtk = 20; l_oV.m_oHero.m_iDef = 10;
        bool l_bStairs = false, l_bTouched = false;
        for (int l_i = 0; l_i < 400 && !l_bStairs; l_i++) {
            const toms::sAutoCmd l_oC = l_oA.f_Step(l_oV, 16);
            if (l_oC.m_eKind != toms::eAutoCmd::Step) continue;
            const int l_iNx = l_oV.m_oHero.m_iX + l_oC.m_iDx, l_iNy = l_oV.m_oHero.m_iY + l_oC.m_iDy;
            if (l_iNx == 6 && l_iNy == 1) { l_bStairs = true; break; }
            if ((l_iNx == 3 && l_iNy == 0) || (l_iNx == 2 && l_iNy == 2)) l_bTouched = true;
            l_oV.m_oHero.m_iX = l_iNx; l_oV.m_oHero.m_iY = l_iNy;
        }
        CHECK(l_bStairs && !l_bTouched, "it went on to the stairs, leaving the challenges alone");
        const nlohmann::json l_jR = l_oA.f_ResultJson();
        const nlohmann::json l_jC = l_jR.value(toms::field::g_pszChallenges, nlohmann::json::array());
        int l_iMon = 0, l_iEv = 0;
        for (const auto& l_j : l_jC) {
            if (l_j.value(toms::field::g_pszOutcome, std::string()) != toms::auto_challenge::g_pszSkipped) continue;
            if (l_j.value(toms::field::g_pszKind, std::string()) == toms::auto_challenge::g_pszMonster) l_iMon++;
            if (l_j.value(toms::field::g_pszKind, std::string()) == toms::auto_challenge::g_pszEvent) l_iEv++;
        }
        CHECK(l_iMon == 1 && l_iEv == 1, "each challenge written once as skipped: got " + l_jC.dump());
    }
    {   // no way on: 12, then 20, then 50, then it stops with why (Q189)
        toms::sAutoProfile l_oP;
        l_oP.m_iThinkMs = 10;
        toms::cAutoPilot l_oA;
        l_oA.f_Start(l_oP);
        toms::sAutoView l_oV;
        l_oV.m_oFloor = f_Floor(3, 1);
        l_oV.m_oFloor.m_vThings.push_back(f_Thing(toms::eAutoThing::Door, 1, 0, "key_red"));   // no key for it
        l_oV.m_oFloor.m_vThings.push_back(f_Thing(toms::eAutoThing::StairsUp, 2, 0, "F02"));
        l_oV.m_oHero.m_iHp = l_oV.m_oHero.m_iMaxHp = 100;
        std::vector<int> l_vLimits{l_oA.f_DetourLimit()};
        for (int l_i = 0; l_i < 5000 && l_oA.f_Running(); l_i++) {
            l_oA.f_Step(l_oV, 16);
            if (l_vLimits.empty() || l_vLimits.back() != l_oA.f_DetourLimit()) l_vLimits.push_back(l_oA.f_DetourLimit());
        }
        CHECK(!l_oA.f_Running(), "it stopped");
        CHECK(l_oA.f_StopReason().find("no way on") != std::string::npos && l_oA.f_StopReason().find("key_red") != std::string::npos, "why: the door needs key_red (" + l_oA.f_StopReason() + ")");
        CHECK(l_vLimits == std::vector<int>({12, 20, 50}), "the detour limit: 12, 20, 50");
        CHECK(l_oA.f_ResultJson()[toms::field::g_pszResult].value(toms::field::g_pszRetries, 0) == 11, "11 tries: 1 at 12, 5 at 20, 5 at 50");
    }
    {   // a fight: the attack after its reaction, the beat answered once
        toms::sAutoProfile l_oP;
        l_oP.m_iThinkMs = 100; l_oP.m_iPlayMs = 0; l_oP.m_fSuccess = 1.0f;
        toms::cAutoPilot l_oA;
        l_oA.f_Start(l_oP);
        toms::sAutoView l_oV;
        l_oV.m_eScreen = toms::eAutoScreen::Battle;
        l_oV.m_oFloor.m_strId = "F01";
        l_oV.m_oHero.m_iAtk = 12; l_oV.m_oHero.m_strWeapon = "bow"; l_oV.m_oHero.m_vInv = {"potion_red", "potion_red"};
        l_oV.m_oBattle.m_bCanAttack = true;
        l_oV.m_oBattle.m_vFoes = {"slime"};
        int l_iAttackAt = -1;
        for (int l_i = 0; l_i < 20 && l_iAttackAt < 0; l_i++)
            if (l_oA.f_Step(l_oV, 20).m_eKind == toms::eAutoCmd::Attack) l_iAttackAt = l_i;
        CHECK(l_iAttackAt == 0, "the play is there and takes no time (playMs 0): played at once");
        l_oV.m_oBattle.m_bCanAttack = false;
        {   // the command menu (docs/gameplay/41; Q196, Q197): after its reaction, one command, by what it sees
            using toms::eAutoBattleDo;
            auto l_fnPick = [&]() {
                int l_iAt = 0;
                toms::sAutoCmd l_oP;
                l_oA.f_Step(l_oV, 20);
                l_oV.m_oBattle.m_bChoosing = true;
                for (; l_iAt < 20 && l_oP.m_eKind != toms::eAutoCmd::Command; l_iAt++) l_oP = l_oA.f_Step(l_oV, 20);
                CHECK(l_oP.m_eKind == toms::eAutoCmd::Command && l_iAt >= 5, "a command, after its reaction (100 ms)");
                l_oV.m_oBattle.m_bChoosing = false;
                return l_oP;
            };
            l_oV.m_oBattle.m_iHeroHp = l_oV.m_oBattle.m_iHeroMaxHp = 100;
            l_oV.m_oBattle.m_mapHeal = {{"potion_red", 40}, {"potion_blue", 80}};
            l_oV.m_oBattle.m_iHitDamage = 10;
            l_oV.m_oBattle.m_vSpells = {{"thunder_1", 1, 30, false}};
            CHECK(l_fnPick().m_eDo == eAutoBattleDo::Attack, "healthy, no weakness, no gauge: Attack");
            l_oV.m_oBattle.m_vSpells.push_back({"light_1", 2, 20, true});
            const toms::sAutoCmd l_oSpell = l_fnPick();
            CHECK(l_oSpell.m_eDo == eAutoBattleDo::Spell && l_oSpell.m_strItem == "light_1" && l_oSpell.m_iArg == 2, "a weakness: that spell, on that monster");
            l_oV.m_oBattle.m_iHitDamage = 25;
            CHECK(l_fnPick().m_eDo == eAutoBattleDo::Attack, "...not when an attack does more");
            l_oV.m_oBattle.m_bUltimateReady = true;
            CHECK(l_fnPick().m_eDo == eAutoBattleDo::Ultimate, "a full gauge: the ultimate");
            l_oV.m_oBattle.m_iHeroHp = 30;
            const toms::sAutoCmd l_oDrink = l_fnPick();
            CHECK(l_oDrink.m_eDo == eAutoBattleDo::Item && l_oDrink.m_strItem == "potion_blue", "low: the potion that covers the need");
            l_oV.m_oBattle.m_mapHeal.clear(); l_oV.m_oBattle.m_bUltimateReady = false;
            CHECK(l_fnPick().m_strItem == "thunder_1", "low, no potion: its strongest spell");
            l_oA.f_MutableProfile().m_bSpells = false;
            CHECK(l_fnPick().m_eDo == eAutoBattleDo::Attack, "spells switched off: Attack");
            l_oV.m_oBattle.m_bCanDefend = true; l_oV.m_oBattle.m_iFoeHit = 30; l_oV.m_oBattle.m_iFoesHp = 200;
            CHECK(l_fnPick().m_eDo == eAutoBattleDo::Attack, "defendAt 0: it never defends");
            l_oA.f_MutableProfile().m_fDefendAt = 0.25f;
            CHECK(l_fnPick().m_eDo == eAutoBattleDo::Defend, "a hit of 30 % of his HP coming: Defend");
            l_oV.m_oBattle.m_bCanDefend = false;
            CHECK(l_fnPick().m_eDo == eAutoBattleDo::Attack, "the guard still lasts: Attack under it");
            l_oV.m_oBattle.m_bCanDefend = true; l_oV.m_oBattle.m_iFoesHp = 20;
            CHECK(l_fnPick().m_eDo == eAutoBattleDo::Attack, "it falls in an attack or two: no guard");
            l_oV.m_oBattle.m_iHeroHp = 100;
        }
        l_oV.m_oBattle.m_bMomentAnswer = true;
        const toms::sAutoCmd l_oC1 = l_oA.f_Step(l_oV, 20), l_oC2 = l_oA.f_Step(l_oV, 20);
        CHECK(l_oC1.m_eKind == toms::eAutoCmd::Answer && l_oC1.m_bOk, "the beat: answered, right at success 1");
        CHECK(l_oC2.m_eKind != toms::eAutoCmd::Answer, "...once");
        l_oV.m_oBattle.m_bMomentAnswer = false;
        l_oV.m_oBattle.m_iHeroNormal = 3; l_oV.m_oBattle.m_iHeroSpecial = 1; l_oV.m_oBattle.m_iHeroMagic = 2;   // as the battle counted them
        l_oV.m_oBattle.m_iFoeNormal = 4; l_oV.m_oBattle.m_iFoeSpecial = 1;
        l_oA.f_Step(l_oV, 20);
        l_oV.m_eScreen = toms::eAutoScreen::Victory;
        l_oV.m_bWon = true;
        l_oA.f_Step(l_oV, 20);
        CHECK(l_oA.f_Fights() == 1 && l_oA.f_ResultJson()[toms::field::g_pszFights][0].value(toms::field::g_pszWon, false), "the fight recorded as won");
        {
            const nlohmann::json l_jFi = l_oA.f_ResultJson()[toms::field::g_pszFights][0];
            CHECK(l_jFi[toms::field::g_pszHero].value(toms::field::g_pszNormal, 0) == 3 && l_jFi[toms::field::g_pszHero].value(toms::field::g_pszSpecial, 0) == 1 &&
                  l_jFi[toms::field::g_pszHero].value(toms::field::g_pszMagic, 0) == 2, "the fight keeps the hero's attacks by kind (3 normal, 1 special, 2 magic)");
            CHECK(l_jFi[toms::field::g_pszFoes].value(toms::field::g_pszNormal, 0) == 4 && l_jFi[toms::field::g_pszFoes].value(toms::field::g_pszSpecial, 0) == 1,
                  "...and the monsters' (4 normal, 1 special)");
        }
        l_oV.m_oHero.m_iAtk = 15;   // stronger by the end of the floor
        l_oV.m_eScreen = toms::eAutoScreen::None; l_oV.m_bWon = false;
        l_oA.f_Step(l_oV, 20);
        const nlohmann::json l_jFl = l_oA.f_ResultJson()[toms::field::g_pszFloors][0];
        CHECK(l_jFl[toms::field::g_pszHeroIn].value(toms::field::g_pszAtk, 0) == 12 && l_jFl[toms::field::g_pszHeroOut].value(toms::field::g_pszAtk, 0) == 15,
              "the floor keeps the hero's status on entering (ATK 12) and on leaving (ATK 15)");
        CHECK(l_jFl[toms::field::g_pszHeroOut][toms::field::g_pszItems].value("potion_red", 0) == 2 && l_jFl[toms::field::g_pszHeroOut].value(toms::field::g_pszWeapon, std::string()) == "bow",
              "...with what it carries (by count) and its weapon");
    }
    {   // the expected loss: stronger monsters, worse play cost more
        toms::sAutoHero l_oH;
        l_oH.m_iAtk = 40; l_oH.m_iDef = 20; l_oH.m_iHp = l_oH.m_iMaxHp = 200;
        toms::sAutoThing l_oWeak = f_Thing(toms::eAutoThing::Monster, 0, 0, "a"), l_oStrong = l_oWeak;
        l_oWeak.m_iHp = 30; l_oWeak.m_iAtk = 30; l_oWeak.m_iDef = 4;
        l_oStrong.m_iHp = 300; l_oStrong.m_iAtk = 90; l_oStrong.m_iDef = 10;
        CHECK(toms::cAutoPilot::f_ExpectedLoss(l_oH, l_oWeak, 0.7f) < toms::cAutoPilot::f_ExpectedLoss(l_oH, l_oStrong, 0.7f), "a stronger monster costs more");
        CHECK(toms::cAutoPilot::f_ExpectedLoss(l_oH, l_oStrong, 1.0f) < toms::cAutoPilot::f_ExpectedLoss(l_oH, l_oStrong, 0.5f), "worse play costs more");
    }
    {   // the settings to JSON and back; the success by floor
        toms::sAutoProfile l_oP;
        l_oP.m_strName = "ramp"; l_oP.m_fSuccess = 0.5f; l_oP.m_vSuccessRamp = {{8, 0.6f}, {16, 0.7f}}; l_oP.m_vDetourSteps = {10, 30};
        const toms::sAutoProfile l_oBack = toms::f_AutoProfileFromJson(toms::f_AutoProfileToJson(l_oP));
        CHECK(l_oBack.m_strName == "ramp" && l_oBack.m_vSuccessRamp.size() == 2 && l_oBack.m_vDetourSteps == std::vector<int>({10, 30}), "the settings come back");
        CHECK(toms::f_AutoSuccessAt(l_oBack, 3) == 0.5f && toms::f_AutoSuccessAt(l_oBack, 8) == 0.6f && toms::f_AutoSuccessAt(l_oBack, 20) == 0.7f, "the success by floor");
    }
    {   // the target and the chest keys come back too; the Here tab's speeds run x0.25 .. x32
        toms::sAutoProfile l_oP;
        l_oP.m_strUntil = "chest.opened.chest_f05"; l_oP.m_bChestKeys = true;
        const toms::sAutoProfile l_oBack = toms::f_AutoProfileFromJson(toms::f_AutoProfileToJson(l_oP));
        CHECK(l_oBack.m_strUntil == "chest.opened.chest_f05" && l_oBack.m_bChestKeys, "until and chestKeys come back");
        const std::vector<float>& l_vS = toms::cAutoPanel::f_Speeds();
        CHECK(!l_vS.empty() && l_vS.front() == 0.25f && l_vS.back() == 32.0f, "speeds x0.25 .. x32");
    }
    {   // a revealed chest: opened (bumped) when a key of its own is held; passed by without one; the target stops the run
        auto l_fnRun = [&](bool l_bKey) {
            toms::sAutoProfile l_oP;
            l_oP.m_strName = "chest"; l_oP.m_iThinkMs = 0; l_oP.m_iStepMs = 10; l_oP.m_strUntil = "chest.opened.c1";
            toms::cAutoPilot l_oA;
            l_oA.f_Start(l_oP);
            toms::sAutoView l_oV;
            l_oV.m_oFloor = f_Floor(7, 3);
            toms::sAutoThing l_oC = f_Thing(toms::eAutoThing::Chest, 3, 0, "c1");
            l_oC.m_vKeys = {"chest_key_bronze"};
            l_oV.m_oFloor.m_vThings.push_back(l_oC);
            l_oV.m_oFloor.m_vThings.push_back(f_Thing(toms::eAutoThing::StairsUp, 6, 2, "F02"));
            l_oV.m_oHero.m_iX = 0; l_oV.m_oHero.m_iY = 2; l_oV.m_oHero.m_iHp = l_oV.m_oHero.m_iMaxHp = 100;
            if (l_bKey) l_oV.m_oHero.m_vInv.push_back("chest_key_bronze");
            std::string l_strBumped;
            for (int l_i = 0; l_i < 400 && l_strBumped.empty(); l_i++) {
                const toms::sAutoCmd l_oCmd = l_oA.f_Step(l_oV, 16);
                if (l_oCmd.m_eKind != toms::eAutoCmd::Step) continue;
                const int l_iNx = l_oV.m_oHero.m_iX + l_oCmd.m_iDx, l_iNy = l_oV.m_oHero.m_iY + l_oCmd.m_iDy;
                CHECK(!(l_iNx == 3 && l_iNy == 0) || l_bKey, "no key: the chest is not bumped");
                if (l_iNx == 3 && l_iNy == 0) l_strBumped = "chest";
                else if (l_iNx == 6 && l_iNy == 2) l_strBumped = "stairs";
                else { l_oV.m_oHero.m_iX = l_iNx; l_oV.m_oHero.m_iY = l_iNy; }
            }
            if (l_strBumped == "chest") {   // the game opens it, sets the flag: the run stops, done
                l_oV.m_oFloor.m_vThings.erase(l_oV.m_oFloor.m_vThings.begin());
                l_oV.m_bTargetMet = true;
                l_oA.f_Step(l_oV, 16);
                CHECK(!l_oA.f_Running() && l_oA.f_StopReason().find("target reached") != std::string::npos, "the target stops the run");
            }
            return l_strBumped;
        };
        CHECK(l_fnRun(true) == "chest", "with its key: the chest is opened first");
        CHECK(l_fnRun(false) == "stairs", "without a key: on to the stairs");
    }
    {   // the panel's comparison: a line for each setting and result
        toms::sAutoRunRow l_oA, l_oB;
        l_oA.m_bFinished = l_oB.m_bFinished = true;
        l_oA.m_jParams = {{toms::field::g_pszName, "a"}, {toms::field::g_pszSuccess, 0.5}};
        l_oB.m_jParams = {{toms::field::g_pszName, "b"}, {toms::field::g_pszSuccess, 0.9}};
        l_oA.m_jResult = {{toms::field::g_pszGameMs, 3600000}, {toms::field::g_pszMaxFloor, 12}};
        l_oB.m_jResult = {{toms::field::g_pszGameMs, 1800000}, {toms::field::g_pszMaxFloor, 12}};
        const auto l_vL = toms::cAutoPanel::f_CompareLines({&l_oA, &l_oB});
        bool l_bSuccess = false, l_bTime = false, l_bFloor = false;
        for (const auto& [l_strLabel, l_vV] : l_vL) {
            if (l_strLabel == std::string("set: ") + toms::field::g_pszSuccess) l_bSuccess = l_vV == std::vector<std::string>({"0.50", "0.90"});
            if (l_strLabel == "game time") l_bTime = l_vV == std::vector<std::string>({"1:00:00", "0:30:00"});
            if (l_strLabel == "highest floor") l_bFloor = l_vV[0] == l_vV[1];
        }
        CHECK(l_bSuccess && l_bTime && l_bFloor, "the comparison's lines");
    }
    {   // a run with no result: running, never started, or stopped (the owner, 2026-12-14)
        namespace fs = std::filesystem;
        const fs::path l_oRoot = fs::temp_directory_path() / "toms_auto_panel_rows";   // name-ok (the test's own folder)
        std::error_code l_oEc;
        fs::remove_all(l_oRoot, l_oEc);
        auto l_fnRun = [&](const char* l_pszName, bool l_bRecord, bool l_bOld) {
            const fs::path l_oDir = l_oRoot / l_pszName;
            fs::create_directories(l_oDir, l_oEc);
            std::vector<fs::path> l_vFiles = {l_oDir / "profile.json"};   // name-ok (auto_launch.cpp's files)
            if (l_bRecord) l_vFiles.push_back(l_oDir / "run.sqlite");   // name-ok
            for (const fs::path& l_oF : l_vFiles) {
                std::ofstream(l_oF) << "{}";
                if (l_bOld) fs::last_write_time(l_oF, fs::file_time_type::clock::now() - std::chrono::minutes(10), l_oEc);
            }
            return toms::cAutoPanel::f_ReadRun(l_oDir.string());
        };
        const toms::sAutoRunRow l_oNever = l_fnRun("never", false, true), l_oDied = l_fnRun("died", true, true), l_oNow = l_fnRun("now", true, false);
        CHECK(toms::cAutoPanel::f_State(l_oNever, false) == toms::eAutoRunState::NotStarted, "no record, quiet: did not start");
        CHECK(toms::cAutoPanel::f_State(l_oDied, false) == toms::eAutoRunState::Stopped, "a record, quiet: stopped");
        CHECK(toms::cAutoPanel::f_State(l_oNow, false) == toms::eAutoRunState::Running, "a record just written: running");
        CHECK(toms::cAutoPanel::f_State(l_oNever, true) == toms::eAutoRunState::Running, "one of ours not ended: running");
        toms::sAutoRunRow l_oDone = l_oDied;
        l_oDone.m_bFinished = true;
        CHECK(toms::cAutoPanel::f_State(l_oDone, true) == toms::eAutoRunState::Done, "a result: done");
        // a result written so far (each game minute) has no stop: the run is not done
        auto l_fnResult = [&](const char* l_pszName, const char* l_pszStop) {
            l_fnRun(l_pszName, true, true);
            const fs::path l_oF = l_oRoot / l_pszName / "result.json";   // name-ok (cGame::f_AutoWriteResult's file)
            std::ofstream(l_oF) << nlohmann::json{{"result", {{"stop", l_pszStop}, {"maxFloor", 4}}}}.dump();
            fs::last_write_time(l_oF, fs::file_time_type::clock::now() - std::chrono::minutes(10), l_oEc);
            return toms::cAutoPanel::f_State(toms::cAutoPanel::f_ReadRun((l_oRoot / l_pszName).string()), false);
        };
        CHECK(l_fnResult("cut", "") == toms::eAutoRunState::Stopped, "a result with no stop, quiet: stopped, not done");
        CHECK(l_fnResult("whole", "dead") == toms::eAutoRunState::Done, "a result with its stop: done");
        fs::remove_all(l_oRoot, l_oEc);
    }
    if (g_iFail == 0) std::printf("auto_pilot_test: all passed\n");
    return g_iFail == 0 ? 0 : 1;
}
