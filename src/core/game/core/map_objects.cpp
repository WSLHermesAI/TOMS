// map_objects.cpp -- see map_objects.h. The rules here moved from Game::movePlayer / interact / openDoor / bumpGate
// and the drawing from Game::draw's object pass, unchanged; they now live with the kind of object they belong to.
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "map_objects.h"

#include "game_internal.h"

#include <set>

using namespace toms::game_detail;

namespace map_detail {
const float g_arrWhite[4] = {1, 1, 1, 1};

// A status's picture: render objects (render_object.h, made from JSON by Game::renderFactory_) placed in the object's
// rect each frame -- the one way anything on the floor is drawn (docs/engine/12_RESOURCE_MANAGER.md §4.10). A look has
// parts, drawn in order, each in the rect shrunk by `inset` (a fraction of it) on every side:
//  - a sprite: its whole original frame stretched over the rect (the same quad as Game::spriteQuad);
//  - anything else (a clip, an effect, text, a group): its origin on the rect's bottom centre, scaled so `size`
//    (art pixels: a 32 x 32 sprite's clip by default) fills the rect (as Game::drawClipInRect).
// A clip at the top of a part plays on the floor's clock: looping, the game's idle clock at the tile's own phase (a row
// of slimes out of step); once, from the start of its status. Everything else runs on its own (update).
class cRenderLook : public cMapLook {
public:
    enum class eClock { Idle, Status };
    explicit cRenderLook(eClock l_eClock = eClock::Idle) : m_eClock(l_eClock) {}

    void f_Add(std::shared_ptr<toms::cRenderObject> l_spO, float l_fSizeW = 32, float l_fSizeH = 32, float l_fInset = 0) {
        if (!l_spO) return;
        sPart l_oP;
        l_oP.m_pSprite = dynamic_cast<toms::cSpriteObject*>(l_spO.get());
        l_oP.m_pClip = dynamic_cast<toms::cClipObject*>(l_spO.get());
        l_oP.m_spObj = std::move(l_spO);
        l_oP.m_fSw = l_fSizeW; l_oP.m_fSh = l_fSizeH; l_oP.m_fInset = l_fInset;
        m_vParts.push_back(std::move(l_oP));
    }
    bool f_Empty() const { return m_vParts.empty(); }

    // A render object for a description, cloned from one made before (many slimes share one); null when it cannot be made
    // (the reason is logged once per description).
    static std::shared_ptr<toms::cRenderObject> f_RenderObject(cGame& l_oG, const nlohmann::json& l_jJ) {
        if (!l_oG.m_upRes) return nullptr;
        std::string l_strErr;
        std::shared_ptr<toms::cRenderObject> l_spO = l_oG.m_oRenderFactory.f_Instance(l_jJ, *l_oG.m_upRes, &l_strErr);
        if (!l_spO) {
            static std::set<std::string> l_setTold;
            if (l_setTold.insert(l_jJ.dump()).second) std::fprintf(stderr, "[map] look %s: %s\n", l_jJ.dump().c_str(), l_strErr.c_str());
        }
        return l_spO;
    }

    // A sprite of the game's atlas (the art style's), stretched over the rect; a sprite the atlas lacks draws as the floor,
    // as before. solid: one flat colour in its shape.
    static std::shared_ptr<toms::cRenderObject> f_SpriteObject(cGame& l_oG, std::string l_strName, const float l_arrTint[4], bool l_bSolid = false) {
        if (l_strName.size() > 4 && l_strName.compare(l_strName.size() - 4, 4, ".png") == 0) l_strName.resize(l_strName.size() - 4);
        if (!l_oG.m_oSprites.m_mapIdToLayer.count(l_strName)) l_strName = "floor";
        nlohmann::json l_jJ = {{toms::field::g_pszType, "sprite"}, {toms::field::g_pszName, l_strName}, {toms::field::g_pszTint, {l_arrTint[0], l_arrTint[1], l_arrTint[2], l_arrTint[3]}}};
        if (l_bSolid) l_jJ[toms::field::g_pszSolid] = true;
        return f_RenderObject(l_oG, l_jJ);
    }

    static std::shared_ptr<toms::cRenderObject> f_ClipObject(cGame& l_oG, const std::string& l_strFile, const std::string& l_strClip, const float l_arrTint[4]) {
        return f_RenderObject(l_oG, {{toms::field::g_pszType, "clip"}, {toms::field::g_pszAnim, l_strFile}, {toms::field::g_pszClip, l_strClip}, {toms::field::g_pszTint, {l_arrTint[0], l_arrTint[1], l_arrTint[2], l_arrTint[3]}}});
    }

    bool f_Draw(cGame& l_oG, const sMapView& l_oV, const sMapRect& l_oR, int l_iTileX, int l_iTileY, float l_fStatusMs) const override {
        // the first part decides whether there is anything to draw (a clip without its art: the next look is tried)
        if (m_vParts.empty() || !m_vParts.front().m_spObj->f_Ok()) return false;
        if (m_vParts.front().m_pClip && l_oG.m_oSprites.m_oSpriteAtlas.m_vPages.empty()) return false;
        // placed on the map (the rect without the camera), seen through the camera: an effect stays where it was born
        const glm::mat3 l_mat3Camera = toms::anim::f_Placement(l_oV.m_fOx, l_oV.m_fOy);
        for (const sPart& l_oP : m_vParts) {
            const sMapRect l_oQ{l_oR.m_fX - l_oV.m_fOx + l_oP.m_fInset * l_oR.m_fW, l_oR.m_fY - l_oV.m_fOy + l_oP.m_fInset * l_oR.m_fH, l_oR.m_fW * (1 - 2 * l_oP.m_fInset), l_oR.m_fH * (1 - 2 * l_oP.m_fInset)};
            l_oP.m_spObj->f_SetView(l_mat3Camera);
            if (l_oP.m_pSprite) {
                const toms::sAtlasRegion* l_pA = l_oP.m_pSprite->f_Atlas()->f_Find(l_oP.m_pSprite->f_SpriteName());
                if (!l_pA || l_pA->m_iOrigW <= 0 || l_pA->m_iOrigH <= 0) continue;
                l_oP.m_pSprite->f_SetPos(l_oQ.m_fX + l_pA->m_arrPivot[0] * l_oQ.m_fW, l_oQ.m_fY + l_pA->m_arrPivot[1] * l_oQ.m_fH);
                l_oP.m_pSprite->f_SetScale(l_oQ.m_fW / (float)l_pA->m_iOrigW, l_oQ.m_fH / (float)l_pA->m_iOrigH);
            } else {
                l_oP.m_spObj->f_SetPos(l_oQ.m_fX + l_oQ.m_fW * 0.5f, l_oQ.m_fY + l_oQ.m_fH);
                l_oP.m_spObj->f_SetScale(l_oQ.m_fW / l_oP.m_fSw, l_oQ.m_fH / l_oP.m_fSh);
            }
            if (l_oP.m_pClip) {
                const float l_fLen = l_oP.m_pClip->f_Duration();
                float l_fT;
                if (m_eClock == eClock::Idle) {
                    const double l_dPhase = (double)(((unsigned)l_iTileX * 73856093u ^ (unsigned)l_iTileY * 19349663u) % 997u) / 997.0 * l_fLen;
                    l_fT = l_fLen > 0 ? (float)std::fmod(l_oG.m_oWalk.m_dIdleClockMs / 1000.0 + l_dPhase, (double)l_fLen) : 0.0f;
                } else {
                    l_fT = std::min(l_fStatusMs / 1000.0f, l_fLen);
                }
                l_oP.m_pClip->f_SetTime(l_fT);
            }
            l_oP.m_spObj->f_RenderTree(l_oG.m_pRen);
        }
        return true;
    }
    float f_OnceSeconds() const override {
        const toms::cClipObject* l_pC = m_eClock == eClock::Status && !m_vParts.empty() ? m_vParts.front().m_pClip : nullptr;
        return l_pC ? l_pC->f_Duration() : 0.0f;
    }
    void f_Update(float l_fDt) override {
        for (const sPart& l_oP : m_vParts)
            if (!l_oP.m_pClip) l_oP.m_spObj->f_Update(l_fDt);   // effects and groups; a top clip follows the floor's clock instead
    }

private:
    struct sPart {
        std::shared_ptr<toms::cRenderObject> m_spObj;
        toms::cSpriteObject* m_pSprite = nullptr;   // obj, when it is one (placed by its frame)
        toms::cClipObject* m_pClip = nullptr;       // obj, when it is one (set to the floor's clock)
        float m_fSw = 32, m_fSh = 32, m_fInset = 0;
    };
    eClock m_eClock;
    std::vector<sPart> m_vParts;
};

// An event waiting on its tile: a small swirl of light, like a memory or a thought (the owner, 2026-11-22: "a simple swirl
// animation, like memory thoughts", in place of the old gold plate). Soft motes on two arms spiral in toward a glowing
// heart and fade there while new ones come from the rim, turning slowly; lavender and pale blue, additive (the effects
// atlas's "glow" and "dot"). On the idle clock at the tile's own phase, so two events never turn in step.
class cSwirlLook : public cMapLook {
public:
    explicit cSwirlLook(cGame& l_oG) {
        const std::string l_strFx = l_oG.m_oArt.f_PathOf(toms::key::g_pszAtlasFx);   // the effects atlas, by its key
        m_spGlow = cRenderLook::f_RenderObject(l_oG, {{toms::field::g_pszType, "sprite"}, {toms::field::g_pszAtlas, l_strFx}, {toms::field::g_pszName, "glow"}, {toms::field::g_pszBlend, "add"}});
        m_spDot = cRenderLook::f_RenderObject(l_oG, {{toms::field::g_pszType, "sprite"}, {toms::field::g_pszAtlas, l_strFx}, {toms::field::g_pszName, "dot"}, {toms::field::g_pszBlend, "add"}});
    }
    bool f_Draw(cGame& l_oG, const sMapView& l_oV, const sMapRect& l_oR, int l_iTileX, int l_iTileY, float) const override {
        auto* l_pGlow = dynamic_cast<toms::cSpriteObject*>(m_spGlow.get());
        auto* l_pDot = dynamic_cast<toms::cSpriteObject*>(m_spDot.get());
        if (!l_pGlow || !l_pDot || !l_pGlow->f_Ok() || !l_pDot->f_Ok()) return false;
        const double l_dPhase = (double)(((unsigned)l_iTileX * 73856093u ^ (unsigned)l_iTileY * 19349663u) % 997u) / 997.0;
        const float l_fT = (float)(l_oG.m_oWalk.m_dIdleClockMs / 1000.0 + l_dPhase * 10.0);
        // the swirl's middle: the rect's middle, a little above (it floats); its size from the rect
        const float l_fCx = l_oR.m_fX + l_oR.m_fW * 0.5f, l_fCy = l_oR.m_fY + l_oR.m_fH * 0.5f + std::sin(l_fT * 1.7f) * l_oR.m_fH * 0.03f;
        const float l_fRad = std::min(l_oR.m_fW, l_oR.m_fH) * 0.75f;
        const glm::mat3 l_mat3Camera = toms::anim::f_Placement(0.0f, 0.0f);
        auto l_fnDraw = [&](toms::cSpriteObject* l_pS, float l_fX, float l_fY, float l_fSize, float l_fR, float l_fG, float l_fB, float l_fA) {
            const toms::sAtlasRegion* l_pA = l_pS->f_Atlas()->f_Find(l_pS->f_SpriteName());
            if (!l_pA || l_pA->m_iOrigW <= 0 || l_pA->m_iOrigH <= 0) return;
            l_pS->f_SetView(l_mat3Camera);
            l_pS->f_SetPos(l_fX - l_fSize * 0.5f + l_pA->m_arrPivot[0] * l_fSize, l_fY - l_fSize * 0.5f + l_pA->m_arrPivot[1] * l_fSize);
            l_pS->f_SetScale(l_fSize / (float)l_pA->m_iOrigW, l_fSize / (float)l_pA->m_iOrigH);
            l_pS->m_arrTint[0] = l_fR; l_pS->m_arrTint[1] = l_fG; l_pS->m_arrTint[2] = l_fB; l_pS->m_arrTint[3] = l_fA;
            l_pS->f_RenderTree(l_oG.m_pRen);
        };
        // the heart: a soft glow, breathing
        const float l_fBreath = 0.75f + 0.25f * std::sin(l_fT * 2.3f);
        l_fnDraw(l_pGlow, l_fCx, l_fCy, l_fRad * 1.9f, 0.55f, 0.45f, 0.95f, 0.55f * l_fBreath);
        l_fnDraw(l_pGlow, l_fCx, l_fCy, l_fRad * 0.8f, 0.85f, 0.85f, 1.0f, 0.75f * l_fBreath);
        // the motes: two arms of comets; each comet's life takes it from the rim to the heart along a spiral, a fading
        // tail of smaller dots behind it, so the arms read as curves
        const int l_iPerArm = 4, l_iTail = 7;
        for (int l_iArm = 0; l_iArm < 2; l_iArm++)
            for (int l_iI = 0; l_iI < l_iPerArm; l_iI++)
                for (int l_iK = l_iTail - 1; l_iK >= 0; l_iK--) {   // the tail first, the head on top
                    const float l_fLife = std::fmod(l_fT * 0.3f + (float)l_iI / (float)l_iPerArm + 1.0f - 0.022f * (float)l_iK, 1.0f);   // 0 rim .. 1 heart
                    const float l_fR = l_fRad * (1.0f - l_fLife);
                    const float l_fA = l_fT * 0.9f + (float)l_iArm * 3.14159265f + l_fLife * 6.0f;   // turns as it falls in
                    const float l_fX = l_fCx + std::cos(l_fA) * l_fR, l_fY = l_fCy + std::sin(l_fA) * l_fR * 0.85f;
                    const float l_fFade = std::min(1.0f, l_fLife * 6.0f) * std::min(1.0f, (1.0f - l_fLife) * 4.0f);   // in at the rim, out at the heart
                    const float l_fTailK = 1.0f - (float)l_iK / (float)l_iTail;
                    const float l_fSize = l_fRad * (0.10f + 0.12f * (1.0f - l_fLife)) * (0.45f + 0.55f * l_fTailK);
                    const bool l_bBlue = ((l_iI + l_iArm) % 2) == 0;
                    l_fnDraw(l_pDot, l_fX, l_fY, l_fSize, l_bBlue ? 0.55f : 0.85f, l_bBlue ? 0.80f : 0.62f, 1.0f, l_fFade * l_fTailK * l_fTailK);
                }
        (void)l_oV;
        return true;
    }

private:
    std::shared_ptr<toms::cRenderObject> m_spGlow, m_spDot;
};

bool f_StartsWith(const std::string& l_strS, const char* l_pszP) { return l_strS.rfind(l_pszP, 0) == 0; }

void f_ReadTint(const nlohmann::json& l_jJ, float l_arrOut[4]) {
    if (l_jJ.is_object() && l_jJ.contains(toms::field::g_pszTint) && l_jJ[toms::field::g_pszTint].is_array())
        for (int l_iI = 0; l_iI < 4 && l_iI < (int)l_jJ[toms::field::g_pszTint].size(); l_iI++)
            if (l_jJ[toms::field::g_pszTint][l_iI].is_number()) l_arrOut[l_iI] = l_jJ[toms::field::g_pszTint][l_iI].get<float>();
}

}  // namespace map_detail

using namespace map_detail;

// ---- LookChain -----------------------------------------------------------------------------------------------------

bool sLookChain::f_Draw(cGame& l_oG, const sMapView& l_oV, const sMapRect& l_oR, int l_iTileX, int l_iTileY, float l_fStatusMs) const {
    for (const auto& l_upL : m_vLooks)
        if (l_upL->f_Draw(l_oG, l_oV, l_oR, l_iTileX, l_iTileY, l_fStatusMs)) return true;
    return false;
}

float sLookChain::f_OnceSeconds() const { return m_vLooks.empty() ? 0.0f : m_vLooks.front()->f_OnceSeconds(); }

// ---- MapObject -----------------------------------------------------------------------------------------------------

cMapObject::cMapObject(cGame& l_oG, int l_iEntityIndex) : m_oG(l_oG), m_iIndex(l_iEntityIndex) {}

sEntity* cMapObject::f_Entity() { return m_iIndex >= 0 && m_iIndex < (int)m_oG.m_oSt.m_vEntities.size() ? &m_oG.m_oSt.m_vEntities[(size_t)m_iIndex] : nullptr; }
const sEntity* cMapObject::f_Entity() const {
    return m_iIndex >= 0 && m_iIndex < (int)m_oG.m_oSt.m_vEntities.size() ? &m_oG.m_oSt.m_vEntities[(size_t)m_iIndex] : nullptr;
}

std::string cMapObject::f_Status() const {
    const sEntity* l_pE = f_Entity();
    if (m_strStatus == toms::state::g_pszIdle && l_pE && l_pE->m_bConsumed) return toms::state::g_pszGone;
    return m_strStatus;
}

void cMapObject::f_SetStatus(const std::string& l_strS) {
    m_strStatus = l_strS;
    m_fStatusMs = 0;
}

bool cMapObject::f_Play(const std::string& l_strS) {
    const sLookChain* l_pC = f_Look(l_strS);
    if (!l_pC || l_pC->f_Empty()) return false;
    f_SetStatus(l_strS);
    return true;
}

const sLookChain* cMapObject::f_Look(const std::string& l_strStatus) const {
    auto l_itIt = m_mapLooks.find(l_strStatus);
    return l_itIt == m_mapLooks.end() ? nullptr : &l_itIt->second;
}

void cMapObject::f_SetLook(const std::string& l_strStatus, sLookChain l_oChain) { m_mapLooks[l_strStatus] = std::move(l_oChain); }

std::vector<std::string> cMapObject::f_LookStatuses() const {
    std::vector<std::string> l_vOut;
    for (const auto& [l_strS, l_oC] : m_mapLooks) l_vOut.push_back(l_strS);
    return l_vOut;
}

const std::vector<std::string>& cMapObject::f_Events() const {
    static const std::vector<std::string> l_vNone;
    const sEntity* l_pE = f_Entity();
    return l_pE ? l_pE->m_vLinks : l_vNone;
}

// A one-shot clip moves to its next status when it has played out (a door: opening -> gone).
void cMapObject::f_Update(int l_iDtMs) {
    m_fStatusMs += (float)l_iDtMs;
    if (const sLookChain* l_pC = f_Look(m_strStatus)) {
        l_pC->f_Update(l_iDtMs / 1000.0f);   // effects in its look move on
        const float l_fOnce = l_pC->f_OnceSeconds();
        if (l_fOnce > 0 && m_fStatusMs / 1000.0f > l_fOnce) f_SetStatus(l_pC->m_strNext.empty() ? toms::state::g_pszGone : l_pC->m_strNext);
    }
}

sMapRect cMapObject::f_Rect(const sMapView& l_oV) const {
    const sEntity* l_pE = f_Entity();
    sMapRect l_oR;
    if (!l_pE) return l_oR;
    l_oR.m_fW = l_pE->m_oFp.m_iW * l_oV.m_fTs - 2.0f * l_oV.m_fInset;
    l_oR.m_fH = l_pE->m_oFp.m_iH * l_oV.m_fTs - 2.0f * l_oV.m_fInset;
    l_oR.m_fX = l_oV.m_fOx + l_pE->m_iX * l_oV.m_fTs + l_oV.m_fInset;
    l_oR.m_fY = l_oV.m_fOy + l_pE->m_iY * l_oV.m_fTs + l_oV.m_fInset;
    return l_oR;
}

int cMapObject::f_SortKey() const {
    const sEntity* l_pE = f_Entity();
    return l_pE ? m_oG.f_FootprintSortKeyT(*l_pE) : 0;
}

int cMapObject::f_TieX() const {
    const sEntity* l_pE = f_Entity();
    return l_pE ? l_pE->m_iX : 0;
}

void cMapObject::f_Render(const sMapView& l_oV) {
    const std::string l_strS = f_Status();
    if (l_strS == toms::state::g_pszGone) return;
    const sLookChain* l_pC = f_Look(l_strS);
    if (!l_pC) l_pC = f_Look(toms::state::g_pszIdle);   // a status with no look of its own looks idle
    const sEntity* l_pE = f_Entity();
    if (l_pC) l_pC->f_Draw(m_oG, l_oV, f_Rect(l_oV), l_pE ? l_pE->m_iX : 0, l_pE ? l_pE->m_iY : 0, m_fStatusMs);
}

bool cMapObject::f_Covers(int l_iX, int l_iY) const {
    const sEntity* l_pE = f_Entity();
    return l_pE && m_oG.f_EntityCovers(*l_pE, l_iX, l_iY);
}

// Anything else on the tile (a stair, an unknown kind): only the stairs have something to say.
cMapObject::eTouch cMapObject::f_OnTouch(int l_iX, int l_iY) { return m_oG.m_oFloorRules.f_StepOntoStairs(l_iX, l_iY) ? eTouch::Stop : eTouch::Pass; }

nlohmann::json cMapObject::f_Details() const {
    nlohmann::json l_jJ = nlohmann::json::object();
    l_jJ[toms::field::g_pszClass] = f_Type();
    l_jJ[toms::field::g_pszStatus] = f_Status();
    if (const sEntity* l_pE = f_Entity()) {
        l_jJ[toms::field::g_pszKind] = l_pE->m_strKind;
        l_jJ[toms::field::g_pszId] = l_pE->m_strId;
        l_jJ[toms::field::g_pszCell] = {l_pE->m_iX, l_pE->m_iY};
        if (l_pE->m_oFp.m_iW != 1 || l_pE->m_oFp.m_iH != 1) l_jJ[toms::field::g_pszFootprint] = {l_pE->m_oFp.m_iW, l_pE->m_oFp.m_iH};
        if (l_pE->m_bRoamer) l_jJ[toms::field::g_pszRoamer] = true;
        if (!l_pE->m_vLinks.empty()) l_jJ[toms::field::g_pszEvents] = l_pE->m_vLinks;
        if (l_pE->m_jLook.is_object()) l_jJ[toms::field::g_pszOwnLook] = l_pE->m_jLook;
    }
    l_jJ[toms::field::g_pszLooks] = f_LookStatuses();
    return l_jJ;
}

// ---- the kinds -----------------------------------------------------------------------------------------------------

// S1: a multi-grid monster is not walked into: entering a 4-grid boss's cell would put the player inside it, so big
// footprints are fought from the adjacent tile (doc F4: the player can only circle it).
// A small star at the monster's shoulder: others fight beside it. The same star for any number: the player finds out how many in the fight (docs/gameplay/19 §2.0).
sMapRect cMonsterObject::f_Rect(const sMapView& l_oV) const {
    sMapRect l_oR = cMapObject::f_Rect(l_oV);
    const glm::vec2 l_v2Off = m_oG.m_oFloorRules.f_BehaviorDrawOffset(m_iIndex);
    l_oR.m_fX += l_v2Off.x * l_oV.m_fTs;
    l_oR.m_fY += l_v2Off.y * l_oV.m_fTs;
    return l_oR;
}

void cMonsterObject::f_Render(const sMapView& l_oV) {
    const sEntity* l_pE = f_Entity();
    const float l_fHop = m_oG.m_oFloorRules.f_BehaviorHop(m_iIndex) * l_oV.m_fTs;   // up from its feet, in map pixels (3D: straight up)
    if (l_fHop <= 0.0f) cMapObject::f_Render(l_oV);
    else if (f_Status() != toms::state::g_pszGone) {
        const sLookChain* l_pC = f_Look(f_Status());
        if (!l_pC) l_pC = f_Look(toms::state::g_pszIdle);
        sMapRect l_oUp = f_Rect(l_oV);
        l_oUp.m_fY -= l_fHop;
        if (l_pC && l_pE) l_pC->f_Draw(m_oG, l_oV, l_oUp, l_pE->m_iX, l_pE->m_iY, m_fStatusMs);
    }
    if (!l_pE || f_Status() == toms::state::g_pszGone) return;
    {   // what it carries over its head (a treasure box)
        const sMapRect l_oR = f_Rect(l_oV);
        m_oG.m_oFloorRules.f_DrawCarried(m_iIndex, l_oR.m_fX, l_oR.m_fY - l_fHop, l_oR.m_fW, l_oR.m_fH);
    }
    bool l_bParty = !l_pE->m_vParty.empty();
    if (!l_bParty) {
        auto l_itT = m_oG.m_oData.m_mapEnemyTpl.find(l_pE->m_strId);
        l_bParty = l_itT != m_oG.m_oData.m_mapEnemyTpl.end() && l_itT->second.contains(toms::field::g_pszParty) && l_itT->second[toms::field::g_pszParty].is_array() && !l_itT->second[toms::field::g_pszParty].empty();
    }
    if (!l_bParty || !m_oG.m_upRes) return;
    if (!m_bPartyHintMade) {
        m_bPartyHintMade = true;
        auto l_upHint = std::make_unique<cRenderLook>();
        l_upHint->f_Add(cRenderLook::f_ClipObject(m_oG, toms::key::g_pszAnimMapHint, "party_hint", g_arrWhite), 32.0f, 32.0f);
        if (!l_upHint->f_Empty()) m_oPartyHint.m_vLooks.push_back(std::move(l_upHint));
    }
    sMapRect l_oR = f_Rect(l_oV);
    l_oR.m_fX += l_oR.m_fW * 0.5f;
    l_oR.m_fY -= l_oR.m_fH * 0.2f;
    l_oR.m_fW *= 0.62f;
    l_oR.m_fH *= 0.62f;
    m_oPartyHint.f_Draw(m_oG, l_oV, l_oR, l_pE->m_iX, l_pE->m_iY, 0.0f);
}

// Every monster is fought from the tile beside it (the owner, 2026-12-07): the player stays on their own tile, so after a
// fight, or a fight not started (no stamina), they are where they were. The bump takes the turn: the roamers step first.
bool cMonsterObject::f_BumpBig(int l_iX, int l_iY) {
    const sEntity* l_pE = f_Entity();
    if (!l_pE || l_pE->m_bConsumed || !f_Covers(l_iX, l_iY)) return false;
    m_oG.m_oFloorRules.f_AdvanceRoamers();
    if (!m_oG.m_oOverlays.f_ModalActive() && f_Entity() && !f_Entity()->m_bConsumed) m_oG.m_oFloorRules.f_EngageMonster(*f_Entity());   // a roamer's turn may start a fight first
    return true;
}

cMapObject::eTouch cMonsterObject::f_OnTouch(int, int) {
    m_oG.m_oFloorRules.f_EngageMonster(*f_Entity());
    return eTouch::Stop;
}

nlohmann::json cMonsterObject::f_Details() const {
    nlohmann::json l_jJ = cMapObject::f_Details();
    if (const sEntity* l_pE = f_Entity()) {
        auto l_itT = m_oG.m_oData.m_mapEnemyTpl.find(l_pE->m_strId);
        if (l_itT != m_oG.m_oData.m_mapEnemyTpl.end())
            for (const char* l_pszK : {toms::field::g_pszHp, toms::field::g_pszAtk, toms::field::g_pszDef, toms::field::g_pszExp, toms::field::g_pszGold})
                if (l_itT->second.contains(l_pszK)) l_jJ[l_pszK] = l_itT->second[l_pszK];
    }
    return l_jJ;
}

// Keys and coins apply at once; usable items (gems, potions, scrolls) go into the inventory.
cMapObject::eTouch cItemObject::f_OnTouch(int, int) {
    sEntity& l_oE = *f_Entity();
    if (m_oG.m_oItems.f_Type(l_oE.m_strId) == toms::item_type::g_pszSpring) {   // a spring stays: each step on it gives its stats
        const int l_iMpBefore = m_oG.m_oProgress.f_Mp();
        const int l_iHpBefore = m_oG.m_oPl.m_iHp;
        m_oG.m_oStory.f_ApplyStats(l_oE.m_strId, m_oG.m_oItems.f_Stats(l_oE.m_strId));
        if (m_oG.m_oProgress.f_Mp() != l_iMpBefore || m_oG.m_oPl.m_iHp != l_iHpBefore) {   // nothing to fill: no word
            m_oG.m_vNotifications.push_back({m_oG.m_oLocale.f_Tr(toms::MAGIC_TEXT::g_pszSpring), 2600});
            m_oG.m_oAudio.f_Play(toms::key::g_pszSfxMagicLightCast);
        }
        m_oG.m_oStory.f_FireLinkedEvents(l_oE);
        return eTouch::Pass;
    }
    m_oG.m_oStory.f_ReceiveItem(l_oE.m_strId);
    l_oE.m_bConsumed = true;
    m_oG.m_oSt.m_vTiles[(size_t)l_oE.m_iY][(size_t)l_oE.m_iX] = '.';
    // Milestone 7: the clear survives a reload of this floor (entityStatus_).
    toms::f_SetEntityStatus(m_oG.m_mapEntityStatus, m_oG.m_oFloorRules.f_StatusKeyAt(l_oE.m_iX, l_oE.m_iY), toms::eEntityStatus::Collected);
    toms::f_GlobalEventBus().f_Publish(toms::sItemCollected{l_oE.m_strId, m_oG.m_strCurStage});
    m_oG.m_oStory.f_FireLinkedEvents(l_oE);
    return eTouch::Pass;
}

// S3.5 (d): a floor event. Its text comes from the i18n table; its effect from the event id's own vocabulary until
// the pools are loaded at runtime: shards feed the memory-shard state, traps cost HP, caches / relics give a little back.
cMapObject::eTouch cEventObject::f_OnTouch(int, int) {
    sEntity& l_oE = *f_Entity();
    cGame& l_oG = m_oG;
    const std::string l_strEvId = l_oE.m_strId;
    // An event whose `requires` does not hold yet only becomes "started": it stays on its tile, and the event log
    // lists it as in progress (docs/gameplay/event_editor/06_EVENT_LOGIC.md section 7).
    auto l_itDef = l_oG.m_oData.m_mapEventDefs.find(l_strEvId);
    if (l_itDef != l_oG.m_oData.m_mapEventDefs.end() && !l_itDef->second.m_jRequires.is_null() &&
        !toms::f_Evaluate(l_itDef->second.m_jRequires, cGameConditionContext(l_oG.m_oPl, l_oG.m_oMeta, l_oG.m_mapMissionTrackers, l_oG.m_oRun, l_oG.m_oGear.f_Equipped()))) {
        if (!l_oG.m_oRun.f_EventStarted(l_strEvId)) {
            l_oG.m_oRun.f_MarkEventStarted(l_strEvId);
            const std::string l_strTitle = l_oG.m_oLocale.f_Tr(l_itDef->second.m_strTitleKey);
            l_oG.m_vNotifications.push_back({l_strTitle == l_itDef->second.m_strTitleKey ? l_strEvId : l_strTitle, 3000});
            l_oG.m_oBus.f_Publish(toms::sProgressChanged{});
        }
        return eTouch::Stop;
    }
    std::string l_strText = l_oG.m_oLocale.f_Tr(l_strEvId + ".text");
    if (l_strText.empty() || l_strText == l_strEvId + ".text") l_strText = l_strEvId;   // missing -> the id, not blank
    if (l_strEvId.find("shard") != std::string::npos) {
        l_oG.m_oRun.f_AddShard(l_strEvId);
        l_oG.m_vNotifications.push_back({l_strText + "  [memory shard " + std::to_string(l_oG.m_oRun.f_ShardCount()) + "]", 4200});
    } else if (l_strEvId.find("trap") != std::string::npos) {
        l_oG.m_oPl.m_iHp = std::max(1, l_oG.m_oPl.m_iHp - 8);
        l_oG.m_vNotifications.push_back({l_strText + "  [-8 HP]", 3800});
    } else if (l_strEvId.find("cache") != std::string::npos || l_strEvId.find("relic") != std::string::npos) {
        l_oG.m_oPl.m_iHp = std::min(l_oG.m_oProgress.f_EffectiveMaxHp(), l_oG.m_oPl.m_iHp + 10);
        l_oG.m_oPl.m_iGold += 12;
        l_oG.m_vNotifications.push_back({l_strText + "  [+10 HP, +12 GOLD]", 3800});
    } else {
        l_oG.m_vNotifications.push_back({l_strText, 4200});   // whispers / rescues: remembered, no stat
    }
    // The record's `actions`, then finished the first time (06 section 6 item 2): the run flag, the event log, its
    // `next` events woken, and the stairs it opens say so (Q7).
    const int l_iGen = l_oG.m_oFloor.f_Generation();
    l_oG.m_oStory.f_CompleteEvent(l_strEvId);
    if (l_oG.m_oFloor.f_Generation() != l_iGen) return eTouch::Stop;   // its actions took the player to another floor
    l_oG.m_oStory.f_FireLinkedEvents(*f_Entity());
    // A repeatable event ("once": false) stays on its tile until its last run (08 section 11.1).
    if (l_oG.m_oStory.f_CanRepeat(l_strEvId)) return eTouch::Stop;
    sEntity& l_oDone = *f_Entity();
    l_oDone.m_bConsumed = true;
    l_oG.m_oSt.m_vTiles[(size_t)l_oDone.m_iY][(size_t)l_oDone.m_iX] = '.';
    toms::f_SetEntityStatus(l_oG.m_mapEntityStatus, l_oG.m_oFloorRules.f_StatusKeyAt(l_oDone.m_iX, l_oDone.m_iY), toms::eEntityStatus::Collected);
    return eTouch::Stop;
}

// NPCs and their events (docs/gameplay/event_editor/08_NPC_DIALOGUE.md): the linked events first (a linked talk event is then
// one of this talk's topics), then its NPC file decides between a chat line, a topic and the topic menu.
// An NPC is not stepped onto (the owner, 2026-12-07): walking into it talks and the player stays on their own tile, so
// walking into it again talks again. A caged one is the cage's (cCageObject).
bool cNpcObject::f_BumpBeforeStep(int l_iX, int l_iY) {
    const sEntity* l_pE = f_Entity();
    if (!l_pE || l_pE->m_bConsumed || !f_Covers(l_iX, l_iY) || f_Caged()) return false;
    f_Talk();
    return true;
}

cMapObject::eTouch cNpcObject::f_OnTouch(int, int) {   // only if the player is put on its tile (a jump, a loaded save)
    f_Talk();
    return eTouch::Pass;
}

// Enter: an NPC on the player's tile or on a tile beside it.
bool cNpcObject::f_OnInteract() {
    const sEntity* l_pE = f_Entity();
    if (!l_pE || l_pE->m_bConsumed || f_Caged()) return false;
    const int l_iPx = m_oG.m_oPl.m_iX, l_iPy = m_oG.m_oPl.m_iY;
    if (!f_Covers(l_iPx, l_iPy) && !f_Covers(l_iPx + 1, l_iPy) && !f_Covers(l_iPx - 1, l_iPy) && !f_Covers(l_iPx, l_iPy + 1) && !f_Covers(l_iPx, l_iPy - 1))
        return false;
    f_Talk();
    return true;
}

void cNpcObject::f_Talk() {
    m_oG.m_oStory.f_FireLinkedEvents(*f_Entity());
    m_oG.m_oStory.f_TalkTo(f_Entity()->m_strId);
}

bool cNpcObject::f_Caged() const {
    const sEntity* l_pE = f_Entity();
    if (!l_pE) return false;
    for (const sEntity& l_oO : m_oG.m_oSt.m_vEntities)
        if (!l_oO.m_bConsumed && l_oO.m_strKind == std::string(toms::key_prefix::g_pszCage) + l_pE->m_strId) return true;
    return false;
}

sMapRect cGateObject::f_Rect(const sMapView& l_oV) const {
    const sEntity* l_pE = f_Entity();
    sMapRect l_oR;
    if (l_pE) { l_oR.m_fX = l_oV.m_fOx + l_pE->m_iX * l_oV.m_fTs; l_oR.m_fY = l_oV.m_fOy + l_pE->m_iY * l_oV.m_fTs; l_oR.m_fW = l_oV.m_fTs; l_oR.m_fH = l_oV.m_fTs; }
    return l_oR;
}

// A gate opens only for its own key item; the player stays put this turn either way.
bool cGateObject::f_BumpBeforeStep(int l_iX, int l_iY) {
    const sEntity* l_pE = f_Entity();
    if (!l_pE || l_pE->m_bConsumed || l_pE->m_iX != l_iX || l_pE->m_iY != l_iY) return false;
    m_oG.m_oFloorRules.f_BumpGate(*f_Entity());
    if (f_Entity()->m_bConsumed) f_Play(toms::state::g_pszOpening);   // the key went in: the door-opening clip plays on its tile
    return true;
}

void cGateObject::f_RenderUnderlay(const sMapView& l_oV) {
    if (m_strStatus != toms::state::g_pszOpening) return;
    if (const sLookChain* l_pC = f_Look(toms::state::g_pszOpening)) l_pC->f_Draw(m_oG, l_oV, f_Rect(l_oV), f_Entity()->m_iX, f_Entity()->m_iY, m_fStatusMs);
}

bool cCageObject::f_BumpBeforeStep(int l_iX, int l_iY) {
    const sEntity* l_pE = f_Entity();
    if (!l_pE || l_pE->m_bConsumed) return false;
    const std::string l_strNpc = l_pE->m_strKind.substr(std::string(toms::key_prefix::g_pszCage).size());
    bool l_bHit = l_pE->m_iX == l_iX && l_pE->m_iY == l_iY;
    for (const sEntity& l_oO : m_oG.m_oSt.m_vEntities)   // the villager inside
        l_bHit = l_bHit || (!l_oO.m_bConsumed && l_oO.m_iX == l_iX && l_oO.m_iY == l_iY && l_oO.m_strKind == toms::key_prefix::g_pszNpc + l_strNpc);
    if (!l_bHit) return false;
    m_oG.m_oStory.f_TalkTo(l_strNpc);
    return true;
}

sMapRect cDoorObject::f_Rect(const sMapView& l_oV) const {   // the full tile
    const sEntity* l_pE = f_Entity();
    sMapRect l_oR;
    if (l_pE) { l_oR.m_fX = l_oV.m_fOx + l_pE->m_iX * l_oV.m_fTs; l_oR.m_fY = l_oV.m_fOy + l_pE->m_iY * l_oV.m_fTs; l_oR.m_fW = l_oV.m_fTs; l_oR.m_fH = l_oV.m_fTs; }
    return l_oR;
}

void cDoorObject::f_RenderUnderlay(const sMapView& l_oV) {
    if (m_strStatus != toms::state::g_pszOpening) return;
    if (const sLookChain* l_pC = f_Look(toms::state::g_pszOpening)) l_pC->f_Draw(m_oG, l_oV, f_Rect(l_oV), f_Entity()->m_iX, f_Entity()->m_iY, m_fStatusMs);
}

sMapRect cPlayerObject::f_Rect(const sMapView& l_oV) const {
    sMapRect l_oR;
    l_oR.m_fW = l_oV.m_fSSize;
    l_oR.m_fH = l_oV.m_fSSize;
    l_oR.m_fX = l_oV.m_fOx + m_oG.m_oPl.m_iX * l_oV.m_fTs + l_oV.m_fInset;
    l_oR.m_fY = l_oV.m_fOy + m_oG.m_oPl.m_iY * l_oV.m_fTs + l_oV.m_fInset;
    return l_oR;
}

int cPlayerObject::f_SortKey() const { return m_oG.f_FootprintSortKeyT(m_oG.m_oPl.m_iX, m_oG.m_oPl.m_iY, toms::sFootprint{}); }
int cPlayerObject::f_TieX() const { return m_oG.m_oPl.m_iX; }

nlohmann::json cPlayerObject::f_Details() const {
    nlohmann::json l_jJ = cMapObject::f_Details();
    l_jJ[toms::field::g_pszCell] = {m_oG.m_oPl.m_iX, m_oG.m_oPl.m_iY};
    l_jJ[toms::field::g_pszHp] = m_oG.m_oPl.m_iHp;
    l_jJ[toms::field::g_pszAtk] = m_oG.m_oPl.m_iAtk;
    l_jJ[toms::field::g_pszDef] = m_oG.m_oPl.m_iDef;
    l_jJ[toms::field::g_pszGold] = m_oG.m_oPl.m_iGold;
    return l_jJ;
}

// ---- building a floor's objects ------------------------------------------------------------------------------------

// Makes a floor's objects and their looks (a friend of Game: it reads the type tables and the loaded art).
struct map_detail::sBuilder {
// The original size of a game-atlas sprite (what a clip made around it is scaled by); 32 x 32 when unknown.
static void f_SpriteSize(const cGame& l_oG, const std::string& l_strSprite, float& l_fW, float& l_fH) {
    const toms::sAtlasRegion* l_pR = l_oG.m_oSprites.m_oSpriteAtlas.f_Find(l_strSprite);
    l_fW = l_pR && l_pR->m_iOrigW > 0 ? (float)l_pR->m_iOrigW : 32.0f;
    l_fH = l_pR && l_pR->m_iOrigH > 0 ? (float)l_pR->m_iOrigH : 32.0f;
}

static std::shared_ptr<cMapObject> f_MakeObject(cGame& l_oG, int l_iIndex, const sEntity& l_oE) {
    if (f_StartsWith(l_oE.m_strKind, toms::key_prefix::g_pszMonster)) return std::make_shared<cMonsterObject>(l_oG, l_iIndex);
    if (f_StartsWith(l_oE.m_strKind, "item:")) return std::make_shared<cItemObject>(l_oG, l_iIndex);
    if (f_StartsWith(l_oE.m_strKind, "event:")) return std::make_shared<cEventObject>(l_oG, l_iIndex);
    if (f_StartsWith(l_oE.m_strKind, toms::key_prefix::g_pszNpc)) return std::make_shared<cNpcObject>(l_oG, l_iIndex);
    if (f_StartsWith(l_oE.m_strKind, "gate:")) return std::make_shared<cGateObject>(l_oG, l_iIndex);
    if (f_StartsWith(l_oE.m_strKind, "door:")) return std::make_shared<cDoorObject>(l_oG, l_iIndex);
    if (f_StartsWith(l_oE.m_strKind, toms::key_prefix::g_pszCage)) return std::make_shared<cCageObject>(l_oG, l_iIndex);
    if (l_oE.m_strKind == "stairs_up" || l_oE.m_strKind == "stairs_down" || l_oE.m_strKind == "player_start") return std::make_shared<cStairsObject>(l_oG, l_iIndex);
    return std::make_shared<cMapObject>(l_oG, l_iIndex);
}

// A look from the data's "looks" table: any render object (render_object.h): {"type": "sprite", "name": ...}, "clip",
// "particle", "text" or "group" -- plus "next" (the status after a one-shot clip), "loop" (a clip: on the idle clock,
// else once from the start of the status) and "size" ([w, h]: the art pixels that fill the rect, default 32 x 32).
// A mistake draws the red "missing" box, so it is seen. Empty = nothing drawn.
static sLookChain f_LookFromJson(cGame& l_oG, const nlohmann::json& l_jD) {
    sLookChain l_oC;
    if (!l_jD.is_object() || !l_oG.m_upRes) return l_oC;
    l_oC.m_strNext = l_jD.value(toms::field::g_pszNext, std::string());
    float l_arrTint[4] = {1, 1, 1, 1};
    f_ReadTint(l_jD, l_arrTint);
    const std::string l_strType = l_jD.value(toms::field::g_pszType, std::string());
    auto l_upLook = std::make_unique<cRenderLook>(l_strType == "clip" && !l_jD.value(toms::field::g_pszLoop, false) ? cRenderLook::eClock::Status
                                                                                     : cRenderLook::eClock::Idle);
    float l_fSw = 32, l_fSh = 32;
    if (l_jD.contains(toms::field::g_pszSize) && l_jD[toms::field::g_pszSize].is_array() && l_jD[toms::field::g_pszSize].size() == 2) { l_fSw = l_jD[toms::field::g_pszSize][0].get<float>(); l_fSh = l_jD[toms::field::g_pszSize][1].get<float>(); }
    if (l_strType == "sprite") {
        l_upLook->f_Add(cRenderLook::f_SpriteObject(l_oG, l_jD.value(toms::field::g_pszName, std::string()), l_arrTint));
    } else {
        nlohmann::json l_jJ = l_jD;
        l_jJ.erase(toms::field::g_pszNext); l_jJ.erase(toms::field::g_pszSize);
        if (l_strType == "clip") l_jJ.erase(toms::field::g_pszLoop);   // the floor's clock plays it (RenderLook)
        std::string l_strErr;
        l_upLook->f_Add(l_oG.m_oRenderFactory.f_MakeOrMissing(l_jJ, *l_oG.m_upRes, &l_strErr), l_fSw, l_fSh);
        if (!l_strErr.empty()) std::fprintf(stderr, "[map] look %s: %s\n", l_jD.dump().c_str(), l_strErr.c_str());
    }
    if (!l_upLook->f_Empty()) l_oC.m_vLooks.push_back(std::move(l_upLook));
    return l_oC;
}

// The idle look the old fields give (what Game::draw computed every frame): the object's own clip, then the
// monster's idle clip, then its sprite -- or an event's story plate.
static sLookChain f_LegacyIdleLook(cGame& l_oG, const sEntity& l_oE) {
    sLookChain l_oC;
    const bool l_bNpc = f_StartsWith(l_oE.m_strKind, toms::key_prefix::g_pszNpc);
    std::string l_strSprite = l_bNpc ? l_oG.m_oArt.f_NpcSprite(l_oE.m_strId) : f_EntSprite(l_oE.m_strId);
    if (f_StartsWith(l_oE.m_strKind, "event:")) {   // an event: a swirl of light on its tile (SwirlLook)
        l_oC.m_vLooks.push_back(std::make_unique<cSwirlLook>(l_oG));
        return l_oC;
    }
    const nlohmann::json l_jLook = l_oG.m_oArt.f_LookOf(l_oE);
    bool l_bOwnSprite = false;
    if (l_jLook.contains(toms::field::g_pszSprite) && l_jLook[toms::field::g_pszSprite].is_string()) {
        std::string l_strS = l_jLook[toms::field::g_pszSprite].get<std::string>();
        if (l_strS.size() > 4 && l_strS.compare(l_strS.size() - 4, 4, ".png") == 0) l_strS.resize(l_strS.size() - 4);
        // only a placed object's own sprite replaces the idle clip (a type's sprite is what its clip is made of)
        if (l_oG.m_oSprites.m_oSpriteAtlas.f_Find(l_strS)) { l_strSprite = l_strS; l_bOwnSprite = l_oE.m_jLook.is_object() && l_oE.m_jLook.contains(toms::field::g_pszSprite); }
    }
    float l_arrTint[4] = {1, 1, 1, 1};
    f_ReadTint(l_jLook, l_arrTint);
    float l_arrWash[4] = {0, 0, 0, 0};
    if (f_StartsWith(l_oE.m_strKind, "gate:")) {
        // a gate is a full-tile door with its key item's "tint" (data/items.json) washed over it, so it reads as no
        // colour of key door (yellow / blue / red)
        const nlohmann::json* l_pD = l_oG.m_oItems.f_Def(l_oE.m_strId);
        const std::string l_strDoor = l_pD && l_pD->contains(toms::field::g_pszDoor) && (*l_pD)[toms::field::g_pszDoor].is_string() ? (*l_pD)[toms::field::g_pszDoor].get<std::string>() : std::string();
        if (!l_strDoor.empty() && l_oG.m_oSprites.m_mapIdToLayer.count(l_strDoor)) {   // its own door picture (docs/engine/14_AI_SPRITES.md)
            l_strSprite = l_strDoor;
        } else {
            l_strSprite = "door_yellow";
            l_arrWash[0] = 0.6f; l_arrWash[1] = 0.3f; l_arrWash[2] = 0.9f; l_arrWash[3] = 0.6f;
            if (l_pD && l_pD->contains(toms::field::g_pszTint) && (*l_pD)[toms::field::g_pszTint].is_array())
                for (int l_iI = 0; l_iI < 3 && l_iI < (int)(*l_pD)[toms::field::g_pszTint].size(); l_iI++) l_arrWash[l_iI] = (*l_pD)[toms::field::g_pszTint][l_iI].get<float>();
        }
    }
    if (l_jLook.contains(toms::field::g_pszAnim) && l_jLook[toms::field::g_pszAnim].is_string() && l_oG.m_upRes) {
        const std::string l_strRef = l_jLook[toms::field::g_pszAnim].get<std::string>();
        const size_t l_nH = l_strRef.find('#');
        if (l_nH != std::string::npos) {
            auto l_upOwn = std::make_unique<cRenderLook>();
            l_upOwn->f_Add(cRenderLook::f_ClipObject(l_oG, l_strRef.substr(0, l_nH), l_strRef.substr(l_nH + 1), l_arrTint));
            if (!l_upOwn->f_Empty()) l_oC.m_vLooks.push_back(std::move(l_upOwn));
        }
    }
    if (f_StartsWith(l_oE.m_strKind, toms::key_prefix::g_pszMonster) && !l_bOwnSprite && l_oG.m_upRes) {   // its own sprite: no idle_<id> clip
        std::shared_ptr<toms::res::cAnimRes> l_spIdle = l_oG.m_upRes->f_Get<toms::res::cAnimRes>(toms::key::g_pszAnimMonsterIdle);
        if (l_spIdle->f_Ok() && l_spIdle->f_Find("idle_" + l_oE.m_strId)) {
            float l_fSw, l_fSh;
            f_SpriteSize(l_oG, f_EntSprite(l_oE.m_strId), l_fSw, l_fSh);
            auto l_upClip = std::make_unique<cRenderLook>();
            l_upClip->f_Add(cRenderLook::f_ClipObject(l_oG, toms::key::g_pszAnimMonsterIdle, "idle_" + l_oE.m_strId, l_arrTint), l_fSw, l_fSh);
            if (!l_upClip->f_Empty()) l_oC.m_vLooks.push_back(std::move(l_upClip));
        }
    }
    // an NPC's idle clip "idle_<npc id>" (assets/media/anim/npc_idle.anim; tools/make_idle_clips.py); none: its sprite
    if (l_bNpc && !l_bOwnSprite && l_oG.m_upRes) {
        std::shared_ptr<toms::res::cAnimRes> l_spIdle = l_oG.m_upRes->f_Get<toms::res::cAnimRes>(toms::key::g_pszAnimNpcIdle);
        if (l_spIdle->f_Ok() && l_spIdle->f_Find("idle_" + l_oE.m_strId)) {
            float l_fSw, l_fSh;
            f_SpriteSize(l_oG, l_oG.m_oArt.f_NpcSprite(l_oE.m_strId), l_fSw, l_fSh);
            auto l_upClip = std::make_unique<cRenderLook>();
            l_upClip->f_Add(cRenderLook::f_ClipObject(l_oG, toms::key::g_pszAnimNpcIdle, "idle_" + l_oE.m_strId, l_arrTint), l_fSw, l_fSh);
            if (!l_upClip->f_Empty()) l_oC.m_vLooks.push_back(std::move(l_upClip));
        }
    }
    auto l_upStill = std::make_unique<cRenderLook>();
    l_upStill->f_Add(cRenderLook::f_SpriteObject(l_oG, l_strSprite, l_arrTint));
    if (l_arrWash[3] > 0) l_upStill->f_Add(cRenderLook::f_SpriteObject(l_oG, l_strSprite, l_arrWash, /*solid=*/true));   // the key colour over it
    l_oC.m_vLooks.push_back(std::move(l_upStill));
    return l_oC;
}

// A door's / gate's opening clip (assets/media/anim/door_open.anim), on the full tile, once.
static sLookChain f_OpeningLook(cGame& l_oG, const std::string& l_strColour) {
    sLookChain l_oC;
    l_oC.m_strNext = toms::state::g_pszGone;
    if (!l_oG.m_upRes) return l_oC;
    std::shared_ptr<toms::res::cAnimRes> l_spDoor = l_oG.m_upRes->f_Get<toms::res::cAnimRes>(toms::key::g_pszAnimDoorOpen);
    if (!l_spDoor->f_Ok() || !l_spDoor->f_Find("door_open_" + l_strColour)) return l_oC;
    float l_fSw, l_fSh;
    f_SpriteSize(l_oG, "door_" + l_strColour, l_fSw, l_fSh);
    auto l_upOpening = std::make_unique<cRenderLook>(cRenderLook::eClock::Status);
    l_upOpening->f_Add(cRenderLook::f_ClipObject(l_oG, toms::key::g_pszAnimDoorOpen, "door_open_" + l_strColour, g_arrWhite), l_fSw, l_fSh);
    if (!l_upOpening->f_Empty()) l_oC.m_vLooks.push_back(std::move(l_upOpening));
    return l_oC;
}

// The "looks" table of a type's record and of the object itself: each status's look (the object's win).
static void f_TableLooks(cGame& l_oG, cMapObject& l_oO, const nlohmann::json* l_pTable) {
    if (!l_pTable || !l_pTable->is_object()) return;
    for (auto& [l_strStatus, l_jD] : l_pTable->items()) l_oO.f_SetLook(l_strStatus, f_LookFromJson(l_oG, l_jD));
}

static void f_Build(cGame& l_oG, cMapFloor& l_oF, toms::cNode& l_oRoot, std::vector<std::shared_ptr<cMapObject>>& l_vObjects,
                  std::shared_ptr<cPlayerObject>& l_spPlayer);
};

void cMapFloor::f_Clear() {
    m_vObjects.clear();
    m_spPlayer.reset();
    m_vDrawList.clear();
    m_iGeneration++;
}

void cMapFloor::f_Build(cGame& l_oG) {
    f_Clear();
    m_pGame = &l_oG;
    sBuilder::f_Build(l_oG, *this, m_oRoot, m_vObjects, m_spPlayer);
}

void map_detail::sBuilder::f_Build(cGame& l_oG, cMapFloor& l_oF, toms::cNode& l_oRoot, std::vector<std::shared_ptr<cMapObject>>& l_vObjects,
                                std::shared_ptr<cPlayerObject>& l_spPlayer) {
    (void)l_oF;
    l_oRoot.f_SetName("Floor " + l_oG.m_oSt.m_strId);
    for (int l_iI = 0; l_iI < (int)l_oG.m_oSt.m_vEntities.size(); ++l_iI) {
        const sEntity& l_oE = l_oG.m_oSt.m_vEntities[(size_t)l_iI];
        std::shared_ptr<cMapObject> l_spO = f_MakeObject(l_oG, l_iI, l_oE);
        l_spO->f_SetName(l_oE.m_strKind + " (" + std::to_string(l_oE.m_iX) + "," + std::to_string(l_oE.m_iY) + ")");
        if (f_StartsWith(l_oE.m_strKind, "door:")) {
            l_spO->f_SetLook(toms::state::g_pszOpening, f_OpeningLook(l_oG, l_oE.m_strId));
        } else {
            l_spO->f_SetLook(toms::state::g_pszIdle, f_LegacyIdleLook(l_oG, l_oE));
            // the yellow door's opening clip, for a gate drawn as the yellow door (one with its own door just opens)
            const nlohmann::json* l_pKey = f_StartsWith(l_oE.m_strKind, "gate:") ? l_oG.m_oItems.f_Def(l_oE.m_strId) : nullptr;
            if (l_pKey && !(l_pKey->contains(toms::field::g_pszDoor) && (*l_pKey)[toms::field::g_pszDoor].is_string())) l_spO->f_SetLook(toms::state::g_pszOpening, f_OpeningLook(l_oG, "yellow"));
        }
        // the data's own looks per status: the type's record, then the placed object's
        const size_t l_nColon = l_oE.m_strKind.find(':');
        const std::string l_strCat = l_oE.m_strKind.substr(0, l_nColon);
        const nlohmann::json* l_pRec = nullptr;
        if (l_strCat == "monster") { auto l_itT = l_oG.m_oData.m_mapEnemyTpl.find(l_oE.m_strId); if (l_itT != l_oG.m_oData.m_mapEnemyTpl.end()) l_pRec = &l_itT->second; }
        else if (l_strCat == "item") l_pRec = l_oG.m_oItems.f_Def(l_oE.m_strId);
        if (l_pRec && l_pRec->contains(toms::field::g_pszLooks)) f_TableLooks(l_oG, *l_spO, &(*l_pRec)[toms::field::g_pszLooks]);
        if (l_oE.m_jLook.is_object() && l_oE.m_jLook.contains(toms::field::g_pszLooks)) f_TableLooks(l_oG, *l_spO, &l_oE.m_jLook[toms::field::g_pszLooks]);
        l_oRoot.f_AddChildToLast(l_spO.get(), false);
        l_vObjects.push_back(std::move(l_spO));
    }
    l_spPlayer = std::make_shared<cPlayerObject>(l_oG);
    l_spPlayer->f_SetName("player");
    {
        sLookChain l_oC;
        auto l_upStill = std::make_unique<cRenderLook>();
        l_upStill->f_Add(cRenderLook::f_SpriteObject(l_oG, l_oG.m_oArt.f_PlayerSprite(), g_arrWhite));
        l_oC.m_vLooks.push_back(std::move(l_upStill));
        l_spPlayer->f_SetLook(toms::state::g_pszIdle, std::move(l_oC));
    }
    l_oRoot.f_AddChildToLast(l_spPlayer.get(), false);
}

void cMapFloor::f_Update(int l_iDtMs) {
    for (const auto& l_spO : m_vObjects) l_spO->f_Update(l_iDtMs);
}

cMapObject* cMapFloor::f_ObjectAt(int l_iX, int l_iY, const char* l_pszKindPrefix) {
    for (const auto& l_spO : m_vObjects) {
        const sEntity* l_pE = l_spO->f_Entity();
        if (l_pE && l_pE->m_iX == l_iX && l_pE->m_iY == l_iY && l_pE->m_strKind.rfind(l_pszKindPrefix, 0) == 0) return l_spO.get();
    }
    return nullptr;
}

// The underlays (an opening door), then every object of the sorted pass and the player in one pass by the bottom row
// each covers (S1 F5): a 2x2 boss stands behind what is below it, the player behind the monsters below it. The same
// order as before: the stage file's order, then the player, stably sorted.
void cMapFloor::f_Render(const sMapView& l_oV) {
    // the floor in 3D (docs/gameplay/24): each object in its own world group, standing on its tile
    if (!m_pGame || !m_pGame->f_Walk3DOn()) return;
    for (const auto& l_spO : m_vObjects) {
        if (!m_pGame->m_oWalkView.f_Walk3DBeginObject(*l_spO, l_oV)) continue;
        l_spO->f_RenderUnderlay(l_oV);
        m_pGame->m_oWalkView.f_Walk3DEndObject();
    }
    m_vDrawList.clear();
    for (const auto& l_spO : m_vObjects)
        if (l_spO->f_Sorted() && l_spO->f_Status() != toms::state::g_pszGone) m_vDrawList.push_back(l_spO.get());
    if (m_spPlayer) m_vDrawList.push_back(m_spPlayer.get());
    std::stable_sort(m_vDrawList.begin(), m_vDrawList.end(), [](const cMapObject* l_pA, const cMapObject* l_pB) {
        const int l_iKa = l_pA->f_SortKey(), l_iKb = l_pB->f_SortKey();
        if (l_iKa != l_iKb) return l_iKa < l_iKb;
        return l_pA->f_TieX() < l_pB->f_TieX();
    });
    for (cMapObject* l_pO : m_vDrawList) {
        if (l_pO == m_spPlayer.get() && m_pGame->m_oWalkView.f_DrawWalk3DHero()) continue;   // his painted battle character
        if (!m_pGame->m_oWalkView.f_Walk3DBeginObject(*l_pO, l_oV)) continue;
        l_pO->f_Render(l_oV);
        m_pGame->m_oWalkView.f_Walk3DEndObject();
    }
}
