// walk_view3d.h -- walking a floor in 3D as one object (docs/project/14 §9; docs/gameplay/24, 28, 29): the floor's
// stage for the host, the camera following the hero, the map's things standing in it, the stairs' signs, the fog and the
// tiles walked, the first-person view and its screen arrows, the mini map's frame, the loading circle. Made once by the
// game and handed the floor, the walk's state, the art and the floor's rules; the game's frame calls it.
#pragma once

#include "game_types.h"   // the game's types (everything game.h knew before cGame)
#include "game_art.h"
#include "overlays.h"
#include "floor_rules.h"

namespace toms {

class cWalkView3D {
public:
    // The data it works on, owned by the game (or its nodes): handed in once, when the game makes it.
    struct sData {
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
        toms::cTitleScreen& m_oTitle;
        int& m_iHideMask;
        sCombatState& m_oCs;
        toms::sDialogueState& m_oDlg;
        sPlayer& m_oPl;
        const float& m_fWalk3DTile;
        cMapFloor& m_oFloor;
        toms::cOwnedGear& m_oGear;
        toms::sBattleViewState& m_oBView;
        toms::cStageNode::tSeen& m_mapFogSeen;
        toms::cStageNode::tWidths& m_mapFogSeenWidth;
        toms::cStageNode::tSeen& m_mapWalked;
        toms::cStageNode::tWidths& m_mapWalkedWidth;
        toms::sSaveState& m_oSave;
        bool& m_bPerfShown;
        toms::sScenarioState& m_oScenario;
    };
    explicit cWalkView3D(const sData& l_oD)
        : m_oSt(l_oD.m_oSt), m_oArt(l_oD.m_oArt), m_pRen(l_oD.m_pRen), m_oMover(l_oD.m_oMover), m_oFloorRules(l_oD.m_oFloorRules), m_oS3(l_oD.m_oS3), m_oWalk(l_oD.m_oWalk), m_oData(l_oD.m_oData), m_oMiniMap(l_oD.m_oMiniMap), m_oGameplayDebug(l_oD.m_oGameplayDebug), m_oAudio(l_oD.m_oAudio), m_oFpPad(l_oD.m_oFpPad), m_oOverlays(l_oD.m_oOverlays), m_oGate(l_oD.m_oGate), m_oSettings(l_oD.m_oSettings), m_oLocale(l_oD.m_oLocale), m_bPhone(l_oD.m_bPhone), m_oTitle(l_oD.m_oTitle), m_iHideMask(l_oD.m_iHideMask), m_oCs(l_oD.m_oCs), m_oDlg(l_oD.m_oDlg), m_oPl(l_oD.m_oPl), m_fWalk3DTile(l_oD.m_fWalk3DTile), m_oFloor(l_oD.m_oFloor), m_oGear(l_oD.m_oGear), m_oBView(l_oD.m_oBView), m_mapFogSeen(l_oD.m_mapFogSeen), m_mapFogSeenWidth(l_oD.m_mapFogSeenWidth), m_mapWalked(l_oD.m_mapWalked), m_mapWalkedWidth(l_oD.m_mapWalkedWidth), m_oSave(l_oD.m_oSave), m_bPerfShown(l_oD.m_bPerfShown), m_oScenario(l_oD.m_oScenario) {}

          // on a 3D stage, the renderer can place sprites in it, and the stage wants that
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
    void f_FpRotate(int l_iQuarters);
    // A walking action's key pressed (data/keymap.json "walk", toms::walk_action): the turns turn (first person), and its
    // button on the screen lights. The steps themselves go f_SetMoveHeldX / Y (the host), so they repeat when held.
    void f_FpPadAction(const std::string& l_strAction);
    // The step arrow on the screen held down (a finger, the mouse): its way (dx, dy), or 0, 0. The host adds it to the held
    // keys (f_SetMoveHeldX / Y), so a held arrow keeps walking as a held key does (the owner, 2026-12-05: phones).
    void f_FpPadHeldDir(int& l_iDx, int& l_iDy) const;
    // data/keymap.json: the key names of one action of a section ("walk", "forward" -> "up", "w", "kp8").
    std::vector<std::string> f_KeysOf(const char* l_pszSection, const char* l_pszAction) const;
    void f_DrawGameplayDebug();
                  // battle.json "gauntlet" "step": from one monster's place to the next
                // a boss before its banner: 0 lit .. 1 black (bossIntro "dark")                         // the monsters still to come, standing further on (dark)
   // true: the battle was won
                          // the player's setting, or a scenario's (17 I10)
                            // Settings: the next of battle.json "battleSpeeds"
    void f_CycleViewScale();
    void f_CycleGfx(int l_iOption);
    std::string f_GfxRowText(int l_iOption) const;
    // the player's setting, or a scenario's ("viewScale", 1 by default: a test never depends on the setting)
    float f_ViewScale() const { return m_oScenario.m_fScenarioViewScale > 0.0f ? m_oScenario.m_fScenarioViewScale : m_oSettings.m_fViewScale; }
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
    int f_FogSeenWidth(const std::string& l_strId) const { auto l_itIt = m_mapFogSeenWidth.find(l_strId); return l_itIt == m_mapFogSeenWidth.end() ? 0 : l_itIt->second; }
    // The tiles the hero has stood on, a floor each (the mini map shows them green: where he has been; saved: "walked")
    std::vector<uint8_t>& f_WalkedOfFloor();
    void f_MarkWalked();
    std::vector<uint8_t>& f_FogSeenOfFloor();
    void f_DrawWalk3D();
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
    bool f_DrawStairSign(const toms::sStairLink& l_oS, float l_fX0, float l_fY0, float l_fTs);
    // The hero as his painted battle character (stage3d.json sprites "paintedHero"), standing on his tile, turned the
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
    void f_SetQuestTargetAsk(std::function<bool(const std::string&)> l_fn) { m_fnQuestTarget = std::move(l_fn); }
    // The first-person view's arrows on the screen (docs/gameplay/29 §1): its own object, made once with the game (its
    // size from stage3d.json "firstPerson" "pad", f_LoadStage3D, which also sets its step and turn events). The game
    // hands it the screen (f_FpPadScreen) with each press and draw.
    toms::sFpPadScreen f_FpPadScreen() const;
    float f_Walk3DHeight(const std::string& l_strKind) const;

private:
    std::function<bool(const std::string&)> m_fnQuestTarget;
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
    toms::cTitleScreen& m_oTitle;
    int& m_iHideMask;
    sCombatState& m_oCs;
    toms::sDialogueState& m_oDlg;
    sPlayer& m_oPl;
    const float& m_fWalk3DTile;
    cMapFloor& m_oFloor;
    toms::cOwnedGear& m_oGear;
    toms::sBattleViewState& m_oBView;
    toms::cStageNode::tSeen& m_mapFogSeen;
    toms::cStageNode::tWidths& m_mapFogSeenWidth;
    toms::cStageNode::tSeen& m_mapWalked;
    toms::cStageNode::tWidths& m_mapWalkedWidth;
    toms::sSaveState& m_oSave;
    bool& m_bPerfShown;
    toms::sScenarioState& m_oScenario;
};

}  // namespace toms
