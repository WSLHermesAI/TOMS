// mini_map.h -- the mini map of the 3D floor (docs/gameplay/29 §3b), an object of its own (the owner, 2026-12-07: "make
// [the] mini map [have] its own object, not implement[ed] in cGame"). The game makes one and keeps it; it never makes
// another. What it shows changes every frame: the game hands it the floor as it is (sMiniMapFrame), and it answers with
// the squares to draw. What the player does to it (its - / +, its on / off button) it tells the game through
// f_SetOnRangeChanged and f_SetOnToggled, so the game saves it and plays the click; the map itself saves nothing and
// plays nothing.
//
// The owner, 2026-12-02: "a mini map in [the] 3D view ... all monsters and items will become a question icon, and [its]
// view range is adjustable". A square at the screen's top left (stage3d.json "miniMap": size, x, y, alpha), north up,
// its range in tiles round the hero: the walls and the ground of the tiles seen (the fog's memory; all with no fog), the
// tiles walked in green, doors in their key's colour, stairs as a gold (up) or blue (down) triangle, the hero as an arrow
// (his way in first person, a dot from above), and a picture for each thing (map_icons.h; the owner, 2026-12-26): two swords
// a monster, a coin an item or a chest, a key, a person, a violet question an event. Those still in the fog are there too,
// dimmer ("unseen"), and a stair out of the range at the map's edge, on the side it lies.
#pragma once

#include "render_iface.h"   // sQuad, cIRenderer
#include "stage.h"          // sStage, sEntity

#include <cstdint>
#include <functional>
#include <glm/glm.hpp>
#include "json_fwd.h"
#include <vector>

namespace toms {

// stage3d.json "miniMap": where it sits and how it starts (each value from the file; a missing one keeps these)
struct sMiniMapLook {
    bool m_bOn = true;
    int m_iRange = 5;                                  // "radius": tiles round the hero
    float m_fSize = 200.0f, m_fX = 16.0f, m_fY = 120.0f, m_fAlpha = 0.85f;
    bool m_bUnseen = true;                             // "unseen": what is still in the fog shows too, dimmer
    float m_fMinIcon = 15.0f;                          // "minIcon": a picture's least side (design pixels), however far the range
    glm::vec3 m_v3Walked{0.03f, 0.24f, 0.05f};         // "walkedColor": the tiles walked (linear)
};

// The floor as it is this frame: the game fills it, the map only reads it
struct sMiniMapFrame {
    const sStage* m_pStage = nullptr;
    int m_iHeroX = 0, m_iHeroY = 0;
    bool m_bFirstPerson = false;
    float m_fYaw = 0.0f;                               // the camera's turn (degrees): the map is turned with it (docs/gameplay/38 §2)
    int m_iFacing = 0;                                 // first person: 0 north, 1 east, 2 south, 3 west
    const std::vector<uint8_t>* m_pSeen = nullptr;     // the fog's seen tiles (>= 128), row by row; null: all seen (no fog)
    const std::vector<uint8_t>* m_pWalked = nullptr;   // the tiles walked (>= 128); null: none
    // a monster that shows in range even on a tile not seen yet (its behaviour's "miniMap": "always"); by entity index
    std::function<bool(int)> m_fnAlwaysShown;
    // a monster a taken quest wants beaten (docs/gameplay/34 §8): a "!" in place of the "?", in range even unseen
    std::function<bool(int)> m_fnQuestTarget;
    // a pack that would join a fight started now (docs/gameplay/38 §4b): its mark in red
    std::function<bool(int)> m_fnWouldJoin;
    std::function<bool(int)> m_fnStairLocked;          // a stair (its index) that cannot be taken yet: a padlock
    bool m_bShowUnseen = true;                         // false: nothing of what is in the fog (a maze)
};

class cMiniMap {
public:
    static constexpr int m_iRangeMin = 1, m_iRangeMax = 15;   // its - / + and the debug slider
    static constexpr int m_iSavedRangeMax = 30;               // a saved range is taken up to this

    // its on / off (step 0, shown on and off: the owner, 2026-12-23), - (step -1) and + (step +1), on the screen
    struct sButton { float m_fX, m_fY, m_fS; int m_iStep; };

    // stage3d.json "miniMap"; then the player's on and range go back to it
    void f_LoadLook(const nlohmann::json& l_jMiniMap);
    const sMiniMapLook& f_Look() const { return m_oLook; }
    void f_ResetToLook() { m_bOn = m_oLook.m_bOn; m_iRange = m_oLook.m_iRange; }

    // The player's own (settings.json "gameplayDebug" "miniMap": "on", "radius")
    nlohmann::json f_SavedJson() const;
    void f_ApplySaved(const nlohmann::json& l_jSaved);

    bool f_On() const { return m_bOn; }
    void f_SetOn(bool l_bOn) { m_bOn = l_bOn; }
    int f_Range() const { return m_iRange; }
    void f_SetRange(int l_iRange);                     // (no event: the debug window's slider waits for its Save)
    // Called when the player changes the range on the screen (its - / +), with the new range
    void f_SetOnRangeChanged(std::function<void(int)> l_fnChanged) { m_fnRangeChanged = std::move(l_fnChanged); }
    // Called when the player turns it on or off on the screen (its on / off button), with on or off
    void f_SetOnToggled(std::function<void(bool)> l_fnToggled) { m_fnToggled = std::move(l_fnToggled); }

    // A press on the screen (the walking scene's): its on / off button turns it on or off (also while off), its - / +
    // change the range; on the map itself it is taken too, so a click there never walks to the floor tile behind it.
    // True when it took the press.
    bool f_Press(float l_fPx, float l_fPy);
    std::vector<sButton> f_Buttons() const;            // the on / off first; the - and + only while on
    void f_Update(int l_iDtMs);                        // the pressed button's light

    // The squares to draw this frame (the things counted: f_Marks); f_Draw sends them to the renderer
    void f_Build(const sMiniMapFrame& l_oF, std::vector<sQuad>& l_vOut);
    void f_Draw(cIRenderer* l_pRen, const sMiniMapFrame& l_oF);
    int f_Marks() const { return m_iMarks; }           // things seen, drawn last frame (the scenarios' check)
    int f_UnseenMarks() const { return m_iUnseenMarks; } // ... those still in the fog
    int f_StairMarks() const { return m_iStairMarks; }   // ... stairs, on the map or at its edge
    int f_QuestMarks() const { return m_iQuestMarks; } // of them, a quest's monster's "!"

private:
    sMiniMapLook m_oLook;
    bool m_bOn = true;
    int m_iRange = 5;
    int m_iMarks = 0, m_iQuestMarks = 0, m_iUnseenMarks = 0, m_iStairMarks = 0;
    int m_iLit = -1, m_iLitMs = 0;                     // the button pressed last, lit gold a moment
    std::function<void(int)> m_fnRangeChanged;
    std::function<void(bool)> m_fnToggled;
    std::vector<sQuad> m_vQuads;                       // f_Draw's, kept between frames

    void f_BuildButtons(std::vector<sQuad>& l_vOut) const;   // its buttons' squares (f_Build's last)
};

}  // namespace toms
