// actor_cast.h -- who is played by a 3D fighter (docs/engine/29_3D_HERO.md §4): the actors' data, their files and the switch, in one
// object made with the game. The battle and the walking floor ask it for the hero's or a monster's actor; null: no
// figure (a scripted run that draws no battle, no actor for it, or its files not here yet).
#pragma once

#include "actor_book.h"
#include "actor_models.h"

#include <json.hpp>

#include <functional>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace toms {
class cActor3D;
struct sTowerFriend;

class cActorCast {
public:
    // actors3d.json; how a path under assets/media becomes a file's
    void f_Load(const nlohmann::json& l_jFile, std::function<std::string(const std::string&)> l_fnResolve);
    void f_SetAllowed(bool l_bAllowed) { m_bAllowed = l_bAllowed; }   // the host: normal play; a scripted run when asked
    void f_SetWait(bool l_bWait) { m_oModels.f_SetWait(l_bWait); }    // scripted runs
    void f_SetHeroWeapon(std::function<std::string()> l_fnWeapon) { m_fnHeroWeapon = std::move(l_fnWeapon); }   // the id of the one worn
    void f_SetStory(std::function<std::string()> l_fnStory) { m_fnStory = std::move(l_fnStory); }   // the story he is in (tower_run.json's id)
    void f_SetFriend(std::function<const sTowerFriend*()> l_fnFriend) { m_fnFriend = std::move(l_fnFriend); }
    const sTowerFriend* f_Friend() const { return f_On() && m_fnFriend ? m_fnFriend() : nullptr; }   // who climbs along now (null: nobody)
    void f_SetReal(std::function<bool()> l_fnReal) { m_fnReal = std::move(l_fnReal); }   // Settings > Graphics > Realistic look (docs/engine/34)
    bool f_Real() const { return m_fnReal && m_fnReal(); }
    bool f_On() const { return m_bAllowed; }

    const cActorBook& f_Book() const { return m_oBook; }
    const sActorDef* f_Hero(const std::string& l_strWeapon, bool l_bWalk) const { return f_On() ? m_oBook.f_Find(m_oBook.f_Hero(l_strWeapon, l_bWalk, m_fnStory ? m_fnStory() : std::string()), f_Real()) : nullptr; }
    const sActorDef* f_Monster(const std::string& l_strMonster) const { return f_On() ? m_oBook.f_Find(m_oBook.f_Monster(l_strMonster, m_fnHeroWeapon ? m_fnHeroWeapon() : std::string()), f_Real()) : nullptr; }
    bool f_Ready(const sActorDef* l_pDef) { return l_pDef && m_oModels.f_Ready(l_pDef->f_Files()); }   // (starts loading them)
    bool f_Coming(const sActorDef* l_pDef);               // its files are still being read (neither there nor failed)
    void f_RetryFailed() { m_oModels.f_RetryFailed(); }   // the web: files that were not here yet have arrived
    // A fight that will come: its fighters' files are read before it, one a call (f_StepAhead, each frame outside a fight), so the
    // single-threaded web build has several short pauses in a talk or a walk instead of a long one as the fight opens.
    void f_Ahead(const sActorDef* l_pDef);
    void f_StepAhead();
    // The files asked for ahead are the scene's own: kept however long its fights wait, until another scene (docs/engine/33_MEMORY.md)
    void f_ForgetScene() { m_setScene.clear(); }
    int f_ReleaseIdle(double l_dNowS, double l_dIdleS) { return m_oModels.f_ReleaseIdle(l_dNowS, l_dIdleS, m_setScene); }
    std::unique_ptr<cActor3D> f_Make(const sActorDef& l_oDef);

private:
    cActorBook m_oBook;
    std::function<std::string()> m_fnHeroWeapon, m_fnStory;
    std::function<const sTowerFriend*()> m_fnFriend;
    std::function<bool()> m_fnReal;
    cActorModels m_oModels;
    std::vector<std::string> m_vAhead;   // the files still to read ahead
    std::set<std::string> m_setScene;    // every file asked for ahead since f_ForgetScene
    bool m_bAllowed = false;
};

}  // namespace toms
