// battle_system.h -- the battle as one object (docs/project/14 §9): starting a fight, its clock and bars, the hero's
// attacks and plays, skills and ultimates, the monsters' moves and specials, the attack beat, a boss's sequence, the
// fighters' rigs and effects, the 3D stage, the result. Made once by the game and handed the battle node's state, the
// battle data, the player and the progress object; it tells the game what happened on the bus.
#pragma once

#include "battle_commands.h"   // toms::cBattleCommands: the command menu
#include "battle_friend.h"      // toms::cBattleFriend: who climbs along
#include "battle_materials.h"   // toms::cBattleMaterials: what a monster is made of, its voice
#include "memory_echo.h"
#include "boss_show.h"           // toms::cBossShow: how a boss arrives, its second phase
#include "hero_voice.h"         // toms::cHeroVoice: his shouts with his attacks
#include "battle_music.h"       // toms::cBattleMusic: the track for the place, the boss and how far the fight is
#include "battle_places.h"      // toms::cBattlePlaces: where the fight takes place
#include "battle_shots.h"
#include "defend_stance.h"
#include "foe_traits.h"
#include "foe_closeup.h"
#include "key_finger.h"
#include "blow_queue.h"         // toms::cBlowQueue: a hit shows as it touches
#include "hero_blow.h"
#include "hero_approach.h"      // toms::cBattleShots: the camera behind the hero while he shoots
#include "game_fwd.h"   // every type below by name only; the .cpp includes what it looks into
#include "damage_formula.h"   // the hit pipeline (docs/gameplay/32 §9.4)

#include <map>
#include <memory>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>
#include <cstdint>

namespace toms {

// The data cBattleSystem works on, owned by the game (or its nodes): handed in once, when the game makes it.
struct sBattleSystemData {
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
    toms::cActorCast& m_oCast;
    toms::cTitleScreen& m_oTitle;
    toms::sSpriteSheet& m_oSprites;
    toms::sTouchPlaySettings& m_oTouchSettings;
    std::vector<glm::vec2>& m_vDebugSymbolPoints;
    std::vector<int>& m_vDebugSymbolTimesMs;
    int& m_iFxGpuThresholdOverride;

};

class cBattleSystem : private sBattleSystemData {
public:
    using sData = sBattleSystemData;
    explicit cBattleSystem(const sData& l_oD);
    ~cBattleSystem();

    void f_StartCombat(const sEnemyInst& l_oE);   // alone
    // A far weaker monster beaten on the map, with no battle (docs/gameplay/58): how easy it would be, and the win's pay (m_oCs.m_oResult)
    toms::sQuickFoe f_QuickFoe(const sEnemyInst& l_oE) const;
    void f_WinAtOnce(const sEnemyInst& l_oE, const std::vector<sEnemyInst>& l_vParty);
    void f_StartCombat(const sEnemyInst& l_oE, const std::vector<sEnemyInst>& l_vParty);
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
    void f_AutoCommand(toms::eAutoBattleDo l_eDo, const std::string& l_strId, int l_iFoe);   // a row of the command menu
    void f_AutoAttack(bool l_bOk);      // the attack's play: all its points, or a third
    void f_AutoAnswer(bool l_bOk);      // a monster's attack beat
    void f_AutoSkillPlay(bool l_bOk);   // a move's play (the hero's, or the answer to a monster's special guard)
    // The command menu (docs/gameplay/41; battle_commands.h; battle_system_commands.cpp): the hero chooses Attack, Defend, Magic
    // or Item when he is ready; the monsters' bars fill meanwhile, but none attacks before his command is finished.
    void f_SetUpCommands();
    toms::cBattleCommands& f_Commands() { return m_oCommands; }
    const toms::cBattleCommands& f_Commands() const { return m_oCommands; }
    const toms::cDefendStance& f_Defend() const { return m_oDefend; }
    bool f_ShotShown() const;           // the camera is behind the hero, his targets in the middle of the picture
    bool f_HeroAtFoe() const;           // a close weapon's jump (docs/gameplay/41 §4; battle_system_approach.cpp): he stands in front of the monster
    bool f_HeroAtHome() const;
    int f_CloseupFoe() const { return m_oCloseup.f_Weight(false) > 0.5f ? m_oCloseup.f_Foe() : -1; }   // the camera is close on this one
    bool f_MomentAsks() const;   // a monster's attack waits for its answer: the heads' words make way for its marks
    bool f_ShotOver() const { return m_oShots.f_Weight(false) <= 0.0f; }
    void f_StepCommands(int l_iDtMs);   // each frame of the fight: the menu opens when he is ready
    // The magic (docs/gameplay/33; battle_system_magic.cpp): a spell learned, with the MP for it: its sign is drawn (a special
    // move), then it lands.
    bool f_MagicShown() const;      // any spell learned
    bool f_MagicCast(const std::string& l_strSpellId);           // false: not learned, not enough MP or not now
    void f_StepPoison(int l_iDtMs);  // the poison ticks, the monsters' and the hero's (the fight's own time)
    // The pointer over the battle (design pixels; 0 down, 1 held, 2 up), every frame: the weapon's own play
    // (touch_play.h) reads it. The session leaves out a press that lands on a button (battle.rml .btn).
    void f_BattlePointer(int l_iPhase, float l_fX, float l_fY);
    bool f_BattleFinger(const toms::sKeyFingerFrame& l_oF);   // the same by keys or a gamepad (key_finger.h)
    bool f_FingerRing(glm::vec2& l_v2At) const;
    // S7 (equipment actives, first slice): the 4th battle action -- a no-op unless the currently
    // equipped gear grants one (equippedActives()) and it hasn't been spent this battle already.
    void f_BattleTapActive();
    // Several monsters (docs/gameplay/13 §4.6): the target is the next (+1) / previous (-1) monster standing, or that one.
    void f_BattleCycleTarget(int l_iDir);
    void f_BattleSetTarget(int l_iFoe);
    const std::vector<toms::sBattleEvent>& f_BattleEvents() const;
    // The pace (docs/gameplay/13 §6.3): "cooldown" / "stamina" for the battles from now on (and the one running); ""
    // goes back to the weapon's or data/battle.json's. The battle editor's switch; a scenario's "battle": {"pace"}.
    void f_SetBattlePace(const std::string& l_strPace);
    std::string f_BattlePace() const;
    // The battle editor: end the battle as won (every monster falls) / fire a monster's event now (its index in
    // enemies.json "events"). Both no-ops without a battle.
    void f_DebugForceWin();
    bool f_BattleCellsOn() const;
    // the cells on the screen: revealed, and a special attack coming (or just gone: they linger, then shrink away)
    bool f_BattleCellsVisible() const;
    // a moment when everything waits and only the monster is shown: the first danger's, or a boss's introduction
    bool f_CellIntroOn() const;
    // A boss's introduction (the owner, 2026-11-14, Q82: "a special opening to introduce the boss (like Mega Man)"):
    // enemies.json "intro": true; battle.json feelFx "bossIntro". The fight waits; the camera goes low and close on it,
    // it poses, its particles and its sting, a banner slides in and its name types in letter by letter.
    // f_StartBossIntro arms it; f_BeginBossIntro plays it once the first frame is on screen and startDelayMs (0.3 s) passed.
    void f_StartBossIntro(int l_iFoe);
    toms::sEntrancePose f_EntranceNow(int l_iFoe) const;                        // (these: battle_system_boss.cpp, boss_show.h)
    void f_StepEntrance(int l_iFoe, int l_iLeftBefore);
    void f_StartGroundFx(const std::string& l_strFx, int l_iFoe, bool l_bFlat = false);
    bool f_DropsIn(const std::string& l_strEnemy) const;                        // this boss falls from the sky: nobody sees it before
    bool f_FoeStillAway(int l_iFoe) const;
    bool f_StepBossPhase();
    void f_SkipBossIntro();
    void f_BeginBossIntro(int l_iFoe);
    void f_StartCellIntro(int l_iFoe);
    void f_BattleMoveToCell(int l_iCell);
    void f_BattleStepCell(int l_iDx, int l_iDy);
    bool f_FreePlayRunning() const;
    void f_SetReduceEffects(bool l_bOn);
    // Settings > 3D battle (Q95): full, light (the stage without shadows or point lights: faster)
    void f_CycleBattle3DMode();
    bool f_Battle3DLight() const;
    void f_DebugFireFoeEvent(int l_iFoe, int l_iEvent);
    // The battle editor: the ultimate's charge full now (the owner, 2026-11-25: "I want to try special attack in battle
    // editor"); G or its button then uses it. False: no battle running.
    // The battle editor's Symbols tab: its circle_symbols.json in use now (Save), and one symbol on every staff attack
    // (Try; empty points: back to the table's own picks).
    void f_DebugSetCircleSymbols(const nlohmann::json& l_jFile);
    void f_DebugForceCircleSymbol(const std::vector<glm::vec2>& l_vPoints, const std::vector<int>& l_vTimesMs);
    bool f_DebugFillUltimate();
    int f_BattleFoeCount() const;
    // The battle editor: a monster's enemies.json record, edited while it fights. Every foe of that id in the running
    // battle takes the new numbers at once: HP (its current HP keeps its share), ATK, DEF, the attack interval (the
    // wind-up under way keeps how far along it is), moves, look, break points and events. No battle: nothing.
    void f_DebugUpdateMonster(const std::string& l_strId, const nlohmann::json& l_jRecord);
    int f_BattleFoeMoveMs(int l_iFoe) const;
    std::vector<std::string> f_BattleFoeIds() const;
    void f_SetBattleLogToStderr(bool l_bOn);
    bool f_CombatWon() const;
    bool f_CombatActive() const;
    // Dismisses the post-victory pause (mirrors handleTouch's existing tap-to-dismiss) -- the
    // keyboard path (Enter/Space) had no equivalent before this fix, so "press any key to
    // continue" never actually worked from a keyboard.
    // The result screen closed: back to the map, or a boss sequence's next fight (game_gauntlet.cpp)
    void f_DismissVictory();
    // The hero's 3D figure with his weapon (data/actors3d.json; docs/engine/29_3D_HERO.md): the
    // clip the battle's status picks --
    //   charge   the attack bar waits for the tap (held, shaking, for as long as it waits)
    //   attack   a tap that hit; miss: a tap that dealt nothing (played to its end)
    //   idle     the bar recovers for the next round (and after the fight)
    // It replaces the battle screen's player picture. battleRigState(): the status shown ("" = none: no such weapon).
    const std::string& f_BattleRigState() const;
    bool f_BattleRigReady() const;
    // Particle emitters above this many particles run on the GPU (GameSettings::particleGpuThreshold;
    // `toms_game --fx-gpu-threshold=N` overrides it for this run without saving it).
    int f_ParticleGpuThreshold() const;
    void f_OverrideParticleGpuThreshold(int l_iN);
    // Tests (toms_game --battle-tuning=default): the battle bars' built-in values instead of data/battle.json, so a
    // screenshot of a fight does not change whenever the tuning does.
    void f_UseDefaultBattleTuning();
    const toms::sWeaponPlayTable& f_WeaponPlay() const;
    // Where the battle screen's attack track shows its points, in design pixels (GameUi reads its layout each frame), so
    // the track's hint particles land on them.
    void f_SetComboPointsOnScreen(std::vector<glm::vec2> l_vPts);
    // Where the battle screen laid out the player's and the monsters' boxes (battle.rcss #player / .foe .fbox: x, y, w, h in
    // design pixels; GameUi reads them each frame): the fighters, their particles and damage numbers are placed in them.
    // An auto-play run's seed (docs/gameplay/34 §4): each fight's plays and dice come from it and the fight's number, so the
    // same run goes the same way. 0: as before (fixed in scenario tests, else new every fight).
    void f_SetRollSeed(uint32_t l_uSeed);
    // an auto-play run's saved state (run_states.h): the dice of the fights and how many fights were rolled
    uint32_t f_RollSeed() const;
    uint32_t f_RollFights() const;
    toms::cBossShow& f_BossShow() { return m_oBossShow; }
    void f_SetUpUltimates(const nlohmann::json& l_jFile);   // data/boss_ultimates.json, once
    void f_SetUpDodge(const nlohmann::json& l_jFile);       // ...its games
    bool f_DodgeOn() const;                                 // one is played now: everything else waits
    void f_DodgeUi(toms::sUiBattle& l_oB) const;
    bool f_UltimateShown() const;                           // one is on the screen: the battle's own screen makes way
    const toms::cUltimateShow& f_Ultimate() const { return *m_upUltimate; }
    void f_SetRollFights(uint32_t l_uN);
    std::mt19937& f_DamageRng();
    // Nothing shown (a replay's jump, an offscreen auto-play run; docs/gameplay/34 §6.7): what only draws is not kept up (the
    // place's air effects, the braziers, the camera's breathing). What decides the fight (its clips' events) still runs.
    void f_SetNoVisuals(bool l_bOn);
    // An auto-play run or its replay: the times are battle.json's, never the figures' clips or the camera, so the run goes the
    // same way offscreen and watched (docs/gameplay/34 §6)
    void f_SetFixedTimes(bool l_bOn);
    // Whether the battle screen still has to lay this fight out (the plays wait for it): the host lays the UI out at once
    bool f_WantsLayout() const;
    void f_SetBattleBoxes(const glm::vec4& l_v4Player, const std::vector<glm::vec4>& l_vFoes);
    // ---- the battle in 3D (docs/gameplay/21_BATTLE_3D.md): a 3D stage drawn by the host, the 3D fighters standing in it ----
    // The host draws the battle's picture (a scripted run only when asked, --battle-3d=on): set once when it starts.
    void f_SetBattle3DAllowed(bool l_bAllowed);
    const nlohmann::json* f_PlaceNamed(const std::string& l_strPlace) const;   // "": the floor's look; null: no 3D place
    void f_AskPlace(const std::string& l_strPlace) { m_strAskedPlace = l_strPlace; }   // the next fight is there (a cinematic's); "": as usual
    void f_LoadBattleFxFile();
    // This battle's stage (battle.json "stages3d", battle_places.h) while a battle is shown;
    // null: none.
    const nlohmann::json* f_Battle3DStage() const;
    // The stage of the floor the player is on (null: none, or 3D not allowed), battle or not: the host loads it in the
    // background as soon as the floor is entered, so a battle opens at once.
    nlohmann::json f_Battle3DStageForFloor() const;
    // The fires' and the flashes' lights, strongest first (the renderer takes a few).
    std::vector<sBattle3DLight> f_Battle3DLights() const;
    // The stage is drawn this frame and the fighters stand in it
    bool f_SceneOn() const;
    // The camera for a screen of this shape (width / height): the stage's shot (a narrow screen widens the view so
    // both fighters stay in it) and its slow breathing.
    // device: the backbuffer's size; canvas: where the design canvas sits in it (x, y, w, h device pixels). The stage
    // fills the whole backbuffer, but the fighters are drawn only on the canvas: the view widens until the canvas
    // holds the whole shot (else a hero near its edge is cut there, the owner 2026-11-11).
    sBattle3DCamera f_Battle3DCamera(const glm::vec2& l_v2Device, const glm::vec4& l_v4Canvas) const;
    // The host drew the stage this frame through viewProj into the whole device (its size in pixels); the design canvas
    // sits at designInDevice (x, y, w, h in device pixels). on = false: no stage this frame.
    void f_SetBattle3DView(bool l_bOn, const glm::mat4& l_mat4ViewProj, const glm::vec2& l_v2Device, const glm::vec4& l_v4DesignInDevice);
    bool f_Battle3DOn() const;
    // The host is still loading this battle's stage: only darkness meanwhile (then the stage fades in).
    void f_SetBattle3DComing(bool l_bComing);
    // Where the shown fighters stand: x, y, z their feet, w the shadow's radius (metres).
    std::vector<glm::vec4> f_Battle3DShadows() const;
    sCombatState& f_Combat();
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
    int f_FoeMoveMs(const sBattleFoe& l_oF, const toms::sMoveDef& l_oM) const;
    // the hero's attack, its last hit's pause included: no monster strikes in it (attack_holds_foe_fire)
    bool f_HeroAttackBusy() const;
    // A monster's attack is on: the hero's attack bar cools down and charges on through it (combat_system.h)
    void f_StepHeroBarInFoeAttack(int l_iDtMs);
    // The damage pipeline (damage_formula.h; the owner, 2026-12-08): the hero's hit on a monster and a monster's on the
    // hero, steps 1-4 (dodge, crit, ATK / 2 - DEF / 4, spread); the metal body's cap; "Critical!" / "Miss" over l_iWho
    toms::sHitRoll f_RollHeroHit(int l_iFoe);
    toms::sHitRoll f_RollFoeHit(int l_iFoe, int l_iAtk);
    int f_MetalCap(int l_iFoe, int l_iDmg, bool l_bCrit);
    // The monsters' specials (foe_traits.h; docs/gameplay/34 §2.5; battle_system_traits.cpp)
    int f_ShellHit(int l_iFoe, int l_iDmg);          // the hero's hit: its resistance to the weapon, its whole shell (a skill or a spell cracks it)
    float f_WeaponMul(int l_iFoe) const;             // what the weapon in hand does to it (docs/gameplay/17 §10)
    void f_CrackShell(int l_iFoe);
    void f_RageCheck(int l_iFoe);
    void f_AfterWeaponAttack(int l_iFoe, int l_iDealt, bool l_bUltimate);   // its thorns; the word about its shell
    void f_FoeHeals(int l_iFoe, int l_iHp, const char* l_pszTrait);         // regen, drain
    void f_TraitTip();                               // how to beat it, the first time its kind is met
    int f_MemoryHit(int l_iFoe, int l_iDmg);   // its whole shell (f_ShellHit); a remembered monster that knows this move already takes less (memory_echo.h)
    void f_NoteCommand(const toms::sCommandChoice& l_oC);
    void f_StepEchoes();                             // their starlight, once the fight stands
    void f_PopHitRoll(const toms::sHitRoll& l_oRoll, int l_iWho);
    // The ultimate may be used now (its gauge full, the hero free to attack): its button is gray when not
    bool f_SuperUsable() const;
    int f_SuperCap() const;   // how far the charge goes on filling: the steps of the weapon's longest chained ultimate
    bool f_AttackRunning() const;
    glm::vec4 f_TouchArea() const;
    void f_ArmTouchPlay(bool l_bUltimate, int l_iPoints);
    toms::sTouchPlaySettings f_TouchSettingsFor(toms::ePlayType l_eType) const;
    int f_NormalHitDamage(int l_iFoe) const;
    void f_PlaceBattle3DBoxes();
    // Design pixels -> world metres for an effect standing in the scene: pixel `anchor` at `at`, `metresPerPx` a pixel,
    // upright, parallel to the screen (facing the camera). Column 2 is the plane's normal.
    glm::mat4 f_Battle3DSpriteMatrix(const glm::vec2& l_v2Anchor, const glm::vec3& l_v3At, float l_fMetresPerPx) const;
    // The fighters (docs/engine/29_3D_HERO.md §4; battle_system_actors.cpp)
    const toms::sActorDef* f_CastDefOf(int l_iWho) const;    // whom data/actors3d.json gives it
    toms::cActor3D* f_ActorOf(int l_iWho) const;             // the one playing; null: its files are not here yet, or nothing is drawn
    bool f_ActorChanged(int l_iWho) const;
    std::unique_ptr<toms::cActor3D> f_MakeActor(int l_iWho);
    float f_FoeHeight(const sEnemyInst& l_oE) const;         // metres
    void f_StepGauntletWaiting(int l_iDtMs);
    void f_StandActor(int l_iWho, toms::cActor3D& l_oA) const;
    void f_DrawActor(int l_iWho);
    void f_OnActorCue(int l_iWho, const toms::sActorCue& l_oC);
    // The hero's blow and its contact (docs/gameplay/42 §6.1; battle_system_blow.cpp)
    nlohmann::json f_BlowRules() const;                      // battle.json "blow"
    int f_ContactMs() const;                                 // the clip he has just started touches the monster after this
    void f_StartBlow(const toms::sHeroBlow& l_oB, int l_iMs);
    void f_StepBlows(int l_iDtMs);
    void f_LandBlow(const toms::sHeroBlow& l_oB);
    void f_PlayHitFx(const std::string& l_strFx, int l_iFoe, float l_fScale = 1.0f, float l_fDeg = 0.0f);
    void f_RecoilFoe(int l_iFoe, const std::string& l_strStyle, float l_fCutDeg);
    glm::vec3 f_TouchPoint(int l_iFoe) const;
    int f_FoeHpShown(int l_iFoe) const;                      // its HP as the player has seen it: a blow on its way is not in it
    bool f_BlowsOnTime(int l_iWant) const;                   // so many landed, each with its arrow (a test asks)
    void f_HeroClipStarted();
    void f_PlayReleaseFx(const std::string& l_strFx);
    void f_StepBeatActor(int l_iDtMs);
    int f_ClipDt(int l_iWho, int l_iDtMs) const;             // the time its clip moves on: a 3D one's goes on through a beat and an introduction
    std::string f_BeatClip(const toms::cActor3D& l_oA) const;
    bool f_BeatClipOn(int l_iFoe, std::string& l_strClip);
    bool f_PlayActorFx(const std::string& l_strEffect, int l_iWho);
    void f_StartWorldFx(const std::string& l_strEffect, int l_iWho, toms::sFxPlace l_oP);
    void f_FollowActorFx(toms::sFxPlace& l_oP, int l_iWho) const;
    void f_DrawWorldFx(toms::fx::cEffectInstance& l_oFx, const toms::sFxPlace& l_oP);
    bool f_ActorOnScreen(int l_iWho, bool l_bWeapon, glm::vec2& l_v2Out) const;
    glm::vec3 f_Battle3DHeroFeet() const;   // where he is, in the air too
    glm::vec3 f_Battle3DHeroHome() const;   // his own spot, with his step between the cells
    glm::vec3 f_HeroGround() const;         // the ground under him
    glm::vec3 f_FighterGround(int l_iWho) const;
    // A stage point in design pixels (ok = in front of the camera); pxPerMetre: how big a metre is there.
    glm::vec2 f_Battle3DToDesign(const glm::vec3& l_v3P, bool& l_bOk, float* l_pPxPerMetre = nullptr) const;
    void f_AddBattle3DFlash(int l_iWho, int l_iDelayMs);
    void f_Battle3DDangerShot(int l_iFoe, bool l_bIntro);
    void f_StartFoePower(int l_iFoe, bool l_bIntro);
    void f_UnleashFoePower(int l_iFoe);
    bool f_FoeCharging(int l_iFoe) const;
    void f_KnockDownHero();
    bool f_HeroDown() const;
    void f_DrawBattle3DStageFx();
    glm::vec3 f_Battle3DMark(int l_iWho) const;
    float f_Battle3DHeight(int l_iWho) const;
    int f_BattleFloorNumber() const;
    void f_StartLoseMoment();
    std::string f_EndClip() const;
    bool f_PartWon() const;      // one fight of a sequence won, more to come: no victory pose, he goes back to his spot and waits
    bool f_HeroClipOn() const;   // his attack, miss, hurt, landing or jump back is still playing
    void f_StepPartWon();        // ...home, idle and the fallen down: on to the next fight
    void f_PlayAnswerClip();
    const toms::sComboTier* f_ComboTier() const;
    void f_ComboWord();
    bool f_FreeHit(const toms::sTouchHit& l_oH);
    void f_PlayHit(const toms::sTouchHit& l_oH);
    bool f_TrackCut();
    void f_StopOwnAttack();
    // the monsters' rhythm and the "!" (16 §4): its "!" shows; the "!" length of its move
    bool f_FoeWarning(int l_iFoe) const;
    int f_MoveWarnMs(const toms::sMoveDef& l_oM) const;
    // skills (16 §6): start one (owner -1: the player's; a monster index: its special guard), its time, a show's beat
    void f_StartSkill(const toms::sSpecialMove& l_oDef, int l_iOwner);
    std::string f_BoundUltimate() const;   // the move bound to the weapon held (or a scenario's): "" for none
    void f_UseMoveAsUltimate(const toms::sSpecialMove& l_oD);   // the gauge spent, the move cuts in (the button, the skill picker)
    void f_UpdateSkill(int l_iDtMs);
    void f_SkillBeat(const toms::sShowBeat& l_oB, glm::vec2 l_v2At);
    void f_EndSkill();
    glm::vec2 f_SkillCentre() const;
    void f_HeroShout(const std::string& l_strOutcome);
    void f_AttackCry();   // his shout with an attack, once each (hero_voice.h)
    void f_FollowBowPlay();
    glm::vec2 f_SkillShapeCentre(const toms::sSpecialMove& l_oD) const;
    std::string f_SkillName() const;
    int f_TrainingRunsLeft() const;
    bool f_StartTraining(const std::string& l_strMonster);
    std::vector<const toms::sSpecialMove*> f_WeaponMoves(const std::string& l_strWeapon) const;   // a weapon's ultimates, as its battle menu lists them
    void f_EndTraining();
    void f_StepTouchPlay(int l_iDtMs);
    void f_TouchPlayed(int l_iIndexBefore, int l_iHitsBefore);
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
    void f_StartGauntlet(const sEnemyInst& l_oBoss, const std::vector<sEnemyInst>& l_vGuards, bool l_bRounds = true);
    // Packs of a maze near each other (docs/gameplay/38 §4b): fought one after another in the same way, with no boss
    void f_StartPacks(const std::vector<sEnemyInst>& l_vLeads, const std::vector<std::vector<sEnemyInst>>& l_vParties);
    void f_BeginGauntlet();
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
    void f_SetFoeRigState(int l_iFoe, const std::string& l_strState);
    void f_UpdateMonsterRig(int l_iDtMs);
    // the place's own effects in the air (battle.json "stages3d" "air")
    void f_UpdatePlace(int l_iDtMs);
    // the fight's 3D place and its music (docs/gameplay/42 §4, §9; battle_system_scene.cpp)
    const nlohmann::json* f_FightPlace() const;
    void f_StepBattleMusic(int l_iDtMs);
    std::string f_FoeWord(int l_iFoe, const char* l_pszField) const;            // a word of its enemies.json record ("material", "voice")
    void f_PlayFoeVoice(int l_iFoe, const std::string& l_strWhat);              // "hurt", "die", "roar" (battle.json "voices"; bound to it)
    void f_HitMaterial(int l_iFoe, const std::string& l_strStyle);              // what it is made of answers the blow
    int f_FoeContactMs(int l_iFoe, const toms::sMoveDef& l_oMove) const;        // how long until its attack reaches the hero
    bool f_FoeStrikes(int l_iFoe) const;
    std::string f_FoeAttackKind(int l_iFoe, const toms::sMoveDef& l_oMove) const;
    void f_PlayResultMusic(bool l_bWon);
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
    // a boss's ultimate (docs/gameplay/56; ultimate_show.h; battle_system_ultimate.cpp): its own animation, effects and camera
    void f_ReadyUltimates();                                 // a fight starts: its effects' file, when a monster here has one
    bool f_StartUltimate(int l_iFoe);                        // false: its move has none, the plain introduction
    void f_StepUltimate(int l_iDtMs);
    void f_OnUltimateCue(const toms::sUltimateCue& l_oC);
    void f_ApplyUltimate(sBattle3DCamera& l_oC, const glm::vec2& l_v2Device, const glm::vec4& l_v4Canvas) const;
    void f_UltimateLight(std::vector<sBattle3DLight>& l_vOut) const;
    void f_PlayUltimateCue(const toms::sUltimateCue& l_oC, int l_iFoe, float l_fScale);
    // ...and the small game it is dodged by (docs/gameplay/57; dodge_game.h; battle_system_dodge.cpp)
    bool f_StartDodge(int l_iFoe);                           // false: its move has none, the lit cells
    void f_ReadyDodge();
    void f_StepDodge(int l_iDtMs);
    void f_OnDodge(toms::eDodgeEvent l_eE, int l_iN);
    void f_EndDodge();
    void f_DodgeStruck();                                    // the ultimate hit: the rock he stood behind breaks
    glm::vec3 f_DodgeLaneAt(float l_fAlong, float l_fFront) const;
    glm::vec3 f_DodgeStep() const;                           // how far from his spot he has run
    bool f_DodgeRuns(float& l_fYaw) const;
    void f_DodgeWaveFx(int l_iFoe, bool l_bLands);
    void f_BreakRockFx(int l_iRock);
    void f_DrawRockPieces(toms::cActor3D& l_oRock, const glm::vec3& l_v3At, int l_iMs);
    glm::vec3 f_StrikeFeet() const;                          // where an ultimate strikes: him, or the rock before him
    void f_DrawDodgeRocks();
    void f_DodgeShadows(std::vector<glm::vec4>& l_vOut) const;
    void f_ApplyDodge(sBattle3DCamera& l_oC, const glm::vec2& l_v2Device, const glm::vec4& l_v4Canvas) const;
    std::string f_UltimateOf(int l_iFoe) const;              // the first of its moves that is one; "": none
    bool f_UltimateDue(int l_iFoe);                          // it is badly hurt and has not done it since: now, once
    void f_BossOpener(int l_iFoe);
    // a monster attack's beat (docs/gameplay/27 §2; game_moment.cpp)
    bool f_UseAttackMoment(int l_iFoe) const;
    void f_StartAttackMoment(int l_iFoe);
    bool f_NextHitComes(int l_iFoe);
    void f_PromptSound(int l_iFoe);
    void f_StepAttackMoment(int l_iDtMs);
    bool f_MomentOn() const;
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
    void f_HitSpray(const toms::sTouchHit& l_oH, toms::sHeroBlow& l_oB);
    void f_WandCues();
    void f_BowGather(int l_iDtMs);
    glm::vec2 f_FighterCentre(int l_iWho) const;
    glm::vec2 f_WeaponPoint() const;
    const nlohmann::json& f_FeelFx() const;
    // The attack track's hint (the owner 2026-10-24: the timing was hard): a point's window entered, or a point hit.
    void f_ComboHint(int l_iPoint, bool l_bHit);
    glm::vec4 f_FighterBox(int l_iWho) const;
    bool f_FightersIn3D() const;   // the hero and the first monster are 3D figures, face to face (a test asks; docs/engine/29 §4)
    void f_UpdateBattleFx(int l_iDtMs);
    std::vector<std::string> f_CombatParts(const sEnemyInst& l_oE, const std::vector<sEnemyInst>& l_vParty) const;
    int f_FoeMoveMp(int l_iFoe, const std::string& l_strMove) const;
    void f_InitFoeMp(sBattleFoe& l_oF) const;
    void f_StartAttackPause(bool l_bHero);
    void f_ShowDamage(int l_iDmg, int l_iWho, const std::string& l_strStyle);   // the number and the monster's flinch, now
    void f_PopDamage(int l_iDmg, int l_iWho, const std::string& l_strStyle, int l_iDelayMs = -1);   // -1: battle.json's hit_number_delay_ms
    const toms::sTutorialStep* f_TutorialStepNow() const;
    void f_TutorialGoTo(int l_iStep);
    void f_TutorialEvent(const std::string& l_strType, int l_iWho, const std::string& l_strDetail);

private:
    bool f_HeroReady() const;
    bool f_ActionOn() const;
    void f_EndTurn();                       // the hero's command is finished: he recovers, the monsters may attack
    std::string f_GaugeWhy() const;         // "" when the ultimate's gauge is full
    std::vector<std::string> f_BattleItems() const;
    void f_AutoMenuView(toms::sAutoBattle& l_oB) const;      // auto-play: what the open menu offers
    std::vector<toms::sCommandRow> f_CommandRows(toms::eCommandPage l_ePage, const std::string& l_strElement) const;
    std::vector<toms::sCommandRow> f_MainRows() const;
    std::vector<toms::sCommandRow> f_AttackRows() const;
    std::vector<toms::sCommandRow> f_ElementRows() const;
    std::vector<toms::sCommandRow> f_SpellRows(const std::string& l_strElement) const;
    std::vector<toms::sCommandRow> f_ItemRows() const;
    void f_OnCommandEvent(const toms::sCommandEvent& l_oE);
    void f_DoCommand(const toms::sCommandChoice& l_oC);      // at once, or as soon as the camera is behind him
    void f_RunCommand(const toms::sCommandChoice& l_oC);
    bool f_MayAct() const { return m_oCommands.f_Choosing() || m_bCommandStarts; }
    bool f_ShotFor(const toms::sCommandChoice& l_oC, std::vector<int>& l_vTargets) const;   // he shoots: the monsters it looks at
    void f_SetUpApproach();
    bool f_JumpsIn() const;                                  // the weapon worn is a close one
    bool f_ApproachFor(const toms::sCommandChoice& l_oC) const;
    void f_StartApproach();
    bool f_SkillJumpsIn(int l_iDtMs);                        // true: his move waits for the jump
    void f_StepApproach(int l_iDtMs);
    void f_JumpDust();
    glm::vec3 f_ApproachSpot(int l_iPlace) const;            // in front of this monster (-1: his own spot)
    std::string f_JumpClip() const;
    bool f_FoesHeld() const { return m_oCommands.f_HoldsFoes() || m_oApproach.f_On(); }   // no monster attacks before he is back
    const toms::sSpecialMove* f_UltimateMove() const;        // the move the weapon's ultimate is; null: a harder play
    void f_StepShots(int l_iDtMs);                           // each frame, the fight waiting or not
    void f_StepCloseup(int l_iDtMs);                         // the camera close on the monster picked, or attacking
    void f_ApplyCloseup(sBattle3DCamera& l_oC, const glm::vec2& l_v2Tan) const;
    void f_ApplyShot(sBattle3DCamera& l_oC, const glm::vec2& l_v2Tan, const glm::vec3& l_v3Sway) const;
    void f_UseBattleItem(const std::string& l_strId);
    void f_StartDefend();

    toms::cBattleCommands m_oCommands;
    toms::cDefendStance m_oDefend;            // the Defend command's guard, while it lasts
    toms::cFoeTraits m_oTraits;               // the monsters' specials
    std::vector<std::string> m_vTipped;       // ... the kinds whose tip was shown since the game started
    toms::cBattleShots m_oShots;
    toms::cFoeCloseup m_oCloseup;
    toms::cKeyFinger m_oFinger;
    bool m_bFingerRing = false;
    toms::cBattlePlaces m_oPlaces;
    std::string m_strAskedPlace;
    toms::cBattleMusic m_oMusic;
    toms::cHeroVoice m_oVoice;
    toms::cBattleMaterials m_oMaterials;
    toms::cBossShow m_oBossShow;
    std::unique_ptr<toms::cUltimateShow> m_upUltimate;
    std::unique_ptr<toms::cDodgeGame> m_upDodge;              // how an ultimate is dodged
    std::vector<std::unique_ptr<toms::cActor3D>> m_vDodgeRocks;
    int m_iDodgeChargeMs = 0;
    int m_iDodgeTook = -1;                    // the rock that takes the wave shown now
    std::shared_ptr<toms::res::cParticleRes> m_spUltimateFx;   // its effects, held while a monster here has one
    bool m_bUltimateLands = false;            // the hit being resolved is an ultimate's: its looks are its own
    toms::cMemoryGuard m_oMemory;             // what the remembered monsters have seen of him
    toms::cBattleFriend m_oFriend;          // who climbs along with the hero (docs/gameplay/49 §6.4)
    bool m_bEchoLit = false;
    toms::cHeroApproach m_oApproach;
    toms::cBlowQueue m_oBlows;                // the hero's blows on their way
    toms::sCommandChoice m_oWaiting;          // chosen, waiting for the camera (m_bWaiting)
    bool m_bWaiting = false, m_bCommandStarts = false;
    toms::cDamageFormula m_oDamage;           // its rules: battle.json "damageFormula", read as each fight starts
    std::mt19937 m_oDamageRng{20261208u};     // the dodges, crits and spreads (fixed in scenario runs, as the plays')
    bool m_bNoVisuals = false;                // f_SetNoVisuals
    bool m_bFixedTimes = false;               // f_SetFixedTimes
    uint32_t m_uRollSeed = 0;                 // an auto-play run's seed (0: none): each fight's plays and rolls from it (docs/gameplay/34 §4)
    uint32_t m_uRollFights = 0;               // fights begun since the seed was set
};

}  // namespace toms
