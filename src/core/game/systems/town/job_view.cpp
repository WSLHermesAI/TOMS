// job_view.cpp -- see job_view.h.
#include "job_view.h"

#include "game_settings.h"
#include "render_iface.h"
#include "res_keys.h"
#include "work_names.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace toms {
namespace {

constexpr float g_fW = cJobPlay::m_fFieldW, g_fH = cJobPlay::m_fFieldH;
constexpr size_t g_nMostEffects = 40;

struct sCueLook {   // what a cue shows: its effect (to the left, to the right), the shake, the picture a moment nearer
    eJobCue m_eCue;
    const char* m_pszLeft;
    const char* m_pszRight;
    float m_fShake = 0.0f, m_fPunch = 0.0f;
    bool m_bBehind = false;                      // under what is drawn: dust at the feet
};
const sCueLook g_arrLooks[] = {
    {eJobCue::Good, work_fx::g_pszChopGood, work_fx::g_pszChopGood, 5.0f, 0.012f},
    {eJobCue::Perfect, work_fx::g_pszChopPerfect, work_fx::g_pszChopPerfect, 10.0f, 0.035f},
    {eJobCue::Miss, work_fx::g_pszChopMiss, work_fx::g_pszChopMiss, 4.0f},
    {eJobCue::Get, work_fx::g_pszCatch, work_fx::g_pszCatch, 1.5f, 0.004f},
    {eJobCue::Golden, work_fx::g_pszGoldenCatch, work_fx::g_pszGoldenCatch, 5.0f, 0.025f},
    {eJobCue::Bad, work_fx::g_pszRottenCatch, work_fx::g_pszRottenCatch, 6.0f},
    {eJobCue::Drop, nullptr, nullptr, 3.0f},
    {eJobCue::LogIn, work_fx::g_pszLogIn, work_fx::g_pszLogIn, 1.5f},
    {eJobCue::Land, work_fx::g_pszLand, work_fx::g_pszLand, 1.5f},
    {eJobCue::Step, work_fx::g_pszStep, work_fx::g_pszStep, 0.0f, 0.0f, true},
    {eJobCue::Push, work_fx::g_pszPushL, work_fx::g_pszPushR},
    {eJobCue::Gust, work_fx::g_pszGustL, work_fx::g_pszGustR},
    {eJobCue::Spill, work_fx::g_pszSpillL, work_fx::g_pszSpillR},
    {eJobCue::Splash, work_fx::g_pszSplash, work_fx::g_pszSplash},
    {eJobCue::Fall, work_fx::g_pszFall, work_fx::g_pszFall},
    {eJobCue::Trail, work_fx::g_pszTrail, work_fx::g_pszTrail, 0.0f, 0.0f, true},
    {eJobCue::Ground, work_fx::g_pszGround, work_fx::g_pszGround, 1.0f},
    {eJobCue::Run, work_fx::g_pszStep, work_fx::g_pszStep, 0.0f, 0.0f, true},
    {eJobCue::Shake, work_fx::g_pszFall, work_fx::g_pszFall, 6.0f, 0.012f},
    {eJobCue::Slip, work_fx::g_pszFall, work_fx::g_pszFall, 1.5f},
    {eJobCue::Charge, work_fx::g_pszTap, work_fx::g_pszTap},
    {eJobCue::Hit, work_fx::g_pszHit, work_fx::g_pszHit, 2.0f, 0.004f},
    {eJobCue::Hot, work_fx::g_pszSteam, work_fx::g_pszSteam, 3.0f},
    {eJobCue::Boom, work_fx::g_pszBoom, work_fx::g_pszBoom, 22.0f, 0.03f},
    {eJobCue::Keg, work_fx::g_pszLogIn, work_fx::g_pszLogIn, 1.0f},
    {eJobCue::Blast, work_fx::g_pszBlast, work_fx::g_pszBlast, 18.0f, 0.06f},
    {eJobCue::Rustle, work_fx::g_pszRustle, work_fx::g_pszRustle},
    {eJobCue::Shoot, nullptr, nullptr, 1.5f},
    {eJobCue::Stray, work_fx::g_pszChopMiss, work_fx::g_pszChopMiss, 1.5f},
    {eJobCue::Flee, work_fx::g_pszRustle, work_fx::g_pszRustle},
    {eJobCue::Tap, work_fx::g_pszTap, work_fx::g_pszTap},
    {eJobCue::Finish, work_fx::g_pszFinish, work_fx::g_pszFinish},
};

const struct { const char* m_pszArt; glm::vec4 m_v4Color; } g_arrBars[] = {   // (linear light, as every tint: they look lighter)
    {work_art::g_pszTrack, {0.012f, 0.008f, 0.005f, 0.86f}}, {work_art::g_pszGood, {0.075f, 0.35f, 0.055f, 1.0f}},
    {work_art::g_pszPerfect, {1.0f, 0.56f, 0.05f, 1.0f}}, {work_art::g_pszMark, {1.0f, 1.0f, 1.0f, 1.0f}},
    {work_art::g_pszHot, {1.0f, 0.05f, 0.02f, 1.0f}}};

const glm::vec4* f_BarColor(const char* l_pszArt) {
    for (const auto& l_oB : g_arrBars) if (std::strcmp(l_oB.m_pszArt, l_pszArt) == 0) return &l_oB.m_v4Color;
    return nullptr;
}

}  // namespace

// ---- its files ----

void cJobView::f_Ahead(const std::vector<std::string>& l_vPlays) {
    if (m_bAhead || !m_upRes || !m_pRen) return;
    m_bAhead = true;
    toms::res::cAtlasRes::f_ReadAhead(*m_upRes, key::g_pszAtlasWork);
    toms::res::cParticleRes::f_ReadAhead(*m_upRes, key::g_pszFxTownWork);
    for (const std::string& l_strP : l_vPlays)
        for (const char* l_pszP : {pattern::g_pszJobPlace, pattern::g_pszJobPlaceSoft}) toms::res::cTextureRes::f_ReadAhead(*m_upRes, m_upRes->f_PathFor(l_pszP, l_strP));
}

void cJobView::f_Load() {
    if (!m_upRes) return;
    if (!m_spAtlas) m_spAtlas = m_upRes->f_Get<toms::res::cAtlasRes>(key::g_pszAtlasWork);
    if (!m_spFx) m_spFx = m_upRes->f_Get<toms::res::cParticleRes>(key::g_pszFxTownWork);
    if (m_strPlace == m_oScene.m_strPlay && (m_spPlace || !m_oScene.m_bPlaying)) return;
    const bool l_bOther = m_strPlace != m_oScene.m_strPlay;
    m_strPlace = m_oScene.m_strPlay;
    if (l_bOther) { m_spPlace.reset(); m_spSoft = m_upRes->f_Get<toms::res::cTextureRes>(m_upRes->f_PathFor(pattern::g_pszJobPlaceSoft, m_strPlace)); }
    if (m_oScene.m_bPlaying && !m_spPlace) m_spPlace = m_upRes->f_Get<toms::res::cTextureRes>(m_upRes->f_PathFor(pattern::g_pszJobPlace, m_strPlace));
    for (const auto& l_spT : {m_spPlace, m_spSoft}) if (l_spT && m_pRen) m_pRen->f_SetTextureFilter(l_spT->f_Texture(), true);
    if (l_bOther) {
        const toms::fx::sEffect* l_pAir = m_oSettings.m_bReduceEffects ? nullptr : m_spFx->f_Find(work_fx::g_pszAir + m_strPlace);
        if (l_pAir) m_oAir.f_Play(l_pAir); else m_oAir.f_Stop(true);
    }
}

void cJobView::f_Close() {
    if (m_strPlace.empty() && !m_spAtlas) return;
    m_vLive.clear();
    m_oAir = toms::fx::cEffectInstance();
    m_oScene = sJobScene();
    m_strPlace.clear();
    m_spPlace.reset();
    m_spSoft.reset();
    m_spFx.reset();
    m_spAtlas.reset();
    m_fShake = m_fPunch = 0.0f;
}

// ---- what happened ----

void cJobView::f_Play(const char* l_pszEffect, const sJobCue& l_oC, bool l_bBehind) {
    const toms::fx::sEffect* l_pE = m_spFx ? m_spFx->f_Find(m_oScene.m_strPlay + "_" + l_pszEffect) : nullptr;   // the play's own (the mine's stone and sparks)...
    if (!l_pE && m_spFx) l_pE = m_spFx->f_Find(l_pszEffect);                                                     // ...or the one all share
    if (!l_pE) return;
    if (m_vLive.size() >= g_nMostEffects) m_vLive.erase(m_vLive.begin());
    m_vLive.emplace_back();
    m_vLive.back().m_bBehind = l_bBehind;
    m_vLive.back().m_oFx.f_SetTransform(toms::anim::f_Placement(l_oC.m_fX, l_oC.m_fY));
    m_vLive.back().m_oFx.f_Play(l_pE);
}

void cJobView::f_Update(int l_iDtMs, sJobScene l_oScene, const std::vector<sJobCue>& l_vCues) {
    const float l_fDt = (float)std::clamp(l_iDtMs, 0, 100) / 1000.0f;
    if (l_oScene.m_bPlaying && !m_oScene.m_bPlaying) m_vLive.clear();   // a new go
    m_oScene = std::move(l_oScene);
    f_Load();
    m_fClock += l_fDt;
    m_fShake *= std::exp(-9.0f * l_fDt);
    m_fPunch *= std::exp(-8.0f * l_fDt);
    m_oAir.f_Update(l_fDt);
    for (sLive& l_oL : m_vLive) l_oL.m_oFx.f_Update(l_fDt);
    m_vLive.erase(std::remove_if(m_vLive.begin(), m_vLive.end(), [](const sLive& l_oL) { return l_oL.m_oFx.f_Finished(); }), m_vLive.end());
    for (const sJobCue& l_oC : l_vCues)
        for (const sCueLook& l_oL : g_arrLooks) {
            if (l_oL.m_eCue != l_oC.m_eKind) continue;
            if (const char* l_pszE = l_oC.m_iWay < 0 ? l_oL.m_pszLeft : l_oL.m_pszRight) f_Play(l_pszE, l_oC, l_oL.m_bBehind);
            if (!m_oSettings.m_bReduceEffects) { m_fShake = std::max(m_fShake, l_oL.m_fShake); m_fPunch = std::max(m_fPunch, l_oL.m_fPunch); }
        }
}

// ---- drawing ----

cJobView::sFit cJobView::f_Fit() const {   // as big as the canvas lets it be, in its middle
    sFit l_oF;
    if (!m_pRen) return l_oF;
    const glm::vec2 l_v2C((float)m_pRen->f_Width(), (float)m_pRen->f_Height());
    l_oF.m_fScale = std::min(l_v2C.x / g_fW, l_v2C.y / g_fH);
    l_oF.m_v2At = (l_v2C - glm::vec2(g_fW, g_fH) * l_oF.m_fScale) * 0.5f;
    return l_oF;
}

glm::vec2 cJobView::f_ToField(float l_fX, float l_fY) const {
    const sFit l_oF = f_Fit();
    return (glm::vec2(l_fX, l_fY) - l_oF.m_v2At) / l_oF.m_fScale;
}

void cJobView::f_Quad(const float l_arrRect[4], const float l_arrUv[4], const glm::vec4& l_v4Color, uint16_t l_u16Tex) {
    sQuad l_oQ{};
    for (int l_iI = 0; l_iI < 4; l_iI++) { l_oQ.m_arrRect[l_iI] = l_arrRect[l_iI]; l_oQ.m_arrUv[l_iI] = l_arrUv[l_iI]; l_oQ.m_arrTint[l_iI] = l_v4Color[l_iI]; }
    l_oQ.m_u16Texture = l_u16Tex;
    m_pRen->f_DrawSprite(l_oQ);
}

void cJobView::f_DrawPlace(const sFit& l_oF) {
    const float l_fCw = (float)m_pRen->f_Width(), l_fCh = (float)m_pRen->f_Height();
    const bool l_bPlace = m_oScene.m_bPlaying && m_spPlace && m_spPlace->f_Ok();
    const float l_fOver = std::clamp(l_fCw / (g_fW * l_oF.m_fScale), 1.04f, 1.14f);   // over the field's edge: a shake shows no gap
    if (m_spSoft && m_spSoft->f_Ok()) {   // the whole canvas: a square picture, cut to its shape
        const float l_fA = l_fCw / l_fCh, l_fU = std::min(1.0f, l_fA) * 0.5f, l_fV = std::min(1.0f, 1.0f / l_fA) * 0.5f;
        const float l_arrR[4] = {0.0f, 0.0f, l_fCw, l_fCh}, l_arrUv[4] = {0.5f - l_fU, 0.5f - l_fV, 0.5f + l_fU, 0.5f + l_fV};
        f_Quad(l_arrR, l_arrUv, glm::vec4(1.0f), m_spSoft->f_Texture());
    }
    if (!l_bPlace) return;
    const float l_fW = g_fW * l_oF.m_fScale * l_fOver, l_fH = g_fH * l_oF.m_fScale * l_fOver;
    const glm::vec2 l_v2Mid = l_oF.m_v2At + glm::vec2(g_fW, g_fH) * 0.5f * l_oF.m_fScale;
    const float l_arrR[4] = {l_v2Mid.x - l_fW * 0.5f, l_v2Mid.y - l_fH * 0.5f, l_fW, l_fH};
    const float l_fZoom = 1.0f + 0.55f * m_oScene.m_fNear, l_fHalf = 0.5f / l_fZoom, l_fMidV = 0.5f - (l_fZoom - 1.0f) * 60.0f / (g_fH * l_fZoom);   // walked into: it grows round the end of its path
    const float l_arrUv[4] = {0.5f - l_fHalf, std::max(0.0f, l_fMidV - l_fHalf), 0.5f + l_fHalf, l_fMidV + l_fHalf};
    f_Quad(l_arrR, l_arrUv, glm::vec4(1.0f), m_spPlace->f_Texture());
}

void cJobView::f_DrawSprite(const sJobSprite& l_oS, const sFit& l_oF) {
    const toms::sAtlasRegion* l_pR = m_spAtlas->f_Find(l_oS.m_pszArt);
    if (!l_pR || l_oS.m_fAlpha <= 0.0f || m_spAtlas->f_PageTextures().empty()) return;
    const float l_fA = l_oS.m_fTurn * 0.01745329f, l_fC = std::cos(l_fA), l_fS = std::sin(l_fA), l_fHw = l_oS.m_fW * 0.5f, l_fHh = l_oS.m_fH * 0.5f;
    const glm::vec2 l_arrC[4] = {{-l_fHw, -l_fHh}, {l_fHw, -l_fHh}, {l_fHw, l_fHh}, {-l_fHw, l_fHh}};
    sQuad l_oQ{};
    l_oQ.m_bHasCorners = true;
    for (int l_iI = 0; l_iI < 4; l_iI++) {
        l_oQ.m_arrCorners[l_iI * 2] = l_oF.m_v2At.x + (l_oS.m_fX + l_arrC[l_iI].x * l_fC - l_arrC[l_iI].y * l_fS) * l_oF.m_fScale;
        l_oQ.m_arrCorners[l_iI * 2 + 1] = l_oF.m_v2At.y + (l_oS.m_fY + l_arrC[l_iI].x * l_fS + l_arrC[l_iI].y * l_fC) * l_oF.m_fScale;
        l_oQ.m_arrUv[l_iI] = l_pR->m_arrUv[l_iI];
    }
    const bool l_bGlow = std::strcmp(l_oS.m_pszArt, work_art::g_pszGlow) == 0, l_bShadow = std::strcmp(l_oS.m_pszArt, work_art::g_pszShadow) == 0;
    const glm::vec4 l_v4Color = l_bGlow ? glm::vec4(1.0f, 0.58f, 0.14f, l_oS.m_fAlpha) : l_bShadow ? glm::vec4(0.0f, 0.0f, 0.0f, l_oS.m_fAlpha) : glm::vec4(1.0f, 1.0f, 1.0f, l_oS.m_fAlpha);
    for (int l_iI = 0; l_iI < 4; l_iI++) l_oQ.m_arrTint[l_iI] = l_v4Color[l_iI];
    l_oQ.m_bAdditive = l_bGlow;
    l_oQ.m_u16Texture = m_spAtlas->f_PageTextures().front();
    m_pRen->f_DrawSprite(l_oQ);
}

void cJobView::f_DrawBar(const sJobSprite& l_oS, const sFit& l_oF, const glm::vec4& l_v4Color) {   // round ends, the middle stretched
    const toms::sAtlasRegion* l_pR = m_spAtlas->f_Find(work_art::g_pszBar);
    if (!l_pR || m_spAtlas->f_PageTextures().empty() || l_oS.m_fW <= 0.0f) return;
    const float l_fCap = std::min(l_oS.m_fW, l_oS.m_fH) * 0.5f, l_fUcap = (l_pR->m_arrUv[2] - l_pR->m_arrUv[0]) * (float)l_pR->m_iH * 0.5f / (float)l_pR->m_iW;
    const float l_arrX[4] = {l_oS.m_fX - l_oS.m_fW * 0.5f, l_oS.m_fX - l_oS.m_fW * 0.5f + l_fCap, l_oS.m_fX + l_oS.m_fW * 0.5f - l_fCap, l_oS.m_fX + l_oS.m_fW * 0.5f};
    if (l_oS.m_fH > l_oS.m_fW) {   // the mark: upright, square
        const float l_arrR[4] = {l_oF.m_v2At.x + l_arrX[0] * l_oF.m_fScale, l_oF.m_v2At.y + (l_oS.m_fY - l_oS.m_fH * 0.5f) * l_oF.m_fScale, l_oS.m_fW * l_oF.m_fScale, l_oS.m_fH * l_oF.m_fScale};
        const float l_fMid = (l_pR->m_arrUv[0] + l_pR->m_arrUv[2]) * 0.5f, l_fMidV = (l_pR->m_arrUv[1] + l_pR->m_arrUv[3]) * 0.5f, l_arrUv[4] = {l_fMid, l_fMidV, l_fMid, l_fMidV};
        f_Quad(l_arrR, l_arrUv, l_v4Color, m_spAtlas->f_PageTextures().front());
        return;
    }
    const float l_arrU[4] = {l_pR->m_arrUv[0], l_pR->m_arrUv[0] + l_fUcap, l_pR->m_arrUv[2] - l_fUcap, l_pR->m_arrUv[2]};
    for (int l_iI = 0; l_iI < 3; l_iI++) {
        const float l_arrR[4] = {l_oF.m_v2At.x + l_arrX[l_iI] * l_oF.m_fScale, l_oF.m_v2At.y + (l_oS.m_fY - l_oS.m_fH * 0.5f) * l_oF.m_fScale, (l_arrX[l_iI + 1] - l_arrX[l_iI]) * l_oF.m_fScale, l_oS.m_fH * l_oF.m_fScale};
        const float l_arrUv[4] = {l_arrU[l_iI], l_pR->m_arrUv[1], l_arrU[l_iI + 1], l_pR->m_arrUv[3]};
        if (l_arrR[2] > 0.01f) f_Quad(l_arrR, l_arrUv, l_v4Color, m_spAtlas->f_PageTextures().front());
    }
}

void cJobView::f_DrawBars(const sFit& l_oF) {   // over everything on the field: its time, and what the player times or levels
    const float l_fLeft = m_oScene.m_fLeft;
    const glm::vec4 l_v4Time = l_fLeft > 0.25f ? glm::vec4(0.95f, 0.50f, 0.08f, 1.0f) : glm::vec4(1.0f, 0.12f + 0.1f * std::sin(m_fClock * 14.0f), 0.04f, 1.0f);
    f_DrawBar({nullptr, 350.0f, 45.0f, 646.0f, 12.0f}, l_oF, glm::vec4(0.0f, 0.0f, 0.0f, 0.62f));
    if (l_fLeft > 0.0f) f_DrawBar({nullptr, 30.0f + 320.0f * l_fLeft, 45.0f, 640.0f * l_fLeft, 7.0f}, l_oF, l_v4Time);
    for (const sJobSprite& l_oS : m_oScene.m_vSprites)
        if (const glm::vec4* l_pC = f_BarColor(l_oS.m_pszArt)) {
            if (std::strcmp(l_oS.m_pszArt, work_art::g_pszMark) == 0) f_DrawBar({nullptr, l_oS.m_fX, l_oS.m_fY, l_oS.m_fW + 4.0f, l_oS.m_fH + 4.0f}, l_oF, glm::vec4(0.0f, 0.0f, 0.0f, 0.75f));
            f_DrawBar(l_oS, l_oF, glm::vec4(glm::vec3(*l_pC), l_pC->a * l_oS.m_fAlpha));
        }
}

void cJobView::f_DrawEffects(const sFit& l_oF, bool l_bBehind) {
    const glm::mat3 l_mat3At(l_oF.m_fScale, 0.0f, 0.0f, 0.0f, l_oF.m_fScale, 0.0f, l_oF.m_v2At.x, l_oF.m_v2At.y, 1.0f);
    if (l_bBehind && m_oAir.f_Effect()) m_oAir.f_Draw(m_pRen, m_spFx->f_Atlases(), l_mat3At, nullptr);
    for (sLive& l_oL : m_vLive) if (l_oL.m_bBehind == l_bBehind) l_oL.m_oFx.f_Draw(m_pRen, m_spFx->f_Atlases(), l_mat3At, nullptr);
}

void cJobView::f_Draw() {
    if (!m_pRen || !m_spAtlas || !m_spFx || m_strPlace.empty()) return;
    const float l_fCw = (float)m_pRen->f_Width();
    sFit l_oF = f_Fit();
    const glm::vec2 l_v2Mid = l_oF.m_v2At + glm::vec2(g_fW, g_fH) * 0.5f * l_oF.m_fScale;
    l_oF.m_fScale *= 1.0f + m_fPunch;
    l_oF.m_v2At = l_v2Mid - glm::vec2(g_fW, g_fH) * 0.5f * l_oF.m_fScale + glm::vec2(std::sin(m_fClock * 91.0f), std::cos(m_fClock * 77.0f)) * m_fShake * l_oF.m_fScale;
    f_DrawPlace(l_oF);
    if (!m_oScene.m_bPlaying) { f_DrawEffects(l_oF, true); f_DrawEffects(l_oF, false); return; }
    f_DrawEffects(l_oF, true);
    for (const sJobSprite& l_oS : m_oScene.m_vSprites) if (!f_BarColor(l_oS.m_pszArt)) f_DrawSprite(l_oS, l_oF);
    f_DrawEffects(l_oF, false);
    if (const toms::sAtlasRegion* l_pR = m_spAtlas->f_Find(work_art::g_pszShade); l_pR && !m_spAtlas->f_PageTextures().empty()) {   // behind the words at the top
        const float l_arrR[4] = {0.0f, 0.0f, l_fCw, 150.0f};
        f_Quad(l_arrR, l_pR->m_arrUv, glm::vec4(0.0f, 0.0f, 0.0f, 0.72f), m_spAtlas->f_PageTextures().front());
    }
    f_DrawBars(f_Fit());   // (read by the player: they do not shake)
}

}  // namespace toms
