// attack_moment.cpp -- a monster attack's beat (attack_moment.h; docs/gameplay/27 §2)
#include "attack_moment.h"

#include "entrance_names.h"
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

void cAttackMoment::f_Prompt() const {
    if (!m_fnEvent) return;
    sMomentEvent l_oE;
    l_oE.m_eKind = eMomentEvent::Prompt;
    l_oE.m_iFoe = m_oS.m_iFoe;
    m_fnEvent(l_oE);
}

void cAttackMoment::f_LoadRules(const nlohmann::json& l_jRules) {
    m_jRules = l_jRules.is_object() ? l_jRules : nlohmann::json::object();
    m_oTempo.f_LoadRules(m_jRules.value(field::g_pszTempo, nlohmann::json::object()));
}

bool cAttackMoment::f_Wanted(bool l_bPlainAttack) const {
    if (m_jRules.empty() || m_jRules.value(field::g_pszOff, false)) return false;
    return l_bPlainAttack && !f_On();
}

sMomentStart cAttackMoment::f_Start(int l_iFoe, const nlohmann::json* l_pAttacks, std::mt19937& l_oRng, bool l_bReduceEffects, int l_iHit, int l_iHits) {
    const nlohmann::json& l_jR = m_jRules;
    sAttackMomentState& l_oMo = m_oS;
    l_oMo = sAttackMomentState{};
    l_oMo.m_iFoe = l_iFoe;
    l_oMo.m_iHit = l_iHit;
    l_oMo.m_iHits = std::max(1, l_iHits);
    const bool l_bNext = l_iHit > 0 && m_jNow.is_object();   // a later hit of the same attack
    // its attack: one of the monster's "attacks" by chance, else the default
    nlohmann::json l_jA = l_jR.value(field::g_pszDefault, nlohmann::json::object());
    if (l_bNext) l_jA = m_jNow;
    else if (l_pAttacks && l_pAttacks->is_array()) {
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
    m_jNow = l_jA;
    l_oMo.m_strAnswer = l_jA.value(field::g_pszAnswer, std::string(answer::g_pszGuard));
    l_oMo.m_strDodge = l_jA.value(field::g_pszDodge, std::string(way4::g_pszRight));
    if (l_bNext) {   // quick: seen and answered at once, never a shape or a row of taps; to one side or the other
        if (l_oMo.m_strAnswer != answer::g_pszTap && l_oMo.m_strAnswer != answer::g_pszDodge) l_oMo.m_strAnswer = answer::g_pszGuard;
        l_oMo.m_strDodge = std::uniform_int_distribution<int>(0, 1)(l_oRng) ? way4::g_pszLeft : way4::g_pszRight;
    }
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
    if (l_bNext) {
        l_oMo.m_iZoomMs = l_oMo.m_iReadMs = 0;
        l_oMo.m_iAnswerMs = std::max(150, l_jR.value(field::g_pszNextAnswerMs, 750));
    } else l_oMo.m_iAnswerMs = std::max(150, l_jA.value(field::g_pszAnswerMs, l_oMo.m_iAnswerMs));   // a skill attack: as long as its animation (owner, point 6)
    // this time a little faster or slower, and coming its own way (waves: their time only)
    l_oMo.m_oTempo = m_oTempo.f_Roll(l_oRng, l_oMo.m_strAnswer != answer::g_pszMove);
    l_oMo.m_iWaveMs = (int)((float)l_oMo.m_iWaveMs * l_oMo.m_oTempo.m_fScale);
    l_oMo.m_iAnswerMs = std::max(150, (int)((float)l_oMo.m_iAnswerMs * l_oMo.m_oTempo.m_fScale));
    l_oMo.m_iReadMs = (int)((float)l_oMo.m_iReadMs * (0.5f + 0.5f * l_oMo.m_oTempo.m_fScale));   // (the instruction can always be read)
    l_oMo.m_iGatherMs = -1;   // (its wind-up not begun)
    l_oMo.m_iResultMs = std::max(0, l_jR.value(field::g_pszResultMs, 500));
    if (l_iHit + 1 < l_iHits) l_oMo.m_iResultMs = std::min(l_oMo.m_iResultMs, std::max(0, l_jR.value(field::g_pszNextResultMs, 260)));   // (the next hit is on its way)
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
    f_WindUpEvents(l_iDtMs);
    if (l_oMo.m_iPhase == 0) {
        if (l_oMo.m_iMs >= l_oMo.m_iZoomMs + l_oMo.m_iReadMs || l_oMo.m_iOutcome == 3) { l_oMo.m_iPhase = 1; l_oMo.m_iMs = 0; }   // the instruction read (a dodge goes at once)
        return;
    }
    if (l_oMo.m_iPhase == 1) {
        if (l_oMo.m_strAnswer == answer::g_pszMove && l_oMo.m_iMs / std::max(1, l_oMo.m_iWaveMs) != (l_oMo.m_iMs - l_iDtMs) / std::max(1, l_oMo.m_iWaveMs) && l_oMo.m_iMs < l_oMo.m_iAnswerMs) f_Prompt();   // the next wave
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
    if (l_iOutcome == 3) l_oMo.m_iResultMs = std::min(l_oMo.m_iHit + 1 < l_oMo.m_iHits ? l_oMo.m_iResultMs : 1 << 20, std::max(0, m_jRules.value(field::g_pszDodgeResultMs, 250)));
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
    if (l_oMo.m_vStroke.empty() || glm::length(l_v2P - l_oMo.m_vStroke.back()) >= 3.0f) l_oMo.m_vStroke.push_back(l_v2P);   // (a finger held still adds nothing)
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

// The monster gathers strength: a little while the instruction is read, then as its blow comes (its tempo)
float cAttackMoment::f_WindUp(int l_iFoe) const {
    const sAttackMomentState& l_oMo = m_oS;
    if (l_oMo.m_iFoe != l_iFoe || !l_oMo.f_Answering()) return l_oMo.m_iFoe == l_iFoe && l_oMo.m_iPhase == 2 ? 1.0f : -1.0f;
    const float l_fRead = l_oMo.m_iReadMs > 0 ? 0.35f : 0.0f;
    if (l_oMo.m_iPhase == 0) return l_fRead * f_Ease((float)(l_oMo.m_iMs - l_oMo.m_iZoomMs) / (float)std::max(1, l_oMo.m_iReadMs));
    return l_fRead + (1.0f - l_fRead) * l_oMo.m_oTempo.f_At((float)l_oMo.m_iMs / (float)std::max(1, l_oMo.m_iAnswerMs));
}

int cAttackMoment::f_ToHitMs() const {
    const sAttackMomentState& l_oMo = m_oS;
    if (l_oMo.m_iFoe < 0 || l_oMo.m_iPhase == 2) return 0;
    if (l_oMo.m_iPhase == 1) return std::max(0, l_oMo.m_iAnswerMs - l_oMo.m_iMs);
    return l_oMo.m_iZoomMs + l_oMo.m_iReadMs - l_oMo.m_iMs + l_oMo.m_iAnswerMs;
}

void cAttackMoment::f_WindUpEvents(int l_iDtMs) {
    sAttackMomentState& l_oMo = m_oS;
    if (!m_fnEvent || !l_oMo.f_Answering() || l_oMo.m_iOutcome == 3) return;
    sMomentEvent l_oE;
    l_oE.m_iFoe = l_oMo.m_iFoe;
    l_oE.m_fShare = std::max(0.0f, f_WindUp(l_oMo.m_iFoe));
    if (l_oMo.m_iGatherMs < 0) {
        l_oMo.m_iGatherMs = 0;
        l_oE.m_eKind = eMomentEvent::WindUp;
        m_fnEvent(l_oE);
        f_Prompt();
        return;
    }
    const int l_iTellMs = m_jRules.value(field::g_pszTellMs, 0);
    if (l_iTellMs > 0 && !l_oMo.m_bTold && f_ToHitMs() <= l_iTellMs) {
        l_oMo.m_bTold = true;
        l_oE.m_eKind = eMomentEvent::Tell;
        m_fnEvent(l_oE);
        return;
    }
    const int l_iEvery = m_jRules.value(field::g_pszGatherMs, 0);
    l_oMo.m_iGatherMs += l_iDtMs;
    if (l_iEvery <= 0 || l_oMo.m_bTold || l_oMo.m_iGatherMs < l_iEvery - (int)(0.45f * l_oE.m_fShare * (float)l_iEvery)) return;   // (faster and faster)
    l_oMo.m_iGatherMs = 0;
    l_oE.m_eKind = eMomentEvent::Gather;
    m_fnEvent(l_oE);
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

namespace {
// The beat's boxes: each by its middle
struct sMarks {
    std::vector<sUiTouchItem>& m_vOut;
    void f_Add(const std::string& l_strCls, glm::vec2 l_v2At, float l_fW, float l_fH, float l_fRot = 0.0f, float l_fRadius = 0.0f, float l_fOpacity = 1.0f, std::string l_strText = {}) {
        m_vOut.push_back({l_strCls, l_v2At.x - l_fW * 0.5f, l_v2At.y - l_fH * 0.5f, l_fW, l_fH, l_fRot, l_fRadius, l_fOpacity, std::move(l_strText)});
    }
    void f_Line(const std::string& l_strCls, glm::vec2 l_v2A, glm::vec2 l_v2C, float l_fThick, float l_fOpacity = 1.0f) {
        const glm::vec2 l_v2D = l_v2C - l_v2A;
        const float l_fLen = glm::length(l_v2D);
        if (l_fLen >= 2.0f) f_Add(l_strCls, (l_v2A + l_v2C) * 0.5f, l_fLen + l_fThick * 0.5f, l_fThick, std::atan2(l_v2D.y, l_v2D.x) * 57.29578f, l_fThick * 0.5f, l_fOpacity);
    }
    // the way to swipe on its crest, nudging that way; red once swiped wrong
    void f_Way(glm::vec2 l_v2At, const std::string& l_strWay, bool l_bBad, int l_iMs, float l_fPop) {
        const glm::vec2 l_v2W = f_Way4Vec(l_strWay);
        const float l_fNudge = l_bBad ? 0.0f : 9.0f * std::max(0.0f, std::sin((float)l_iMs * 0.0105f));
        f_Add(l_bBad ? ui::g_pszMomentBackBad : ui::g_pszMomentBack, l_v2At, 148 * l_fPop, 148 * l_fPop);
        f_Add(l_bBad ? ui::g_pszMomentWayBad : ui::g_pszMomentWay, l_v2At + l_v2W * l_fNudge, 104 * l_fPop, 104 * l_fPop, std::atan2(l_v2W.y, l_v2W.x) * 57.29578f);
    }
    void f_Dots(glm::vec2 l_v2At, int l_iN, int l_iDone) {
        for (int l_iK = 0; l_iK < l_iN; l_iK++)
            f_Add(l_iK < l_iDone ? ui::g_pszMomentDotNow : ui::g_pszMomentDot, {l_v2At.x + ((float)l_iK - (float)(l_iN - 1) * 0.5f) * 32.0f, l_v2At.y}, 34, 34);
    }
};
float f_Pop(int l_iMs) {   // a mark springs up
    if (l_iMs >= 240) return 1.0f;
    const float l_fT = std::clamp((float)l_iMs / 240.0f, 0.0f, 1.0f);
    return 0.4f + 0.6f * f_Ease(l_fT) + 0.18f * std::sin(l_fT * 3.14159f);
}
glm::vec2 f_FoeMiddle(const glm::vec4& l_v4Box) { return {l_v4Box.x + l_v4Box.z * 0.5f, l_v4Box.y + l_v4Box.w * 0.45f}; }
// Beside the monster, never over it (its wind-up is what to watch): on the side to go to, or at its right
glm::vec2 f_BesideFoe(const sMomentUiFrame& l_oF, const std::string& l_strWay) {
    const glm::vec2 l_v2Foe = f_FoeMiddle(l_oF.m_v4FoeBox);
    const float l_fOut = std::clamp(l_oF.m_v4FoeBox.z * 0.5f + 84.0f, 165.0f, 300.0f);
    const float l_fSide = f_Way4Vec(l_strWay).x < -0.1f ? -1.0f : 1.0f;
    return {std::clamp(l_v2Foe.x + l_fSide * l_fOut, 90.0f, std::max(90.0f, l_oF.m_fWidth - 90.0f)),
            std::clamp(l_v2Foe.y, l_oF.m_fHeight * 0.24f + 130.0f, l_oF.m_fHeight * 0.62f)};
}
constexpr float g_fCoreSize = 88.0f, g_fRingEnd = 108.0f, g_fRingWide = 190.0f;   // the core; the ring round it at the hit, and how much bigger it starts
}  // namespace

void cAttackMoment::f_BuildUi(const sMomentUiFrame& l_oF, sUiBattle& l_oB) const {
    const sAttackMomentState& l_oMo = m_oS;
    if (l_oMo.m_iFoe < 0) return;
    if (l_oMo.m_strAnswer == answer::g_pszTap && l_oMo.m_iFlashMs >= 0 && l_oMo.m_iFlashMs < 450) f_BuildFlash(l_oF, l_oB);   // a tap's burst outlives the answer
    if (!l_oMo.f_Answering()) return;   // the instruction from the read on
    auto l_fnTr = [&](const char* l_pszKey) { return l_oF.m_fnTr ? l_oF.m_fnTr(l_pszKey) : std::string(l_pszKey); };
    sMarks l_oM{l_oB.m_vTouch};
    const glm::vec2 l_v2Mid(l_oF.m_fWidth * 0.5f, l_oF.m_fHeight * 0.24f);   // the answer in the screen's middle, under the fight's title
    const float l_fLeft = l_oMo.m_iPhase == 1 ? 1.0f - l_oMo.m_oTempo.f_At((float)l_oMo.m_iMs / (float)std::max(1, l_oMo.m_iAnswerMs)) : 1.0f;
    const int l_iSince = l_oMo.m_iPhase == 1 ? l_oMo.m_iReadMs + l_oMo.m_iMs : l_oMo.m_iMs - l_oMo.m_iZoomMs;   // since the marks came up
    const float l_fPop = f_Pop(l_iSince);
    const std::string& l_strA = l_oMo.m_strAnswer;
    const bool l_bOpen = l_oMo.m_iOutcome < 0;
    const glm::vec2 l_v2Sign = f_BesideFoe(l_oF, l_strA == answer::g_pszDodge ? l_oMo.m_strDodge : std::string());
    std::string l_strWord;
    if (l_strA == answer::g_pszGuard) l_strWord = l_fnTr(BATTLE_TEXT::g_pszMomentGuard);
    else if (l_strA == answer::g_pszDodge) l_strWord = l_fnTr(BATTLE_TEXT::g_pszMomentDodge);
    else if (l_strA == answer::g_pszTap) l_strWord = l_fnTr(BATTLE_TEXT::g_pszMomentTap);
    else if (l_strA == answer::g_pszTaps) l_strWord = f_WithN(l_fnTr(BATTLE_TEXT::g_pszMomentTaps), std::to_string(std::max(0, l_oMo.m_iNeed - l_oMo.m_iDone)));
    else if (l_strA == answer::g_pszShape) l_strWord = l_fnTr(BATTLE_TEXT::g_pszMomentShape);
    else if (l_strA == answer::g_pszMove) l_strWord = l_fnTr(BATTLE_TEXT::g_pszMomentMove);
    if (l_oMo.m_iHits > 1) {   // which hit of how many
        l_strWord += " " + std::to_string(l_oMo.m_iHit + 1) + "/" + std::to_string(l_oMo.m_iHits);
        l_oM.f_Dots({l_v2Mid.x, l_v2Mid.y + (l_strA == answer::g_pszTaps ? 96.0f : 60.0f)}, l_oMo.m_iHits, l_oMo.m_iHit + 1);
    }
    if (l_bOpen && !l_oMo.m_bSpent) l_oM.f_Add(ui::g_pszMomentText, l_v2Mid, 260, 44, 0.0f, 0.0f, 1.0f, l_strWord);
    if (l_bOpen) {   // how long: a bar in its frame
        l_oM.f_Add(ui::g_pszMomentTimeBack, {l_v2Mid.x, l_v2Mid.y + 26.0f}, 232, 14, 0.0f, 7.0f);
        l_oM.f_Add(l_oMo.m_bTold ? ui::g_pszMomentTimeNow : ui::g_pszMomentTime, {l_v2Mid.x, l_v2Mid.y + 26.0f}, 224.0f * l_fLeft, 7, 0.0f, 3.5f);
    }
    if (l_bOpen && l_strA == answer::g_pszDodge && l_oMo.m_bTell) l_oM.f_Way(l_v2Sign, l_oMo.m_strDodge, l_oMo.m_bSpent, l_iSince, l_fPop);
    if (l_bOpen && l_strA == answer::g_pszGuard && !l_oMo.m_bSpent) {   // a shield, beating as the blow comes
        const float l_fBeat = l_fPop * (1.0f + 0.06f * std::sin((float)l_iSince * (0.008f + 0.012f * (1.0f - l_fLeft))));
        l_oM.f_Add(ui::g_pszMomentShield, l_v2Sign, 128 * l_fBeat, 128 * l_fBeat);
    }
    if (l_strA == answer::g_pszTap && l_bOpen) {   // the ring closes on the monster, turning: tap as it meets the star (red: tapped off the beat)
        const glm::vec2 l_v2Foe = f_FoeMiddle(l_oF.m_v4FoeBox);
        const float l_fS = g_fRingEnd + g_fRingWide * l_fLeft;
        if (!l_oMo.m_bSpent) l_oM.f_Add(ui::g_pszMomentCore, l_v2Foe, g_fCoreSize * l_fPop, g_fCoreSize * l_fPop, (float)l_iSince * 0.03f);
        l_oM.f_Add(l_oMo.m_bSpent ? ui::g_pszMomentRingBad : ui::g_pszMomentRing, l_v2Foe, l_fS, l_fS, 140.0f * l_fLeft);
    }
    if (l_strA == answer::g_pszTaps) l_oM.f_Dots({l_v2Mid.x, l_v2Mid.y + 60.0f}, l_oMo.m_iNeed, l_oMo.m_iDone);
    if (l_strA == answer::g_pszShape && l_bOpen) {   // the shape to draw: a dark edge, light in it, a light running along it
        const std::vector<glm::vec2> l_vC = f_ShapeCorners(l_oMo.m_strShape);
        auto l_fnAt = [&](size_t l_nI) { return l_v2Sign + (l_vC[l_nI] - glm::vec2(0.5f)) * 124.0f * l_fPop; };
        for (size_t l_nI = 1; l_nI < l_vC.size(); l_nI++) l_oM.f_Line(ui::g_pszMomentShapeEdge, l_fnAt(l_nI - 1), l_fnAt(l_nI), 17);
        for (size_t l_nI = 1; l_nI < l_vC.size(); l_nI++) l_oM.f_Line(l_oMo.m_bSpent ? ui::g_pszMomentShapeBad : ui::g_pszMomentShapeLine, l_fnAt(l_nI - 1), l_fnAt(l_nI), 8);
        if (l_vC.size() > 1 && !l_oMo.m_bSpent) {
            const float l_fRun = std::fmod((float)l_iSince / 1100.0f, 1.0f) * (float)(l_vC.size() - 1);
            const size_t l_nI = std::min((size_t)l_fRun, l_vC.size() - 2);
            l_oM.f_Add(ui::g_pszMomentDotNow, l_fnAt(l_nI) + (l_fnAt(l_nI + 1) - l_fnAt(l_nI)) * (l_fRun - (float)l_nI), 34, 34);
        }
    }
    if (l_strA == answer::g_pszMove) {   // the wave on now: its way (the magic comes from the other side)
        const int l_iWaves = (int)l_oMo.m_vWaves.size(), l_iInMs = l_oMo.m_iPhase == 1 ? l_oMo.m_iMs : 0;
        const int l_iWave = std::min(l_iWaves - 1, l_iInMs / std::max(1, l_oMo.m_iWaveMs));
        if (l_iWave >= l_oMo.m_iWavesDodged && l_iWave >= 0)
            l_oM.f_Way(l_v2Sign, l_oMo.m_vWaves[(size_t)l_iWave], false, l_iSince, l_iWave > 0 ? f_Pop(l_iInMs - l_iWave * l_oMo.m_iWaveMs) : l_fPop);
        l_oM.f_Dots({l_v2Sign.x, l_v2Sign.y + 100.0f}, l_iWaves, l_oMo.m_iWavesDodged);
    }
    // what will not do, under the mark
    if (l_oMo.m_bNoDodge || l_oMo.m_bNoGuard)
        l_oM.f_Add(ui::g_pszMomentSign, {l_v2Sign.x, l_v2Sign.y + 92.0f}, 150, 34, 0.0f, 17.0f, 1.0f, l_fnTr(l_oMo.m_bNoDodge ? BATTLE_TEXT::g_pszMomentNoDodge : BATTLE_TEXT::g_pszMomentNoGuard));
    if (l_oMo.m_bDown) {   // the finger's line
        const std::vector<glm::vec2> l_vLine = f_ThinStroke(l_oMo.m_vStroke);
        for (size_t l_nI = 1; l_nI < l_vLine.size(); l_nI++) l_oM.f_Line(ui::g_pszSwipe, l_vLine[l_nI - 1], l_vLine[l_nI], 8);
    }
}

// The tap's answer, at once: on the beat a green ring bursts out; off it, the word (its ring goes on, red)
void cAttackMoment::f_BuildFlash(const sMomentUiFrame& l_oF, sUiBattle& l_oB) const {
    const sAttackMomentState& l_oMo = m_oS;
    const float l_fT = (float)l_oMo.m_iFlashMs / 450.0f;
    const glm::vec2 l_v2Foe = f_FoeMiddle(l_oF.m_v4FoeBox);
    sMarks l_oM{l_oB.m_vTouch};
    auto l_fnTr = [&](const char* l_pszKey) { return l_oF.m_fnTr ? l_oF.m_fnTr(l_pszKey) : std::string(l_pszKey); };
    if (l_oMo.m_bFlashGood) {
        const float l_fS = g_fRingEnd + 170.0f * f_Ease(l_fT);
        l_oM.f_Add(ui::g_pszMomentCore, l_v2Foe, g_fCoreSize * (1.0f + 0.7f * l_fT), g_fCoreSize * (1.0f + 0.7f * l_fT), 60.0f * l_fT, 0.0f, 1.0f - l_fT);
        l_oM.f_Add(ui::g_pszMomentRingGood, l_v2Foe, l_fS, l_fS, 40.0f * l_fT, 0.0f, 1.0f - l_fT);
        l_oM.f_Add(ui::g_pszMomentTextGood, {l_v2Foe.x, l_v2Foe.y - 130.0f - 20.0f * l_fT}, 260, 44, 0.0f, 0.0f, 1.0f - l_fT * l_fT, l_fnTr(BATTLE_TEXT::g_pszResultPerfect));
    } else if (l_oMo.m_iOutcome < 0) l_oM.f_Add(ui::g_pszMomentTextBad, {l_v2Foe.x, l_v2Foe.y - 130.0f}, 260, 44, 0.0f, 0.0f, 1.0f, l_fnTr(BATTLE_TEXT::g_pszWordEarly));
}

}  // namespace toms
