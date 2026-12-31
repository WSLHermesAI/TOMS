# 40. The town's people: a town that lives (plan and first version, 2026-12-23)

中文：[zh_TW/40_TOWN_PEOPLE.md](zh_TW/40_TOWN_PEOPLE.md).

**Status: the first version is in the game on Windows** (main screen > 城鎮). People rescued from the tower walk in the 3D town, work,
stop on the way, talk to themselves and to each other, go home and in, and can be talked to. The town grows as more are
rescued. On 2026-12-24 came a thank-you gift, requests, and the first two rescued, Tobi and the blacksmith, as 3D figures; since 2026-12-27 everybody is in 3D. §2 says what is built and what is
only proposed. The answers are in §8.

The town itself is doc [39](39_TOWN_3D.md); its rules (values, places) are doc [36](36_TOWN_AND_BATTLE_CLARITY.md) §5.

![The town with people home, all of it and behind the hero](town/town_people.jpg)

## 1. What makes a town feel alive, and why the player talks

| The player feels | Because | How |
|---|---|---|
| "I did this" | the street fills with the people they saved | nobody walks here before they are rescued; houses and roads appear with them |
| "Somebody is waiting for me" | a rescued person waits before the hero with a golden "!" | until the hero has talked to them once |
| "They have a life of their own" | they work, stop, chat and go home without the player | each person's own areas, work and pace |
| "They know me, and what happened" | they greet the hero, and their words change with the story | lines with conditions; the talks with news by chapter |
| "It is worth coming back" | something new or useful after each climb | §2, the proposed part |

## 2. What is built, and what is proposed

| | Status |
|---|---|
| A record of who is rescued, who lives here, who was talked to (§3) | built |
| 21 people, each with their own data: home, areas, work, pace, lines (§3) | built |
| What can be walked is worked out while the game runs, and again when the town grows (§4) | built |
| Walking like people do, with stops and work; going into a house and coming out later (§5) | built |
| Two who meet stop and chat: 14 chats of their own and 3 for anyone | built |
| The hero near: they stop, turn and greet. Enter, or a tap on the person, opens their talk | built |
| The town grows twice, at 4 and at 10 rescued people (§6) | built |
| A thank-you gift at the first talk after the rescue (§6b) | built |
| One request at a time in the whole town: a "?" over the head, a small reward (§6b) | built, 14 requests |
| All 21 as 3D figures ([29](../engine/29_3D_HERO.md) §9) | built 2026-12-27 |
| **Hints:** a person tells about the next boss or a hidden chest before the climb | proposed |
| **Moments together:** a feast at the fire after a chapter, children who follow the hero, Bran's house going up step by step | proposed |
| **Evening:** lamps, fewer people in the street, more at the fire | later (Q254) |

## 3. The record and the people's data

**The record** (`cRescueBook`). The rescue already sets a flag in the saved game, `home.baker`. The village's places
(`hub.json`) name these flags. The book reads them, so there is no second list that could disagree. It answers:

- who lives here;
- how many were rescued (the town's size follows it);
- who has not been talked to since: a second flag, `town.met.baker`, is set and saved at the first talk.

**A person** is one entry in [town_people.json](../../assets/data/town_people.json):

| Field | Says |
|---|---|
| `place` | the village place whose flag brings them home, and whose talk they give |
| `home` | their house. With several, the first that stands: the baker lives in the west house until the bakery is built |
| `areas` | where they stroll |
| `work` | where they work, how they move there (`look`, `nod`, `sway`, `hop`), for how long, and what they say |
| `speed`, `pause`, `trips`, `inside` | their pace, how often they stop on the way, how many places they visit, how long they stay home |
| `lines`, `greet` | words to themselves, words for the hero. `flag` and `until` tie a line to the story |
| `actor` | their 3D figure (`actors3d.json`). Without one, or with 3D fighters off, the painted picture |
| `gift` | what they say and give at the first talk after the rescue (§6b) |
| `aloneUntil` | nobody chats with them before this flag: Bran, until the parents are home |

`chats` at the end of the file holds what two people say to each other. `mostOut` is how many may be out at a time (10).

**To add a person:** one entry here. No code.

## 4. Where they can walk

`cTownWalkMap` makes it from the town as it stands now, when the town opens and each time it grows:

1. The ground is cut into squares of half a metre. A square in a wall, a rock or the fire pit is blocked.
2. Only squares that can be reached from the start count, so nobody is sent behind a wall.
3. A square is road or grass. Grass costs 3.5 times as much, so people take the road unless the way over the grass is much shorter.
4. The areas are filled in: those named in `town.json`, the ground before each house (`bakery.yard`), `roads`, `all`.

A way from A to B has a little chance in it, so two people do not walk in one line. An area the town does not have yet is
left out: the fisherman goes to the rocks only once they exist.

## 5. What a person does

```
in the house ──> out by the door ──> walks to a place ──> works, or looks about ──┐
     ▲                                  │      ▲                                  │
     │                                  └ stops on the way, chats                 │
     └── goes in and is gone  <── walks home  <── enough places visited  <────────┘
```

- **Walking:** along the roads, corners cut a little, each at their own pace. They step to the right of somebody in the way.
- **Stops on the way:** about half of the longer walks are broken by a pause of 2 to 5 seconds; they look left and right.
- **The hero within 2.6 m:** they stop, turn and greet. When the hero goes on, so do they. The hero walks through people, so nobody
  can block a door.
- **Words:** at most 4 at a time on the screen, never one over another, over a sign or under a panel; the nearest to the hero is
  shown first.
- **Somebody with a request** stays out until it is done. When all 10 places in the street are taken, the next free one is theirs.
- **When the town opens,** about half of the people are already in the streets.

## 6. How the town grows

**Changed 2026-12-31 ([53](53_TOWN_REBUILD.md)):** the town now has its full size from the start and lies in ruins; each house is built again by a
mission. The table is how it was before; `"people": N` still works for a single piece.

Everything in [town.json](../../assets/data/town.json) can carry `"people": N`: it stands there once N people are rescued.

| Rescued | Size | New |
|---|---|---|
| 0 | 44 × 42 m | the castle, the tower, the village house, the shop, the smith, two houses |
| 4 | 72 × 42 m | bakery, inn, healer's house, library, and the roads to them |
| 10 | 72 × 58 m | the family's house, mill, weavers' house, the field, the rocks where the fisherman sits |

The game looks at the record when the town opens and once a second after that. When the town has grown, the houses, the picture, the
walk map and everybody's ways are made again.

## 6b. Gifts and requests

**The gift.** Everybody freed from the tower gives something small, once, at the first talk: two potions, some ore, a few coins. Their
words come first, then the item in a dialog, then their usual talk.

**Requests.** One at a time in the whole town:

1. Somebody the hero has already talked to has a golden "?" over the head.
2. They ask for something the monsters drop, 1 to 4 of it. The town then shows it under the hero's panel, with how many are in
   the bag: "Baker asks for: Slime Gel 0/2".
3. With enough in the bag, the talk offers to hand them over. The things are taken and the reward is given.
4. The next request comes after another climb. There are no daily gifts.

A request already heard stays the open one, whoever is rescued meanwhile. The rewards are worth more than the store pays for the things.

**The data** is in `town_people.json`: `gift` with each person, and `requests` (who, item, count, words, reward) in the order they
come. The reward uses the same actions as a talk's choices. **What was given, heard and done** is saved with the run:
`town.gift.baker`, `town.ask.oven_door`, `town.done.oven_door`, and `town.rest` until the next climb.

## 7. The code

All in `src/core/game/systems/town/`. `cTownCast` and `cTownCrowd` draw.

| Object | Does |
|---|---|
| `cRescueBook`, `sTownPeople` (`town_people`) | the record; the people's data |
| `cTownPlan` (`town_plan`) | the town of so many people: walls, roads, areas |
| `cTownWalkMap` (`town_walk_map`) | what can be walked, the way from A to B |
| `cTownFolk` (`town_folk`) | what each person does |
| `cTownFavors` (`town_favors`) | gifts and requests: which one is open, and their pages before a person's own talk |
| `cTownCast` (`town_cast`) | the people with a 3D figure |
| `cTownLabels` (`town_labels`) | where signs, names and words can stand on the screen ([39](39_TOWN_3D.md) §4.0) |
| `cTownCrowd` (`town_crowd`) | puts them together; pictures, words, names |

**Tests:** `unit.town_folk_test` plays ten minutes of the town's life at its full size: nobody stands in a wall or jumps, people go home and
in, stop on the way, and most of their way is on roads. It also checks every person's ways at each of the three sizes.
It goes through every request from the first to the last.
`scenario.main_town_people` walks up to the baker in the real game and talks; `main_town_gift` receives the gift, and `main_town_request`
hands over two slime gels.

**Known limits:**

- With 3D fighters switched off, the people are the small painted pictures again (32 pixels).
- The 3D figures share the hero's limits: a face that does not move, hands that are always fists. Long skirts bend with the legs.
- Mira and Bran have no painted picture of their own; the hunter's and the lumberjack's stand in. The village elder's is a
  placeholder, so the town shows the pilgrim's.
- The miller, the weaver, the fisherman and the tailor share one talk, the village square's.

## 8. Questions

| Question | Default | Yours | Answer |
|---|---|---|---|
| **Q251** What do the people look like? | the painted pixel pictures | Try three people in 3D (baker, Tobi, Mira). If you like them, give all of them one shared set of animations, so each new person is only a model | **yours** (2026-12-23): the three are built, with the shared animations |
| **Q252** How many in the streets at a time? | 10 | Keep 10, then measure on a phone | **yours**: 10. The phone measurement is skipped for now |
| **Q253** What does talking give? | only the talk | A small gift once at the first talk after the rescue, and one request at a time in the whole town. No daily gifts, or it becomes a chore | **yours**: built (§6b) |
| **Q254** Day and evening in the town? | always day | Later, after the look of the people is decided | **yours**: later |
| **Q255** What makes the town grow? | the number of rescued people (4, 10) | Keep it now. Move to the three values of doc 36 §5.2 (population, trade, civilization) when those are built | **yours**: kept |
| **Q256** Do the other 18 people become 3D too? | the three stay a trial, the others painted | Yes, if you like the three: about 5 minutes of computing each, and no new animation | **only the first two rescued** (2026-12-24): Tobi and the blacksmith are 3D, everybody else is painted, to see both walk in the same town. The baker's and Mira's models stay in the project; `"actor"` in `town_people.json` brings them back |
| **Q258** After seeing both walk: are the town's people 2D or 3D? | Tobi and the blacksmith 3D, everybody else painted | All in 3D: beside the 3D hero the painted ones look flat and always face the camera | **All in 3D** (the owner, 2026-12-24): built 2026-12-27 |

### Everybody in 3D (2026-12-27)

![The 17 new people, standing and walking](town/v4_people.jpg)

### 2D and 3D side by side (Q256, Q258): the comparison of 2026-12-24

![Tobi in 3D runs past, Mira and the baker are painted](town/people_2d_3d.gif)

![The blacksmith in 3D beside the painted healer](town/blacksmith_3d.jpg)

| | 3D (Tobi, the blacksmith) | Painted (everybody else) |
|---|---|---|
| Walking | turns where they go, legs and arms swing, casts a shadow | slides along, always faces the camera |
| Up close | as fine as the hero | coarse squares, 32 pixels |
| Size of the files | 0.9 MB a person | almost nothing |

## 9. Next steps

1. Hints before a climb, and moments together (§2).
