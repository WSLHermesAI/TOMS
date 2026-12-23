#pragma once
// A fighter on the battle screen -- the player or a monster -- behind one interface, so how it is animated and drawn
// (2D clips from the anim editor, or a 3D glTF model) is the data's choice and the battle code stays the same
// (docs/gameplay/18_FIGHTER_VIEWS.md). Named by docs/project/12_CPP_NAMING.md.
//
// The battle asks a view for a clip by name ("idle", "charge", "attack", "attack_big", "miss", "hurt", "die", or a
// monster's own "attack_slime"), lets it run, asks whether it has finished, and draws it in the fighter's box (the feet
// at the box's bottom centre). Which file, which renderer and how the box is filled belong to the view.
//
// The data (FighterLook): items.json "battleAnim" for the player's weapon, looks.json for a monster's look:
//   "render": "2d" (default) | "3d"
//   2d: "character": ".anim" (+ "held": ".anim", drawn at the character's hand)
//   3d: "model": ".glb" (its animations by the same clip names)
// On the 3D stage a fighter with an actor (data/actors3d.json; docs/engine/29_3D_HERO.md §4) is a cActorFighterView instead
// (systems/actors/actor_view.h), whatever its look says here.
#include <functional>
#include <memory>
#include <string>
#include <glm/glm.hpp>
#include "anim_player.h"
#include "render_iface.h"

namespace toms {
namespace res { class cAnimRes; }
class cActor3D;

struct sFighterLook {
    std::string m_strRender = "2d";           // "2d" | "3d"
    std::string m_strCharacter, m_strHeld;    // 2d: the .anim files (paths under assets/media)
    std::string m_strHeldFar;                 // 2d: a second weapon, at the character's hand_far (behind it)
    std::string m_strSet;                     // 2d: an .animset naming the three above (anim_set.h); wins over them
    std::string m_strModel;                   // 3d: the .glb
    bool f_Is3d() const { return m_strRender == "3d"; }
};

class cFighterView {
public:
    virtual ~cFighterView() = default;
    virtual bool f_Has(const std::string& l_strClip) const = 0;
    // Plays the clip (from the start when `l_bRestart` or when another clip is playing). False: no such clip (the view
    // keeps what it was playing).
    virtual bool f_Play(const std::string& l_strClip, bool l_bRestart) = 0;
    virtual void f_Stop() = 0;
    virtual const std::string& f_Clip() const = 0;   // "" = nothing playing
    virtual bool f_Finished() const = 0;             // a one-shot clip played out (a loop never is)
    virtual void f_Update(int l_iDtMs) = 0;
    // In the fighter's box (x, y, w, h: screen pixels), the feet at its bottom centre.
    virtual void f_Draw(cIRenderer* l_pRen, const glm::vec4& l_v4Box) const = 0;
    // A colour multiplied over the whole fighter (enemies.json "tint": a monster made from another's look, DQ-style; the
    // owner, 2026-12-19). White = as drawn.
    const glm::vec4& f_Tint() const { return m_v4Tint; }
    // A 3D fighter (systems/actors/actor_view.h): it stands in the scene, placed and drawn there. Null: 2D, drawn in its box.
    virtual cActor3D* f_Actor() const { return nullptr; }
    void f_SetTint(const glm::vec4& l_v4Tint) { m_v4Tint = l_v4Tint; }

protected:
    glm::vec4 m_v4Tint{1.0f};
};

// 2D: a character clip (+ a held clip at its hand) from .anim files, the anim editor's (CharacterRig).
class cAnimFighterView : public cFighterView {
public:
    // l_fnFit: the clip made for any character, fitted to this one (Game::fitClipToCharacter: its sprite in the "body"
    // node); none = as drawn. l_fUnitsTall: the clip units drawn at the box's height (the player's clips: 32); the
    // monsters' instead fill the box with their sprite's longer side (l_bBoxSide).
    using Fit = std::function<anim::sClip(const anim::sClip&)>;
    cAnimFighterView(std::shared_ptr<res::cAnimRes> l_spCharacter, std::shared_ptr<res::cAnimRes> l_spHeld, Fit l_fnFit,
                    float l_fUnitsTall, bool l_bBoxSide = false, std::shared_ptr<res::cAnimRes> l_spHeldFar = nullptr);
    bool f_Has(const std::string& l_strClip) const override;
    bool f_Play(const std::string& l_strClip, bool l_bRestart) override;
    void f_Stop() override;
    const std::string& f_Clip() const override { return m_strClip; }
    bool f_Finished() const override { return m_oRig.f_Finished(); }
    void f_Update(int l_iDtMs) override;
    void f_Draw(cIRenderer* l_pRen, const glm::vec4& l_v4Box) const override;

private:
    std::shared_ptr<res::cAnimRes> m_spCharacter, m_spHeld, m_spHeldFar;
    Fit m_fnFit;
    float m_fUnits;
    bool m_bBoxSide;
    anim::sClip m_oFitted;
    anim::cCharacterRig m_oRig;
    std::string m_strClip;
};

}  // namespace toms
