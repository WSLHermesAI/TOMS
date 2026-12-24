// auto_pilot.cpp -- auto-play's mind (auto_pilot.h; docs/gameplay/34 §3): its rules, the run, a fight, a screen. The walk, the
// settings and the result: auto_pilot/.
#include "auto_pilot.h"
#include "auto_pilot/auto_pilot_parts.h"
#include "field_keys.h"   // toms::field
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <queue>

namespace toms {

// ---------------------------------------------------------------- rules
int cAutoPilot::f_Damage(int l_iAtk, int l_iDef) { return std::max(0, l_iAtk / 2 - l_iDef / 4); }

float cAutoPilot::f_ExpectedLoss(const sAutoHero& l_oH, const sAutoThing& l_oM, float l_fSuccess) {
    // the hero's hit: a success hits with all its points, a fail with a third (docs/gameplay/34 §2, model.json missMul)
    const float l_fMul = l_fSuccess + (1.0f - l_fSuccess) * 0.35f;
    const float l_fHit = std::max(0.5f, (float)f_Damage(l_oH.m_iAtk, l_oM.m_iDef) * l_fMul);
    const float l_fAttacks = std::ceil((float)std::max(1, l_oM.m_iHp) / l_fHit);
    const float l_fMs = l_fAttacks * 2400.0f;   // an attack's play and the bar (model.json hero cycleMs)
    const float l_fFoeHits = l_fMs / (float)std::max(500, l_oM.m_iIntervalMs);
    const float l_fTaken = std::max(0.5f, (float)f_Damage(l_oM.m_iAtk, l_oH.m_iDef)) * (l_fSuccess * 0.25f + (1.0f - l_fSuccess));
    return l_fFoeHits * l_fTaken;
}

std::vector<int> cAutoPilot::f_Costs(const sAutoFloor& l_oF, const sAutoHero& l_oH, const std::set<int>& l_setSeenEvents, std::vector<int>* l_pPrev) {
    const int l_iW = l_oF.m_iW, l_iH = l_oF.m_iH, l_iN = l_iW * l_iH;
    std::vector<int> l_vCost((size_t)std::max(0, l_iN), -1);
    if (l_pPrev) l_pPrev->assign((size_t)std::max(0, l_iN), -1);
    if (l_iN <= 0 || l_oH.m_iX < 0 || l_oH.m_iY < 0 || l_oH.m_iX >= l_iW || l_oH.m_iY >= l_iH) return l_vCost;
    std::vector<int> l_vStep((size_t)l_iN, 1);   // what entering a tile costs; 0: never
    for (int l_i = 0; l_i < l_iN; l_i++) if (l_i < (int)l_oF.m_vWall.size() && l_oF.m_vWall[(size_t)l_i]) l_vStep[(size_t)l_i] = 0;
    for (const sAutoThing& l_oT : l_oF.m_vThings)
        for (int l_iY = l_oT.m_iY; l_iY < l_oT.m_iY + l_oT.m_iH; l_iY++)
            for (int l_iX = l_oT.m_iX; l_iX < l_oT.m_iX + l_oT.m_iW; l_iX++) {
                if (l_iX < 0 || l_iY < 0 || l_iX >= l_iW || l_iY >= l_iH) continue;
                const int l_iT = l_iY * l_iW + l_iX;
                if (f_Blocks(l_oT.m_eKind)) l_vStep[(size_t)l_iT] = 0;
                else if (l_oT.m_eKind == eAutoThing::Event && l_setSeenEvents.count(l_iT) && l_vStep[(size_t)l_iT] > 0) l_vStep[(size_t)l_iT] = 4;   // seen: around it if it can
            }
    using tItem = std::pair<int, int>;   // cost, tile
    std::priority_queue<tItem, std::vector<tItem>, std::greater<tItem>> l_oQ;
    const int l_iStart = l_oH.m_iY * l_iW + l_oH.m_iX;
    l_vCost[(size_t)l_iStart] = 0;
    l_oQ.push({0, l_iStart});
    static const int l_arrDx[4] = {1, -1, 0, 0}, l_arrDy[4] = {0, 0, 1, -1};
    while (!l_oQ.empty()) {
        const auto [l_iC, l_iT] = l_oQ.top();
        l_oQ.pop();
        if (l_iC > l_vCost[(size_t)l_iT]) continue;
        const int l_iX = l_iT % l_iW, l_iY = l_iT / l_iW;
        for (int l_iD = 0; l_iD < 4; l_iD++) {
            const int l_iNx = l_iX + l_arrDx[l_iD], l_iNy = l_iY + l_arrDy[l_iD];
            if (l_iNx < 0 || l_iNy < 0 || l_iNx >= l_iW || l_iNy >= l_iH) continue;
            const int l_iNt = l_iNy * l_iW + l_iNx;
            if (l_vStep[(size_t)l_iNt] == 0) continue;
            const int l_iNc = l_iC + l_vStep[(size_t)l_iNt];
            if (l_vCost[(size_t)l_iNt] >= 0 && l_vCost[(size_t)l_iNt] <= l_iNc) continue;
            l_vCost[(size_t)l_iNt] = l_iNc;
            if (l_pPrev) (*l_pPrev)[(size_t)l_iNt] = l_iT;
            l_oQ.push({l_iNc, l_iNt});
        }
    }
    return l_vCost;
}

// ---------------------------------------------------------------- the run
void cAutoPilot::f_Start(const sAutoProfile& l_oP) {
    const sAutoProfile l_oKeep = l_oP;
    *this = cAutoPilot{};
    m_oP = l_oKeep;
    m_oRng.seed(m_oP.m_uSeed);
    m_bRunning = m_bStarted = true;
    f_Line("start: " + (m_oP.m_strName.empty() ? std::string("(no name)") : m_oP.m_strName) + ", success " +
           std::to_string((int)std::lround(m_oP.m_fSuccess * 100.0f)) + " %");
}

void cAutoPilot::f_Stop(const std::string& l_strReason) { if (m_bRunning) f_Finish(l_strReason); }

void cAutoPilot::f_ChallengeSkipped(const sAutoThing& l_oT, const sAutoHero& l_oH, int l_iTile, int l_iLoss) {
    if (!m_setChallengeSeen.insert(m_strFloor + "@" + std::to_string(l_iTile)).second) return;   // once a tile
    sChallengeRecord l_oR;
    l_oR.m_strKind = l_oT.m_eKind == eAutoThing::Event ? auto_challenge::g_pszEvent : auto_challenge::g_pszMonster;
    l_oR.m_strId = l_oT.m_strId; l_oR.m_strFloor = m_strFloor; l_oR.m_iX = l_oT.m_iX; l_oR.m_iY = l_oT.m_iY;
    l_oR.m_iMs = m_iGameMs; l_oR.m_iLv = l_oH.m_iLv; l_oR.m_iHp = l_oH.m_iHp; l_oR.m_iLoss = l_iLoss;
    l_oR.m_strOutcome = auto_challenge::g_pszSkipped;
    m_vChallenges.push_back(l_oR);
    f_Line("challenge " + l_oR.m_strKind + " " + l_oT.m_strId + ": left" + (l_iLoss > 0 ? " (about " + std::to_string(l_iLoss) + " HP lost, HP " + std::to_string(l_oH.m_iHp) + ")" : std::string()));
}

void cAutoPilot::f_Finish(const std::string& l_strReason) {
    m_bRunning = false;
    m_strStop = l_strReason;
    m_vPath.clear();
    m_vProgress.push_back({eAutoProgress::Stop, m_iGameMs, m_strFloor, l_strReason});
    f_LogMap();
    f_Line("stop: " + l_strReason + " (at " + std::to_string(m_oLastHero.m_iX) + "," + std::to_string(m_oLastHero.m_iY) + " on " + f_AutoScreenName(m_eScreen) + (m_strGoal.empty() ? std::string() : ", going for " + m_strGoal) + ")");
}

// The floor as it last saw it, a line a row: # wall, . floor, @ the hero, M monster, i item, k key, e event, n NPC, g gate,
// c cage, d door, C chest, U / D stairs (u / d locked), x a tile the game refused, * the goal
void cAutoPilot::f_LogMap() {
    const sAutoFloor& l_oF = m_oLastFloor;
    if (l_oF.m_iW <= 0 || l_oF.m_iH <= 0) return;
    std::vector<std::string> l_vRows((size_t)l_oF.m_iH, std::string((size_t)l_oF.m_iW, '.'));
    for (int l_i = 0; l_i < (int)l_oF.m_vWall.size(); l_i++) if (l_oF.m_vWall[(size_t)l_i]) l_vRows[(size_t)(l_i / l_oF.m_iW)][(size_t)(l_i % l_oF.m_iW)] = '#';
    static const char l_arrC[] = {'M', 'i', 'k', 'n', 'e', 'g', 'c', 'U', 'D', 'd', 'C'};   // eAutoThing's order
    for (const sAutoThing& l_oT : l_oF.m_vThings)
        for (int l_iY = l_oT.m_iY; l_iY < l_oT.m_iY + l_oT.m_iH && l_iY < l_oF.m_iH; l_iY++)
            for (int l_iX = l_oT.m_iX; l_iX < l_oT.m_iX + l_oT.m_iW && l_iX < l_oF.m_iW; l_iX++) {
                if (l_iX < 0 || l_iY < 0) continue;
                char l_cC = l_arrC[(int)l_oT.m_eKind];
                if (l_oT.m_bLocked) l_cC = (char)std::tolower((unsigned char)l_cC);
                l_vRows[(size_t)l_iY][(size_t)l_iX] = l_cC;
            }
    const auto l_it = m_mapMem.find(l_oF.m_strId);
    if (l_it != m_mapMem.end())
        for (int l_iT : l_it->second.m_setBlocked) if (l_iT >= 0 && l_iT < l_oF.m_iW * l_oF.m_iH) l_vRows[(size_t)(l_iT / l_oF.m_iW)][(size_t)(l_iT % l_oF.m_iW)] = 'x';
    if (m_iGoalTile >= 0 && m_iGoalTile < l_oF.m_iW * l_oF.m_iH) l_vRows[(size_t)(m_iGoalTile / l_oF.m_iW)][(size_t)(m_iGoalTile % l_oF.m_iW)] = '*';
    if (m_oLastHero.m_iY >= 0 && m_oLastHero.m_iY < l_oF.m_iH && m_oLastHero.m_iX >= 0 && m_oLastHero.m_iX < l_oF.m_iW) l_vRows[(size_t)m_oLastHero.m_iY][(size_t)m_oLastHero.m_iX] = '@';
    f_Line("the floor " + l_oF.m_strId + " as it saw it last:");
    for (const std::string& l_strR : l_vRows) m_vLog.push_back("    " + l_strR);
}

int cAutoPilot::f_DetourLimit() const {
    const std::vector<int>& l_vS = m_oP.m_vDetourSteps;
    if (l_vS.empty()) return 12;
    const size_t l_nStage = (size_t)(m_iTries <= 0 ? 0 : 1 + (m_iTries - 1) / std::max(1, m_oP.m_iRetries));
    return l_vS[std::min(l_nStage, l_vS.size() - 1)];
}

bool cAutoPilot::f_Roll(float l_fChance) {
    if (l_fChance >= 1.0f) return true;
    if (l_fChance <= 0.0f) return false;
    std::uniform_real_distribution<float> l_oU(0.0f, 1.0f);
    return l_oU(m_oRng) < l_fChance;
}

float cAutoPilot::f_Success() const { return f_AutoSuccessAt(m_oP, m_iFloorN); }

void cAutoPilot::f_Line(const std::string& l_strText) {
    const int l_iS = m_iGameMs / 1000;
    char l_pszT[32];
    std::snprintf(l_pszT, sizeof l_pszT, "%d:%02d:%02d ", l_iS / 3600, l_iS / 60 % 60, l_iS % 60);
    m_vLog.push_back(std::string(l_pszT) + (m_strFloor.empty() ? std::string() : m_strFloor + " ") + l_strText);
}

sAutoCmd cAutoPilot::f_Step(const sAutoView& l_oV, int l_iDtMs) {
    if (!m_bRunning) return {};
    m_iGameMs += std::max(0, l_iDtMs);
    f_Record(l_oV, l_iDtMs);
    if (!m_bRunning) return {};
    if (m_iGameMs > m_oP.m_iMaxMinutes * 60000) { f_Finish("time limit (" + std::to_string(m_oP.m_iMaxMinutes) + " min of game time)"); return {}; }
    if (l_oV.m_bTop) { f_Finish("the top: the story's last floor cleared"); return {}; }
    if (l_oV.m_bTargetMet && !m_oP.m_strUntil.empty()) { f_Finish("target reached: " + m_oP.m_strUntil); return {}; }
    if (m_iGameMs - m_iProgressMs > 10 * 60000) { f_Finish("stuck: nothing new for 10 minutes of game time"); return {}; }
    if (l_oV.m_eScreen != m_eScreen) {
        if (l_oV.m_eScreen != eAutoScreen::None && l_oV.m_eScreen != eAutoScreen::Battle && l_oV.m_eScreen != eAutoScreen::Victory)
            f_Line(std::string("screen: ") + f_AutoScreenName(l_oV.m_eScreen));
        m_eScreen = l_oV.m_eScreen; m_iScreenMs = 0; m_iThinkLeftMs = m_oP.m_iThinkMs;
    }
    else m_iScreenMs += l_iDtMs;
    m_iThinkLeftMs -= l_iDtMs;
    m_iAttackLeftMs -= l_iDtMs;
    m_iPickLeftMs -= l_iDtMs;
    if (l_oV.m_eScreen == eAutoScreen::None) return f_Walk(l_oV);
    m_vPath.clear();
    if (l_oV.m_eScreen == eAutoScreen::Battle) return f_Fight(l_oV);
    return f_Screen(l_oV);
}

// ---- records: floors and fights, as the view changes
void cAutoPilot::f_Record(const sAutoView& l_oV, int l_iDtMs) {
    const sAutoHero& l_oH = l_oV.m_oHero;
    if (!l_oV.m_oFloor.m_strId.empty() && l_oV.m_oFloor.m_strId != m_strFloor) {   // a new floor (or back to one)
        if (!m_vFloors.empty()) m_vFloors.back().m_iLvEnd = l_oH.m_iLv;
        const bool l_bDown = l_oV.m_oFloor.m_iN < m_iFloorN;
        m_strFloor = l_oV.m_oFloor.m_strId;
        m_iFloorN = l_oV.m_oFloor.m_iN;
        m_vPath.clear();
        m_bGoingUp = m_bGoingDown = false;
        sFloorRecord l_oR;
        l_oR.m_strId = m_strFloor; l_oR.m_iN = m_iFloorN; l_oR.m_iEnterMs = m_iGameMs; l_oR.m_iLvStart = l_oR.m_iLvEnd = l_oH.m_iLv;
        l_oR.m_oHeroIn = l_oR.m_oHeroOut = l_oH;
        m_vFloors.push_back(l_oR);
        if (!f_Mem().m_bVisited) m_iProgressMs = m_iGameMs;   // a floor never seen before (going back and forth is not progress)
        m_vProgress.push_back({eAutoProgress::Floor, m_iGameMs, m_strFloor, std::string(), l_oH.m_iLv, l_oH.m_iHp, l_oH.m_iMaxHp});
        f_Line(std::string(l_bDown ? "down to" : "enter") + " (Lv " + std::to_string(l_oH.m_iLv) + ", HP " + std::to_string(l_oH.m_iHp) + "/" + std::to_string(l_oH.m_iMaxHp) + ")");
        f_Mem().m_bVisited = true;
        f_Mem().m_iN = m_iFloorN;
        if (m_iFloorN > m_iMaxFloorN) { m_iMaxFloorN = m_iFloorN; m_iTries = 0; }   // higher than ever: the tries begin again
        if (m_iFloorN >= m_iMaxFloorN) m_bBacktrack = false;   // back where it was stuck (or higher): no longer going back
        if (!m_oP.m_strStopAt.empty() && m_strFloor == m_oP.m_strStopAt) { f_Finish("reached " + m_strFloor); return; }
    }
    if (!m_vFloors.empty()) {
        m_vFloors.back().m_iMs += l_iDtMs;
        m_vFloors.back().m_iLvEnd = l_oH.m_iLv;
        m_vFloors.back().m_oHeroOut = l_oH;   // kept to the last update on the floor: its status when it left
    }
    if (l_oV.m_eScreen == eAutoScreen::Battle && !m_bInFight) {   // a fight begins
        m_bInFight = true;
        sFightRecord l_oF;
        l_oF.m_strFloor = m_strFloor;
        for (const std::string& l_strId : l_oV.m_oBattle.m_vFoes) l_oF.m_strFoes += (l_oF.m_strFoes.empty() ? "" : "+") + l_strId;
        l_oF.m_iStartMs = m_iGameMs;
        l_oF.m_iHpBefore = l_oV.m_oBattle.m_iHeroHp > 0 ? l_oV.m_oBattle.m_iHeroHp : l_oH.m_iHp;
        l_oF.m_iHpLow = l_oF.m_iHpBefore;
        l_oF.m_iLv = l_oH.m_iLv;
        l_oF.m_iExp = l_oV.m_oBattle.m_iExpAll;
        m_iFightGold0 = l_oH.m_iGold;
        l_oF.m_bChallenge = !m_strGoalChallenge.empty() &&
            std::find(l_oV.m_oBattle.m_vFoes.begin(), l_oV.m_oBattle.m_vFoes.end(), m_strGoalChallenge) != l_oV.m_oBattle.m_vFoes.end();
        m_vFights.push_back(l_oF);
        m_bWasMoment = m_bWasWarn = m_bWasSkill = m_bWasCanAttack = m_bWasChoosing = false;
        m_uWasDanger = 0;
        if (!m_vFloors.empty()) m_vFloors.back().m_iFights++;
    }
    if (m_bInFight && l_oV.m_eScreen == eAutoScreen::Battle && !m_vFights.empty()) {   // the HP it fell to (a level up refills it after)
        sFightRecord& l_oF = m_vFights.back();
        const sAutoBattle& l_oB = l_oV.m_oBattle;
        l_oF.m_iHpLow = std::min(l_oF.m_iHpLow, std::max(0, l_oB.m_iHeroHp));
        // the attacks by kind, as the battle counts them (they only grow in a fight; the highest seen)
        l_oF.m_iHeroNormal = std::max(l_oF.m_iHeroNormal, l_oB.m_iHeroNormal); l_oF.m_iHeroSpecial = std::max(l_oF.m_iHeroSpecial, l_oB.m_iHeroSpecial);
        l_oF.m_iHeroMagic = std::max(l_oF.m_iHeroMagic, l_oB.m_iHeroMagic); l_oF.m_iFoeNormal = std::max(l_oF.m_iFoeNormal, l_oB.m_iFoeNormal);
        l_oF.m_iFoeSpecial = std::max(l_oF.m_iFoeSpecial, l_oB.m_iFoeSpecial); l_oF.m_iFoeMagic = std::max(l_oF.m_iFoeMagic, l_oB.m_iFoeMagic);
    }
    if (m_bInFight && (l_oV.m_bWon || l_oV.m_bLost || l_oV.m_eScreen == eAutoScreen::None)) {   // it ends (walking again with neither: the monster left)
        m_bInFight = false;
        if (l_oV.m_bWon) { m_iProgressMs = m_iGameMs; m_iLeftFights = 0; }
        else if (!l_oV.m_bLost && ++m_iLeftFights >= 3 && m_iGoalTile >= 0) {   // a monster that runs every time: leave it
            f_Mem().m_setBlocked.insert(m_iGoalTile);
            f_Line("given up: the monster at the goal ran away 3 times");
            m_iLeftFights = 0;
            m_vPath.clear();
        }
        sFightRecord& l_oF = m_vFights.back();
        l_oF.m_iMs = m_iGameMs - l_oF.m_iStartMs;
        l_oF.m_bWon = l_oV.m_bWon;
        l_oF.m_iHpAfter = l_oV.m_bLost ? 0 : std::max(0, l_oH.m_iHp);
        if (l_oV.m_bLost) l_oF.m_iHpLow = 0;
        if (!l_oF.m_bWon) l_oF.m_iExp = 0;
        char l_pszL[200];
        std::snprintf(l_pszL, sizeof l_pszL, "fight %s: %s, %.1f s, %d/%d attacks, %d/%d answers, -%d HP, +%d EXP", l_oF.m_strFoes.c_str(),
                      l_oF.m_bWon ? "won" : "LOST", l_oF.m_iMs / 1000.0, l_oF.m_iAttacksOk, l_oF.m_iAttacks, l_oF.m_iAnswersOk, l_oF.m_iAnswers,
                      std::max(0, l_oF.m_iHpBefore - l_oF.m_iHpLow), l_oF.m_iExp);
        if (l_oF.m_bWon) m_vProgress.push_back({eAutoProgress::Clear, m_iGameMs, l_oF.m_strFloor, l_oF.m_strFoes});
        f_Line(l_oV.m_bWon || l_oV.m_bLost ? std::string(l_pszL) : "fight " + l_oF.m_strFoes + ": over (the monster left)");
        if (l_oF.m_bChallenge) {
            sChallengeRecord l_oR;
            l_oR.m_strKind = auto_challenge::g_pszMonster; l_oR.m_strId = m_strGoalChallenge; l_oR.m_strFloor = l_oF.m_strFloor;
            l_oR.m_iMs = l_oF.m_iStartMs; l_oR.m_iLv = l_oF.m_iLv; l_oR.m_iHp = l_oF.m_iHpBefore;
            l_oR.m_iLoss = std::max(0, l_oF.m_iHpBefore - l_oF.m_iHpLow);
            l_oR.m_strOutcome = l_oV.m_bWon ? auto_challenge::g_pszWon : l_oV.m_bLost ? auto_challenge::g_pszLost : auto_challenge::g_pszLeft;
            m_vChallenges.push_back(l_oR);
            f_Line("challenge " + l_oR.m_strId + ": " + l_oR.m_strOutcome);
        }
        if (!m_vFloors.empty()) {
            m_vFloors.back().m_iExp += l_oF.m_iExp;
            m_vFloors.back().m_iGold += std::max(0, l_oH.m_iGold - m_iFightGold0);
            m_vFloors.back().m_iHpLost += std::max(0, l_oF.m_iHpBefore - l_oF.m_iHpLow);
        }
        if (l_oV.m_bLost) {
            m_iDeaths++;
            if (!m_vFloors.empty()) m_vFloors.back().m_iDeaths++;
            if (m_oP.m_bStopOnDeath) { f_Finish("dead: " + l_oF.m_strFoes + " on " + m_strFloor); return; }
        }
    }
    m_oLastHero = l_oH;
}

// ---- a fight: each command rolled by the success
sAutoCmd cAutoPilot::f_Fight(const sAutoView& l_oV) {
    const sAutoBattle& l_oB = l_oV.m_oBattle;
    const float l_fP = f_Success();
    sFightRecord* l_pF = m_vFights.empty() ? nullptr : &m_vFights.back();
    sAutoCmd l_oC;
    // a monster's attack beat: answered at once, right or wrong by the roll
    if (l_oB.m_bMomentAnswer && !m_bWasMoment) {
        m_bWasMoment = true;
        l_oC.m_eKind = eAutoCmd::Answer;
        l_oC.m_bOk = f_Roll(l_fP);
        if (l_pF) { l_pF->m_iAnswers++; if (l_oC.m_bOk) l_pF->m_iAnswersOk++; }
        return l_oC;
    }
    if (!l_oB.m_bMomentAnswer) m_bWasMoment = false;
    // a "!": the guard, when the roll says it was seen in time
    if (l_oB.m_bWarn && !m_bWasWarn) {
        m_bWasWarn = true;
        const bool l_bOk = f_Roll(l_fP);
        if (l_pF) { l_pF->m_iAnswers++; if (l_bOk) l_pF->m_iAnswersOk++; }
        if (l_bOk) { l_oC.m_eKind = eAutoCmd::Guard; return l_oC; }
    }
    if (!l_oB.m_bWarn) m_bWasWarn = false;
    // lit danger cells: off them, when the roll says so
    if (l_oB.m_uDanger != m_uWasDanger) {
        m_uWasDanger = l_oB.m_uDanger;
        m_bDodge = false;
        if (l_oB.m_uDanger != 0 && (l_oB.m_uDanger & (1u << l_oB.m_iHeroCell))) {
            m_bDodge = f_Roll(l_fP);
            if (l_pF) { l_pF->m_iAnswers++; if (m_bDodge) l_pF->m_iAnswersOk++; }
        }
    }
    if (m_bDodge && l_oB.m_uDanger != 0 && (l_oB.m_uDanger & (1u << l_oB.m_iHeroCell))) {
        const int l_iN = l_oB.m_iCols * l_oB.m_iRows;
        int l_iBest = -1, l_iBestD = 1 << 20;
        for (int l_i = 0; l_i < l_iN && l_i < 32; l_i++) {
            if (l_oB.m_uDanger & (1u << l_i)) continue;
            const int l_iD = std::abs(l_i % l_oB.m_iCols - l_oB.m_iHeroCell % l_oB.m_iCols) + std::abs(l_i / l_oB.m_iCols - l_oB.m_iHeroCell / l_oB.m_iCols);
            if (l_iD < l_iBestD) { l_iBestD = l_iD; l_iBest = l_i; }
        }
        if (l_iBest >= 0) { l_oC.m_eKind = eAutoCmd::MoveCell; l_oC.m_iArg = l_iBest; return l_oC; }
    }
    // a move's play (the hero's own, or the answer to a monster's special guard)
    if (l_oB.m_bSkillPlay && !m_bWasSkill) {
        m_bWasSkill = true;
        m_bSkillDone = false;
        m_iAttackLeftMs = l_oB.m_bSkillOwn ? m_oP.m_iPlayMs : 0;
    }
    if (!l_oB.m_bSkillPlay) m_bWasSkill = false;
    if (l_oB.m_bSkillPlay && !m_bSkillDone && m_iAttackLeftMs <= 0) {
        m_bSkillDone = true;
        l_oC.m_eKind = eAutoCmd::SkillPlay;
        l_oC.m_bOk = f_Roll(l_fP);
        if (l_pF && l_oB.m_bSkillOwn) { l_pF->m_iAttacks++; if (l_oC.m_bOk) l_pF->m_iAttacksOk++; }
        else if (l_pF) { l_pF->m_iAnswers++; if (l_oC.m_bOk) l_pF->m_iAnswersOk++; }
        return l_oC;
    }
    // the command menu: its reaction, then what it picks
    if (l_oB.m_bChoosing && !m_bWasChoosing) m_iPickLeftMs = m_oP.m_iThinkMs;
    m_bWasChoosing = l_oB.m_bChoosing;
    if (l_oB.m_bChoosing && m_iPickLeftMs <= 0) { m_bWasChoosing = false; return f_PickCommand(l_oV); }
    // the attack: its play's time from when it is there
    if (l_oB.m_bCanAttack && !m_bWasCanAttack) m_iAttackLeftMs = m_oP.m_iPlayMs;
    m_bWasCanAttack = l_oB.m_bCanAttack;
    if (l_oB.m_bCanAttack && m_iAttackLeftMs <= 0) {
        m_bWasCanAttack = false;
        l_oC.m_eKind = eAutoCmd::Attack;
        l_oC.m_bOk = f_Roll(l_fP);
        if (l_pF) { l_pF->m_iAttacks++; if (l_oC.m_bOk) l_pF->m_iAttacksOk++; }
        return l_oC;
    }
    return l_oC;
}

// ---- a screen over the floor: Enter, Esc, or a stop
sAutoCmd cAutoPilot::f_Screen(const sAutoView& l_oV) {
    sAutoCmd l_oC;
    if (m_iThinkLeftMs > 0) return l_oC;
    m_iThinkLeftMs = m_oP.m_iThinkMs;
    switch (l_oV.m_eScreen) {
        case eAutoScreen::Victory: case eAutoScreen::Notice:
            l_oC.m_eKind = eAutoCmd::Confirm;
            break;
        case eAutoScreen::Dialogue:
            if (m_iScreenMs > 60000) { f_Finish("stuck in a dialogue"); return {}; }
            if (m_iScreenMs > 20000 && l_oV.m_iChoices > 1) { l_oC.m_eKind = eAutoCmd::Choose; l_oC.m_iArg = l_oV.m_iChoices - 1; }   // a loop: its last choice (often "leave")
            else l_oC.m_eKind = eAutoCmd::Confirm;
            break;
        case eAutoScreen::StairsConfirm: {
            const bool l_bWanted = l_oV.m_bStairsUp ? !m_bGoingDown : m_bGoingDown;
            l_oC.m_eKind = l_bWanted ? eAutoCmd::Confirm : eAutoCmd::Cancel;
            if (!l_bWanted) m_vPath.clear();
            break;
        }
        case eAutoScreen::Store: case eAutoScreen::Menu: case eAutoScreen::MiniGame:
            l_oC.m_eKind = eAutoCmd::Cancel;
            break;
        case eAutoScreen::Ending:
            f_Finish("an ending");
            return {};
        case eAutoScreen::Title:
            f_Finish("back at the title");
            return {};
        default:
            if (m_iScreenMs > 60000) { f_Finish(std::string("stuck on ") + f_AutoScreenName(l_oV.m_eScreen)); return {}; }
            break;
    }
    return l_oC;
}

}  // namespace toms
