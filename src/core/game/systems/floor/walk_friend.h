// walk_friend.h -- who climbs along with the hero, walking behind him on a floor (docs/gameplay/49 §6.4: Nia): always on the tile
// he came from, so nobody is ever in his way. An object of its own: the walking view hands it the hero's tile each frame.
#pragma once

#include "walk_hero3d.h"

#include <glm/glm.hpp>

#include <functional>
#include <string>

class cIRenderer;

namespace toms {
class cActorCast;
struct sTowerFriend;

struct sWalkFriendFrame {
    const sTowerFriend* m_pFriend = nullptr;             // null: nobody
    std::string m_strFloor;
    glm::ivec2 m_v2Hero{0};                              // the hero's tile
    float m_fHeroHeight = 1.0f;
    double m_dClockMs = 0.0;
    std::function<bool(int, int)> m_fnFree;              // somebody can stand on this tile (the first place, before he has taken a step)
    std::function<float(float, float)> m_fnGround;       // how high the ground is there
};

class cWalkFriend {
public:
    void f_Draw(cActorCast& l_oCast, cIRenderer* l_pRen, const sWalkFriendFrame& l_oF);
    const glm::ivec2& f_Tile() const { return m_v2At; }

    void f_Follow(const sWalkFriendFrame& l_oF);         // which tile they stand on now (f_Draw calls it)

private:
    cWalkHero3D m_oFigure;
    std::string m_strFloor;
    glm::ivec2 m_v2Hero{0}, m_v2At{0};
};

}  // namespace toms
