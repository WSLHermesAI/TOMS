// hero_blow.h -- what one blow of the hero shows as it touches the monster (docs/gameplay/42 §6.1): made when the player swipes or
// lets go, shown by cBattleSystem::f_LandBlow. When it lands: blow_queue.h.
#pragma once

#include <string>

namespace toms {

struct sHeroBlow {
    int m_iFoe = -1, m_iDamage = 0;
    std::string m_strStyle;                      // the number's look (toms::pop_style), and how hard it is knocked back
    bool m_bNumber = true;
    std::string m_strFeel;                       // battle.json "feel": its freeze, shake and sound
    std::string m_strFx;                         // effects of battle.particle: the weapon's hit...
    std::string m_strSpray;                      // ...the combo's spray
    float m_fSprayScale = 1.0f;
    std::string m_strSlash;                      // ...the cut, along the swipe
    float m_fSlashScale = 1.0f, m_fSlashDeg = 0.0f;
    std::string m_strBurst;                      // ...the arrow's burst
    float m_fBurstScale = 1.0f;
    std::string m_strSound;                      // one more sound
    float m_fPitch = 1.0f, m_fVolume = 1.0f;
    bool m_bArrow = false;                       // an arrow brings it
};

}  // namespace toms
