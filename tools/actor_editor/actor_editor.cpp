// actor_editor.cpp -- see actor_editor.h.
#include "actor_editor.h"

#include "field_keys.h"
#include "game_names.h"
#include "res_keys.h"
#include "save_system.h"
#include "test_post.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>

namespace toms::next {

namespace {

constexpr float g_fRestMs = 600.0f;       // a clip that repeats waits this long after its end
constexpr float g_fSkin = 0.26f;          // a monster's aim point to its skin (heights), as in the battle (battle_system_actors.cpp)

glm::vec3 f_Vec3(const nlohmann::json& l_jO, const char* l_pszKey, const glm::vec3& l_v3Default) {
    const auto l_itV = l_jO.find(l_pszKey);
    if (l_itV == l_jO.end() || !l_itV->is_array() || l_itV->size() < 3) return l_v3Default;
    return {(*l_itV)[0].get<float>(), (*l_itV)[1].get<float>(), (*l_itV)[2].get<float>()};
}

nlohmann::json f_Part(const nlohmann::json& l_jO, const char* l_pszKey) { return l_jO.value(l_pszKey, nlohmann::json::object()); }

}  // namespace

// ---- start ----

bool cActorEditor::f_Start(const std::string& l_strAssetDir, bool l_bWait, std::string& l_strError) {
    m_strAssetDir = l_strAssetDir;
    m_bWait = l_bWait;
    m_upRen = std::make_unique<cBgfxRenderer>();
    m_upRen->f_Init(1280, 720);
    m_upRes = std::make_unique<res::cResourceManager>(m_upRen.get());
    m_upRes->f_SetRoot(l_strAssetDir);
    if (!m_upRes->f_LoadManifest("resources.json", &l_strError)) return false;
    auto l_fnPath = [this](const std::string& l_strPath) { return m_upRes->f_Resolve(l_strPath); };
    m_oModels.f_SetResolve([this](const std::string& l_strPath) { return m_strAssetDir + "/" + l_strPath; });
    m_oModels.f_SetWait(true);   // (an editor may wait for a file)
    m_oAudio.f_Init(l_fnPath);
    if (!m_oFile.f_Open(l_fnPath(key::g_pszDataActors3d), l_strError)) return false;
    m_oWeapons = f_LoadWeaponPlay(l_fnPath(key::g_pszDataWeaponPlay));
    m_spFx = m_upRes->f_Get<res::cParticleRes>(key::g_pszFxBattle);
    if (!m_spFx->f_Ok()) { l_strError = m_spFx->f_Error(); return false; }
    const nlohmann::json l_jStages = f_ReadJsonFileSafe(l_fnPath(key::g_pszDataBattle)).value(field::g_pszStages3d, nlohmann::json::array());
    if (l_jStages.empty()) { l_strError = "battle.json has no 3D stage"; return false; }
    m_jStage = l_jStages[0];
    m_strStageKey = m_jStage.dump();
    m_spPost = f_MakeTestPost();
    m_oPostPose.f_Bind(m_spPost.get());
    m_oPostPose.f_UpdateWorld();
    f_ListEveryone();
    f_Pick(0);
    return true;
}

void cActorEditor::f_Stop() {
    m_vFx.clear();
    m_upActor.reset();
    m_upTarget.reset();
    m_oStage.f_Shutdown();
    m_spFx.reset();
    if (m_upRes) m_upRes->f_DetachRenderer();
    if (m_upRen) m_upRen->f_Destroy();
}

void cActorEditor::f_ListEveryone() {
    const cActorBook& l_oB = m_oFile.f_Book();
    const nlohmann::json l_jHero = f_Part(l_oB.f_Json(), field::g_pszHero), l_jMonsters = f_Part(l_oB.f_Json(), field::g_pszMonsters);
    std::set<std::string> l_setSeen;
    for (const bool l_bWalk : {false, true})
        for (const auto& l_oI : l_jHero.items()) {
            const std::string l_strActor = l_oB.f_Hero(l_oI.key(), l_bWalk);
            if (l_strActor.empty()) continue;
            m_vWho.push_back({std::string("Hero, ") + l_oI.key() + (l_bWalk ? " (walking)" : " (battle)"), l_strActor, l_oI.key(), false});
            l_setSeen.insert(l_strActor);
        }
    for (const auto& l_oI : l_jMonsters.items()) {
        const std::string l_strActor = l_oB.f_Monster(l_oI.key());
        m_vWho.push_back({"Monster, " + l_oI.key(), l_strActor, std::string(), true});
        m_vTargets.push_back(l_strActor);
        l_setSeen.insert(l_strActor);
    }
    for (const std::string& l_strActor : l_oB.f_Names())
        if (!l_setSeen.count(l_strActor)) m_vWho.push_back({"Shared: " + l_strActor, l_strActor, std::string(), false});
}

void cActorEditor::f_Pick(int l_iWho) {
    if (l_iWho < 0 || l_iWho >= (int)m_vWho.size()) return;
    m_iWho = l_iWho;
    if (const sActorDef* l_pD = m_oFile.f_Book().f_Find(m_vWho[(size_t)l_iWho].m_strActor)) m_oDef = *l_pD;
    m_iTargetMade = -1;
    f_Make();
    const glm::vec3 l_v3Feet = f_Vec3(f_Part(m_jStage, field::g_pszMarks), m_vWho[(size_t)l_iWho].m_bMonster ? field::g_pszMonster : field::g_pszHero, glm::vec3(0.0f));
    m_v3Focus = l_v3Feet + glm::vec3(0.0f, 0.95f, 0.0f);
    f_Play(m_upActor && m_upActor->f_Has(m_strClip) ? m_strClip : std::string(state::g_pszIdle));
}

bool cActorEditor::f_PickByName(const std::string& l_strActor) {
    for (size_t l_nI = 0; l_nI < m_vWho.size(); l_nI++)
        if (m_vWho[l_nI].m_strActor == l_strActor) { f_Pick((int)l_nI); return true; }
    return false;
}

void cActorEditor::f_Make() {
    m_vFx.clear();
    m_strError.clear();
    m_upActor = cActor3D::f_Make(m_oDef, m_oModels);
    if (!m_upActor) {
        m_strError = m_oDef.m_strClips.empty() ? "It has no clips of its own: a weapon's hero is based on it." : "A file of it does not load:";
        for (const std::string& l_strF : m_oDef.f_Files()) if (m_oModels.f_Failed(l_strF)) m_strError += "\n" + l_strF;
        return;
    }
    m_upActor->f_SetOnEvent([this](const sActorCue& l_oC) { f_OnCue(l_oC); });
    f_Stand();
}

void cActorEditor::f_SetDef(const sActorDef& l_oDef) {
    const sActorDef l_oOld = m_oDef;
    m_oDef = l_oDef;
    m_oFile.f_Set(m_oDef);
    bool l_bNew = !m_upActor || l_oOld.f_Files() != m_oDef.f_Files() || l_oOld.m_vAttach.size() != m_oDef.m_vAttach.size();
    for (size_t l_nI = 0; !l_bNew && l_nI < m_oDef.m_vAttach.size(); l_nI++)   // (its bone is looked up as it is made)
        l_bNew = l_oOld.m_vAttach[l_nI].m_strBone != m_oDef.m_vAttach[l_nI].m_strBone || l_oOld.m_vAttach[l_nI].m_strName != m_oDef.m_vAttach[l_nI].m_strName;
    if (!l_bNew) { m_upActor->f_SetDef(m_oDef); return; }
    const float l_fMs = f_TimeMs();
    f_Make();
    if (m_upActor && !m_strClip.empty()) { m_upActor->f_Play(m_strClip, true); m_upActor->f_SkipTo(l_fMs); }
}

void cActorEditor::f_ReloadDef() {
    if (m_iWho < 0) return;
    if (const sActorDef* l_pD = m_oFile.f_Book().f_Find(m_vWho[(size_t)m_iWho].m_strActor)) m_oDef = *l_pD;
    const float l_fMs = f_TimeMs();
    f_Make();
    if (m_upActor && !m_strClip.empty()) { m_upActor->f_Play(m_strClip, true); m_upActor->f_SkipTo(l_fMs); }
}

// ---- where they stand: on the battle's marks, facing each other ----

void cActorEditor::f_Stand() {
    const nlohmann::json l_jMarks = f_Part(m_jStage, field::g_pszMarks), l_jHigh = f_Part(m_jStage, field::g_pszHeights);
    const bool l_bMonster = m_iWho >= 0 && m_vWho[(size_t)m_iWho].m_bMonster;
    const glm::vec3 l_v3Hero = f_Vec3(l_jMarks, field::g_pszHero, {-1.9f, 0.0f, 2.2f}), l_v3Foe = f_Vec3(l_jMarks, field::g_pszMonster, {0.5f, 0.0f, -1.5f});
    const glm::vec3 l_v3Me = l_bMonster ? l_v3Foe : l_v3Hero, l_v3You = l_bMonster ? l_v3Hero : l_v3Foe;
    const float l_fHero = l_jHigh.value(field::g_pszHero, 1.8f), l_fFoe = l_jHigh.value(field::g_pszBig, 3.0f);
    const float l_fYaw = std::atan2(l_v3You.x - l_v3Me.x, l_v3You.z - l_v3Me.z);
    if (m_iTargetMade != m_iTarget) {
        m_iTargetMade = m_iTarget;
        m_upTarget.reset();
        const sActorDef* l_pD = m_iTarget > 0 && m_iTarget <= (int)m_vTargets.size() ? m_oFile.f_Book().f_Find(m_vTargets[(size_t)m_iTarget - 1]) : nullptr;
        if (l_pD) m_upTarget = cActor3D::f_Make(*l_pD, m_oModels);
        if (m_upTarget) m_upTarget->f_Play(state::g_pszIdle, true);
    }
    if (m_upTarget) {
        m_upTarget->f_Stand(l_v3You, l_fYaw + 3.14159265f, l_bMonster ? l_fHero : l_fFoe);
        m_upTarget->f_SetTarget(l_v3Me + glm::vec3(0.0f, 1.0f, 0.0f));
    }
    if (!m_upActor) return;
    m_upActor->f_Stand(l_v3Me, l_fYaw, l_bMonster ? l_fFoe : l_fHero);
    m_upActor->f_SetTarget(f_TargetPoint());
}

glm::vec3 cActorEditor::f_TargetPoint() const {
    const nlohmann::json l_jMarks = f_Part(m_jStage, field::g_pszMarks);
    const bool l_bMonster = m_iWho >= 0 && m_vWho[(size_t)m_iWho].m_bMonster;
    const glm::vec3 l_v3Hero = f_Vec3(l_jMarks, field::g_pszHero, glm::vec3(0.0f)), l_v3Foe = f_Vec3(l_jMarks, field::g_pszMonster, glm::vec3(0.0f));
    const glm::vec3 l_v3You = l_bMonster ? l_v3Hero : l_v3Foe, l_v3Me = l_bMonster ? l_v3Foe : l_v3Hero;
    const glm::vec3 l_v3Out = glm::normalize(glm::vec3(l_v3Me.x - l_v3You.x, 0.0f, l_v3Me.z - l_v3You.z) + glm::vec3(1e-6f, 0.0f, 0.0f));
    if (m_upTarget) return m_upTarget->f_FxPoint() + l_v3Out * (l_bMonster ? 0.0f : g_fSkin * m_upTarget->f_Height());
    return l_v3You + glm::vec3(0.0f, 1.1f, 0.0f) + l_v3Out * 0.3f;   // the post's padded middle
}

// ---- playing ----

std::string cActorEditor::f_ClipName() const { return m_upActor ? m_upActor->f_ClipName(m_strClip) : std::string(); }

void cActorEditor::f_Play(const std::string& l_strClip) {
    m_strClip = l_strClip;
    m_vFx.clear();
    m_fRestMs = 0.0f;
    m_bPaused = false;
    if (!m_upActor) return;
    f_Stand();
    m_upActor->f_Stop();   // (no blending: the clip from its first pose, as the editor's time line shows it)
    m_upActor->f_Play(l_strClip, true);
}

void cActorEditor::f_Seek(float l_fMs) {
    m_bPaused = true;
    m_vFx.clear();
    if (m_upActor) { f_Stand(); m_upActor->f_Seek(std::clamp(l_fMs, 0.0f, (float)f_LengthMs())); }
}

int cActorEditor::f_ArrowLandsMs() const {
    const auto l_itE = m_oDef.m_mapEvents.find(f_ClipName());
    if (m_oDef.m_oShot.m_strModel.empty() || l_itE == m_oDef.m_mapEvents.end()) return -1;
    for (const sActorEvent& l_oE : l_itE->second) if (l_oE.m_strDo == actor_do::g_pszRelease) return l_oE.m_iMs + m_oDef.m_oShot.m_iFlightMs;
    return -1;
}

void cActorEditor::f_Update(float l_fMs) {
    f_Stand();
    if (m_bPaused || !m_upActor) return;
    const float l_fDt = l_fMs * m_fSpeed, l_fBefore = m_upActor->f_TimeMs();
    m_upActor->f_Update(l_fDt);
    const float l_fHit = (float)m_oDef.f_HitMs(f_ClipName());
    if (l_fHit >= 0.0f && l_fBefore < l_fHit && m_upActor->f_TimeMs() >= l_fHit) f_Hit();
    if (m_upTarget) {
        m_upTarget->f_Update(l_fDt);
        if (m_upTarget->f_Finished()) m_upTarget->f_Play(state::g_pszIdle, true);
    }
    m_fPostLean *= std::exp(-l_fDt / 180.0f);
    for (sPlaying& l_oP : m_vFx) {
        if (!l_oP.m_oPlace.m_strFollow.empty() && !l_oP.m_bTarget) m_upActor->f_Point(l_oP.m_oPlace.m_strFollow, l_oP.m_oPlace.m_v3Offset, l_oP.m_oPlace.m_v3At);
        l_oP.m_oFx.f_Update(l_fDt / 1000.0f);
    }
    m_vFx.erase(std::remove_if(m_vFx.begin(), m_vFx.end(), [](const sPlaying& l_oP) { return l_oP.m_oFx.f_Finished(); }), m_vFx.end());
    if (!m_upActor->f_Finished()) return;
    m_fRestMs += l_fDt;
    if (m_fRestMs >= g_fRestMs && m_bRepeat) {
        m_fRestMs = 0.0f;
        m_upActor->f_Play(m_strClip, true);
    }
}

// The blow lands: what the battle does then
void cActorEditor::f_Hit() {
    sFxPlace l_oP;
    l_oP.m_bWorld = true;
    l_oP.m_v3At = f_TargetPoint();
    f_StartFx(f_WeaponFx(true), l_oP, true);
    m_fPostLean = 1.0f;
    if (m_upTarget) m_upTarget->f_Play(state::g_pszHurt, true);
}

std::string cActorEditor::f_WeaponFx(bool l_bHit) const {
    const std::string l_strWeapon = m_iWho >= 0 ? m_vWho[(size_t)m_iWho].m_strWeapon : std::string();
    if (l_strWeapon.empty()) return std::string();
    const sWeaponFx* l_pF = f_WeaponFxEntry(m_oWeapons.f_Get(l_strWeapon), m_iWeaponLevel);
    if (!l_pF) l_pF = f_WeaponFxEntry(m_oWeapons.f_Get("default"), m_iWeaponLevel);
    return !l_pF ? std::string() : l_bHit ? l_pF->m_strHit : l_pF->m_strRelease;
}

void cActorEditor::f_OnCue(const sActorCue& l_oC) {
    if (l_oC.m_eKind == sActorCue::eKind::Sound) { m_oAudio.f_Play(l_oC.m_strName); return; }
    sFxPlace l_oP;
    l_oP.m_bWorld = true;
    l_oP.m_v3At = l_oC.m_v3At;
    l_oP.m_strFollow = l_oC.m_strFollow;
    l_oP.m_v3Offset = l_oC.m_v3Offset;
    l_oP.m_fScale = l_oC.m_fScale;
    l_oP.m_fTurn = l_oC.m_fTurn;
    f_StartFx(l_oC.m_strName == actor_fx::g_pszWeaponRelease ? f_WeaponFx(false) : l_oC.m_strName, l_oP, l_oC.m_bOnTarget);
}

void cActorEditor::f_Try(const sActorEvent& l_oE) {
    if (l_oE.m_strDo == actor_do::g_pszSound) { m_oAudio.f_Play(l_oE.m_strName); return; }
    if (l_oE.m_strDo != actor_do::g_pszFx || !m_upActor) return;
    sActorCue l_oC;
    l_oC.m_strName = l_oE.m_strName;
    const std::string l_strOn = l_oE.m_strOn.empty() ? m_oDef.m_strFxAt : l_oE.m_strOn;
    if (!m_upActor->f_Point(l_strOn, l_oE.m_v3At, l_oC.m_v3At)) l_oC.m_v3At = m_upActor->f_FxPoint();
    l_oC.m_fScale = l_oE.m_fScale;
    l_oC.m_fTurn = l_oE.m_fTurn;
    m_bPaused = false;
    f_OnCue(l_oC);
}

void cActorEditor::f_StartFx(const std::string& l_strName, const sFxPlace& l_oP, bool l_bTarget) {
    if (l_strName.empty()) return;   // (a weapon's level without one)
    const fx::sEffect* l_pE = m_spFx->f_Find(l_strName);
    if (!l_pE) { std::fprintf(stderr, "[actor] battle.particle has no effect '%s'\n", l_strName.c_str()); m_nEffectsMissing++; return; }
    sPlaying l_oNew;
    l_oNew.m_oPlace = l_oP;
    l_oNew.m_oPlace.m_fMetresPerPx = f_GameMetresPerPx(l_oP.m_v3At);
    l_oNew.m_bTarget = l_bTarget;
    l_oNew.m_oFx.f_Play(l_pE, ++m_uSeed);
    m_vFx.push_back(std::move(l_oNew));
    m_nEffectsPlayed++;
}

// An effect is as big as from the battle's camera, wherever this one stands
float cActorEditor::f_GameMetresPerPx(const glm::vec3& l_v3P) const {
    const nlohmann::json l_jCam = f_Part(m_jStage, field::g_pszCamera);
    const glm::vec3 l_v3Eye = f_Vec3(l_jCam, field::g_pszEye, {0.0f, 1.6f, 7.5f}), l_v3Look = f_Vec3(l_jCam, field::g_pszLook, {0.0f, 1.0f, -1.5f});
    const float l_fDeep = std::max(0.5f, glm::dot(l_v3P - l_v3Eye, glm::normalize(l_v3Look - l_v3Eye)));
    return 2.0f * std::tan(glm::radians(l_jCam.value(field::g_pszFov, 45.0f)) * 0.5f) * l_fDeep / 720.0f;
}

// ---- names ----

std::vector<std::string> cActorEditor::f_EffectNames() const {
    std::vector<std::string> l_vOut{actor_fx::g_pszWeaponRelease};
    for (const fx::sEffect& l_oE : m_spFx->f_File().m_vEffects) l_vOut.push_back(l_oE.m_strName);
    std::sort(l_vOut.begin() + 1, l_vOut.end());
    return l_vOut;
}

std::vector<std::string> cActorEditor::f_SoundKeys() const {
    std::vector<std::string> l_vOut;
    for (const std::string& l_strK : m_upRes->f_Keys()) if (l_strK.compare(0, 4, "sfx.") == 0) l_vOut.push_back(l_strK);
    std::sort(l_vOut.begin(), l_vOut.end());
    return l_vOut;
}

// ---- the camera ----

void cActorEditor::f_ViewFrom(float l_fYawDeg, float l_fPitchDeg) {
    m_bGameCamera = false;
    m_fYaw = l_fYawDeg;
    m_fPitch = l_fPitchDeg;
}

void cActorEditor::f_Orbit(float l_fDx, float l_fDy) {
    m_bGameCamera = false;
    m_fYaw -= l_fDx * 0.35f;
    m_fPitch = std::clamp(m_fPitch + l_fDy * 0.3f, -10.0f, 85.0f);
}

void cActorEditor::f_Pan(float l_fDx, float l_fDy) {
    m_bGameCamera = false;
    const float l_fA = glm::radians(m_fYaw), l_fK = m_fDistance * 0.0012f;
    m_v3Focus += glm::vec3(-std::cos(l_fA), 0.0f, std::sin(l_fA)) * (l_fDx * l_fK) + glm::vec3(0.0f, l_fDy * l_fK, 0.0f);
}

void cActorEditor::f_Zoom(float l_fSteps) {
    m_bGameCamera = false;
    m_fDistance = std::clamp(m_fDistance * std::pow(0.88f, l_fSteps), 0.4f, 16.0f);
}

cBattleStage::sCamera cActorEditor::f_Camera(uint32_t l_uW, uint32_t l_uH, const sFree& l_oFree) const {
    const nlohmann::json l_jCam = f_Part(m_jStage, field::g_pszCamera);
    cBattleStage::sCamera l_oC;
    l_oC.m_fFovYDeg = l_jCam.value(field::g_pszFov, 45.0f);
    if (m_bGameCamera) {
        l_oC.m_v3Eye = f_Vec3(l_jCam, field::g_pszEye, {0.0f, 1.6f, 7.5f});
        l_oC.m_v3Look = f_Vec3(l_jCam, field::g_pszLook, {0.0f, 1.0f, -1.5f});
    } else {
        const float l_fA = glm::radians(m_fYaw), l_fP = glm::radians(m_fPitch);
        l_oC.m_v3Look = m_v3Focus;
        l_oC.m_v3Eye = m_v3Focus + m_fDistance * glm::vec3(std::sin(l_fA) * std::cos(l_fP), std::sin(l_fP), std::cos(l_fA) * std::cos(l_fP));
        l_oC.m_v3Eye.y = std::max(0.05f, l_oC.m_v3Eye.y);
    }
    if (l_uW && l_uH && l_oFree.m_fW > 1.0f && l_oFree.m_fH > 1.0f) {   // all of the shot in the part the panels leave free: wider, and the camera steps the other way
        const float l_fW = (float)l_uW, l_fH = (float)l_uH, l_fMade = m_bGameCamera ? l_jCam.value(field::g_pszAspect, 4.0f / 3.0f) : 1.0f;
        const float l_fTan = std::tan(glm::radians(l_oC.m_fFovYDeg) * 0.5f) * l_fH / l_oFree.m_fH * std::max(1.0f, l_fMade * l_oFree.m_fH / l_oFree.m_fW);
        l_oC.m_fFovYDeg = std::min(110.0f, glm::degrees(2.0f * std::atan(l_fTan)));
        const glm::vec3 l_v3To = l_oC.m_v3Look - l_oC.m_v3Eye;
        const glm::vec3 l_v3Right = glm::normalize(glm::cross(l_v3To, glm::vec3(0.0f, 1.0f, 0.0f)));
        const float l_fPerPx = 2.0f * std::tan(glm::radians(l_oC.m_fFovYDeg) * 0.5f) * glm::length(l_v3To) / l_fH;
        const glm::vec3 l_v3By = l_v3Right * ((l_fW * 0.5f - l_oFree.m_fX - l_oFree.m_fW * 0.5f) * l_fPerPx) - glm::vec3(0.0f, (l_fH - l_oFree.m_fH) * 0.5f * l_fPerPx, 0.0f);
        l_oC.m_v3Eye += l_v3By;
        l_oC.m_v3Look += l_v3By;
    }
    const nlohmann::json l_jFires = m_jStage.value(field::g_pszFires, nlohmann::json::array());
    for (const nlohmann::json& l_jF : l_jFires)
        l_oC.m_vPoints.push_back({f_Vec3(l_jF, field::g_pszAt, glm::vec3(0.0f)), f_Vec3(l_jF, field::g_pszColor, glm::vec3(1.0f)), l_jF.value(field::g_pszIntensity, 8.0f), l_jF.value(field::g_pszRange, 8.0f)});
    return l_oC;
}

bool cActorEditor::f_ToScreen(const glm::vec3& l_v3P, glm::vec2& l_v2Out) const {
    const glm::vec4 l_v4C = m_mat4ViewProj * glm::vec4(l_v3P, 1.0f);
    if (l_v4C.w < 0.05f) return false;
    l_v2Out = glm::vec2((l_v4C.x / l_v4C.w * 0.5f + 0.5f) * m_v2Window.x, (0.5f - l_v4C.y / l_v4C.w * 0.5f) * m_v2Window.y);
    return true;
}

// ---- drawing: as the game's session does (game_session/session_render.cpp) ----

void cActorEditor::f_Draw(float l_fDtSeconds, uint32_t l_uW, uint32_t l_uH, const sFree& l_oFree) {
    m_v2Window = glm::vec2((float)l_uW, (float)l_uH);
    m_oStage.f_Request(m_jStage, m_strStageKey, m_strAssetDir, m_bWait);
    std::string l_strWhy;
    if (!m_oStage.f_Poll(l_strWhy)) std::fprintf(stderr, "[actor] no stage: %s\n", l_strWhy.c_str());
    const bool l_bStage = m_oStage.f_ReadyFor(m_strStageKey);
    m_upRen->f_SetDeviceSize(l_uW, l_uH);
    if (l_bStage) {
        std::vector<glm::vec4> l_vShadows;
        const nlohmann::json l_jMarks = f_Part(m_jStage, field::g_pszMarks);
        l_vShadows.push_back(glm::vec4(f_Vec3(l_jMarks, field::g_pszMonster, glm::vec3(0.0f)), m_upTarget ? 1.2f : 0.5f));
        m_mat4ViewProj = m_oStage.f_Draw(l_fDtSeconds, l_uW, l_uH, f_Camera(l_uW, l_uH, l_oFree), l_vShadows);
    }
    m_upRen->f_SetSceneViews(cBattleStage::m_u16FirstView, l_bStage ? m_oStage.f_ViewCount() : 0);
    m_upRen->begin();
    if (l_bStage) {
        if (m_upActor) m_upActor->f_Draw(m_upRen.get(), glm::vec4(1.0f));
        if (m_upTarget) m_upTarget->f_Draw(m_upRen.get(), glm::vec4(1.0f));
        else {
            const bool l_bMonster = m_iWho >= 0 && m_vWho[(size_t)m_iWho].m_bMonster;
            const glm::vec3 l_v3At = f_Vec3(f_Part(m_jStage, field::g_pszMarks), l_bMonster ? field::g_pszHero : field::g_pszMonster, glm::vec3(0.0f));
            glm::mat4 l_mat4M = glm::translate(glm::mat4(1.0f), l_v3At);
            l_mat4M = glm::rotate(l_mat4M, -0.28f * m_fPostLean, glm::vec3(1.0f, 0.0f, 0.6f));
            l_mat4M = glm::scale(l_mat4M, glm::vec3(1.9f));
            sWorldModel l_oM;
            l_oM.m_spModel = m_spPost;
            l_oM.m_pPose = &m_oPostPose;
            std::copy(&l_mat4M[0][0], &l_mat4M[0][0] + 16, l_oM.m_arrPlace);
            m_upRen->f_DrawWorldModel(l_oM);
        }
        for (sPlaying& l_oP : m_vFx) {
            const glm::mat4 l_mat4M = f_FxPlaceMatrix(m_mat4ViewProj, l_oP.m_oPlace);
            m_upRen->f_BeginWorld(&l_mat4M[0][0], false);
            l_oP.m_oFx.f_Draw(m_upRen.get(), m_spFx->f_Atlases(), anim::f_Placement(0.0f, 0.0f, 1.0f, l_oP.m_oPlace.m_fTurn), nullptr);
            m_upRen->f_EndWorld();
        }
    }
    m_upRen->end();
    if (!l_bStage) return;
    m_oStage.f_DrawFigures(m_upRen->f_WorldModels());
    m_oStage.f_DrawSprites(m_upRen->f_WorldGroups());
}

}  // namespace toms::next
