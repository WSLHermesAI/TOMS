// ultimate_show.h -- a boss's ultimate (docs/gameplay/56_BOSS_ULTIMATES.md): its own animation, effects, sounds and camera, by time.
//
//   data/boss_ultimates.json
//     "hitMs", "ms"     when it lands, and when its show is over (the same for all: a fight's times do not depend on which boss)
//     "cameras":   {<name>: [{"at": ms the cut comes, "on": 0 the boss .. 1 the hero, "from": [degrees, metres, metres up], "to": [...],
//                   "look": [0 the boss .. 1 the hero, height], "lookTo": [...], "fov": [from, to]}]}
//                   degrees: round "on", 0 from the boss toward the hero, more to the side the stage is seen from. Metres: for a 3 m boss
//     "ultimates": {<move>: {"clip", "camera", "mirror", "light": [r, g, b],
//                   "fx": [{"fx", "at", "where": ultimate_where, "flat", "up", "scale", "count", "overMs"}], "sounds": [{"sound", "at"}]}}
//
// Pure logic: no drawing, no fight. The battle makes it once, starts it as a boss's ultimate goes off, steps it on real time, plays what
// its callback says and asks it for the view and the light.
#pragma once

#include "json_fwd.h"

#include <glm/glm.hpp>

#include <functional>
#include <map>
#include <string>
#include <vector>

namespace toms {

enum class eUltimateWhere { Foe, Hero, Way, Sky };

struct sUltimateCue {
    std::string m_strName;                 // an effect of ultimates.particle, or a sound's key
    bool m_bSound = false;
    eUltimateWhere m_eWhere = eUltimateWhere::Foe;
    bool m_bFlat = false;                  // lies on the ground
    float m_fUp = 0.0f;                    // a share of the height there
    float m_fScale = 1.0f;
    float m_fShare = 0.0f;                 // Way: 0 at the boss .. 1 at the hero
    int m_iAtMs = 0;
};

struct sUltimateShot {
    int m_iAtMs = 0;
    float m_fOn = 0.0f;
    glm::vec3 m_v3From{0.0f}, m_v3To{0.0f};      // degrees, metres, metres up
    glm::vec2 m_v2Look{0.0f, 0.5f}, m_v2LookTo{0.0f, 0.5f};
    glm::vec2 m_v2Fov{40.0f};
};

struct sUltimateDef {
    std::string m_strClip, m_strCamera;
    bool m_bMirror = false;
    glm::vec3 m_v3Light{1.0f};
    std::vector<sUltimateCue> m_vCues;     // by time
};

struct sUltimateScene { glm::vec3 m_v3Foe{0.0f}, m_v3Hero{0.0f}; float m_fFoeTall = 3.0f, m_fHeroTall = 1.8f; };   // where they stand

struct sUltimateView { glm::vec3 m_v3Eye{0.0f}, m_v3Look{0.0f}; float m_fFovYDeg = 40.0f, m_fWeight = 0.0f; };   // weight 0: the battle's own view

class cUltimateShow {
public:
    bool f_Load(const nlohmann::json& l_jFile);                               // false: something in it is wrong (it says what in the log)
    const sUltimateDef* f_Find(const std::string& l_strMove) const;           // null: this move has no show of its own
    const std::map<std::string, sUltimateDef>& f_All() const { return m_mapDefs; }
    const std::map<std::string, std::vector<sUltimateShot>>& f_Cameras() const { return m_mapCameras; }
    int f_HitMs() const { return m_iHitMs; }
    int f_ShowMs() const { return m_iMs; }
    void f_SetOnCue(std::function<void(const sUltimateCue&)> l_fnOnCue) { m_fnOnCue = std::move(l_fnOnCue); }

    // l_iBlowMs: when its clip's blow lands, so that it starts as long before the hit. False: this move has none of its own
    bool f_Start(int l_iFoe, const std::string& l_strMove, int l_iBlowMs = 0);
    void f_Step(int l_iDtMs);
    void f_Stop();                                                            // at once (another fight)
    bool f_On() const { return m_pNow != nullptr; }                           // until its camera is back
    bool f_Waits() const { return m_pNow && m_iNowMs < m_iHitMs; }            // not landed yet: the fight waits
    bool f_Shown() const { return m_pNow && m_iNowMs < m_iMs; }
    int f_Foe() const { return m_pNow ? m_iFoe : -1; }
    int f_NowMs() const { return m_iNowMs; }
    bool f_ClipDue();                                                         // its clip starts now (true once)
    const sUltimateDef& f_Now() const;

    sUltimateView f_View(const sUltimateScene& l_oS) const;
    float f_Light() const;                                                    // 0..1: gathers, flares as it lands, goes out

private:
    std::map<std::string, sUltimateDef> m_mapDefs;
    std::map<std::string, std::vector<sUltimateShot>> m_mapCameras;
    int m_iHitMs = 2600, m_iMs = 3400;
    std::function<void(const sUltimateCue&)> m_fnOnCue;
    const sUltimateDef* m_pNow = nullptr;
    int m_iFoe = -1, m_iNowMs = 0, m_iClipAtMs = 0;
    size_t m_nCue = 0;
    bool m_bClipGiven = false;
};

}  // namespace toms
