// previews.h -- the developer previews as one object (docs/project/14 Â§9): toms_game --anim (a clip over the screen,
// fitted to a character, with a held thing, or a crowd of them), --fx (a particle effect) and --mesh-test (a sprite as a
// waving mesh), plus the styling spike. Made once by the game and handed the previews' state, the
// art and the renderer; the game's frame draws it.
#pragma once

#include "game_fwd.h"   // every type below by name only; the .cpp includes what it looks into

#include <memory>
#include <string>

namespace toms {

// The data cPreviews works on, owned by the game (or its nodes): handed in once, when the game makes it.
struct sPreviewsData {
    std::unique_ptr<toms::res::cResourceManager>& m_upRes;
    toms::sPreviewState& m_oPreviews;
    toms::cGameArt& m_oArt;
    cIRenderer*& m_pRen;
    toms::cBattleSystem& m_oBattleSys;
    toms::sSpriteSheet& m_oSprites;
    bool& m_bStylingSpikeVisible;

};

class cPreviews : private sPreviewsData {
public:
    using sData = sPreviewsData;
    explicit cPreviews(const sData& l_oD) : sPreviewsData(l_oD) {}

    // Developer/test hook (toms_game --anim=<file>#<clip>): plays one clip of an .anim file over
    // whatever is on screen, centred, looping; its events are logged. Draws with the real
    // AnimPlayer through the sprite batch, so a screenshot shows exactly what the game would draw.
    // <file> may be an .animset (docs/engine/05 "Animation sets"): its character, with its weapon(s) in hand. <clip> may
    // be a list, "idle,charge,attack": each plays to its end (a looping one, once through), then the next, round again;
    // a change of clip blends as the game's does (cCharacterRig).
    bool f_PlayPreviewAnim(const std::string& l_strFile, const std::string& l_strClip, std::string& l_strError);
    // Each frame: the character with what it holds, and the next clip of the list when one ends.
    void f_UpdatePreviewRig(int l_iDtMs);
    // The character a character clip (docs/engine/05_ANIMATION.md "Characters": `body` / `hand` nodes) is shown with: a sprite
    // of the game atlas ("player_mage"; toms_game --character=). "" = the clip as made. Set before playPreviewAnim.
    void f_SetPreviewCharacter(const std::string& l_strSprite);
    // A held thing's clips (an .anim file, e.g. media/anim/weapon_bow.anim; toms_game --held=): its clip of the preview
    // clip's name is drawn at the character clip's `hand` (CharacterRig). "" = none. Set before playPreviewAnim.
    void f_SetPreviewHeld(const std::string& l_strFile);
    // A benchmark (toms_game --anim-crowd=N): the preview clip N times in a grid, each its own AnimPlayer started a little
    // later than the one before, drawn the way the game draws clips (AnimPlayer::draw). Set before playPreviewAnim.
    void f_SetPreviewCrowd(int l_iN);
    // The CPU time of the last frame's preview drawing (the crowd or the one clip), milliseconds.
    double f_PreviewDrawMs() const;
    // The same for a particle effect (toms_game --fx=<file>#<effect>): centred, a one-shot effect
    // starts again 0.5 s after it ends. The seed is the effect's, else 1, so screenshots repeat.
    bool f_PlayPreviewFx(const std::string& l_strFile, const std::string& l_strEffect, std::string& l_strError);
    // The renderer's triangle meshes (IRenderer::drawMesh, docs/engine/16_MESH_ANIMATION.md; toms_game --mesh-test=<sprite>):
    // that sprite of the game atlas as an 8 x 8 grid mesh waving in time, the plain sprite beside it.
    bool f_PlayPreviewMesh(const std::string& l_strSprite, std::string& l_strError);
    int f_PreviewFxLive() const;
    int f_PreviewFxGpuEmitters() const;
    int f_PreviewFxEmitters() const;
    // Milestone 2 styling spike (a prerequisite the roadmap flags before Milestone 5 commits real
    // screens to the hybrid UI approach): proves a transparent, undecorated ImGui window laid
    // exactly over a scene-graph-drawn backdrop rect reads as one panel, not two overlapping
    // things — see docs/project/progress_report/PROGRESS_REPORT.md's M2 log entry for why this needed checking before
    // any real screen was built on the assumption. Dev-only, F2 to toggle.
    void f_DrawStylingSpike();
    void f_StartPreviewClip();
    void f_DrawPreviewMesh();
    void f_DrawPreviewAnim();
    void f_DrawStylingSpikeBackdrop();

private:
    float m_arrStylingSpikeRect[4] = {0, 0, 0, 0};   // x,y,w,h: set by f_DrawStylingSpike, read by the backdrop
};

}  // namespace toms
