// town_labels.h -- where words can stand over the 3D town (docs/gameplay/39_TOWN_3D.md §4.4): the places' signs, the people's names and
// words, none over another, none under the panels and buttons, all whole on the canvas, whatever its size and way up.
// Made each frame for the canvas; what is asked for first gets its place first. Sizes are main.rcss's. No game
// (unit.town_test).
#pragma once

#include <glm/glm.hpp>

#include <vector>

namespace toms {

class cTownLabels {
public:
    cTownLabels(const glm::vec2& l_v2Canvas, bool l_bPhone);

    // at: the middle of its lower edge; moved a little when that is taken. False: no room near (at stays)
    bool f_Sign(glm::vec2& l_v2At);     // a place
    bool f_Mark(glm::vec2& l_v2At);     // "you"
    bool f_Name(glm::vec2& l_v2At, bool l_bMust);   // a person's name; must: one who waits for the hero, room is looked for farther off
    bool f_Say(glm::vec2& l_v2At);      // a person's words

private:
    struct sBox { glm::vec2 m_v2From{0.0f}, m_v2To{0.0f}; };
    bool f_Place(glm::vec2& l_v2At, const glm::vec2& l_v2Size, int l_iSteps, bool l_bAside, bool l_bDown);
    glm::vec2 m_v2Canvas;
    float m_fBig;                       // a phone's words are half as big again
    std::vector<sBox> m_vTaken;
};

}  // namespace toms
