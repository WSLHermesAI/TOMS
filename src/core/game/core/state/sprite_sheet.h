// sprite_sheet.h -- the game's sprites: the layer registry, the prebuilt atlas and its UVs, the sprites' boxes and
// meshes, the art styles (cGame::m_oSprites). One of cGame's state groups (docs/project/14_GAME_NODES.md §8).
#pragma once

#include "atlas_file.h"    // toms::sAtlasFile
#include "sprite_mesh.h"   // toms::sSpriteBox, sSpriteMeshFile
#include "art_styles.h"    // toms::sArtStyle

#include <array>
#include <map>
#include <string>
#include <vector>

namespace toms {

struct sSpriteSheet {
    // sprite layer registry (order matches loadAssets)
    std::vector<std::string> m_vSpriteIds;
    std::map<std::string,int> m_mapIdToLayer;
    int m_iSpriteGridCols = 9;
    // With a prebuilt atlas: every sprite's UVs by layer, and the whole atlas (child sprites,
    // pivots, 9-slices and tags by name). Empty = the runtime grid (spriteGridCols).
    std::vector<std::array<float, 4>> m_vSpriteUVs;
    std::vector<std::array<float, 4>> m_vSpriteTrim;   // x, y, w, h of the kept pixels, as fractions of the original
    sAtlasFile m_oSpriteAtlas;
    std::map<std::string, sSpriteBox> m_mapSpriteBoxes;   // each sprite's visible pixels (fitCharacter)
    sSpriteMeshFile m_oSpriteMeshes;   // its meshes (game.mesh.json beside it, written by the anim tools; docs/engine/16)
    // art styles (assets/media/styles/styles.json); style 0 = the original art
    std::vector<sArtStyle> m_vArtStyles{sArtStyle{}};
    int m_iLoadedArtStyle = 0;                  // the one whose sprites were loaded at startup
    int m_iSpriteAtlasRevision = 0;             // +1 per atlas load (uiSpritesheet changed)
};

}  // namespace toms
