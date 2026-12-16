// anim_clip.cpp -- a clip's keys: easing curves, values sampled at a time, what a clip and a node hold. See anim_clip.h.
#include "anim_clip.h"

#include <tweeny/easing.h>

#include <algorithm>
#include <cmath>

namespace toms::anim {

// ---- easing ------------------------------------------------------------------------------------

namespace {

using EaseFn = float (*)(float);
// In the order of tweeny::easing::enumerated, so Ease::kind indexes both tables.
#define TOMS_EASE(name) [](float l_fP) { return tweeny::easing::name.run(l_fP, 0.0f, 1.0f); }
const EaseFn g_arrEaseFns[] = {
    TOMS_EASE(linear),            // def: Tweeny's default is linear for floats
    TOMS_EASE(linear),
    [](float) { return 0.0f; },   // stepped: hold the key's value until the next key
    TOMS_EASE(quadraticIn),  TOMS_EASE(quadraticOut),  TOMS_EASE(quadraticInOut),
    TOMS_EASE(cubicIn),      TOMS_EASE(cubicOut),      TOMS_EASE(cubicInOut),
    TOMS_EASE(quarticIn),    TOMS_EASE(quarticOut),    TOMS_EASE(quarticInOut),
    TOMS_EASE(quinticIn),    TOMS_EASE(quinticOut),    TOMS_EASE(quinticInOut),
    TOMS_EASE(sinusoidalIn), TOMS_EASE(sinusoidalOut), TOMS_EASE(sinusoidalInOut),
    TOMS_EASE(exponentialIn), TOMS_EASE(exponentialOut), TOMS_EASE(exponentialInOut),
    TOMS_EASE(circularIn),   TOMS_EASE(circularOut),   TOMS_EASE(circularInOut),
    TOMS_EASE(bounceIn),     TOMS_EASE(bounceOut),     TOMS_EASE(bounceInOut),
    TOMS_EASE(elasticIn),    TOMS_EASE(elasticOut),    TOMS_EASE(elasticInOut),
    TOMS_EASE(backIn),       TOMS_EASE(backOut),       TOMS_EASE(backInOut),
};
#undef TOMS_EASE
constexpr int g_iEaseCount = (int)(sizeof(g_arrEaseFns) / sizeof(g_arrEaseFns[0]));
static_assert(g_iEaseCount == (int)tweeny::easing::enumerated::backInOut + 1, "easing table out of step with Tweeny");

// cubic-bezier(x1, y1, x2, y2) with P0 = (0,0), P3 = (1,1): find s with x(s) = p, return y(s).
float f_BezierEase(const float l_arrB[4], float l_fP) {
    auto l_fnCoord = [](float l_fA1, float l_fA2, float l_fS) {   // one coordinate of the curve at s
        const float l_fU = 1 - l_fS;
        return 3 * l_fU * l_fU * l_fS * l_fA1 + 3 * l_fU * l_fS * l_fS * l_fA2 + l_fS * l_fS * l_fS;
    };
    float l_fLo = 0, l_fHi = 1, l_fS = l_fP;
    for (int l_iI = 0; l_iI < 8; l_iI++) {   // Newton, falling back to bisection when it stalls or leaves [0,1]
        const float l_fX = l_fnCoord(l_arrB[0], l_arrB[2], l_fS) - l_fP;
        if (std::fabs(l_fX) < 1e-6f) return l_fnCoord(l_arrB[1], l_arrB[3], l_fS);
        const float l_fU = 1 - l_fS;
        const float l_fDx = 3 * l_fU * l_fU * l_arrB[0] + 6 * l_fU * l_fS * (l_arrB[2] - l_arrB[0]) + 3 * l_fS * l_fS * (1 - l_arrB[2]);
        if (std::fabs(l_fDx) < 1e-6f) break;
        const float l_fNext = l_fS - l_fX / l_fDx;
        if (l_fNext < 0 || l_fNext > 1) break;
        l_fS = l_fNext;
    }
    for (int l_iI = 0; l_iI < 40; l_iI++) {
        l_fS = (l_fLo + l_fHi) / 2;
        if (l_fnCoord(l_arrB[0], l_arrB[2], l_fS) < l_fP) l_fLo = l_fS; else l_fHi = l_fS;
    }
    return l_fnCoord(l_arrB[1], l_arrB[3], (l_fLo + l_fHi) / 2);
}

}  // namespace

const std::vector<std::string>& f_EaseNames() {
    static const std::vector<std::string> l_vNames = {
        "def", "linear", "stepped",
        "quadraticIn", "quadraticOut", "quadraticInOut", "cubicIn", "cubicOut", "cubicInOut",
        "quarticIn", "quarticOut", "quarticInOut", "quinticIn", "quinticOut", "quinticInOut",
        "sinusoidalIn", "sinusoidalOut", "sinusoidalInOut", "exponentialIn", "exponentialOut", "exponentialInOut",
        "circularIn", "circularOut", "circularInOut", "bounceIn", "bounceOut", "bounceInOut",
        "elasticIn", "elasticOut", "elasticInOut", "backIn", "backOut", "backInOut"};
    return l_vNames;
}

bool sEase::operator==(const sEase& l_oO) const {
    if (m_iKind != l_oO.m_iKind) return false;
    return m_iKind != m_iBezier || std::equal(m_arrBezier, m_arrBezier + 4, l_oO.m_arrBezier);
}

float sEase::f_Apply(float l_fP) const {
    l_fP = std::min(1.0f, std::max(0.0f, l_fP));
    if (m_iKind == m_iBezier) return f_BezierEase(m_arrBezier, l_fP);
    if (m_iKind < 0 || m_iKind >= g_iEaseCount) return l_fP;
    return g_arrEaseFns[m_iKind](l_fP);
}

bool f_ParseEase(const std::string& l_strName, sEase& l_oOut) {
    const auto& l_vN = f_EaseNames();
    for (size_t l_nI = 0; l_nI < l_vN.size(); l_nI++)
        if (l_vN[l_nI] == l_strName) { l_oOut.m_iKind = (int)l_nI; return true; }
    return false;
}

std::string f_EaseName(const sEase& l_oE) {
    if (l_oE.m_iKind == sEase::m_iBezier || l_oE.m_iKind < 0 || l_oE.m_iKind >= (int)f_EaseNames().size()) return std::string();
    return f_EaseNames()[(size_t)l_oE.m_iKind];
}

// ---- sampling ----------------------------------------------------------------------------------

namespace {

template <class T> T f_LerpValue(const T& l_oA, const T& l_oB, float l_fF) { return l_oA + (l_oB - l_oA) * l_fF; }

// Interpolated channel: the key segment around t, eased by the key that starts it.
template <class T> T f_Sample(const std::vector<sKey<T>>& l_vKeys, float l_fT, const T& l_oRest) {
    if (l_vKeys.empty()) return l_oRest;
    if (l_fT <= l_vKeys.front().m_fT) return l_vKeys.front().m_oV;
    if (l_fT >= l_vKeys.back().m_fT) return l_vKeys.back().m_oV;
    auto l_oIt = std::upper_bound(l_vKeys.begin(), l_vKeys.end(), l_fT, [](float l_fX, const sKey<T>& l_oK) { return l_fX < l_oK.m_fT; });
    const sKey<T>& l_oB = *l_oIt;
    const sKey<T>& l_oA = *(l_oIt - 1);
    const float l_fSpan = l_oB.m_fT - l_oA.m_fT;
    if (l_fSpan <= 0 || l_oA.m_oEase.f_IsStepped()) return l_oA.m_oV;
    return f_LerpValue(l_oA.m_oV, l_oB.m_oV, l_oA.m_oEase.f_Apply((l_fT - l_oA.m_fT) / l_fSpan));
}

// Stepped channel: the last key at or before t (the first key before it starts).
template <class T> T f_SampleStep(const std::vector<sKey<T>>& l_vKeys, float l_fT, const T& l_oRest) {
    if (l_vKeys.empty()) return l_oRest;
    auto l_oIt = std::upper_bound(l_vKeys.begin(), l_vKeys.end(), l_fT, [](float l_fX, const sKey<T>& l_oK) { return l_fX < l_oK.m_fT; });
    return l_oIt == l_vKeys.begin() ? l_vKeys.front().m_oV : (l_oIt - 1)->m_oV;
}

template <class T> float f_LastTime(const std::vector<sKey<T>>& l_vKeys) { return l_vKeys.empty() ? 0.0f : l_vKeys.back().m_fT; }
template <class T> void f_FirstTime(const std::vector<sKey<T>>& l_vKeys, float& l_fM, bool& l_bAny) {
    if (l_vKeys.empty()) return;
    l_fM = l_bAny ? std::min(l_fM, l_vKeys.front().m_fT) : l_vKeys.front().m_fT;
    l_bAny = true;
}
void f_FirstKey(const sNode& l_oN, float& l_fM, bool& l_bAny) {
    f_FirstTime(l_oN.m_vPosKeys, l_fM, l_bAny);
    f_FirstTime(l_oN.m_vScaleKeys, l_fM, l_bAny);
    f_FirstTime(l_oN.m_vRotKeys, l_fM, l_bAny);
    f_FirstTime(l_oN.m_vColorKeys, l_fM, l_bAny);
    f_FirstTime(l_oN.m_vSpriteKeys, l_fM, l_bAny);
    f_FirstTime(l_oN.m_vEventKeys, l_fM, l_bAny);
    f_FirstTime(l_oN.m_vVisibleKeys, l_fM, l_bAny);
    f_FirstTime(l_oN.m_vDeformKeys, l_fM, l_bAny);
    f_FirstTime(l_oN.m_vFxKeys, l_fM, l_bAny);
    f_FirstTime(l_oN.m_vTrailKeys, l_fM, l_bAny);
    for (const sNode& l_oC : l_oN.m_vChildren) f_FirstKey(l_oC, l_fM, l_bAny);
}

}  // namespace

glm::vec3 f_PositionAt(const sNode& l_oN, float l_fT) { return f_Sample(l_oN.m_vPosKeys, l_fT, l_oN.m_v3Pos); }
glm::vec3 f_RotationAt(const sNode& l_oN, float l_fT) { return f_Sample(l_oN.m_vRotKeys, l_fT, l_oN.m_v3Rot); }
glm::vec3 f_ScaleAt(const sNode& l_oN, float l_fT) { return f_Sample(l_oN.m_vScaleKeys, l_fT, l_oN.m_v3Scale); }
glm::vec4 f_ColorAt(const sNode& l_oN, float l_fT) { return glm::clamp(f_Sample(l_oN.m_vColorKeys, l_fT, l_oN.m_v4Color), 0.0f, 1.0f); }
std::string f_SpriteAt(const sNode& l_oN, float l_fT) { return f_SampleStep(l_oN.m_vSpriteKeys, l_fT, l_oN.m_strSprite); }
bool f_VisibleAt(const sNode& l_oN, float l_fT) { return f_SampleStep(l_oN.m_vVisibleKeys, l_fT, l_oN.m_bVisible); }
glm::vec4 f_FxParamsAt(const sNode& l_oN, float l_fT) { return f_Sample(l_oN.m_vFxKeys, l_fT, l_oN.m_oFx.m_v4Params); }
float f_TrailAt(const sNode& l_oN, float l_fT) { return std::clamp(f_Sample(l_oN.m_vTrailKeys, l_fT, 1.0f), 0.0f, 1.0f); }

namespace {
bool f_AnyEffect(const sNode& l_oN) {
    if (l_oN.f_HasFx() || l_oN.f_HasTrail()) return true;
    for (const sNode& l_oC : l_oN.m_vChildren) if (f_AnyEffect(l_oC)) return true;
    return false;
}
}  // namespace
bool f_HasEffects(const sClip& l_oC) { return f_AnyEffect(l_oC.m_oRoot); }

const char* f_FxShaderName(eFxShader l_eS) {
    switch (l_eS) {
    case eFxShader::Group: return "group";
    case eFxShader::MotionBlur: return "motionBlur";
    case eFxShader::Glow: return "glow";
    case eFxShader::Flash: return "flash";
    case eFxShader::Outline: return "outline";
    case eFxShader::None: break;
    }
    return "";
}

bool f_ParseFxShader(const std::string& l_strName, eFxShader& l_eOut) {
    for (eFxShader l_eS : {eFxShader::None, eFxShader::Group, eFxShader::MotionBlur, eFxShader::Glow, eFxShader::Flash, eFxShader::Outline})
        if (l_strName == f_FxShaderName(l_eS)) { l_eOut = l_eS; return true; }
    return false;
}

float sNode::f_LastKeyTime() const {
    float l_fM = std::max({f_LastTime(m_vPosKeys), f_LastTime(m_vScaleKeys), f_LastTime(m_vRotKeys), f_LastTime(m_vColorKeys),
                        f_LastTime(m_vSpriteKeys), f_LastTime(m_vEventKeys), f_LastTime(m_vVisibleKeys), f_LastTime(m_vDeformKeys),
                        f_LastTime(m_vFxKeys), f_LastTime(m_vTrailKeys)});
    for (const sNode& l_oC : m_vChildren) l_fM = std::max(l_fM, l_oC.f_LastKeyTime());
    return l_fM;
}

float sNode::f_FirstKeyTime() const {
    float l_fM = 0;
    bool l_bAny = false;
    f_FirstKey(*this, l_fM, l_bAny);
    return l_fM;
}

bool sNode::f_HasKeys() const {
    float l_fM = 0;
    bool l_bAny = false;
    f_FirstKey(*this, l_fM, l_bAny);
    return l_bAny;
}

bool sNode::operator==(const sNode& l_oO) const {
    return m_strName == l_oO.m_strName && m_strSprite == l_oO.m_strSprite && m_v3Pos == l_oO.m_v3Pos && m_v3Rot == l_oO.m_v3Rot && m_v3Scale == l_oO.m_v3Scale && m_v4Color == l_oO.m_v4Color &&
           m_bVisible == l_oO.m_bVisible && m_bHasPivot == l_oO.m_bHasPivot && m_v2Pivot == l_oO.m_v2Pivot && m_iOrder == l_oO.m_iOrder && m_eBlend == l_oO.m_eBlend &&
           m_bInheritColor == l_oO.m_bInheritColor && m_bLoop == l_oO.m_bLoop && m_bStayAtLastFrame == l_oO.m_bStayAtLastFrame &&
           m_vSkinBones == l_oO.m_vSkinBones && m_vSkinWeights == l_oO.m_vSkinWeights && m_arrLattice[0] == l_oO.m_arrLattice[0] &&
           m_arrLattice[1] == l_oO.m_arrLattice[1] && m_vDeformKeys == l_oO.m_vDeformKeys && m_arrMeshGrid[0] == l_oO.m_arrMeshGrid[0] &&
           m_arrMeshGrid[1] == l_oO.m_arrMeshGrid[1] && m_oFx == l_oO.m_oFx && m_vFxKeys == l_oO.m_vFxKeys && m_oTrail == l_oO.m_oTrail && m_vTrailKeys == l_oO.m_vTrailKeys &&
           m_vPosKeys == l_oO.m_vPosKeys && m_vRotKeys == l_oO.m_vRotKeys && m_vScaleKeys == l_oO.m_vScaleKeys && m_vColorKeys == l_oO.m_vColorKeys &&
           m_vSpriteKeys == l_oO.m_vSpriteKeys && m_vEventKeys == l_oO.m_vEventKeys && m_vVisibleKeys == l_oO.m_vVisibleKeys && m_vChildren == l_oO.m_vChildren;
}

float sClip::f_Duration() const { return m_fLength > 0 ? m_fLength : m_oRoot.f_LastKeyTime(); }

float f_NodeTime(const sNode& l_oN, float l_fT, float l_fFirst, float l_fLast, bool* l_pEnded) {
    if (l_pEnded) *l_pEnded = false;
    if (!(l_fT > l_fLast)) return l_fT;
    if (l_oN.m_bLoop) {
        const float l_fLen = l_fLast - l_fFirst;
        if (l_fLen <= 1e-6f) return l_fT;   // keys at one time only: nothing to repeat
        return l_fFirst + std::fmod(l_fT - l_fFirst, l_fLen);
    }
    if (!l_oN.m_bStayAtLastFrame && l_pEnded) *l_pEnded = true;
    return l_fT;
}

namespace {
bool f_AnyLoop(const sNode& l_oN) {
    if (l_oN.m_bLoop) return true;
    for (const sNode& l_oC : l_oN.m_vChildren)
        if (f_AnyLoop(l_oC)) return true;
    return false;
}
}  // namespace

bool f_HasLoopingNodes(const sClip& l_oC) { return f_AnyLoop(l_oC.m_oRoot); }

std::string f_DefaultAtlasId(const std::string& l_strPath) {
    const size_t l_nSlash = l_strPath.find_last_of("/\\");
    std::string l_strName = l_nSlash == std::string::npos ? l_strPath : l_strPath.substr(l_nSlash + 1);
    if (l_strName.size() > 6 && l_strName.compare(l_strName.size() - 6, 6, ".atlas") == 0) l_strName.resize(l_strName.size() - 6);
    return l_strName;
}

sSpriteRef f_ParseSpriteRef(const std::string& l_strRef) {
    const size_t l_nColon = l_strRef.find(':');
    if (l_nColon == std::string::npos) return {std::string(), l_strRef};
    return {l_strRef.substr(0, l_nColon), l_strRef.substr(l_nColon + 1)};
}

std::string f_SpriteRef(const std::string& l_strAtlasId, const std::string& l_strName) {
    return l_strAtlasId.empty() ? l_strName : l_strAtlasId + ":" + l_strName;
}

const sClip* sAnimFile::f_Find(const std::string& l_strN) const {
    for (const sClip& l_oC : m_vClips)
        if (l_oC.m_strName == l_strN) return &l_oC;
    return nullptr;
}

}  // namespace toms::anim
