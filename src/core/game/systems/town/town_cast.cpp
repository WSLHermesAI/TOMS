// town_cast.cpp -- see town_cast.h.
#include "town_cast.h"

#include "actor3d.h"
#include "actor_cast.h"
#include "game_names.h"
#include "town_folk.h"

#include <algorithm>
#include <cmath>

namespace toms {
namespace {
constexpr float g_fStride = 0.85f;   // the walk clip's own pace, in the walker's heights a second: at another one it plays faster or slower
}  // namespace

cTownCast::cTownCast() = default;
cTownCast::~cTownCast() = default;

void cTownCast::f_Count(size_t l_nPeople) {
    m_vOnes.clear();
    m_vOnes.resize(l_nPeople);
}

std::string cTownCast::f_ClipFor(const sTownWalker& l_oW) {
    if (l_oW.m_eDoing == eTownDoing::Walk) return state::g_pszWalk;
    if (l_oW.m_eDoing == eTownDoing::Work) return l_oW.m_strMotion;
    if (l_oW.m_pSay) return town_motion::g_pszTalk;
    return l_oW.m_eDoing == eTownDoing::Pause ? town_motion::g_pszLook : state::g_pszIdle;
}

bool cTownCast::f_Draw(cActorCast& l_oCast, cIRenderer* l_pRen, size_t l_nWho, const std::string& l_strActor, const sTownWalker& l_oW, float l_fHeight, double l_dClockMs) {
    if (l_nWho >= m_vOnes.size() || l_strActor.empty() || !l_oCast.f_On()) return false;
    sOne& l_oO = m_vOnes[l_nWho];
    if (!l_oO.m_upActor) {
        const sActorDef* l_pDef = l_oCast.f_Book().f_Find(l_strActor);
        if (!l_oCast.f_Ready(l_pDef)) return false;
        l_oO.m_upActor = l_oCast.f_Make(*l_pDef);
        if (!l_oO.m_upActor) return false;
        l_oO.m_fStep = l_oW.m_fStep;
    }
    const float l_fMs = l_oO.m_dClockMs < 0.0 ? (float)l_nWho * 370.0f : (float)std::clamp(l_dClockMs - l_oO.m_dClockMs, 0.0, 100.0);   // (not all in step)
    l_oO.m_dClockMs = l_dClockMs;
    if (l_fMs > 0.0f) l_oO.m_fPace += ((l_oW.m_fStep - l_oO.m_fStep) / (l_fMs * 0.001f) - l_oO.m_fPace) * std::min(1.0f, l_fMs * 0.012f);
    l_oO.m_fStep = l_oW.m_fStep;
    const std::string l_strClip = f_ClipFor(l_oW);
    l_oO.m_upActor->f_Play(l_strClip, false);
    if (l_strClip == state::g_pszWalk) l_oO.m_upActor->f_SetSpeed(std::clamp(l_oO.m_fPace / (g_fStride * std::max(0.1f, l_fHeight)), 0.4f, 2.0f));
    l_oO.m_upActor->f_Stand(glm::vec3(l_oW.m_v2At.x, 0.05f, l_oW.m_v2At.y), std::atan2(std::sin(l_oW.m_fFace), -std::cos(l_oW.m_fFace)), l_fHeight);
    l_oO.m_upActor->f_Update(l_fMs);
    l_oO.m_upActor->f_Draw(l_pRen, glm::vec4(1.0f, 1.0f, 1.0f, l_oW.m_fAlpha));
    return true;
}

}  // namespace toms
