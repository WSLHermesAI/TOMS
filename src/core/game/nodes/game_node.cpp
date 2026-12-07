// game_node.cpp -- see game_node.h (docs/project/14_GAME_NODES.md).
#include "game_node.h"

#include "resource.h"   // toms::res::cResource (what a node holds)

#include <algorithm>

namespace toms {

cGameNode::cGameNode(std::string l_strName, eNodeKeep l_eKeep) : m_strName(std::move(l_strName)), m_eKeep(l_eKeep) {}

cGameNode::~cGameNode() = default;

void cGameNode::f_AddNode(std::unique_ptr<cGameNode> l_upChild) {
    l_upChild->m_pParent = this;
    m_vChildren.push_back(std::move(l_upChild));
}

cGameNode* cGameNode::f_Find(const std::string& l_strName) {
    if (m_strName == l_strName) return this;
    for (const auto& l_upC : m_vChildren)
        if (cGameNode* l_pN = l_upC->f_Find(l_strName)) return l_pN;
    return nullptr;
}

std::string cGameNode::f_Path() const { return m_pParent ? m_pParent->f_Path() + "/" + m_strName : m_strName; }

void cGameNode::f_Enter() {
    if (m_bActive) return;
    if (!m_bLoaded) { f_OnLoad(); m_bLoaded = true; }
    m_bActive = true;
    f_OnEnter();
}

bool cGameNode::f_Leave() {
    if (!m_bActive) return false;
    bool l_bReleased = false;
    for (const auto& l_upC : m_vChildren) l_bReleased = l_upC->f_Leave() || l_bReleased;
    f_OnLeave();
    m_bActive = false;
    if (m_eKeep == eNodeKeep::Discard) l_bReleased = f_Unload() || l_bReleased;
    return l_bReleased;
}

bool cGameNode::f_Unload() {
    if (!m_bLoaded) return false;
    const bool l_bAny = !m_vHeld.empty();
    f_OnUnload();
    m_vHeld.clear();
    m_bLoaded = false;
    return l_bAny;
}

void cGameNode::f_Update(int l_iDtMs) {
    f_OnUpdate(l_iDtMs);
    for (const auto& l_upC : m_vChildren) if (l_upC->m_bActive) l_upC->f_Update(l_iDtMs);
}

void cGameNode::f_Hold(std::shared_ptr<res::cResource> l_spR) {
    if (l_spR && std::find(m_vHeld.begin(), m_vHeld.end(), l_spR) == m_vHeld.end()) m_vHeld.push_back(std::move(l_spR));
}

// ---- the tree ----

cNodeTree::cNodeTree(std::unique_ptr<cGameNode> l_upRoot) : m_upRoot(std::move(l_upRoot)) {}

void cNodeTree::f_Open(cGameNode& l_oNode) {
    std::vector<cGameNode*> l_vLine;
    for (cGameNode* l_pN = &l_oNode; l_pN; l_pN = l_pN->f_Parent()) l_vLine.push_back(l_pN);
    for (auto l_itIt = l_vLine.rbegin(); l_itIt != l_vLine.rend(); ++l_itIt) (*l_itIt)->f_Enter();
}

void cNodeTree::f_Close(cGameNode& l_oNode) { f_Released(l_oNode.f_Leave()); }

void cNodeTree::f_Switch(cGameNode& l_oNode) {
    std::vector<cGameNode*> l_vLine;
    for (cGameNode* l_pN = &l_oNode; l_pN; l_pN = l_pN->f_Parent()) l_vLine.push_back(l_pN);
    std::reverse(l_vLine.begin(), l_vLine.end());
    bool l_bReleased = false;
    for (size_t l_nI = 0; l_nI + 1 < l_vLine.size(); l_nI++)   // each level: the open siblings off the line close
        for (const auto& l_upC : l_vLine[l_nI]->f_Children())
            if (l_upC.get() != l_vLine[l_nI + 1]) l_bReleased = l_upC->f_Leave() || l_bReleased;
    for (const auto& l_upC : l_oNode.f_Children()) l_bReleased = l_upC->f_Leave() || l_bReleased;   // and below it
    f_Released(l_bReleased);
    f_Open(l_oNode);
}

std::vector<std::string> cNodeTree::f_ActivePaths() const {
    std::vector<std::string> l_vOut;
    std::function<void(const cGameNode&)> l_fnWalk = [&](const cGameNode& l_oN) {
        bool l_bChild = false;
        for (const auto& l_upC : l_oN.f_Children())
            if (l_upC->f_Active()) { l_bChild = true; l_fnWalk(*l_upC); }
        if (!l_bChild) l_vOut.push_back(l_oN.f_Path());
    };
    if (m_upRoot->f_Active()) l_fnWalk(*m_upRoot);
    return l_vOut;
}

}  // namespace toms
