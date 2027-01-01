// auto_pilot.h -- auto-play (docs/gameplay/34 §3, phase B; the owner, 2026-12-13): an AI that walks the floors, fights
// and climbs the tower by itself, at an adjustable speed, until it is stopped or stops on its own with a reason.
//
// Pure logic, its own object (docs/project/12 §8). The game makes it once and, while it plays, hands it each update what
// a player would see (sAutoView: the screen, the floor, the hero, the battle); it answers with one command (sAutoCmd: a
// step, Enter, Esc, a dialogue choice, an item, a battle command), which the game carries out by its own rules, as a
// player's input (cGame::f_AutoStep, game_auto.cpp). It never reaches into the game.
//
//   walking   Dijkstra over the floor it is shown; goals: keys always, events and NPCs once, items with chance `loot`,
//             monsters with chance `detour` when the fight looks safe, doors and gates with their key, then the stairs up.
//             A detour is at most `detourSteps` steps (12; Q188). It remembers each floor (the tiles walked, its rolls),
//             so a floor it comes back to is not rolled again. With no way on it tries again with a larger limit, also
//             going back down to what it left: 12 -> 20, after 5 failed tries 50, after 5 more it stops (Q189).
//   fighting  every battle command succeeds with the chance `success` (by floor with `successRamp`; Q191): an attack's
//             play (all its points, or a third of them), the answer to a monster's attack beat, the guard on a "!", a
//             step off the lit danger cells, a move's play. When the command menu opens (docs/gameplay/41) it takes thinkMs to
//             pick: a potion under `hpBelow`, the ultimate when its gauge is full, a spell on a weakness or when low, else Attack
//             (Q196, Q197); the play it then gets takes playMs.
//   chests    a revealed locked chest (data/chests.json) when it holds one of its keys: bumped, so it opens.
//   stopping  the Stop button; dead (`stopOnDeath`); an ending; the floor `stopAt` or the top reached; the target `until`
//             (a run flag) set; `maxMinutes` of
//             game time; a screen it cannot leave; no way on -- each with its reason in the result.
//   result    f_ResultJson: the settings it ran with and what happened (per floor, per fight, the totals) and a text log, for
//             the Auto-play panel's comparison (auto_panel.h) and docs/gameplay/34 §6-7.
#pragma once
#include "game_names.h"   // toms::item_use
#include <cstdint>
#include "run_progress.h"   // sAutoProgress
#include <json.hpp>
#include <map>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace toms {

// A challenge the auto-player met (docs/gameplay/34 §8): its kind and outcome in result.json "challenges"
namespace auto_challenge {
inline constexpr const char g_pszMonster[] = "monster";
inline constexpr const char g_pszEvent[]   = "event";   // name-ok
inline constexpr const char g_pszSkipped[] = "skipped";   // name-ok; left: its expected loss over the hero's HP (an event: always)
inline constexpr const char g_pszWon[]     = "won";
inline constexpr const char g_pszLost[]    = "lost";
inline constexpr const char g_pszLeft[]    = "left";      // name-ok; the monster ran
}  // namespace auto_challenge

// ---- the settings (assets/data/autoplay.json "profiles"; the panel's fields; docs/gameplay/34 §3.1)
struct sAutoProfile {
    std::string m_strName;                    // assets/data/autoplay.json "profiles" "name"
    int m_iThinkMs = 400;                     // how long it takes to decide and react (its next goal; its answer in a fight)
    int m_iPlayMs = 1000;                     // an attack's play: how long a person takes over it (a pull, the cuts), after the reaction
    float m_fSpeed = 1.0f;                    // game updates a frame (1 = real time; the panel and --sim raise it)
    float m_fSuccess = 0.7f;                  // each battle command succeeds with this chance (Q191)
    std::vector<std::pair<int, float>> m_vSuccessRamp;   // [floor n, success]: from that floor on (empty: m_fSuccess)
    float m_fDetour = 0.6f;                   // the chance it goes for a monster it can reach (0: hurries on)
    float m_fLoot = 0.9f;                     // the same for an item
    std::vector<int> m_vDetourSteps{12, 20, 50};   // the detour limit, then its larger tries (Q188, Q189)
    int m_iRetries = 5;                       // failed tries at each limit before the next
    std::string m_strItemUse = item_use::g_pszLowHp;   // toms::item_use: never / lowHp / always
    float m_fHpBelow = 0.35f;
    bool m_bUltimate = true, m_bSpells = true;   // it uses the ultimate when its gauge is full / spells (Q197)
    float m_fDefendAt = 0.0f;                 // Defend when a monster's hit would take this share of his max HP (0: never; docs/gameplay/34 §3.3)
    bool m_bOpenGates = false;                // gates an event opens count as open (a sim that plays no events)
    bool m_bStopOnDeath = true;
    int m_iMaxMinutes = 600;                  // game time
    std::string m_strStopAt;                  // a floor id: stop on reaching it ("" the top)
    // the target (a quick check): a run flag; it stops, done, once the game has set it ("chest.opened.chest_f05",
    // "chest.revealed.chest_f05", "event_<id>"; "" none). The game tells it (sAutoView::m_bTargetMet)
    std::string m_strUntil;
    bool m_bChestKeys = false;                // each chest's key given at the start (the game: one a chest of data/chests.json)
    uint32_t m_uSeed = 1;
    int m_iStepMs = 110;                      // its walking pace (a held arrow's: cHeroMover::m_iRepeatMs)
    // given at the run's start (docs/gameplay/34 §4): {"flags": [run flags], "items": [item ids]}, so a sim that is not
    // about the story is not stopped by it
    nlohmann::json m_jGrant;
};
sAutoProfile f_AutoProfileFromJson(const nlohmann::json& l_jJ, const sAutoProfile& l_oBase = sAutoProfile{});
nlohmann::json f_AutoProfileToJson(const sAutoProfile& l_oP);
float f_AutoSuccessAt(const sAutoProfile& l_oP, int l_iFloorN);   // the success on floor n (its ramp)

// ---- what it is shown
enum class eAutoScreen { None, Battle, Victory, Dialogue, Notice, StairsConfirm, Store, Ending, MiniGame, Menu, Title, Other };
const char* f_AutoScreenName(eAutoScreen l_eS);

enum class eAutoThing { Monster, Item, Key, Npc, Event, Gate, Cage, StairsUp, StairsDown, Door, Chest };
struct sAutoThing {
    eAutoThing m_eKind = eAutoThing::Item;
    int m_iX = 0, m_iY = 0, m_iW = 1, m_iH = 1;   // its tiles (a big monster covers 2 x 2)
    std::string m_strId;                       // monster / item / NPC id; a gate's key; a door's key item; a chest's id
    std::vector<std::string> m_vKeys;          // a chest: the keys that open it (any one)
    bool m_bLocked = false;                    // stairs locked by an event (not a goal)
    bool m_bBoss = false;
    int m_iHp = 0, m_iAtk = 0, m_iDef = 0, m_iExp = 0, m_iIntervalMs = 4000;   // a monster's numbers
    int m_iHeal = 0;                           // an item: the HP it gives
    bool m_bStatItem = false;                  // an item that raises a stat (a gem): used at once
    bool m_bChallenge = false;                 // "challenge": true (the stage's object or the monster's record): placed to be
                                               // beaten later or with every command right; never needed (docs/gameplay/34 §8)
};
struct sAutoFloor {
    std::string m_strId;                       // "F03"
    int m_iN = 0;                              // its number in the tower (1..)
    int m_iW = 0, m_iH = 0;
    std::vector<uint8_t> m_vWall;              // w x h: 1 a wall (or off the map)
    std::vector<sAutoThing> m_vThings;         // what is on it (not taken, not beaten)
};
struct sAutoHero {
    int m_iX = 0, m_iY = 0;
    int m_iHp = 0, m_iMaxHp = 1, m_iAtk = 0, m_iDef = 0, m_iLv = 1, m_iExp = 0, m_iGold = 0;
    int m_iMp = 0, m_iMaxMp = 0, m_iCrystals = 0;
    std::string m_strWeapon, m_strArmor, m_strTalent;   // the gear worn (the records: the hero's status a floor)
    std::vector<std::string> m_vInv;           // item ids (keys too)
    std::map<std::string, int> m_mapHeal;      // potion id -> HP it gives (those carried)
    std::vector<std::string> m_vStatItems;     // gems carried (used at once)
};
// A spell he could cast now: learned, with the MP for it, on the monster it does the most to
struct sAutoSpell {
    std::string m_strId;
    int m_iFoe = 0;                            // its target
    int m_iDamage = 0;                         // about what it does, on every monster it hits, after their resistance
    bool m_bWeak = false;                      // that monster is weak to it
};
struct sAutoBattle {
    bool m_bChoosing = false;                  // the command menu is open: his turn to pick (docs/gameplay/41)
    bool m_bUltimateReady = false;             // ...the gauge is full
    std::map<std::string, int> m_mapHeal;      // ...the potions he can drink -> the HP each gives
    std::vector<sAutoSpell> m_vSpells;         // ...the spells he can cast
    int m_iHitDamage = 0;                      // ...about what his plain attack does to the target, all its points hit
    bool m_bCanDefend = false;                 // ...Defend: no guard lasts now
    int m_iFoeHit = 0;                         // ...about what the hardest monster standing does to him, unanswered
    int m_iFoesHp = 0;                         // ...the HP all of them have left
    bool m_bCanAttack = false;                 // the chosen attack's play is there
    bool m_bMomentAnswer = false;              // a monster's attack beat waits for the answer
    bool m_bWarn = false;                      // a "!" over a monster: the guard answers it
    bool m_bSkillPlay = false;                 // a move's play waits for the player's touches
    bool m_bSkillOwn = false;                  // ...the hero's own (an ultimate, a spell), not the answer to a monster's
    int m_iCols = 3, m_iRows = 2, m_iHeroCell = 4;
    uint32_t m_uDanger = 0;                    // the cells a coming hit covers (bit = cell)
    int m_iHeroHp = 0, m_iHeroMaxHp = 1;
    std::vector<std::string> m_vFoes;          // the monsters' ids
    int m_iExpAll = 0, m_iGoldAll = 0;         // what they give together (the fight's record)
    int m_iHeroNormal = 0, m_iHeroSpecial = 0, m_iHeroMagic = 0;   // the attacks made so far in this fight, by kind
    int m_iFoeNormal = 0, m_iFoeSpecial = 0, m_iFoeMagic = 0;
};
struct sAutoView {
    int m_iGameMs = 0;                         // game time since the run began
    eAutoScreen m_eScreen = eAutoScreen::None;
    int m_iChoices = 0;                        // a dialogue's choices
    bool m_bStairsUp = true;                   // the stairs' confirm: up
    bool m_bLost = false;                      // a battle was lost this update
    bool m_bWon = false;                       // a battle was won this update
    bool m_bTop = false;                       // the last floor of the tower is cleared (the story's end)
    bool m_bTargetMet = false;                 // the profile's target (m_strUntil) is set in the game
    sAutoFloor m_oFloor;                       // valid when m_eScreen is None (walking)
    sAutoHero m_oHero;
    sAutoBattle m_oBattle;                     // valid in Battle
};

// ---- what it asks
enum class eAutoCmd { None, Step, Confirm, Cancel, Choose, UseItem, Attack, Answer, Guard, MoveCell, SkillPlay, Command };   // (a record keeps the number: a new one goes last)
enum class eAutoBattleDo { Attack, Ultimate, Spell, Item, Defend };   // Command: what it picks in the battle's menu
struct sAutoCmd {
    eAutoCmd m_eKind = eAutoCmd::None;
    int m_iDx = 0, m_iDy = 0;                  // Step
    int m_iArg = 0;                            // Choose: the choice; MoveCell: the cell; Command: the monster (-1: the target)
    eAutoBattleDo m_eDo = eAutoBattleDo::Attack;   // Command
    bool m_bOk = true;                         // Attack / Answer / SkillPlay: done right (rolled by `success`)
    std::string m_strItem;                     // UseItem; Command: the spell or the potion
};

class cAutoPilot {
public:
    // ---- data in
    void f_Start(const sAutoProfile& l_oP);    // a new run: its memory and records cleared
    void f_Stop(const std::string& l_strReason);   // the Stop button (or the game: it ended)
    bool f_Running() const { return m_bRunning; }
    bool f_Done() const { return !m_bRunning && m_bStarted; }
    const std::string& f_StopReason() const { return m_strStop; }
    const sAutoProfile& f_Profile() const { return m_oP; }
    sAutoProfile& f_MutableProfile() { return m_oP; }   // the panel changes the speed while it plays
    // One update of the game: what is shown now and how much time went by; its one command
    sAutoCmd f_Step(const sAutoView& l_oV, int l_iDtMs);
    // ---- what it did
    nlohmann::json f_ResultJson() const;       // {"params", "result", "floors", "fights"} (docs/gameplay/34 §6.1)
    const std::vector<std::string>& f_Log() const { return m_vLog; }   // the run as text lines
    const std::vector<sAutoProgress>& f_Progress() const { return m_vProgress; }   // the simple log: floors, monsters cleared, the stop
    int f_Fights() const { return (int)m_vFights.size(); }
    int f_MaxFloor() const { return m_iMaxFloorN; }
    const std::string& f_Goal() const { return m_strGoal; }   // what it is going for (the panel)
    int f_DetourLimit() const;

    // ---- rules, without a pilot (unit tests)
    // The cost of every tile from (x, y) (Dijkstra, 4-way); -1: not reached. l_pPrev: each tile's tile before.
    static std::vector<int> f_Costs(const sAutoFloor& l_oF, const sAutoHero& l_oH, const std::set<int>& l_setSeenEvents, std::vector<int>* l_pPrev);
    // Its expected loss of HP fighting this monster with this success (the game's ATK / 2 - DEF / 4)
    static float f_ExpectedLoss(const sAutoHero& l_oH, const sAutoThing& l_oM, float l_fSuccess);
    static int f_Damage(int l_iAtk, int l_iDef);

private:
    struct sFloorMemory {
        std::set<int> m_setWalked;             // tiles (y * w + x)
        std::set<int> m_setSeenEvents, m_setTalked, m_setDoneGates;
        std::set<int> m_setBlocked;            // tiles a step into did nothing, three times: walls to it from now on
        std::map<int, bool> m_mapRoll;         // a thing's tile -> its roll (go for it or not), rolled once
        bool m_bVisited = false;
        int m_iN = 0;                          // its number in the tower
        int m_iLeft = 0;                       // goals it left here when it went on (going back finds them)
        int m_iLeftAt = 0;                     // the detour limit m_iLeft was counted at: only a larger one reaches more
        bool m_bRedo = false;                  // its talks and events cleared since (a stuck try): worth a visit at any limit
    };
    struct sFloorRecord {
        std::string m_strId;
        int m_iN = 0, m_iEnterMs = 0, m_iMs = 0, m_iFights = 0, m_iExp = 0, m_iGold = 0, m_iLvStart = 1, m_iLvEnd = 1;
        int m_iHpLost = 0, m_iSteps = 0, m_iItems = 0, m_iDeaths = 0;
        sAutoHero m_oHeroIn, m_oHeroOut;          // the hero's status on entering it and on leaving it (the last seen there)
    };
    struct sFightRecord {
        std::string m_strFloor, m_strFoes;
        int m_iStartMs = 0, m_iMs = 0, m_iHpBefore = 0, m_iHpAfter = 0, m_iHpLow = 0, m_iLv = 1, m_iExp = 0;   // HP low: the lowest in it
        int m_iAttacks = 0, m_iAttacksOk = 0, m_iAnswers = 0, m_iAnswersOk = 0;
        int m_iHeroNormal = 0, m_iHeroSpecial = 0, m_iHeroMagic = 0, m_iFoeNormal = 0, m_iFoeSpecial = 0, m_iFoeMagic = 0;   // as the battle counted them
        bool m_bWon = false;
        bool m_bChallenge = false;             // the fight was a challenge monster's
    };
    // A challenge met (docs/gameplay/34 §8): skipped (its expected loss over the hero's HP; an event: always), fought, its outcome
    struct sChallengeRecord {
        std::string m_strKind, m_strId, m_strFloor, m_strOutcome;
        int m_iX = 0, m_iY = 0, m_iMs = 0, m_iLv = 1, m_iHp = 0, m_iLoss = 0;
    };
    sAutoCmd f_Walk(const sAutoView& l_oV);
    sAutoCmd f_Fight(const sAutoView& l_oV);
    sAutoCmd f_PickCommand(const sAutoView& l_oV);   // the battle's menu is open (auto_pilot_command.cpp)
    sAutoCmd f_Screen(const sAutoView& l_oV);
    bool f_Roll(float l_fChance);
    float f_Success() const;
    void f_Record(const sAutoView& l_oV, int l_iDtMs);
    void f_ChallengeSkipped(const sAutoThing& l_oT, const sAutoHero& l_oH, int l_iTile, int l_iLoss);
    void f_Finish(const std::string& l_strReason);
    void f_Line(const std::string& l_strText);
    sFloorMemory& f_Mem() { return m_mapMem[m_strFloor]; }

    sAutoProfile m_oP;
    std::mt19937 m_oRng{1u};
    bool m_bRunning = false, m_bStarted = false;
    std::string m_strStop, m_strGoal;
    int m_iGameMs = 0, m_iThinkLeftMs = 0, m_iStepLeftMs = 0;
    // walking
    std::string m_strFloor;
    int m_iFloorN = 0, m_iMaxFloorN = 0;
    std::map<std::string, sFloorMemory> m_mapMem;
    std::vector<std::pair<int, int>> m_vPath;  // steps still to take (dx, dy)
    int m_iGoalTile = -1;
    int m_iStepFrom = -1, m_iStepTo = -1, m_iNoMove = 0;   // the last step: from, into; steps in a row that did not move
    bool m_bGoingDown = false, m_bGoingUp = false;
    bool m_bBacktrack = false;                 // gone back down for what was left (until it is back where it was stuck)
    int m_iTries = 0;                          // failed tries at no way on (Q189)
    std::string m_strStuckWhy;
    // the screen it is on, and since when
    eAutoScreen m_eScreen = eAutoScreen::None;
    int m_iScreenMs = 0;
    // fighting: one roll for each beat, warning and danger (their rising edges)
    bool m_bWasMoment = false, m_bWasWarn = false, m_bWasSkill = false, m_bSkillDone = false;
    uint32_t m_uWasDanger = 0;
    bool m_bDodge = false;
    bool m_bWasCanAttack = false, m_bWasChoosing = false;
    int m_iAttackLeftMs = 0;                   // the play still to go (an attack's, his own move's)
    int m_iPickLeftMs = 0;                     // the menu's: until it has picked
    // records
    std::vector<sFloorRecord> m_vFloors;
    std::vector<sFightRecord> m_vFights;
    std::vector<sChallengeRecord> m_vChallenges;
    std::set<std::string> m_setChallengeSeen;  // "<floor>@<tile>": a skipped challenge is written once
    std::string m_strGoalChallenge;            // the goal is this challenge monster (its fight is marked)
    bool m_bInFight = false;
    int m_iFightGold0 = 0;                     // the hero's gold when the fight began
    int m_iDeaths = 0, m_iItemsUsed = 0, m_iSteps = 0;
    int m_iLeftFights = 0;                     // fights in a row its monster left (a runner): 3 and that tile is given up
    int m_iProgressMs = 0;                     // game time of the last new thing (a tile, a fight, an item, a floor)
    sAutoHero m_oLastHero;
    sAutoFloor m_oLastFloor;                   // the floor as it last saw it (its map goes into the log at the stop)
    void f_LogMap();
    std::vector<std::string> m_vLog;
    std::vector<sAutoProgress> m_vProgress;
};

}  // namespace toms
