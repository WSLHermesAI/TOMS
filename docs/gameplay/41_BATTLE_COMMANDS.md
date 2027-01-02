# 41. Battle commands: choose, then act (2026-12-24)

中文：[zh_TW/41_BATTLE_COMMANDS.md](zh_TW/41_BATTLE_COMMANDS.md).

**All four steps are built** (the menu, choosing a monster, the four commands; the camera behind the hero when he shoots; the jump to the monster with a close weapon; the lesson, auto-play and the balance; §8).
The owner answered every question in §9.

The owner, 2026-12-24: "I would like to make it select attack or defence or magic or use item, so the big difference is the attack, while select
attack it will require to select monster to attack, and there are 2 types battle behavior one is jump in front of monster then do attack (sword) and
shooting the weapon will shoot to monster (bow or magic staff)".

## 1. The idea

1. When the hero is ready, a menu shows four commands: **Attack, Defend, Magic, Item**.
2. **Attack** and most **Magic** then ask which monster.
3. The weapon decides how the hero attacks:
   - **Close weapons** (sword): the camera goes to the hero, he jumps to the monster, and the weapon's play (the swipes) happens there. Then he jumps back.
   - **Shooting weapons** (bow, staff): the hero stays. The camera goes behind him and looks at the monster, and the weapon's play (pull the bow, tap
     the circles) happens from there.
4. A skill or spell that hits every monster makes the camera look at the middle of the group.

The weapons' plays stay as they are. What is new is what comes before and after them.

| | Today | New |
|---|---|---|
| Starting an attack | The play is always on the screen; swiping or pulling is the attack | Choose Attack, then a monster; then the play appears |
| Choosing a monster | Optional: tap one to change the target | Part of every attack |
| Where the hero stands | Always on his own spot, 4.4 m from the monster, even with a sword | A close weapon takes him to the monster |
| Camera in a normal attack | Stays still | Follows the hero, or stands behind him |
| Magic, skills, ultimate, gear ability | Four separate buttons | Magic is a command; the others are inside Attack (Q261) |
| Items | Not usable in a fight | Potions, by the Item command |
| Defend | Only the GUARD button, as a monster strikes | That stays, and there is also a Defend command |

## 2. One round

```
hero ready ──> menu ──> Attack ──> monster ──> jump in / camera behind ──> the play ──> back ──┐
                  ├──> Magic ──> spell ──> monster or all ──> draw the sign ──> the spell ─────┤
                  ├──> Item ──> potion ──> drink ──────────────────────────────────────────────┤
                  └──> Defend ──> guard stance ────────────────────────────────────────────────┤
                                                                                               v
          hero ready again <── 1 s recovery <── monsters whose bars are full attack, one at a time
```

- **Time goes on while the menu is open, but no monster attacks** until the hero's command is finished (Q259). Their bars fill meanwhile, so a full one
  strikes right after it.
- **Between two commands each monster attacks once at most**, so a fast one cannot keep the hero from choosing.
- Poison does not hurt the hero while he chooses, so waiting never kills him.
- The monsters' bars fill during the hero's action and his recovery, as today. A fast monster still attacks more often than a slow one.
- **No monster strikes during the hero's action.** A full bar waits until he is back on his spot.
- A monster's attack stays as it is: the camera goes to it, and the player guards, dodges, taps or draws ([27](27_ATTACK_MOMENT_AND_TOWER_RUN.md) §2). The danger cells also stay.

## 3. The commands

| Command | What it asks | What it does |
|---|---|---|
| **Attack** | A monster. With the ultimate's gauge full, first: normal attack or a skill | §4 or §5 |
| **Defend** | Nothing | A guard that lasts **10 s, up to 20 s with equipment** (below), while the hero goes on choosing and attacking. Monsters' hits do half damage and the window for a perfect guard is 1.5 times as long. No point on the ultimate's gauge (the owner, 2027-01-01; before, it held for one attack and gave a point, Q260) |
| **Magic** | Element, spell, then a monster; a spell that hits all skips the monster | The sign is drawn, then the introduction and the spell, as today ([33](33_MAGIC.md)) |
| **Item** | A potion from the bag, with how many are left | Red potion 40 HP, blue potion 80 HP, mana potion 30 MP. It uses the hero's turn (Q263) |

**How long Defend lasts** (`cDefendStance`, `defend_stance.h`):

- 10 s (`battle.json` `"commands"` `"defend"` `"seconds"`) plus the `"defendSeconds"` of what the hero wears (`items.json`), never over `"maxSeconds"` (20).

| Gear | Seconds more |
|---|---|
| guardian plate | 5 |
| guardian ring | 3 |
| swift leather, sword, memory blade, greatsword, war hammer | 2 |
| everything else | 0 |

- The item's description says its seconds. In the fight, a blue strip over the hero's HP shows the time left.
- The time stops while the command menu is open: no monster attacks then.
- While a guard lasts, Defend is gray. A new fight starts without one, also between the fights of a boss's sequence.

**Choosing a monster:**

- A gold arrow over its head marks the target, with no frame round it (the owner, 2026-12-25). With one monster left there is nothing to choose, and the attack starts at once (Q262).
- Touch or mouse: tap a monster. Tapped before any command, it gets the normal attack at once.
- Keyboard: up and down move the mark, left and right change the monster, Enter confirms, Esc goes back. Keys 1 to 4 pick a command.
- Fallen monsters cannot be picked. A spell on the whole group asks for no monster.
- **Back** works in every list until the action starts. Nothing is spent before that.

**On the screen:** the four commands are a column at the bottom right, in landscape and in portrait, with the open list to their left. The menu disappears
when the action starts, so the play has the screen to itself. **A command that cannot be used is gray; tapping it shows a short message with what is
missing** (Q261): the gauge "1/3", the MP needed, no potion, HP already full.

**Inside Attack:** the normal attack, the weapon's ultimates and skills (a full gauge), and the worn gear's power (it uses no turn).

In Chinese the command is 防守 and the button pressed as a monster strikes stays 防禦, so the two are not mixed up.

### 3.1 The combo grows with the charge (the owner, 2027-01-02)

Three points on the gauge are enough for the ultimate, but a chained ultimate then has only **three steps**. Each more point adds a step, up to the
number the move was made with.

| Ultimate | Most steps |
|---|---|
| swiped commands and the spun circle ([22](22_MEMORY_BLADE_AND_SIGIL_CHAIN.md)) | the move's own number (the Sigil Chain: 10) |
| everything else (a star, a bow shot) | not changed: 3 points, the whole move |

- The gauge fills on past 3 to the move's number; the menu says "4 of 10 steps" and shows the damage it would do.
- **Damage and time follow the steps:** 4 of 10 steps do 4/10 of the damage, in 0.3 + 0.7 x 4/10 of the time.
- Code: `special_moves.h` (`f_Chained`, `f_ChargeSteps`, `f_ChargeCap`, `f_ChainTimeShare`). Auto-play and the balance were not run again.

### 3.2 A combo quickens (the owner, 2027-01-02)

An even beat was boring, so each gap in a weapon's combo is shorter than the one before. `quicken` in `weapon_play.json` is what each gap is multiplied
with: 0.8 for the bar weapons, 0.84 for the twin daggers; `battle.json` `plays` has `cueQuicken` 0.88 for swiped commands and `circleQuicken` 0.9 for
the staff's circles. The memory blade's and the greatsword's normal attacks have one time for the whole row, so the player keeps his own pace there.

## 4. Close weapons: jump in

Sword, Memory Blade, greatsword, Qingxiao blade, twin daggers, war hammer and bare hands.

| Time | Hero | Camera |
|---|---|---|
| 0 – 0.25 s | Crouches, turns to the monster | Moves fast to the hero |
| 0.25 – 0.6 s | Jumps to the monster in an arc | Follows him |
| 0.6 – 0.75 s | Lands in front of it | Settles low at his side, both of them in view |
| The play | The swipes, each one a cut | Holds still |
| After it, 0.35 s | Jumps back to his spot | Back to the normal view |

- This adds about 1.1 s to an attack. The ×2 battle speed shortens it as well.
- **Where he lands:** in front of the monster's body, not at its middle, so he stands farther from a big boss.
- **The play starts only when the camera is still**, so the swipe marks never move under the finger. Its timer starts then too.
- **The monster falls while he is there:** he jumps back. If it was the last one, he stays for the slow motion and the victory pose.
- **A miss:** he still jumps back; the monster gets no extra hit.
- **A spell** with a close weapon has no jump: he casts it from his spot (§5).
- The numbers are in `battle.json` `"commands"` `"jump"`: the times, how high the arc is, how far from the body he lands, the dust and the sound, and the camera's distance,
  height and angle.

## 5. Shooting weapons: from behind

Bow, long bow, staff and wand, and every spell with any weapon.

| Time | Hero | Camera |
|---|---|---|
| 0 – 0.35 s | Turns to the monster, raises the weapon | Goes behind his shoulder, looking at the monster |
| The play | Pulls the bow, or taps the circles | Holds, and comes slowly closer while the bow is pulled |
| The shot | Shoots | Holds until the hit lands |
| 0.45 s, then 0.3 s | Recovers | Stays a moment so the last hit is seen, then back to the normal view. A monster that attacks sooner gets the camera at once |

- **One monster:** the camera looks at its middle.
- **A group:** it looks at the middle of all standing monsters, and moves back until all of them fit in the picture.
- The hero stands at one side of the picture, so he does not cover the target.
- The play appears only when the camera is still. The bow's target is on the monster.
- **Ultimates and spells:** the camera is behind him for the play, their introduction comes close on him as before, and then it is behind him again for the attack.
- The numbers are in `battle.json` `"commands"` `"shoot"`: the times, the distance, the height, the angle, how near it comes with a full pull.

## 5b. Close to the enemy (the owner, 2026-12-27)

- **Choosing whom to attack:** the camera goes close to the monster marked, and turns to the next one as the mark moves.
- **The monsters' cards:** each monster has a card with its name and HP. Tap a card to look at that monster, tap it again (or "Pick this one") to attack it, or go through them with the
  directions and confirm. Tapping the monster itself still works.
- **A monster attacks:** the camera goes close to it for the whole beat ([27](27_ATTACK_MOMENT_AND_TOWER_RUN.md) §2.1), then back.
- **Not too near, not too fast** (the owner, 2026-12-27, after playing): never nearer than 0.6 of the stage's own distance (`closest`), about 1 s each way (`inMs`, `backMs`, `turnMs`), with a soft start and stop, also when sent back half way. The shots behind and beside the hero take 0.45 to 0.65 s (0.22 to 0.35 s before).
- **"Reduce effects" on:** it goes 0.4 of the way. With the 3D battle off there is no camera move.
- The numbers are in `battle.json` `"commands"` `"closeup"`: the times, how much of the picture the monster fills, where it stands beside the menu.
  Code: `cFoeCloseup` (`foe_closeup.h`). Tests: `unit.foe_closeup_test`, `scenario.battle_command_cards`.

## 6. How it fits the rest of the game

- **Ultimates and spells** keep their rundown: the play, the 1.7 s introduction, then the attack. A sword's ultimate jumps in after the introduction.
- **Boss sequences** (three rounds, then the boss) keep their walk between fights.
- **Heroes and monsters that are still 2D pictures:** they stand in the same 3D scene, so the jump and the camera work for them too. Daggers, hammer and bare hands
  have no 3D hero yet, so their hero jumps as a picture.
- **3D battle switched off:** the hero slides across the screen to the monster and back; shooting has no camera move.
- **"Reduce effects" on:** the camera moves less, and the hero still jumps.
- **The first lesson** (the toad): while the menu is open its box says what to choose; once chosen, how the weapon plays (§8, step 4). With one monster there is no monster to choose (Q262).
- **Auto-play** learns to choose commands. It must also learn potions, which was already decided (Q196).
- **Balance:** a monster now attacks once at most between two commands and an attack takes longer, so the number of monster attacks per hero attack changes. It is measured with auto-play before
  and after, and corrected with one number, the gap between monster attacks (`attackGapScale`).

## 7. How it is built

| New object | Its job |
|---|---|
| `cBattleCommands` | The menu: which list is open, what can be picked, back, the chosen action. No drawing |
| `cHeroApproach` | The hero's way in and back: where he lands, the arc, the times |
| `cBattleShots` | The camera's views: on the hero, beside him, behind him, one monster or a group |

Each is its own class with a unit test; none of them reaches into `cGame`. The settings are data:

- `weapon_play.json`: `"approach": "jump"` or `"shoot"` for each weapon. A new weapon only needs this line.
- `battle.json` `"commands"`: the defend values, `"slowFromMs"` (the "slow, heavy blows" mark, [34](34_AUTO_PLAY_AND_BALANCE.md) §2.4), the times and the camera distances.
- `special_moves.json` `"targets"`: one or all (already decided, Q158). Spells already have it (`magic.json` `"all"`).

**New animations:** jump in, land, jump back, for the sword hero. They are clips in the sword's own clip file; the model does not change.

**Risks:**

- **The hero's place:** some code uses his fixed spot and some his real position. All of it must use the real one, or damage numbers and effects would appear where he
  stood before. This is the first thing to fix.
- **Pace:** choosing plus jumping makes small fights slower. That is why the target is already marked and the jump is short.
- **Camera in portrait:** a narrow screen may not hold both fighters. It is checked with pictures at several sizes, for one to four monsters and a big boss.

## 8. Steps

Each step can be played when it is done.

| | Step | What you can try |
|---|---|---|
| 1 | **Built 2026-12-24.** The menu, choosing a monster, monsters that wait for the command; Attack, Defend, Magic, Item working, with today's camera | The new way to play |
| 2 | **Built 2026-12-24.** Shooting weapons and spells: the camera behind the hero, one monster and a group | Bow, staff, and a spell with any weapon |
| 3 | **Built 2026-12-24.** Close weapons: the jump, its camera, the three animations | Sword, and the weapons whose hero is still a picture |
| 4 | **Built 2026-12-24.** Lesson, auto-play, texts in 6 languages, the balance runs | The whole tower |

The old way is removed: the Magic, Skills, ultimate and gear buttons are gone (Q264).

**Step 1 in the code:** `battle_commands.*` (whose turn it is, the pages), `battle_system/battle_system_commands.cpp` (the rows and what each does), `battle.rml`
`#cmd-menu` and `#cmd-list`. A test scenario picks a command each turn with `"battle": {"command": "attack"}` or `"wait"`; without it the menu waits for the
test's own input ([08](08_TEST_SCENARIOS.md)).

**Step 2 in the code:** `battle_shots.*` (the view and its times), `battle_system/battle_system_shots.cpp` (which commands are a shot and when it ends), `weapon_play.json`
`"approach": "shoot"`. A test scenario checks it with `"expect": {"shot": true}` (behind him, the targets in the middle) or `false` (back).

**Step 3 in the code:** `hero_approach.*` (where he lands, the arc, the times), `battle_system/battle_system_approach.cpp` (which commands jump, when the play may start, the way back),
`battle_shots.*` (the view beside them), clips `jump_in`, `land` and `jump_back` in `hero_sword_clips.glb` ([29](../engine/29_3D_HERO.md) §2). A weapon without
`"approach": "shoot"` jumps. A test scenario checks it with `"expect": {"heroAt": "atMonster"}` or `"atHome"`.

**Step 4 in the code:**

- **Lesson:** a step's `"menuText"` (`battle.json` `"tutorial"`) is shown while the menu is open; the box goes under the monster while an attack plays (landscape), so it never covers
  the target. Its texts are in 6 languages. The weapons' own how-to lines (`weapon_trial.json`) are still in zh_TW and English only.
- **Auto-play** picks its command from the menu (`auto_pilot/auto_pilot_command.cpp`): a potion, the ultimate, a spell on a weakness, or Attack
  ([34](34_AUTO_PLAY_AND_BALANCE.md) §3.3).
- **Balance:** `attackGapScale` is now **1.5** (it was 2.0). The average player gets 0.35 monster attacks for each attack of their own on F01–F08; in the old battle it was 0.34
  ([34](34_AUTO_PLAY_AND_BALANCE.md) §13).

## 9. The owner's answers (2026-12-24)

| Question | Default | Yours | Answer |
|---|---|---|---|
| **Q259 Does time stop while you choose?** | The monsters' bars keep filling, as today | **It stops.** Choosing is calm; the skill stays in the plays and in guarding | Time does not stop, but monsters cannot attack: they wait until this round's command is finished |
| **Q260 What does Defend give?** | Only today's GUARD button | The next hit is halved, perfect guard is easier, and the ultimate's gauge fills a little | Yours |
| **Q261 Where do weapon skills and the ultimate go?** You named four commands | Their own buttons, as today | Inside Attack: with the gauge full, it first asks "normal attack or skill" | Yours. A command that cannot be used is gray; tapping it shows a quick message with what is missing |
| **Q262 Only one monster left: still choose it?** | Yes, every time | No: Attack starts at once | Yours |
| **Q263 Does a potion use the turn?** | Items cannot be used in a fight | Yes, one potion is one turn | Yes |
| **Q264 Replace today's battle, or keep both?** | Today's battle stays | The new one is on; the old one stays as a switch until you have tried it, then it is removed | Replace the old one with the new one |
