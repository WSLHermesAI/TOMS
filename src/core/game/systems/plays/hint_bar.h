// hint_bar.h -- the twin daggers' bar (docs/gameplay/54_TWIN_DAGGERS.md; the owner, 2026-12-31): a marker runs along a row of hints. Each hint asks, at random, for a swipe one of 8 ways or for a plain click. Answered while the marker is on it, it is right at
// once (a swipe as soon as the finger has gone far enough, not when it lifts). A wrong answer, or a hint the marker has passed, is a
// miss; what a miss does belongs to its user (touch_play.h: the attack stops). An answer before the hint's time does nothing.
// The marker takes less and less time from one hint to the next ("quicken", the owner, 2027-01-02), the hints drawn as close as they come.
//
// Pure: time in ms, positions in design pixels; no Game dependency.
#pragma once
#include <glm/glm.hpp>

#include <cstdlib>
#include <random>
#include <vector>

namespace toms {

struct sHintBarSettings {
    int m_iLeadMs = 1000;        // from the start to the first hint
    int m_iStepMs = 660;         // from the first hint to the second
    float m_fQuicken = 1.0f;     // ...and each step after that this many times the one before it (1: evenly)
    int m_iMinStepMs = 320;      // never shorter than this
    int m_iWindowMs = 190;       // a hint takes its answer this long before and after the marker is on it
    int m_iPerfectMs = 75;       // ...and this near is perfect
    float m_fTapShare = 0.35f;   // this share of the hints only want a click
    float m_fSwipePx = 45.0f;    // a finger gone this far is a swipe
    float m_fTolerance = 0.5f;   // radians off the way asked for that still count
};

class cHintBar {
public:
    enum class eAnswer { None, Right, Perfect, Wrong };
    struct sHint { int m_iAtMs = 0, m_iWindowMs = 0; bool m_bTap = false; int m_iDir = 0; };   // m_iDir: 0..7 (x 45 degrees, 0 = right, clockwise)

    void f_Start(int l_iCount, const sHintBarSettings& l_oS, std::mt19937& l_oRng);
    // The time. True: the hint due has passed unanswered (a miss); the next one is due.
    bool f_Update(int l_iDtMs);
    // The finger: 0 down, 1 moved, 2 up. What it came to for the hint due (None: nothing yet, or too early).
    eAnswer f_Pointer(int l_iPhase, glm::vec2 l_v2At);
    void f_LetGo() { m_bHeld = false; }
    // The fight goes on after a wait: the hint due is at least this far ahead, and those after it with it
    void f_GiveTime(int l_iMs);

    const std::vector<sHint>& f_Hints() const { return m_vHints; }
    int f_Next() const { return m_iNext; }                      // the hint due
    bool f_Done() const { return m_iNext >= (int)m_vHints.size(); }
    bool f_Open() const;                                        // the marker is on the hint due
    float f_At(int l_iK) const;                                 // a hint's place on the bar, 0..1
    float f_Marker() const;                                     // the marker's
    float f_LastAngle() const { return m_fAngle; }              // the last swipe's way, degrees

private:
    eAnswer f_Judge(bool l_bTap, int l_iAnsweredMs);
    float f_Place(int l_iMs) const;
    bool f_Near(int l_iMs) const { return std::abs(l_iMs - m_vHints[(size_t)m_iNext].m_iAtMs) <= m_vHints[(size_t)m_iNext].m_iWindowMs; }   // in the window of the hint due

    sHintBarSettings m_oS;
    std::vector<sHint> m_vHints;
    int m_iMs = 0, m_iNext = 0, m_iDownMs = 0;
    bool m_bHeld = false;
    glm::vec2 m_v2From{0.0f};
    float m_fAngle = 0.0f;
};

}  // namespace toms
