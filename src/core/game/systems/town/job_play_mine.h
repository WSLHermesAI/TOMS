// job_play_mine.h -- digging ore (docs/gameplay/50_TOWN_WORK.md §2.3): several rocks stand at once, each with a marked place to be tapped fast.
// Every tap makes the rock hotter; it must be left alone to cool down, or it blows up and is lost. But a rock left alone also closes
// again, slowly ("decay"): what was tapped is lost bit by bit. Now and then a powder keg stands
// there for a moment: one tap, and every rock bursts open. Rules: town_work.json "rules" (work_names.h says each).
#pragma once

#include "job_play.h"

#include <glm/glm.hpp>

#include <random>
#include <vector>

namespace toms {

class cMinePlay final : public cJobPlay {
public:
    cMinePlay(const nlohmann::json& l_jRules, uint32_t l_uSeed);

    void f_Tap(float l_fX, float l_fY) override;    // a finger: the rock or keg under it
    void f_Press() override;                        // a key: the one the pickaxe is over (the arrows choose it)
    bool f_Over() const override { return m_iGot >= m_iGoal || m_fTime >= m_fSeconds; }
    int f_Score() const override;
    float f_Left() const override;
    std::string f_Count() const override;
    void f_Draw(std::vector<sJobSprite>& l_vOut) const override;

protected:
    void f_Step(float l_fDt) override;

private:
    struct sRock {
        glm::vec2 m_v2At{0.0f}, m_v2Spot{0.0f};     // its middle; the marked place, from there
        float m_fDone = 0.0f;                       // blows felt; left alone it closes again
        int m_iTaps = 0;                            // since the marked place moved
        float m_fHeat = 0.0f, m_fSince = 9.0f;      // 1: it blows up; seconds since the last tap
        float m_fIn = 0.0f;                         // seconds since it began to stand there; < 0: not yet
        float m_fHalves = -1.0f;                    // seconds since the one before burst open; -1: nothing to see
        bool m_bWarned = false;
        bool f_Stands() const { return m_fIn >= 0.0f; }
    };
    void f_Hit(size_t l_nRock);
    void f_Open(sRock& l_oR, bool l_bByKeg);
    void f_LightKeg();
    void f_MoveSpot(sRock& l_oR);
    void f_Choose(int l_iWay);                      // the next rock or keg to that side
    glm::vec2 f_AimAt() const;
    void f_DrawRock(std::vector<sJobSprite>& l_vOut, const sRock& l_oR) const;
    void f_DrawBar(std::vector<sJobSprite>& l_vOut, glm::vec2 l_v2At, float l_fShare, const char* l_pszArt) const;

    std::mt19937 m_oRng;
    std::vector<sRock> m_vRocks;
    std::vector<glm::vec2> m_vKegAt;
    glm::vec2 m_v2Size{0.0f};                       // a rock's
    int m_iTapsEach, m_iSpotTaps, m_iGoal, m_iGot = 0;
    float m_fHeatEach, m_fCool, m_fDecay, m_fSeconds, m_fKegEvery, m_fKegStay;
    float m_fTime = 0.0f, m_fKegIn, m_fKeg = -1.0f, m_fStun = 0.0f, m_fStruck = 9.0f;   // until the next keg, how long this one stands (-1: none), after an explosion, since the last blow
    size_t m_nKeg = 0;
    int m_iAim = 0, m_iWasSteer = 0;                // the rock the pickaxe is over; -1: the keg
};

}  // namespace toms
