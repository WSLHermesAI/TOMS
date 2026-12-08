// game_art.cpp -- see game_art.h.
#include "game_art.h"
#include "perf.h"   // toms::perf: the performance checker (F4)
#include "text_keys.h"     // toms::<GROUP>_TEXT: every line of text by its key
#include "field_keys.h"    // toms::field: every data field by its constant
#include "node.h"   // 2D scene-graph Node (parent/child + local/world transform)
#include "scene.h"  // render binding: GameObject / SpriteNode / TextNode / FullScreenSplash
#include "game_helpers.h"
#include "game_condition.h"   // GameConditionContext (condition.h adapter)
#include "renderer.h"   // Renderer = the bgfx renderer (src/game/compat/renderer.h), desktop and web
#include "event_bus.h"   // toms::EventBus — see Game::resolveCombatRound / Game::movePlayer
#include "condition.h"   // toms::evaluate / toms::ConditionContext — see GameConditionContext below
#include "story_controller.h" // toms::advanceStoryBeat / setStoryFlag / hasStoryFlag
#include "encounter.h"   // toms::resolveEncounterKind / toms::EncounterKind — see Game::movePlayer
#include "imgui.h"       // core ImGui API only -- the bgfx backend is src/engine/src/imgui_bgfx.*
#include <json.hpp>
#include <fstream>
#include <sstream>
#include <cstdio>
#include <ctime>
#include "game_internal.h"
#include "job_system.h"
#include "version_label.h"
#include "vfs.h"
#include "image_decode.h"
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include <algorithm>
#include <limits>
#include "game_internal.h"   // game.h, game_helpers.h (f_TrParam)
#include "downloads.h"
#include "resource.h"
#include "ui_names.h"
#include <stb_image.h>   // declarations only (game_assets.cpp has the implementation)
#include <chrono>
#include <cmath>
#include <memory>
#include "stair_links.h"   // toms::fillText
#include "story_actions.h"
#include "talk_system.h"
#include <functional>
#include "ui_names.h"     // toms::ui: the names the .rml / .rcss files use
#include "res_keys.h"

// ---- from game_assets.cpp
// The stb_image implementation is in engine/stb_image_impl.cpp.

using namespace toms::game_detail;

// ---- from game_combat_rig.cpp
using namespace toms::game_detail;

// ---- from game_downloads.cpp
using namespace toms::game_detail;

namespace {

std::string f_Size(uint64_t l_u64Bytes) {
    char l_pszBuf[32];
    if (l_u64Bytes >= 1024ull * 1024ull) std::snprintf(l_pszBuf, sizeof l_pszBuf, "%.1f MB", l_u64Bytes / (1024.0 * 1024.0));
    else std::snprintf(l_pszBuf, sizeof l_pszBuf, "%d KB", (int)((l_u64Bytes + 1023) / 1024));
    return l_pszBuf;
}

std::string f_FileName(const std::string& l_strRel) {
    const size_t l_nSlash = l_strRel.find_last_of('/');
    return l_nSlash == std::string::npos ? l_strRel : l_strRel.substr(l_nSlash + 1);
}

constexpr int g_iDefaultCheckMs = 300;   // stage3d.json "fileCheckMs" missing

}  // namespace

// ---- Settings > Download format (docs/engine/26 §4.6) ----

// ---- from game_scene_draw.cpp
using namespace toms::game_detail;

// The cache's error for a file, worded as the previews always reported it.
static std::string f_ResourceError(const std::string& l_strFile, const toms::res::cResource& l_oR) {
    return l_oR.f_Error() == "cannot read" ? "cannot read " + l_strFile : l_strFile + ": " + l_oR.f_Error();
}

// A preview's file comes from the command line: relative to the working folder, not to assets/media (the cache's root).
static std::string f_FromWorkingDir(const std::string& l_strFile) {
#if !defined(__ANDROID__)
    if (!l_strFile.empty() && l_strFile[0] != '/' && l_strFile[0] != '\\' && !(l_strFile.size() > 1 && l_strFile[1] == ':')) {
        std::error_code l_oEc;
        const std::filesystem::path l_oAbs = std::filesystem::absolute(toms::f_VfsPath(l_strFile), l_oEc);
        if (!l_oEc) return toms::f_VfsUtf8(l_oAbs);
    }
#endif
    return l_strFile;
}

// ---- from game_story.cpp
using namespace toms::game_detail;

// The game's answers to talk_system's questions.
namespace {
class cGameTalkQuery : public toms::talk::cTalkQuery {
public:
    cGameTalkQuery(std::function<bool(const nlohmann::json&)> l_fnHolds, const toms::cRunStoryState& l_oRun, std::mt19937& l_oRng)
        : m_fnHolds(std::move(l_fnHolds)), m_oRun(l_oRun), m_oRng(l_oRng) {}
    bool f_Holds(const nlohmann::json& l_jC) const override { return m_fnHolds(l_jC); }
    bool f_EventStarted(const std::string& l_strId) const override { return m_oRun.f_EventStarted(l_strId); }
    bool f_EventFinished(const std::string& l_strId) const override { return m_oRun.f_EventFinished(l_strId); }
    int f_EventCount(const std::string& l_strId) const override { return m_oRun.f_EventCount(l_strId); }
    int f_Random(int l_iN) override { return l_iN <= 1 ? 0 : std::uniform_int_distribution<int>(0, l_iN - 1)(m_oRng); }
private:
    std::function<bool(const nlohmann::json&)> m_fnHolds;
    const toms::cRunStoryState& m_oRun;
    std::mt19937& m_oRng;
};
}  // namespace

// ---------- NPCs and their events (docs/gameplay/event_editor/08_NPC_DIALOGUE.md) ----------

// Milestone 4: executes a dialogue choice's optional `action` verb. Kept as a small, explicit
// enum-style switch rather than a scripting hook, matching this project's existing preference
// (see docs/design/MAIN_BATTLE_SCENE_DESIGN.md §4.4's `talent` enum / dialogue's own `action.give`
// precedent in the design docs).
// ---- reward events (docs/gameplay/07 phase 6) ----

// ---- the start story: the weapon trial (docs/gameplay/07 phase 3) ----

// ---- from game_ui.cpp
using namespace toms::game_detail;

namespace {

std::string f_FmtPlayTime(int l_iSec) {
    if (l_iSec < 0) l_iSec = 0;
    char l_pszB[32];
    std::snprintf(l_pszB, sizeof(l_pszB), "%02d:%02d:%02d", l_iSec / 3600, (l_iSec / 60) % 60, l_iSec % 60);
    return l_pszB;
}

float f_Pct(float l_fNum, float l_fDen) {
    if (l_fDen <= 0.0f) return 0.0f;
    return std::max(0.0f, std::min(100.0f, 100.0f * l_fNum / l_fDen));
}

toms::sUiPowerBar f_PowerBar(const toms::sPowerBarParams& l_oP, const sCombatState::sAutoBar& l_oBar,
                          const std::string& l_strPrompt, const std::string& l_strLabel) {
    toms::sUiPowerBar l_oOut;
    l_oOut.m_strPrompt = l_strPrompt;
    l_oOut.m_strButtonLabel = l_strLabel;
    l_oOut.m_bCooling = l_oBar.m_bCooling;
    const float l_fSpan = 2.0f * l_oP.m_fRedOuter;
    if (l_fSpan <= 0.0f) return l_oOut;
    l_oOut.m_fRedL = l_oOut.m_fRedR = f_Pct(l_oP.m_fRedOuter - l_oP.m_fBlueOuter, l_fSpan);
    l_oOut.m_fBlueL = l_oOut.m_fBlueR = f_Pct(l_oP.m_fBlueOuter - l_oP.m_fGreenHalf, l_fSpan);
    l_oOut.m_fGreen = f_Pct(2.0f * l_oP.m_fGreenHalf, l_fSpan);
    l_oOut.m_fMarker = f_Pct(l_oBar.m_fPos, l_fSpan);
    return l_oOut;
}

}  // namespace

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
    auto l_spCharacter = l_fnLoad(l_oLook.m_strCharacter), l_spHeld = l_fnLoad(l_oLook.m_strHeld);
    if (!l_spCharacter && !l_spHeld) return nullptr;
    return std::make_unique<toms::cAnimFighterView>(l_spCharacter, l_spHeld, std::move(l_fnFit), l_fUnitsTall, l_bBoxSide);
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
