// map_builder.cpp -- makes a floor's objects and their looks from its entities and the data.
#include "anim_player.h"
#include "atlas_file.h"
#include "field_keys.h"
#include "game.h"
#include "game_art.h"
#include "game_helpers.h"
#include "game_names.h"
#include "map_looks.h"
#include "map_objects.h"
#include "node.h"
#include "render_object.h"
#include "res_keys.h"
#include "resource_types.h"
#include "stage.h"

#include <json.hpp>
#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace toms::game_detail;
using namespace map_detail;

namespace map_detail {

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

}  // namespace map_detail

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
    if (f_StartsWith(l_oE.m_strKind, toms::key_prefix::g_pszItem)) return std::make_shared<cItemObject>(l_oG, l_iIndex);
    if (f_StartsWith(l_oE.m_strKind, toms::key_prefix::g_pszEventTile)) return std::make_shared<cEventObject>(l_oG, l_iIndex);
    if (f_StartsWith(l_oE.m_strKind, toms::key_prefix::g_pszNpc)) return std::make_shared<cNpcObject>(l_oG, l_iIndex);
    if (f_StartsWith(l_oE.m_strKind, toms::key_prefix::g_pszGate)) return std::make_shared<cGateObject>(l_oG, l_iIndex);
    if (f_StartsWith(l_oE.m_strKind, toms::key_prefix::g_pszDoor)) return std::make_shared<cDoorObject>(l_oG, l_iIndex);
    if (f_StartsWith(l_oE.m_strKind, toms::key_prefix::g_pszCage)) return std::make_shared<cCageObject>(l_oG, l_iIndex);
    if (f_StartsWith(l_oE.m_strKind, toms::key_prefix::g_pszChest)) return std::make_shared<cChestObject>(l_oG, l_iIndex);
    if (l_oE.m_strKind == "stairs_up" || l_oE.m_strKind == "stairs_down" || l_oE.m_strKind == toms::maze::g_pszPlayerStart) return std::make_shared<cStairsObject>(l_oG, l_iIndex);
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
    // an event: a swirl of light on its tile (SwirlLook), or on a dungeon floor the placed object's own sprite (someone waiting there)
    if (f_StartsWith(l_oE.m_strKind, toms::key_prefix::g_pszEventTile) && !(l_oG.m_oSt.m_iDungeon > 0 && l_oE.m_jLook.is_object() && l_oE.m_jLook.contains(toms::field::g_pszSprite))) {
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
    if (f_StartsWith(l_oE.m_strKind, toms::key_prefix::g_pszMonster) && !(l_jLook.is_object() && l_jLook.contains(toms::field::g_pszTint))) {
        const auto l_itT = l_oG.m_oData.m_mapEnemyTpl.find(l_oE.m_strId);   // a monster's own colour (enemies.json "tint"), as in its battle
        if (l_itT != l_oG.m_oData.m_mapEnemyTpl.end()) f_ReadTint(l_itT->second, l_arrTint);
    }
    if (f_StartsWith(l_oE.m_strKind, toms::key_prefix::g_pszMonster) && l_oG.m_oSt.m_mapEchoes.count(l_oE.m_strId)) { l_arrTint[0] *= 0.66f; l_arrTint[1] *= 0.84f; }   // remembered: starlight blue (memory_echo.h)
    float l_arrWash[4] = {0, 0, 0, 0};
    if (f_StartsWith(l_oE.m_strKind, toms::key_prefix::g_pszGate)) {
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
                                std::shared_ptr<cPlayerObject>& l_spPlayer) {
    (void)l_oF;
    l_oRoot.f_SetName("Floor " + l_oG.m_oSt.m_strId);
    for (int l_iI = 0; l_iI < (int)l_oG.m_oSt.m_vEntities.size(); ++l_iI) {
        const sEntity& l_oE = l_oG.m_oSt.m_vEntities[(size_t)l_iI];
        std::shared_ptr<cMapObject> l_spO = f_MakeObject(l_oG, l_iI, l_oE);
        l_spO->f_SetName(l_oE.m_strKind + " (" + std::to_string(l_oE.m_iX) + "," + std::to_string(l_oE.m_iY) + ")");
        if (f_StartsWith(l_oE.m_strKind, toms::key_prefix::g_pszDoor)) {
            l_spO->f_SetLook(toms::state::g_pszOpening, f_OpeningLook(l_oG, l_oE.m_strId));
        } else {
            l_spO->f_SetLook(toms::state::g_pszIdle, f_LegacyIdleLook(l_oG, l_oE));
            // the yellow door's opening clip, for a gate drawn as the yellow door (one with its own door just opens)
            const nlohmann::json* l_pKey = f_StartsWith(l_oE.m_strKind, toms::key_prefix::g_pszGate) ? l_oG.m_oItems.f_Def(l_oE.m_strId) : nullptr;
            if (l_pKey && !(l_pKey->contains(toms::field::g_pszDoor) && (*l_pKey)[toms::field::g_pszDoor].is_string())) l_spO->f_SetLook(toms::state::g_pszOpening, f_OpeningLook(l_oG, "yellow"));
        }
        // the data's own looks per status: the type's record, then the placed object's
        const size_t l_nColon = l_oE.m_strKind.find(':');
        const std::string l_strCat = l_oE.m_strKind.substr(0, l_nColon);
        const nlohmann::json* l_pRec = nullptr;
        if (l_strCat == "monster") { auto l_itT = l_oG.m_oData.m_mapEnemyTpl.find(l_oE.m_strId); if (l_itT != l_oG.m_oData.m_mapEnemyTpl.end()) l_pRec = &l_itT->second; }
        else if (l_strCat == "item") l_pRec = l_oG.m_oItems.f_Def(l_oE.m_strId);   // name-ok (a kind of entity)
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
};

void cMapFloor::f_Build(cGame& l_oG) {
    f_Clear();
    m_pGame = &l_oG;
    sBuilder::f_Build(l_oG, *this, m_oRoot, m_vObjects, m_spPlayer);
}
