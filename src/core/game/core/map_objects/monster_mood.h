// monster_mood.h -- a monster standing on the map has a character of its own (docs/gameplay/44_FLOOR_SCENERY.md §6): a little
// bigger or smaller, a shade of its own, breathing and hopping in its own time, and now and then a sign over its head (asleep,
// singing, in love, angry); one the hero comes near is startled. Only the picture: chosen by a hash, the same each time.
#pragma once

#include <cstdint>

class cIRenderer;

namespace toms {

enum class eEmote { None, Sleep, Song, Heart, Dots, Anger, Sweat };

struct sMonsterMood {
    float m_fScale = 1.0f;                 // times its size, always the same
    float m_fWide = 1.0f, m_fHigh = 1.0f;  // now: breathing, squashed as it lands
    float m_fHop = 0.0f;                   // up from its feet, a share of its height
    float m_arrTint[4] = {1, 1, 1, 1};
    eEmote m_eEmote = eEmote::None;
    float m_fEmoteT = 0.0f;                // 0..1: through the sign's time
};

sMonsterMood f_MonsterMood(uint32_t l_uHash, double l_dClockMs, bool l_bHeroNear);
// The sign over a head: its lower edge's middle, one dot's size, 0..1 through its time
void f_DrawEmote(cIRenderer* l_pRen, eEmote l_eE, float l_fMidX, float l_fBottomY, float l_fDot, float l_fT);
// A blade's cut across a rect, from its upper left to its lower right: 0..1 through it (a quick kill, docs/gameplay/58)
void f_DrawSlash(cIRenderer* l_pRen, float l_fX, float l_fY, float l_fW, float l_fH, float l_fT);

}  // namespace toms
