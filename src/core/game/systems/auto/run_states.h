// run_states.h -- an auto-play run's saved states (docs/gameplay/34 §6.7, the owner 2026-12-14: "A then C"): every 5 minutes of
// game time, at a quiet moment (walking a floor: no fight, no dialogue, no screen open), the game's whole state is kept in
// the record (run_record.h, its "states" table). A replay's jump starts from the last state before the moment asked for and
// runs off screen only from there, so a jump is short on any computer, a slow one or a phone too.
//
// Its own object (docs/project/12 §8): no game inside. It holds the states (their update, time and JSON), says when the next
// is due, which one a jump starts from, and what differs between two states (the check, --replay-check). The game makes and
// restores a state (game_states.cpp).
#pragma once
#include <json.hpp>
#include <string>
#include <vector>

namespace toms {

struct sRecState {
    int m_iUpdate = 0, m_iGameMs = 0;   // made at the start of this update (before it ran)
    std::string m_strFloor;
    nlohmann::json m_jState;
};

class cRunStates {
public:
    static constexpr int g_iEveryMs = 5 * 60 * 1000;   // one state every 5 minutes of game time (the owner)

    // ---- when to make one (a run, a replay)
    void f_ResetSchedule() { m_iNextMs = g_iEveryMs; }
    bool f_Due(int l_iGameMs) const { return l_iGameMs >= m_iNextMs; }
    void f_Made(int l_iGameMs) { m_iNextMs = l_iGameMs + g_iEveryMs; }   // (a quiet moment late: the next 5 minutes after it)
    int f_NextMs() const { return m_iNextMs; }

    // ---- the states held (in update order)
    void f_Set(std::vector<sRecState> l_vStates);
    void f_Add(sRecState l_oS);                        // in its place; one at the same update is replaced
    void f_Clear() { m_vStates.clear(); }
    size_t f_Count() const { return m_vStates.size(); }
    const std::vector<sRecState>& f_All() const { return m_vStates; }
    const sRecState* f_Before(int l_iUpdate) const;    // the last made at or before this update (nullptr: none)
    const sRecState* f_At(int l_iUpdate) const;        // the one made at this update (nullptr: none)

    // What differs between two states: "path: a / b" lines, at most l_nMax; the keys in l_vIgnore (at any depth) left out
    static std::vector<std::string> f_Diff(const nlohmann::json& l_jA, const nlohmann::json& l_jB, const std::vector<std::string>& l_vIgnore,
                                           size_t l_nMax = 12);

private:
    std::vector<sRecState> m_vStates;
    int m_iNextMs = g_iEveryMs;
};

}  // namespace toms
