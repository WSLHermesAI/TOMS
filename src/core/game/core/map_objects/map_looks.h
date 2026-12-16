// map_looks.h -- how the things on the floor are drawn: a look made of render objects (map_objects.cpp, map_kinds.cpp,
// map_builder.cpp). Only the files of map_objects/ include it.
#pragma once

#include "anim_player.h"
#include "atlas_file.h"
#include "field_keys.h"
#include "game.h"
#include "map_objects.h"
#include "render_object.h"

#include <json.hpp>
#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace map_detail {
inline const float g_arrWhite[4] = {1, 1, 1, 1};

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

inline bool f_StartsWith(const std::string& l_strS, const char* l_pszP) { return l_strS.rfind(l_pszP, 0) == 0; }

inline void f_ReadTint(const nlohmann::json& l_jJ, float l_arrOut[4]) {
    if (l_jJ.is_object() && l_jJ.contains(toms::field::g_pszTint) && l_jJ[toms::field::g_pszTint].is_array())
        for (int l_iI = 0; l_iI < 4 && l_iI < (int)l_jJ[toms::field::g_pszTint].size(); l_iI++)
            if (l_jJ[toms::field::g_pszTint][l_iI].is_number()) l_arrOut[l_iI] = l_jJ[toms::field::g_pszTint][l_iI].get<float>();
}

}  // namespace map_detail
