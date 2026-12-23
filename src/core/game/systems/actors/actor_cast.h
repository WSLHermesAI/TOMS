// actor_cast.h -- who is played by a 3D fighter (docs/engine/29_3D_HERO.md §4): the actors' data, their files and the switch, in one
// object made with the game. The battle and the walking floor ask it for the hero's or a monster's actor; null: 2D, as before
// (3D off, no actor for it, or its files not here yet).
#pragma once

#include "actor_book.h"
#include "actor_models.h"

#include <json.hpp>

#include <functional>
#include <memory>
#include <string>

namespace toms {
class cActor3D;

class cActorCast {
public:
    // actors3d.json; how a path under assets/media becomes a file's
    void f_Load(const nlohmann::json& l_jFile, std::function<std::string(const std::string&)> l_fnResolve);
    void f_SetAllowed(bool l_bAllowed) { m_bAllowed = l_bAllowed; }   // the host: normal play on the desktop
    void f_SetWait(bool l_bWait) { m_oModels.f_SetWait(l_bWait); }    // scripted runs
    void f_SetHeld(bool l_bHeld) { m_bHeld = l_bHeld; }               // auto-play and replays: 2D, so a run goes the same way each time
    bool& f_Switch() { return m_bSwitch; }                            // System > Debug: gameplay
    bool f_On() const { return m_bAllowed && m_bSwitch && !m_bHeld; }

    const cActorBook& f_Book() const { return m_oBook; }
    const sActorDef* f_Hero(const std::string& l_strWeapon, bool l_bWalk) const { return f_On() ? m_oBook.f_Find(m_oBook.f_Hero(l_strWeapon, l_bWalk)) : nullptr; }
    const sActorDef* f_Monster(const std::string& l_strMonster) const { return f_On() ? m_oBook.f_Find(m_oBook.f_Monster(l_strMonster)) : nullptr; }
    bool f_Ready(const sActorDef* l_pDef) { return l_pDef && m_oModels.f_Ready(l_pDef->f_Files()); }   // (starts loading them)
    std::unique_ptr<cActor3D> f_Make(const sActorDef& l_oDef);

private:
    cActorBook m_oBook;
    cActorModels m_oModels;
    bool m_bAllowed = false, m_bSwitch = true, m_bHeld = false;
};

}  // namespace toms
