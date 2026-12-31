// job_play_hunt.h -- hunting (docs/gameplay/50_TOWN_WORK.md §2.4): a bush rustles, an animal comes out, and the player shoots it before it is
// gone, the quicker the better. Each level has its own animals and leaves less time: they stop for a while, for a moment, or only
// run across. After a shot the next arrow has to be laid on first. Rules: town_work.json "rules" (work_names.h says each).
#pragma once

#include "job_play.h"

#include <glm/glm.hpp>

#include <random>
#include <vector>

namespace toms {

struct sHuntAnimal { const char* m_pszName; float m_fW, m_fH, m_fHop, m_fSteps; };   // its picture (looking right) and size; how high and how often a second it leaps

class cHuntPlay final : public cJobPlay {
public:
    cHuntPlay(const nlohmann::json& l_jRules, uint32_t l_uSeed);

    void f_Tap(float l_fX, float l_fY) override;    // an arrow there
    void f_Press() override;                        // a key: an arrow at the animal, if one is out
    bool f_Over() const override { return m_iDone >= m_iCount && m_fFalls < 0.0f; }
    int f_Score() const override { return m_iPoints / m_iCount; }
    float f_Left() const override;                  // of this animal's time
    std::string f_Count() const override;
    void f_Draw(std::vector<sJobSprite>& l_vOut) const override;

protected:
    void f_Step(float l_fDt) override;

private:
    void f_Next();
    void f_End();
    void f_Shoot(glm::vec2 l_v2To);
    float f_Stays() const { return m_fRunIn + m_fStand + m_fRunOut; }
    bool f_Out() const { return m_iDone < m_iCount && m_fOut >= 0.0f; }
    glm::vec2 f_At() const;                         // the animal's middle
    bool f_Runs() const { return m_fOut < m_fRunIn || m_fOut > m_fRunIn + m_fStand; }

    std::mt19937 m_oRng;
    std::vector<const sHuntAnimal*> m_vKinds;
    const sHuntAnimal* m_pNow = nullptr;
    const sHuntAnimal* m_pFell = nullptr;           // the one hit last
    int m_iCount, m_iDone = 0, m_iPoints = 0, m_iWay = 1, m_iFellWay = 1;   // way: 1 to the right
    float m_fStand0, m_fStand1, m_fRun0, m_fRun1, m_fQuick, m_fReload, m_fWait0, m_fWait1;
    float m_fOut = -1.0f;                           // seconds since it came out; < 0: until it does
    float m_fRunIn = 0.4f, m_fStand = 1.0f, m_fRunOut = 0.4f, m_fStopX = 350.0f, m_fY = 300.0f;
    float m_fClock = 0.0f, m_fShot = 9.0f;          // since the last arrow
    float m_fFalls = -1.0f;                         // since it was hit; -1: none lies there
    glm::vec2 m_v2Aim{350.0f, 250.0f}, m_v2Fell{0.0f};
    bool m_bRustled = false, m_bHit = false;
};

}  // namespace toms
