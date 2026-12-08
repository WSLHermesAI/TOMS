// previews.h -- the developer previews as one object (docs/project/14 Â§9): toms_game --anim (a clip over the screen,
// fitted to a character, with a held thing, or a crowd of them), --fx (a particle effect) and --mesh-test (a sprite as a
// waving mesh), plus the styling spike. Made once by the game and handed the previews' state, the
// art and the renderer; the game's frame draws it.
#pragma once

#include "game_types.h"   // the game's types (everything game.h knew before cGame)
#include "game_art.h"
#include "battle_system.h"

namespace toms {

class cPreviews {
public:
    // The data it works on, owned by the game (or its nodes): handed in once, when the game makes it.
    struct sData {
        std::unique_ptr<toms::res::cResourceManager>& m_upRes;
        toms::sPreviewState& m_oPreviews;
        toms::cGameArt& m_oArt;
        cIRenderer*& m_pRen;
        toms::cBattleSystem& m_oBattleSys;
        toms::sSpriteSheet& m_oSprites;
        bool& m_bStylingSpikeVisible;
    };
    explicit cPreviews(const sData& l_oD)
        : m_upRes(l_oD.m_upRes), m_oPreviews(l_oD.m_oPreviews), m_oArt(l_oD.m_oArt), m_pRen(l_oD.m_pRen), m_oBattleSys(l_oD.m_oBattleSys), m_oSprites(l_oD.m_oSprites), m_bStylingSpikeVisible(l_oD.m_bStylingSpikeVisible) {}

    // Developer/test hook (toms_game --anim=<file>#<clip>): plays one clip of an .anim file over
    // whatever is on screen, centred, looping; its events are logged. Draws with the real
    // AnimPlayer through the sprite batch, so a screenshot shows exactly what the game would draw.
    bool f_PlayPreviewAnim(const std::string& l_strFile, const std::string& l_strClip, std::string& l_strError);
    // The character a character clip (docs/engine/05_ANIMATION.md "Characters": `body` / `hand` nodes) is shown with: a sprite
    // of the game atlas ("player_mage"; toms_game --character=). "" = the clip as made. Set before playPreviewAnim.
    void f_SetPreviewCharacter(const std::string& l_strSprite) { m_oPreviews.m_strPreviewCharacter = l_strSprite; }
    // A held thing's clips (an .anim file, e.g. media/anim/weapon_bow.anim; toms_game --held=): its clip of the preview
    // clip's name is drawn at the character clip's `hand` (CharacterRig). "" = none. Set before playPreviewAnim.
    void f_SetPreviewHeld(const std::string& l_strFile) { m_oPreviews.m_strPreviewHeldFile = l_strFile; }
    // A benchmark (toms_game --anim-crowd=N): the preview clip N times in a grid, each its own AnimPlayer started a little
    // later than the one before, drawn the way the game draws clips (AnimPlayer::draw). Set before playPreviewAnim.
    void f_SetPreviewCrowd(int l_iN) { m_oPreviews.m_iPreviewCrowdN = l_iN; }
    // The CPU time of the last frame's preview drawing (the crowd or the one clip), milliseconds.
    double f_PreviewDrawMs() const { return m_oPreviews.m_dPreviewDrawMs; }
   // the equipped weapon has battle clips and they loaded
    // The same for a particle effect (toms_game --fx=<file>#<effect>): centred, a one-shot effect
    // starts again 0.5 s after it ends. The seed is the effect's, else 1, so screenshots repeat.
    bool f_PlayPreviewFx(const std::string& l_strFile, const std::string& l_strEffect, std::string& l_strError);
    // The renderer's triangle meshes (IRenderer::drawMesh, docs/engine/16_MESH_ANIMATION.md; toms_game --mesh-test=<sprite>):
    // that sprite of the game atlas as an 8 x 8 grid mesh waving in time, the plain sprite beside it.
    bool f_PlayPreviewMesh(const std::string& l_strSprite, std::string& l_strError);
    int f_PreviewFxLive() const { return m_oPreviews.m_oPreviewFx.f_LiveCount(); }
    int f_PreviewFxGpuEmitters() const { return m_oPreviews.m_oPreviewFx.f_GpuEmitters(); }
    int f_PreviewFxEmitters() const { return m_oPreviews.m_oPreviewFx.f_Effect() ? (int)m_oPreviews.m_oPreviewFx.f_Effect()->m_vEmitters.size() : 0; }
    // Milestone 2 styling spike (a prerequisite the roadmap flags before Milestone 5 commits real
    // screens to the hybrid UI approach): proves a transparent, undecorated ImGui window laid
    // exactly over a scene-graph-drawn backdrop rect reads as one panel, not two overlapping
    // things — see docs/project/progress_report/PROGRESS_REPORT.md's M2 log entry for why this needed checking before
    // any real screen was built on the assumption. Dev-only, F2 to toggle.
    void f_DrawStylingSpike();
                 // a boss's first move: its special, at once after its introduction (27 §3.3, Q133)
     // this attack plays one (not a special, a guard, a volley's next hit, the tutorial)
         // real time; everything else waits
   // one of a move's falling projectiles (and its extras) at a monster
   // its cast, a projectile or a strike, its sound (§5)
              // a boss, or enemies.json "big": its attacks fly at the hero (§5)
   // a hit's particles, more with the combo; the sword's slash (§3, §4)
                              // the staff's hints: louder and higher one after another, gone at once, back (§2)
                  // the bow's pull: particles drawn in, more as it charges (§4)
                      // Game::update
    void f_StartPreviewClip();
    void f_DrawPreviewMesh();
    void f_DrawPreviewAnim();
    void f_DrawStylingSpikeBackdrop();

private:
    std::unique_ptr<toms::res::cResourceManager>& m_upRes;
    toms::sPreviewState& m_oPreviews;
    toms::cGameArt& m_oArt;
    cIRenderer*& m_pRen;
    toms::cBattleSystem& m_oBattleSys;
    toms::sSpriteSheet& m_oSprites;
    float m_arrStylingSpikeRect[4] = {0, 0, 0, 0};   // x,y,w,h: set by f_DrawStylingSpike, read by the backdrop
    bool& m_bStylingSpikeVisible;
};

}  // namespace toms
