// battle_system.h -- the battle as one object (docs/project/14 §9): starting a fight, its clock and bars, the hero's
// attacks and plays, skills and ultimates, the monsters' moves and specials, the attack beat, a boss's sequence, the
// fighters' rigs and effects, the 3D stage, the result. Made once by the game and handed the battle node's state, the
// battle data, the player and the progress object; it tells the game what happened on the bus.
#pragma once

#include "game_types.h"   // the game's types (everything game.h knew before cGame)
#include "game_art.h"
#include "hero_progress.h"
#include "floor_rules.h"   // sLinkedEventsAsked
#include "damage_formula.h"   // the hit pipeline (docs/gameplay/32 §9.4)
#include "auto_pilot.h"   // toms::sAutoBattle (auto-play)

namespace toms {

// The battle's signals on the game's bus (game_events.h): what a fight asks of the other systems; the game answers each.
struct sFilesNeeded { std::vector<std::string> m_vParts; bool m_bBattle = false; };   // the web: wait for these files first
struct sArenaFightOver { bool m_bWon = false; bool* m_pTaken = nullptr; };          // the test arena: true = it takes the fight's end
struct sArenaNextAsked {};                                                         // the test arena's next fight
struct sClimbFightOver { bool m_bWon = false; };                                   // a climb counts the fight (docs/gameplay/27 §3.1)
struct sClimbDied {};                                                              // a climb's hero fell: its tally
struct sEndingAsked { std::string m_strEnding; };                                  // an ending starts
struct sFloorAsked { std::string m_strFloor; };                                    // load this floor (fresh)
struct sPlayerMenuCloseAsked {};                                                   // the player menu closes

class cBattleSystem {
public:
    // The data it works on, owned by the game (or its nodes): handed in once, when the game makes it.
    struct sData {
        sCombatState& m_oCs;
        toms::sBattleTuning& m_oTuning;
        toms::sCellRules& m_oCellRules;
        toms::sBattleViewState& m_oBView;
        toms::cAttackMoment& m_oAttackMoment;
        std::mt19937& m_oMoveRng;
        std::mt19937& m_oPlayRng;
        toms::sScenarioState& m_oScenario;
        sPlayer& m_oPl;
        toms::sGameContent& m_oData;
        toms::cTimerOwner& m_oBattleTimers;
        toms::cLocale& m_oLocale;
        toms::sGameSettings& m_oSettings;
        sArena& m_oArena;
        toms::cHeroProgress& m_oProgress;
        toms::cOwnedGear& m_oGear;
        std::set<int>& m_setTutorialSeen;
        bool& m_bBattleLogToStderr;
        sAudio& m_oAudio;
        toms::cCombatSystem& m_oCombat;
        toms::sMenuState& m_oMenuState;
        toms::sMetaSaveData& m_oMeta;
        sStage& m_oSt;
        toms::cFloorRules& m_oFloorRules;
        std::vector<std::pair<std::string, int>>& m_vNotifications;
        std::map<std::string, std::string>& m_mapEntityStatus;
        toms::cWeaponLevels& m_oWeaponLevels;
        toms::sTowerState& m_oTower;
        toms::cItemBook& m_oItems;
        std::string& m_strCurStage;
        sGauntlet& m_oGauntlet;
        toms::cEventBus& m_oBus;
        toms::cRunStoryState& m_oRun;
        std::map<std::string, toms::sMissionTracker>& m_mapMissionTrackers;
        toms::sTravelState& m_oTravel;
        sFileGate& m_oGate;
        cIRenderer*& m_pRen;
        const std::shared_ptr<toms::res::cParticleRes>& m_spBattleFxFile;
        toms::sSpecialMoveTable& m_oSpecialMoves;
        std::unique_ptr<toms::res::cResourceManager>& m_upRes;
        toms::cBattleNode& m_oBattle;
        toms::cTimerQueue& m_oTimers;
        std::mt19937& m_oShakeRng;
        toms::cGameArt& m_oArt;
        toms::cTitleScreen& m_oTitle;
        const std::shared_ptr<toms::res::cAnimRes>& m_spBackdrop;
        toms::sSpriteSheet& m_oSprites;
        toms::sTouchPlaySettings& m_oTouchSettings;
        std::vector<glm::vec2>& m_vDebugSymbolPoints;
        std::vector<int>& m_vDebugSymbolTimesMs;
        int& m_iFxGpuThresholdOverride;
    };
    explicit cBattleSystem(const sData& l_oD)
        : m_oCs(l_oD.m_oCs), m_oTuning(l_oD.m_oTuning), m_oCellRules(l_oD.m_oCellRules), m_oBView(l_oD.m_oBView), m_oAttackMoment(l_oD.m_oAttackMoment), m_oMoveRng(l_oD.m_oMoveRng), m_oPlayRng(l_oD.m_oPlayRng), m_oScenario(l_oD.m_oScenario), m_oPl(l_oD.m_oPl), m_oData(l_oD.m_oData), m_oBattleTimers(l_oD.m_oBattleTimers), m_oLocale(l_oD.m_oLocale), m_oSettings(l_oD.m_oSettings), m_oArena(l_oD.m_oArena), m_oProgress(l_oD.m_oProgress), m_oGear(l_oD.m_oGear), m_setTutorialSeen(l_oD.m_setTutorialSeen), m_bBattleLogToStderr(l_oD.m_bBattleLogToStderr), m_oAudio(l_oD.m_oAudio), m_oCombat(l_oD.m_oCombat), m_oMenuState(l_oD.m_oMenuState), m_oMeta(l_oD.m_oMeta), m_oSt(l_oD.m_oSt), m_oFloorRules(l_oD.m_oFloorRules), m_vNotifications(l_oD.m_vNotifications), m_mapEntityStatus(l_oD.m_mapEntityStatus), m_oWeaponLevels(l_oD.m_oWeaponLevels), m_oTower(l_oD.m_oTower), m_oItems(l_oD.m_oItems), m_strCurStage(l_oD.m_strCurStage), m_oGauntlet(l_oD.m_oGauntlet), m_oBus(l_oD.m_oBus), m_oRun(l_oD.m_oRun), m_mapMissionTrackers(l_oD.m_mapMissionTrackers), m_oTravel(l_oD.m_oTravel), m_oGate(l_oD.m_oGate), m_pRen(l_oD.m_pRen), m_spBattleFxFile(l_oD.m_spBattleFxFile), m_oSpecialMoves(l_oD.m_oSpecialMoves), m_upRes(l_oD.m_upRes), m_oBattle(l_oD.m_oBattle), m_oTimers(l_oD.m_oTimers), m_oShakeRng(l_oD.m_oShakeRng), m_oArt(l_oD.m_oArt), m_oTitle(l_oD.m_oTitle), m_spBackdrop(l_oD.m_spBackdrop), m_oSprites(l_oD.m_oSprites), m_oTouchSettings(l_oD.m_oTouchSettings), m_vDebugSymbolPoints(l_oD.m_vDebugSymbolPoints), m_vDebugSymbolTimesMs(l_oD.m_vDebugSymbolTimesMs), m_iFxGpuThresholdOverride(l_oD.m_iFxGpuThresholdOverride) {}

    void f_StartCombat(const sEnemyInst& l_oE, const std::vector<sEnemyInst>& l_vParty = {});
    // Battle System v2 (see CombatState's comment): each is a single instantaneous tap, safe to
    // call any time -- a no-op when combat isn't active or that specific bar is still cooling
    // down / the Super gauge isn't full, so callers (GameSession, handleTouch)
    // don't need to track any battle state themselves, just forward the tap.
    void f_BattleTapAttack();
    void f_BattleTapDefense();
    void f_BattleTapSuper();
    // Auto-play (docs/gameplay/34 §3; auto_pilot.h; battle_system_auto.cpp): what a player would see of the fight, and its
    // commands, each done right or wrong as the pilot rolled it, through the game's own rules (the damage, the beat, the guard)
    void f_AutoView(toms::sAutoBattle& l_oB) const;
    void f_AutoAttack(bool l_bOk);      // the attack's play: all its points, or a third
    void f_AutoAnswer(bool l_bOk);      // a monster's attack beat
    void f_AutoSkillPlay(bool l_bOk);   // a move's play (the hero's, or the answer to a monster's special guard)
    // The magic (docs/gameplay/33; battle_system_magic.cpp): the Magic button opens the spellbook (the fight waits while it
    // is open), an element, then a spell learned with the MP for it: its sign is drawn (a special move), then it lands.
    bool f_MagicShown() const;      // the button: any spell learned
    bool f_MagicUsable() const;     // ...not gray: the hero free to act (as the ultimate, without its gauge)
    void f_MagicOpen();
    void f_MagicClose();
    void f_MagicPickElement(const std::string& l_strElement);   // "": back to the elements
    bool f_MagicCast(const std::string& l_strSpellId);           // false: not learned, not enough MP or not now
    void f_StepPoison(int l_iDtMs);  // the poison ticks, the monsters' and the hero's (the fight's own time)
    // The pointer over the battle (design pixels; 0 down, 1 held, 2 up), every frame: the weapon's own play
    // (touch_play.h) reads it. The session leaves out a press that lands on a button (battle.rml .btn).
    void f_BattlePointer(int l_iPhase, float l_fX, float l_fY);
    // S7 (equipment actives, first slice): the 4th battle action -- a no-op unless the currently
    // equipped gear grants one (equippedActives()) and it hasn't been spent this battle already.
    void f_BattleTapActive();
    // Several monsters (docs/gameplay/13 §4.6): the target is the next (+1) / previous (-1) monster standing, or that one.
    void f_BattleCycleTarget(int l_iDir);
    void f_BattleSetTarget(int l_iFoe);
    const std::vector<toms::sBattleEvent>& f_BattleEvents() const { return m_oCs.m_vEvents; }
    // The pace (docs/gameplay/13 §6.3): "cooldown" / "stamina" for the battles from now on (and the one running); ""
    // goes back to the weapon's or data/battle.json's. The battle editor's switch; a scenario's "battle": {"pace"}.
    void f_SetBattlePace(const std::string& l_strPace);
    std::string f_BattlePace() const { return toms::f_PaceName(m_oCs.m_ePace); }
    // The battle editor: end the battle as won (every monster falls) / fire a monster's event now (its index in
    // enemies.json "events"). Both no-ops without a battle.
    void f_DebugForceWin();
    bool f_BattleCellsOn() const { return m_oCs.m_bActive && m_oCs.m_bCellsOn; }
    // the cells on the screen: revealed, and a special attack coming (or just gone: they linger, then shrink away)
    bool f_BattleCellsVisible() const {
        return f_BattleCellsOn() && m_oCs.m_bCellsShown && m_oCs.m_iCellsIdleMs < m_oCellRules.m_iHideAfterMs + m_oCellRules.m_iPopMs;
    }
    // a moment when everything waits and only the monster is shown: the first danger's, or a boss's introduction
    bool f_CellIntroOn() const { return m_oCs.m_iTravelMs > 0 || m_oCs.m_iRevealMs > 0 || m_oCs.m_iCellIntroMs > 0 || m_oCs.m_iBossIntroMs > 0 || m_oCs.m_iBossIntroFoe >= 0 || m_oCs.m_iIntroFoeFire >= 0; }
    // A boss's introduction (the owner, 2026-11-14, Q82: "a special opening to introduce the boss (like Mega Man)"):
    // enemies.json "intro": true; battle.json feelFx "bossIntro". The fight waits; the camera goes low and close on it,
    // it poses, its particles and its sting, a banner slides in and its name types in letter by letter.
    // f_StartBossIntro arms it; f_BeginBossIntro plays it once the first frame is on screen and startDelayMs (0.3 s) passed.
    void f_StartBossIntro(int l_iFoe);
    void f_BeginBossIntro(int l_iFoe);
    void f_StartCellIntro(int l_iFoe);
    void f_BattleMoveToCell(int l_iCell);
    void f_BattleStepCell(int l_iDx, int l_iDy);
    bool f_FreePlayRunning() const { return m_oCs.m_oTouch.f_Running() && toms::f_IsFreePlay(m_oCs.m_oTouch.f_Type()); }
    void f_SetReduceEffects(bool l_bOn);
    // Settings > 3D battle (Q95): full, light (the stage without shadows or point lights: faster), off (the painted backdrop)
    void f_CycleBattle3DMode();
    bool f_Battle3DLight() const { return m_oSettings.m_iBattle3D == 1; }
    void f_DebugFireFoeEvent(int l_iFoe, int l_iEvent);
    // The battle editor: the ultimate's charge full now (the owner, 2026-11-25: "I want to try special attack in battle
    // editor"); G or its button then uses it. False: no battle running.
    // The battle editor's Symbols tab: its circle_symbols.json in use now (Save), and one symbol on every staff attack
    // (Try; empty points: back to the table's own picks).
    void f_DebugSetCircleSymbols(const nlohmann::json& l_jFile) { m_oTuning.m_oCircleSymbols = toms::f_CircleSymbolsFromJson(l_jFile); }
    void f_DebugForceCircleSymbol(const std::vector<glm::vec2>& l_vPoints, const std::vector<int>& l_vTimesMs) {
        m_vDebugSymbolPoints = l_vPoints; m_vDebugSymbolTimesMs = l_vTimesMs;
    }
    bool f_DebugFillUltimate() { if (!m_oCs.m_bActive) return false; m_oCs.m_iSuperCharge = m_oRun.f_SuperMax(); return true; }
    int f_BattleFoeCount() const { return m_oCs.m_bActive ? (int)m_oCs.m_vFoes.size() : 0; }
    // The battle editor: a monster's enemies.json record, edited while it fights. Every foe of that id in the running
    // battle takes the new numbers at once: HP (its current HP keeps its share), ATK, DEF, the attack interval (the
    // wind-up under way keeps how far along it is), moves, look, break points and events. No battle: nothing.
    void f_DebugUpdateMonster(const std::string& l_strId, const nlohmann::json& l_jRecord);
    int f_BattleFoeMoveMs(int l_iFoe) const {   // the wait before its next move (the editor's check)
        return m_oCs.m_bActive && l_iFoe >= 0 && l_iFoe < (int)m_oCs.m_vFoes.size() ? m_oCs.m_vFoes[(size_t)l_iFoe].m_iMoveMs : 0;
    }
    std::vector<std::string> f_BattleFoeIds() const {   // the log's names (battleEventLine)
        std::vector<std::string> l_vV;
        for (const sCombatState::sFoe& l_oF : m_oCs.m_vFoes) l_vV.push_back(l_oF.m_oEnemy.m_strId);
        return l_vV;
    }
    void f_SetBattleLogToStderr(bool l_bOn) { m_bBattleLogToStderr = l_bOn; }
  // any overlay open (combat/dialogue/inventory/store/stage-select/stairs-confirm/title/in-game menu/ending)
    bool f_CombatWon() const { return m_oCs.m_bWon; }
    bool f_CombatActive() const { return m_oCs.m_bActive; }
    // Dismisses the post-victory pause (mirrors handleTouch's existing tap-to-dismiss) -- the
    // keyboard path (Enter/Space) had no equivalent before this fix, so "press any key to
    // continue" never actually worked from a keyboard.
    // The result screen closed: back to the map, or a boss sequence's next fight (game_gauntlet.cpp)
    void f_DismissVictory();
    // The battle picture of a weapon with a "battleAnim" (equipment_system.h; docs/engine/05_ANIMATION.md "Characters"): the
    // player's character clip with the weapon's clip at its hand, both on the clip the battle's status picks --
    //   charge   the attack bar waits for the tap (held, shaking, for as long as it waits)
    //   attack   a tap that hit; miss: a tap that dealt nothing (played to its end)
    //   idle     the bar recovers for the next round (and after the fight)
    // It replaces the battle screen's player picture. battleRigState(): the status shown ("" = none: no such weapon).
    const std::string& f_BattleRigState() const { return m_oBView.m_strBattleRigState; }
    bool f_BattleRigReady() const;
    // Particle emitters above this many particles run on the GPU (GameSettings::particleGpuThreshold;
    // `toms_game --fx-gpu-threshold=N` overrides it for this run without saving it).
    int f_ParticleGpuThreshold() const { return m_iFxGpuThresholdOverride >= 0 ? m_iFxGpuThresholdOverride : m_oSettings.m_iParticleGpuThreshold; }
    void f_OverrideParticleGpuThreshold(int l_iN) { m_iFxGpuThresholdOverride = l_iN; }
    // Tests (toms_game --battle-tuning=default): the battle bars' built-in values instead of data/battle.json, so a
    // screenshot of a fight does not change whenever the tuning does.
    void f_UseDefaultBattleTuning() { m_oTuning.m_fBarSlowScale = 1.0f; m_oTuning.m_fBarFastScale = 1.0f; m_oTuning.m_iBarCooldownMs = sCombatState::m_iBarCooldownMs;
                                    m_oCombat.m_oRules.m_iAttackPauseMs = 450; m_oTuning.m_iHitNumberDelayMs = 180; }
    const toms::sWeaponPlayTable& f_WeaponPlay() const { return m_oTuning.m_oWeaponPlay; }
    // Where the battle screen's attack track shows its points, in design pixels (GameUi reads its layout each frame), so
    // the track's hint particles land on them.
    void f_SetComboPointsOnScreen(std::vector<glm::vec2> l_vPts) { m_oBView.m_vComboPointsOnScreen = std::move(l_vPts); }
    // Where the battle screen laid out the player's and the monsters' boxes (battle.rcss #player / .foe .fbox: x, y, w, h in
    // design pixels; GameUi reads them each frame): the fighters, their particles and damage numbers are placed in them.
    // An auto-play run's seed (docs/gameplay/34 §4): each fight's plays and dice come from it and the fight's number, so the
    // same run goes the same way. 0: as before (fixed in scenario tests, else new every fight).
    void f_SetRollSeed(uint32_t l_uSeed) { m_uRollSeed = l_uSeed; m_uRollFights = 0; }
    // an auto-play run's saved state (run_states.h): the dice of the fights and how many fights were rolled
    uint32_t f_RollSeed() const { return m_uRollSeed; }
    uint32_t f_RollFights() const { return m_uRollFights; }
    void f_SetRollFights(uint32_t l_uN) { m_uRollFights = l_uN; }
    std::mt19937& f_DamageRng() { return m_oDamageRng; }
    // Nothing shown (a replay's jump, an offscreen auto-play run; docs/gameplay/34 §6.7): what only draws is not kept up (the
    // backdrop, its effects, the braziers, the camera's breathing). What decides the fight (its clips' events) still runs.
    void f_SetNoVisuals(bool l_bOn) { m_bNoVisuals = l_bOn; }
    // Whether the battle screen still has to lay this fight out (the plays wait for it): the host lays the UI out at once
    bool f_WantsLayout() const { return m_oCs.m_bActive && !m_oBView.m_bBattleBoxesKnown; }
    void f_SetBattleBoxes(const glm::vec4& l_v4Player, const std::vector<glm::vec4>& l_vFoes) {
        m_oBView.m_bBattleBoxesKnown = m_oCs.m_bActive && l_vFoes.size() >= m_oCs.m_vFoes.size();   // this battle's layout (all its monsters) is in
        m_oBView.m_v4PlayerBox = m_oBView.m_v4UiPlayerBox = l_v4Player;
        for (size_t l_nI = 0; l_nI < l_vFoes.size() && l_nI < (size_t)toms::g_iMaxFoes; l_nI++) m_oBView.m_arrFoeBox[l_nI] = m_oBView.m_arrUiFoeBox[l_nI] = l_vFoes[l_nI];
        if (m_oBView.m_bBattle3DOn) f_PlaceBattle3DBoxes();   // in 3D the boxes stand on the stage's marks (only their shape is the layout's)
    }
    // ---- the battle in 3D (docs/gameplay/21_BATTLE_3D.md): a 3D stage drawn by the host, the 2D fighters standing in it ----
    // The host can draw a 3D stage (mesh shaders, not --battle-3d=off): set once when it starts.
    void f_SetBattle3DAllowed(bool l_bAllowed) { m_oBView.m_bBattle3DAllowed = l_bAllowed; }
    // This battle's stage (battle.json "stages3d", chosen by floor like "backdrops") while a battle is shown and 3D is
    // allowed; null: none (the painted backdrop).
    const nlohmann::json* f_Battle3DStage() const;
    // The stage of the floor the player is on (null: none, or 3D not allowed), battle or not: the host loads it in the
    // background as soon as the floor is entered, so a battle opens at once.
    nlohmann::json f_Battle3DStageForFloor() const;
    // The fires' and the flashes' lights, strongest first (the renderer takes a few).
    std::vector<sBattle3DLight> f_Battle3DLights() const;
    // The fighters as objects of the 3D stage (docs/gameplay/21 §4.3): each fighter's 2D sprites are drawn in a world
    // group (IRenderer::f_BeginWorld) -- every pixel placed in metres on its feet, upright, facing the camera -- and the
    // host draws them in its scene: lit by the stage's lights, depth tested, nothing cut. Off: drawn on the screen.
    bool f_Battle3DSpritesOn() const;
    // The camera for a screen of this shape (width / height): the stage's shot (a narrow screen widens the view so
    // both fighters stay in it) and its slow breathing.
    // device: the backbuffer's size; canvas: where the design canvas sits in it (x, y, w, h device pixels). The stage
    // fills the whole backbuffer, but the fighters are drawn only on the canvas: the view widens until the canvas
    // holds the whole shot (else a hero near its edge is cut there, the owner 2026-11-11).
    sBattle3DCamera f_Battle3DCamera(const glm::vec2& l_v2Device, const glm::vec4& l_v4Canvas) const;
    // The host drew the stage this frame through viewProj into the whole device (its size in pixels); the design canvas
    // sits at designInDevice (x, y, w, h in device pixels). on = false: no stage this frame.
    void f_SetBattle3DView(bool l_bOn, const glm::mat4& l_mat4ViewProj, const glm::vec2& l_v2Device, const glm::vec4& l_v4DesignInDevice);
    bool f_Battle3DOn() const { return m_oBView.m_bBattle3DOn; }
    // The host is still loading this battle's stage: no painted backdrop meanwhile, only darkness (then the stage fades in).
    void f_SetBattle3DComing(bool l_bComing) { m_oBView.m_bBattle3DComing = l_bComing; }
    // Where the shown fighters stand: x, y, z their feet, w the shadow's radius (metres).
    std::vector<glm::vec4> f_Battle3DShadows() const;
    sCombatState& f_Combat() { return m_oCs; }
    // Battle System v2: resolveAttackTap/resolveDefenseTap fire the instant a bar is tapped,
    // reading its current (just-frozen) position -- resolveAttackTap applies damage to the enemy
    // directly (and calls finishCombatWin on a kill); resolveDefenseTap only banks a shield, it
    // doesn't apply damage itself. resolveEnemyClockFire runs whenever the enemy's own real-time
    // clock completes: it spends (and clears) whatever shield is currently banked, or applies full
    // damage if none is, and calls finishCombatLose on a kill. The UI shows either bar at its live
    // auto-moving position (frozen while cooling down after a tap).
    void f_ResolveAttackTap();
    // Battle v3: the combo ended -- its damage, then the cooldown. played: a touch play's result (else the track's)
    void f_ResolveCombo(const toms::sComboResult* l_pPlayed = nullptr);
    toms::ePlayType f_BattlePlayType() const;
    bool f_FoeReadyToFire() const;
    int f_FoeMoveMs(const sCombatState::sFoe& l_oF, const toms::sMoveDef& l_oM) const;
    // the hero's attack, its last hit's pause included: no monster strikes in it (attack_holds_foe_fire)
    bool f_HeroAttackBusy() const { return m_oCombat.f_HeroBusy(m_oCs, f_AttackRunning()); }
    // A monster's attack is on: the hero's attack bar cools down and charges on through it (combat_system.h)
    void f_StepHeroBarInFoeAttack(int l_iDtMs);
    // The damage pipeline (damage_formula.h; the owner, 2026-12-08): the hero's hit on a monster and a monster's on the
    // hero, steps 1-4 (dodge, crit, ATK / 2 - DEF / 4, spread); the metal body's cap; "Critical!" / "Miss" over l_iWho
    toms::sHitRoll f_RollHeroHit(int l_iFoe);
    toms::sHitRoll f_RollFoeHit(int l_iFoe, int l_iAtk);
    int f_MetalCap(int l_iFoe, int l_iDmg, bool l_bCrit);
    void f_PopHitRoll(const toms::sHitRoll& l_oRoll, int l_iWho);
    // The ultimate may be used now (its gauge full, the hero free to attack): its button is gray when not
    bool f_SuperUsable() const;
    bool f_AttackRunning() const { return m_oCs.m_oCombo.f_Running() || (m_oCs.m_oTouch.f_Running() && m_oCs.m_oTouch.f_Started()); }
    glm::vec4 f_TouchArea() const;
    void f_ArmTouchPlay(bool l_bUltimate, int l_iPoints);
    toms::sTouchPlaySettings f_TouchSettingsFor(toms::ePlayType l_eType) const;
    int f_NormalHitDamage(int l_iFoe) const;
    void f_PlaceBattle3DBoxes();
    // Design pixels -> world metres for a 2D drawing standing in the scene: pixel `anchor` at `at`, `metresPerPx` a pixel,
    // upright, parallel to the screen (facing the camera). Column 2 is the plane's normal.
    glm::mat4 f_Battle3DSpriteMatrix(const glm::vec2& l_v2Anchor, const glm::vec3& l_v3At, float l_fMetresPerPx) const;
    void f_DrawBattle3DFighter(int l_iWho);
    glm::vec3 f_Battle3DHeroFeet() const;
    // A stage point in design pixels (ok = in front of the camera); pxPerMetre: how big a metre is there.
    glm::vec2 f_Battle3DToDesign(const glm::vec3& l_v3P, bool& l_bOk, float* l_pPxPerMetre = nullptr) const;
    void f_AddBattle3DFlash(int l_iWho, int l_iDelayMs);
    void f_Battle3DDangerShot(int l_iFoe, bool l_bIntro);
    void f_StartFoePower(int l_iFoe, bool l_bIntro);
    void f_UnleashFoePower(int l_iFoe);
    bool f_FoeCharging(int l_iFoe) const;
    void f_KnockDownHero();
    bool f_HeroDown() const { return m_oCs.m_iHeroDownMs > 0; }
    void f_DrawBattle3DStageFx();
    glm::vec3 f_Battle3DMark(int l_iWho) const;
    float f_Battle3DHeight(int l_iWho) const;
    int f_BattleFloorNumber() const;
    void f_StartLoseMoment();
    std::string f_EndClip() const;
    void f_PlayAnswerClip();
    const toms::sComboTier* f_ComboTier() const;
    void f_ComboWord();
    bool f_FreeHit(const toms::cTouchPlay::sHit& l_oH);
    void f_PlayHit(const toms::cTouchPlay::sHit& l_oH);
    void f_StopOwnAttack();
    // the monsters' rhythm and the "!" (16 §4): its "!" shows; the "!" length of its move
    bool f_FoeWarning(int l_iFoe) const;
    int f_MoveWarnMs(const toms::sMoveDef& l_oM) const;
    // skills (16 §6): start one (owner -1: the player's; a monster index: its special guard), its time, a show's beat
    void f_StartSkill(const toms::sSpecialMove& l_oDef, int l_iOwner);
    void f_UpdateSkill(int l_iDtMs);
    void f_SkillBeat(const toms::sShowBeat& l_oB, glm::vec2 l_v2At);
    void f_EndSkill();
    glm::vec2 f_SkillCentre() const;
    void f_HeroShout(const std::string& l_strOutcome);
    void f_FollowBowPlay();
    glm::vec2 f_SkillShapeCentre(const toms::sSpecialMove& l_oD) const;
    std::string f_SkillName() const;
    int f_TrainingRunsLeft() const;
    bool f_StartTraining(const std::string& l_strMonster);
    void f_EndTraining();
    void f_StepTouchPlay(int l_iDtMs);
    void f_TouchPlayed(int l_iIndexBefore, int l_iHitsBefore);
                      // 0 .. 1, the charge built while the attack waits
    void f_ResolveDefenseTap();
    void f_ResolveEnemyClockFire(int l_iFoe);
    // ---- the battle's rules (docs/gameplay/13; battle_rules.h) ----
    void f_ChooseFoeMove(int l_iFoe);
    void f_StepFoes(int l_iDtMs);
    // The player's hit of `dmg` on a foe: its HP, then its HP events (hpBelow, falls). The caller then checks the fall.
    void f_DamageFoe(int l_iFoe, int l_iDmg);
    void f_RunFoeEvents(int l_iFoe, const toms::sEventCheck& l_oCheck);
    void f_RunFoeActions(int l_iFoe, const nlohmann::json& l_jActions);
    void f_StunFoe(int l_iFoe, int l_iMs, float l_fDamage, bool l_bBroken);
    void f_FoeLook(int l_iFoe, const std::string& l_strState);
    void f_PlayerLook(const std::string& l_strState);
    void f_InterruptCombo(int l_iFoe);
    std::string f_FoeLogName(int l_iFoe) const;
    toms::ePace f_EffectivePace() const;
    int f_FoeBreakPoints(int l_iFoe) const;
    float f_PlayerHpPct() const;
    // A foe fell (its HP reached 0): its die clip, the log; the target moves on; the last one wins the battle.
    void f_FoeDown(int l_iFoe);
   // enemies.json "intro": a boss
    void f_StartGauntlet(const sEnemyInst& l_oBoss, const std::vector<sEnemyInst>& l_vGuards);
    void f_EndGauntlet();
    void f_StepGauntletTravel(int l_iDtMs);
    void f_FillGauntletUi(toms::sUiBattle& l_oB) const;
    glm::vec3 f_GauntletStepVec() const;
    void f_DrawGauntletWaiting();
    float f_FoeDarkness(int l_iFoe) const;
    bool f_AfterPlayerHit(const std::string& l_strHitLog, const std::string& l_strWinLog);
    // ---- the revamp (docs/gameplay/15) ----
    float f_BattleSpeed() const;
    void f_CycleBattleSpeed();
    int f_BattleFrame(int l_iDtMs);
    void f_FeelMoment(const std::string& l_strMoment);
    void f_PopWord(const std::string& l_strText, int l_iWho, const std::string& l_strStyle);
    void f_ShowBanner(const std::string& l_strText, const std::string& l_strKind, int l_iMs);
    void f_StartWinMoment();
    void f_BattleEvent(const std::string& l_strType, int l_iWho, int l_iWhom, int l_iValue = 0, const std::string& l_strNote = std::string());
    void f_FinishCombatWin();
    void f_FinishCombatLose();
    void f_LoadBattleRig();
    // clip: plays that clip of the character's .anim for the status (a result's "anim"), else the weapon's for it
    void f_SetBattleRigState(const std::string& l_strState, bool l_bRestart = false, const std::string& l_strClip = std::string(), float l_fSpeed = 1.0f);
    void f_UpdateBattleRig(int l_iDtMs);
    void f_DrawBattleRig();
    // (one rig a foe: m_oBView.m_vFoeRigs)
    std::string f_MonsterSprite(int l_iFoe) const;
    void f_SetFoeRigState(int l_iFoe, const std::string& l_strState);
    toms::sFighterLook f_MonsterLook(int l_iFoe) const;
    void f_UpdateMonsterRig(int l_iDtMs);
    // the battle's background (battle.json "backdrops", by floor; docs/gameplay/17 §19): m_oBView's backdrop
    void f_UpdateBattleBackdrop(int l_iDtMs);
    bool f_DrawBattleBackdrop();
    void f_LoadBattleFxFile();
    const toms::sWeaponFx* f_BattleWeaponFx(bool l_bTop = false) const;
    void f_PlayBattleFx(const std::string& l_strEffect, int l_iWho, int l_iDelayMs = 0);
    void f_FoeEffectsOnDeath(int l_iFoe);
    void f_PlayFoeSound(int l_iFoe, const std::string& l_strKey, float l_fPitch = 1.0f);
    // At a point of the screen (design pixels); overUi: over the battle screen's UI (the attack track).
    void f_PlayBattleFxAt(const std::string& l_strEffect, float l_fX, float l_fY, bool l_bOverUi, int l_iDelayMs = 0, float l_fScale = 1.0f,
                          float l_fRotationDeg = 0.0f);
    // The attack feel (docs/gameplay/20; data/battle.json "feelFx").
    void f_LaunchRain(const toms::sShowBeat& l_oB, int l_iFoe);
    // The magic's hits and looks (battle_system_magic.cpp): a hero spell's hit on its target (or every monster); true when
    // the fight or the move ended with it. A monster's spell: its raw damage, its looks, its poison on the hero.
    bool f_SpellHit(int l_iDmg);
    void f_SpellFoeFell(int l_iFoe, bool l_bWasTarget);
    int f_FoeSpellRaw(int l_iFoe, const toms::sSpellDef& l_oS);
    void f_FoeSpellFx(int l_iFoe, const toms::sSpellDef& l_oS, bool l_bReaches);
    void f_PoisonHero(int l_iFoe, const toms::sSpellDef& l_oS);
    // A monster's special attack (a powered move, feelFx "specialAttack"): its introduction before it lands (22 §4.2).
    void f_StartFoeIntro(int l_iFoe);
    void f_BossOpener(int l_iFoe);
    // a monster attack's beat (docs/gameplay/27 §2; game_moment.cpp)
    bool f_UseAttackMoment(int l_iFoe) const;
    void f_StartAttackMoment(int l_iFoe);
    void f_StepAttackMoment(int l_iDtMs);
    bool f_MomentOn() const { return m_oAttackMoment.f_On(); }
    void f_MomentUi(toms::sUiBattle& l_oB) const;
    // A monster attack's beat (docs/gameplay/27 §2): its own object, made once with the game (its rules from battle.json
    // "attackMoment" and its event set in f_SetUpAttackMoment). The game hands it the fight's facts with each call and
    // answers its events (f_OnAttackMomentEvent: sounds, feels, the hit resolved, the camera back).
    void f_SetUpAttackMoment(const nlohmann::json& l_jBattle);
    void f_OnAttackMomentEvent(const toms::sMomentEvent& l_oE);
    void f_LaunchBattleFx(const std::string& l_strEffect, glm::vec2 l_v2From, glm::vec2 l_v2To, int l_iFlightMs, const std::string& l_strImpact,
                          const std::string& l_strImpactSound);
    void f_FoeAttackFx(int l_iFoe, const toms::sMoveDef& l_oMove, bool l_bReaches);
    bool f_FoeIsBig(int l_iFoe) const;
    void f_HitSpray(int l_iFoe, const toms::cTouchPlay::sHit& l_oH);
    void f_WandCues();
    void f_BowGather(int l_iDtMs);
    glm::vec2 f_FighterCentre(int l_iWho) const { const glm::vec4 l_v4B = f_FighterBox(l_iWho); return {l_v4B.x + l_v4B.z * 0.5f, l_v4B.y + l_v4B.w * 0.5f}; }
    glm::vec2 f_WeaponPoint() const { const glm::vec4 l_v4B = f_FighterBox(-1); return {l_v4B.x + l_v4B.z * 0.731f, l_v4B.y + l_v4B.w * 0.493f}; }
    const nlohmann::json& f_FeelFx() const { return m_oTuning.m_jFeelFx; }
    // The attack track's hint (the owner 2026-10-24: the timing was hard): a point's window entered, or a point hit.
    void f_ComboHint(int l_iPoint, bool l_bHit);
    glm::vec4 f_FighterBox(int l_iWho) const { return l_iWho < 0 ? m_oBView.m_v4PlayerBox : m_oBView.m_arrFoeBox[std::min(l_iWho, toms::g_iMaxFoes - 1)]; }
    void f_UpdateBattleFx(int l_iDtMs);
    std::vector<std::string> f_CombatParts(const sEnemyInst& l_oE, const std::vector<sEnemyInst>& l_vParty) const;
    int f_FoeMoveMp(int l_iFoe, const std::string& l_strMove) const;
    void f_InitFoeMp(sCombatState::sFoe& l_oF) const;
    void f_StartAttackPause(bool l_bHero);
    void f_PopDamage(int l_iDmg, int l_iWho, const std::string& l_strStyle);
    const toms::sTutorialStep* f_TutorialStepNow() const;
    void f_TutorialGoTo(int l_iStep);
    void f_TutorialEvent(const std::string& l_strType, int l_iWho, const std::string& l_strDetail);

private:
    sCombatState& m_oCs;
    toms::sBattleTuning& m_oTuning;
    toms::sCellRules& m_oCellRules;
    toms::sBattleViewState& m_oBView;
    toms::cAttackMoment& m_oAttackMoment;
    std::mt19937& m_oMoveRng;
    std::mt19937& m_oPlayRng;
    toms::sScenarioState& m_oScenario;
    sPlayer& m_oPl;
    toms::sGameContent& m_oData;
    toms::cTimerOwner& m_oBattleTimers;
    toms::cLocale& m_oLocale;
    toms::sGameSettings& m_oSettings;
    sArena& m_oArena;
    toms::cHeroProgress& m_oProgress;
    toms::cOwnedGear& m_oGear;
    std::set<int>& m_setTutorialSeen;
    bool& m_bBattleLogToStderr;
    sAudio& m_oAudio;
    toms::cCombatSystem& m_oCombat;
    toms::cDamageFormula m_oDamage;           // its rules: battle.json "damageFormula", read as each fight starts
    std::mt19937 m_oDamageRng{20261208u};     // the dodges, crits and spreads (fixed in scenario runs, as the plays')
    bool m_bNoVisuals = false;                // f_SetNoVisuals
    uint32_t m_uRollSeed = 0;                 // an auto-play run's seed (0: none): each fight's plays and rolls from it (docs/gameplay/34 §4)
    uint32_t m_uRollFights = 0;               // fights begun since the seed was set
    toms::sMenuState& m_oMenuState;
    toms::sMetaSaveData& m_oMeta;
    sStage& m_oSt;
    toms::cFloorRules& m_oFloorRules;
    std::vector<std::pair<std::string, int>>& m_vNotifications;
    std::map<std::string, std::string>& m_mapEntityStatus;
    toms::cWeaponLevels& m_oWeaponLevels;
    toms::sTowerState& m_oTower;
    toms::cItemBook& m_oItems;
    std::string& m_strCurStage;
    sGauntlet& m_oGauntlet;
    toms::cEventBus& m_oBus;
    toms::cRunStoryState& m_oRun;
    std::map<std::string, toms::sMissionTracker>& m_mapMissionTrackers;
    toms::sTravelState& m_oTravel;
    sFileGate& m_oGate;
    cIRenderer*& m_pRen;
    const std::shared_ptr<toms::res::cParticleRes>& m_spBattleFxFile;
    toms::sSpecialMoveTable& m_oSpecialMoves;
    std::unique_ptr<toms::res::cResourceManager>& m_upRes;
    toms::cBattleNode& m_oBattle;
    static constexpr const char* m_pszBattleFxFile = toms::key::g_pszFxBattle;
    toms::cTimerQueue& m_oTimers;
    std::mt19937& m_oShakeRng;
    toms::cGameArt& m_oArt;
    toms::cTitleScreen& m_oTitle;
    const std::shared_ptr<toms::res::cAnimRes>& m_spBackdrop;
    static constexpr const char* m_pszMonsterBattleAnim = toms::key::g_pszAnimMonsterBattle;
    toms::sSpriteSheet& m_oSprites;
    toms::sTouchPlaySettings& m_oTouchSettings;
    std::vector<glm::vec2>& m_vDebugSymbolPoints;
    std::vector<int>& m_vDebugSymbolTimesMs;
    int& m_iFxGpuThresholdOverride;
};

}  // namespace toms
