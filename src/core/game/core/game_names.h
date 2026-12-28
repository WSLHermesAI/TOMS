// game_names.h -- every name the game code says: a fighter's or a map object's status and the clip it plays, a battle
// event, a feel moment, a pop-up word's style (the owner, 2026-11-26: "not allow hard code string ... must make a define
// or come from a setting file"; docs/project/12_CPP_NAMING.md §7).
//
// The game code writes toms::state::g_pszIdle, never "idle". A name that only data uses needs no line here: it stays in
// its data file. A new name the code needs is added here first. tools/naming/check_names.py (test lint.game_names)
// fails on a literal equal to any name below in the game's code.
#pragma once
#include <string_view>

namespace toms {

// A fighter's status and the clip it plays (looks.json states; the clips of a .anim or of a 3D figure, data/actors3d.json); a map object's status (map_objects.h).
namespace state {
inline constexpr const char g_pszIdle[]      = "idle";
inline constexpr const char g_pszCharge[]    = "charge";      // the hero's bar filling; a monster charging its special
inline constexpr const char g_pszAttack[]    = "attack";
inline constexpr const char g_pszAttackBig[] = "attack_big";  // the hero's ultimate
inline constexpr const char g_pszMiss[]      = "miss";
inline constexpr const char g_pszHurt[]      = "hurt";
inline constexpr const char g_pszHurtBig[]   = "hurt_big";
inline constexpr const char g_pszDie[]       = "die";
inline constexpr const char g_pszSpecial[]   = "special";     // a monster's special attack pose
inline constexpr const char g_pszPower[]     = "power";       // a monster powering up its special attack
inline constexpr const char g_pszTransform[] = "transform";
inline constexpr const char g_pszParry[]     = "parry";
inline constexpr const char g_pszWin[]       = "win";
inline constexpr const char g_pszRun[]       = "run";         // a 3D fighter's legs
inline constexpr const char g_pszWalk[]      = "walk";
inline constexpr const char g_pszJumpIn[]    = "jump_in";     // the hero with a close weapon: to the monster, down, and back (hero_approach.h)
inline constexpr const char g_pszLand[]      = "land";
inline constexpr const char g_pszJumpBack[]  = "jump_back";
inline constexpr const char g_pszWinBig[]    = "win_big";
inline constexpr const char g_pszWinPar[]    = "win_par";
inline constexpr const char g_pszLose[]      = "lose";
inline constexpr const char g_pszOpening[]   = "opening";     // a map object (a door) opening
inline constexpr const char g_pszGone[]      = "gone";        // a map object used up
inline constexpr const char g_pszBroken[]    = "broken";      // a monster whose guard broke
}  // namespace state

// A step of a boss sequence on its strip (game_gauntlet.cpp).
namespace gauntlet_step {
inline constexpr const char g_pszDone[] = "done";
inline constexpr const char g_pszNow[]  = "now";
inline constexpr const char g_pszNext[] = "next";
}  // namespace gauntlet_step

// The battle's event log (toms::BattleEvent::m_strType; --battle-log, the scenarios' "events", a monster's "events").
namespace battle_event {
inline constexpr const char g_pszPhase[]      = "phase";
inline constexpr const char g_pszActive[]     = "active";
inline constexpr const char g_pszBossIntro[]  = "bossIntro";
inline constexpr const char g_pszBreak[]      = "break";
inline constexpr const char g_pszChoose[]     = "choose";     // the command menu opened (docs/gameplay/41)
inline constexpr const char g_pszDefend[]     = "defend";     // the Defend command
inline constexpr const char g_pszItem[]       = "item";       // a potion used in the fight
inline constexpr const char g_pszCellIntro[]  = "cellIntro";
inline constexpr const char g_pszCombo[]      = "combo";
inline constexpr const char g_pszDanger[]     = "danger";
inline constexpr const char g_pszDodge[]      = "dodge";
inline constexpr const char g_pszDown[]       = "down";
inline constexpr const char g_pszEdited[]     = "edited";
inline constexpr const char g_pszEvent[]      = "event";
inline constexpr const char g_pszFlag[]       = "flag";
inline constexpr const char g_pszFlee[]       = "flee";
inline constexpr const char g_pszFoeIntro[]   = "foeIntro";
inline constexpr const char g_pszGauntlet[]   = "gauntlet";
inline constexpr const char g_pszGuard[]      = "guard";
inline constexpr const char g_pszGuardBreak[] = "guardBreak";
inline constexpr const char g_pszGuardEnd[]   = "guardEnd";
inline constexpr const char g_pszHeal[]       = "heal";
inline constexpr const char g_pszHeroDown[]   = "heroDown";
inline constexpr const char g_pszHit[]        = "hit";
inline constexpr const char g_pszIntent[]     = "intent";
inline constexpr const char g_pszInterrupt[]  = "interrupt";
inline constexpr const char g_pszLose[]       = "lose";
inline constexpr const char g_pszMove[]       = "move";
inline constexpr const char g_pszPace[]       = "pace";
inline constexpr const char g_pszParry[]      = "parry";
inline constexpr const char g_pszPower[]      = "power";
inline constexpr const char g_pszSay[]        = "say";
inline constexpr const char g_pszSeen[]       = "seen";       // a command a remembered monster sees through (docs/gameplay/49)
inline constexpr const char g_pszShout[]      = "shout";
inline constexpr const char g_pszSkill[]      = "skill";
inline constexpr const char g_pszSpellBreak[] = "spellBreak";
inline constexpr const char g_pszStagger[]    = "stagger";
inline constexpr const char g_pszStart[]      = "start";
inline constexpr const char g_pszStat[]       = "stat";
inline constexpr const char g_pszSummon[]     = "summon";
inline constexpr const char g_pszSuper[]      = "super";
inline constexpr const char g_pszTarget[]     = "target";
inline constexpr const char g_pszTransform[]  = "transform";
inline constexpr const char g_pszTravel[]     = "travel";
inline constexpr const char g_pszUnleash[]    = "unleash";
inline constexpr const char g_pszWin[]        = "win";
inline constexpr const char g_pszClimbEnd[]   = "climbEnd";    // a climb ended: 1 cleared, 0 a death (27 §3.1)
inline constexpr const char g_pszMoment[]     = "moment";      // a monster attack's beat began (27 §2)
inline constexpr const char g_pszMagic[]      = "magic";       // the hero cast a spell (docs/gameplay/33); its id
inline constexpr const char g_pszPoison[]     = "poison";      // a poison tick (docs/gameplay/33 §5): who, its damage
}  // namespace battle_event

// A feel moment (battle.json "feel": its hit stop, shake and sound; FeelSettings).
namespace moment {
inline constexpr const char g_pszHit[]       = "hit";
inline constexpr const char g_pszGreat[]     = "great";
inline constexpr const char g_pszPerfect[]   = "perfect";
inline constexpr const char g_pszParry[]     = "parry";
inline constexpr const char g_pszBlock[]     = "block";
inline constexpr const char g_pszBreak[]     = "break";
inline constexpr const char g_pszHurt[]      = "hurt";
inline constexpr const char g_pszHeavyHurt[] = "heavyHurt";
inline constexpr const char g_pszUltimate[]  = "ultimate";
inline constexpr const char g_pszPhase[]     = "phase";
inline constexpr const char g_pszWin[]       = "win";
}  // namespace moment

// A pop-up word's or number's style (its look in the battle UI).
namespace pop_style {
inline constexpr const char g_pszHit[]      = "hit";
inline constexpr const char g_pszGreat[]    = "great";
inline constexpr const char g_pszPerfect[]  = "perfect";
inline constexpr const char g_pszGuard[]    = "guard";
inline constexpr const char g_pszHurt[]     = "hurt";
inline constexpr const char g_pszParry[]    = "parry";
inline constexpr const char g_pszCrit[]     = "crit";        // "Critical!" (docs/gameplay/32 §9.4)
inline constexpr const char g_pszMiss[]     = "miss";        // "Miss!": dodged by the monster
inline constexpr const char g_pszBlock[]    = "block";
inline constexpr const char g_pszEarly[]    = "early";
inline constexpr const char g_pszChain[]    = "chain";
inline constexpr const char g_pszMove[]     = "move-";       // a move's name: "move-" + its tier ("move-hit")
inline constexpr const char g_pszMoveMiss[] = "move-miss";
inline constexpr const char g_pszWeak[]     = "weak";        // a spell on a weakness (docs/gameplay/33 §4)
inline constexpr const char g_pszResist[]   = "resist";      // a spell resisted, or no effect
inline constexpr const char g_pszPoison[]   = "poison";      // a poison tick, "Poisoned"
inline constexpr const char g_pszHeal[]     = "heal";        // a potion's HP or MP (docs/gameplay/41)
}  // namespace pop_style

// A scenario's battle "command": what a test picks in the command menu each turn (docs/gameplay/41).
namespace battle_command {
inline constexpr const char g_pszAttack[]   = "attack";      // the plain attack, on the target
inline constexpr const char g_pszWait[]     = "wait";        // nothing: the turn is given up
}  // namespace battle_command

// A monster attack's kind (battle.json "feelFx" "foeAttack").
namespace foe_attack {
inline constexpr const char g_pszStrike[]     = "strike";
inline constexpr const char g_pszSpell[]      = "spell";
inline constexpr const char g_pszSpecial[]    = "special";
inline constexpr const char g_pszBigSpecial[] = "bigSpecial";
inline constexpr const char g_pszBig[]        = "big";
}  // namespace foe_attack

// A hit's tier (a combo's result, battle.json "combo" "tiers"): also its feel moment and its number's style.
namespace tier {
inline constexpr const char g_pszMiss[]    = "miss";
inline constexpr const char g_pszHit[]     = "hit";
inline constexpr const char g_pszGreat[]   = "great";
inline constexpr const char g_pszPerfect[] = "perfect";
}  // namespace tier

// A boss's tier (enemies.json "bossTier"): picks the battle's music (battle.json "music" "boss"), the highest wins.
namespace boss_tier {
inline constexpr const char g_pszMini[]  = "mini";
inline constexpr const char g_pszStage[] = "stage";
inline constexpr const char g_pszFinal[] = "final";
}  // namespace boss_tier

// What a monster's voice says (battle.json "voices").
namespace foe_voice {
inline constexpr const char g_pszHurt[] = "hurt";
inline constexpr const char g_pszDie[]  = "die";
inline constexpr const char g_pszRoar[] = "roar";
inline constexpr const char g_pszReady[] = "ready";   // it gathers strength for a blow
}  // namespace foe_voice

// A banner's kind (f_ShowBanner).
namespace banner {
inline constexpr const char g_pszLine[]     = "line";
inline constexpr const char g_pszBreak[]    = "break";
inline constexpr const char g_pszUltimate[] = "ultimate";
}  // namespace banner

// What ends a tutorial step (battle.json "tutorial" "doneOn").
namespace tutorial_done {
inline constexpr const char g_pszHeroHit[] = "heroHit";
inline constexpr const char g_pszDodge[]   = "dodge";
inline constexpr const char g_pszGuarded[] = "guarded";
}  // namespace tutorial_done

// The guard's mode (battle.json "guard" "mode").
namespace guard_mode {
inline constexpr const char g_pszTiming[] = "timing";
inline constexpr const char g_pszWarn[]   = "warn";
inline constexpr const char g_pszBar[]    = "bar";
}  // namespace guard_mode

// A monster move's kind (moves.json "kind"; toms::MoveKind) and the plain move every monster has.
namespace move_kind {
inline constexpr const char g_pszStrike[] = "strike";
inline constexpr const char g_pszHeavy[]  = "heavy";
inline constexpr const char g_pszJabs[]   = "jabs";
inline constexpr const char g_pszSpell[]  = "spell";
inline constexpr const char g_pszGuard[]  = "guard";
}  // namespace move_kind

// The battle's pace (battle.json "pace"; toms::Pace).
namespace pace {
inline constexpr const char g_pszStamina[]  = "stamina";
inline constexpr const char g_pszCooldown[] = "cooldown";
}  // namespace pace

// A special move's use (special_moves.json "use").
namespace move_use {
inline constexpr const char g_pszUltimate[] = "ultimate";
inline constexpr const char g_pszSkill[]    = "skill";
inline constexpr const char g_pszGuard[]    = "guard";
}  // namespace move_use

// Where a play shows (weapon_play.json "around", special_moves.json play "around"). "hero" and "monster" are the
// other two; they stay literals for now (the same words name a look, a sprite kind and a beat's target).
namespace around {
inline constexpr const char g_pszCenter[]  = "center";    // the middle of the screen
inline constexpr const char g_pszBetween[] = "between";   // halfway between the hero and the monster he aims at
}  // namespace around

// How a weapon attacks (weapon_play.json "approach"; docs/gameplay/41).
namespace approach {
inline constexpr const char g_pszShoot[] = "shoot";   // from his place, the camera behind him
// where a scenario expects him ("heroAt")
inline constexpr const char g_pszAtMonster[] = "atMonster";
inline constexpr const char g_pszAtHome[]    = "atHome";
}  // namespace approach

// A mission's kind and state (missions.json; the save).
namespace mission {
inline constexpr const char g_pszDaily[]     = "daily";
inline constexpr const char g_pszOnce[]      = "once";
inline constexpr const char g_pszLocked[]    = "locked";
inline constexpr const char g_pszAvailable[] = "available";
inline constexpr const char g_pszActive[]    = "active";
inline constexpr const char g_pszCompleted[] = "completed";
inline constexpr const char g_pszClaimed[]   = "claimed";
inline constexpr const char g_pszFlag[]      = "flag";      // an objective: a flag set
inline constexpr const char g_pszDefeat[]    = "defeat";    // an objective: a monster beaten (targetId: its id)
inline constexpr const char g_pszCollect[]   = "collect";   // an objective: an item picked up
}  // namespace mission

// An event's trigger (events "trigger"; 06 section 1).
namespace event_trigger {
inline constexpr const char g_pszStep[]       = "step";
inline constexpr const char g_pszTalk[]       = "talk";
inline constexpr const char g_pszChain[]      = "chain";
inline constexpr const char g_pszVarChanged[] = "varChanged";
inline constexpr const char g_pszFloorEntered[] = "floorEntered";   // the hero comes to the trigger's "floor" (docs/gameplay/49)
inline constexpr const char g_pszMonsterDied[] = "monsterDied";   // linked to a monster on the map: runs when the battle that beat it is left (no condition)
}  // namespace event_trigger

// A story action's type (an event's or a dialogue's "actions" [{"type": ...}]; story_actions.h, game_story.cpp).
namespace story_action {
inline constexpr const char g_pszAddStat[]           = "addStat";
inline constexpr const char g_pszSetStat[]           = "setStat";
inline constexpr const char g_pszGive[]              = "give";
inline constexpr const char g_pszTake[]              = "take";
inline constexpr const char g_pszSetVar[]            = "setVar";
inline constexpr const char g_pszAddVar[]            = "addVar";
inline constexpr const char g_pszSetFlag[]           = "setFlag";
inline constexpr const char g_pszSetStoryFlag[]      = "setStoryFlag";
inline constexpr const char g_pszAddCounter[]        = "addCounter";
inline constexpr const char g_pszFireEvent[]         = "fireEvent";
inline constexpr const char g_pszMessage[]           = "message";
inline constexpr const char g_pszStartMission[]      = "startMission";
inline constexpr const char g_pszClaimMission[]      = "claimMission";
inline constexpr const char g_pszMakeChoice[]        = "makeChoice";
inline constexpr const char g_pszEnterBattle[]       = "enterBattle";
inline constexpr const char g_pszUnlockSkill[]       = "unlockSkill";
inline constexpr const char g_pszSetSideStoryState[] = "setSideStoryState";
inline constexpr const char g_pszRescue[]            = "rescue";
inline constexpr const char g_pszStartDialogue[]     = "startDialogue";
inline constexpr const char g_pszOpenStore[]         = "openStore";
inline constexpr const char g_pszHeal[]              = "heal";
inline constexpr const char g_pszRestoreMp[]         = "restoreMp";   // MP full again, for its "cost" in gold (docs/gameplay/33 §2)
inline constexpr const char g_pszOpenSmith[]         = "openSmith";   // the smith's weapon upgrades (docs/gameplay/30)
inline constexpr const char g_pszRevealChest[]      = "revealChest";   // a chest appears on its floor: a sound and a dialog (data/chests.json)
inline constexpr const char g_pszUnlockWeapon[]     = "unlockWeapon";  // the store can build a weapon: its material into the bag, a dialog (store_build.h)
}  // namespace story_action

// A chapter beat's kind (story/chapters/*.json "beats" "kind").
namespace story_beat {
inline constexpr const char g_pszEvent[] = "event";
}  // namespace story_beat

// A gesture or a shape drawn in a touch play (special_moves.json "shape", a slice cue; gesture.h).
namespace gesture {
inline constexpr const char g_pszPentagram[] = "pentagram";
inline constexpr const char g_pszHexagram[] = "hexagram";   // a star of six points in one stroke (qingxiao)
inline constexpr const char g_pszTriangle[] = "triangle";
inline constexpr const char g_pszSquare[] = "square";
inline constexpr const char g_pszCircle[] = "circle";
inline constexpr const char g_pszLine[] = "line";
inline constexpr const char g_pszV[] = "v";
inline constexpr const char g_pszM[] = "m";
inline constexpr const char g_pszWay[] = "way";
// the four magic elements' signs (docs/gameplay/33 §3)
inline constexpr const char g_pszBolt[] = "bolt";       // thunder: a lightning bolt, top right to bottom left
inline constexpr const char g_pszDiamond[] = "diamond";  // light: a diamond, closed
inline constexpr const char g_pszMoon[] = "moon";        // dark: a crescent moon, closed
inline constexpr const char g_pszSnake[] = "snake";      // poison: a serpent's S, top to bottom
}  // namespace gesture

// A hub location's action (hub.json "action" "kind").
namespace hub_action {
inline constexpr const char g_pszTalk[] = "talk";
}  // namespace hub_action

// A test scenario's scene (tests/scenarios/*/scenario.json "scene"; docs/gameplay/08).
namespace scene {
inline constexpr const char g_pszTalk[]      = "talk";
inline constexpr const char g_pszTitle[]     = "title";       // the title screen as the game starts
inline constexpr const char g_pszStage[]     = "stage";       // walking a floor (the default)
inline constexpr const char g_pszBattle[]    = "battle";
inline constexpr const char g_pszBattleWon[] = "battleWon";   // a battle, then won
}  // namespace scene

// A stair's direction (stair links "dir").
namespace stair_dir {
inline constexpr const char g_pszUp[]   = "up";
inline constexpr const char g_pszDown[] = "down";
}  // namespace stair_dir

// A battle-cells rule's start cell (battle.json "cells" "allBut") and a weapon play's way back (weapon_play.json "back").
namespace place {
inline constexpr const char g_pszStart[] = "start";
}  // namespace place

// The pieces of a floor's kit the code draws itself (assets/media/stage3d/scenery/things.glb; docs/gameplay/44): a treasure box
namespace floor_piece {
inline constexpr const char g_pszBoxBase[]  = "box_base";
inline constexpr const char g_pszBoxLid[]   = "box_lid";
inline constexpr const char g_pszBandBase[] = "band_base";   // its bands, white: the game gives them a colour
inline constexpr const char g_pszBandLid[]  = "band_lid";
}  // namespace floor_piece

// How a figure in a nook answers a bump (stage3d.json "scenery" "nooks" "move"); any other: it hops
namespace nook_move {
inline constexpr const char g_pszHop[]    = "hop";
inline constexpr const char g_pszSpin[]   = "spin";
inline constexpr const char g_pszWiggle[] = "wiggle";
inline constexpr const char g_pszSquash[] = "squash";
inline constexpr const char g_pszHide[]   = "hide";     // down out of sight, slowly up again
}  // namespace nook_move

// The start of a text key or an id the code builds from a name ("battle.play_hint_" + a play: "battle.play_hint_bow").
namespace key_prefix {
inline constexpr const char g_pszControlsAct[]     = "controls.act_";   // a control's name in Settings > Controls: "controls.act_guard"
inline constexpr const char g_pszHome[]            = "home.";        // a run flag: that villager is home from the tower: "home.baker"
inline constexpr const char g_pszTownMet[]         = "town.met.";    // a run flag: talked to in the town since then (docs/gameplay/40)
inline constexpr const char g_pszTownGift[]        = "town.gift.";   // a run flag: that person's gift was given (docs/gameplay/40 §6)
inline constexpr const char g_pszTownAsk[]         = "town.ask.";    // a run flag: that request was heard
inline constexpr const char g_pszTownDone[]        = "town.done.";   // a run flag: that request was done
inline constexpr const char g_pszStairReached[]    = "stair.reached.";   // a run flag: that floor's stairs up were reached (docs/gameplay/45 §1)
inline constexpr const char g_pszTowerCleared[] = "tower.cleared.";   // a run flag: that chapter cleared (docs/gameplay/27 §3.2)
inline constexpr const char g_pszTowerPrologue[] = "tower.prologue";   // a run flag: the start story (the weapon trial) was begun in chapter 1
inline constexpr const char g_pszBattlePlayHint[]  = "battle.play_hint_";
inline constexpr const char g_pszTutorialPlay[]    = "tutorial.play_";      // the tutorial's fuller words for a play (+ its name)
inline constexpr const char g_pszStory[]           = "story.";
inline constexpr const char g_pszMission[]         = "mission.";
inline constexpr const char g_pszStatEffect[]      = "stat.effect.";
inline constexpr const char g_pszEvent[]           = "event_";
inline constexpr const char g_pszEventTile[]       = "event:";      // a floor's event, run when the hero steps on it: "event:ev_c1_hairpin"
inline constexpr const char g_pszDungeonBoss[]     = "d_boss_";     // (+ the floor) stands for "that floor's boss beaten" in a chapter's "after" (docs/gameplay/38 §5)
inline constexpr const char g_pszCage[]            = "cage:";   // a floor's cage round a villager: "cage:blacksmith" (docs/gameplay/30 §2)
inline constexpr const char g_pszNpc[]             = "npc:";
inline constexpr const char g_pszMonster[]         = "monster:";   // a floor's monster: "monster:slime"
inline constexpr const char g_pszKeyItem[]         = "key_";       // a key item's id: "key_yellow" (its type is "key" unless items.json says)
inline constexpr const char g_pszItem[]            = "item:";      // a floor's thing to pick up: "item:potion_red"
inline constexpr const char g_pszGate[]            = "gate:";      // a floor's door that opens with an item: "gate:key_vault"
inline constexpr const char g_pszChest[]           = "chest:";      // a floor's locked chest: "chest:chest_f05" (data/chests.json)
inline constexpr const char g_pszDoor[]            = "door:";      // a floor's key door: "door:yellow"
inline constexpr const char g_pszChestRevealed[]   = "chest.revealed.";   // a run flag: that chest has appeared
inline constexpr const char g_pszChestOpened[]     = "chest.opened.";     // a run flag: that chest was opened (auto-play's target)
}  // namespace key_prefix

// The town's people (docs/gameplay/40_TOWN_PEOPLE.md): the areas the walk map makes by itself, and how a picture moves at work.
namespace town_area {
inline constexpr const char g_pszAll[]   = "all";
inline constexpr const char g_pszRoads[] = "roads";
inline constexpr const char g_pszYard[]  = ".yard";    // after a plot's id: the ground at its door
}  // namespace town_area
// The pages put before a person's own talk in the 3D town (docs/gameplay/40 §6), and what a talk's choice can ask for.
namespace town_node {
inline constexpr const char g_pszGift[]   = "town_gift";
inline constexpr const char g_pszAsk[]    = "town_ask";
inline constexpr const char g_pszThanks[] = "town_thanks";
}  // namespace town_node
namespace run_flag {
inline constexpr const char g_pszTownRest[] = "town.rest";   // a request was done: the next one after another climb
}  // namespace run_flag
namespace condition_type {
inline constexpr const char g_pszItemHeld[] = "itemHeld";
}  // namespace condition_type

namespace tree {   // the town's trees (tools/town/make_trees.py)
inline constexpr const char g_pszLeaves[] = "leaves";       // the material that moves in the wind
inline constexpr std::string_view g_strFar = "_far";        // a kind's copy for far away: <kind>_far
}  // namespace tree

namespace town_motion {
inline constexpr const char g_pszLook[] = "look";      // left, right
inline constexpr const char g_pszNod[]  = "nod";       // bends down again and again: digging, hammering
inline constexpr const char g_pszSway[] = "sway";      // from side to side: sweeping, stirring
inline constexpr const char g_pszHop[]  = "hop";
inline constexpr const char g_pszTalk[] = "talk";      // a 3D figure's clip only: words over their head
}  // namespace town_motion

// A monster attack's beat (docs/gameplay/27 §2): what the player answers with, the monster's pose, a way.
namespace answer {
inline constexpr const char g_pszGuard[] = "guard";   // the guard button
inline constexpr const char g_pszDodge[] = "dodge";   // one swipe its way
inline constexpr const char g_pszTap[]   = "tap";     // one tap on the beat
inline constexpr const char g_pszTaps[]  = "taps";    // N taps in time
inline constexpr const char g_pszShape[] = "shape";   // a shape drawn
inline constexpr const char g_pszMove[]  = "move";    // waves, a swipe each
}  // namespace answer
namespace pose {
inline constexpr const char g_pszLunge[]     = "lunge";
inline constexpr const char g_pszSlam[]      = "slam";
inline constexpr const char g_pszSweepLow[]  = "sweep_low";
inline constexpr const char g_pszSweepHigh[] = "sweep_high";
inline constexpr const char g_pszCast[]      = "cast";
}  // namespace pose
namespace way4 {
inline constexpr const char g_pszLeft[]  = "left";
inline constexpr const char g_pszRight[] = "right";
inline constexpr const char g_pszUp[]    = "up";
inline constexpr const char g_pszDown[]  = "down";
}  // namespace way4

// A chapter's place on the main screen's tower (docs/gameplay/27 §6): its band's look.
namespace tower_state {
inline constexpr const char g_pszCleared[] = "cleared";
inline constexpr const char g_pszNext[]    = "next";
inline constexpr const char g_pszLocked[]  = "locked";
}  // namespace tower_state

// The game's nodes (docs/project/14_GAME_NODES.md): each part of play, by name in the node tree.
namespace node {
inline constexpr const char g_pszGame[]   = "game";     // the root (cGame)
inline constexpr const char g_pszTitle[]  = "title";
inline constexpr const char g_pszMain[]   = "main";     // the main screen outside the tower (cMainScreenNode)
inline constexpr const char g_pszStage[]  = "stage";    // walking a floor, 2D or 3D
inline constexpr const char g_pszBattle[] = "battle";   // a fight on that floor (a child of the stage)
}  // namespace node

// A part of the game in the web's file list (files.json "needs", tools/web/file_plan.py; docs/engine/26 §3): the files
// it needs, downloaded before it shows.
namespace download_part {
inline constexpr const char g_pszWalk[]  = "walk";    // walking any floor (its music, the 3D floor's own files)
inline constexpr const char g_pszFight[] = "fight";   // any battle (its sounds, particles, the 3D battle stage)
inline constexpr const char g_pszLook[]  = "look/";   // + a floor look (stage3d.json "looks"): its painted textures
inline constexpr const char g_pszFoe[]   = "foe/";    // + an enemy id (enemies.json): its clips, its atlas, its sounds
inline constexpr const char g_pszGear[]  = "gear/";   // + an item id (items.json): the hero who holds it ("unarmed": bare hands)
inline constexpr const char g_pszTown[]  = "town";    // the 3D town and its people (town.json, town_people.json)
}  // namespace download_part

// Settings > Download quality (docs/engine/32 §7): tools/web/web_parts.json "quality".
namespace download_quality {
inline constexpr const char g_pszFull[]  = "full";    // the PC's pictures and buildings (Graphics quality: High)
inline constexpr const char g_pszHigh[]  = "high";    // the listed files (Medium)
inline constexpr const char g_pszSmall[] = "small";   // smaller files, a little less detail (Low)
}  // namespace download_quality

// What cIRenderer::f_SupportsTextureFormat is asked about (docs/engine/32 §6).
namespace texture_format {
inline constexpr const char g_pszAstc8x8[] = "astc8x8";
inline constexpr const char g_pszAstc6x6[] = "astc6x6";
}  // namespace texture_format

// stage3d.json "fog" "mode" (docs/gameplay/28_STAGE_FOG.md): how its edge is drawn.
namespace fog_mode {
inline constexpr const char g_pszSmooth[] = "smooth";   // a soft edge, the default
inline constexpr const char g_pszCheap[]  = "cheap";    // a value a tile
}  // namespace fog_mode

// data/keymap.json "walk" (docs/gameplay/29 §1): the walking scene's actions, each with its keys and (first person) its
// button on the screen. The order is the host's (GameSession::m_arrWalkKeys).
namespace walk_action {
inline constexpr const char g_pszForward[]   = "forward";     // a step forward (from above: north)
inline constexpr const char g_pszBack[]      = "back";        // a step back (south)
inline constexpr const char g_pszLeft[]      = "left";        // a step aside to the left (west)
inline constexpr const char g_pszRight[]     = "right";       // a step aside to the right (east)
inline constexpr const char g_pszTurnLeft[]  = "turnLeft";    // first person: a quarter turn left
inline constexpr const char g_pszTurnRight[] = "turnRight";   // first person: a quarter turn right
inline constexpr const char g_pszCamera[]    = "camera";      // the camera's next level (docs/gameplay/45)
inline constexpr const char g_pszMap[]       = "map";         // the map over half the screen (docs/gameplay/29 §3b)
inline constexpr const char* g_arrAll[] = {g_pszForward, g_pszBack, g_pszLeft, g_pszRight, g_pszTurnLeft, g_pszTurnRight, g_pszCamera, g_pszMap};
inline constexpr int g_iCount = 8;
}  // namespace walk_action

// data/keymap.json "battle", "always", "menu" (docs/gameplay/46_CONTROLS.md): the other actions a key can have
namespace control {
inline constexpr const char g_pszGuard[]    = "guard";
inline constexpr const char g_pszUltimate[] = "ultimate";
inline constexpr const char g_pszAbility[]  = "ability";   // the active skill
inline constexpr const char g_pszConfirm[]  = "confirm";
inline constexpr const char g_pszCancel[]   = "cancel";    // back; the player menu while walking
inline constexpr const char g_pszStatus[]   = "status";
inline constexpr const char g_pszBag[]      = "bag";
inline constexpr const char g_pszStore[]    = "store";
inline constexpr const char g_pszStages[]   = "stages";    // the floors' list
inline constexpr const char g_pszTabPrev[]  = "tabPrev";
inline constexpr const char g_pszTabNext[]  = "tabNext";
inline constexpr const char g_pszInfo[]     = "info";      // the player menu: the marked weapon's details (docs/gameplay/30 §1c)
inline constexpr const char* g_arrAll[] = {g_pszGuard, g_pszUltimate, g_pszAbility, g_pszConfirm, g_pszCancel, g_pszStatus, g_pszBag, g_pszStore, g_pszStages, g_pszTabPrev, g_pszTabNext, g_pszInfo};   // as Settings lists them
}  // namespace control

// The walking camera's levels (walk_camera.h, eCameraLevel from -1 on): a scenario's "cameraLevel"
namespace camera_level {
inline constexpr const char* g_arrAll[] = {"auto", "close", "normal", "far", "floor"};
inline constexpr int g_iCount = 5;
}  // namespace camera_level

// A scenario's "acts" that are no UI event: the fight now ends at once
namespace scenario_act {
inline constexpr const char g_pszWinFight[]  = "winFight";
inline constexpr const char g_pszLoseFight[] = "loseFight";
inline constexpr const char g_pszReloadRun[] = "reloadRun";   // the run saved and loaded again, as from the title
inline constexpr const char g_pszTakeStairs[] = "takeStairs"; // the floor's stair up (1) or down (0), as if he had said yes
}  // namespace scenario_act

// The dungeon tower's mazes (data/dungeon.json; docs/gameplay/38_DUNGEON_TOWER.md): a shape's "type", its "roomShapes",
// a view's "wallStyle", and the start tile's kind in a stage file's legend
namespace maze {
inline constexpr const char g_pszRooms[]       = "rooms";
inline constexpr const char g_pszCave[]        = "cave";
inline constexpr const char g_pszPlayerStart[] = "player_start";
inline constexpr const char g_cTowerFloor      = 'D';                 // a floor of the dungeon tower: D01, D02, ... (dungeon_run.h)
inline constexpr const char g_pszSavedStage[]  = "maze_";              // a maze kept as a stage: maze_<shape>_<seed>
inline constexpr const char g_pszTestFile[]    = "maze.stage.json";   // the debug page's maze, in <save folder>/cache
}  // namespace maze
namespace room_shape {
inline constexpr const char g_pszCut[]     = "cut";
inline constexpr const char g_pszRound[]   = "round";
inline constexpr const char g_pszDiamond[] = "diamond";
inline constexpr const char g_pszCross[]   = "cross";
}  // namespace room_shape
namespace wall_style {
inline constexpr const char g_pszBlocks[] = "blocks";   // a cube a tile (every floor without a "view")
inline constexpr const char g_pszSmooth[] = "smooth";   // one wall along the open ground's edge (wall_outline.h)
}  // namespace wall_style

// A scenario's "viewMode" (docs/gameplay/29_FIRST_PERSON_VIEW.md): how the floor is looked at.
namespace view_mode {
inline constexpr const char g_pszAbove[]       = "above";         // the camera tilted down on the hero (the default)
inline constexpr const char g_pszFirstPerson[] = "firstPerson";   // at his eyes
}  // namespace view_mode

// An item's "type" (data/items.json) where the game acts on it (docs/gameplay/30): a story item, a material, junk.
namespace flag {
inline constexpr const char g_pszSmithHome[] = "home.blacksmith";   // the blacksmith rescued: the smith's upgrades (docs/gameplay/30)
}  // namespace flag

// A monster's behaviour on the floor (data/monster_behaviors.json "type"; docs/gameplay/31): what its brain does.
namespace behavior {
inline constexpr const char g_pszRunAway[] = "runAway";   // wanders round its area, runs from the player (run_away.h)
inline constexpr const char g_pszChase[] = "chase";       // wanders round its area, comes for the player once he is near and starts the fight
}  // namespace behavior

// What a run-away monster is doing (run_away.h RunAway::Mode; a scenario's "runAway" "mode").
namespace behavior_mode {
inline constexpr const char g_pszPause[]  = "pause";    // waiting before its next walk
inline constexpr const char g_pszWander[] = "wander";   // walking to a tile of its area
inline constexpr const char g_pszFlee[]   = "flee";     // running from the player
inline constexpr const char g_pszRest[]   = "rest";     // out of breath: the player can catch it
inline constexpr const char g_pszChase[]  = "chase";    // coming for the player
}  // namespace behavior_mode

// A behaviour's "miniMap": when its question mark shows.
namespace mini_map_show {
inline constexpr const char g_pszAlways[] = "always";   // in the mini map's range, even on tiles not seen yet
inline constexpr const char g_pszSeen[]   = "seen";     // as any monster: on tiles seen
}  // namespace mini_map_show

// What a monster carries over its head (a behaviour's "carry").
// A locked chest's place (data/chests.json "spot"; tools/make_chests.py): said in the dialog when it appears.
namespace chest_spot {
inline constexpr const char g_pszCorner[]  = "corner";
inline constexpr const char g_pszDeadEnd[] = "deadEnd";
inline constexpr const char g_pszOpenFloor[] = "openFloor";
}  // namespace chest_spot

namespace carry {
inline constexpr const char g_pszChest[] = "chest";   // a treasure box, drawn in flat colours
}  // namespace carry

namespace item_type {
inline constexpr const char g_pszStory[]    = "story";      // a gate's key: nothing to use
inline constexpr const char g_pszMaterial[] = "material";   // the smith's upgrades need it; the store buys it
inline constexpr const char g_pszJunk[]     = "junk";       // only for selling
inline constexpr const char g_pszKey[]      = "key";        // a door key: used as soon as it is got
inline constexpr const char g_pszConsumable[] = "consumable";   // the default: kept in the bag, used from it
inline constexpr const char g_pszSpring[]   = "spring";     // placed on a floor, never used up: each step on it gives its "stats" (a mana spring: MP full)
}  // namespace item_type

// An attribute's effect (data/stats.json "effects" stat) read by code (docs/gameplay/33 §2).
namespace stat_effect {
inline constexpr const char g_pszMaxMp[] = "maxmp";              // INT: more max MP
inline constexpr const char g_pszMagicPower[] = "magicPower";    // INT: % more spell damage
}  // namespace stat_effect

// Auto-play (docs/gameplay/34 §3): when it uses items (sAutoProfile::m_strItemUse)
namespace item_use {
inline constexpr const char g_pszNever[]  = "never";    // none
inline constexpr const char g_pszLowHp[]  = "lowHp";    // a potion under hpBelow, gems at once
inline constexpr const char g_pszAlways[] = "always";   // also a potion before a fight that would take more than it has
}  // namespace item_use

// Auto-play's saved states (run_states.h, game_states.cpp; docs/gameplay/34 §6.7): the fields of a state's JSON
namespace state_key {
inline constexpr const char g_pszVersion[] = "v";                // the state's own format
inline constexpr const char g_pszRun[] = "runSave";                  // the run's save (save_system.h)
inline constexpr const char g_pszMeta[] = "metaSave";                // the meta save
inline constexpr const char g_pszX[] = "tileX";
inline constexpr const char g_pszY[] = "tileY";
inline constexpr const char g_pszStage[] = "stage";              // the floor's id, and the stage asked for
inline constexpr const char g_pszCurStage[] = "curStage";
inline constexpr const char g_pszTiles[] = "tiles";
inline constexpr const char g_pszEntities[] = "ents";            // each thing on the floor: [x, y, consumed, kind, id]
inline constexpr const char g_pszRoamers[] = "roamers";          // [entity index, its brain]
inline constexpr const char g_pszRunAways[] = "runAways";
inline constexpr const char g_pszRng[] = "rng";                  // the dice, each by its name below
inline constexpr const char g_pszShake[] = "shakeRng";
inline constexpr const char g_pszMove[] = "moveRng";
inline constexpr const char g_pszPlay[] = "playRng";
inline constexpr const char g_pszDamage[] = "damageRng";
inline constexpr const char g_pszDrop[] = "dropRng";
inline constexpr const char g_pszCard[] = "cardRng";
inline constexpr const char g_pszTalk[] = "talkRng";
inline constexpr const char g_pszRollSeed[] = "rollSeed";
inline constexpr const char g_pszRollFights[] = "rollFights";
inline constexpr const char g_pszMpSteps[] = "mpSteps";
inline constexpr const char g_pszComboCount[] = "bowCombo";      // a weapon's combo that goes on from fight to fight (the bow's)
inline constexpr const char g_pszBossesMet[] = "bossesMet";      // their introductions are short now (boss_show.h)
inline constexpr const char g_pszTravel[] = "travel";
inline constexpr const char g_pszStoryTurns[] = "storyTurns";
inline constexpr const char g_pszCurFloorId[] = "curFloorId";
inline constexpr const char g_pszStairSpots[] = "stairSpots";
inline constexpr const char g_pszTower[] = "tower";
inline constexpr const char g_pszStamina[] = "stamina";          // (wall-clock time: not compared by the check)
inline constexpr const char g_pszLookMs[] = "lookMs";
inline constexpr const char g_pszNoStamina[] = "noStamina";
inline constexpr const char g_pszClimb[] = "climb";
inline constexpr const char g_pszOn[] = "climbOn";
inline constexpr const char g_pszChapter[] = "chapter";
inline constexpr const char g_pszFloors[] = "floors";
inline constexpr const char g_pszChallenge[] = "challenge";
inline constexpr const char g_pszMul[] = "mul";                  // hp, atk, gold, def, exp, the monsters' level
inline constexpr const char g_pszCounts[] = "counts";            // gold0, crystals0, monsters, bestCombo, perfects, damage
inline constexpr const char g_pszStart[] = "start";
inline constexpr const char g_pszSeen[] = "seen";
inline constexpr const char g_pszMenu[] = "menuState";
inline constexpr const char g_pszLogSeen[] = "logSeen";
inline constexpr const char g_pszLogCheckMs[] = "logCheckMs";
inline constexpr const char g_pszNews[] = "news";                // cards, store, gear, events
inline constexpr const char g_pszStoreUnlocked[] = "storeUnlocked";
inline constexpr const char g_pszTutorialSeen[] = "tutorialSeen";
inline constexpr const char g_pszArena[] = "arenaState";
inline constexpr const char g_pszNotes[] = "notes";              // the notifications on the screen: [text, ms]
inline constexpr const char g_pszPlaySec[] = "playSec";          // (not compared by the check)
inline constexpr const char g_pszTrack[] = "recordSeen";              // what the record has seen so far (game_auto.cpp f_AutoTrack)
// a monster's brain (roamer.h, run_away.h)
inline constexpr const char g_pszMode[] = "mode";
inline constexpr const char g_pszLastDir[] = "lastDir";
inline constexpr const char g_pszTurns[] = "turns";
inline constexpr const char g_pszFrom[] = "from";
inline constexpr const char g_pszHome[] = "home";
inline constexpr const char g_pszClocks[] = "clocks";            // stepMs, stepLeftMs, waitMs, fleeMs, runMs
inline constexpr const char g_pszFaceX[] = "faceX";
inline constexpr const char g_pszSteps[] = "stepsTaken";
inline constexpr const char g_pszLastDist[] = "lastDist";
inline constexpr const char g_pszPath[] = "path";
}  // namespace state_key

// What an event of a 3D fighter's clip does (actors3d.json "do"; systems/actors/actor_book.h)
namespace actor_do {
inline constexpr const char g_pszFx[] = "fx";
inline constexpr const char g_pszSound[] = "sound";
inline constexpr const char g_pszNock[] = "nock";                // the arrow on the string
inline constexpr const char g_pszRelease[] = "release";          // ...and away
}  // namespace actor_do
namespace actor_place { inline constexpr const char g_pszAim[] = "aim"; }                // every fighter's bone where a blow lands
// The hero's own hit effects (battle.particle)
namespace weapon_fx {
inline constexpr const char g_pszSwordSlash[] = "sword_slash";   // the cut, along the swipe
inline constexpr const char g_pszBowExplode[] = "bow_explode";   // the arrow bursting
}  // namespace weapon_fx

namespace actor_fx { inline constexpr const char g_pszWeaponRelease[] = "@release"; }   // the weapon's own effect as its blow goes off

}  // namespace toms
