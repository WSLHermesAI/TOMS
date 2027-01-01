// walk_view3d.h -- walking a floor in 3D as one object (docs/project/14 §9; docs/gameplay/24, 28, 29): the floor's
// stage for the host, the camera following the hero, the map's things standing in it, the stairs' signs, the fog and the
// tiles walked, the first-person view and its screen arrows, the mini map's frame, the loading circle. Made once by the
// game and handed the floor, the walk's state, the art and the floor's rules; the game's frame calls it.
#pragma once

#include "game_fwd.h"   // every type below by name only; the .cpp includes what it looks into
#include "walk_friend.h"
#include "walk_hero3d.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <cstdint>

namespace toms {
class cFloorScenery;
class cFloorProps;
class cFloorAir;
class cWalkCamera;
struct sWalkCameraFrame;

// The data cWalkView3D works on, owned by the game (or its nodes): handed in once, when the game makes it.
struct sWalkView3DData {
    sStage& m_oSt;
    toms::cGameArt& m_oArt;
    cIRenderer*& m_pRen;
    toms::cHeroMover& m_oMover;
    toms::cFloorRules& m_oFloorRules;
    toms::sStage3DView& m_oS3;
    toms::sWalkState& m_oWalk;
    toms::sGameContent& m_oData;
    toms::cMiniMap& m_oMiniMap;
    toms::cGameplayDebug& m_oGameplayDebug;
    sAudio& m_oAudio;
    toms::cFpPad& m_oFpPad;
    toms::cOverlays& m_oOverlays;
    sFileGate& m_oGate;
    toms::sGameSettings& m_oSettings;
    toms::cLocale& m_oLocale;
    bool& m_bPhone;
    int& m_iScreenShort;
    toms::cTitleScreen& m_oTitle;
    int& m_iHideMask;
    sCombatState& m_oCs;
    toms::sDialogueState& m_oDlg;
    sPlayer& m_oPl;
    const float m_fWalk3DTile;   // the number itself: a reference to a constexpr can end up at a dead copy of it
    cMapFloor& m_oFloor;
    toms::cOwnedGear& m_oGear;
    toms::sBattleViewState& m_oBView;
    toms::tSeenTiles& m_mapFogSeen;
    toms::tSeenWidths& m_mapFogSeenWidth;
    toms::tSeenTiles& m_mapWalked;
    toms::tSeenWidths& m_mapWalkedWidth;
    toms::sSaveState& m_oSave;
    bool& m_bPerfShown;
    toms::sScenarioState& m_oScenario;
    toms::cActorCast& m_oCast;

};

class cWalkView3D : private sWalkView3DData {
public:
    void f_ForgetFighters() { m_strFightersFor.clear(); }   // the floor was left: its fighters are asked for again on the way back
    using sData = sWalkView3DData;
    explicit cWalkView3D(const sData& l_oD);
    ~cWalkView3D();

    // ---- walking a floor in 3D (docs/gameplay/24_STAGE_3D.md): the floor's model (its walls and ground, made from the
    // tile map) drawn by the host with the battle stage's renderer, the map's sprites standing in it, the camera following ----
    // The floor's stage for the host's BattleStage (data/stage3d.json: its walls made into a model from the tile map,
    // its look's sky and light); null: no floor loaded.
    // The floor's 3D stage row (BattleStage::f_Request) and its key (the row as text): made again only when the floor,
    // its walls, its look or the view changes, not every frame (the owner, 2026-12-02: the debug build at ~22 fps). A null
    // row: no 3D floor now.
    const nlohmann::json& f_Walk3DStage() const;
    const std::string& f_Walk3DStageKey() const;
    // The host each frame: the scene it should show is still loading (dt: ms since the last frame).
    void f_SetSceneLoading(bool l_bLoading, int l_iDtMs);
    // The walking scene is what the screen shows (no battle, dialogue, store, title or ending over it).
    bool f_WalkSceneShown() const;
    // This frame's camera: tilted down on the hero, catching up with him (dt: seconds since the last frame).
    sWalk3DCamera f_Walk3DCamera(float l_fDtSeconds);
    uint64_t f_Walk3DPoseKey(int l_iView, int l_iTurn, float l_fA, float l_fB) const;
    // The host drew the floor this frame (as f_SetBattle3DView); on = false: not drawn this frame (still loading).
    void f_SetWalk3DView(bool l_bOn, const glm::mat4& l_mat4ViewProj, const glm::vec2& l_v2Device, const glm::vec4& l_v4DesignInDevice);
    // The soft discs under the hero, the monsters and the people: x, y, z their feet, w the radius (metres).
    std::vector<glm::vec4> f_Walk3DShadows() const;
    // The stairs' lights (stage3d.json "stairLights"): a warm one over each stair up, a cool one in each stair down's pit,
    // the nearest to the hero first (the renderer takes a few).
    std::vector<sBattle3DLight> f_Walk3DLights() const;
    // Each frame the floor is drawn (dt: seconds): the tiles in the clear around the hero become seen, and the fog to draw.
    sWalk3DFog f_Walk3DFog(float l_fDtSeconds);
    // 0..1: how much of a point (x, z metres) is in sight now (1 with no fog): a monster, an item fades out with it.
    float f_FogSight(float l_fX, float l_fZ) const;
    bool f_FogOn() const;
    void f_FogRevealFloor(bool l_bSeen);
    void f_SetFirstPerson(bool l_bOn);
    // The view this floor is seen in (a floor just loaded, or the player's choice changed): first person or from above, and
    // how its arrows walk
    void f_ApplyView();
    void f_FpRotate(int l_iQuarters);
    // A walking action's key pressed (data/keymap.json "walk", toms::walk_action): the turns turn (first person), and its
    // button on the screen lights. The steps themselves go f_SetMoveHeldX / Y (the host), so they repeat when held.
    void f_FpPadAction(const std::string& l_strAction);
    // The step arrow on the screen held down (a finger, the mouse): its way (dx, dy), or 0, 0. The host adds it to the held
    // keys (f_SetMoveHeldX / Y), so a held arrow keeps walking as a held key does (the owner, 2026-12-05: phones).
    void f_FpPadHeldDir(int& l_iDx, int& l_iDy) const;
    bool f_FpPadShown() const;   // the arrows on the screen (Settings > Controls)
    void f_DrawGameplayDebug();
    void f_CycleViewScale();
    void f_CycleGfx(int l_iOption);
    std::string f_GfxRowText(int l_iOption) const;
    // the player's setting, or a scenario's ("viewScale", 1 by default: a test never depends on the setting)
    float f_ViewScale() const;
    // How near the camera is: close, normal, far, the whole floor, or automatic (walk_camera.h; docs/gameplay/45)
    toms::cWalkCamera& f_Camera() { return *m_upCamera; }
    void f_SaveCameraLevel();
    // A clip at time t placed on a map rect: its (0, 0) on the rect's bottom centre, scaled so a sprite of
    // spriteW x spriteH pixels fills the rect. False = nothing drawn.
    bool f_DrawClipInRect(const toms::anim::sClip& l_oClip, float l_fT, const toms::anim::sAtlasSet& l_oSet, float l_fX, float l_fY, float l_fW, float l_fH,
                        float l_fSpriteW, float l_fSpriteH, const float l_arrTint[4]);
    bool f_DrawClipInRect(const toms::anim::sClip& l_oClip, float l_fT, const toms::anim::sAtlasSet& l_oSet, float l_fX, float l_fY, float l_fW, float l_fH,
                        float l_fSpriteW, float l_fSpriteH);
    // The floor's things, a class per kind (map_objects.h), made when a floor loads; they draw themselves by status.
    // the ground's marks lying on the 3D floor: stairs, door tiles, locked stairs' padlocks, an opened stair's arrow, the walk target
    void f_DrawGroundMarks(const sMapView& l_oV);
    // walking in 3D (f_SetWalk3DView): m_oWalk
    // stage3d.json's values the walking scene reads every frame, read once when it loads (f_LoadStage3DView): looking
    // into the json each frame copied whole objects for every sprite (docs/engine/25_PERFORMANCE.md)
    // (stage3d.json read once: toms::sStage3DView, the stage node's; m_oS3 below)
    void f_LoadStage3DView();
    int f_FogSeenWidth(const std::string& l_strId) const;
    // The tiles the hero has stood on, a floor each (the mini map shows them green: where he has been; saved: "walked")
    std::vector<uint8_t>& f_WalkedOfFloor();
    void f_MarkWalked();
    std::vector<uint8_t>& f_FogSeenOfFloor();
    void f_DrawWalk3D();
    void f_DrawWalk3DTools();   // over it: the arrows, the mini map, the camera's button
    void f_DrawWalk3DDoors(const sMapView& l_oV);
    void f_DrawWalk3DCages();
    // Design pixels -> metres for a sprite standing at `at` (pixel `anchor` there), facing the camera, leaning back
    glm::mat4 f_Walk3DSpriteMatrix(const glm::vec2& l_v2Anchor, const glm::vec3& l_v3At, float l_fMetresPerPx) const;
    bool f_Walk3DBeginObject(const cMapObject& l_oO, const sMapView& l_oV);
    // a world box worth drawing: in the camera's view and (l_bOnlyInSight: a sprite shown only in sight) not wholly past the
    // fog; counted (perf walk3d.drawn / walk3d.culled). docs/gameplay/24 §8
    bool f_Walk3DWorthDrawing(const glm::vec3& l_v3Min, const glm::vec3& l_v3Max, bool l_bOnlyInSight);
    void f_Walk3DEndObject();
    bool f_Walk3DScreenToTile(float l_fPx, float l_fPy, int& l_iTx, int& l_iTy) const;
    // A point of the 3D floor -> design pixels (ok: in front of the camera)
    glm::vec2 f_Walk3DToDesign(const glm::vec3& l_v3P, bool& l_bOk) const;
    // The next scene is still loading (the host: the floor's or the battle's 3D stage): after a moment a circle turns
    void f_DrawLoadingCircle();
    void f_DrawWalk3DStairPointer();
    void f_DrawStairBeam(const toms::sStairLink& l_oS, float l_fTs);
    bool f_DrawStairSign(const toms::sStairLink& l_oS, float l_fX0, float l_fY0, float l_fTs);
    // The hero as his 3D figure (data/actors3d.json), standing on his tile, turned the
    // way he last walked. False: not drawn so (the map's own sprite then).
    bool f_DrawWalk3DHero();
    // The first-person view (docs/gameplay/29): its state in m_oWalk
    nlohmann::json f_FirstPersonJson() const;
    float f_Walk3DWallHeight() const;
    void f_MoveByArrow(int l_iDx, int l_iDy);
    void f_FpTurn(int l_iQuarters);
    // The mini map (docs/gameplay/29 §3b): its own object, made once with the game (its look from stage3d.json "miniMap",
    // f_LoadStage3D); each frame it is handed the floor (f_MiniMapFrame). Its - / + tell the game through its range
    // event, which keeps the range in settings.json at once and plays the click (f_LoadStage3D sets it).
    toms::sMiniMapFrame f_MiniMapFrame();
    // A monster a taken quest wants beaten ("defeat", docs/gameplay/34 §8): asked of the story system, given by the game
    void f_SetQuestTargetAsk(std::function<bool(const std::string&)> l_fn);
    // The first-person view's arrows on the screen (docs/gameplay/29 §1): its own object, made once with the game (its
    // size from stage3d.json "firstPerson" "pad", f_LoadStage3D, which also sets its step and turn events). The game
    // hands it the screen (f_FpPadScreen) with each press and draw.
    toms::sFpPadScreen f_FpPadScreen() const;
    float f_Walk3DHeight(const std::string& l_strKind) const;
    // ---- the floor's scenery (docs/gameplay/44_FLOOR_SCENERY.md; walk_view3d_scenery.cpp): pools, steps, nooks, item boxes ----
    void f_SetModelFiles(std::function<std::string(const std::string&)> l_fnResolve);
    void f_SetWaitForModels(bool l_bWait);
    void f_SetAirFx(std::function<std::shared_ptr<res::cParticleRes>()> l_fn) { m_fnAirFx = std::move(l_fn); }   // the particles of a floor's air (floor_air.h)
    float f_GroundY(float l_fX, float l_fZ) const;    // the ground's height at a point (metres; a flat floor: 0)
    float f_SurfaceY(float l_fX, float l_fZ) const;   // the same, but a pool's water
    void f_DrawScenery();                             // the nooks' figures and the boxes, before the map's sprites
    std::string f_BumpNook(int l_iX, int l_iY);       // walked into a wall: its nook's answer (a text's key, "" none)
    bool f_NookFront(int l_iX, int l_iY, int& l_iFx, int& l_iFy) const;   // the tile before a nook (a click on it goes there)
    bool f_BoxesOn() const;                           // items stand in boxes (else, or before the kit is read: as sprites)
    int f_BoxOpenMs() const;
    bool f_BoxPeek() const;
    glm::vec3 f_BoxColor(const std::string& l_strItem) const;
    float f_HeroNear(int l_iX, int l_iY) const;       // 1 beside it .. 0 two tiles away
    bool f_MoodsOn() const;

private:
    void f_BuildScenery(const std::vector<std::string>& l_vRows, const std::string& l_strLook) const;
    toms::sWalkCameraFrame f_CameraFrame() const;
    void f_SplitView(sWalk3DCamera& l_oC) const;
    std::unique_ptr<cWalkCamera> m_upCamera;
    std::vector<uint8_t> m_vFogShown;                  // the seen tiles as drawn while the whole floor shows (f_Walk3DFog)
    std::unique_ptr<cFloorScenery> m_upScenery;
    std::unique_ptr<cFloorProps> m_upProps;
    void f_DrawAir();                                 // embers and smoke over it, last (docs/engine/34 §9)
    std::unique_ptr<cFloorAir> m_upAir;
    std::function<std::shared_ptr<res::cParticleRes>()> m_fnAirFx;
    glm::ivec2 m_v2HeroWas{0}, m_v2LastStep{0, -1};
    std::function<bool(const std::string&)> m_fnQuestTarget;
    void f_LoadFightersAhead();              // the 3D fighters this floor's fights will need, read while he walks
    toms::cWalkHero3D m_oHero3D;             // the hero as a 3D figure (walk_hero3d.h)
    toms::cWalkFriend m_oFriend;             // who climbs along, behind him (walk_friend.h)
    std::string m_strFightersFor;            // f_LoadFightersAhead: the floor and the weapon it was done for
};

}  // namespace toms
