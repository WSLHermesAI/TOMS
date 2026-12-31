// scene_cast.cpp -- see scene_cast.h.
#include "scene_cast.h"

#include "actor3d.h"
#include "actor_cast.h"
#include "anim_player.h"
#include "cinema_names.h"
#include "field_keys.h"
#include "fx_place.h"
#include "game_names.h"
#include "particle_fx.h"
#include "render_iface.h"
#include "scene_book.h"

#include <algorithm>
#include <cmath>

namespace toms {
namespace {

constexpr float g_fWalkSpeed = 1.4f, g_fRunSpeed = 3.4f;     // metres a second
constexpr float g_fWalkStride = 0.85f, g_fRunStride = 1.9f;  // a clip whose actor has no "pace" (the bosses): in heights a second
constexpr float g_fFadeMs = 350.0f, g_fTurnPerMs = 0.011f;
constexpr float g_fFeet = 0.02f;                             // over the ground, so the soles do not flicker with it

glm::vec3 f_Three(const nlohmann::json& l_jA) {
    return l_jA.is_array() && l_jA.size() >= 3 ? glm::vec3(l_jA[0].get<float>(), l_jA[1].get<float>(), l_jA[2].get<float>()) : glm::vec3(0.0f);
}

glm::vec2 f_Two(const nlohmann::json& l_jA) { return l_jA.is_array() && l_jA.size() >= 2 ? glm::vec2(l_jA[0].get<float>(), l_jA[1].get<float>()) : glm::vec2(0.0f); }

}  // namespace

struct cSceneCast::sPlaying { fx::cEffectInstance m_oFx; sFxPlace m_oPlace; std::string m_strWho; };

cSceneCast::cSceneCast() = default;
cSceneCast::~cSceneCast() = default;

void cSceneCast::f_Clear() { m_vPeople.clear(); m_vFx.clear(); m_jMarks = nlohmann::json(); }

void cSceneCast::f_Start(const sScene& l_oScene, const std::string& l_strWeapon, const glm::vec3& l_v3Origin) {
    f_Clear();
    m_v3Origin = l_v3Origin;
    m_jMarks = l_oScene.m_jMarks;
    m_strWeapon = l_strWeapon;
    for (const auto& [l_strId, l_jC] : l_oScene.m_jCast.items()) {
        sScenePerson l_oP;
        l_oP.m_strId = l_strId;
        l_oP.m_jData = l_jC;
        const bool l_bHero = l_jC.value(field::g_pszActor, std::string()) == cinema_word::g_pszHero;
        l_oP.m_oBody.m_fHeight = l_oP.m_fSize = std::max(0.2f, l_jC.value(field::g_pszHeight, l_bHero ? 1.8f : 1.6f));
        l_oP.m_oBody.m_fYaw = l_oP.m_fFaceTo = glm::radians(l_jC.value(field::g_pszTurn, 0.0f));
        l_oP.m_strRest = l_jC.value(field::g_pszClip, std::string(state::g_pszIdle));
        l_oP.m_bShown = !l_jC.value(field::g_pszHidden, false);
        l_oP.m_fAlpha = l_oP.m_bShown ? 1.0f : 0.0f;
        l_oP.m_strLookAt = l_jC.value(field::g_pszFace, std::string());
        l_oP.m_v2Tilt = l_oP.m_v2TiltTo = f_Two(l_jC.value(field::g_pszTilt, nlohmann::json()));
        m_vPeople.push_back(std::move(l_oP));
    }
    for (sScenePerson& l_oP : m_vPeople) {   // (one may stand at another's place: after all are there)
        sSceneBody l_oAt;
        l_oP.m_oBody.m_v3Feet = m_v3Origin;
        const nlohmann::json l_jAt = l_oP.m_jData.value(field::g_pszAt, nlohmann::json());
        if (l_jAt.is_array()) l_oP.m_oBody.m_v3Feet = m_v3Origin + f_Three(l_jAt);
        else if (l_jAt.is_string() && f_Where(l_jAt.get<std::string>(), l_oAt)) l_oP.m_oBody.m_v3Feet = l_oAt.m_v3Feet;
    }
    for (sScenePerson& l_oP : m_vPeople)
        if (sSceneBody l_oAt; !l_oP.m_strLookAt.empty() && f_Where(l_oP.m_strLookAt, l_oAt)) l_oP.m_oBody.m_fYaw = l_oP.m_fFaceTo = f_YawTo(l_oP.m_oBody, l_oAt.m_v3Feet);
}

float cSceneCast::f_YawTo(const sSceneBody& l_oB, const glm::vec3& l_v3At) {
    const glm::vec3 l_v3D = l_v3At - l_oB.m_v3Feet;
    return l_v3D.x * l_v3D.x + l_v3D.z * l_v3D.z > 1e-6f ? std::atan2(l_v3D.x, l_v3D.z) : l_oB.m_fYaw;
}

bool cSceneCast::f_Ready(cActorCast& l_oCast) {
    bool l_bAll = true;
    for (sScenePerson& l_oP : m_vPeople) {
        if (l_oP.m_upActor) continue;
        const std::string l_strActor = l_oP.m_jData.value(field::g_pszActor, std::string());
        const sActorDef* l_pDef = l_strActor != cinema_word::g_pszHero ? l_oCast.f_Book().f_Find(l_strActor) : l_oCast.f_Hero(m_strWeapon, false);
        if (!l_pDef && l_strActor == cinema_word::g_pszHero) l_pDef = l_oCast.f_Hero(cinema_word::g_pszElseHero, false);   // (his weapon has no figure)
        if (!l_pDef) continue;
        if (l_oCast.f_Ready(l_pDef)) l_oP.m_upActor = l_oCast.f_Make(*l_pDef);
        else if (l_oCast.f_Coming(l_pDef)) l_bAll = false;
        if (!l_oP.m_upActor) continue;
        l_oP.m_upActor->f_LimitStep(0.0f);
        l_oP.m_upActor->f_Play(state::g_pszIdle, false);   // (its height standing: one who kneels as it begins stands up later)
        f_Pose(l_oP, 0.0f);
        l_oP.m_oBody.m_fHeight = std::max(0.2f, l_oP.m_upActor->f_Tall());
        l_oP.m_upActor->f_Play(l_oP.m_strRest, false);
        for (const std::string& l_strA : l_oP.m_setAway) l_oP.m_upActor->f_ShowPart(l_strA, false);
    }
    return l_bAll;
}

const sScenePerson* cSceneCast::f_Find(const std::string& l_strId) const {
    for (const sScenePerson& l_oP : m_vPeople) if (l_oP.m_strId == l_strId) return &l_oP;
    return nullptr;
}
sScenePerson* cSceneCast::f_Of(const std::string& l_strId) { return const_cast<sScenePerson*>(f_Find(l_strId)); }

bool cSceneCast::f_Where(const std::string& l_strId, sSceneBody& l_oOut) const {
    if (const sScenePerson* l_pP = f_Find(l_strId)) { l_oOut = l_pP->m_oBody; return true; }
    if (!m_jMarks.is_object() || !m_jMarks.contains(l_strId)) return false;
    l_oOut = sSceneBody{};
    l_oOut.m_v3Feet = m_v3Origin + f_Three(m_jMarks[l_strId]);
    return true;
}

std::vector<std::string> cSceneCast::f_Shown() const {
    std::vector<std::string> l_vOut;
    for (const sScenePerson& l_oP : m_vPeople) if (l_oP.m_bShown) l_vOut.push_back(l_oP.m_strId);
    return l_vOut;
}

void cSceneCast::f_Do(const nlohmann::json& l_jCue, bool l_bQuick) {
    sScenePerson* l_pP = f_Of(l_jCue.value(field::g_pszWho, std::string()));
    if (!l_pP) return;
    sScenePerson& l_oP = *l_pP;
    const std::string l_strDo = l_jCue.value(field::g_pszDo, std::string());
    const std::string l_strTo = l_jCue.contains(field::g_pszTo) && l_jCue[field::g_pszTo].is_string() ? l_jCue[field::g_pszTo].get<std::string>() : std::string();
    sSceneBody l_oTo;
    const bool l_bTo = f_Where(l_strTo, l_oTo);
    if (l_strDo == cinema_do::g_pszWalk || l_strDo == cinema_do::g_pszRun || l_strDo == cinema_do::g_pszPut) {
        if (!l_bTo) return;
        const glm::vec3 l_v3Way = l_oTo.m_v3Feet - l_oP.m_oBody.m_v3Feet;
        const float l_fFar = glm::length(l_v3Way), l_fStop = std::max(0.0f, l_jCue.value(field::g_pszStop, 0.0f));
        const glm::vec3 l_v3To = l_fFar > 1e-4f ? l_oTo.m_v3Feet - l_v3Way / l_fFar * std::min(l_fFar, l_fStop) : l_oTo.m_v3Feet;
        l_oP.m_strClip.clear();
        l_oP.m_bHold = false;
        l_oP.m_strLookAt.clear();
        if (l_strDo == cinema_do::g_pszPut) { l_oP.m_oBody.m_v3Feet = l_v3To; l_oP.m_bWalking = false; l_oP.m_bTurnNow = true; return; }
        l_oP.m_v3To = l_v3To;
        l_oP.m_bRun = l_strDo == cinema_do::g_pszRun;
        l_oP.m_fSpeed = std::max(0.1f, l_jCue.value(field::g_pszSpeed, l_oP.m_bRun ? g_fRunSpeed : g_fWalkSpeed));
        l_oP.m_bWalking = true;
    } else if (l_strDo == cinema_do::g_pszClip) {
        const std::string l_strClip = l_jCue.value(field::g_pszClip, std::string(state::g_pszIdle));
        if (!l_oP.m_upActor || l_oP.m_upActor->f_Def().f_Loops(l_strClip) || l_strClip == state::g_pszIdle) {   // from now on
            l_oP.m_strRest = l_strClip;
            l_oP.m_strClip.clear();
            l_oP.m_bHold = false;
        } else {
            l_oP.m_strClip = l_strClip;
            l_oP.m_bHold = l_jCue.value(field::g_pszHoldPose, false);
            if (l_oP.m_upActor->f_Has(l_strClip)) l_oP.m_upActor->f_Play(l_strClip, true);
        }
    } else if (l_strDo == cinema_do::g_pszFace) {
        l_oP.m_strLookAt = l_bTo ? l_strTo : std::string();
        if (!l_bTo) l_oP.m_fFaceTo = glm::radians(l_jCue.value(field::g_pszTurn, glm::degrees(l_oP.m_oBody.m_fYaw)));
    } else if (l_strDo == cinema_do::g_pszShow || l_strDo == cinema_do::g_pszHide) {
        const bool l_bShow = l_strDo == cinema_do::g_pszShow;
        if (const std::string l_strPart = l_jCue.value(field::g_pszPart, std::string()); !l_strPart.empty()) {
            if (l_bShow) l_oP.m_setAway.erase(l_strPart); else l_oP.m_setAway.insert(l_strPart);
            if (l_oP.m_upActor) l_oP.m_upActor->f_ShowPart(l_strPart, l_bShow);
            return;
        }
        l_oP.m_bShown = l_bShow;
        if (l_jCue.contains(field::g_pszMs) && l_jCue.value(field::g_pszMs, 0.0f) <= 0.0f) l_oP.m_fAlpha = l_bShow ? 1.0f : 0.0f;   // ("ms": 0: at once)
    } else if (l_strDo == cinema_do::g_pszSign && !l_bQuick) {
        l_oP.m_strSign = l_jCue.value(field::g_pszSign, std::string("!"));
        l_oP.m_fSignMs = l_jCue.value(field::g_pszMs, 1200.0f);
    } else if (l_strDo == cinema_do::g_pszTilt) {
        l_oP.m_v2TiltTo = f_Two(l_jCue.value(field::g_pszTilt, nlohmann::json()));
        l_oP.m_fTiltMs = l_jCue.value(field::g_pszMs, 0.0f);
        if (l_oP.m_fTiltMs <= 0.0f) l_oP.m_v2Tilt = l_oP.m_v2TiltTo;
    }
}

void cSceneCast::f_Pose(sScenePerson& l_oP, float l_fMs) {
    cActor3D* l_pA = l_oP.m_upActor.get();
    if (!l_pA) return;
    float l_fHop = 0.0f;
    if (l_oP.m_bWalking) {
        const char* l_pszGo = l_oP.m_bRun && l_pA->f_Has(state::g_pszRun) ? state::g_pszRun : state::g_pszWalk;
        if (l_pA->f_Has(l_pszGo)) {
            l_pA->f_Play(l_pszGo, false);
            if (!l_pA->f_PaceTo(l_oP.m_fSpeed, 0.4f, 2.6f)) l_pA->f_SetSpeed(std::clamp(l_oP.m_fSpeed / ((l_pszGo == state::g_pszRun ? g_fRunStride : g_fWalkStride) * l_oP.m_oBody.m_fHeight), 0.4f, 2.6f));
        } else {   // no walk of its own (a monster): it hops along
            l_pA->f_Play(state::g_pszIdle, false);
            l_oP.m_fStepMs += l_fMs;
            l_fHop = std::fabs(std::sin(l_oP.m_fStepMs * 0.0085f)) * 0.07f * l_oP.m_oBody.m_fHeight;
        }
    } else if (!l_oP.m_strClip.empty() && l_pA->f_Has(l_oP.m_strClip)) {
        if (l_pA->f_Finished() && !l_oP.m_bHold) l_oP.m_strClip.clear();
    } else l_oP.m_strClip.clear();
    if (!l_oP.m_bWalking && l_oP.m_strClip.empty()) l_pA->f_Play(l_pA->f_Has(l_oP.m_strRest) ? l_oP.m_strRest : std::string(state::g_pszIdle), false);
    l_pA->f_SetTilt(glm::radians(l_oP.m_v2Tilt));
    l_pA->f_Stand(l_oP.m_oBody.m_v3Feet + glm::vec3(0.0f, g_fFeet + l_fHop, 0.0f), l_oP.m_oBody.m_fYaw, l_oP.m_fSize);
    if (l_fMs > 0.0f) l_pA->f_Update(l_fMs);
}

void cSceneCast::f_Update(float l_fMs) {
    for (sScenePerson& l_oP : m_vPeople) {
        sSceneBody& l_oB = l_oP.m_oBody;
        if (l_oP.m_bWalking) {
            const glm::vec3 l_v3Way = l_oP.m_v3To - l_oB.m_v3Feet;
            const float l_fFar = glm::length(l_v3Way), l_fStep = l_oP.m_fSpeed * l_fMs * 0.001f;
            l_oP.m_fFaceTo = f_YawTo(l_oB, l_oP.m_v3To);
            if (l_fFar <= l_fStep) { l_oB.m_v3Feet = l_oP.m_v3To; l_oP.m_bWalking = false; }
            else l_oB.m_v3Feet += l_v3Way / l_fFar * l_fStep;
        } else if (sSceneBody l_oAt; !l_oP.m_strLookAt.empty() && f_Where(l_oP.m_strLookAt, l_oAt)) l_oP.m_fFaceTo = f_YawTo(l_oB, l_oAt.m_v3Feet);
        l_oB.m_fYaw += std::remainder(l_oP.m_fFaceTo - l_oB.m_fYaw, 6.2831853f) * (l_oP.m_bTurnNow ? 1.0f : 1.0f - std::exp(-l_fMs * g_fTurnPerMs));
        l_oP.m_bTurnNow = l_oP.m_bTurnNow && l_fMs <= 0.0f;
        l_oP.m_fAlpha = std::clamp(l_oP.m_fAlpha + (l_oP.m_bShown ? l_fMs : -l_fMs) / g_fFadeMs, 0.0f, 1.0f);
        if (l_oP.m_fTiltMs > 0.0f) {
            l_oP.m_v2Tilt += (l_oP.m_v2TiltTo - l_oP.m_v2Tilt) * std::min(1.0f, l_fMs / l_oP.m_fTiltMs);
            l_oP.m_fTiltMs -= l_fMs;
        }
        if ((l_oP.m_fSignMs -= l_fMs) <= 0.0f) l_oP.m_strSign.clear();
        f_Pose(l_oP, l_fMs);
    }
    for (std::unique_ptr<sPlaying>& l_upF : m_vFx) {
        l_upF->m_oFx.f_Update(l_fMs * 0.001f);
        const sScenePerson* l_pP = f_Find(l_upF->m_strWho);
        if (l_pP && l_pP->m_upActor && !l_upF->m_oPlace.m_strFollow.empty()) l_pP->m_upActor->f_Point(l_upF->m_oPlace.m_strFollow, l_upF->m_oPlace.m_v3Offset, l_upF->m_oPlace.m_v3At);
    }
    m_vFx.erase(std::remove_if(m_vFx.begin(), m_vFx.end(), [](const std::unique_ptr<sPlaying>& l_upF) { return l_upF->m_oFx.f_Finished(); }), m_vFx.end());
}

void cSceneCast::f_Draw(cIRenderer* l_pRen, const std::vector<std::string>* l_pOnly) const {
    for (const sScenePerson& l_oP : m_vPeople)
        if (l_oP.m_upActor && l_oP.m_fAlpha > 0.0f && (!l_pOnly || std::find(l_pOnly->begin(), l_pOnly->end(), l_oP.m_strId) != l_pOnly->end()))
            l_oP.m_upActor->f_Draw(l_pRen, glm::vec4(1.0f, 1.0f, 1.0f, l_oP.m_fAlpha));
}

void cSceneCast::f_DrawOnFloor(cIRenderer* l_pRen, float l_fTimes, const std::function<float(float, float)>& l_fnGround) const {
    auto l_fnTile = [](const sScenePerson& l_oP, glm::vec3& l_v3Out) {
        const nlohmann::json l_jT = l_oP.m_jData.value(field::g_pszTile, nlohmann::json());
        if (!l_jT.is_array() || l_jT.size() < 2) return false;
        l_v3Out = {l_jT[0].get<float>() + 0.5f, 0.0f, l_jT[1].get<float>() + 0.5f};
        return true;
    };
    for (const sScenePerson& l_oP : m_vPeople) {
        glm::vec3 l_v3At(0.0f), l_v3To(0.0f);
        if (!l_oP.m_upActor || !l_oP.m_bShown || !l_fnTile(l_oP, l_v3At)) continue;
        l_v3At.y = l_fnGround(l_v3At.x, l_v3At.z);
        const sScenePerson* l_pAt = f_Find(l_oP.m_jData.value(field::g_pszFace, std::string()));   // (nobody there: to the camera)
        const float l_fYaw = l_pAt && l_fnTile(*l_pAt, l_v3To) ? std::atan2(l_v3To.x - l_v3At.x, l_v3To.z - l_v3At.z) : 0.0f;
        l_oP.m_upActor->f_Stand(l_v3At, l_fYaw, l_oP.m_fSize * l_fTimes);   // (back in its place at the next f_Pose)
        l_oP.m_upActor->f_Draw(l_pRen, glm::vec4(1.0f));
    }
}

void cSceneCast::f_PlayFx(const fx::sEffect* l_pEffect, const nlohmann::json& l_jCue) {
    if (!l_pEffect) return;
    std::unique_ptr<sPlaying> l_upF = std::make_unique<sPlaying>();
    l_upF->m_strWho = l_jCue.value(field::g_pszOn, std::string());
    l_upF->m_oPlace.m_bWorld = true;
    l_upF->m_oPlace.m_fScale = l_jCue.value(field::g_pszScale, 1.0f);
    sSceneBody l_oB;
    const sScenePerson* l_pP = f_Find(l_upF->m_strWho);
    if (f_Where(l_upF->m_strWho, l_oB)) l_upF->m_oPlace.m_v3At = l_oB.m_v3Feet + glm::vec3(0.0f, l_jCue.value(field::g_pszHeight, l_pP ? 0.55f * l_oB.m_fHeight : 0.0f), 0.0f);
    if (l_pP && l_pP->m_upActor && !l_jCue.contains(field::g_pszHeight)) {
        const std::string l_strPart = l_jCue.value(field::g_pszBone, std::string());   // a place of the figure: its weapon, a bone; it goes on with it
        if (l_strPart.empty() || !l_pP->m_upActor->f_Point(l_strPart, glm::vec3(0.0f), l_upF->m_oPlace.m_v3At)) l_upF->m_oPlace.m_v3At = l_pP->m_upActor->f_FxPoint();
        else l_upF->m_oPlace.m_strFollow = l_strPart;
    }
    l_upF->m_oFx.f_Play(l_pEffect, (uint32_t)m_vFx.size() * 7919u + 1u);
    m_vFx.push_back(std::move(l_upF));
}

void cSceneCast::f_DrawFx(cIRenderer* l_pRen, const anim::sAtlasSet& l_oAtlases, const glm::mat4& l_mat4ViewProj) {
    for (std::unique_ptr<sPlaying>& l_upF : m_vFx) {
        const glm::mat4 l_mat4M = f_FxPlaceMatrix(l_mat4ViewProj, l_upF->m_oPlace);
        l_pRen->f_BeginWorld(&l_mat4M[0][0], false);
        l_upF->m_oFx.f_Draw(l_pRen, l_oAtlases, anim::f_Placement(0.0f, 0.0f, 1.0f, l_upF->m_oPlace.m_fTurn), nullptr);
        l_pRen->f_EndWorld();
    }
}

std::vector<glm::vec4> cSceneCast::f_Shadows() const {
    std::vector<glm::vec4> l_vOut;
    for (const sScenePerson& l_oP : m_vPeople) if (l_oP.m_bShown) l_vOut.push_back(glm::vec4(l_oP.m_oBody.m_v3Feet, l_oP.m_oBody.m_fHeight * 0.3f));
    return l_vOut;
}

}  // namespace toms
