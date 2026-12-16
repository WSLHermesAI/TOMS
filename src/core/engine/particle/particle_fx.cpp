// particle_fx.cpp -- a .particle file's data: curves over life, blend and shape names, its checks. See particle_fx.h.
#include "particle_fx.h"

#include <algorithm>
#include <set>

namespace toms::fx {

// ---- curves ------------------------------------------------------------------------------------

template <class T> T sCurve<T>::f_At(float l_fT, const T& l_oNone) const {
    if (m_vKeys.empty()) return l_oNone;
    if (l_fT <= m_vKeys.front().m_fT) return m_vKeys.front().m_oV;
    if (l_fT >= m_vKeys.back().m_fT) return m_vKeys.back().m_oV;
    auto l_oIt = std::upper_bound(m_vKeys.begin(), m_vKeys.end(), l_fT, [](float l_fX, const sCurveKey<T>& l_oK) { return l_fX < l_oK.m_fT; });
    const sCurveKey<T>& l_oB = *l_oIt;
    const sCurveKey<T>& l_oA = *(l_oIt - 1);
    const float l_fSpan = l_oB.m_fT - l_oA.m_fT;
    if (l_fSpan <= 0 || l_oA.m_oEase.f_IsStepped()) return l_oA.m_oV;
    return l_oA.m_oV + (l_oB.m_oV - l_oA.m_oV) * l_oA.m_oEase.f_Apply((l_fT - l_oA.m_fT) / l_fSpan);
}
template struct sCurve<float>;
template struct sCurve<glm::vec4>;

// ---- names -------------------------------------------------------------------------------------

namespace {

const char* const g_arrFactorNames[sBlend::FactorCount] = {"zero",     "one",         "srcColor", "invSrcColor", "srcAlpha",
                                                       "invSrcAlpha", "dstColor", "invDstColor", "dstAlpha", "invDstAlpha"};
const char* const g_arrShapeNames[] = {"point", "line", "box", "circle", "ring"};

}  // namespace

const char* sBlend::f_FactorName(eFactor l_eF) { return l_eF < FactorCount ? g_arrFactorNames[l_eF] : "?"; }

bool sBlend::f_FactorFromName(const std::string& l_strName, eFactor& l_eOut) {
    for (int l_iI = 0; l_iI < FactorCount; l_iI++)
        if (l_strName == g_arrFactorNames[l_iI]) { l_eOut = eFactor(l_iI); return true; }
    return false;
}

std::string sBlend::f_PresetName() const {
    if (*this == f_Normal()) return "normal";
    if (*this == f_Add()) return "add";
    if (*this == f_Multiply()) return "multiply";
    if (*this == f_Screen()) return "screen";
    return std::string();
}

bool sBlend::f_FromPreset(const std::string& l_strName, sBlend& l_oOut) {
    if (l_strName == "normal") l_oOut = f_Normal();
    else if (l_strName == "add") l_oOut = f_Add();
    else if (l_strName == "multiply") l_oOut = f_Multiply();
    else if (l_strName == "screen") l_oOut = f_Screen();
    else return false;
    return true;
}

const char* f_ShapeName(sShape::eType l_eT) { return g_arrShapeNames[l_eT]; }

const char* f_SimulationName(sEmitter::eSimulation l_eS) {
    return l_eS == sEmitter::eSimulation::Gpu ? "gpu" : l_eS == sEmitter::eSimulation::Cpu ? "cpu" : "auto";
}

const sEffect* sParticleFile::f_Find(const std::string& l_strName) const {
    for (const sEffect& l_oE : m_vEffects)
        if (l_oE.m_strName == l_strName) return &l_oE;
    return nullptr;
}

// ---- checks ------------------------------------------------------------------------------------

std::vector<sProblem> f_CheckParticles(const sParticleFile& l_oF, const toms::anim::sAtlasSet* l_pAtlases) {
    std::vector<sProblem> l_vOut;
    auto l_fnErr = [&](const std::string& l_strW, const std::string& l_strT) { l_vOut.push_back({l_strW, l_strT, false}); };
    auto l_fnWarn = [&](const std::string& l_strW, const std::string& l_strT) { l_vOut.push_back({l_strW, l_strT, true}); };
    std::set<std::string> l_setEffectNames;
    for (const sEffect& l_oE : l_oF.m_vEffects) {
        if (l_oE.m_strName.empty()) l_fnErr("(effect)", "an effect needs a name");
        else if (!l_setEffectNames.insert(l_oE.m_strName).second) l_fnErr(l_oE.m_strName, "two effects have this name");
        if (l_oE.m_fDuration < 0) l_fnErr(l_oE.m_strName, "duration must not be negative");
        if (l_oE.m_bLoop && l_oE.m_fDuration <= 0) l_fnWarn(l_oE.m_strName, "loop has no effect without a duration");
        if (l_oE.m_vEmitters.empty()) l_fnWarn(l_oE.m_strName, "no emitters: draws nothing");
        std::set<std::string> l_setEmitterNames;
        for (const sEmitter& l_oM : l_oE.m_vEmitters) {
            const std::string l_strW = l_oE.m_strName + "/" + l_oM.m_strName;
            if (!l_setEmitterNames.insert(l_oM.m_strName).second) l_fnWarn(l_strW, "two emitters have this name");
            if (l_oM.m_iMaxParticles <= 0) l_fnErr(l_strW, "maxParticles must be at least 1");
            if (l_oM.m_fStop > 0 && l_oM.m_fStop <= l_oM.m_fStart) l_fnErr(l_strW, "stop must be after start");
            if (l_oM.m_oLife.m_fMin <= 0) l_fnErr(l_strW, "life must be above 0");
            for (const auto& [l_pszName, l_oR] : {std::pair<const char*, sRange>{"life", l_oM.m_oLife}, {"speed", l_oM.m_oSpeed}, {"size", l_oM.m_oSize},
                                          {"rotation", l_oM.m_oRotation}, {"spin", l_oM.m_oSpin}, {"radial", l_oM.m_oRadial},
                                          {"tangential", l_oM.m_oTangential}})
                if (l_oR.m_fMin > l_oR.m_fMax) l_fnErr(l_strW, std::string(l_pszName) + ": min is above max");
            if (l_oM.m_fRate < 0) l_fnErr(l_strW, "emission.rate must not be negative");
            if (l_oM.m_fRate * l_oM.m_oLife.m_fMax > l_oM.m_iMaxParticles * 1.05f)
                l_fnWarn(l_strW, "rate x life (" + std::to_string((int)std::ceil(l_oM.m_fRate * l_oM.m_oLife.m_fMax)) + ") is more than maxParticles (" +
                            std::to_string(l_oM.m_iMaxParticles) + "): some particles will not be born");
            for (const sBurst& l_oB : l_oM.m_vBursts) {
                if (l_oB.m_oCount.m_fMax > l_oM.m_iMaxParticles) l_fnWarn(l_strW, "a burst is bigger than maxParticles");
                if (l_oB.m_iRepeat != 0 && l_oB.m_fInterval <= 0) l_fnErr(l_strW, "a repeating burst needs an interval above 0");
            }
            if (l_oM.m_fRate <= 0 && l_oM.m_vBursts.empty()) l_fnWarn(l_strW, "no rate and no bursts: emits nothing");
            auto l_fnKeysIn01 = [&](const char* l_pszName, const std::vector<float>& l_vTs) {
                for (size_t l_nI = 0; l_nI < l_vTs.size(); l_nI++) {
                    if (l_vTs[l_nI] < 0 || l_vTs[l_nI] > 1) l_fnErr(l_strW, std::string("overLife.") + l_pszName + ": key t must be 0..1");
                    if (l_nI && l_vTs[l_nI] == l_vTs[l_nI - 1]) l_fnErr(l_strW, std::string("overLife.") + l_pszName + ": two keys at the same t");
                }
            };
            auto l_fnTimes = [](const auto& l_oC) { std::vector<float> l_vT; for (const auto& l_oK : l_oC.m_vKeys) l_vT.push_back(l_oK.m_fT); return l_vT; };
            l_fnKeysIn01("color", l_fnTimes(l_oM.m_oColorOverLife));
            l_fnKeysIn01("size", l_fnTimes(l_oM.m_oSizeOverLife));
            l_fnKeysIn01("speed", l_fnTimes(l_oM.m_oSpeedOverLife));
            l_fnKeysIn01("spin", l_fnTimes(l_oM.m_oSpinOverLife));
            if (l_oM.m_strSprite.empty() && l_oM.m_vFrames.empty()) l_fnErr(l_strW, "no sprite and no flipbook frames: draws nothing");
            if (l_oM.m_bFramesByFps && l_oM.m_fFps <= 0) l_fnErr(l_strW, "flipbook fps must be above 0");
            for (sBlend::eFactor l_eFac : {l_oM.m_oBlend.m_eSrc, l_oM.m_oBlend.m_eDst})
                if (l_eFac == sBlend::DstAlpha || l_eFac == sBlend::InvDstAlpha)
                    l_fnWarn(l_strW, "blend: the screen has no alpha, dstAlpha factors act like one / zero");
            if (l_pAtlases) {
                std::vector<std::string> l_vRefs = l_oM.m_vFrames;
                if (!l_oM.m_strSprite.empty()) l_vRefs.push_back(l_oM.m_strSprite);
                for (const std::string& l_strR : l_vRefs)
                    if (!l_pAtlases->f_Find(l_strR)) l_fnErr(l_strW, "sprite '" + l_strR + "' is in no atlas");
            }
        }
    }
    return l_vOut;
}

}  // namespace toms::fx
