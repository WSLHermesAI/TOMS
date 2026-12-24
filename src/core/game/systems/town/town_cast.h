// town_cast.h -- the town's people who have a 3D figure (docs/gameplay/40_TOWN_PEOPLE.md §4, docs/engine/29_3D_HERO.md §9): each one's actor
// (actors3d.json, named by their "actor" in town_people.json) stood where they walk and playing what they do. All of
// them play the same clips; a person's own file is only their model. cTownCrowd keeps one and paints the others.
#pragma once

#include "game_fwd.h"

#include <glm/glm.hpp>

#include <memory>
#include <string>
#include <vector>

namespace toms {

class cActor3D;
struct sTownWalker;

class cTownCast {
public:
    cTownCast();
    ~cTownCast();

    void f_Count(size_t l_nPeople);    // so many people: the actors of before are dropped
    // One frame of one person; false: no figure, or its files are not here yet (the picture is painted)
    bool f_Draw(cActorCast& l_oCast, cIRenderer* l_pRen, size_t l_nWho, const std::string& l_strActor, const sTownWalker& l_oW, float l_fHeight, double l_dClockMs);
    static std::string f_ClipFor(const sTownWalker& l_oW);

private:
    struct sOne { std::unique_ptr<cActor3D> m_upActor; double m_dClockMs = -1.0; float m_fStep = 0.0f; float m_fPace = 0.0f; };
    std::vector<sOne> m_vOnes;
};

}  // namespace toms
