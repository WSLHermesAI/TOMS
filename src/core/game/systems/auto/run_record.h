// run_record.h -- auto-play's play record (docs/gameplay/34 §6; the owner, Q192): one SQLite file a run, run.sqlite, in the
// run's folder. It holds the game's version and its own format version, the settings and seed it ran with, every command
// the pilot gave (by game update), what happened (floors, fights, hits, level-ups, items, talks, the stop), the game's
// state now and then (a save), and the floors' summary. The replay (run_replay.h) plays a record back in the game.
//
// Its own object (docs/project/12 §8): no game inside. The game hands it what to write (cGame::f_AutoRecord*, game_auto.cpp)
// and reads a record back through it for a replay. Writes go in one transaction, committed by f_Flush (each game minute)
// and f_Close, so a run that hangs still leaves a record that opens.
//
// Tables:
//   run        (key TEXT, value TEXT)                       format, game, profile (JSON), seed, dtMs, design, data, stop...
//   inputs     (upd, ms, kind, dx, dy, arg, ok, item)       a pilot command at an update (eAutoCmd as its number);
//                                                           a battle command: dx is what it picked (eAutoBattleDo)
//   events     (upd, ms, kind, floor, x, y, a, b, text)     floor / fight / fightEnd / hit / levelUp / item / talk / stop ...
//   snapshots  (upd, ms, floor, state)                      the run's save (JSON) at each floor and every 30 s of game time
//   summary    (floor, data)                                one row a floor visit (the result's "floors", JSON)
//   states     (upd, ms, floor, state)                      the game's whole state every 5 game minutes, where a replay's
//                                                           jump starts (run_states.h, §6.7; a record made before has none)
#pragma once
#include "auto_pilot.h"   // sAutoCmd
#include "run_states.h"   // sRecState
#include <json.hpp>
#include <string>
#include <vector>

struct sqlite3;
struct sqlite3_stmt;

namespace toms {

// What an auto-play record keeps (run_record.h, docs/gameplay/34 §6): the kinds of its "events" rows
namespace rec_event {
inline constexpr const char g_pszFloor[]    = "floor";      // name-ok; a floor entered (x, y: the hero)
inline constexpr const char g_pszFight[]    = "fight";      // name-ok; a fight began (text: its monsters; a: the hero's HP)
inline constexpr const char g_pszFightEnd[] = "fightEnd";   // name-ok; it ended (a: HP lost, b: EXP; text: won / lost)
inline constexpr const char g_pszHit[]      = "hit";        // name-ok; a hit (a: damage, b: HP after; text: who -> whom)
inline constexpr const char g_pszBattle[]   = "battle";     // name-ok; another battle event (text: its kind and who)
inline constexpr const char g_pszLevelUp[]  = "levelUp";    // name-ok; a: the new level
inline constexpr const char g_pszItem[]     = "item";       // name-ok; an item used (text: its id)
inline constexpr const char g_pszTalk[]     = "talk";       // name-ok; a dialogue opened
inline constexpr const char g_pszStop[]     = "stop";       // name-ok; the run stopped (text: why)
}  // namespace rec_event

struct sRecInput {
    int m_iUpdate = 0, m_iGameMs = 0;
    sAutoCmd m_oCmd;
};
struct sRecEvent {
    int m_iUpdate = 0, m_iGameMs = 0;
    std::string m_strKind;      // toms::rec_event (game_names.h)
    std::string m_strFloor;
    int m_iX = -1, m_iY = -1;   // a tile (a fight's monster, the hero), -1 none
    int m_iA = 0, m_iB = 0;     // its numbers: a hit's damage and HP after, a fight's HP lost and EXP, a level ...
    std::string m_strText;      // its words: the monsters, the item, who hit whom
};
struct sRecSnapshot {
    int m_iUpdate = 0, m_iGameMs = 0;
    std::string m_strFloor;
    nlohmann::json m_jState;
};

class cRunRecord {
public:
    static constexpr int g_iFormat = 1;   // this file's own version: a record of another format is refused with its reason

    cRunRecord() = default;
    ~cRunRecord();
    cRunRecord(const cRunRecord&) = delete;
    cRunRecord& operator=(const cRunRecord&) = delete;

    // ---- writing (a run)
    // A new record at l_strPath (an old one there is replaced); l_jRun: its "run" rows (game, profile, seed, dtMs, ...)
    bool f_Create(const std::string& l_strPath, const nlohmann::json& l_jRun, std::string& l_strErr);
    void f_SetRun(const std::string& l_strKey, const nlohmann::json& l_jValue);
    void f_Input(int l_iUpdate, int l_iGameMs, const sAutoCmd& l_oC);
    void f_Event(const sRecEvent& l_oE);
    void f_Snapshot(int l_iUpdate, int l_iGameMs, const std::string& l_strFloor, const nlohmann::json& l_jState);
    void f_State(const sRecState& l_oS);   // the game's whole state (run_states.h)
    void f_Summary(const nlohmann::json& l_jFloors);   // the floors (replaces what was written before)
    void f_Flush();                                  // commit what is written so far
    void f_Close();
    bool f_Writing() const { return m_pDb != nullptr && m_bWriting; }

    // ---- reading (a replay, the report)
    bool f_Open(const std::string& l_strPath, std::string& l_strErr);   // false: not a record, or another format
    nlohmann::json f_Run() const { return m_jRun; }                     // every "run" row (values parsed as JSON)
    std::vector<sRecInput> f_Inputs() const;
    std::vector<sRecEvent> f_Events() const;
    std::vector<sRecSnapshot> f_Snapshots() const;   // (states included)
    std::vector<sRecState> f_States() const;         // (none in a record made before them)
    nlohmann::json f_SummaryJson() const;

    static std::string f_CmdName(eAutoCmd l_eK);   // for run.txt-like lines and the replay bar

private:
    sqlite3* m_pDb = nullptr;
    bool m_bWriting = false;
    nlohmann::json m_jRun = nlohmann::json::object();
    sqlite3_stmt* m_pInput = nullptr;
    sqlite3_stmt* m_pEvent = nullptr;
    sqlite3_stmt* m_pSnap = nullptr;
    sqlite3_stmt* m_pState = nullptr;
    bool f_Exec(const char* l_pszSql);
    void f_Begin();
};

}  // namespace toms
