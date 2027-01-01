// key_finger.h -- a finger moved by keys (docs/gameplay/46_CONTROLS.md §3; the owner, 2026-12-26: "playable with a gamepad"):
// the battle's plays are made for a finger (touch_play.h, attack_moment.h). Here the directions, the confirm button and a stick
// become that finger's presses, moves and lifts, so every play is judged by the same rules:
//   - a way to swipe: that direction (two at once: a slant); a shape to draw: confirm draws the one asked for;
//   - tap, mash: confirm; a shape to trace: confirm goes to the next corner;
//   - spots to tap in order: the directions move a ring from one to another, confirm taps it;
//   - a bow: hold confirm to pull, the directions steer, let go to shoot;
//   - circles round a ring: the stick, or the directions one after another.
//
// Pure logic: it is handed the play and gives back the finger through a callback.
#pragma once

#include "screen_size.h"

#include <glm/glm.hpp>

#include <functional>
#include <string>
#include <vector>

namespace toms {

class cTouchPlay;
struct sAttackMomentState;

struct sKeyFingerFrame {
    glm::ivec2 m_v2Dir{0};             // the directions held: -1, 0, 1 (y down)
    glm::vec2 m_v2Stick{0.0f};         // a gamepad's stick, -1..1 (y down)
    bool m_bConfirm = false;           // held
    bool m_bShowRing = false;          // he plays by keys: the spot confirm would tap is shown
    int m_iDtMs = 0;
    glm::vec2 m_v2Middle{g_fDefaultW * 0.5f, g_fDefaultH * 0.5f};   // where a swipe with no place of its own is drawn (design px)
};

class cKeyFinger {
public:
    using tPointer = std::function<void(int, float, float)>;   // 0 down, 1 moved, 2 up (design px)

    // The play running now. True: the directions and confirm are the play's, nothing else takes them.
    bool f_Play(const sKeyFingerFrame& l_oF, const cTouchPlay& l_oP, const tPointer& l_fnPointer);
    // A monster's attack to answer
    bool f_Moment(const sKeyFingerFrame& l_oF, const sAttackMomentState& l_oM, const tPointer& l_fnPointer);
    void f_Idle(const sKeyFingerFrame& l_oF);              // no play: what is held now is no press for the next one
    bool f_Ring(glm::vec2& l_v2At) const { l_v2At = m_v2Ring; return m_bRing; }   // the spot the ring is on (spots to tap)

private:
    struct sPress { bool m_bConfirm = false, m_bLetGo = false, m_bWay = false; glm::ivec2 m_v2Way{0}; };
    sPress f_Edges(const sKeyFingerFrame& l_oF);
    static void f_Stroke(const std::vector<glm::vec2>& l_vPts, const tPointer& l_fnPointer);
    static void f_Swipe(const glm::vec2& l_v2From, const glm::ivec2& l_v2Way, const tPointer& l_fnPointer);
    void f_Bow(const sKeyFingerFrame& l_oF, const sPress& l_oE, const cTouchPlay& l_oP, const tPointer& l_fnPointer);
    void f_Spots(const sPress& l_oE, const cTouchPlay& l_oP, const tPointer& l_fnPointer);
    void f_Spin(const sKeyFingerFrame& l_oF, const cTouchPlay& l_oP, const tPointer& l_fnPointer);

    bool m_bConfirmWas = false;
    glm::ivec2 m_v2DirWas{0}, m_v2Gather{0};
    int m_iGatherMs = -1;              // a direction went down: a second one may follow (a slant); -1: none
    bool m_bDown = false;              // the finger is down (a bow's pull, a circle)
    glm::vec2 m_v2At{0.0f}, m_v2From{0.0f}, m_v2Steer{0.0f};
    float m_fAngle = 0.0f;
    bool m_bRing = false;
    int m_iRing = -1;
    glm::vec2 m_v2Ring{0.0f};
};

}  // namespace toms
