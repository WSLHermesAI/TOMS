// auto_pilot_walk.cpp -- where auto-play goes next on a floor, part of cAutoPilot (auto_pilot.h; docs/gameplay/34 §3).
#include "auto_pilot_parts.h"

#include "field_keys.h"   // toms::field
#include "game_names.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace toms {

sAutoCmd cAutoPilot::f_Walk(const sAutoView& l_oV) {
    sAutoFloor l_oF = l_oV.m_oFloor;
    const sAutoHero& l_oH = l_oV.m_oHero;
    sFloorMemory& l_oMem = f_Mem();
    const int l_iHere = l_oF.m_iW > 0 ? l_oH.m_iY * l_oF.m_iW + l_oH.m_iX : -1;
    if (l_iHere >= 0 && l_oMem.m_setWalked.insert(l_iHere).second) m_iProgressMs = m_iGameMs;
    // a step that did nothing (the game refused it), three times in a row: that tile is blocked from now on
    if (m_iStepFrom >= 0) {
        m_iNoMove = l_iHere == m_iStepFrom ? m_iNoMove + 1 : 0;
        if (m_iNoMove >= 3 && m_iStepTo >= 0) {
            l_oMem.m_setBlocked.insert(m_iStepTo);
            f_Line("blocked: a step from (" + std::to_string(m_iStepFrom % l_oF.m_iW) + "," + std::to_string(m_iStepFrom / l_oF.m_iW) + ") into (" +
                   std::to_string(m_iStepTo % l_oF.m_iW) + "," + std::to_string(m_iStepTo / l_oF.m_iW) + ") does nothing");
            m_iNoMove = 0;
            m_vPath.clear();
        }
        m_iStepFrom = -1;
    }
    for (int l_iT : l_oMem.m_setBlocked) if (l_iT >= 0 && l_iT < (int)l_oF.m_vWall.size()) l_oF.m_vWall[(size_t)l_iT] = 1;
    m_oLastFloor = l_oV.m_oFloor;
    // a route under way: the next step at the walking pace
    if (!m_vPath.empty()) {
        if (m_iThinkLeftMs > 0) return {};
        const auto l_oS = m_vPath.front();
        m_vPath.erase(m_vPath.begin());
        m_iThinkLeftMs = m_oP.m_iStepMs;
        m_iSteps++;
        if (!m_vFloors.empty()) m_vFloors.back().m_iSteps++;
        sAutoCmd l_oC;
        l_oC.m_eKind = eAutoCmd::Step;
        l_oC.m_iDx = l_oS.first; l_oC.m_iDy = l_oS.second;
        m_iStepFrom = l_iHere;
        m_iStepTo = l_iHere + l_oS.second * l_oF.m_iW + l_oS.first;
        // the last step onto a tile that is something: remember it was done (an event stepped on, an NPC talked to)
        if (m_vPath.empty() && m_iGoalTile >= 0 && l_oF.m_iW > 0) {
            for (const sAutoThing& l_oT : l_oF.m_vThings)
                if (f_Covers(l_oT, m_iGoalTile % l_oF.m_iW, m_iGoalTile / l_oF.m_iW)) {
                    if (l_oT.m_eKind == eAutoThing::Event) l_oMem.m_setSeenEvents.insert(m_iGoalTile);
                    if (l_oT.m_eKind == eAutoThing::Npc || l_oT.m_eKind == eAutoThing::Cage) l_oMem.m_setTalked.insert(m_iGoalTile);
                    if (l_oT.m_eKind == eAutoThing::Gate || l_oT.m_eKind == eAutoThing::Chest) l_oMem.m_setDoneGates.insert(m_iGoalTile);
                }
        }
        return l_oC;
    }
    if (m_iThinkLeftMs > 0) return {};
    m_iThinkLeftMs = m_oP.m_iThinkMs;
    const bool l_bItems = m_oP.m_strItemUse != item_use::g_pszNever;
    // items first: a gem at once; a potion when low
    if (l_bItems && !l_oH.m_vStatItems.empty()) {
        m_iItemsUsed++;
        if (!m_vFloors.empty()) m_vFloors.back().m_iItems++;
        f_Line("use " + l_oH.m_vStatItems.front());
        sAutoCmd l_oC; l_oC.m_eKind = eAutoCmd::UseItem; l_oC.m_strItem = l_oH.m_vStatItems.front();
        return l_oC;
    }
    auto l_fnPotion = [&](int l_iNeed) -> std::string {   // the potion that fits the need best (the smallest that covers it, else the biggest)
        std::string l_strBest;
        int l_iBest = 0;
        for (const auto& [l_strId, l_iHeal] : l_oH.m_mapHeal) {
            const bool l_bCovers = l_iHeal >= l_iNeed, l_bBestCovers = l_iBest >= l_iNeed;
            if (l_strBest.empty() || (l_bCovers && (!l_bBestCovers || l_iHeal < l_iBest)) || (!l_bCovers && !l_bBestCovers && l_iHeal > l_iBest)) { l_strBest = l_strId; l_iBest = l_iHeal; }
        }
        return l_strBest;
    };
    if (l_bItems && l_oH.m_iHp < (int)(m_oP.m_fHpBelow * (float)l_oH.m_iMaxHp) && !l_oH.m_mapHeal.empty()) {
        const std::string l_strP = l_fnPotion(l_oH.m_iMaxHp - l_oH.m_iHp);
        m_iItemsUsed++;
        if (!m_vFloors.empty()) m_vFloors.back().m_iItems++;
        f_Line("drink " + l_strP + " (HP " + std::to_string(l_oH.m_iHp) + "/" + std::to_string(l_oH.m_iMaxHp) + ")");
        sAutoCmd l_oC; l_oC.m_eKind = eAutoCmd::UseItem; l_oC.m_strItem = l_strP;
        return l_oC;
    }
    // the floor's costs from the hero
    std::vector<int> l_vPrev;
    const std::vector<int> l_vCost = f_Costs(l_oF, l_oH, l_oMem.m_setSeenEvents, &l_vPrev);
    if (l_vCost.empty()) return {};
    const int l_iW = l_oF.m_iW;
    const int l_iLimit = f_DetourLimit();
    const float l_fP = f_Success();
    const bool l_bRetry = m_iTries > 0;
    auto l_fnCount = [&](const std::string& l_strId) { return (int)std::count(l_oH.m_vInv.begin(), l_oH.m_vInv.end(), l_strId); };
    struct sCand { int m_iCost = 0; int m_iApproach = -1; int m_iTarget = -1; int m_iThing = -1; };
    // a thing's nearest way in: its own tile when it is walked onto, else a tile beside it, then the bump
    auto l_fnApproach = [&](int l_iThing) -> sCand {
        const sAutoThing& l_oT = l_oF.m_vThings[(size_t)l_iThing];
        sCand l_oC;
        l_oC.m_iThing = l_iThing;
        l_oC.m_iCost = -1;
        if (!f_Blocks(l_oT.m_eKind)) {
            const int l_iT = l_oT.m_iY * l_iW + l_oT.m_iX;
            if (l_iT >= 0 && l_iT < (int)l_vCost.size() && l_vCost[(size_t)l_iT] >= 0) { l_oC.m_iCost = l_vCost[(size_t)l_iT]; l_oC.m_iApproach = l_oC.m_iTarget = l_iT; }
            return l_oC;
        }
        static const int l_arrDx[4] = {1, -1, 0, 0}, l_arrDy[4] = {0, 0, 1, -1};
        for (int l_iY = l_oT.m_iY; l_iY < l_oT.m_iY + l_oT.m_iH; l_iY++)
            for (int l_iX = l_oT.m_iX; l_iX < l_oT.m_iX + l_oT.m_iW; l_iX++)
                for (int l_iD = 0; l_iD < 4; l_iD++) {
                    const int l_iNx = l_iX + l_arrDx[l_iD], l_iNy = l_iY + l_arrDy[l_iD];
                    if (l_iNx < 0 || l_iNy < 0 || l_iNx >= l_iW || l_iNy >= l_oF.m_iH || f_Covers(l_oT, l_iNx, l_iNy)) continue;
                    const int l_iN = l_iNy * l_iW + l_iNx;
                    if (l_vCost[(size_t)l_iN] < 0) continue;
                    if (l_oC.m_iCost < 0 || l_vCost[(size_t)l_iN] + 1 < l_oC.m_iCost) {
                        l_oC.m_iCost = l_vCost[(size_t)l_iN] + 1;
                        l_oC.m_iApproach = l_iN;
                        l_oC.m_iTarget = l_iY * l_iW + l_iX;
                    }
                }
        return l_oC;
    };
    auto l_fnRoll = [&](int l_iTile, float l_fChance) {   // once a floor: it goes for it, or not
        auto l_it = l_oMem.m_mapRoll.find(l_iTile);
        if (l_it == l_oMem.m_mapRoll.end()) l_it = l_oMem.m_mapRoll.emplace(l_iTile, f_Roll(l_fChance)).first;
        return l_it->second || l_bRetry;
    };
    std::vector<sCand> l_vWant, l_vMust;
    sCand l_oUp, l_oDown;
    l_oUp.m_iCost = l_oDown.m_iCost = -1;   // none yet
    std::vector<std::string> l_vWhy;
    int l_iLeft = 0;
    for (int l_i = 0; l_i < (int)l_oF.m_vThings.size(); l_i++) {
        const sAutoThing& l_oT = l_oF.m_vThings[(size_t)l_i];
        const int l_iTile = l_oT.m_iY * l_iW + l_oT.m_iX;
        if (l_oMem.m_setBlocked.count(l_iTile)) continue;   // the game refuses it
        const sCand l_oC = l_fnApproach(l_i);
        switch (l_oT.m_eKind) {
            case eAutoThing::StairsUp:
                if (l_oT.m_bLocked) { l_vWhy.push_back("the stairs up are locked"); break; }
                if (l_oC.m_iCost >= 0 && (l_oUp.m_iCost < 0 || l_oC.m_iCost < l_oUp.m_iCost)) l_oUp = l_oC;
                break;
            case eAutoThing::StairsDown:
                if (!l_oT.m_bLocked && l_oC.m_iCost >= 0 && (l_oDown.m_iCost < 0 || l_oC.m_iCost < l_oDown.m_iCost)) l_oDown = l_oC;
                break;
            case eAutoThing::Key:
                if (l_oC.m_iCost >= 0) l_vWant.push_back(l_oC);
                break;
            case eAutoThing::Item:
                if (l_oC.m_iCost < 0) break;
                if (l_oC.m_iCost <= l_iLimit && l_fnRoll(l_iTile, m_oP.m_fLoot)) l_vWant.push_back(l_oC); else l_iLeft++;
                break;
            case eAutoThing::Event:
                if (l_oT.m_bChallenge) {   // a challenge event: its cost cannot be told beforehand; left, and written
                    if (l_oC.m_iCost >= 0) f_ChallengeSkipped(l_oT, l_oH, l_iTile, 0);
                    break;
                }
                if (l_oC.m_iCost >= 0 && !l_oMem.m_setSeenEvents.count(l_iTile)) l_vWant.push_back(l_oC);
                break;
            case eAutoThing::Npc: case eAutoThing::Cage:
                if (l_oC.m_iCost >= 0 && !l_oMem.m_setTalked.count(l_iTile)) l_vWant.push_back(l_oC);
                break;
            case eAutoThing::Door: case eAutoThing::Gate: {
                if (l_oC.m_iCost < 0) break;
                const bool l_bKey = l_fnCount(l_oT.m_strId) > 0 || (l_oT.m_eKind == eAutoThing::Gate && m_oP.m_bOpenGates);
                if (!l_bKey) { l_vWhy.push_back((l_oT.m_eKind == eAutoThing::Door ? "a door needs " : "a gate needs ") + l_oT.m_strId); break; }
                if (l_oT.m_eKind == eAutoThing::Gate && l_oMem.m_setDoneGates.count(l_iTile) && !m_oP.m_bOpenGates) break;
                // keys are few: a door only when it must be opened (no way on without it), or with a spare key of its colour
                const bool l_bSpare = l_oT.m_eKind == eAutoThing::Door && l_fnCount(l_oT.m_strId) > 1;
                if (l_bSpare && l_oC.m_iCost <= l_iLimit && l_fnRoll(l_iTile, m_oP.m_fLoot)) l_vWant.push_back(l_oC);
                else { l_vMust.push_back(l_oC); if (l_bSpare) l_iLeft++; }
                break;
            }
            case eAutoThing::Chest: {   // a revealed chest: opened when it holds one of its keys (a key is spent on it)
                if (l_oC.m_iCost < 0 || l_oMem.m_setDoneGates.count(l_iTile)) break;
                const bool l_bKey = std::any_of(l_oT.m_vKeys.begin(), l_oT.m_vKeys.end(), [&](const std::string& l_strK) { return l_fnCount(l_strK) > 0; });
                if (l_bKey) l_vWant.push_back(l_oC); else l_vWhy.push_back("a chest needs a key (" + l_oT.m_strId + ")");
                break;
            }
            case eAutoThing::Monster: {
                if (l_oC.m_iCost < 0) break;
                const float l_fLoss = f_ExpectedLoss(l_oH, l_oT, l_fP);
                const float l_fRoom = (float)l_oH.m_iHp * (m_iTries > m_oP.m_iRetries ? 1.0f : 0.8f);   // later tries: a closer fight
                const bool l_bSafe = l_fLoss < l_fRoom;
                if (l_oT.m_bChallenge) {   // never needed: fought only when safe and within the detour, else left (and written)
                    if (!l_bSafe || l_fLoss >= (float)l_oH.m_iHp) { f_ChallengeSkipped(l_oT, l_oH, l_iTile, (int)l_fLoss); break; }
                    if (l_oC.m_iCost <= l_iLimit && l_fnRoll(l_iTile, m_oP.m_fDetour)) l_vWant.push_back(l_oC);
                    break;
                }
                if (!l_bSafe) {
                    // a potion first, when it would make the fight safe
                    if (l_bItems && !l_oH.m_mapHeal.empty() && l_oH.m_iHp < l_oH.m_iMaxHp && l_fLoss < (float)l_oH.m_iMaxHp * 0.8f && l_oC.m_iCost <= l_iLimit &&
                        m_oP.m_strItemUse == item_use::g_pszAlways) {
                        const std::string l_strP = l_fnPotion(l_oH.m_iMaxHp - l_oH.m_iHp);
                        m_iItemsUsed++;
                        if (!m_vFloors.empty()) m_vFloors.back().m_iItems++;
                        f_Line("drink " + l_strP + " before " + l_oT.m_strId);
                        sAutoCmd l_oCmd; l_oCmd.m_eKind = eAutoCmd::UseItem; l_oCmd.m_strItem = l_strP;
                        return l_oCmd;
                    }
                    char l_pszW[160];
                    std::snprintf(l_pszW, sizeof l_pszW, "%s too strong (about %.0f HP lost, HP %d)", l_oT.m_strId.c_str(), l_fLoss, l_oH.m_iHp);
                    l_vWhy.push_back(l_pszW);
                    break;
                }
                if (l_oC.m_iCost <= l_iLimit && l_fnRoll(l_iTile, m_oP.m_fDetour)) l_vWant.push_back(l_oC); else { l_vMust.push_back(l_oC); l_iLeft++; }
                break;
            }
        }
    }
    auto l_fnByCost = [](const sCand& l_oA, const sCand& l_oB) { return l_oA.m_iCost < l_oB.m_iCost; };
    sCand l_oGo;
    std::string l_strGoal;
    m_bGoingUp = m_bGoingDown = false;
    // a floor below with something left that going back can change: a larger limit than when it was counted, or talks and
    // events cleared since (else two floors send it to and fro: one "left" what the same limit can never reach)
    auto l_fnLeftBelow = [&] {
        for (const auto& [l_strId, l_oM] : m_mapMem)
            if (l_oM.m_iN < m_iFloorN && l_oM.m_iLeft > 0 && (l_oM.m_bRedo || l_oM.m_iLeftAt < l_iLimit)) return true;
        return false;
    };
    bool l_bLeftBelow = l_fnLeftBelow();
    if (!l_vWant.empty()) {
        l_oGo = *std::min_element(l_vWant.begin(), l_vWant.end(), l_fnByCost);
    } else if (m_bBacktrack && l_oDown.m_iCost >= 0 && l_bLeftBelow) {   // going back: on down while floors below have some left
        l_oGo = l_oDown;
        m_bGoingDown = true;
        l_oMem.m_iLeft = l_iLeft; l_oMem.m_iLeftAt = l_iLimit; l_oMem.m_bRedo = false;
    } else if (l_oUp.m_iCost >= 0) {
        l_oGo = l_oUp;
        m_bGoingUp = true;
        l_oMem.m_iLeft = l_iLeft; l_oMem.m_iLeftAt = l_iLimit; l_oMem.m_bRedo = false;
    } else if (!l_vMust.empty()) {   // no stairs: what it skipped must be done now (a monster in the way, a door)
        l_oGo = *std::min_element(l_vMust.begin(), l_vMust.end(), l_fnByCost);
    } else {
        // no way on: try again with a larger limit, also back down to what it left (Q188, Q189)
        m_iTries++;
        const int l_iMaxTries = m_oP.m_iRetries * (int)std::max<size_t>(1, m_oP.m_vDetourSteps.size() - 1);
        std::string l_strWhy;
        for (const std::string& l_strW : l_vWhy) if (l_strWhy.find(l_strW) == std::string::npos) l_strWhy += (l_strWhy.empty() ? "" : "; ") + l_strW;
        if (l_strWhy.empty()) l_strWhy = "nothing left to reach";
        m_strStuckWhy = l_strWhy;
        if (m_iTries > l_iMaxTries) { f_Finish("no way on from " + m_strFloor + ": " + l_strWhy); return {}; }
        // talk again, step on the events again: a talk may need saying more than once, an event may wait for something
        // done since (every floor; those floors have something left now)
        for (auto& [l_strId, l_oM] : m_mapMem) {
            l_oM.m_iLeft += (int)(l_oM.m_setTalked.size() + l_oM.m_setSeenEvents.size());
            l_oM.m_setTalked.clear();
            l_oM.m_setSeenEvents.clear();
            l_oM.m_bRedo = true;
        }
        l_bLeftBelow = l_fnLeftBelow();
        if (l_oDown.m_iCost >= 0 && l_bLeftBelow) {
            l_oGo = l_oDown;
            m_bGoingDown = m_bBacktrack = true;
            l_oMem.m_iLeft = 0;
            f_Line("no way on (" + l_strWhy + "): back down, detour " + std::to_string(f_DetourLimit()) + " (try " + std::to_string(m_iTries) + ")");
        } else {
            m_strGoal = "no way on (try " + std::to_string(m_iTries) + "): " + l_strWhy;
            return {};
        }
    }
    // its route: back from the way in to the hero, then the bump onto the thing itself
    std::vector<int> l_vTiles;
    for (int l_iT = l_oGo.m_iApproach; l_iT >= 0 && l_iT != l_oH.m_iY * l_iW + l_oH.m_iX; l_iT = l_vPrev[(size_t)l_iT]) l_vTiles.push_back(l_iT);
    std::reverse(l_vTiles.begin(), l_vTiles.end());
    if (l_oGo.m_iTarget != l_oGo.m_iApproach) l_vTiles.push_back(l_oGo.m_iTarget);
    int l_iX = l_oH.m_iX, l_iY = l_oH.m_iY;
    m_vPath.clear();
    for (int l_iT : l_vTiles) {
        const int l_iNx = l_iT % l_iW, l_iNy = l_iT / l_iW;
        if (std::abs(l_iNx - l_iX) + std::abs(l_iNy - l_iY) != 1) { m_vPath.clear(); break; }
        m_vPath.push_back({l_iNx - l_iX, l_iNy - l_iY});
        l_iX = l_iNx; l_iY = l_iNy;
    }
    m_iGoalTile = l_oGo.m_iTarget;
    m_strGoalChallenge.clear();
    if (l_oGo.m_iThing >= 0 && l_oF.m_vThings[(size_t)l_oGo.m_iThing].m_bChallenge) m_strGoalChallenge = l_oF.m_vThings[(size_t)l_oGo.m_iThing].m_strId;
    if (l_oGo.m_iThing >= 0) {
        const sAutoThing& l_oT = l_oF.m_vThings[(size_t)l_oGo.m_iThing];
        static const char* const l_arrKind[] = {"monster", "item", "key", "NPC", "event", "gate", "cage", "stairs up", "stairs down", "door", "chest"};   // name-ok (log text; eAutoThing's order)
        const std::string l_strGoal = std::string(l_arrKind[(int)l_oT.m_eKind]) + " " + l_oT.m_strId + " (" + std::to_string(l_oGo.m_iCost) + " steps)";
        if (l_strGoal != m_strGoal) f_Line("go: " + l_strGoal);
        m_strGoal = l_strGoal;
    }
    m_iThinkLeftMs = 0;   // the first step at once
    if (m_vPath.empty()) {   // already there (it stands on it): done with it
        if (l_oGo.m_iThing >= 0) {
            const sAutoThing& l_oT = l_oF.m_vThings[(size_t)l_oGo.m_iThing];
            if (l_oT.m_eKind == eAutoThing::Event) l_oMem.m_setSeenEvents.insert(l_oGo.m_iTarget);
        }
        m_iThinkLeftMs = m_oP.m_iThinkMs;
    }
    return {};
}

}  // namespace toms
