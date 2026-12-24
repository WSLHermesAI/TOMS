// town_folk.h -- the people in the town's streets (docs/gameplay/40_TOWN_PEOPLE.md §5): each comes out of their house, walks from place to
// place along the roads, stops on the way, works, talks to themselves, chats with somebody they meet, turns to the hero
// who comes near, and goes home and in again. Handed the people's data, the rescue book and the walk map; it draws
// nothing and opens no talk (town_view.h does). Rules only (unit.town_folk_test).
#pragma once

#include "town_people.h"

#include <glm/glm.hpp>

#include <random>
#include <string>
#include <vector>

namespace toms {

class cTownPlan;
class cTownWalkMap;

enum class eTownDoing { Away, Inside, Walk, Pause, Work, Chat, Hero, GoIn };   // Away: not in the town (not rescued, no home)

struct sTownWalker {
    eTownDoing m_eDoing = eTownDoing::Away;
    glm::vec2 m_v2At{0.0f};
    float m_fFace = 0.0f;                         // the way they look: 0 north, clockwise
    float m_fAlpha = 0.0f;                        // fading at the door
    float m_fStep = 0.0f;                         // metres walked: the picture's steps
    std::string m_strMotion;                      // while they work
    const sTownLine* m_pSay = nullptr;            // the words over their head now
    bool m_bNew = false;                          // rescued, not talked to yet
    bool f_Out() const { return m_eDoing != eTownDoing::Away && m_eDoing != eTownDoing::Inside; }

    std::vector<glm::vec2> m_vWay;
    float m_fWait = 0.0f, m_fSayLeft = 0.0f, m_fQuiet = 3.0f, m_fStuck = 0.0f, m_fNoChat = 5.0f, m_fNoGreet = 0.0f, m_fPauseIn = -1.0f, m_fPace = 1.0f;
    int m_iTrips = 0, m_iWork = -1, m_iWith = -1, m_iChat = -1, m_iChatLine = 0;
    glm::vec2 m_v2Door{0.0f};
    size_t m_nLastLine = 0;
};

class cTownFolk {
public:
    static constexpr float m_fTalkNear = 1.9f;    // this near the hero can talk to them

    void f_Seed(uint32_t l_uSeed) { m_oRng.seed(l_uSeed); }
    void f_SetFlag(cRescueBook::tFlag l_fnFn) { m_fnFlag = std::move(l_fnFn); }   // which lines can be said
    // The town entered, or grown while they walk: who is here, their doors. fresh: some are already about; the new ones
    // wait round `meet`, a place before the hero's eyes
    void f_Enter(const sTownPeople& l_oPeople, const cRescueBook& l_oBook, const cTownPlan& l_oPlan, const cTownWalkMap& l_oMap, bool l_bFresh, const glm::vec2& l_v2Meet);
    void f_Update(float l_fDt, const glm::vec2& l_v2Hero);

    const std::vector<sTownWalker>& f_Walkers() const { return m_vWalkers; }   // in sTownPeople's order
    void f_SetAsking(int l_iWho) { m_iAsks = l_iWho; }   // has a request for the hero: out in the streets till it is heard (-1: nobody)
    int f_Out() const;
    int f_Near(const glm::vec2& l_v2Hero) const;   // the nearest one he can talk to, or -1
    void f_Hold(int l_iWho);                       // waits for the hero on his way to them (-1: nobody)
    void f_Met(int l_iWho);                        // the talk is over

private:
    float f_Rand(float l_fA, float l_fB) { return std::uniform_real_distribution<float>(l_fA, l_fB)(m_oRng); }
    const sTownPerson& f_Person(size_t l_nI) const { return m_pPeople->m_vPeople[l_nI]; }
    void f_NextTrip(size_t l_nI);
    void f_GoHome(size_t l_nI);
    void f_Arrive(size_t l_nI);
    void f_Walk(size_t l_nI, float l_fDt, const glm::vec2& l_v2Hero);
    void f_TurnTo(sTownWalker& l_oW, const glm::vec2& l_v2At, float l_fDt) const;
    void f_Say(size_t l_nI, const std::vector<sTownLine>& l_vLines);
    void f_TryChat(size_t l_nI);
    void f_StepChat(size_t l_nI, float l_fDt);
    void f_EndChat(size_t l_nI);

    const sTownPeople* m_pPeople = nullptr;
    const cTownWalkMap* m_pMap = nullptr;
    cRescueBook::tFlag m_fnFlag;
    std::vector<sTownWalker> m_vWalkers;
    std::mt19937 m_oRng{1};
    int m_iHeld = -1, m_iAsks = -1;
};

}  // namespace toms
