// dodge_game.h -- a boss's ultimate is dodged by a small game of its own (docs/gameplay/57_DODGE_GAMES.md), not by stepping off lit cells.
//
//   data/boss_ultimates.json
//     "dodgeRules": {"readMs", "resultMs", "failShare", "runSpeed", "cover"}
//     "ultimates": {<move>: {"dodge": {"kind": "mash", "taps", "ms"}                  tap fast: a shield fills
//                                   | {"kind": "draw", "shapes": [...], "ms"}        trace each sign, corner by corner (gesture.h)
//                                   | {"kind": "hide", "waves", "waveMs"}}}}         run behind a rock before each wave; it breaks
//
// Pure logic: no drawing, no fight. The battle makes it once and starts it as an ultimate is on its way; it steps on real time while the
// fight waits, takes the finger and the keys, and says what happens through one callback. At the end f_Share() is how much of the
// ultimate's damage is left: 0 dodged. In "hide" the last wave is the ultimate itself: he stays where he stands until f_Release().
#pragma once

#include "gesture.h"
#include "json_fwd.h"
#include "screen_size.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace toms {
struct sUiBattle;

enum class eDodgeKind { None, Mash, Draw, Hide };
enum class eDodgePhase { Off, Read, Play, Result };
enum class eDodgeEvent {
    Tap,      // mash: one more
    Corner,   // draw: a corner reached
    Shape,    // draw: a sign done
    Launch,   // hide: the next wave is on its way
    Struck,   // hide: it hit him
    Shelter,  // hide: rock m_iN took it, and breaks
    Result,   // the play is over: m_iN 1 dodged, 0 not
    End,      // the ultimate may come
};

struct sDodgeDef {
    eDodgeKind m_eKind = eDodgeKind::None;
    int m_iMs = 7000, m_iTaps = 30, m_iWaves = 3;
    std::vector<std::string> m_vShapes;
};

struct sDodgeRock { float m_fX = 0.0f; bool m_bBroken = false; int m_iBrokenMs = 0; };   // metres along his lane, 0 where he stood

// What its marks need of the screen (design px)
struct sDodgeUiFrame {
    glm::vec4 m_v4FoeBox{0.0f};
    std::vector<glm::vec2> m_vRocks;                       // the top of each rock; empty: nothing is drawn in 3D
    std::function<std::string(const char*)> m_fnTr;        // a line of text by its key
};

class cDodgeGame {
public:
    bool f_Load(const nlohmann::json& l_jFile);            // boss_ultimates.json; false: something in it is wrong (said in the log)
    const sDodgeDef* f_Find(const std::string& l_strMove) const;
    void f_SetOnEvent(std::function<void(eDodgeEvent, int)> l_fnOn) { m_fnOn = std::move(l_fnOn); }

    bool f_Start(int l_iFoe, const std::string& l_strMove, uint32_t l_uSeed, int l_iExtraMs = 0);   // extra: he was warned of it
    void f_SetScreen(const glm::vec2& l_v2Size);           // design px; a sign half drawn starts again on a screen of another shape
    void f_SetLane(float l_fMiddleX, float l_fPerMetre) { m_fLaneX = l_fMiddleX; m_fLanePx = l_fPerMetre; }   // hide: his lane on the screen
    void f_Step(int l_iDtMs);                              // every frame, also after it (he runs back)
    void f_Stop();                                         // at once: another fight

    // ---- his answer
    void f_Pointer(int l_iPhase, float l_fX, float l_fY);  // 0 down, 1 moved, 2 up
    void f_Keys(const glm::ivec2& l_v2Dir, const glm::vec2& l_v2Stick, bool l_bConfirm);   // each frame, as they are held
    void f_Press();                                        // confirm or the guard button: a tap, or the next corner
    void f_AutoAnswer(bool l_bOk);                         // auto-play: over now, done or failed
    bool f_WaitsAnswer() const { return m_ePhase == eDodgePhase::Play; }

    // ---- how it stands
    bool f_On() const { return m_ePhase != eDodgePhase::Off; }
    eDodgePhase f_Phase() const { return m_ePhase; }
    eDodgeKind f_Kind() const { return m_oDef.m_eKind; }   // also after it, until the next one
    bool f_Hiding() const { return f_On() && m_oDef.m_eKind == eDodgeKind::Hide; }
    int f_Foe() const { return f_On() ? m_iFoe : -1; }
    float f_Progress() const;                              // 0..1
    float f_TimeLeft() const;                              // 1..0: this play's, or this wave's
    float f_Share() const { return m_fShare; }
    int f_Taps() const { return m_iTaps; }
    const cShapeTrace& f_Trace() const { return m_oTrace; }

    // ---- hide: the place
    float f_HeroX() const { return m_fHeroX; }             // metres along his lane
    int f_Moving() const { return m_iMoving; }             // -1, 0, 1: the way he runs
    float f_RunSpeed() const { return m_fRunSpeed; }
    bool f_Away() const { return m_bStays || m_fHeroX != 0.0f; }
    void f_Release() { m_bStays = false; }                 // the ultimate has struck: he goes back, the rocks sink
    void f_BreakShelter();                                 // ...and the rock he stood behind breaks
    const std::vector<sDodgeRock>& f_Rocks() const { return m_vRocks; }
    float f_RocksUp() const { return m_fUp; }              // 0 in the ground .. 1 standing
    int f_RockAt(float l_fX) const;                        // the rock that shelters this place; -1: none
    int f_Wave() const { return m_iWave; }

    void f_BuildUi(const sDodgeUiFrame& l_oF, sUiBattle& l_oB) const;   // dodge_game_ui.cpp

private:
    std::map<std::string, sDodgeDef> m_mapDefs;
    int m_iReadMs = 1300, m_iResultMs = 600;
    float m_fFailShare = 0.45f, m_fRunSpeed = 5.5f, m_fCover = 0.62f;
    std::function<void(eDodgeEvent, int)> m_fnOn;

    sDodgeDef m_oDef;
    eDodgePhase m_ePhase = eDodgePhase::Off;
    int m_iFoe = -1, m_iMs = 0, m_iTotalMs = 0;            // in this phase (hide: in this wave); since it began
    float m_fShare = 1.0f;
    glm::vec2 m_v2Screen{g_fDefaultW, g_fDefaultH};
    bool m_bConfirmWas = true;
    int m_iTaps = 0, m_iTapMs = 1000;                      // the last tap, so long ago
    glm::vec2 m_v2Tap{0.0f};
    size_t m_nShape = 0;
    cShapeTrace m_oTrace;
    std::vector<glm::vec2> m_vStroke;
    std::vector<sDodgeRock> m_vRocks;
    float m_fUp = 0.0f, m_fHeroX = 0.0f, m_fWantX = 0.0f, m_fKeyX = 0.0f;
    float m_fLaneX = g_fDefaultW * 0.5f, m_fLanePx = 100.0f;
    bool m_bWant = false, m_bStays = false, m_bLaunched = false;
    int m_iWave = 0, m_iHits = 0, m_iMoving = 0;

    void f_Say(eDodgeEvent l_eE, int l_iN = 0) const { if (m_fnOn) m_fnOn(l_eE, l_iN); }
    void f_Finish(float l_fShare);
    void f_BeginShape();
    void f_Steps(int l_iSteps);
    void f_StepHide(int l_iDtMs);
    void f_Run(float l_fMaxM);
};

}  // namespace toms
