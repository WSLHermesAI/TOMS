// game_node.h -- the game as a tree of nodes, one per part of play (the owner, 2026-12-07; docs/project/14_GAME_NODES.md).
//
// "In main UI it's a node and this node has to load all the necessary resources, and after changing the node this node
// should know to discard all resources, or keep them if this node is switched often ... node can be parent or sibling
// depending on the game play."
//
//   game (cGame, the root: the player, the run, the save, the data tables every node reads)
//     title                     the title screen
//     main                      the main screen outside the tower (cMainScreenNode)
//     stage                     walking a floor, 2D or 3D (the floor, the hero, its monsters shared by both views)
//       battle                  a fight on that floor: the floor stays loaded under it
//
// A node is made once and kept by its parent. The tree enters and leaves it:
//   * enter: the first time (or after a discard) f_OnLoad takes its resources -- it holds each one (f_Hold), the
//     resource manager's shared_ptr -- then f_OnEnter;
//   * leave: its active children leave first, then f_OnLeave; a Discard node then drops what it holds (f_OnUnload),
//     a Keep node keeps it for the next enter (a node switched to often, as a battle is);
//   * update: f_OnUpdate, then each active child.
// What nobody holds any more is freed by the tree's release call (cResourceManager::f_ReleaseUnused, handed in by the
// game) after a node let its resources go.
//
// A node never reaches into the game: what it needs comes in as parameters (a frame struct, setters), what happened
// goes out as an event the game answers (docs/project/12 §8).
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace toms {

namespace res { class cResource; }

enum class eNodeKeep { Discard, Keep };   // on leave: let its resources go, or keep them for the next enter

class cGameNode {
public:
    explicit cGameNode(std::string l_strName, eNodeKeep l_eKeep = eNodeKeep::Discard);
    virtual ~cGameNode();
    cGameNode(const cGameNode&) = delete;
    cGameNode& operator=(const cGameNode&) = delete;

    const std::string& f_Name() const { return m_strName; }
    eNodeKeep f_Keep() const { return m_eKeep; }
    void f_SetKeep(eNodeKeep l_eKeep) { m_eKeep = l_eKeep; }
    bool f_Active() const { return m_bActive; }
    bool f_Loaded() const { return m_bLoaded; }

    // ---- the tree ----
    cGameNode* f_Parent() const { return m_pParent; }
    const std::vector<std::unique_ptr<cGameNode>>& f_Children() const { return m_vChildren; }
    template <class T> T& f_Add(std::unique_ptr<T> l_upChild) {
        T& l_oRef = *l_upChild;
        f_AddNode(std::move(l_upChild));
        return l_oRef;
    }
    cGameNode* f_Find(const std::string& l_strName);   // itself or a node below it, by name
    std::string f_Path() const;                        // "game/stage/battle"

    // ---- its life (the tree calls these; see cNodeTree) ----
    void f_Enter();          // loads if needed, then active
    bool f_Leave();          // its active children first; true: some node let its resources go
    bool f_Unload();         // lets its resources go now (a Keep node too: the game asks for it); true: it held any
    void f_Update(int l_iDtMs);

    // ---- what it holds ----
    void f_Hold(std::shared_ptr<res::cResource> l_spR);
    size_t f_HeldCount() const { return m_vHeld.size(); }

protected:
    virtual void f_OnLoad() {}            // take its resources (f_Hold each)
    virtual void f_OnUnload() {}          // drop any it keeps by itself besides f_Hold
    virtual void f_OnEnter() {}
    virtual void f_OnLeave() {}
    virtual void f_OnUpdate(int /*l_iDtMs*/) {}

private:
    void f_AddNode(std::unique_ptr<cGameNode> l_upChild);

    std::string m_strName;
    eNodeKeep m_eKeep;
    bool m_bActive = false, m_bLoaded = false;
    cGameNode* m_pParent = nullptr;
    std::vector<std::unique_ptr<cGameNode>> m_vChildren;
    std::vector<std::shared_ptr<res::cResource>> m_vHeld;
};

// Which nodes are active. Opening a node opens its parents; switching to a node also closes, at each level, the
// siblings on the way that are open (title -> main -> stage).
class cNodeTree {
public:
    explicit cNodeTree(std::unique_ptr<cGameNode> l_upRoot);

    cGameNode& f_Root() { return *m_upRoot; }
    const cGameNode& f_Root() const { return *m_upRoot; }
    cGameNode* f_Find(const std::string& l_strName) { return m_upRoot->f_Find(l_strName); }

    // Called after a node let its resources go: the game frees what nobody holds (cResourceManager::f_ReleaseUnused).
    void f_SetOnRelease(std::function<void()> l_fnFn) { m_fnOnRelease = std::move(l_fnFn); }

    void f_Open(cGameNode& l_oNode);     // it and its parents active; its siblings stay as they are (an overlay)
    void f_Close(cGameNode& l_oNode);    // it and the nodes below it
    void f_Switch(cGameNode& l_oNode);   // only its line from the root open: open siblings on the way closed first
    void f_Update(int l_iDtMs) { if (m_upRoot->f_Active()) m_upRoot->f_Update(l_iDtMs); }
    std::vector<std::string> f_ActivePaths() const;   // the deepest active nodes, "game/stage/battle" (F4, tests)

private:
    void f_Released(bool l_bAny) { if (l_bAny && m_fnOnRelease) m_fnOnRelease(); }

    std::unique_ptr<cGameNode> m_upRoot;
    std::function<void()> m_fnOnRelease;
};

}  // namespace toms
