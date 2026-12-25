#include "text_keys.h"     // toms::<GROUP>_TEXT: every line of text by its key
// game_assets.cpp — asset/sprite/stage loading: texture atlas, sprite id order lookups,
// and stage JSON -> Stage grid (+entity placement). Split out of game.cpp 2026-09-13.
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_internal.h"
#include "actor_cast.h"
#include "downloads.h"
#include "file_gate.h"
#include "floor_rules.h"
#include "game_art.h"
#include "game_ui_system.h"
#include "hero_progress.h"
#include "story_system.h"
#include "town_view.h"
#include "ui_names.h"
#include "walk_view3d.h"
#include "battle_system.h"
#include "new_run.h"
#include "job_system.h"
#include "version_label.h"
#include "vfs.h"

// The stb_image implementation is in engine/stb_image_impl.cpp.
#include "image_decode.h"

#include <algorithm>

using namespace toms::game_detail;

// The sprite atlas cooked by tools/atlas (project art_raw/atlas/game.atlasproj, which keeps its images in the atlas
// itself): media/atlas/game.atlas + game.png for the original art, media/styles/<id>/atlas/ for each art style.
// Sprites keep their own sizes; the .atlas carries child sprites, pivots, 9-slices and tags (spriteAtlas_). Every
// sprite in SPRITE_ORDER must be in it, on its first page.
bool cGame::f_LoadPrebuiltSpriteAtlas(int l_iStyle) {
    const std::string l_strDir = toms::res::cResourceManager::f_DirOf(l_iStyle > 0 ? m_oArt.f_PathFor(toms::pattern::g_pszStyleAtlas, m_oSprites.m_vArtStyles[l_iStyle].m_strId)
                                                                   : m_oArt.f_PathOf(toms::key::g_pszAtlasGame));
    std::string l_strText;
    if (!toms::f_VfsReadAll(l_strDir + "game.atlas", l_strText)) return false;
    toms::sAtlasFile l_oAtlas;
    std::string l_strErr;
    if (!toms::f_ParseAtlas(l_strText, l_oAtlas, &l_strErr) || l_oAtlas.m_vPages.empty()) {
        std::fprintf(stderr, "[assets] %sgame.atlas: %s\n", l_strDir.c_str(), l_strErr.empty() ? "no pages" : l_strErr.c_str());
        return false;
    }
    for (int l_iI = 0; l_iI < g_iNSPRITES; l_iI++) {
        const toms::sAtlasRegion* l_pR = l_oAtlas.f_Find(g_arrSPRITEORDER[l_iI]);
        if (!l_pR || l_pR->m_iPage != 0) {
            std::fprintf(stderr, "[assets] %sgame.atlas has no sprite '%s'%s\n", l_strDir.c_str(),
                         g_arrSPRITEORDER[l_iI], l_pR ? " on its first page" : "");
            return false;
        }
    }
    std::string l_strFile;
    int l_iW = 0, l_iH = 0;
    unsigned char* l_pD = nullptr;
    if (toms::f_VfsReadAll(l_strDir + l_oAtlas.m_vPages[0].m_strFile, l_strFile))
        l_pD = toms::f_DecodeImageRgba(l_strFile.data(), l_strFile.size(), &l_iW, &l_iH);   // PNG, or WebP on the web
    if (!l_pD) {
        std::fprintf(stderr, "[assets] cannot load %s%s\n", l_strDir.c_str(), l_oAtlas.m_vPages[0].m_strFile.c_str());
        return false;
    }
    std::vector<uint8_t> l_vPx(l_pD, l_pD + (size_t)l_iW * l_iH * 4);
    toms::f_ImageFree(l_pD);
    if (l_oAtlas.m_vPages[0].m_iW != l_iW || l_oAtlas.m_vPages[0].m_iH != l_iH) {   // the image wins; UVs follow it
        std::fprintf(stderr, "[assets] %s is %dx%d, game.atlas says %dx%d\n", l_oAtlas.m_vPages[0].m_strFile.c_str(), l_iW, l_iH,
                     l_oAtlas.m_vPages[0].m_iW, l_oAtlas.m_vPages[0].m_iH);
        l_oAtlas.m_vPages[0].m_iW = l_iW;
        l_oAtlas.m_vPages[0].m_iH = l_iH;
        l_oAtlas.f_ComputeUVs();
    }
    m_oSprites.m_mapIdToLayer.clear();   // rebuilt for this atlas (an art style's may hold other sprites than the last one)
    m_oSprites.m_vSpriteUVs.assign(g_iNSPRITES, {});
    m_oSprites.m_vSpriteTrim.assign(g_iNSPRITES, {0.0f, 0.0f, 1.0f, 1.0f});
    for (int l_iI = 0; l_iI < g_iNSPRITES; l_iI++) {
        const toms::sAtlasRegion* l_pR = l_oAtlas.f_Find(g_arrSPRITEORDER[l_iI]);
        std::copy(l_pR->m_arrUv, l_pR->m_arrUv + 4, m_oSprites.m_vSpriteUVs[l_iI].begin());
        if (l_pR->m_iOrigW > 0 && l_pR->m_iOrigH > 0)
            m_oSprites.m_vSpriteTrim[l_iI] = {(float)l_pR->m_iOffX / l_pR->m_iOrigW, (float)l_pR->m_iOffY / l_pR->m_iOrigH, (float)l_pR->m_iW / l_pR->m_iOrigW, (float)l_pR->m_iH / l_pR->m_iOrigH};
        m_oSprites.m_mapIdToLayer[g_arrSPRITEORDER[l_iI]] = l_iI;
    }
    // Every sprite's visible box (its pixels with alpha): how character clips are fitted to a character
    // (anim_clip.h fitCharacter, docs/engine/05_ANIMATION.md "Characters").
    m_oSprites.m_mapSpriteBoxes.clear();
    for (const toms::sAtlasRegion& l_oR : l_oAtlas.m_vRegions) {
        if (l_oR.m_iPage != 0 || l_oR.m_bChild || l_oR.m_bRotated || l_oR.m_iX < 0 || l_oR.m_iY < 0 || l_oR.m_iX + l_oR.m_iW > l_iW || l_oR.m_iY + l_oR.m_iH > l_iH) continue;
        m_oSprites.m_mapSpriteBoxes[l_oR.m_strName] = toms::f_VisibleBox(l_vPx.data() + ((size_t)l_oR.m_iY * l_iW + l_oR.m_iX) * 4, l_iW, l_oR.m_iW, l_oR.m_iH, l_oR.m_iOffX, l_oR.m_iOffY,
                                                l_oR.m_iOrigW, l_oR.m_iOrigH);
    }
    // Every other sprite on the page (the new monsters, NPCs, items, doors, floor themes ...) is drawable by its name
    // too: a type's or an object's "sprite" can be any of them (docs/engine/14_AI_SPRITES.md). Only the first page is the
    // renderer's sprite texture, so sprites on a further page are not.
    for (const toms::sAtlasRegion& l_oR : l_oAtlas.m_vRegions) {
        if (l_oR.m_iPage != 0 || m_oSprites.m_mapIdToLayer.count(l_oR.m_strName)) continue;
        m_oSprites.m_mapIdToLayer[l_oR.m_strName] = (int)m_oSprites.m_vSpriteUVs.size();
        m_oSprites.m_vSpriteUVs.push_back({l_oR.m_arrUv[0], l_oR.m_arrUv[1], l_oR.m_arrUv[2], l_oR.m_arrUv[3]});
        m_oSprites.m_vSpriteTrim.push_back(l_oR.m_iOrigW > 0 && l_oR.m_iOrigH > 0
            ? std::array<float, 4>{(float)l_oR.m_iOffX / l_oR.m_iOrigW, (float)l_oR.m_iOffY / l_oR.m_iOrigH, (float)l_oR.m_iW / l_oR.m_iOrigW, (float)l_oR.m_iH / l_oR.m_iOrigH}
            : std::array<float, 4>{0.0f, 0.0f, 1.0f, 1.0f});
    }
    m_pRen->f_LoadSpriteAtlas(l_vPx, (uint32_t)l_iW, (uint32_t)l_iH, l_strDir + l_oAtlas.m_vPages[0].m_strFile);
    std::fprintf(stderr, "[assets] sprites: prebuilt atlas %sgame.atlas, %dx%d, %zu region(s), art style '%s'\n", l_strDir.c_str(),
                 l_iW, l_iH, l_oAtlas.m_vRegions.size(), m_oSprites.m_vArtStyles[l_iStyle].m_strId.empty() ? "original" : m_oSprites.m_vArtStyles[l_iStyle].m_strId.c_str());
    m_oSprites.m_oSpriteAtlas = std::move(l_oAtlas);
    {   // its meshes (docs/engine/16_MESH_ANIMATION.md): beside the style's atlas, else the original art's (cut from the same
        // sprites; drawn inside each region, so a different packing only changes how closely they follow the shape)
        std::string l_strMeshError;
        const std::string l_strBase = m_oArt.f_PathOf(toms::key::g_pszAtlasGame);
        const std::string l_strOwn = l_strDir + "game.atlas";
        if (!toms::res::f_ReadMeshFile(toms::f_SpriteMeshPath(l_strOwn), m_oSprites.m_oSpriteMeshes, l_strMeshError))
            std::fprintf(stderr, "[assets] %s\n", l_strMeshError.c_str());
        if (m_oSprites.m_oSpriteMeshes.m_mapMeshes.empty() && l_strOwn != l_strBase && !toms::res::f_ReadMeshFile(toms::f_SpriteMeshPath(l_strBase), m_oSprites.m_oSpriteMeshes, l_strMeshError))
            std::fprintf(stderr, "[assets] %s\n", l_strMeshError.c_str());
    }
    m_oArt.f_ProvideSpriteAtlas();
    m_oSprites.m_iSpriteAtlasRevision++;   // the UI's sprite sheet (uiSpritesheet) follows from the next frame
    m_oSprites.m_iLoadedArtStyle = l_iStyle;
    return true;
}

// Loads the sprite atlas for art style `style` (index into artStyles_; 0 = the original art) and uploads it,
// replacing the previous one: media/atlas/game.atlas, or media/styles/<id>/atlas/game.atlas for a style. Runs at
// startup (loadAssets) and again when the player is on the title screen with another style chosen
// (refreshArtStyle). The atlases are cooked from art_raw/ by tools/atlas (art_raw/atlas/game.atlasproj); the game
// ships only them, never the raw PNGs. A style whose atlas is missing falls back to the original art. On failure
// the previous atlas and loadedArtStyle_ stay as they were.
bool cGame::f_LoadSpriteAtlas(int l_iStyle) {
    if (l_iStyle < 0 || l_iStyle >= (int)m_oSprites.m_vArtStyles.size()) l_iStyle = 0;
    if (f_LoadPrebuiltSpriteAtlas(l_iStyle)) return true;
    if (l_iStyle > 0) {
        std::fprintf(stderr, "[assets] art style '%s' has no usable atlas: using the original art\n", m_oSprites.m_vArtStyles[l_iStyle].m_strId.c_str());
        return f_LoadPrebuiltSpriteAtlas(0);
    }
    std::fprintf(stderr, "[assets] %s/atlas/game.atlas is missing or lacks the map sprites: rebuild it with\n"
                         "  atlaspack build art_raw/atlas/game.atlasproj --all-variants\n", m_strDataDir.c_str());
    return false;
}

// The chosen style (Settings) takes effect only while the title screen is up -- nothing from a run
// is on screen then. Called when the title reopens (returnToTitle) and right after the choice was
// made on the title's own Settings page (applyArtStyle). Restarting the game also applies it.
void cGame::f_RefreshArtStyle() {
    if (!m_pRen || !m_oTitle.f_IsOpen()) return;
    const int l_iChosen = m_oUi.f_ChosenArtStyle();
    if (l_iChosen != m_oSprites.m_iLoadedArtStyle) f_LoadSpriteAtlas(l_iChosen);
}

bool cGame::f_LoadAssets(const std::string& l_strAssetDir) {
    f_SetUpNodes();   // the game as a tree of nodes (docs/project/14): their events answered
    f_SetUpMover();   // walking by the player's input (hero_mover.h): its steps answered
    m_strDataDir = l_strAssetDir;
    // Create the renderer: bgfx on every platform (src/game/compat/renderer.h). The host
    // (GameSession) owns the window and frees the renderer.
    m_pRen = new Renderer();
    m_pRen->f_Init(1280, 720);   // size ignored by the bgfx renderer: the host sets the backbuffer size
    // The resource cache (docs/engine/12_RESOURCE_MANAGER.md). Any ".../atlas/game.atlas" a clip or effect names -- the
    // original art's or a style's -- is the sprite atlas loaded now (provideSpriteAtlas), so they follow the art style.
    m_upRes = std::make_unique<toms::res::cResourceManager>(m_pRen);
    // Every file the game needs by key (assets/media/resources.json); a key or a path under assets/media is how code
    // asks for one (res_->get<T>). A missing one is said on screen.
    m_upRes->f_SetRoot(l_strAssetDir);
    m_upRes->f_SetOnMissing([this](const std::string& l_strName, const std::string& l_strPath, const std::string& l_strError) { f_ResourceMissing(l_strName, l_strPath, l_strError); });
    m_upRes->f_LoadManifest("resources.json");
    toms::f_RegisterBuiltinRenderObjects(m_oRenderFactory);   // sprite, clip, particle, text, group (the floor's looks)
    m_upRes->f_SetPathMapper([](const std::string& l_strPath) {
        const size_t l_nSlash = l_strPath.find_last_of("/\\");
        const std::string l_strName = l_strPath.substr(l_nSlash == std::string::npos ? 0 : l_nSlash + 1);
        const std::string l_strParent = l_nSlash == std::string::npos ? std::string() : l_strPath.substr(0, l_nSlash);
        if (l_strName == "game.atlas" && l_strParent.size() >= 5 && l_strParent.compare(l_strParent.size() - 5, 5, "atlas") == 0)
            return std::string(toms::res::cResourceManager::m_pszSpriteAtlas);
        return l_strPath;
    });
    // Art styles (Settings > art style; art_styles.h): start with the one settings.json names.
    m_oSprites.m_vArtStyles = toms::f_ArtStylesFromJson(f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszStylesIndex)));
    if (!f_LoadSpriteAtlas(toms::f_ArtStyleIndex(m_oSprites.m_vArtStyles,
            toms::f_LoadGameSettings(toms::f_SettingsPath()).m_strArtStyle)))
        return false;
    // (Text is RmlUi's: see assets/media/fonts/NotoSansCJKtc-TOMS.otf and tools/make_ui_font.py.)
    // The manifest's "preload" entries (the map's clips and their atlases), now that the sprite atlas is provided.
    if (const int l_iFailed = m_upRes->f_Preload()) std::fprintf(stderr, "[res] %d preloaded resource(s) missing\n", l_iFailed);

    // S1: character-level 佔格 table (docs/design/ART_AND_ABILITY_DESIGN.md F8). An absent file leaves
    // every entity at 1x1, i.e. exactly the pre-S1 behavior -- the table is purely additive.
    {
        nlohmann::json l_jFpj = f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataFootprints));
        if (l_jFpj.is_object()) {
            int l_iN = 0;
            for (auto l_oIt = l_jFpj.begin(); l_oIt != l_jFpj.end(); ++l_oIt) {
                if (l_oIt.key().empty() || l_oIt.key()[0] == '_') continue;   // "_comment"
                m_oData.m_mapTypeFootprints[l_oIt.key()] = toms::f_FootprintSpecFromJson(l_oIt.value(), l_oIt.key());
                if (m_oData.m_mapTypeFootprints[l_oIt.key()].m_oFp.f_Big()) ++l_iN;
            }
            fprintf(stderr, "[assets] footprints.json: %d type(s) bigger than 1x1\n", l_iN);
        }
    }
    // walking a floor in 3D (data/stage3d.json, docs/gameplay/24)
    m_oData.m_jStage3D = f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataStage3d));
    m_oData.m_jKeyMap = f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataKeymap));   // which keys do what (data/keymap.json)
    m_oCast.f_Load(f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataActors3d)), [this](const std::string& l_strPath) { return m_upRes->f_Resolve(l_strPath); });   // the 3D fighters (docs/engine/29 §4)
    m_oTown.f_Load(f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataTown)), f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataTownPeople)), [this](const std::string& l_strPath) { return toms::f_VfsExists(m_upRes->f_Resolve(l_strPath)); });   // the 3D town (docs/gameplay/39)
    m_oTown.f_SetPlaceOpen([this](const std::string& l_strAct) { return l_strAct != toms::ui::g_pszMainSmith || m_oStory.f_SmithOpen(); });
    m_oTown.f_SetOnEnter([this](const std::string& l_strAct) { m_oUi.f_UiEvent(l_strAct, 0); });
    m_oTown.f_SetRecord([this](const std::string& l_strPlace) { const auto l_itP = m_oData.m_mapHubDefs.find(l_strPlace); return l_itP == m_oData.m_mapHubDefs.end() ? std::string() : l_itP->second.m_strUnlockFlag; },
                        [this](const std::string& l_strFlag) { return m_oRun.f_Flag(l_strFlag); });   // who is home from the tower (docs/gameplay/40)
    m_oTown.f_SetOnTalk([this](const std::string& l_strPlace, const std::string& l_strId) {
        const std::string l_strMet = toms::cRescueBook::f_MetFlag(l_strId);
        if (!m_oRun.f_Flag(l_strMet)) { m_oRun.f_SetFlag(l_strMet); m_oBus.f_Publish(toms::sProgressChanged{}); }
        m_oStory.f_ActivateHubLocation(l_strPlace, [this, l_strId](nlohmann::json& l_jTalk) { m_oTown.f_Dress(l_jTalk, l_strId); });   // (their gift or request first)
    });
    m_oTown.f_SetItems([this](const std::string& l_strItem) { return (int)std::count(m_oPl.m_vInv.begin(), m_oPl.m_vInv.end(), l_strItem); }, [this](const std::string& l_strItem) { return m_oItems.f_Name(l_strItem, m_oLocale); });
    m_oWalkView.f_SetModelFiles([this](const std::string& l_strPath) { return m_upRes->f_Resolve(l_strPath); });
    m_oWalkView.f_LoadStage3DView();    // its values the walking scene reads every frame, read once
    f_SetUpGameplayDebug();   // its "fog" and "firstPerson" cameras: System > Debug: gameplay's defaults (docs/gameplay/28, 29)
    m_oFloorRules.f_LoadBehaviors();     // data/monster_behaviors.json: monsters that move on the floor (docs/gameplay/31)
    m_oFloorRules.f_LoadChests();        // data/chests.json: the locked chests a boss's defeat reveals (Q32)
    f_SetUpAutoPanel();   // the Auto-play panel (F7): data/autoplay.json's settings, the chests as targets (docs/gameplay/34 §3.5)
    m_oData.m_jDebug = f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataDebug));   // which debug tools are on (docs/engine/26 §4.5)
    // the battle scene's tuning (data/battle.json): bar speed and the wait after a tap
    {
        nlohmann::json l_jBj = f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataBattle));
        if (l_jBj.is_object()) {
            m_oTuning.m_fBarSlowScale = std::max(0.0f, l_jBj.value(toms::field::g_pszBarSlowSpeedScale, 1.0f));
            m_oTuning.m_fBarFastScale = std::max(0.05f, l_jBj.value(toms::field::g_pszBarFastSpeedScale, 1.0f));
            m_oTuning.m_iBarCooldownMs = std::max(0, l_jBj.value(toms::field::g_pszBarCooldownMs, (int)sCombatState::m_iBarCooldownMs));
            m_oCombat.m_oRules = toms::f_CombatRulesFromJson(l_jBj, m_oCombat.m_oRules);   // attack_pause_ms, attack_holds_foe_fire, combo_holds_monsters
            m_oTuning.m_iHitNumberDelayMs = std::max(0, l_jBj.value(toms::field::g_pszHitNumberDelayMs, m_oTuning.m_iHitNumberDelayMs));
            m_oTuning.m_jBattleJson = l_jBj;
            m_oBattleSys.f_SetUpAttackMoment(l_jBj);   // a monster attack's beat: its rules (docs/gameplay/27 §2)
            m_oTuning.m_oPaceSettings = toms::f_PaceFromJson(l_jBj);     // docs/gameplay/13 §6.3
            m_oTuning.m_oFeel = toms::f_FeelFromJson(l_jBj);             // docs/gameplay/15 §3.8
            if (l_jBj.contains(toms::field::g_pszBattleSpeeds) && l_jBj[toms::field::g_pszBattleSpeeds].is_array()) {
                m_oTuning.m_vBattleSpeeds.clear();
                for (const auto& l_jS : l_jBj[toms::field::g_pszBattleSpeeds]) if (l_jS.is_number() && l_jS.get<float>() > 0.0f) m_oTuning.m_vBattleSpeeds.push_back(l_jS.get<float>());
                std::sort(m_oTuning.m_vBattleSpeeds.begin(), m_oTuning.m_vBattleSpeeds.end());
            }
            m_oCellRules = toms::f_CellRulesFromJson(l_jBj);
            m_oTuning.m_oMonsterMp = toms::f_MonsterMpFromJson(l_jBj);   // a monster's MP (its special attacks cost it)
            m_oRun.f_SetBaseSuperMax(l_jBj.value(toms::field::g_pszSuperPoints, toms::cRunStoryState::m_iDefaultSuperMax));   // the ultimate's points
            m_oTuning.m_oTutorial = toms::f_TutorialFromJson(l_jBj);     // the new game's trial fight (docs/gameplay/19 B6)
            m_oStory.f_LoadTowerRules();                                // data/tower_run.json, the stamina file (docs/gameplay/27 §3)
            m_oTouchSettings = toms::f_TouchPlayFromJson(l_jBj);   // the plays' numbers (docs/gameplay/16 §3)
            m_oTuning.m_jFeelFx = l_jBj.value(toms::field::g_pszFeelFx, nlohmann::json::object());   // the attack feel (docs/gameplay/20)
            m_oTuning.m_jBodyScale = l_jBj.value(toms::field::g_pszBodyScale, nlohmann::json::object());   // a monster's body type -> its size
            m_oTuning.m_jOnFoeDeath = l_jBj.value(toms::field::g_pszOnFoeDeath, nlohmann::json::object());   // what its effects do when a monster falls
            m_oTuning.m_oGrade = toms::f_GradeFromJson(l_jBj);           // §3.6
            m_oTuning.m_oGuard = toms::f_GuardFromJson(l_jBj);           // §3.2
            m_oTuning.m_bComboRunsThroughAttacks = l_jBj.value(toms::field::g_pszComboRunsThroughAttacks, true);
            m_oTuning.m_oBreakSettings = toms::f_BreakFromJson(l_jBj);   // §6.4
            fprintf(stderr, "[assets] battle.json: bars start x%.2f, top speed x%.2f, %d ms after a tap\n", m_oTuning.m_fBarSlowScale,
                    m_oTuning.m_fBarFastScale, m_oTuning.m_iBarCooldownMs);
        }
    }
    m_oTuning.m_oWeaponPlay = toms::f_LoadWeaponPlay(m_oArt.f_PathOf(toms::key::g_pszDataWeaponPlay));   // docs/gameplay/07_GAMEPLAY_PLAN.md §5.6
    {   // the smith's upgrades and the EXP cap (docs/gameplay/30)
        namespace f = toms::field;
        m_oData.m_oUpgrade = toms::f_UpgradeRulesFromJson(f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataWeaponUpgrade)), f::g_pszGoldPerLevel, f::g_pszKeepExtraExp,
                                                  f::g_pszFamilies, f::g_pszWeapons, f::g_pszCommon, f::g_pszRare, f::g_pszNeeds);
    }
    m_oTuning.m_oCircleSymbols = toms::f_LoadCircleSymbols(m_oArt.f_PathOf(toms::key::g_pszDataCircleSymbols));
    m_oTuning.m_vTrialWeapons.clear();   // the weapon trial's list (data/weapon_trial.json; the owner, 2026-11-27: from a file, not hard code)
    for (const auto& l_jW : toms::f_ReadJsonFileSafe(m_oArt.f_PathOf(toms::key::g_pszDataWeaponTrial)).value(toms::field::g_pszWeapons, nlohmann::json::array()))
        if (l_jW.is_object() && !l_jW.value(toms::field::g_pszId, std::string()).empty())
            m_oTuning.m_vTrialWeapons.push_back({l_jW[toms::field::g_pszId].get<std::string>(), l_jW.value(toms::field::g_pszLabel, nlohmann::json()),
                                       l_jW.value(toms::field::g_pszAbout, nlohmann::json()), l_jW.value(toms::field::g_pszHowTo, nlohmann::json()),
                                       l_jW.value(toms::field::g_pszOffered, true)});   // offered: false = a store weapon (its how-to only)   // the staff's symbols (22 §5.1)
    m_oTuning.m_oLooks = toms::f_LooksFromJson(f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataLooks)));   // the status map (docs/gameplay/11 §4.2)
    m_oTuning.m_oMoves = toms::f_MovesFromJson(f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataMoves)));   // the monsters' moves (docs/gameplay/13 §6.1)
    m_oSpecialMoves = toms::f_SpecialMovesFromJson(f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataSpecialMoves)));   // moves and special guards (docs/gameplay/16 §6)
    {   // the magic (docs/gameplay/33): its spells' shows join the special moves, the monsters' spells their moves
        m_oTuning.m_oMagic.f_Load(toms::f_ReadJsonFileSafe(m_oArt.f_PathOf(toms::key::g_pszDataMagic)));
        for (const auto& [l_strId, l_oM] : toms::f_MovesFromJson(m_oTuning.m_oMagic.f_FoeMoves()).m_mapMoves) m_oTuning.m_oMoves.m_mapMoves[l_strId] = l_oM;
        for (const auto& [l_strId, l_oS] : toms::f_SpecialMovesFromJson(m_oTuning.m_oMagic.f_Shows()).m_mapSkills) m_oSpecialMoves.m_mapSkills[l_strId] = l_oS;
        fprintf(stderr, "[assets] magic.json: %d element(s)\n", (int)m_oTuning.m_oMagic.f_Elements().size());
    }
    m_oMiniGames = toms::f_LoadMiniGames(m_oArt.f_PathOf(toms::key::g_pszDataMinigames));      // docs/gameplay/07 phase 6
    {   // the published version: no file until the first web publish (tools\bump_version.ps1)
        const std::string l_strVersionPath = m_oArt.f_PathOf(toms::key::g_pszDataVersion);
        if (toms::f_VfsExists(l_strVersionPath)) m_strVersionLabel = toms::f_VersionLabel(f_ReadJsonFile(l_strVersionPath));
    }
    m_oData.m_jCharacterFit = f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataCharacterFit));      // character clips' nudges (docs/engine/05)
    fprintf(stderr, "[assets] weapon_play.json: %d weapon(s)\n", (int)m_oTuning.m_oWeaponPlay.m_mapWeapons.size());
    // load enemy templates
    nlohmann::json l_jEj = f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataEnemies));
    for (auto& [l_strK,l_jV] : l_jEj.items()) m_oData.m_mapEnemyTpl[l_strK] = l_jV;
    // data/items.json: every item in the game, one record each ("_comment" and other "_" keys are notes).
    // Its weapons, armor and talents are also the Equipment System's content (equipment_system.h).
    nlohmann::json l_jIj = f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataItems));
    for (auto& [l_strK,l_jV] : l_jIj.items()) {
        if (l_strK.empty() || l_strK[0] == '_' || !l_jV.is_object()) continue;
        m_oItems.f_Set(l_strK, l_jV);
        if (m_oProgress.f_IsGearType(l_jV.value(toms::field::g_pszType, std::string()))) {
            toms::sEquipmentDefinition l_oD = toms::f_EquipmentFromJson(l_jV);
            l_oD.m_strId = l_strK;
            m_oData.m_mapEquipmentDefs[l_strK] = l_oD;
        }
    }
    // data/story/counters.json: the story counters' state words, shown on the Status tab once a
    // counter reaches its displayAt (the run state keeps the numbers).
    {
        nlohmann::json l_jCj = f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataStoryCounters));
        if (l_jCj.is_object())
            for (auto& [l_strK, l_jV] : l_jCj.items())
                if (!l_strK.empty() && l_strK[0] != '_' && l_jV.is_object() && l_jV.contains(toms::field::g_pszLabel)) m_oData.m_mapCounterLabels[l_strK] = l_jV[toms::field::g_pszLabel];
    }
    m_oUi.f_LoadEventDefs();
    m_oStory.f_LoadNpcs();   // NPC files and event variables (docs/gameplay/event_editor/08_NPC_DIALOGUE.md)
    // data/store.json: which of those items the store sells, and how prices grow
    m_oUi.f_LoadStore();
    // data/stats.json: the player's attributes and the level-up numbers (docs/gameplay/03_PLAYER_MENU.md section 3).
    {
        nlohmann::json l_jSj = f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataStats));
        if (l_jSj.contains(toms::field::g_pszAttributes) && l_jSj[toms::field::g_pszAttributes].is_array())
            for (const auto& l_jA : l_jSj[toms::field::g_pszAttributes]) {
                sAttrDef l_oD;
                l_oD.m_strId = l_jA.value(toms::field::g_pszId, std::string());
                if (l_oD.m_strId.empty()) continue;
                l_oD.m_strShortName = l_jA.value(toms::field::g_pszShort, l_oD.m_strId);
                l_oD.m_strNameKey = l_jA.value(toms::field::g_pszName, l_oD.m_strId);
                l_oD.m_strDescKey = l_jA.value(toms::field::g_pszDesc, std::string());
                l_oD.m_iBase = l_jA.value(toms::field::g_pszBase, 5);
                l_oD.m_iPerLevel = l_jA.value(toms::field::g_pszPerLevel, 1);
                if (l_jA.contains(toms::field::g_pszEffects) && l_jA[toms::field::g_pszEffects].is_array())
                    for (const auto& l_jE : l_jA[toms::field::g_pszEffects])
                        if (l_jE.is_object() && l_jE.contains(toms::field::g_pszStat)) l_oD.m_vEffects.push_back({l_jE.value(toms::field::g_pszStat, std::string()), l_jE.value(toms::field::g_pszPer, 0.0f)});
                m_oStats.f_Defs().push_back(l_oD);
            }
        if (l_jSj.contains(toms::field::g_pszLevelUp) && l_jSj[toms::field::g_pszLevelUp].is_object()) {
            const auto& l_jL = l_jSj[toms::field::g_pszLevelUp];
            m_oStats.f_LevelUp().m_iExpPerLevel = std::max(1, l_jL.value(toms::field::g_pszExpPerLevel, m_oStats.f_LevelUp().m_iExpPerLevel));
            m_oStats.f_LevelUp().m_iAtk = l_jL.value(toms::field::g_pszAtk, m_oStats.f_LevelUp().m_iAtk);
            m_oStats.f_LevelUp().m_iDef = l_jL.value(toms::field::g_pszDef, m_oStats.f_LevelUp().m_iDef);
            m_oStats.f_LevelUp().m_iMaxhp = l_jL.value(toms::field::g_pszMaxhp, m_oStats.f_LevelUp().m_iMaxhp);
            m_oStats.f_LevelUp().m_iFreePoints = l_jL.value(toms::field::g_pszFreePoints, m_oStats.f_LevelUp().m_iFreePoints);
            m_oStats.f_LevelUp().m_iMaxLevel = std::max(1, l_jL.value(toms::field::g_pszMaxLevel, m_oStats.f_LevelUp().m_iMaxLevel));
            if (l_jL.contains(toms::field::g_pszPoints) && l_jL[toms::field::g_pszPoints].is_array())
                for (const auto& l_jR : l_jL[toms::field::g_pszPoints])
                    if (l_jR.is_object()) m_oStats.f_LevelUp().m_vPoints.push_back({std::max(2, l_jR.value(toms::field::g_pszFrom, 2)), l_jR.value(toms::field::g_pszPoints, 0)});
            if (l_jL.contains(toms::field::g_pszTable) && l_jL[toms::field::g_pszTable].is_array())   // the level table (docs/gameplay/34 §2)
                for (const auto& l_jR : l_jL[toms::field::g_pszTable])
                    if (l_jR.is_object()) m_oStats.f_LevelUp().m_vTable.push_back({l_jR.value(toms::field::g_pszNext, 0), l_jR.value(toms::field::g_pszAtk, 0),
                                                                                   l_jR.value(toms::field::g_pszDef, 0), l_jR.value(toms::field::g_pszMaxhp, 0)});
        }
    }
    // Milestone 8: load the Mission System's content (schema/logic built in Milestone 4 --
    // mission_system.h -- but missionDefs_ stayed empty until this content-authoring pass).
    {
        nlohmann::json l_jMj = f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataMissions));
        for (auto& [l_strK, l_jV] : l_jMj.items()) m_oData.m_mapMissionDefs[l_strK] = toms::f_MissionDefinitionFromJson(l_jV);
    }
    // S4: the skill tree's content (data/skills.json) -- same "load once at boot" shape as
    // equipment/missions above.
    m_oData.m_mapSkillDefs = toms::f_LoadSkillDefs(m_oArt.f_PathOf(toms::key::g_pszDataSkills));
    // S5: the forge's content (data/forge.json) -- same "load once at boot" shape as skillDefs_.
    m_oData.m_mapForgeDefs = toms::f_LoadForgeRecipes(m_oArt.f_PathOf(toms::key::g_pszDataForge));
    // S6: the village hub's content (data/hub.json) -- same "load once at boot" shape as skillDefs_/
    // forgeDefs_ above.
    m_oData.m_mapHubDefs = toms::f_LoadHubLocations(m_oArt.f_PathOf(toms::key::g_pszDataHub));
    // S7 (equipment actives, first slice): same "load once at boot" shape as skillDefs_/forgeDefs_/
    // hubDefs_ above.
    m_oData.m_mapActiveDefs = toms::f_LoadActiveDefinitions(m_oArt.f_PathOf(toms::key::g_pszDataActives));
    // M7 (first slice): the 15-ending table, same "load once at boot" shape as the above.
    m_oData.m_oEndingsTable = toms::f_LoadEndings(m_oArt.f_PathOf(toms::key::g_pszDataStoryEndings));
    // M8 (first slice): the rebirth config, same "load once at boot" shape as the above.
    m_oData.m_oCyclesConfig = toms::f_LoadCyclesConfig(m_oArt.f_PathOf(toms::key::g_pszDataStoryCycles));
    // init player
    const toms::sStartStats l_oStart = m_oStats.f_Start({toms::g_iStartAtk, toms::g_iStartDef, toms::g_iStartHp});
    m_oPl.m_iMaxhp = l_oStart.m_iMaxhp; m_oPl.m_iHp = l_oStart.m_iMaxhp; m_oPl.m_iAtk = l_oStart.m_iAtk; m_oPl.m_iDef = l_oStart.m_iDef; m_oPl.m_iGold = 0; m_oPl.m_iExp = 0; m_oPl.m_iLv = 1; m_oPl.m_iMp = -1;
    m_oPl.m_vInv = {toms::field::g_pszPotionRed, toms::field::g_pszPotionBlue, toms::field::g_pszExpUp};
    m_oStory.f_ResetAttrs();

    // S3.5: the 70-floor tower (data/story/floors/*.json) as the run's progression source. Loaded
    // once here; empty when the data is absent, and every use is guarded, so such a checkout plays
    // the eleven hand-authored stages exactly as before.
    m_oFloors = toms::cFloorTable::f_LoadFromDirectory(m_oArt.f_PathOf(toms::key::g_pszFolderFloors));
    m_oFloorRules.f_LoadStairLocks();   // Q7: the stairs the floors lock behind events (needs the event pools, loaded above)
    if (m_oFloors.f_Empty()) {
        fprintf(stderr, "[assets] floor table: absent -- playing the hand-authored stages only\n");
    } else {
        fprintf(stderr, "[assets] floor table: %d floors across %d acts (first %s, last %s)\n",
                m_oFloors.size(), m_oFloors.f_At(m_oFloors.size()).m_iActIndex,
                m_oFloors.f_At(1).m_strId.c_str(), m_oFloors.f_At(m_oFloors.size()).m_strId.c_str());
    }

    // ---- Title phase boot ----
    // Persisted preferences (language, slot count) + the string table, then show the title.
    // modalActive() includes the title, so the world the host loads next sits inert behind it
    // until the player chooses New Game or Continue. data/text.json is under data/, which the
    // TTF codepoint collector above already globs, so its glyphs are in the atlas before this
    // runs -- on both desktop and web, since the atlas is now built the same way on both.
    {
        toms::f_EnsureSaveDir(toms::f_DefaultSaveDir());
        bool l_bHaveSettings = false;
        m_oSettings = toms::f_LoadGameSettings(toms::f_SettingsPath(), &l_bHaveSettings);
        m_oGameplayDebug.f_LoadSaved();   // System > Debug: gameplay's, saved (docs/gameplay/29 §2)
        m_oLocale.f_LoadFromFile(m_oArt.f_PathOf(toms::key::g_pszDataText));
        // TOMS_LANGUAGE (the test runners: "en") picks the language without saving it; a saved language that is not
        // offered (text.json "offered") plays in English
        const char* l_pszForced = std::getenv("TOMS_LANGUAGE");
        if (!m_oLocale.f_SetLanguage(l_pszForced && *l_pszForced ? std::string(l_pszForced) : m_oSettings.m_strLanguage)) m_oLocale.f_SetLanguage("en");
        if (!(l_pszForced && *l_pszForced)) m_oSettings.m_strLanguage = m_oLocale.f_LanguageCode();
        m_oTitle.f_SetSlotCount(m_oSettings.m_iSlotCount);
        m_oTitle.f_SetLanguageCount(m_oLocale.f_LanguageCount());
        m_oTitle.f_SetLanguageIndex(m_oLocale.f_LanguageIndex());
        m_oTitle.f_SetStyleCount((int)m_oSprites.m_vArtStyles.size());
        m_oTitle.f_SetStyleIndex(m_oUi.f_ChosenArtStyle());
        m_oTitle.f_SetGraphicsRows(toms::gfx::g_iCount);   // Settings > Graphics (docs/engine/27)
        m_oTitle.f_Open();
        m_oUi.f_RefreshSlots();
        if (!l_bHaveSettings) m_oUi.f_ApplyLanguage();   // write defaults once, so the file exists
    }
    // init SFX subsystem (no-op if no audio device/context; headless-safe).
    m_oAudio.f_Init([this](const std::string& l_strKey) { return m_oArt.f_PathOf(l_strKey.c_str()); });
    f_WireMissionEvents(); // Milestone 4: subscribe mission-progress handlers once per session
    m_oStory.f_RollDailyMissions(); // Milestone 5: daily-mission reset check, once per session start
    return true;
}

void cGame::f_ResourceMissing(const std::string& l_strName, const std::string& l_strPath, const std::string& l_strError) {
    if (m_pDownloads && !m_pDownloads->f_Allow(l_strPath)) return;   // the web: on its way, not missing (read again when it is here)
    std::fprintf(stderr, "[res] missing: %s (%s): %s\n", l_strName.c_str(), l_strPath.c_str(), l_strError.c_str());
    std::string l_strMsg = m_oLocale.f_Tr(toms::RES_TEXT::g_pszMissing);
    l_strMsg = l_strMsg == toms::RES_TEXT::g_pszMissing || l_strMsg.empty() ? "Missing file: " + l_strName : toms::f_FillText(l_strMsg, {{toms::field::g_pszFile, l_strName}});
    if (std::find(m_vResourceMessages.begin(), m_vResourceMessages.end(), l_strMsg) == m_vResourceMessages.end()) m_vResourceMessages.push_back(l_strMsg);
}

void cGame::f_MigrateStatusKeys() {
    for (const sEntity& l_oE : m_oSt.m_vEntities) {
        const std::string l_strNow = toms::f_EntityStatusKey(m_oSt.m_strId, l_oE.m_iX, l_oE.m_iY, l_oE.m_strUid);
        if (m_mapEntityStatus.count(l_strNow)) continue;
        // the keys this object may have been saved under: its position, by the floor id or by the stage file's name
        for (const std::string& l_strOld : {toms::f_EntityStatusKey(m_oSt.m_strId, l_oE.m_iX, l_oE.m_iY), toms::f_EntityStatusKey(m_strCurStage, l_oE.m_iX, l_oE.m_iY)}) {
            if (l_strOld == l_strNow) continue;
            auto l_itIt = m_mapEntityStatus.find(l_strOld);
            if (l_itIt == m_mapEntityStatus.end()) continue;
            m_mapEntityStatus[l_strNow] = l_itIt->second;
            m_mapEntityStatus.erase(l_itIt);
            break;
        }
    }
}

void cGame::f_LoadStage(const std::string& l_strId, eStageArrival l_eArrival) {
    f_LoadStageNow(l_strId, l_eArrival);
    // The web (docs/engine/26 §4.2): every floor change checks the floor's files, "讀取資料中…請稍候", and downloads
    // what is missing before the floor shows.
    m_oFileGate.f_GateOn(m_oFileGate.f_FloorParts(m_oSt), false);
}

std::string cGame::f_StagePathFor(const std::string& l_strId) const {
    if (m_oDungeon.f_Has(l_strId)) return f_DungeonStageFile(l_strId);   // the dungeon tower's floors are made, not shipped (docs/gameplay/38)
    // Resolve the stage JSON. Data ids in connect.up/down use "stage_02" (underscore)
    // while the shipped files are named "stage02.json" (no underscore) — and the
    // initial load uses "stage01". Normalize so both forms resolve instead of
    // opening a non-existent path (which makes ifstream fail -> parse throw -> crash
    // when the player steps on stairs / a warp tile).
    std::string l_strPath = m_oArt.f_PathFor(toms::pattern::g_pszStage, l_strId);
    if (!toms::f_VfsExists(l_strPath)) {
        std::string l_strNoUs = l_strId;
        l_strNoUs.erase(std::remove(l_strNoUs.begin(), l_strNoUs.end(), '_'), l_strNoUs.end());
        std::string l_strAlt = m_oArt.f_PathFor(toms::pattern::g_pszStage, l_strNoUs);
        if (toms::f_VfsExists(l_strAlt)) l_strPath = l_strAlt;
    }
    // a stage file by its path (tests: toms_game --stage=tests/stage/objects.stage.json)
    if (l_strId.size() > 5 && l_strId.compare(l_strId.size() - 5, 5, ".json") == 0 && toms::f_VfsExists(l_strId)) l_strPath = l_strId;
    // S3.5 (a): a floor id the tower knows (F01..F70) resolves through the floor table instead of
    // the bare data/stages/ path -- a normal floor to its generated grid, a boss floor to the
    // hand-authored map the spec names (section 3.2). Ids that are not floors (the eleven
    // hand-authored stages, e.g. when the floor data is absent) keep the old behaviour below.
    const bool l_bIsFloor = m_oFloors.f_Find(l_strId) != nullptr;
    if (l_bIsFloor) {
        std::string l_strRel = m_oFloors.f_MapRelPath(l_strId);
        std::string l_strCandidate = m_oArt.f_PathOf(toms::key::g_pszFolderAssets) + "/" + l_strRel;   // rel is under assets/
        if (toms::f_VfsExists(l_strCandidate)) l_strPath = l_strCandidate;
    }
    if (!l_bIsFloor) {
        // S2 fallback: generated floors also live in data/story/floors/<id>.stage.json (the file
        // layout docs/story/STORY_DATA_SCHEMA.md section 1.2 asks for); tried last so the hand-authored
        // data/stages/*.json files always win.
        if (!toms::f_VfsExists(l_strPath)) {
            std::string l_strFloorPath = m_oArt.f_PathFor(toms::pattern::g_pszFloorStage, l_strId);
            if (toms::f_VfsExists(l_strFloorPath)) l_strPath = l_strFloorPath;
        }
    }
    return l_strPath;
}

void cGame::f_LoadStageNow(const std::string& l_strId, eStageArrival l_eArrival) {
    const std::string l_strFromStage = m_oSt.m_strId;   // the floor being left: arriving by stairs lands on the stair back to it
    m_oFloor.f_Clear();   // the objects of the floor being left (a door opening on it stops)
    m_oBus.f_Publish(toms::sFloorLeft{l_strFromStage});   // what belonged to the old floor ends (a click-to-move route)
    m_strCurStage = l_strId;
    const std::string l_strPath = f_StagePathFor(l_strId);
    const toms::sFloorInfo* l_pFloor = m_oFloors.f_Find(l_strId);
    const bool l_bIsFloor = (l_pFloor != nullptr);
    m_oSt = f_ParseStage(l_strPath, m_oLocale);
    m_oTravel.m_strCurFloorId = l_bIsFloor ? l_strId : std::string();
    if (l_pFloor) {
        // The floor -- not the map file -- is the unit the run counts and names. A boss floor's map
        // is hand-authored and carries the act's own index/name (stage01 has index 1), so without
        // this the HUD would show the wrong floor number on every boss stage.
        m_oSt.m_strId = l_pFloor->m_strId;
        m_oSt.m_iIndex = l_pFloor->m_iSeq;                       // 1..70 -> the HUD's "n/totalStages"
        std::string l_strResolved = l_pFloor->m_strNameKey;
        if (l_strResolved.rfind(toms::key_prefix::g_pszStory, 0) == 0) {
            std::string l_strTr = m_oLocale.f_Tr(l_strResolved);
            if (!l_strTr.empty() && l_strTr != l_strResolved) l_strResolved = l_strTr;   // missing key -> keep the map's name
            else l_strResolved = m_oSt.m_strName;
        }
        if (!l_strResolved.empty()) m_oSt.m_strName = l_strResolved;
        // Progression lives here (S3.5 a): the specs' nextFloor chain, translated into the two
        // fields the existing stair logic already reads. The generated grids place the goal on 'U'
        // (far from the entrance) and the way back on 'D' (beside it), which is exactly this.
        m_oSt.m_strUp = l_pFloor->m_strNextFloor;
        m_oSt.m_strDown = m_oFloors.f_Prev(l_pFloor->m_strId);
        // S3.5 (c)/(e): the floor's story keys, and the act whose palette this floor renders in.
        m_oTravel.m_strStoryIntroKey = l_pFloor->m_strIntroKey;
        m_oTravel.m_vStoryAmbientKeys = l_pFloor->m_vAmbientKeys;
        m_oTravel.m_iStoryTurns = 0;
        m_oTravel.m_fChapterCardMs = 0.0f;
        if (l_pFloor->m_iIndexInAct == 1 && !l_pFloor->m_strAct.empty()) {   // first floor of an act -> act card
            std::string l_strTitle = m_oLocale.f_Tr(toms::key_prefix::g_pszStory + l_pFloor->m_strActKey + ".title");
            if (l_strTitle.rfind(toms::key_prefix::g_pszStory, 0) != 0) {               // resolved (missing key -> the key)
                m_oTravel.m_strChapterCardTitle = l_strTitle;
                m_oTravel.m_fChapterCardMs = 2600.0f;
            }
        }
        // S4: the chapter's own grants (skills/skillPoints/hub/unlocks). Deliberately NOT gated on
        // indexInAct==1 like the act card above -- a save resumed mid-chapter (Continue landing on,
        // say, F05) would otherwise never receive ch_01's grant at all, since F05 never re-triggers
        // "the first floor of an act". applyChapterGrants' own flag makes this a no-op once already
        // granted, so calling it on every floor of every chapter is correct, just occasionally
        // (once per chapter per run) does real work instead of none.
        if (!l_pFloor->m_strAct.empty()) m_oStory.f_ApplyChapterGrants(l_pFloor->m_strAct);
        m_oStory.f_StartFloorMissions(l_pFloor->m_strId);   // a quest that starts here (the treasure monster's, docs/gameplay/34 §8)
    } else {
        m_oTravel.m_strStoryIntroKey.clear();
        m_oTravel.m_vStoryAmbientKeys.clear();
        m_oTravel.m_iStoryTurns = 0;
        m_oTravel.m_fChapterCardMs = 0.0f;
    }
    // Q7 / 05_FLOOR_LINKS: every stair as a list with its tile and lock. A floor's own `stairs` list wins over the
    // chain; st.up / st.down stay the first stair up / down.
    if (l_pFloor && l_pFloor->m_bHasStairs) {
        m_oSt.m_vStairs = l_pFloor->m_vStairs;
        m_oSt.m_strUp.clear();
        m_oSt.m_strDown.clear();
        for (const toms::sStairLink& l_oS : m_oSt.m_vStairs) {
            std::string& l_strFirst = l_oS.m_bUp ? m_oSt.m_strUp : m_oSt.m_strDown;
            if (l_strFirst.empty()) l_strFirst = l_oS.m_strTo;
        }
    } else {
        m_oSt.m_vStairs = toms::f_DefaultStairLinks(m_oSt.m_strUp, m_oSt.m_strDown);
    }
    toms::f_PlaceStairLinks(m_oSt.m_vStairs, m_oSt.m_vTiles, m_oSt.m_mapLegend);
    for (const toms::sStairLink& l_oS : m_oSt.m_vStairs)   // W38: remembered, so the Events tab can say where a stair is from any floor
        if (l_oS.m_iX >= 0) m_oTravel.m_mapStairSpots[m_oSt.m_strId + ">" + l_oS.m_strTo] = {l_oS.m_iX, l_oS.m_iY};
    for (auto& l_oE : m_oSt.m_vEntities)   // a "stairs_up:F96" tile is a plain stair tile now
        for (const char* l_pszK : {toms::field::g_pszStairsUp, toms::field::g_pszStairsDown})
            if (l_oE.m_strKind.rfind(std::string(l_pszK) + ":", 0) == 0) l_oE.m_strKind = l_pszK;
    // Milestone 7: parseStage() rebuilds every entity fresh from JSON on every call (stairs,
    // Stage Select, etc.), so re-apply any previously-persisted Defeated/Collected status here --
    // otherwise a monster the player already beat or an item they already picked up would come
    // back the next time this floor loads, contradicting the "cleared floors stay cleared"
    // decision. Doors are intentionally not covered (see entityStatus_'s declaration in game.h).
    // A door opened earlier stays open (openDoor): its tile is floor and its toms::key_prefix::g_pszDoor entry no longer blocks.
    f_MigrateStatusKeys();
    for (int l_iY = 0; l_iY < (int)m_oSt.m_vTiles.size(); ++l_iY)
        for (int l_iX = 0; l_iX < (int)m_oSt.m_vTiles[l_iY].size(); ++l_iX) {
            const char l_cC = m_oSt.m_vTiles[l_iY][l_iX];
            if ((l_cC == 'y' || l_cC == 'b' || l_cC == 'r') &&
                toms::f_GetEntityStatus(m_mapEntityStatus, m_oFloorRules.f_StatusKeyAt(l_iX, l_iY)) == toms::eEntityStatus::Opened) {
                m_oSt.m_vTiles[l_iY][l_iX] = '.';
                for (auto& l_oE : m_oSt.m_vEntities) if (l_oE.m_iX == l_iX && l_oE.m_iY == l_iY && l_oE.m_strKind.rfind(toms::key_prefix::g_pszDoor, 0) == 0) l_oE.m_bConsumed = true;
            }
        }
    for (auto& l_oE : m_oSt.m_vEntities) {
        bool l_bIsMonster = l_oE.m_strKind.rfind(toms::key_prefix::g_pszMonster, 0) == 0;
        // an event fired on this tile does not come back (it would fire, and give its items, again); the same
        // event id may sit on other floors, so this goes by the tile, like items
        bool l_bIsItem = l_oE.m_strKind.rfind(toms::key_prefix::g_pszItem, 0) == 0 || l_oE.m_strKind.rfind(toms::key_prefix::g_pszEventTile, 0) == 0;
        const bool l_bIsGate = l_oE.m_strKind.rfind(toms::key_prefix::g_pszGate, 0) == 0;   // a gate opened with its key stays open
        if (!l_bIsMonster && !l_bIsItem && !l_bIsGate) continue;
        toms::eEntityStatus l_eWant = l_bIsMonster ? toms::eEntityStatus::Defeated : l_bIsGate ? toms::eEntityStatus::Opened
                                                                                     : toms::eEntityStatus::Collected;
        toms::eEntityStatus l_eHave = toms::f_GetEntityStatus(m_mapEntityStatus, toms::f_EntityStatusKey(m_oSt.m_strId, l_oE.m_iX, l_oE.m_iY, l_oE.m_strUid));
        if (l_eHave == l_eWant) {
            l_oE.m_bConsumed = true;
            m_oSt.m_vTiles[l_oE.m_iY][l_oE.m_iX] = '.';
        }
    }
    m_oFloorRules.f_PlaceChests();   // this floor's locked chests (data/chests.json): hidden until revealed, gone once opened
    // S1: resolve every entity's 佔格 now that both sources are known: the stage file's own
    // "footprints" entry (a per-floor decision) beats data/footprints.json (the character's tier),
    // which beats 1x1. Done here rather than in parseStage() because parseStage() knows nothing
    // about the type table -- and routed through the shared helper so footprint_test.cpp's data
    // validator resolves exactly the way the game does at runtime.
    int l_iBigCount = 0;
    for (auto& l_oE : m_oSt.m_vEntities) {
        auto l_itIt = m_oData.m_mapTypeFootprints.find(l_oE.m_strKind);
        toms::sFootprintSpec l_oTypeSpec = (l_itIt == m_oData.m_mapTypeFootprints.end()) ? toms::sFootprintSpec{} : l_itIt->second;
        toms::sFootprintSpec l_oSpec = toms::f_ResolveFootprint(
            toms::sFootprintSpec{l_oE.m_oFp, l_oE.m_bRoamer, l_oE.m_strDisplayName}, l_oE.m_bFpExplicit, l_oTypeSpec);
        l_oE.m_oFp = l_oSpec.m_oFp;
        l_oE.m_bRoamer = l_oSpec.m_bRoamer;
        l_oE.m_strDisplayName = l_oSpec.m_strName;
        if (l_oE.m_oFp.f_Big()) ++l_iBigCount;
    }
    if (l_iBigCount)
        fprintf(stderr, "[stage] %s: %d entity(ies) occupy more than 1 grid\n", m_oSt.m_strId.c_str(), l_iBigCount);

    // S1: (re)build the roamer brains for this floor. Always cleared -- the entity vector was just
    // rebuilt from JSON, so a stale index would drive a different monster. Seeds are derived from
    // the stage id + entity index, never from the clock: reloading a floor (stairs up/down, Stage
    // Select) reproduces the same wander, so a chase stays reproducible instead of being noise.
    m_vRoamers.clear();
    for (int l_iI = 0; l_iI < (int)m_oSt.m_vEntities.size(); ++l_iI) {
        const sEntity& l_oE = m_oSt.m_vEntities[l_iI];
        if (!l_oE.m_bRoamer || l_oE.m_bConsumed) continue;
        uint32_t l_uH = 2166136261u;   // FNV-1a over the stage id
        for (char l_cCh : m_oSt.m_strId) { l_uH ^= (unsigned char)l_cCh; l_uH *= 16777619u; }
        m_vRoamers.emplace_back(l_iI, toms::cRoamer(l_oE.m_iX, l_oE.m_iY, l_oE.m_oFp, l_uH ^ (uint32_t)(l_iI * 2654435761u)));
        fprintf(stderr, "[stage] roamer '%s' (%dx%d) at (%d,%d) on %s\n",
                l_oE.m_strId.c_str(), l_oE.m_oFp.m_iW, l_oE.m_oFp.m_iH, l_oE.m_iX, l_oE.m_iY, m_oSt.m_strId.c_str());
    }
    m_oFloorRules.f_StartBehaviors();   // the monsters that move by a behaviour (docs/gameplay/31): their brains, from where they stand
    // Milestone 3: entering a floor for the first time advances the main-story beat — this is
    // exactly what connect.up already does today (docs/design/GAME_DESIGN_DOCUMENT.md §5's 1:1 floor<->beat
    // mapping); now it's also written into persisted story state instead of being purely
    // implicit in "which floor am I standing on."
    if (m_oSt.m_iDungeon == 0) toms::f_AdvanceStoryBeat(m_oMeta, m_oSt.m_iIndex);
    // Milestone 5: reaching a floor unlocks it as a Stage Select entry (architecture-doc §10 /
    // §5.2's stageCleared) -- every floor the player has ever reached becomes individually
    // re-selectable from the hub. Uses st.id (the parsed, canonical id) rather than the raw
    // `id` argument, since the two can differ by underscore normalization above.
    if (!m_oSt.m_bTest && m_oSt.m_iDungeon == 0 && std::find(m_oMeta.m_vUnlockedStages.begin(), m_oMeta.m_vUnlockedStages.end(), m_oSt.m_strId) == m_oMeta.m_vUnlockedStages.end())
        m_oMeta.m_vUnlockedStages.push_back(m_oSt.m_strId);
    // derive total stage count: the 70-floor tower when its data is present (S3.5 b, so the HUD
    // counter is honest), else the historical max index over data/stages/.
    if (m_oUi.f_FloorMode()) {
        m_iTotalStages = m_oFloors.size();
    } else {
    m_iTotalStages = 1;
    std::string l_strDir = m_oArt.f_PathOf(toms::key::g_pszFolderStages) + "/";
    {
        for (const std::string& l_strName : toms::f_VfsListDir(l_strDir)) {
            try {
                nlohmann::json l_jJ = f_ReadJsonFile(l_strDir + l_strName);
                int l_iIdx = l_jJ.value(toms::field::g_pszIndex, 0);
                if (l_iIdx > m_iTotalStages) m_iTotalStages = l_iIdx;
            } catch (...) {}
        }
    }
    }
    // store unlock: when entering the configured unlock stage for the first time,
    // mark the shop as unlocked and pop a one-time "shop unlocked!" dialog.
    if (m_oSt.m_iIndex >= m_oShop.m_iStoreUnlockStage && !m_oShop.m_bStoreUnlocked) {
        m_oShop.m_bStoreUnlocked = true;
        m_oShop.m_bStoreUnlockDlg = true;
        m_oMenuState.m_bNewsStore = true;   // a dot on ≡ until the store is opened
    }

    // M9 (stair alignment): arriving via a specific staircase lands exactly on the matching
    // stairs tile -- every floor's stairs_down is now forced to sit where the previous floor's
    // stairs_up landed (see docs/story/STAIR_ALIGNMENT.md), so this is always a real, walkable
    // spot, not a guess. Fresh loads (new game, Stage Select, rebirth, a debug jump) keep the old
    // '@'-or-default behavior -- falling back to whichever stair the floor does have if it has
    // no '@' (true for every floor except F01, the chain's head).
    m_oPl.m_iX = 1; m_oPl.m_iY = (int)m_oSt.m_iHeight - 2;
    const char* l_pszWantKind = (l_eArrival == eStageArrival::FromBelow) ? "stairs_down"
                         : (l_eArrival == eStageArrival::FromAbove) ? "stairs_up" : nullptr;
    bool l_bPlaced = false;
    if (l_eArrival != eStageArrival::Fresh) {   // the stair that leads back to the floor just left (05 section 3.3)
        const int l_iI = toms::f_ArrivalStair(m_oSt.m_vStairs, l_strFromStage, l_eArrival == eStageArrival::FromBelow);
        if (l_iI >= 0) { m_oPl.m_iX = m_oSt.m_vStairs[l_iI].m_iX; m_oPl.m_iY = m_oSt.m_vStairs[l_iI].m_iY; l_bPlaced = true; }
    }
    if (!l_bPlaced && l_pszWantKind) {
        for (auto& l_oE : m_oSt.m_vEntities)
            if (l_oE.m_strKind == l_pszWantKind) { m_oPl.m_iX = l_oE.m_iX; m_oPl.m_iY = l_oE.m_iY; l_bPlaced = true; break; }
    }
    if (!l_bPlaced && m_oSt.m_iStartX >= 0) { m_oPl.m_iX = m_oSt.m_iStartX; m_oPl.m_iY = m_oSt.m_iStartY; l_bPlaced = true; }   // '@' (parseStage)
    if (!l_bPlaced) {
        for (auto& l_oE : m_oSt.m_vEntities)
            if (l_oE.m_strKind == "stairs_down" || l_oE.m_strKind == "stairs_up") { m_oPl.m_iX = l_oE.m_iX; m_oPl.m_iY = l_oE.m_iY; break; }
    }
    m_oFloor.f_Build(*this);   // a class per thing on the floor, with its looks (map_objects.h)
    m_oWalk.m_strWalk3DFloor.clear();  // the 3D camera starts on the hero on the new floor (no pan from the last one)
    f_ArriveOnFloor();
}
