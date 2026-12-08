// game_art.h -- the game's art as one object (docs/project/14 §9): the sprite layers and their quads, each kind's look
// and sprite, the hero's, the NPCs' and the UI's sprites, character clips fitted to a sprite, the fighters' views, and a
// file's path by its key. Made once by the game and handed the sprite sheet, the content tables and the resource cache;
// every system that draws is handed this object.
#pragma once

#include "game_types.h"   // the game's types (everything game.h knew before cGame)

namespace toms {

class cGameArt {
public:
    // The data it works on, owned by the game (or its nodes): handed in once, when the game makes it.
    struct sData {
        toms::sSpriteSheet& m_oSprites;
        std::unique_ptr<toms::res::cResourceManager>& m_upRes;
        toms::sStage3DView& m_oS3;
        toms::sGameContent& m_oData;
        toms::cItemBook& m_oItems;
        toms::sGameSettings& m_oSettings;
    };
    explicit cGameArt(const sData& l_oD)
        : m_oSprites(l_oD.m_oSprites), m_upRes(l_oD.m_upRes), m_oS3(l_oD.m_oS3), m_oData(l_oD.m_oData), m_oItems(l_oD.m_oItems), m_oSettings(l_oD.m_oSettings) {}

    // A character clip played by `sprite`: fitted to its visible pixels (fitCharacter), plus its nudge from
    // assets/data/character_fit.json ({"player_mage": {"hand": [x, y]}}, pixels; none = no nudge).
    toms::anim::sClip f_FitClipToCharacter(const toms::anim::sClip& l_oClip, const std::string& l_strSprite) const;
    // Files by key, never by path (assets/media/resources.json; the keys: res_keys.h, made by tools/make_res_keys.py).
    // pathOf: a key's path, for what reads the file itself (a loader, RmlUi, the sound folder). pathFor: one file of a
    // family ("stage", "stage01"). Both are paths under assets/media's folder, as the resource manager reads them.
    std::string f_PathOf(const char* l_pszKey) const { return m_upRes ? m_upRes->f_Resolve(l_pszKey) : std::string(); }
    std::string f_PathFor(const char* l_pszPattern, const std::string& l_strId) const { return m_upRes ? m_upRes->f_PathFor(l_pszPattern, l_strId) : std::string(); }
    // The player's sprite: the setting's look when the atlas has it, else "player".
    std::string f_PlayerSprite() const {
        return !m_oSettings.m_strPlayerLook.empty() && m_oSprites.m_mapIdToLayer.count(m_oSettings.m_strPlayerLook) ? m_oSettings.m_strPlayerLook : std::string("player");
    }
    sQuad f_SpriteQuad(float l_fX, float l_fY, float l_fW, float l_fH, int l_iLayer, const float l_arrTint[4]);
    void f_SpriteUV(int l_iLayer, float l_arrUv[4]) const;
    int f_SpriteLayer(const std::string& l_strId) const;
    // A sprite id (or "<id>.png") as the .rml files name it: <img data-attr-sprite="..."/>.
    std::string f_UiSprite(std::string l_strId) const;
    void f_ProvideSpriteAtlas();
    // A fighter's view from its look (docs/gameplay/18): 2D clips (fit: fitted to this character; unitsTall: clip units
    // at the box's height; boxSide: the box's shorter side instead), or 3D. Null: the look's files did not load.
    std::unique_ptr<toms::cFighterView> f_MakeFighterView(const toms::sFighterLook& l_oLook, toms::cAnimFighterView::Fit l_fnFit,
                                                       float l_fUnitsTall, bool l_bBoxSide);
    // Objects' looks (docs/gameplay/02_STAGE_EDITOR.md): an object's own "look" over its type's ("look" in enemies.json /
    // items.json / its NPC file), field by field -- read once per floor, when its objects are made (map_objects.cpp).
    // typeSprite: the sprite a type is drawn with (its look, else the old table).
    nlohmann::json f_LookOf(const sEntity& l_oE) const;
    nlohmann::json f_TypeLook(const std::string& l_strKind, const std::string& l_strId) const;
    std::string f_TypeSprite(const std::string& l_strKind, const std::string& l_strId) const;
    std::string f_LookOf(const sStage& l_oSt) const;
    std::string f_NpcSprite(const std::string& l_strNpcId) const;

private:
    toms::sSpriteSheet& m_oSprites;
    std::unique_ptr<toms::res::cResourceManager>& m_upRes;
    toms::sStage3DView& m_oS3;
    toms::sGameContent& m_oData;
    toms::cItemBook& m_oItems;
    toms::sGameSettings& m_oSettings;
};

}  // namespace toms
