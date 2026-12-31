// job_moment.h -- the harder levels' moments in time (docs/gameplay/50 §2.2): now and then a bar comes up, a mark runs over it once,
// and the player taps while it is in the green part, or holds and lets go there. Carrying water it is a stone to step over, picking
// fruit the branch to shake. Rules: town_work.json "moment". A press long before the green part is not meant for it (a finger
// steers too); just before it is too early.
#pragma once

#include "job_play.h"

#include <random>
#include <vector>

namespace toms {

enum class eMoment { None, Good, Perfect, Miss };

class cJobMoment {
public:
    void f_Load(const nlohmann::json& l_jRules, float l_fSeconds, float l_fTail, std::mt19937& l_oRng);   // tail: seconds needed after the last one
    int f_Count() const { return (int)m_vRuns.size(); }
    bool f_Hold() const { return m_bHold; }

    eMoment f_Press();
    eMoment f_Release();
    eMoment f_Step(float l_fDt);                 // Miss: it went by

    bool f_Runs() const;                         // a mark is on its way (also after the answer, to its end)
    bool f_Waits() const { return f_Runs() && !m_bDone; }
    bool f_Held() const { return m_bHeld; }
    float f_Mark() const;                        // 0..1
    float f_At() const { return m_fAt; }
    void f_Draw(std::vector<sJobSprite>& l_vOut, float l_fY) const;

private:
    eMoment f_Judge();
    struct sRun { float m_fFrom = 0.0f, m_fS = 1.0f; };
    std::vector<sRun> m_vRuns;
    size_t m_nNow = 0;
    float m_fTime = 0.0f, m_fAt = 0.8f, m_fHalf = 0.1f, m_fPerfect = 0.4f;
    bool m_bHold = false, m_bHeld = false, m_bDone = false;
};

}  // namespace toms
