// anim_pose_cache.cpp -- cPoseCache: a playing clip's poses, only what changed since the last frame worked out again.
#include "anim_clip.h"

#include <algorithm>
#include <cmath>

namespace toms::anim {

namespace {

// A turn in degrees made the short way: -180..180.
float f_ShortTurn(float l_fDeg) { return std::fmod(std::fmod(l_fDeg + 180.0f, 360.0f) + 360.0f, 360.0f) - 180.0f; }

// The last key at or before t (-1: before the first), starting from the previous answer: playback
// moves forward a little each frame, so it is nearly always the same key or the next one.
template <class T> int f_Locate(const std::vector<sKey<T>>& l_vKeys, float l_fT, int l_iHint) {
    const int l_iN = (int)l_vKeys.size();
    auto l_oFits = [&](int l_iI) { return (l_iI < 0 || l_vKeys[(size_t)l_iI].m_fT <= l_fT) && (l_iI + 1 >= l_iN || l_fT < l_vKeys[(size_t)l_iI + 1].m_fT); };
    if (l_iHint >= -1 && l_iHint < l_iN && l_oFits(l_iHint)) return l_iHint;
    if (l_iHint >= -1 && l_iHint + 1 < l_iN && l_oFits(l_iHint + 1)) return l_iHint + 1;
    return int(std::upper_bound(l_vKeys.begin(), l_vKeys.end(), l_fT, [](float l_fX, const sKey<T>& l_oK) { return l_fX < l_oK.m_fT; }) -
               l_vKeys.begin()) - 1;
}

// Interpolated track: the key whose value it holds at t (before the first key, after the last, a
// stepped or empty segment), or -1 while it moves between two keys. Same cases as sample().
template <class T> int f_HeldKey(const std::vector<sKey<T>>& l_vKeys, float l_fT, int l_iI) {
    if (l_fT <= l_vKeys.front().m_fT) return 0;
    if (l_fT >= l_vKeys.back().m_fT) return (int)l_vKeys.size() - 1;
    const sKey<T>& l_oA = l_vKeys[(size_t)l_iI];
    return l_oA.m_oEase.f_IsStepped() || l_vKeys[(size_t)l_iI + 1].m_fT - l_oA.m_fT <= 0 ? l_iI : -1;
}

// Moves an interpolated track to t. True when its value changed.
template <class T> bool f_Advance(const std::vector<sKey<T>>& l_vKeys, float l_fT, int& l_iCursor, int& l_iHeld, T& l_oValue, bool l_bForce) {
    if (l_vKeys.empty()) return false;
    l_iCursor = f_Locate(l_vKeys, l_fT, l_iCursor);
    const int l_iH = f_HeldKey(l_vKeys, l_fT, l_iCursor);
    if (!l_bForce && l_iH >= 0 && l_iH == l_iHeld) return false;   // still holding the same key: nothing to do
    l_iHeld = l_iH;
    T l_oV;
    if (l_iH >= 0) {
        l_oV = l_vKeys[(size_t)l_iH].m_oV;
    } else {
        const sKey<T>& l_oA = l_vKeys[(size_t)l_iCursor];
        const sKey<T>& l_oB = l_vKeys[(size_t)l_iCursor + 1];
        l_oV = l_oA.m_oV + (l_oB.m_oV - l_oA.m_oV) * l_oA.m_oEase.f_Apply((l_fT - l_oA.m_fT) / (l_oB.m_fT - l_oA.m_fT));
    }
    if (!l_bForce && l_oV == l_oValue) return false;
    l_oValue = l_oV;
    return true;
}

// Moves a stepped track to t. True when its value changed.
template <class T> bool f_AdvanceStep(const std::vector<sKey<T>>& l_vKeys, float l_fT, int& l_iCursor, int& l_iHeld, T& l_oValue, bool l_bForce) {
    if (l_vKeys.empty()) return false;
    l_iCursor = f_Locate(l_vKeys, l_fT, l_iCursor);
    const int l_iH = std::max(l_iCursor, 0);
    if (!l_bForce && l_iH == l_iHeld) return false;
    l_iHeld = l_iH;
    if (!l_bForce && l_vKeys[(size_t)l_iH].m_oV == l_oValue) return false;
    l_oValue = l_vKeys[(size_t)l_iH].m_oV;
    return true;
}

}  // namespace

void cPoseCache::f_Bind(const sClip* l_pClip) {
    m_pClip = l_pClip;
    m_vItems.clear();
    m_vPoses.clear();
    m_iAnimated = 0;
    m_iChangedCount = 0;
    m_bFresh = true;
    m_vBlendFrom.clear();
    m_fBlendWeight = 0;
    m_bBlendEnd = false;
    if (l_pClip) f_AddItems(l_pClip->m_oRoot, -1, 0);
    m_vChanged.assign(m_vPoses.size(), 1);
}

int cPoseCache::f_AddItems(const sNode& l_oN, int l_iParent, int l_iDepth) {
    const int l_iMe = (int)m_vItems.size();
    const size_t l_nFirst = m_vPoses.size();
    sItem l_oIt;
    l_oIt.m_pNode = &l_oN;
    l_oIt.m_strName = l_oN.m_strName;
    l_oIt.m_iParent = l_iParent;
    l_oIt.m_bAnimated = !(l_oN.m_vPosKeys.empty() && l_oN.m_vRotKeys.empty() && l_oN.m_vScaleKeys.empty() && l_oN.m_vColorKeys.empty() &&
                    l_oN.m_vSpriteKeys.empty() && l_oN.m_vVisibleKeys.empty());
    for (int l_iI = 0; l_iI < kTracks; l_iI++) {
        l_oIt.m_arrCursor[l_iI] = -1;
        l_oIt.m_arrHeld[l_iI] = -2;
    }
    l_oIt.m_v3Pos = l_oN.m_v3Pos;
    l_oIt.m_v3Rot = l_oN.m_v3Rot;
    l_oIt.m_v3Scale = l_oN.m_v3Scale;
    l_oIt.m_v4Color = l_oN.m_v4Color;
    l_oIt.m_bVisible = l_oN.m_bVisible;
    l_oIt.m_bTimed = l_oN.f_Timed();
    if (l_oIt.m_bTimed) {
        l_oIt.m_fFirst = l_oN.f_FirstKeyTime();
        l_oIt.m_fLast = l_oN.f_LastKeyTime();
    }
    m_iAnimated += l_oIt.m_bAnimated;
    m_vItems.push_back(l_oIt);   // parents before their children: seek() updates in this order
    // Draw order as walk(): children with order < 0, the node itself, the rest.
    std::vector<const sNode*> l_vKids;
    for (const sNode& l_oC : l_oN.m_vChildren) l_vKids.push_back(&l_oC);
    std::stable_sort(l_vKids.begin(), l_vKids.end(), [](const sNode* l_pA, const sNode* l_pB) { return l_pA->m_iOrder < l_pB->m_iOrder; });
    size_t l_nK = 0;
    for (; l_nK < l_vKids.size() && l_vKids[l_nK]->m_iOrder < 0; l_nK++) f_AddItems(*l_vKids[l_nK], l_iMe, l_iDepth + 1);
    m_vItems[(size_t)l_iMe].m_nPose = m_vPoses.size();
    sNodePose l_oP;
    l_oP.m_pNode = &l_oN;
    l_oP.m_iDepth = l_iDepth;
    l_oP.m_strSprite = l_oN.m_strSprite;
    m_vPoses.push_back(l_oP);
    for (; l_nK < l_vKids.size(); l_nK++) f_AddItems(*l_vKids[l_nK], l_iMe, l_iDepth + 1);
    sNodePose& l_oMine = m_vPoses[m_vItems[(size_t)l_iMe].m_nPose];
    l_oMine.m_uFirst = (uint32_t)l_nFirst;
    l_oMine.m_uEnd = (uint32_t)m_vPoses.size();
    return l_iMe;
}

void cPoseCache::f_Seek(float l_fT) {
    m_iChangedCount = 0;
    if (!m_pClip) return;
    for (sItem& l_oIt : m_vItems) l_oIt.m_bWorldChanged = false;   // set below (a blended node: always)
    const bool l_bAll = m_bFresh;
    m_bFresh = false;
    for (sItem& l_oIt : m_vItems) {
        sNodePose& l_oP = m_vPoses[l_oIt.m_nPose];
        bool l_bLocal = l_bAll, l_bColour = l_bAll, l_bVis = l_bAll, l_bSprite = false;
        const sItem* l_pParent = l_oIt.m_iParent >= 0 ? &m_vItems[(size_t)l_oIt.m_iParent] : nullptr;
        l_oIt.m_fTime = l_pParent ? l_pParent->m_fTime : l_fT;   // a looping ancestor's time passes down
        if (l_oIt.m_bTimed) {
            bool l_bEnded = false;
            l_oIt.m_fTime = f_NodeTime(*l_oIt.m_pNode, l_oIt.m_fTime, l_oIt.m_fFirst, l_oIt.m_fLast, &l_bEnded);
            l_bVis |= l_bEnded != l_oIt.m_bEnded;
            l_oIt.m_bEnded = l_bEnded;
        }
        l_oP.m_fTime = l_oIt.m_fTime;
        l_oP.m_fClipTime = l_fT;
        if (l_oIt.m_bAnimated) {   // only the tracks that have keys; a node without keys skips all of this
            const sNode& l_oN = *l_oIt.m_pNode;
            const float l_fNt = l_oIt.m_fTime;
            l_bLocal |= f_Advance(l_oN.m_vPosKeys, l_fNt, l_oIt.m_arrCursor[kPos], l_oIt.m_arrHeld[kPos], l_oIt.m_v3Pos, l_bAll);
            l_bLocal |= f_Advance(l_oN.m_vRotKeys, l_fNt, l_oIt.m_arrCursor[kRot], l_oIt.m_arrHeld[kRot], l_oIt.m_v3Rot, l_bAll);
            l_bLocal |= f_Advance(l_oN.m_vScaleKeys, l_fNt, l_oIt.m_arrCursor[kScale], l_oIt.m_arrHeld[kScale], l_oIt.m_v3Scale, l_bAll);
            l_bColour |= f_Advance(l_oN.m_vColorKeys, l_fNt, l_oIt.m_arrCursor[kColor], l_oIt.m_arrHeld[kColor], l_oIt.m_v4Color, l_bAll);
            l_bVis |= f_AdvanceStep(l_oN.m_vVisibleKeys, l_fNt, l_oIt.m_arrCursor[kVisible], l_oIt.m_arrHeld[kVisible], l_oIt.m_bVisible, l_bAll);
            l_bSprite = f_AdvanceStep(l_oN.m_vSpriteKeys, l_fNt, l_oIt.m_arrCursor[kSprite], l_oIt.m_arrHeld[kSprite], l_oP.m_strSprite, l_bAll);
        }
        const sNodePose* l_pPp = l_pParent ? &m_vPoses[l_pParent->m_nPose] : nullptr;
        const bool l_bBlend = !m_vBlendFrom.empty() && (m_fBlendWeight > 0 || m_bBlendEnd);
        if (l_bBlend) {   // the turns on the screen: this clip's, and as drawn (a node not in the clip before keeps its own)
            l_oIt.m_fTurn = (l_pParent ? l_pParent->m_fTurn : 0.0f) + l_oIt.m_v3Rot.z;
            l_oIt.m_fShownTurn = (l_pParent ? l_pParent->m_fShownTurn : 0.0f) + l_oIt.m_v3Rot.z;
        }
        if (l_bBlend && l_oIt.m_iBlend >= 0) {   // from the clip before's pose
            const sLocal& l_oF = m_vBlendFrom[(size_t)l_oIt.m_iBlend];
            const float l_fW = m_fBlendWeight;
            glm::vec3 l_v3Rot = l_oIt.m_v3Rot;
            for (int l_iA = 0; l_iA < 2; l_iA++)   // x, y: the short way round
                l_v3Rot[l_iA] += f_ShortTurn(l_oF.m_v3Rot[l_iA] - l_oIt.m_v3Rot[l_iA]) * l_fW;
            // z: the node's turn on the screen goes the short way from where it was drawn; its own rotation is what is
            // left after its parent's (each part turns the short way as seen: no spin from joints going opposite ways)
            l_oIt.m_fShownTurn = l_oIt.m_fTurn + f_ShortTurn(l_oF.m_fTurn - l_oIt.m_fTurn) * l_fW;
            l_v3Rot.z = l_oIt.m_fShownTurn - (l_pParent ? l_pParent->m_fShownTurn : 0.0f);
            l_oIt.m_mat4Local = f_Compose(l_oIt.m_v3Pos + (l_oF.m_v3Pos - l_oIt.m_v3Pos) * l_fW, l_v3Rot,
                                         l_oIt.m_v3Scale + (l_oF.m_v3Scale - l_oIt.m_v3Scale) * l_fW);
            l_bLocal = false;
            l_oIt.m_bWorldChanged = true;
        } else if (l_bBlend && l_pParent && l_pParent->m_bWorldChanged) {
            l_oIt.m_mat4Local = f_Compose(l_oIt.m_v3Pos, l_oIt.m_v3Rot, l_oIt.m_v3Scale);   // (its own values, under a blended parent)
        } else if (l_bLocal) l_oIt.m_mat4Local = f_Compose(l_oIt.m_v3Pos, l_oIt.m_v3Rot, l_oIt.m_v3Scale);
        l_oIt.m_bWorldChanged = l_oIt.m_bWorldChanged || l_bLocal || (l_pParent && l_pParent->m_bWorldChanged);
        if (l_oIt.m_bWorldChanged) l_oP.m_mat4World = (l_pPp ? l_pPp->m_mat4World : glm::mat4(1.0f)) * l_oIt.m_mat4Local;
        l_oIt.m_bColorChanged = l_bColour || (l_pParent && l_pParent->m_bColorChanged && l_oIt.m_pNode->m_bInheritColor);
        if (l_oIt.m_bColorChanged) {
            const glm::vec4 l_v4Own = glm::clamp(l_oIt.m_v4Color, 0.0f, 1.0f);
            l_oP.m_v4Color = l_oIt.m_pNode->m_bInheritColor ? (l_pPp ? l_pPp->m_v4Color : glm::vec4(1.0f)) * l_v4Own : l_v4Own;
        }
        l_oIt.m_bVisibleChanged = l_bVis || (l_pParent && l_pParent->m_bVisibleChanged);
        if (l_oIt.m_bVisibleChanged) l_oP.m_bVisible = (l_pPp ? l_pPp->m_bVisible : true) && l_oIt.m_bVisible && !l_oIt.m_bEnded;
        const bool l_bChanged = l_oIt.m_bWorldChanged || l_oIt.m_bColorChanged || l_oIt.m_bVisibleChanged || l_bSprite;
        m_vChanged[l_oIt.m_nPose] = l_bChanged;
        m_iChangedCount += l_bChanged;
    }
}

void cPoseCache::f_TakeLocals(std::vector<sLocal>& l_vOut) const {
    l_vOut.clear();
    l_vOut.reserve(m_vItems.size());
    const bool l_bBlending = !m_vBlendFrom.empty() && m_fBlendWeight > 0;
    for (const sItem& l_oIt : m_vItems) {   // parents first; a blended node is taken as it is seen now
        sLocal l_oL{l_oIt.m_strName, l_oIt.m_v3Pos, l_oIt.m_v3Rot, l_oIt.m_v3Scale};
        const float l_fParentTurn = l_oIt.m_iParent >= 0 ? l_vOut[(size_t)l_oIt.m_iParent].m_fTurn : 0.0f;
        l_oL.m_fTurn = l_fParentTurn + l_oIt.m_v3Rot.z;
        if (l_bBlending) {
            l_oL.m_fTurn = l_oIt.m_fShownTurn;
            l_oL.m_v3Rot.z = l_oIt.m_fShownTurn - l_fParentTurn;
        }
        if (l_bBlending && l_oIt.m_iBlend >= 0) {
            const sLocal& l_oF = m_vBlendFrom[(size_t)l_oIt.m_iBlend];
            const float l_fW = m_fBlendWeight;
            for (int l_iA = 0; l_iA < 2; l_iA++) l_oL.m_v3Rot[l_iA] += f_ShortTurn(l_oF.m_v3Rot[l_iA] - l_oIt.m_v3Rot[l_iA]) * l_fW;
            l_oL.m_v3Pos += (l_oF.m_v3Pos - l_oIt.m_v3Pos) * l_fW;
            l_oL.m_v3Scale += (l_oF.m_v3Scale - l_oIt.m_v3Scale) * l_fW;
        }
        l_vOut.push_back(std::move(l_oL));
    }
}

void cPoseCache::f_BlendFrom(std::vector<sLocal> l_vFrom) {
    m_vBlendFrom = std::move(l_vFrom);
    m_fBlendWeight = m_vBlendFrom.empty() ? 0.0f : 1.0f;
    m_bBlendEnd = false;
    bool l_bAny = false;
    for (sItem& l_oIt : m_vItems) {   // the first node of each name (a clip names its nodes apart)
        l_oIt.m_iBlend = -1;
        for (size_t l_nF = 0; l_nF < m_vBlendFrom.size(); l_nF++)
            if (m_vBlendFrom[l_nF].m_strName == l_oIt.m_strName) { l_oIt.m_iBlend = (int)l_nF; l_bAny = true; break; }
    }
    if (!l_bAny) { m_vBlendFrom.clear(); m_fBlendWeight = 0; }
}

void cPoseCache::f_SetBlendWeight(float l_fWeight) {
    if (m_vBlendFrom.empty()) return;
    if (m_bBlendEnd) {   // the last seek put the nodes back: the blend is over
        m_vBlendFrom.clear();
        for (sItem& l_oIt : m_vItems) l_oIt.m_iBlend = -1;
        m_bBlendEnd = false;
        m_fBlendWeight = 0;
        return;
    }
    m_fBlendWeight = std::clamp(l_fWeight, 0.0f, 1.0f);
    if (m_fBlendWeight <= 0) m_bBlendEnd = true;
}

}  // namespace toms::anim
