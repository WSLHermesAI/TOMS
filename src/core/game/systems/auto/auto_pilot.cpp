// auto_pilot.cpp -- auto-play's mind (auto_pilot.h; docs/gameplay/34 §3)
#include "auto_pilot.h"
#include "field_keys.h"   // toms::field
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <queue>

namespace toms {

// ---------------------------------------------------------------- the settings
sAutoProfile f_AutoProfileFromJson(const nlohmann::json& l_jJ, const sAutoProfile& l_oBase) {
    sAutoProfile l_oP = l_oBase;
    if (!l_jJ.is_object()) return l_oP;
    l_oP.m_strName = l_jJ.value(field::g_pszName, l_oP.m_strName);
    l_oP.m_iThinkMs = std::max(0, l_jJ.value(field::g_pszThinkMs, l_oP.m_iThinkMs));
    l_oP.m_iPlayMs = std::max(0, l_jJ.value(field::g_pszPlayMs, l_oP.m_iPlayMs));
    l_oP.m_fSpeed = std::clamp(l_jJ.value(field::g_pszSpeed, l_oP.m_fSpeed), 0.1f, 1000.0f);
    l_oP.m_fSuccess = std::clamp(l_jJ.value(field::g_pszSuccess, l_oP.m_fSuccess), 0.0f, 1.0f);
    if (l_jJ.contains(field::g_pszSuccessRamp) && l_jJ[field::g_pszSuccessRamp].is_array()) {
        l_oP.m_vSuccessRamp.clear();
        for (const auto& l_jR : l_jJ[field::g_pszSuccessRamp])
            if (l_jR.is_object()) l_oP.m_vSuccessRamp.push_back({l_jR.value(field::g_pszFloor, 1), std::clamp(l_jR.value(field::g_pszSuccess, l_oP.m_fSuccess), 0.0f, 1.0f)});
        std::sort(l_oP.m_vSuccessRamp.begin(), l_oP.m_vSuccessRamp.end());
    }
    l_oP.m_fDetour = std::clamp(l_jJ.value(field::g_pszDetour, l_oP.m_fDetour), 0.0f, 1.0f);
    l_oP.m_fLoot = std::clamp(l_jJ.value(field::g_pszLoot, l_oP.m_fLoot), 0.0f, 1.0f);
    if (l_jJ.contains(field::g_pszDetourSteps)) {
        const auto& l_jD = l_jJ[field::g_pszDetourSteps];
        if (l_jD.is_number()) l_oP.m_vDetourSteps = {std::max(1, l_jD.get<int>())};
        else if (l_jD.is_array() && !l_jD.empty()) {
            l_oP.m_vDetourSteps.clear();
            for (const auto& l_jS : l_jD) if (l_jS.is_number()) l_oP.m_vDetourSteps.push_back(std::max(1, l_jS.get<int>()));
            if (l_oP.m_vDetourSteps.empty()) l_oP.m_vDetourSteps = {12};
        }
    }
    l_oP.m_iRetries = std::max(1, l_jJ.value(field::g_pszRetries, l_oP.m_iRetries));
    l_oP.m_strItemUse = l_jJ.value(field::g_pszItemUse, l_oP.m_strItemUse);
    l_oP.m_fHpBelow = std::clamp(l_jJ.value(field::g_pszHpBelow, l_oP.m_fHpBelow), 0.0f, 1.0f);
    l_oP.m_bOpenGates = l_jJ.value(field::g_pszOpenGates, l_oP.m_bOpenGates);
    l_oP.m_bStopOnDeath = l_jJ.value(field::g_pszStopOnDeath, l_oP.m_bStopOnDeath);
    l_oP.m_iMaxMinutes = std::max(1, l_jJ.value(field::g_pszMaxMinutes, l_oP.m_iMaxMinutes));
    if (l_jJ.contains(field::g_pszGrant) && l_jJ[field::g_pszGrant].is_object()) l_oP.m_jGrant = l_jJ[field::g_pszGrant];
    l_oP.m_strStopAt = l_jJ.value(field::g_pszStopAt, l_oP.m_strStopAt);
    l_oP.m_uSeed = l_jJ.value(field::g_pszSeed, l_oP.m_uSeed);
    l_oP.m_iStepMs = std::max(10, l_jJ.value(field::g_pszStepMs, l_oP.m_iStepMs));
    return l_oP;
}

nlohmann::json f_AutoProfileToJson(const sAutoProfile& l_oP) {
    nlohmann::json l_jRamp = nlohmann::json::array();
    for (const auto& l_oR : l_oP.m_vSuccessRamp) l_jRamp.push_back({{field::g_pszFloor, l_oR.first}, {field::g_pszSuccess, l_oR.second}});
    return {{field::g_pszName, l_oP.m_strName}, {field::g_pszThinkMs, l_oP.m_iThinkMs}, {field::g_pszPlayMs, l_oP.m_iPlayMs}, {field::g_pszSpeed, l_oP.m_fSpeed},
            {field::g_pszSuccess, l_oP.m_fSuccess}, {field::g_pszSuccessRamp, l_jRamp}, {field::g_pszDetour, l_oP.m_fDetour},
            {field::g_pszLoot, l_oP.m_fLoot}, {field::g_pszDetourSteps, l_oP.m_vDetourSteps}, {field::g_pszRetries, l_oP.m_iRetries},
            {field::g_pszItemUse, l_oP.m_strItemUse}, {field::g_pszHpBelow, l_oP.m_fHpBelow}, {field::g_pszOpenGates, l_oP.m_bOpenGates},
            {field::g_pszStopOnDeath, l_oP.m_bStopOnDeath}, {field::g_pszMaxMinutes, l_oP.m_iMaxMinutes}, {field::g_pszStopAt, l_oP.m_strStopAt},
            {field::g_pszSeed, l_oP.m_uSeed}, {field::g_pszStepMs, l_oP.m_iStepMs},
            {field::g_pszGrant, l_oP.m_jGrant.is_object() ? l_oP.m_jGrant : nlohmann::json::object()}};
}

float f_AutoSuccessAt(const sAutoProfile& l_oP, int l_iFloorN) {
    float l_fS = l_oP.m_fSuccess;
    for (const auto& l_oR : l_oP.m_vSuccessRamp) if (l_oR.first <= l_iFloorN) l_fS = l_oR.second;
    return l_fS;
}

const char* f_AutoScreenName(eAutoScreen l_eS) {
    switch (l_eS) {
        case eAutoScreen::None: return "walking";
        case eAutoScreen::Battle: return "battle";   // name-ok (log text)
        case eAutoScreen::Victory: return "victory";
        case eAutoScreen::Dialogue: return "dialogue";
        case eAutoScreen::Notice: return "notice";
        case eAutoScreen::StairsConfirm: return "stairs confirm";
        case eAutoScreen::Store: return "store";
        case eAutoScreen::Ending: return "ending";
        case eAutoScreen::MiniGame: return "mini game";
        case eAutoScreen::Menu: return "menu";
        case eAutoScreen::Title: return "title";   // name-ok (log text)
        case eAutoScreen::Other: return "other screen";
    }
    return "?";
}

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

namespace {
bool f_Blocks(eAutoThing l_eK) {   // a thing the route cannot cross (it is bumped: a fight, a talk, a lock, a floor change)
    return l_eK == eAutoThing::Monster || l_eK == eAutoThing::Npc || l_eK == eAutoThing::Gate || l_eK == eAutoThing::Cage ||
           l_eK == eAutoThing::StairsUp || l_eK == eAutoThing::StairsDown || l_eK == eAutoThing::Door;
}
bool f_Covers(const sAutoThing& l_oT, int l_iX, int l_iY) {
    return l_iX >= l_oT.m_iX && l_iX < l_oT.m_iX + l_oT.m_iW && l_iY >= l_oT.m_iY && l_iY < l_oT.m_iY + l_oT.m_iH;
}
}  // namespace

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
    f_LogMap();
    f_Line("stop: " + l_strReason + " (at " + std::to_string(m_oLastHero.m_iX) + "," + std::to_string(m_oLastHero.m_iY) + " on " + f_AutoScreenName(m_eScreen) + (m_strGoal.empty() ? std::string() : ", going for " + m_strGoal) + ")");
}

// The floor as it last saw it, a line a row: # wall, . floor, @ the hero, M monster, i item, k key, e event, n NPC, g gate,
// c cage, d door, U / D stairs (u / d locked), x a tile the game refused, * the goal
void cAutoPilot::f_LogMap() {
    const sAutoFloor& l_oF = m_oLastFloor;
    if (l_oF.m_iW <= 0 || l_oF.m_iH <= 0) return;
    std::vector<std::string> l_vRows((size_t)l_oF.m_iH, std::string((size_t)l_oF.m_iW, '.'));
    for (int l_i = 0; l_i < (int)l_oF.m_vWall.size(); l_i++) if (l_oF.m_vWall[(size_t)l_i]) l_vRows[(size_t)(l_i / l_oF.m_iW)][(size_t)(l_i % l_oF.m_iW)] = '#';
    static const char l_arrC[] = {'M', 'i', 'k', 'n', 'e', 'g', 'c', 'U', 'D', 'd'};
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
    if (m_iGameMs - m_iProgressMs > 10 * 60000) { f_Finish("stuck: nothing new for 10 minutes of game time"); return {}; }
    if (l_oV.m_eScreen != m_eScreen) {
        if (l_oV.m_eScreen != eAutoScreen::None && l_oV.m_eScreen != eAutoScreen::Battle && l_oV.m_eScreen != eAutoScreen::Victory)
            f_Line(std::string("screen: ") + f_AutoScreenName(l_oV.m_eScreen));
        m_eScreen = l_oV.m_eScreen; m_iScreenMs = 0; m_iThinkLeftMs = m_oP.m_iThinkMs;
    }
    else m_iScreenMs += l_iDtMs;
    m_iThinkLeftMs -= l_iDtMs;
    m_iAttackLeftMs -= l_iDtMs;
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
        m_bWasMoment = m_bWasWarn = m_bWasSkill = false;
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

// ---- walking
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
                    if (l_oT.m_eKind == eAutoThing::Gate) l_oMem.m_setDoneGates.insert(m_iGoalTile);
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
        static const char* const l_arrKind[] = {"monster", "item", "key", "NPC", "event", "gate", "cage", "stairs up", "stairs down", "door"};   // name-ok (log text)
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
        l_oC.m_eKind = eAutoCmd::SkillPlay;
        l_oC.m_bOk = f_Roll(l_fP);
        if (l_pF) { l_pF->m_iAnswers++; if (l_oC.m_bOk) l_pF->m_iAnswersOk++; }
        return l_oC;
    }
    if (!l_oB.m_bSkillPlay) m_bWasSkill = false;
    // the attack: its reaction and its play's time from when it is ready (the monsters' clocks run on meanwhile)
    if (l_oB.m_bCanAttack && !m_bWasCanAttack) m_iAttackLeftMs = m_oP.m_iThinkMs + m_oP.m_iPlayMs;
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

// ---------------------------------------------------------------- the result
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
