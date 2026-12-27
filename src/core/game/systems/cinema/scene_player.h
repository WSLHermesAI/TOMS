// scene_player.h -- a cinematic playing (docs/gameplay/48_CINEMATIC_STORY.md §5.1): which step, its time, what is due now, what it waits for
// (a key, an answer, a play in time, the fight), and skipping. No drawing and no game: what is due goes out as events.
//
// Every cue goes out exactly once, in its order, also when the player presses fast or skips: a step left early first runs what
// is left of it, "quick" (no sounds, no effects), so people stand where they should and the story gives what it gives.
#pragma once

#include "scene_book.h"

#include <functional>
#include <string>
#include <utility>

namespace toms {

enum class eSceneState { Off, Running, Key, Choice, Play, Fight };

struct sScenePlayerEvents {
    std::function<void(const sSceneCue&, bool)> m_fnCue;          // the cue; quick
    std::function<void(int, bool)> m_fnQuick;                     // so many ms went by unseen: the people move on (quick)
    std::function<void(const sSceneStep&)> m_fnStep;              // a step begins
    std::function<void(const sSceneStep&)> m_fnFight;
    std::function<void()> m_fnEnd;
    std::function<std::string(const nlohmann::json&)> m_fnText;   // a line in the player's language
};

class cScenePlayer {
public:
    void f_Start(sScene l_oScene, int l_iStep, sScenePlayerEvents l_oEvents);
    void f_Stop();                    // off, without an end
    void f_Update(int l_iMs);

    void f_Press();                   // a key, a click: the whole line, then on
    void f_MoveChoice(int l_iDir);
    void f_Choose(int l_iWhich);      // -1: the marked one
    void f_Skip();                    // to the next answer or fight, or to the end
    void f_FightWon();
    void f_SeekTo(int l_iMs);         // (the editor) on to this moment of the step, quick

    bool f_On() const { return m_eState != eSceneState::Off; }
    eSceneState f_State() const { return m_eState; }
    const sScene& f_Scene() const { return m_oScene; }
    const sSceneStep* f_Step() const { return f_On() && m_iStep < (int)m_oScene.m_vSteps.size() ? &m_oScene.m_vSteps[(size_t)m_iStep] : nullptr; }
    int f_StepIndex() const { return m_iStep; }
    int f_TimeMs() const { return m_iMs; }

    // ---- the words now
    const nlohmann::json& f_Line() const { return m_jLine; }       // its cue; null: nobody speaks
    std::string f_Shown() const;                                   // as much of it as has been typed
    bool f_LineWhole() const { return (int)m_fTyped >= m_iLineLong; }
    bool f_KeyMark() const;                                        // "press a key" shows
    int f_Choice() const { return m_iChoice; }
    float f_PlayShare() const;                                     // the play's mark, 0..1 of its way
    std::pair<float, float> f_PlayGood() const;                    // where it is good: from, to

    static int f_ReadMs(const std::string& l_strText);             // how long a line needs to be read

private:
    void f_Enter(int l_iStep);
    void f_Leave(const nlohmann::json& l_jBranch);                 // the branch's story, then its "next", else the step's
    void f_RunTo(int l_iMs, bool l_bQuick);
    void f_Fire(bool l_bQuick);
    void f_Wait();
    bool f_MoreWords() const;
    void f_PlayDone(bool l_bGood);

    sScene m_oScene;
    sScenePlayerEvents m_oEvents;
    eSceneState m_eState = eSceneState::Off;
    int m_iStep = 0, m_iMs = 0, m_iWaitMs = 0;
    size_t m_nNext = 0;               // the next cue of the step
    nlohmann::json m_jLine;
    std::string m_strLine;
    int m_iLineLong = 0, m_iLineMs = 0;   // its letters; how long it has been there
    float m_fTyped = 0.0f;
    int m_iChoice = 0;
};

}  // namespace toms
