// boss_show.h -- how a boss arrives and how it changes in the fight (docs/gameplay/42_MODERN_BATTLE.md section 7).
//
//   battle.json feelFx "bossIntro" "entrances": {<name>: {"from": [x, y, z] in its heights, "leanDeg", "landAt": 0..1 of the
//     arrival (revealMs), "fall": true (faster and faster) or it slows down, "shakePx", "fx", "sound" as it lands}}
//     enemies.json "entrance" names one; "again": {"ms", "revealMs"}: the introduction from the second meeting on
//   enemies.json "events" ... "do": [{"phase": {"title": text key, "learn": [{"id", "chance"}], "glow": [r, g, b], "moon": x,
//     "fx": effect}}]: a second phase: a short scene, new moves, its own light and a dimmer moon until the fight ends
//
// Pure logic: where it stands, what is due. The battle makes it once, asks it each frame and plays what it answers.
#pragma once

#include <json.hpp>
#include <glm/vec3.hpp>

#include <set>
#include <string>
#include <utility>

namespace toms {

struct sEntrancePose {
    glm::vec3 m_v3Off{0.0f};      // from its mark, in its heights
    float m_fLeanDeg = 0.0f;
};

struct sPhaseLook {
    bool m_bOn = false;
    glm::vec3 m_v3Glow{0.0f};     // a light of this colour at the boss
    float m_fMoon = 1.0f;         // times the place's main light
};

class cBossShow {
public:
    void f_SetRules(const nlohmann::json& l_jBossIntro);
    void f_Start();                                                          // a new fight: no entrance, no phase

    // ---- its arrival
    void f_Meet(const std::string& l_strBoss, const std::string& l_strEntrance);
    bool f_MetBefore() const { return m_bAgain; }                            // this session: its introduction is short, a tap ends it
    const std::set<std::string>& f_Met() const { return m_setMet; }         // the bosses met: kept in a run's saved state (doc 34 §6.7),
    void f_SetMet(std::set<std::string> l_setMet) { m_setMet = std::move(l_setMet); }   // or an introduction takes another time there
    bool f_Falls(const std::string& l_strEntrance) const;                    // from the sky: it is not seen before it comes
    const nlohmann::json& f_Row() const { return m_jRow; }                   // this arrival's; null: none of its own
    int f_IntroMs(int l_iMs) const;                                          // how long this time
    int f_RevealMs(int l_iMs) const;
    sEntrancePose f_Pose(float l_fT) const;                                  // l_fT: 0 the arrival starts .. 1 it is over
    const nlohmann::json* f_Lands(float l_fBefore, float l_fAfter) const;    // it touches the ground between the two: its row

    // ---- its phases
    void f_Queue(int l_iFoe, const nlohmann::json& l_jPhase);                // waits for a quiet moment (the blow that did it lands first)
    int f_Waiting() const { return m_iFoe; }                                 // whose phase waits; -1: none
    nlohmann::json f_Take();                                                 // it begins now: its look is on
    const sPhaseLook& f_Look() const { return m_oLook; }

private:
    nlohmann::json m_jEntrances = nlohmann::json::object(), m_jRow, m_jPhase;
    std::set<std::string> m_setMet;
    bool m_bAgain = false;
    int m_iAgainMs = 0, m_iAgainRevealMs = 0;
    int m_iFoe = -1;
    sPhaseLook m_oLook;
};

}  // namespace toms
