// quick_kill.h -- a monster far too weak for the hero, cut down on the map without a battle (docs/gameplay/58_QUICK_KILL.md; the
// owner, 2027-01-02). An object of its own: it says whether a fight is that easy, and keeps the cut's clock and its pictures (the hero's
// step forward, the monster struck and fading, the slash). The game asks the player, gives the win and plays the sounds (its events).
//
// The monsters have no level of their own, so "far weaker" is what their numbers say: a hit or so beats them all, and theirs hardly hurt.
//
// Pure: no Game dependency.
#pragma once
#include "json_fwd.h"

#include <functional>
#include <vector>

namespace toms {

struct sQuickKillRules {
    bool m_bOn = true;
    float m_fHits = 1.5f;     // so many normal hits beat the monster and its company
    float m_fHurt = 0.03f;    // the hardest of them takes at most this share of his HP with a hit
    int m_iCutMs = 260;
    int m_iGoneMs = 520;
};

struct sQuickFoe {
    int m_iHp = 1;
    int m_iTakes = 1;         // what a normal hit of the hero does to it
    int m_iDeals = 1;         // what its plain hit does to him
    bool m_bSpecial = false;  // a boss, a metal body, one with a story in its fight: always a real fight
};

class cQuickKill {
public:
    struct sFoeLook { float m_fAlpha = 1.0f, m_fSide = 0.0f, m_fHigh = 1.0f, m_fWide = 1.0f, m_fFlash = 0.0f, m_fSlash = -1.0f; };   // m_fSide: shares of its width; m_fSlash: 0..1 through the slash, < 0 none

    void f_Load(const nlohmann::json& l_jQuickKill);
    bool f_Easy(const std::vector<sQuickFoe>& l_vFoes, int l_iHeroHp) const;

    void f_SetOnCut(std::function<void()> l_fnCut) { m_fnCut = std::move(l_fnCut); }
    void f_SetOnOver(std::function<void()> l_fnOver) { m_fnOver = std::move(l_fnOver); }
    void f_Start(int l_iEntity);
    void f_Stop() { m_iEntity = -1; }
    void f_Update(int l_iDtMs);

    bool f_On() const { return m_iEntity >= 0; }
    int f_Entity() const { return m_iEntity; }
    float f_Lunge() const;       // the hero's step toward it, 0..1 and back
    sFoeLook f_FoeLook() const;

private:
    sQuickKillRules m_oR;
    int m_iEntity = -1, m_iMs = 0;
    std::function<void()> m_fnCut, m_fnOver;
};

}  // namespace toms
