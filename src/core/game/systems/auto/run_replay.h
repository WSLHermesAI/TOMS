// run_replay.h -- an auto-play run played back in the game itself, drawn (docs/gameplay/34 §6.2; Q192). The game starts
// a new game with the run's seed and settings and, update after update, carries out the commands its record
// (run_record.h) holds; since a run is repeatable (§4), it goes the same way. A bar at the bottom: play / pause, the
// speed (a slider x0.25 to x32 and its steps), a timeline with the floors (named), fights, talks and the stop marked; a
// click jumps there, and its playhead can be dragged (it shows where and when, and jumps when let go; back: the game
// starts again and runs fast, drawing nothing, up to that moment; a record with saved states starts from the last state
// before it instead, run_states.h). Keys: Space play / pause, Left / Right the floor
// before / after, + / - the speed. While it plays it checks what happens against
// the record; where the game goes another way (its data changed since, a monster tuned) it pauses and says so, and the
// pilot can play on from there with the run's settings.
//
// Its own object (docs/project/12 §8): no game inside. The game asks it each frame how many updates to run
// (f_UpdatesWanted), each update for that update's commands (f_CommandsAt), reports what happened (f_Happened), and
// answers its events (start again; let the pilot play on).
#pragma once
#include "run_record.h"
#include <algorithm>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace toms {

struct sReplayBarFrame {
    int m_iGameMs = 0;
    std::string m_strFloor;
    bool m_bInBattle = false;
};

class cRunReplay {
public:
    // A run's folder (its run.sqlite); the game's version and its data files' hashes now (a difference is said, not refused)
    bool f_Load(const std::string& l_strFolder, const std::string& l_strGameVersion, const nlohmann::json& l_jDataHashes, std::string& l_strErr);
    bool f_Active() const { return m_bActive; }
    void f_End();   // the replay closes (the game goes on as it is)
    const nlohmann::json& f_Run() const { return m_jRun; }
    nlohmann::json f_Profile() const;   // the settings the run was made with
    int f_DtMs() const { return m_iDtMs; }
    const std::string& f_Folder() const { return m_strFolder; }
    const std::vector<std::string>& f_Warnings() const { return m_vWarnings; }

    // ---- driving it (the game)
    int f_Update() const { return m_iUpdate; }                    // the updates done since the run began
    int f_Updates() const { return m_iLastUpdate + 1; }           // the run's length in updates
    bool f_Paused() const { return m_bPaused && m_iSeekTo < 0; }
    void f_SetPaused(bool l_bPaused) { m_bPaused = l_bPaused; }
    bool f_Seeking() const { return m_iSeekTo >= 0; }
    int f_SeekTarget() const { return m_iSeekTo; }   // where a jump goes (-1: none)
    // A jump is made off screen (docs/gameplay/34 §6.2): nothing of the game is drawn and nothing heard while the game
    // runs up to that moment; this is shown instead, a waiting circle with how far it has come (any host: the game's or
    // the battle editor's).
    void f_DrawJumping(float l_fScreenW, float l_fScreenH, float l_fUiScale) const;
    // How many updates to run in a frame of l_iFrameMs real time (by the speed; a seek: as many as it can)
    int f_UpdatesWanted(int l_iFrameMs);
    // The commands of the update about to run (then it counts it)
    std::vector<sAutoCmd> f_CommandsAt();
    // What the game saw happen at this update (a floor, a fight, its end, a level): checked against the record
    void f_Happened(const sRecEvent& l_oE);
    bool f_Diverged() const { return !m_strDiverged.empty(); }
    const std::string& f_DivergedWhy() const { return m_strDiverged; }
    void f_GoOnAnyway() { m_strDiverged.clear(); m_nKeyAt = m_vKey.size(); m_bPaused = false; }   // the record on, unchecked
    void f_PilotPlaysOn() { if (m_fnPilot) m_fnPilot(); }   // the pilot plays on from here (the game answers)
    // the game starts again (a jump back): the replay's own place goes back to 0
    void f_Restarted();
    // the game was put back to a saved state (run_states.h): the replay's place is that state's update
    void f_RestoredTo(int l_iUpdate);
    // the record's saved states (and, while it plays, those the game makes: §6.7 C)
    cRunStates& f_States() { return m_oStates; }
    const cRunStates& f_States() const { return m_oStates; }
    bool f_RecordHasStates() const { return m_bRecordStates; }   // false: a record made before them (the game keeps its own)

    // ---- its events (the game answers)
    void f_SetOnRestart(std::function<void()> l_fn) { m_fnRestart = std::move(l_fn); }          // start the run again (a jump back)
    // put the game back to a saved state (a jump; then f_RestoredTo): false, it could not (the jump goes the long way)
    void f_SetOnRestore(std::function<bool(const sRecState&)> l_fn) { m_fnRestore = std::move(l_fn); }
    void f_SetOnPilot(std::function<void()> l_fn) { m_fnPilot = std::move(l_fn); }              // the pilot plays on from here
    void f_SetOnClose(std::function<void()> l_fn) { m_fnClose = std::move(l_fn); }
    // ---- the bar (ImGui)
    void f_Draw(const sReplayBarFrame& l_oF, float l_fScreenW, float l_fScreenH);
    // (the bar's click; tests). l_bFromState false: never from a saved state (the check plays the record the long way)
    void f_SeekTo(int l_iUpdate, bool l_bFromState = true);
    float f_Speed() const { return m_fSpeed; }
    void f_SetSpeed(float l_fSpeed) { m_fSpeed = std::clamp(l_fSpeed, 0.25f, 32.0f); }
    void f_SetUiScale(float l_fScale) { m_fUiScale = std::clamp(l_fScale, 0.5f, 4.0f); }   // the bar drawn larger (x2 by default)
    void f_SetCloseLabel(const std::string& l_strLabel) { m_strCloseLabel = l_strLabel; }   // its Close button ("Close", "Runs...")

    // the marks on its timeline (a floor entered, a fight, a talk, the stop): update, kind, text
    struct sMark { int m_iUpdate = 0; std::string m_strKind, m_strText; };
    const std::vector<sMark>& f_Marks() const { return m_vMarks; }

private:
    bool m_bActive = false, m_bPaused = true;
    std::string m_strFolder;
    nlohmann::json m_jRun;
    int m_iDtMs = 33;
    std::map<int, std::vector<sAutoCmd>> m_mapCmds;   // update -> its commands
    std::vector<sRecEvent> m_vKey;                     // the record's floors, fights and their ends, levels: checked in order
    cRunStates m_oStates;
    bool m_bRecordStates = false;
    size_t m_nKeyAt = 0;
    std::vector<sMark> m_vMarks;
    std::vector<std::string> m_vWarnings;
    std::string m_strDiverged;
    int m_iUpdate = 0, m_iLastUpdate = 0, m_iSeekTo = -1;
    float m_fSpeed = 1.0f, m_fCarryMs = 0.0f;
    float m_fUiScale = 2.0f;
    int m_iSeekFrom = 0;                // where the jump began (its progress: from there to m_iSeekTo)
    int m_iDragTo = -1;                 // the timeline held: where it would jump
    std::string m_strCloseLabel = "Close";
    std::function<void()> m_fnRestart, m_fnPilot, m_fnClose;
    std::function<bool(const sRecState&)> m_fnRestore;
};

}  // namespace toms
