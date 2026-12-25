# 42. A battle that looks and sounds like today's games (plan, 2026-12-25)

中文：[zh_TW/42_MODERN_BATTLE.md](zh_TW/42_MODERN_BATTLE.md).

**A plan; nothing is built.** The questions are in §10.

The owner, 2026-12-25: the battle does not have modern game effects; sound and music should differ by situation; a boss should get a special
introduction; the boss and the player should have more skills; bosses, special monsters and backgrounds should use PBR; and there is only one battle
background.

## 1. In short

- **The game already has many of the parts, but every fight uses them in the same way.** All floors share one place, 27 of the 38 bosses share three attacks, and
  every boss has the same introduction.
- **PBR is already in the renderer.** The models lose their metal and roughness maps when the light copy is made, so gold looks like painted plastic.
- **The biggest missing piece in the picture is glow.** The 3D picture cannot hold light brighter than white, so nothing can bloom. The modern town
  ([39](39_TOWN_3D.md) §9) needs the same work: it is **built once, for both.**
- **A hit is shown in two parts:** the effect and sound come up to 0.45 s before the number and the monster's recoil. Fixing that comes first (§6.1).
- **Then one fight as the example:** F05's boss, the Gearjaw Sentinel, a war machine of metal, in a new place. It needs no new renderer, and you judge the look there before the rest is made.

## 2. What is there today

Checked in the code, the data and the asset folders on 2026-12-25, and in two fights recorded from the current build.

![Today: a boss's introduction, its power-up, its special attack, and a slime. All in the same place](battle_modern/today.jpg)

| Part | Today | Why it looks old |
|---|---|---|
| **Place** | One: the moonlit ruins, floors 1 to 9999 (`battle.json` `"stages3d"`). The walking floors have 10 looks | A lava floor's fight happens in the same ruins, at the same hour |
| **Light and picture** | PBR shading, moon shadows, up to 3 fire lights and flashes. The brightness is cut to 8 bits inside each model's shader | No glow, no colour mood for a place, no soft haze in the distance |
| **Materials** | The ruins and the sword have metal/roughness maps. **All 25 bosses, the hero and the common monsters have none:** one value for the whole body (metal 0, roughness 0.75) | Gold, slime, bone and cloth all shine the same. The painted look (`"soft"` 0.7) also takes away 42 % of the shine |
| **Effects** | 218 effects, all of flat pictures facing the camera. On a 3D fighter they start at the right place; a monster's flying bolt is still drawn on the screen | The rings of a power-up hang in front of the boss's belly like stickers. Nothing touches the ground |
| **Boss introduction** | Exists: the dark figure gets its colours, the camera comes close, a banner types its name (3.4 s) | The same for each boss: same camera, sound and pose, and the banner covers its body |
| **Boss attacks** | 27 of 38 share three: 猛擊（前排）, 衝撞（直線）, 橫掃（大範圍）. 9 have one of five moves of their own. All share 13 animations | The 必殺技 banner announces "猛擊（前排）". Only Vorkath and the Stone Golem change when their HP is low |
| **Player's skills** | One ultimate for each weapon type, and 20 spells (4 elements × 5 levels) | A fight has one big moment, always the same one. Three finished moves (`free_swipe`, `free_shot`, `free_tap`) belong to no weapon |
| **Music** | 5 tracks play: walking, normal battle, small boss, stage boss, last boss | F01 and F34 sound the same. No victory or defeat music, no change when a boss is nearly beaten |
| **Sound** | 47 sounds. All weapons share the same hit sounds; one attack sound and one roar for all 117 monsters | A bat and a stone golem sound alike |

**A fault seen in the pictures:** the old attack bar and the 準備好 button show over a boss's special-attack banner. It was noted on 2026-12-24 and is
fixed in step 1.

## 3. The picture: glow, colour, depth

**This is step V1 of the town plan** ([39](39_TOWN_3D.md) §9.3, rows 1, 2 and 5), switched on by scene. You decided on 2026-12-25: a stylised look, Windows gets
everything, the town first and then the battles (its step V6). Here is what the battle gets from it.

| Part | What the player sees | How |
|---|---|---|
| **Glow (bloom)** | Fire, magic, eyes and hit flashes shine past their edges | The 3D view is drawn into a 16-bit picture; the brightness is cut once at the end, after the glow is added |
| **Colour mood** | Each place has its own colours: green forest, red lava, cold ice | A few numbers for each place: contrast, saturation, shadow colour, light colour |
| **Haze** | Far walls fade into the air, so the fighters stand out | A distance fog; its colour belongs to the place |
| **Close-up blur** | In a boss's introduction the background is soft, the boss sharp | Only during introductions, on the desktop |

- **Settings > Graphics:** the rows and the levels for each device are those of the town plan. "Reduce effects" lowers the glow as well.
- **The cost is unknown until built.** The 3D view took under 1 ms of a frame on the RTX 4070 (doc [25](../engine/25_PERFORMANCE.md)), so the desktop has room.
- Effects drawn on the screen do not glow, so this step and §6 belong together.

## 4. Places: one for each look of the tower

**The rule:** a fight takes place in the look of the floor it starts on (`"theme"`), no longer by floor number. A boss may name its own place.

| Place | Floors (story tower) | What makes it different | What moves |
|---|---|---|---|
| **Burning village** (`wood`) | F01–F05 | Broken houses, fences, evening light | Smoke, embers, one burning roof |
| **Forest path** (`forest`) | F06–F10 | Big roots, ferns, green light through leaves | Falling leaves, light beams |
| **Castle gate** (`castle`) | F11–F15, F21–F25 | **Today's ruins**, with banners and torches | Torches, clouds before the moon |
| **Crypt** (`crypt`) | F16, F17 | Graves, candles, blue mist; no sky | Mist on the ground |
| **Cave** (`cave`) | F18–F20 | Stone pillars, wet ground that reflects | Dripping water, glowing mushrooms |
| **Crystal sanctum** (`crystal`) | F26–F30 | Tall crystals that shine by themselves | Slow light pulses |
| **Shadow throne** (`shadow`) | F31–F35 | Black stone, purple fire, a torn sky | Floating stones |
| **Lava, desert, ice** (`lava`, `sand`, `ice`) | F36–F55 | Made last, after the story's floors | Lava flow, blowing sand, snow |

- **Not only a picture:** each has its own ground, props, light, haze, sky (or a ceiling), background sound and music.
- **A boss's version costs almost nothing:** the same place with other light (red moon, storm) and one large object behind the boss.
- **Room for the walk:** a boss's guards are fought while the hero walks up to 10.5 m into the place, so each place must look good that far.
- **Where the models come from:** Poly Haven (CC0, as for the ruins), the floors' own painted textures, and one or two special pieces from a picture with
  TRELLIS.2 (doc [28](../engine/28_AI_3D_MODELS.md)). The town's castle, house and ruin can be used at once.
- **Size:** the ruins are 1.2 MB. With the same budget, ten places are about 12 MB. On the web, a player should download only the place of the current floor.

## 5. PBR: real metal, stone, slime

**Why it is missing:** the full models from TRELLIS.2 do have metal and roughness maps. `tools/model3d/lighten_blender.py` makes the light copy with the colour
and the bumps only, then writes metal 0 and roughness 0.75 for the whole model.

**Can the maps be used?** All 25 full boss models were measured:

| | Result |
|---|---|
| **Roughness** | Believable for most: Gearjaw 0.38 (polished), Slime King 0.33 at its shiniest, Hivebear 0.95 (fur) |
| **Metal** | Right for the Gearjaw, Chronoknight and Thornveil. **Wrong for some:** the owl (Astrowl), the cat (Hexwhisker) and the Grimoox come out as 100 % metal |

So the maps cannot simply be copied. The steps:

1. **Bake one more picture** in the light copy (roughness and metal), from the full models that are already on this PC. No AI work is needed.
2. **Correct the metal** with one line for each model: a limit (fur and cloth: 0), or metal only where the colour is gold or steel.
3. **Give the shine back:** `"soft"` in `actors3d.json` lower for metal bosses, so the painted light stays on skin and cloth.
4. **Let parts glow:** eyes, runes, the lava in the Stone Golem's cracks, taken from the painting's brightest colours. With §3 they really shine; before it, they are only bright.
5. **Something to reflect:** metal shows its surroundings, so each place's own sky or ceiling light matters. This is another reason to do §4 early.

| Who gets it | Why |
|---|---|
| All 25 bosses and their weapons | The camera comes close |
| The hero and his weapons | Always on the screen; the hero's source is hardly metal, so the gain is mostly in belt, buckles and blade |
| Special common monsters: slimes (wet), golems (stone, ore), knights (armour) | The material is what makes them |
| Other common monsters | No: 800 triangles, small on the screen |

**Size:** one more 1024 picture for each boss. An estimate is 0.2 to 0.4 MB each, 5 to 10 MB for all; a fight reads only its own boss.
On phones, Lighting: Simple does not use the map.

## 6. Effects in the 3D world

| Effect | Used for | Replaces |
|---|---|---|
| **Ring on the ground** | A boss's power-up, landing, stomps | The flat ring on its belly |
| **Magic circle and scorch mark** on the ground | Spells, a boss's special; the mark stays some seconds | Nothing today |
| **Ribbon** that follows a blade, an arrow or a claw | Every sword cut, arrow and monster swipe | The streak pictures |
| **Bolt that flies in the scene** | Monster bolts and orbs, coming towards the camera | The bolt drawn on the screen |
| **Pieces** that bounce: stone, bone, ice, slime drops | Hits and deaths, by what the monster is made of | Sparks for everyone |
| **Falling apart:** the monster dissolves with glowing edges | Deaths; a boss's takes longer | A fade |

- This is step B3 of doc [21](21_BATTLE_3D.md), planned since November, extended with the pieces and the death.
- **Hits say how strong they are.** The short stop, the shake and the light flash already exist. New is a white flash on the monster itself, and a slow, close view
  for the last blow on a boss.
- A monster's effects stay bound to it and follow `"onFoeDeath"`, as the project rule says.

### 6.1 A hit is one moment (step 0)

The owner, 2026-12-25: "the attack must has good response": the sword touches the monster, and at that same moment it shows the damage and its
animation; an arrow flies with a good effect, and when it hits there are sparks, the damage and the monster's animation.

**Today one hit is shown in two parts.** Read from the code, for the 3D hero, in milliseconds after the player's swipe or release:

| | Shown at once (0) | Shown at the blow |
|---|---|---|
| **Sword, each cut** | Slash, sparks, hit sound, shake; the HP is taken | 180: number, the monster's recoil, the freeze |
| **Bow, normal shot** | **Explosion and its sound at the aim mark,** hit sound, shake; the HP is taken | 100: the arrow leaves. 280: it arrives, with number, hit effect, recoil, freeze |
| **Bow, big shot** | The same | 450 |

So the arrow's explosion comes 0.28 to 0.45 s **before** the arrow. That is why a hit feels weak: the parts are there, but not together.

**The rule:** everything that says "hit" waits for the contact and comes in the same frame.

| | Sword and other close weapons | Bow, staff |
|---|---|---|
| **At once,** as the answer to the player's hand | The swing starts, its swish, the ribbon of the blade | The string snaps, a flash at the bow, the arrow leaves |
| **On the way** | – | The arrow flies with a bright trail and a small light; the camera follows a little. 0.18 to 0.3 s, longer for a far monster |
| **Contact, all in one frame** | Sparks **where the blade touches**, hit sound, number, white flash, recoil, freeze, shake, the HP bar drops | The same, where the arrow arrives. The arrow stays stuck in the monster for a moment |
| **After it** | The monster leans away from the cut and comes back | The same, pushed back along the arrow's way |

- **The sword must also be faster.** 180 ms from swipe to contact is slow for a finger. Target: about 100 ms, by starting the swing nearer to its blow.
- **Three strengths of recoil:** a small twitch, a push back, a stagger. Today there is one `hurt` animation of 0.4 s for every hit. A quick chain of cuts starts the twitch
  again each time.
- **By material** (§9.2): metal gives sparks, slime drops, bone splinters. The word in `enemies.json` is the same one.
- **A miss** has no contact: the blade swishes, the arrow flies past.
- **The same rule for all:** staff bolts, spells, ultimates with many hits, and the monster's blows on the hero.
- **Damage and rules do not change:** the HP is still worked out at the swipe, only its showing waits. So the balance and auto-play stay as they are.
- **How it is built:** one small class holds everything that belongs to a blow and lets it go when the blade's hit mark or the arrow's arrival comes. Today four places
  in the code each start their own part (`f_PlayHit`, `f_ResolveCombo`, `f_FreeHit`, the skills' hits). The arrow's trail, hit effect and hit sound can already be named
  in `actors3d.json`, but are empty.
- **Accepted when** a test shows that all parts of a hit come within one frame, for sword, bow and staff, and you have seen it in slow motion.

## 7. Bosses

### 7.1 An introduction of its own

The rundown stays (dark, colours, banner). What changes is chosen in the boss's data:

| Part | Choices |
|---|---|
| **Entrance** | Falls from above and shakes the ground; walks out of the haze; builds itself from pieces; is already sitting there and stands up |
| **Camera** | Up from its feet to its face; around it; from far to near; over the hero's shoulder |
| **Banner** | Name **and a title** ("The Gate's War Machine"), at the side so the body stays visible |
| **Voice** | One spoken line for story bosses, a roar of its own for the others |
| **Music** | Silence during the entrance; the boss track starts on the name |

- **The second meeting is short:** after a defeat, the introduction takes about 1 s. A tap skips it.

### 7.2 A fight that changes

- **An attack of its own for each chapter boss,** with its own name, animation and effect.
- **A second phase at half HP:** a short scene, the place's light changes, the music moves up, and a new attack opens. The data can already do part of this
  (`"events"` with `hpBelow`: a line, stronger numbers, an animation); only Vorkath and the Stone Golem use it.
- **Broken means a big chance:** breaking a boss already gives 3 s of extra damage. New: the player may use a **finishing strike** in that time (§8).

### 7.3 The eight that matter first

| Floor | Boss | Own attack today | Entrance | Second phase |
|---|---|---|---|---|
| F05 | Gearjaw Sentinel | 連弩掃射 | Builds itself from scrap | Overheats: glowing red joints, faster bolts |
| F10 | Thornveil Knight | 荊棘處刑 | Steps out of a wall of thorns | Thorns cover the ground |
| F15 | Hexwhisker | 謊言假面 | A mask floats in, then the body | Two copies; one is real |
| F20 | Cragmaul | 崩岩震擊 | Breaks through the cave wall | Rocks fall from the ceiling |
| F25 | Hoardmaw | 金幣雪崩 | Rises out of a heap of gold | Throws its gold; more gold for the player |
| F30 | The Sanctum Warden | None | Comes down from the crystals | The lights go out; only its eyes glow |
| F33 | Vorkath, the Sorcerer King | None | Stands up from his throne | Uses the player's own elements |
| F35 | The Hollow God | None | The sky opens | Three phases, its own music |

The other bosses keep the shared attacks but get names of their own, and one of the entrances above. That is data only.

## 8. The player's skills

| | Today | Proposed |
|---|---|---|
| **Skill** (1 charge) | None | A short strong move for each weapon, about 1 s, without the long introduction |
| **Ultimate** (3 charges) | One for each weapon type | Two to choose from; the second opens as the weapon's level rises |
| **Finishing strike** | None | Only while a boss is broken: one swipe, then a close view and the biggest hit of the fight |
| **It grows** | More damage | More damage **and** a bigger look: level 1, 5 and 10 have their own effects |

- **The three unused moves** become the first second ultimates: `free_swipe` for the sword, `free_shot` for the bow, `free_tap` for the staff. Their rules exist;
  they need an introduction and effects.
- **The project rule for special attacks holds:** the play, the 1.7 s introduction, the attack. The 1-charge skill is not a special attack, so that it stays quick.
  Today's rule covers "any skill of the player's", so this needs your yes (Q289).
- Skill EXP, branches and buying skills stay in doc [32](32_CARDS_SKILLS_AND_UNLOCKS.md) §3. This plan only makes the moves.
- **Balance:** more skills make the hero stronger, so the auto-play runs (doc [34](34_AUTO_PLAY_AND_BALANCE.md)) are needed after this step.

## 9. Music and sound by situation

### 9.1 Music

| Situation | Today | Proposed |
|---|---|---|
| Normal fight | One track | One for each chapter's place, 7 in all |
| Strong or rare monster, small boss | `boss_mini` | Stays |
| Floor boss | `boss_stage` | Stays |
| **Chapter boss** | `boss_stage` | A heavier track, with a second part for phase two |
| **Vorkath, the Hollow God** | `boss_final` for Vorkath, `boss_stage` for the Hollow God | Vorkath keeps his; the Hollow God gets its own |
| **Hero under 25 % HP** | Nothing | The music gets duller and a heartbeat comes in; no new track |
| **Introductions and ultimates** | Music goes on at full volume | It goes down for the banner, then comes back |
| **Victory, defeat** | One short sound for victory | Two short pieces (5 to 8 s) |

- About 12 new pieces, made with `tools/audio/make_music.py` as the five of today were. With today's sizes (0.2 to 0.3 MB each) that is about 3 MB.
- `music.forest_battle` is already in the game's files and unused: it fits F06–F10.

### 9.2 Sound

| Group | Proposed |
|---|---|
| **Weapon hits** | Blade, heavy, arrow, magic, fist: 3 variations each, so repeated hits do not sound like a machine |
| **What is hit** | Flesh, slime, bone, stone, metal, ghost: a second layer over the weapon's sound |
| **Monster voices** | Small, beast, big, ghost, machine: attack, hurt and death for each. Chapter bosses have their own roar |
| **Elements** | The 8 magic sounds stay |
| **Place** | A quiet background loop for each place: wind, fire, dripping water |

- That is about 45 short sounds, around 0.5 MB.
- **Quality:** today's sounds are made by formulas and marked as placeholders (Q86). For hits and voices, recorded CC0 sounds would be a clear step up (Q290).
- The type of each monster is one word in `enemies.json` (`"material"`, `"voice"`), used by the sound and by the pieces of §6.

## 10. Order, and your questions

Each step can be played when it is done, with before and after pictures. Windows only.

| | Step | What you can see | Size of the work |
|---|---|---|---|
| **0** | **A hit is one moment** (§6.1), sword and bow first, then the staff, spells and ultimates | Blade or arrow touches: sparks, number, recoil and sound together | Medium, almost no art |
| **1** | **One fight as the example:** the burning village (§4) and the Gearjaw with real metal (§5); the button fault fixed | F01–F05's fights in their own place; the F05 boss as all bosses could look | Medium |
| **2** | **Glow, colour and haze** in the battle (§3), once the town's V1 is built | The same fight with glow | Small, after V1 |
| **3** | Places for F06–F35: six, with today's ruins as the castle | Each chapter looks different | Large, mostly art |
| **4** | Metal and glow maps for the other 24 bosses, the hero, the special monsters | Gold is gold, slime is wet | Medium |
| **5** | Music and sound by situation (§9) | Every chapter and every weapon sounds different | Medium |
| **6** | Effects in the 3D world (§6) | Rings on the ground, ribbons, flying bolts, deaths | Large |
| **7** | The eight chapter bosses (§7), the Gearjaw first | Entrances, own attacks, second phases | Large |
| **8** | Player's skills (§8), then the balance runs | Skill, second ultimate, finishing strike | Large |

Steps 3, 4, 5 and 6 do not depend on each other, so their order can change. Step 7 uses the results of all of them.

**Already decided for the town, and used here:** a stylised look, not realistic (Q279); Windows gets everything, the web and phones less (Q280). So the battle stays
painted, with real metal, glow and wet surfaces. The files grow by about 20 to 25 MB on the desktop (an estimate for all steps); on the web, only what the current
floor needs should be loaded.

| Question | Default | Yours | Answer |
|---|---|---|---|
| **Q286 When?** You decided the town comes first, then battles (Q281) | The battle waits for the town | **Steps 0 and 1 now,** because they change no renderer; step 2 after the town's V1; the rest after the town's finished corner (V3) | |
| **Q287 How many places?** | One | **Seven for F01–F35 first;** lava, desert and ice later | |
| **Q288 Which bosses first?** | None | **The eight of §7.3;** the others get names and entrances only | |
| **Q289 The quick skill (1 charge):** may it leave out the 1.7 s introduction? | No: every skill has it | **Yes,** or a fight becomes slow | |
| **Q290 New sounds:** by formula as today, or recorded CC0 sounds? | By formula | **Recorded CC0** for hits and monsters, formulas for magic and buttons. I need your yes to download them | |

## 11. How it is built

| Part | Where |
|---|---|
| Glow, colour, one cut of brightness at the end | The town's V1, a field of the stage's data. `GltfRenderer` already draws into a picture and copies it to the screen (`gltf_frame.cpp` `f_SetColourViews`, now 8 bits). For the battle, each place gets its own values |
| Choosing the place | `battle_system_rig.cpp` `f_UpdateBattleBackdrop` picks a row by floor number; new: by `"theme"`, a boss's own first |
| Places | `battle.json` `"stages3d"`, one row each, new fields for haze, colours and background sound; builders beside `tools/battle3d/make_moonlit_ruins.py` |
| Metal, roughness, glow maps | `lighten_blender.py` (the bake), one correction line for each model; the shader reads them already |
| Rings, ribbons, pieces | New emitter kinds in the `.particle` format (doc 21 §4.4), drawn in the scene |
| Introductions, phases | A boss's own `"intro"` settings over `feelFx` `"bossIntro"`; `"events"` gets music, light and move |
| Music by situation | A class of its own that is told the situation (place, boss, phase, HP) and names the track; the choice sits inside the drawing code today |

**Risks**

- **Two plans share one renderer.** The town and the battle must not change it at the same time: the town's V1 is built first, then used here.
- **Too much glow hides the fight.** The danger cells, the "!" and the aim marks are never covered by it.
- **Phones:** nothing here is measured on a phone yet, so glow and close-up blur start as off there.
- **The Thicketoad's full model is not in the folder** the others are in, so it may have to be made again for step 4.
