// memory_keeper.h -- when the game lets go of what it no longer uses, in the graphics card's memory and in the RAM alike
// (the owner, 2027-01-01; docs/engine/33_MEMORY.md). It only decides: whoever holds things (the resource cache, the actors'
// files, the 3D figures on the card) is told "what was not used for this long" and lets it go.
//
//   * unused for m_dKeepS (5 minutes): let go;
//   * another scene: no waiting. Once it is there, what it does not use goes (all not used since the change);
//   * memory nearly full (m_dFullShare of what the system allows): everything unused goes at once;
//   * still too full after that (m_dAskShare): the player is asked.
// Memory that stays nearly full, or goes up and down around a line, must not make it work all the time (things let go and read
// again, the dialog over and over): one high reading is not enough, each release waits twice as long as the one before, and the
// player is asked again only after it was calm (m_dCalmShare) and m_dAskAgainS went by.
#pragma once

#include <cstdint>
#include <string>

namespace toms {

struct sKeepRules {
    double m_dKeepS = 300.0;       // unused this long: let go
    double m_dFullShare = 0.85;    // used / allowed from here: everything unused goes at once
    double m_dAskShare = 0.95;     // ... and still this after it: the player is asked
    double m_dCalmShare = 0.75;    // under this it is well again (between this and full: nothing starts, nothing is forgotten)
    double m_dAgainS = 30.0;       // still full: the next release after this, then twice as long each time, to m_dKeepS at most
    double m_dAskAgainS = 600.0;   // the player is not asked twice within this
    double m_dSettleS = 3.0;       // a new scene has this long to ask for its things before the others go
};

struct sMemoryUse {
    uint64_t m_u64Used = 0, m_u64Allowed = 0;   // bytes; allowed 0: not known, never full
    double f_Share() const { return m_u64Allowed > 0 ? (double)m_u64Used / (double)m_u64Allowed : 0.0; }
};

enum class eMemoryKind { None, Video, Ram };

// What to do now
struct sMemoryOrder {
    bool m_bCheck = false;         // false: nothing this time
    double m_dIdleS = 0.0;         // let go of what was not used for this long
    bool m_bSceneChanged = false;  // another scene is there: the one before is over
    bool m_bFull = false;          // because memory is nearly full
    eMemoryKind m_eAsk = eMemoryKind::None;   // ask the player: this one is still too full
};

class cMemoryKeeper {
public:
    void f_SetRules(const sKeepRules& l_oR) { m_oRules = l_oR; }
    const sKeepRules& f_Rules() const { return m_oRules; }
    // Each frame; it works once a second. l_dNowS: any steady clock. l_strScene: which scene is on; l_bSceneReady: all of it is loaded.
    sMemoryOrder f_Update(double l_dNowS, const sMemoryUse& l_oVideo, const sMemoryUse& l_oRam, const std::string& l_strScene, bool l_bSceneReady);

private:
    static constexpr double m_dCheckS = 1.0;    // how often it looks
    static constexpr double m_dGraceS = 10.0;   // full: what was used this lately stays (it would soon be read again)
    static constexpr int m_iFullChecks = 3;     // full this many looks in a row: not a passing peak
    static constexpr int m_iOverChecks = 5;     // the same for the question
    static constexpr double m_dLongAgo = -1e9;

    sKeepRules m_oRules;
    std::string m_strScene;
    double m_dNextS = 0.0, m_dChangedS = 0.0;
    double m_dSweptS = m_dLongAgo, m_dAskedS = m_dLongAgo;
    double m_dWaitS = 0.0;         // from the last release to the next one allowed
    double m_dNotCalmS = m_dLongAgo;   // when it was last over the calm line
    int m_iFull = 0, m_iOver = 0;  // looks in a row over each line
    bool m_bChanging = false;
    bool m_bUrgentDone = false;    // the one release that did not wait, for the question's line
    bool m_bMayAsk = true;         // it was calm since the last question
};

}  // namespace toms
