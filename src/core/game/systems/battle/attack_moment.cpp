// attack_moment.cpp -- a monster attack's beat (attack_moment.h; docs/gameplay/27 §2)
#include "attack_moment.h"

#include "field_keys.h"    // toms::field
#include "game_names.h"    // toms::answer, toms::pose, toms::way4, toms::moment, toms::tier
#include "gesture.h"       // toms::f_MatchGesture, toms::f_ShapeCorners, toms::gesture
#include "res_keys.h"      // toms::key: the sounds
#include "text_keys.h"     // toms::<GROUP>_TEXT
#include "ui_names.h"      // toms::ui: the battle screen's classes

#include <algorithm>
#include <cmath>

namespace toms {

namespace {
// a swipe's way, of four
std::string f_Way4(glm::vec2 l_v2D) {
    if (std::fabs(l_v2D.x) >= std::fabs(l_v2D.y)) return l_v2D.x >= 0.0f ? way4::g_pszRight : way4::g_pszLeft;
    return l_v2D.y >= 0.0f ? way4::g_pszDown : way4::g_pszUp;
}
glm::vec2 f_Way4Vec(const std::string& l_strWay) {
    if (l_strWay == way4::g_pszLeft) return {-1.0f, 0.0f};
    if (l_strWay == way4::g_pszUp) return {0.0f, -1.0f};
    if (l_strWay == way4::g_pszDown) return {0.0f, 1.0f};
    return {1.0f, 0.0f};
}
float f_Ease(float l_fT) { l_fT = std::clamp(l_fT, 0.0f, 1.0f); return l_fT * l_fT * (3.0f - 2.0f * l_fT); }
// the first "{n}" in a line of text replaced (as game_helpers.h f_TrParam)
std::string f_WithN(std::string l_strS, const std::string& l_strVal) {
    const std::string l_strKey = std::string("{") + field::g_pszN + "}";
    const size_t l_nAt = l_strS.find(l_strKey);
    if (l_nAt != std::string::npos) l_strS.replace(l_nAt, l_strKey.size(), l_strVal);
    return l_strS;
}
}  // namespace

void cAttackMoment::f_Sound(const char* l_pszKey) const {
    if (!m_fnEvent) return;
    sMomentEvent l_oE; l_oE.m_eKind = eMomentEvent::Sound; l_oE.m_pszName = l_pszKey;
    m_fnEvent(l_oE);
}

void cAttackMoment::f_Feel(const char* l_pszMoment) const {
    if (!m_fnEvent) return;
    sMomentEvent l_oE; l_oE.m_eKind = eMomentEvent::Feel; l_oE.m_pszName = l_pszMoment;
    m_fnEvent(l_oE);
}

bool cAttackMoment::f_Wanted(bool l_bPlainAttack) const {
    if (m_jRules.empty() || m_jRules.value(field::g_pszOff, false)) return false;
    return l_bPlainAttack && !f_On();
}

sMomentStart cAttackMoment::f_Start(int l_iFoe, const nlohmann::json* l_pAttacks, std::mt19937& l_oRng, bool l_bReduceEffects) {
    const nlohmann::json& l_jR = m_jRules;
    sAttackMomentState& l_oMo = m_oS;
    l_oMo = sAttackMomentState{};
    l_oMo.m_iFoe = l_iFoe;
    // its attack: one of the monster's "attacks" by chance, else the default
    nlohmann::json l_jA = l_jR.value(field::g_pszDefault, nlohmann::json::object());
    if (l_pAttacks && l_pAttacks->is_array()) {
        float l_fSum = 0.0f;
        for (const auto& l_jE : *l_pAttacks) if (l_jE.is_object()) l_fSum += std::max(0.0f, l_jE.value(field::g_pszChance, 1.0f));
        float l_fRoll = std::uniform_real_distribution<float>(0.0f, std::max(0.0001f, l_fSum))(l_oRng);
        for (const auto& l_jE : *l_pAttacks) {
            if (!l_jE.is_object()) continue;
            l_jA = l_jE;
            l_fRoll -= std::max(0.0f, l_jE.value(field::g_pszChance, 1.0f));
            if (l_fRoll <= 0.0f) break;
        }
    }
    l_oMo.m_strAnswer = l_jA.value(field::g_pszAnswer, std::string(answer::g_pszGuard));
    l_oMo.m_strDodge = l_jA.value(field::g_pszDodge, std::string(way4::g_pszRight));
    l_oMo.m_strPose = l_jA.value(field::g_pszPose, std::string(pose::g_pszLunge));
    l_oMo.m_strShape = l_jA.value(field::g_pszShape, std::string(gesture::g_pszCircle));
    l_oMo.m_strClip = l_jA.value(field::g_pszClip, std::string());
    l_oMo.m_bTell = l_jA.value(field::g_pszTell, false);
    l_oMo.m_bNoDodge = l_jA.value(field::g_pszNoDodge, false);
    l_oMo.m_bNoGuard = l_jA.value(field::g_pszNoGuard, false);
    l_oMo.m_iNeed = std::max(1, l_jA.value(field::g_pszNeed, 3));
    l_oMo.m_iZoomMs = std::max(0, l_jR.value(field::g_pszZoomMs, 300));
    l_oMo.m_iReadMs = std::max(0, l_jA.value(field::g_pszReadMs, l_jR.value(field::g_pszReadMs, 0)));
    l_oMo.m_iAnswerMs = std::max(150, l_jR.value(field::g_pszAnswerMs, 500));
    if (l_oMo.m_strAnswer == answer::g_pszShape) l_oMo.m_iAnswerMs = std::max(300, l_jR.value(field::g_pszShapeMs, 1400));
    if (l_oMo.m_strAnswer == answer::g_pszTaps) l_oMo.m_iAnswerMs = std::max(300, l_jR.value(field::g_pszTapsMs, 1000));
    if (l_oMo.m_strAnswer == answer::g_pszMove) {   // waves: each its own way, left or right (or the attack's own list)
        l_oMo.m_iWaveMs = std::max(200, l_jR.value(field::g_pszWaveMs, 500));
        const nlohmann::json l_jW = l_jA.value(field::g_pszWaves, nlohmann::json(3));
        if (l_jW.is_array()) { for (const auto& l_jWay : l_jW) if (l_jWay.is_string()) l_oMo.m_vWaves.push_back(l_jWay.get<std::string>()); }
        else for (int l_iK = 0; l_iK < std::clamp(l_jW.is_number() ? l_jW.get<int>() : 3, 1, 8); l_iK++)
            l_oMo.m_vWaves.push_back(std::uniform_int_distribution<int>(0, 1)(l_oRng) ? way4::g_pszLeft : way4::g_pszRight);
        if (l_oMo.m_vWaves.empty()) l_oMo.m_vWaves.push_back(way4::g_pszRight);
        l_oMo.m_iAnswerMs = l_oMo.m_iWaveMs * (int)l_oMo.m_vWaves.size();
    }
    l_oMo.m_iAnswerMs = std::max(150, l_jA.value(field::g_pszAnswerMs, l_oMo.m_iAnswerMs));   // a skill attack: as long as its animation (owner, point 6)
    l_oMo.m_iResultMs = std::max(0, l_jR.value(field::g_pszResultMs, 500));
    // the camera in on it, for the whole beat (it eases out over its last part)
    sMomentStart l_oOut;
    const float l_fZoom = l_jR.value(field::g_pszZoom, 1.25f);
    l_oOut.m_fCamZoom = l_bReduceEffects ? 1.0f + (l_fZoom - 1.0f) * 0.4f : std::max(1.01f, l_fZoom);
    l_oOut.m_iCamMs = l_oMo.m_iZoomMs + l_oMo.m_iReadMs + l_oMo.m_iAnswerMs + l_oMo.m_iResultMs + std::max(0, l_jR.value(field::g_pszBackMs, 250));
    l_oOut.m_iAnswerMs = l_oMo.m_iAnswerMs;
    return l_oOut;
}

void cAttackMoment::f_Step(int l_iDtMs, bool l_bFoeGone, bool l_bFoeDown) {
    sAttackMomentState& l_oMo = m_oS;
    if (l_oMo.m_iFoe < 0) return;
    if (l_bFoeGone || (l_oMo.m_iPhase < 2 && l_bFoeDown)) { f_Clear(); return; }
    l_oMo.m_iMs += l_iDtMs;
    if (l_oMo.m_iFlashMs >= 0) l_oMo.m_iFlashMs += l_iDtMs;
    if (l_oMo.m_iPhase == 0) {
        if (l_oMo.m_iMs >= l_oMo.m_iZoomMs + l_oMo.m_iReadMs || l_oMo.m_iOutcome == 3) { l_oMo.m_iPhase = 1; l_oMo.m_iMs = 0; }   // the instruction read (a dodge goes at once)
        return;
    }
    if (l_oMo.m_iPhase == 1) {
        // a tap still waiting: the hit holds for the late half of its window (tapWindowMs either side of the ring closing)
        const int l_iLate = l_oMo.m_strAnswer == answer::g_pszTap && l_oMo.m_iOutcome < 0 && !l_oMo.m_bSpent
            ? std::max(0, m_jRules.value(field::g_pszTapWindowMs, 160)) : 0;
        if (l_oMo.m_iOutcome == 3 || l_oMo.m_iMs >= l_oMo.m_iAnswerMs + l_iLate) f_Impact();   // a dodge goes at once (shorter); else on the beat
        return;
    }
    if (l_oMo.m_iMs >= l_oMo.m_iResultMs) {   // the result shown: the camera goes back, the fight goes on
        sMomentEvent l_oE;
        l_oE.m_eKind = eMomentEvent::End;
        l_oE.m_iFoe = l_oMo.m_iFoe;
        l_oE.m_iBackMs = std::max(1, m_jRules.value(field::g_pszBackMs, 250));
        f_Clear();
        if (m_fnEvent) m_fnEvent(l_oE);
    }
}

// The hit lands (or is dodged): the game resolves it with the answer (its event), then the result shows
void cAttackMoment::f_Impact() {
    sAttackMomentState& l_oMo = m_oS;
    int l_iOutcome = std::max(0, l_oMo.m_iOutcome);
    float l_fShare = 1.0f;
    if (l_oMo.m_strAnswer == answer::g_pszMove && l_iOutcome == 0) {   // the waves: those not dodged hit, each its share
        const int l_iN = (int)l_oMo.m_vWaves.size();
        if (l_oMo.m_iWavesDodged >= l_iN) l_iOutcome = 3;
        else l_fShare = (float)(l_iN - l_oMo.m_iWavesDodged) / (float)std::max(1, l_iN);
    }
    l_oMo.m_iOutcome = l_iOutcome;
    if (l_iOutcome == 3 && l_oMo.m_strHeroWay.empty()) l_oMo.m_strHeroWay = l_oMo.m_strDodge;
    if (m_fnEvent) {
        sMomentEvent l_oE;
        l_oE.m_eKind = eMomentEvent::Impact;
        l_oE.m_iFoe = l_oMo.m_iFoe;
        l_oE.m_iOutcome = l_iOutcome;
        l_oE.m_fShare = l_fShare;
        m_fnEvent(l_oE);   // its look, its effects, the damage (or "Dodged!"), its next move
    }
    l_oMo.m_iPhase = 2;
    l_oMo.m_iMs = 0;
    if (l_iOutcome == 3) l_oMo.m_iResultMs = std::max(0, m_jRules.value(field::g_pszDodgeResultMs, 250));
}

void cAttackMoment::f_Guard(int l_iParryMs) {
    sAttackMomentState& l_oMo = m_oS;
    if (!l_oMo.f_Answering() || l_oMo.m_iOutcome >= 0 || l_oMo.m_bSpent) return;
    if (l_oMo.m_bNoGuard) { f_Sound(key::g_pszSfxDeny); l_oMo.m_bSpent = true; return; }   // "can't guard"
    const int l_iLeft = l_oMo.m_iPhase == 1 ? l_oMo.m_iAnswerMs - l_oMo.m_iMs : l_oMo.m_iAnswerMs;
    l_oMo.m_iOutcome = l_iLeft <= l_iParryMs ? 2 : 1;   // just before it lands: a parry; else a block
    f_Sound(key::g_pszSfxConfirmClick);
}

void cAttackMoment::f_AutoAnswer(bool l_bOk) {
    sAttackMomentState& l_oMo = m_oS;
    if (!f_WaitsAnswer()) return;
    if (!l_bOk) { l_oMo.m_bSpent = true; return; }
    if (!l_oMo.m_bNoGuard) l_oMo.m_iOutcome = 1;
    else if (!l_oMo.m_bNoDodge) l_oMo.m_iOutcome = 3;
    else l_oMo.m_bSpent = true;   // neither: it lands
}

void cAttackMoment::f_Pointer(int l_iPhase, float l_fX, float l_fY) {
    sAttackMomentState& l_oMo = m_oS;
    const glm::vec2 l_v2P(l_fX, l_fY);
    if (l_iPhase == 0) {
        l_oMo.m_bDown = true; l_oMo.m_v2Down = l_v2P; l_oMo.m_vStroke.assign(1, l_v2P);
        l_oMo.m_bStrokeJudged = false;
        // a tap counts when the finger comes down (the owner, 2026-12-03: a click on the beat was let go after the hit)
        if (l_oMo.m_strAnswer == answer::g_pszTap && l_oMo.m_iPhase == 1 && l_oMo.m_iOutcome < 0 && !l_oMo.m_bSpent) {
            // its answer heard and seen at once (the owner, 2026-12-03: "no sound and no response"): on the beat the
            // perfect feel, a green burst and 完美！; off it the miss sound, the ring red and 太早
            l_oMo.m_iFlashMs = 0;
            l_oMo.m_bFlashGood = std::abs(l_oMo.m_iAnswerMs - l_oMo.m_iMs) <= m_jRules.value(field::g_pszTapWindowMs, 160);
            if (l_oMo.m_bFlashGood) { l_oMo.m_iOutcome = 3; f_Feel(moment::g_pszPerfect); }
            else { l_oMo.m_bSpent = true; f_Feel(tier::g_pszMiss); }
        } else if (l_oMo.m_strAnswer == answer::g_pszTap && l_oMo.f_Reading() && l_oMo.m_iOutcome < 0 && !l_oMo.m_bSpent) {
            f_Sound(key::g_pszSfxDeny);   // the ring has not started closing: heard, not counted (no try lost)
        }
        return;
    }
    if (!l_oMo.m_bDown) return;
    l_oMo.m_vStroke.push_back(l_v2P);
    const bool l_bUp = l_iPhase == 2;
    if (l_bUp) l_oMo.m_bDown = false;
    if (l_oMo.m_bStrokeJudged) return;   // this press already answered, on its way
    if (!l_oMo.f_Answering() || l_oMo.m_iOutcome >= 0 || l_oMo.m_bSpent) return;
    const glm::vec2 l_v2D = l_v2P - l_oMo.m_v2Down;
    if (l_oMo.m_iPhase == 0 && l_oMo.m_strAnswer != answer::g_pszDodge && l_oMo.m_strAnswer != answer::g_pszGuard) return;   // (the others: on its clock)
    const bool l_bSwipe = glm::length(l_v2D) >= m_jRules.value(field::g_pszSwipeMin, 40.0f);
    const std::string& l_strA = l_oMo.m_strAnswer;
    // a swipe is judged as soon as it is long enough, not when the finger lifts (the owner, 2026-12-03: Capling's dodge
    // "I did but still failed": a release held past the hit, or let go outside the game's picture, was never read)
    const bool l_bWayAnswer = l_strA == answer::g_pszMove || l_strA == answer::g_pszDodge || l_strA == answer::g_pszGuard;
    if (!l_bUp && !(l_bSwipe && l_bWayAnswer)) return;
    if (!l_bUp) l_oMo.m_bStrokeJudged = true;
    auto l_fnWrong = [&] { l_oMo.m_bSpent = true; f_Feel(tier::g_pszMiss); };
    if (l_strA == answer::g_pszMove) {   // the wave on now: its way
        if (!l_bSwipe) return;
        const int l_iWave = std::min((int)l_oMo.m_vWaves.size() - 1, l_oMo.m_iMs / std::max(1, l_oMo.m_iWaveMs));
        if (l_iWave >= l_oMo.m_iWavesDodged && f_Way4(l_v2D) == l_oMo.m_vWaves[(size_t)l_iWave]) {
            l_oMo.m_iWavesDodged = l_iWave + 1;
            l_oMo.m_strHeroWay = l_oMo.m_vWaves[(size_t)l_iWave];
            f_Sound(key::g_pszSfxConfirmClick);
            if (l_oMo.m_iWavesDodged >= (int)l_oMo.m_vWaves.size()) l_oMo.m_iOutcome = 3;
        } else f_Sound(key::g_pszSfxDeny);
        return;
    }
    if (l_oMo.m_bNoDodge) { if (l_bSwipe || l_strA != answer::g_pszGuard) l_fnWrong(); return; }   // "can't dodge": only the guard
    if (l_strA == answer::g_pszDodge || l_strA == answer::g_pszGuard) {   // a guard attack can still be dodged its way
        if (!l_bSwipe) return;
        if (f_Way4(l_v2D) == l_oMo.m_strDodge) { l_oMo.m_iOutcome = 3; l_oMo.m_strHeroWay = l_oMo.m_strDodge; f_Feel(moment::g_pszPerfect); }
        else l_fnWrong();
        return;
    }
    if (l_strA == answer::g_pszTap) return;   // judged on the press (above)
    if (l_strA == answer::g_pszTaps) {
        if (l_bSwipe) return;
        if (++l_oMo.m_iDone >= l_oMo.m_iNeed) l_oMo.m_iOutcome = 3;
        else f_Sound(key::g_pszSfxConfirmClick);
        return;
    }
    if (l_strA == answer::g_pszShape) {
        if (f_MatchGesture(l_oMo.m_vStroke, l_oMo.m_strShape)) l_oMo.m_iOutcome = 3;
        else l_fnWrong();
    }
}

glm::vec4 cAttackMoment::f_Pose(int l_iFoe) const {
    const sAttackMomentState& l_oMo = m_oS;
    if (l_oMo.m_iFoe != l_iFoe || l_oMo.m_iPhase == 0) return {0.0f, 0.0f, 1.0f, 1.0f};
    const float l_fWind = l_oMo.m_iPhase == 1 ? f_Ease(std::min(1.0f, (float)l_oMo.m_iMs / (float)std::max(1, l_oMo.m_iAnswerMs))) : 1.0f;
    const float l_fQ = l_oMo.m_iPhase == 2 ? std::clamp((float)l_oMo.m_iMs / 260.0f, 0.0f, 1.0f) : 0.0f;   // the strike and back
    auto l_fnStrike = [&](float l_fFrom, float l_fTo) { return l_fQ < 0.35f ? l_fFrom + (l_fTo - l_fFrom) * (l_fQ / 0.35f) : l_fTo * (1.0f - f_Ease((l_fQ - 0.35f) / 0.65f)); };
    const bool l_bStrike = l_oMo.m_iPhase == 2;
    const std::string& l_strP = l_oMo.m_strPose;
    if (l_strP == pose::g_pszSlam) {   // it rises, then drops
        const float l_fDy = l_bStrike ? l_fnStrike(-45.0f, 12.0f) : -45.0f * l_fWind;
        const float l_fSy = l_bStrike ? (l_fQ < 0.5f ? 0.85f : 1.0f) : 1.0f + 0.08f * l_fWind;
        return {0.0f, l_fDy, 2.0f - l_fSy, l_fSy};
    }
    if (l_strP == pose::g_pszSweepLow) {   // it crouches back, then sweeps low across
        const float l_fDx = l_bStrike ? l_fnStrike(18.0f, -95.0f) : 18.0f * l_fWind;
        return {l_fDx, (l_bStrike ? 12.0f * (1.0f - l_fQ) : 12.0f * l_fWind), 1.0f + 0.06f * l_fWind, 1.0f - 0.12f * l_fWind};
    }
    if (l_strP == pose::g_pszSweepHigh) {   // it rears up, then swings high across
        const float l_fDx = l_bStrike ? l_fnStrike(18.0f, -95.0f) : 18.0f * l_fWind;
        return {l_fDx, (l_bStrike ? -24.0f * (1.0f - l_fQ) : -24.0f * l_fWind), 1.0f, 1.0f + 0.06f * l_fWind};
    }
    if (l_strP == pose::g_pszCast) {   // it trembles and swells, then lets go
        const float l_fShake = l_bStrike ? 0.0f : std::sin((float)l_oMo.m_iMs * 0.07f) * 5.0f * l_fWind;
        const float l_fS = l_bStrike ? 1.0f + 0.12f * (1.0f - l_fQ) : 1.0f + 0.1f * l_fWind;
        return {l_fShake, 0.0f, l_fS, l_fS};
    }
    // lunge: it leans back, then lunges across at the hero
    const float l_fDx = l_bStrike ? l_fnStrike(28.0f, -120.0f) : 28.0f * l_fWind;
    return {l_fDx, 0.0f, 1.0f - 0.05f * l_fWind, 1.0f + 0.05f * l_fWind};
}

glm::vec2 cAttackMoment::f_HeroStep() const {
    const sAttackMomentState& l_oMo = m_oS;
    if (l_oMo.m_iFoe < 0 || l_oMo.m_strHeroWay.empty()) return glm::vec2(0.0f);
    const float l_fPx = m_jRules.value(field::g_pszStepPx, 70.0f);
    const float l_fBack = l_oMo.m_iPhase == 2 ? std::clamp((float)l_oMo.m_iMs / std::max(1.0f, (float)l_oMo.m_iResultMs), 0.0f, 1.0f) : 0.0f;
    glm::vec2 l_v2W = f_Way4Vec(l_oMo.m_strHeroWay);
    l_v2W.y *= 0.6f;   // up and down: a hop or a duck, smaller
    return l_v2W * l_fPx * (1.0f - f_Ease(l_fBack));
}

void cAttackMoment::f_BuildUi(const sMomentUiFrame& l_oF, sUiBattle& l_oB) const {
    const sAttackMomentState& l_oMo = m_oS;
    const bool l_bFlash = l_oMo.m_iFlashMs >= 0 && l_oMo.m_iFlashMs < 450;   // a tap's burst outlives the answer
    if (l_oMo.m_iFoe < 0 || (!l_oMo.f_Answering() && !l_bFlash)) return;   // the instruction from the read on
    auto l_fnTr = [&](const char* l_pszKey) { return l_oF.m_fnTr ? l_oF.m_fnTr(l_pszKey) : std::string(l_pszKey); };
    auto l_fnAdd = [&](const std::string& l_strCls, float l_fCx, float l_fCy, float l_fW, float l_fH, float l_fRot = 0.0f, float l_fRadius = 0.0f,
                       float l_fOpacity = 1.0f, std::string l_strText = {}) {
        l_oB.m_vTouch.push_back({l_strCls, l_fCx - l_fW * 0.5f, l_fCy - l_fH * 0.5f, l_fW, l_fH, l_fRot, l_fRadius, l_fOpacity, std::move(l_strText)});
    };
    const glm::vec4 l_v4Fb = l_oF.m_v4FoeBox;
    const glm::vec2 l_v2Mid(l_oF.m_fWidth * 0.5f, l_oF.m_fHeight * 0.24f);   // the answer in the screen's middle, under the fight's title
    const float l_fLeft = l_oMo.m_iPhase == 1 ? std::max(0.0f, 1.0f - (float)l_oMo.m_iMs / (float)std::max(1, l_oMo.m_iAnswerMs)) : 1.0f;
    auto l_fnArrow = [&](glm::vec2 l_v2At, const std::string& l_strWay, float l_fS) {
        const glm::vec2 l_v2W = f_Way4Vec(l_strWay);
        const float l_fAng = std::atan2(l_v2W.y, l_v2W.x) * 57.29578f;
        // white on a dark disc, so it shows over any monster (Capling is yellow, as the old arrow was); red once swiped wrong
        const bool l_bBad = l_oMo.m_bSpent;
        l_fnAdd(ui::g_pszMomentBack, l_v2At.x, l_v2At.y, 92 * l_fS, 92 * l_fS, 0.0f, 46 * l_fS);
        l_fnAdd(l_bBad ? ui::g_pszMomentArrowBad : ui::g_pszMomentArrow, l_v2At.x - l_v2W.x * 8.0f * l_fS, l_v2At.y - l_v2W.y * 8.0f * l_fS, 56 * l_fS, 12 * l_fS, l_fAng, 6 * l_fS);
        l_fnAdd(l_bBad ? ui::g_pszMomentArrowBadHead : ui::g_pszMomentArrowHead, l_v2At.x + l_v2W.x * 16.0f * l_fS, l_v2At.y + l_v2W.y * 16.0f * l_fS, 26 * l_fS, 26 * l_fS, l_fAng + 45.0f);
    };
    std::string l_strWord;
    const std::string& l_strA = l_oMo.m_strAnswer;
    if (l_strA == answer::g_pszGuard) l_strWord = l_fnTr(BATTLE_TEXT::g_pszMomentGuard);
    else if (l_strA == answer::g_pszDodge) l_strWord = l_fnTr(BATTLE_TEXT::g_pszMomentDodge);
    else if (l_strA == answer::g_pszTap) l_strWord = l_fnTr(BATTLE_TEXT::g_pszMomentTap);
    else if (l_strA == answer::g_pszTaps) l_strWord = f_WithN(l_fnTr(BATTLE_TEXT::g_pszMomentTaps), std::to_string(std::max(0, l_oMo.m_iNeed - l_oMo.m_iDone)));
    else if (l_strA == answer::g_pszShape) l_strWord = l_fnTr(BATTLE_TEXT::g_pszMomentShape);
    else if (l_strA == answer::g_pszMove) l_strWord = l_fnTr(BATTLE_TEXT::g_pszMomentMove);
    if (l_oMo.m_iOutcome < 0 && !l_oMo.m_bSpent) l_fnAdd(ui::g_pszMomentText, l_v2Mid.x, l_v2Mid.y, 260, 44, 0.0f, 0.0f, 1.0f, l_strWord);
    if (l_oMo.m_bNoDodge) l_fnAdd(ui::g_pszMomentSign, l_v2Mid.x, l_v2Mid.y + 40.0f, 150, 34, 0.0f, 8.0f, 1.0f, l_fnTr(BATTLE_TEXT::g_pszMomentNoDodge));
    if (l_oMo.m_bNoGuard) l_fnAdd(ui::g_pszMomentSign, l_v2Mid.x, l_v2Mid.y + 40.0f, 150, 34, 0.0f, 8.0f, 1.0f, l_fnTr(BATTLE_TEXT::g_pszMomentNoGuard));
    const glm::vec2 l_v2Foe(l_v4Fb.x + l_v4Fb.z * 0.5f, l_v4Fb.y + l_v4Fb.w * 0.45f);
    if (l_strA == answer::g_pszDodge && l_oMo.m_bTell && l_oMo.m_iOutcome < 0)   // a tell: the way to swipe (red once swiped wrong)
        l_fnArrow({l_v2Mid.x, l_v2Mid.y + 70.0f}, l_oMo.m_strDodge, 1.4f);
    if (l_strA == answer::g_pszTap && l_oMo.m_iOutcome < 0 && !l_oMo.m_bSpent) {   // the ring closes on the monster: tap as it meets it
        const float l_fR = 34.0f + 90.0f * l_fLeft;
        l_fnAdd(ui::g_pszMomentRing, l_v2Foe.x, l_v2Foe.y, 2 * l_fR, 2 * l_fR, 0.0f, l_fR);
        l_fnAdd(ui::g_pszMomentRing, l_v2Foe.x, l_v2Foe.y, 68, 68, 0.0f, 34, 0.5f);
    }
    if (l_strA == answer::g_pszTap && l_bFlash) {   // the tap's answer, where it was tapped
        const float l_fT = (float)l_oMo.m_iFlashMs / 450.0f;
        if (l_oMo.m_bFlashGood) {   // the inner ring bursts out and fades
            const float l_fR = 34.0f + 80.0f * f_Ease(l_fT);
            l_fnAdd(ui::g_pszMomentRingGood, l_v2Foe.x, l_v2Foe.y, 2 * l_fR, 2 * l_fR, 0.0f, l_fR, 1.0f - l_fT);
            l_fnAdd(ui::g_pszMomentTextGood, l_v2Foe.x, l_v2Foe.y - 130.0f - 20.0f * l_fT, 260, 44, 0.0f, 0.0f, 1.0f - l_fT * l_fT,
                    l_fnTr(BATTLE_TEXT::g_pszResultPerfect));
        } else if (l_oMo.m_iOutcome < 0) {   // off the beat: the ring closes on, red; the hit still comes
            const float l_fR = 34.0f + 90.0f * l_fLeft;
            l_fnAdd(ui::g_pszMomentRingBad, l_v2Foe.x, l_v2Foe.y, 2 * l_fR, 2 * l_fR, 0.0f, l_fR);
            l_fnAdd(ui::g_pszMomentTextBad, l_v2Foe.x, l_v2Foe.y - 130.0f, 260, 44, 0.0f, 0.0f, 1.0f, l_fnTr(BATTLE_TEXT::g_pszWordEarly));
        }
    }
    if (l_strA == answer::g_pszTaps)
        for (int l_iK = 0; l_iK < l_oMo.m_iNeed; l_iK++)
            l_fnAdd(l_iK < l_oMo.m_iDone ? ui::g_pszMomentDotNow : ui::g_pszMomentDot, l_v2Mid.x + ((float)l_iK - (float)(l_oMo.m_iNeed - 1) * 0.5f) * 24.0f, l_v2Mid.y + 70.0f, 16, 16, 0.0f, 8);
    if (l_strA == answer::g_pszShape && l_oMo.m_iOutcome < 0) {   // the shape to draw, faint over the middle
        const std::vector<glm::vec2> l_vC = f_ShapeCorners(l_oMo.m_strShape);
        const glm::vec2 l_v2At(l_v2Mid.x, l_v2Mid.y + 110.0f);
        for (size_t l_nI = 1; l_nI < l_vC.size(); l_nI++) {
            const glm::vec2 l_v2A = l_v2At + (l_vC[l_nI - 1] - glm::vec2(0.5f)) * 90.0f, l_v2C = l_v2At + (l_vC[l_nI] - glm::vec2(0.5f)) * 90.0f;
            const glm::vec2 l_v2D = l_v2C - l_v2A;
            const float l_fLen = glm::length(l_v2D);
            if (l_fLen >= 2.0f) l_fnAdd(ui::g_pszArrowNowOpen, (l_v2A.x + l_v2C.x) * 0.5f, (l_v2A.y + l_v2C.y) * 0.5f, l_fLen, 6, std::atan2(l_v2D.y, l_v2D.x) * 57.29578f, 3, 0.7f);
        }
    }
    if (l_strA == answer::g_pszMove) {   // the wave on now: its way (the magic comes from the other side)
        const int l_iWave = std::min((int)l_oMo.m_vWaves.size() - 1, l_oMo.m_iMs / std::max(1, l_oMo.m_iWaveMs));
        if (l_iWave >= l_oMo.m_iWavesDodged) l_fnArrow({l_v2Mid.x, l_v2Mid.y + 70.0f}, l_oMo.m_vWaves[(size_t)l_iWave], 1.4f);
        for (int l_iK = 0; l_iK < (int)l_oMo.m_vWaves.size(); l_iK++)
            l_fnAdd(l_iK < l_oMo.m_iWavesDodged ? ui::g_pszMomentDotNow : ui::g_pszMomentDot, l_v2Mid.x + ((float)l_iK - (float)(l_oMo.m_vWaves.size() - 1) * 0.5f) * 24.0f, l_v2Mid.y + 112.0f, 16, 16, 0.0f, 8);
    }
    if (l_oMo.m_iOutcome < 0) l_fnAdd(ui::g_pszMomentTime, l_v2Mid.x, l_v2Mid.y + 24.0f, 200.0f * l_fLeft, 6, 0.0f, 3.0f);
    if (l_oMo.m_bDown && l_oMo.m_vStroke.size() > 1)   // the finger's line
        for (size_t l_nI = 1; l_nI < l_oMo.m_vStroke.size(); l_nI++) {
            const glm::vec2 l_v2A = l_oMo.m_vStroke[l_nI - 1], l_v2C = l_oMo.m_vStroke[l_nI], l_v2D = l_v2C - l_v2A;
            const float l_fLen = glm::length(l_v2D);
            if (l_fLen >= 2.0f) l_fnAdd(ui::g_pszSwipe, (l_v2A.x + l_v2C.x) * 0.5f, (l_v2A.y + l_v2C.y) * 0.5f, l_fLen, 8, std::atan2(l_v2D.y, l_v2D.x) * 57.29578f, 4);
        }
}

}  // namespace toms
