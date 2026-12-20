// game_art.cpp -- see game_art.h.
#include "game_art.h"

#include "anim_clip.h"
#include "anim_set.h"
#include "atlas_file.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "fighter_view.h"
#include "game_content.h"
#include "game_helpers.h"
#include "game_settings.h"
#include "item_book.h"
#include "render_iface.h"
#include "resource.h"
#include "resource_types.h"
#include "sprite_mesh.h"
#include "sprite_sheet.h"
#include "stage.h"
#include "stage_node.h"
#include "vfs.h"

#include <json.hpp>
#include <glm/glm.hpp>

#include <algorithm>
#include <array>
#include <cstdio>
#include <memory>
#include <string>
#include <utility>

// The stb_image implementation is in engine/stb_image_impl.cpp.

using namespace toms::game_detail;

// ---- Settings > Download format (docs/engine/26 §4.6) ----

// The game's answers to talk_system's questions.

// ---------- NPCs and their events (docs/gameplay/event_editor/08_NPC_DIALOGUE.md) ----------

// Milestone 4: executes a dialogue choice's optional `action` verb. Kept as a small, explicit
// enum-style switch rather than a scripting hook, matching this project's existing preference
// (see docs/design/MAIN_BATTLE_SCENE_DESIGN.md §4.4's `talent` enum / dialogue's own `action.give`
// precedent in the design docs).
// ---- the start story: the weapon trial (docs/gameplay/07 phase 3) ----

sQuad toms::cGameArt::f_SpriteQuad(float l_fX, float l_fY, float l_fW, float l_fH, int l_iLayer, const float l_arrTint[4]) {
    sQuad l_oQ; l_oQ.m_arrRect[0]=l_fX; l_oQ.m_arrRect[1]=l_fY; l_oQ.m_arrRect[2]=l_fW; l_oQ.m_arrRect[3]=l_fH;
    f_SpriteUV(l_iLayer, l_oQ.m_arrUv);
    // A trimmed sprite in the prebuilt atlas covers only part of its tile: shrink the quad to match.
    if (l_iLayer >= 0 && l_iLayer < (int)m_oSprites.m_vSpriteTrim.size()) {
        const std::array<float, 4>& l_arrT = m_oSprites.m_vSpriteTrim[l_iLayer];
        l_oQ.m_arrRect[0] = l_fX + l_arrT[0] * l_fW; l_oQ.m_arrRect[1] = l_fY + l_arrT[1] * l_fH; l_oQ.m_arrRect[2] = l_arrT[2] * l_fW; l_oQ.m_arrRect[3] = l_arrT[3] * l_fH;
    }
    l_oQ.m_arrTint[0]=l_arrTint[0]; l_oQ.m_arrTint[1]=l_arrTint[1]; l_oQ.m_arrTint[2]=l_arrTint[2]; l_oQ.m_arrTint[3]=l_arrTint[3];
    return l_oQ;
}

int toms::cGameArt::f_SpriteLayer(const std::string& l_strId) const {
    auto l_itIt = m_oSprites.m_mapIdToLayer.find(l_strId);
    if (l_itIt == m_oSprites.m_mapIdToLayer.end()) l_itIt = m_oSprites.m_mapIdToLayer.find("floor");   // a sprite the atlas lacks draws as floor, as before
    return l_itIt == m_oSprites.m_mapIdToLayer.end() ? 0 : l_itIt->second;
}

// UV rect for a sprite: from the prebuilt atlas, or its cell in the uniform grid atlas.
void toms::cGameArt::f_SpriteUV(int l_iLayer, float l_arrUv[4]) const {
    if (l_iLayer >= 0 && l_iLayer < (int)m_oSprites.m_vSpriteUVs.size()) {
        std::copy(m_oSprites.m_vSpriteUVs[l_iLayer].begin(), m_oSprites.m_vSpriteUVs[l_iLayer].end(), l_arrUv);
        return;
    }
    int l_iCols = m_oSprites.m_iSpriteGridCols;
    int l_iGx = l_iLayer % l_iCols, l_iGy = l_iLayer / l_iCols;
    float l_fU0 = (float)l_iGx / l_iCols, l_fV0 = (float)l_iGy / (float)((g_iNSPRITES + l_iCols - 1) / l_iCols);
    float l_fU1 = (float)(l_iGx + 1) / l_iCols, l_fV1 = (float)(l_iGy + 1) / (float)((g_iNSPRITES + l_iCols - 1) / l_iCols);
    l_arrUv[0]=l_fU0; l_arrUv[1]=l_fV0; l_arrUv[2]=l_fU1; l_arrUv[3]=l_fV1;
}

std::unique_ptr<toms::cFighterView> toms::cGameArt::f_MakeFighterView(const toms::sFighterLook& l_oLook, toms::cAnimFighterView::Fit l_fnFit,
                                                         float l_fUnitsTall, bool l_bBoxSide) {
    if (!m_upRes) return nullptr;
    if (l_oLook.f_Is3d()) {   // the switch is in the data; the 3D view is not built yet (docs/gameplay/18)
        static bool l_bSaid = false;
        if (!l_bSaid) std::fprintf(stderr, "[battle] %s: 3D fighters are not drawn yet; the look's 2D clips are used\n",
                                l_oLook.m_strModel.c_str());
        l_bSaid = true;
    }
    auto l_fnLoad = [this](const std::string& l_strPath) -> std::shared_ptr<toms::res::cAnimRes> {
        if (l_strPath.empty()) return nullptr;
        auto l_spA = m_upRes->f_Get<toms::res::cAnimRes>(l_strPath);
        if (!l_spA->f_Ok()) { std::fprintf(stderr, "[battle] %s: %s\n", l_strPath.c_str(), l_spA->f_Error().c_str()); return nullptr; }
        return l_spA;
    };
    toms::anim::sAnimSet l_oSet{l_oLook.m_strCharacter, l_oLook.m_strHeld, l_oLook.m_strHeldFar};
    if (!l_oLook.m_strSet.empty()) {   // an .animset: the character and its weapons as one (docs/engine/05 "Animation sets")
        std::string l_strText, l_strErr;
        toms::anim::sAnimSet l_oRead;
        if (!toms::f_VfsReadAll(m_upRes->f_Resolve(l_oLook.m_strSet), l_strText) || !toms::anim::f_ParseAnimSet(l_strText, l_oRead, &l_strErr))
            std::fprintf(stderr, "[battle] %s: %s\n", l_oLook.m_strSet.c_str(), l_strErr.empty() ? "cannot read" : l_strErr.c_str());
        else
            l_oSet = toms::anim::f_Resolved(l_oRead, l_oLook.m_strSet);
    }
    auto l_spCharacter = l_fnLoad(l_oSet.m_strCharacter), l_spHeld = l_fnLoad(l_oSet.m_strHeld), l_spHeldFar = l_fnLoad(l_oSet.m_strHeldFar);
    if (!l_spCharacter && !l_spHeld) return nullptr;
    return std::make_unique<toms::cAnimFighterView>(l_spCharacter, l_spHeld, std::move(l_fnFit), l_fUnitsTall, l_bBoxSide, l_spHeldFar);
}

std::string toms::cGameArt::f_LookOf(const sStage& l_oSt) const {
    return m_oS3.m_mapLooks.count(l_oSt.m_strTheme) ? l_oSt.m_strTheme : m_oS3.m_strDefaultLook;   // (stage3d.json, read once: f_LoadStage3DView)
}

toms::anim::sClip toms::cGameArt::f_FitClipToCharacter(const toms::anim::sClip& l_oClip, const std::string& l_strSprite) const {
    auto l_fnBoxOf = [this](const std::string& l_strRef, toms::sSpriteBox& l_oOut) {
        auto l_itIt = m_oSprites.m_mapSpriteBoxes.find(toms::anim::f_ParseSpriteRef(l_strRef).m_strName);
        if (l_itIt == m_oSprites.m_mapSpriteBoxes.end()) return false;
        l_oOut = l_itIt->second;
        return true;
    };
    glm::vec2 l_v2Nudge(0.0f);
    if (m_oData.m_jCharacterFit.is_object() && m_oData.m_jCharacterFit.contains(l_strSprite)) {
        const nlohmann::json& l_jHand = m_oData.m_jCharacterFit[l_strSprite].value(toms::field::g_pszHand, nlohmann::json::array());
        if (l_jHand.is_array() && l_jHand.size() == 2) l_v2Nudge = {l_jHand[0].get<float>(), l_jHand[1].get<float>()};
    }
    return toms::anim::f_FitCharacter(l_oClip, l_strSprite, l_fnBoxOf, l_v2Nudge);
}

// The game's loaded sprite atlas, as the cache's kSpriteAtlas: clips and effects that name ".../atlas/game.atlas" (or
// no atlas) draw from it with the renderer's sprite texture, so they follow the chosen art style. Called whenever it
// is (re)loaded; the cached object stays the same and its version goes up.
void toms::cGameArt::f_ProvideSpriteAtlas() {
    if (!m_upRes) return;
    m_upRes->f_Provide<toms::res::cAtlasRes>(toms::res::cResourceManager::m_pszSpriteAtlas,
                                       [&](toms::res::cAtlasRes& l_oA) { l_oA.f_SetProvided(m_oSprites.m_oSpriteAtlas, m_oSprites.m_oSpriteMeshes); });
}

// ---- monster idle animations ----
// assets/media/anim/monster_idle.anim holds one looping clip per enemy, "idle_<enemy id>", made in anim_editor. A clip
// is authored around the monster's sprite with its pivot at the bottom centre (0, 0); here it is placed on the bottom
// centre of the monster's rect and scaled so the sprite fills that rect exactly as the static sprite did (a 2x1 golem
// stretches the clip the same way). A missing file or clip, or the runtime sprite grid (no prebuilt atlas), keeps the
// static sprite.
// ---- objects' looks (the stage editor's "objects" and the types' "look"; docs/gameplay/02_STAGE_EDITOR.md) ----
nlohmann::json toms::cGameArt::f_TypeLook(const std::string& l_strKind, const std::string& l_strId) const {
    const std::string l_strK = l_strKind.substr(0, l_strKind.find(':'));
    const nlohmann::json* l_pSrc = nullptr;
    if (l_strK == "monster") { auto l_itIt = m_oData.m_mapEnemyTpl.find(l_strId); if (l_itIt != m_oData.m_mapEnemyTpl.end()) l_pSrc = &l_itIt->second; }
    else if (l_strK == "item") l_pSrc = m_oItems.f_Def(l_strId);
    else if (l_strK == "npc") {
        auto l_itIt = m_oData.m_mapNpcDefs.find(l_strId);
        if (l_itIt != m_oData.m_mapNpcDefs.end()) { nlohmann::json l_jL = l_itIt->second.m_jLook.is_object() ? l_itIt->second.m_jLook : nlohmann::json::object();
            if (!l_jL.contains(toms::field::g_pszSprite) && !l_itIt->second.m_strSprite.empty()) l_jL[toms::field::g_pszSprite] = l_itIt->second.m_strSprite;
            return l_jL; }
    }
    // a monster's / item's "sprite" (enemies.json / items.json, "slime.png"), then its "look" (anim, tint, ...)
    nlohmann::json l_jL = nlohmann::json::object();
    if (l_pSrc && l_pSrc->contains(toms::field::g_pszSprite) && (*l_pSrc)[toms::field::g_pszSprite].is_string()) l_jL[toms::field::g_pszSprite] = (*l_pSrc)[toms::field::g_pszSprite];
    if (l_pSrc && l_pSrc->contains(toms::field::g_pszLook) && (*l_pSrc)[toms::field::g_pszLook].is_object()) for (auto& [l_strK, l_jV] : (*l_pSrc)[toms::field::g_pszLook].items()) l_jL[l_strK] = l_jV;
    return l_jL;
}

nlohmann::json toms::cGameArt::f_LookOf(const sEntity& l_oE) const {
    nlohmann::json l_jL = f_TypeLook(l_oE.m_strKind, l_oE.m_strId);
    if (l_oE.m_jLook.is_object()) for (auto& [l_strK, l_jV] : l_oE.m_jLook.items()) l_jL[l_strK] = l_jV;   // field by field: the object's own win
    return l_jL;
}

std::string toms::cGameArt::f_TypeSprite(const std::string& l_strKind, const std::string& l_strId) const {
    const nlohmann::json l_jL = f_TypeLook(l_strKind, l_strId);
    if (l_jL.contains(toms::field::g_pszSprite) && l_jL[toms::field::g_pszSprite].is_string()) {
        std::string l_strS = l_jL[toms::field::g_pszSprite].get<std::string>();
        if (l_strS.size() > 4 && l_strS.compare(l_strS.size() - 4, 4, ".png") == 0) l_strS.resize(l_strS.size() - 4);
        if (m_oSprites.m_oSpriteAtlas.f_Find(l_strS)) return l_strS;
    }
    return l_strKind.rfind("npc", 0) == 0 ? f_NpcSprite(l_strId) : f_EntSprite(l_strId);
}

std::string toms::cGameArt::f_NpcSprite(const std::string& l_strNpcId) const {
    auto l_itIt = m_oData.m_mapNpcDefs.find(l_strNpcId);
    if (l_itIt != m_oData.m_mapNpcDefs.end() && !l_itIt->second.m_strSprite.empty() && m_oSprites.m_oSpriteAtlas.f_Find(l_itIt->second.m_strSprite)) return l_itIt->second.m_strSprite;
    if (m_oSprites.m_oSpriteAtlas.f_Find("npc_" + l_strNpcId)) return "npc_" + l_strNpcId;
    return f_EntSprite(l_strNpcId);
}

// atlas sprite id (or "<id>.png") -> the sprite name the .rml files use (uiSpritesheet). The art
// style in use is the atlas loaded, so the UI matches the map without naming the style.
std::string toms::cGameArt::f_UiSprite(std::string l_strId) const {
    if (l_strId.empty()) l_strId = "coin";
    if (l_strId.size() > 4 && l_strId.compare(l_strId.size() - 4, 4, ".png") == 0) l_strId.resize(l_strId.size() - 4);
    return toms::f_RmlSpriteName(l_strId);
}

// ---- short answers (the header has only their lines: it names the types, it does not read them) ----

std::string toms::cGameArt::f_PathOf(const char* l_pszKey) const { return m_upRes ? m_upRes->f_Resolve(l_pszKey) : std::string(); }

std::string toms::cGameArt::f_PathFor(const char* l_pszPattern, const std::string& l_strId) const { return m_upRes ? m_upRes->f_PathFor(l_pszPattern, l_strId) : std::string(); }

std::string toms::cGameArt::f_PlayerSprite() const {
    return !m_oSettings.m_strPlayerLook.empty() && m_oSprites.m_mapIdToLayer.count(m_oSettings.m_strPlayerLook) ? m_oSettings.m_strPlayerLook : std::string("player");
}
