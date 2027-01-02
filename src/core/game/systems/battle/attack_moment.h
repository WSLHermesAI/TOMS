// attack_moment.h -- a monster attack's beat (the owner, 2026-11-28; docs/gameplay/27_ATTACK_MOMENT_AND_TOWER_RUN.md §2),
// an object of its own (the owner, 2026-12-07: "game_moment.cpp ... should have its own class to interact with [the]
// game, not all put under cGame"; docs/project/12 §8).
//
// Every monster attack that is not a special (cells) or a guard plays a short beat; an attack of several hits one for each hit, the next
// ones shorter, each with its own way to go (the owner, 2027-01-02: one answer takes one hit away, not the others):
//   1. the camera comes in on the monster (zoomMs, 0.3 s); the player's attack stops and no new attack starts;
//   1b. the instruction shows before its clock starts (readMs; the owner, 2026-12-03: "too fast, a human has no idea what
//      to do"): the guard and a dodge already count;
//   2. the monster winds up (its 3D clip drawn slowly into the blow: f_WindUp; the game shows it, with its effects) while
//      the player answers (answerMs, 0.5 s): the guard button, a swipe the attack's way, a tap on the beat, N taps, a
//      shape, or a swipe per wave of magic ("move"); "noDodge" shows "can't dodge" (guard only), "noGuard" "can't guard";
//   3. the hit lands, guarded or dodged, and the result shows (resultMs, 0.5 s; a dodge dodgeResultMs, shorter); the
//      camera goes back.
// The attack is picked from the monster's enemies.json "attacks" (each with its "chance"), else battle.json
// "attackMoment" "default".
//
// Made once with the game. The game hands it battle.json "attackMoment" (f_LoadRules), and with each call what it needs
// of the fight (the monster's attacks, the parry window, whether the monster is still there, its box on the screen).
// It never reaches into the game: what happens it tells through one event (f_SetOnEvent): a sound, a feel, the hit
// landing with its answer (the game resolves the hit), the beat over (the camera goes back).
#pragma once

#include "attack_tempo.h"
#include "screen_size.h"
#include "ui_state.h"   // toms::sUiBattle

#include <functional>
#include <glm/glm.hpp>
#include <json.hpp>
#include <random>
#include <string>
#include <vector>

namespace toms {

inline constexpr int g_iBeatStartMs = 120;   // a hit that comes before its clip could start (a quick dodge): the clip starts this long before its blow

// The beat now
struct sAttackMomentState {
    int m_iFoe = -1;                           // -1: none
    int m_iPhase = 0;                          // 0 the camera comes in, then the instruction is read; 1 the answer, 2 the result
    int m_iMs = 0;                             // in this phase
    int m_iZoomMs = 300, m_iAnswerMs = 500, m_iResultMs = 500;
    int m_iReadMs = 0;                         // phase 0's last part: the instruction shown, the clock not started
    bool f_Reading() const { return m_iPhase == 0 && m_iMs >= m_iZoomMs; }
    bool f_Answering() const { return m_iPhase == 1 || f_Reading(); }   // guard and dodge count from the read
    std::string m_strAnswer, m_strDodge, m_strPose, m_strShape;
    std::string m_strClip;                     // the attack's own clip when the hit lands ("clip": "attack_slash" plays attack_slash_<id>); empty: "attack"
    bool m_bTell = false, m_bNoDodge = false, m_bNoGuard = false;
    sTempo m_oTempo;                           // how this blow comes (attack_tempo.h): the ring, the bar, the wind-up
    int m_iGatherMs = 0;                       // since it last gathered strength
    bool m_bTold = false;                      // the flash just before the hit was given
    int m_iNeed = 1, m_iDone = 0;              // taps: how many, how many done
    std::vector<std::string> m_vWaves;         // move: each wave's way
    int m_iWaveMs = 500, m_iWavesDodged = 0;
    int m_iOutcome = -1;                       // -1 not yet; 0 hit; 1 blocked; 2 parried; 3 dodged
    bool m_bSpent = false;                     // a wrong answer: no second try
    bool m_bDown = false;
    glm::vec2 m_v2Down{0.0f};
    std::vector<glm::vec2> m_vStroke;
    std::string m_strHeroWay;                  // dodged: the way the hero stepped
    bool m_bStrokeJudged = false;              // this press already answered (a swipe judged on its way)
    int m_iHit = 0, m_iHits = 1;               // an attack of several hits: this one of them
    int m_iFlashMs = -1;                       // a tap judged: how long ago (-1 none); its burst or its red ring
    bool m_bFlashGood = false;
};

// What the beat tells the game
enum class eMomentEvent {
    Sound,    // m_pszName: a sound's key (res_keys.h)
    Feel,     // m_pszName: a moment of data/battle.json "feel" (toms::moment, toms::tier)
    Impact,   // the hit lands: m_iFoe, m_iOutcome (0 hit, 1 blocked, 2 parried, 3 dodged), m_fShare of its damage
    Prompt,   // something to answer shows: this hit, or the next wave
    WindUp,   // the monster starts to gather strength (its instruction shows)
    Gather,   // ...again and again until the hit; m_fShare: how far it is, 0..1
    Tell,     // the hit is about to come (tellMs before it)
    End,      // the result shown: the camera goes back within m_iBackMs
};
struct sMomentEvent {
    eMomentEvent m_eKind = eMomentEvent::Sound;
    const char* m_pszName = nullptr;
    int m_iFoe = -1, m_iOutcome = 0;
    float m_fShare = 1.0f;
    int m_iBackMs = 0;
};

// A beat started: the camera's zoom and how long it stays in, the answer's time
struct sMomentStart {
    float m_fCamZoom = 1.0f;
    int m_iCamMs = 0;
    int m_iAnswerMs = 0;
};

// What its marks on the screen need this frame
struct sMomentUiFrame {
    glm::vec4 m_v4FoeBox{0.0f};                           // the monster's box on the screen (x, y, w, h; design px)
    float m_fWidth = g_fDefaultW, m_fHeight = g_fDefaultH;         // the screen
    std::function<std::string(const char*)> m_fnTr;      // a line of text by its key (toms::<GROUP>_TEXT)
};

class cAttackMoment {
public:
    // ---- data in, events out
    void f_LoadRules(const nlohmann::json& l_jRules);
    void f_SetOnEvent(std::function<void(const sMomentEvent&)> l_fnOn) { m_fnEvent = std::move(l_fnOn); }

    bool f_On() const { return m_oS.m_iFoe >= 0; }
    const sAttackMomentState& f_State() const { return m_oS; }
    void f_Clear() { m_oS = sAttackMomentState{}; }

    // An attack plays a beat: the rules are on and none is running (l_bPlainAttack: not a special, a guard,
    // the tutorial's: the game knows)
    bool f_Wanted(bool l_bPlainAttack) const;
    // Its beat starts: one of the monster's attacks (l_pAttacks: its enemies.json "attacks", or null) by chance, else
    // the default. The game stops the player's attack and moves the camera.
    sMomentStart f_Start(int l_iFoe, const nlohmann::json* l_pAttacks, std::mt19937& l_oRng, bool l_bReduceEffects, int l_iHit = 0, int l_iHits = 1);   // the hit 1, 2, ... of several: its attack goes on, short
    // Real time (everything else waits). l_bFoeGone: the fight ended or the monster left; l_bFoeDown: it was beaten.
    void f_Step(int l_iDtMs, bool l_bFoeGone, bool l_bFoeDown);
    void f_Guard(int l_iParryMs);                          // the guard button (just before it lands: a parry)
    // Auto-play (auto_pilot.h): answered now, right (a block, or a dodge when it cannot be guarded) or wrong (spent)
    void f_AutoAnswer(bool l_bOk);
    bool f_WaitsAnswer() const { return f_On() && m_oS.f_Answering() && m_oS.m_iOutcome < 0 && !m_oS.m_bSpent; }
    void f_Pointer(int l_iPhase, float l_fX, float l_fY);  // a finger: 0 down, 1 moved, 2 up (design px)

    std::string f_Word(const char* l_pszField) const { return m_jRules.value(l_pszField, std::string()); }   // an effect or a sound of the rules
    float f_WindUp(int l_iFoe) const;                      // how far this monster is wound up: 0 not .. 1 the blow; -1: no beat of its
    int f_ToHitMs() const;                                 // until the hit (0 past it; the read counts too)
    glm::vec2 f_HeroStep() const;                          // the hero's dodge step (design px)
    void f_BuildUi(const sMomentUiFrame& l_oF, sUiBattle& l_oB) const;   // its marks: the instruction, a ring, arrows, dots

private:
    nlohmann::json m_jRules = nlohmann::json::object();
    nlohmann::json m_jNow;                                 // the attack picked last: its next hits are the same one's
    sAttackMomentState m_oS;
    cAttackTempo m_oTempo;
    std::function<void(const sMomentEvent&)> m_fnEvent;
    void f_Impact();
    void f_WindUpEvents(int l_iDtMs);
    void f_Prompt() const;
    void f_BuildFlash(const sMomentUiFrame& l_oF, sUiBattle& l_oB) const;
    void f_Sound(const char* l_pszKey) const;
    void f_Feel(const char* l_pszMoment) const;
};

}  // namespace toms
