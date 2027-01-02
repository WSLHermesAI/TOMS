// special_moves.h -- special moves as data (docs/gameplay/16_SKILLS_AND_PLAYS.md §2 blocks B4 and B5, §6): data/special_moves.json.
//
// A skill is a name, a play, three shows and its damage. The same entry kind serves a weapon's ultimate, a skill from
// the skill list, and a monster's special guard play (moves.json "guardPlay"); a new move is a new entry:
//
//   "star_seal": {
//     "name": "skill.star_seal", "weapon": "staff", "use": "ultimate",
//     "play": { "kind": "shape", "shape": "pentagram", "timeMs": 6000, "size": 230, "cornerRadius": 44 },
//     "demo":   [ { "at": 0, "do": "pathFx", "shape": "pentagram", "fx": "star_trail", "ms": 2000, "corner": "star_burst" },
//                 { "at": 2100, "do": "dim" }, { "at": 2100, "do": "countdown" } ],
//     "step":   [ { "do": "fx", "fx": "star_burst_big" }, { "do": "count" }, { "do": "namePart" } ],
//     "finish": [ { "do": "name" }, { "at": 0, "do": "camera", "zoom": 1.5, "on": "player", "ms": 1600 },
//                 { "at": 200, "do": "clip", "clip": "attack_big" }, { "at": 400, "do": "hits", "count": 10, "gapMs": 110 } ],
//     "damage": 10
//   }
//
// play.kind: a play type's data name (play_type.h): drawShape (trace a shown shape), swipeWay (the sword's prompts: "cues"
// ["way", "way", "v"]), spinCircle (circles round a ring of `size`, "cues" ["cw", "cw", "ccw"], in timeMs; guideFx goes round it), swipeChain (the cues all on the top bar, swiped in order in timeMs; minHits: fewer and it fizzles), pullRelease (aim the moving targets), sequenceClick (the staff's circles), mash (tap `points` times),
// freeSwipe / freeTap / freeShot (any swipe or tap counts for timeMs, each a hit of hitDamage times a normal attack).
// A show is a list of beats, each at a time
// ("at", ms from the show's start; "step" beats at each step): pathFx (particles along a shape, and a "corner" effect
// at each corner), fx (an effect: at the step, the player or the monster), dim, countdown, banner (a text key), name /
// namePart (the move's name, whole or a step's share), count ("3/5"), camera (a close-up), clip (the player's clip),
// hits (the move's hits, its damage shared over them), shake, sound.
//
// Pure: data and functions only; no Game dependency.
#pragma once
#include "game_names.h"   // toms::state, toms::battle_event, ... (no hard-coded name)
#include "json_fwd.h"

#include "play_type.h"

#include <map>
#include <string>
#include <vector>

namespace toms {

struct sShowBeat {
    int m_iAtMs = 0;
    std::string m_strWhat;               // "do": pathFx fx dim countdown banner name namePart count camera clip hits shake sound intro
                                         // (intro: the hero's own boss-style banner, "text" its label, the move's name typed in, "ms")
    std::string m_strFx, m_strCorner, m_strShape, m_strClip, m_strText, m_strOn;   // its effect, a pathFx's corner effect, the shape, the clip, a text key, who
    int m_iMs = 0;                     // how long (pathFx, camera, dim)
    int m_iCount = 0, m_iGapMs = 0;       // hits
    float m_fValue = 0.0f;             // dim strength, shake strength; hits: times the damage of each (0: as it is)
    float m_fZoom = 1.0f;              // camera
    std::string m_strMove;             // camera, on a 3D stage (docs/gameplay/21 §4.2): "" a push in, "orbit" part of a circle and back
    float m_fDeg = 30.0f;              // camera "orbit": how far round (degrees)
    std::string m_strWhen;             // a finish beat: "" always, "full" every step done, "partial" landed but not full, "landed" either (22 §3)
    float m_fSpeed = 1.0f;             // clip, hits: the hero's clip played this many times faster ("speed"; the bow's volley: 4)
    // hits: each hit a projectile falling from the sky onto the monster ("projectile", "impact" where it lands, "flightMs");
    // it is launched flightMs before its hit, and "extra" more fall round the monster for show (the bow's meteor shower)
    std::string m_strProjectile, m_strImpact;
    int m_iFlightMs = 400, m_iExtra = 0;
    std::string m_strFrom;             // hits: "player": the projectiles fly from the hero (a dark or poison spell), "" from the sky
};

struct sSkillPlaySpec {
    ePlayType m_eType = ePlayType::eDRAW_SHAPE;
    std::string m_strShape = toms::gesture::g_pszPentagram;
    bool m_bEveryPoint = false;        // shape: each of its points is a step, the first too, and tapping them one by one does it ("everyPoint")
    int m_iPoints = 5;                 // shape: its corners (set from the shape); others: how many
    int m_iTimeMs = 6000;              // shape / mash / free: the whole play's time
    float m_fHitDamage = 1.0f;         // free: each swipe or tap, times a normal attack
    float m_fSize = 220.0f;            // shape: on the screen
    float m_fCornerRadius = 44.0f;
    std::vector<std::string> m_vCues;  // swipe: each prompt, "way", a gesture or a shape name
    int m_iMinHits = 0;                // fewer steps done than this: the move fizzles (no damage; 22 §3, a chain's 6 of 10)
    std::string m_strGuideFx;          // spin: particles going round the ring the way to draw ("guideFx")
    // spin, the long bow's Taichi (docs/gameplay/26 §6): "anyWay": a turn either way counts (no cues); "turnDamage": [[turns,
    // x], ...]: the damage by turns done (the highest row reached, times a normal attack; none: a fizzle) instead of
    // "damage" x the share; "picture": a picture in the ring that turns with the finger (an RCSS class, .tp.spinpic.<it>)
    bool m_bAnyWay = false;
    std::vector<std::pair<int, float>> m_vTurnDamage;
    std::string m_strPicture;
    int m_iGuidePeriodMs = 900;        // ...once round in this long ("guidePeriodMs")
    std::string m_strAround = "hero";  // shape / spin: where it is drawn: "hero" (on his head, ringY), "monster" (on the one aimed at) or "center" (the screen's middle)
    float m_fRingY = -0.12f;           // spin: the ring's middle this share of the hero's box height down from its top ("ringY"; his picture
                                       // is drawn taller than the box, so his head is above it: -0.12 puts the ring on his head)
};

struct sSpecialMove {
    std::string m_strId, m_strName, m_strWeapon, m_strUse = toms::move_use::g_pszUltimate;   // use: ultimate, skill, guard
    std::string m_strShout;            // "shout": the sound of the hero calling its name (docs/gameplay/42 §9.3)
    int m_iWeaponLevel = 1;            // "weaponLevel": it opens when the weapon is at this level (docs/gameplay/42 §8)
    sSkillPlaySpec m_oPlay;
    std::vector<sShowBeat> m_vDemo, m_vStep, m_vFinish;
    float m_fDamage = 10.0f;           // times a normal attack (the owner: N = 10 to start); a guard skill: unused
    std::string m_strPrompt;             // a text key over the play ("Draw the pentagram!")
};

struct sSpecialMoveTable {
    std::map<std::string, sSpecialMove> m_mapSkills;
    const sSpecialMove* f_Find(const std::string& l_strId) const;
    const sSpecialMove* f_ForWeapon(const std::string& l_strWeapon, const std::string& l_strUse) const;   // the first of that use
};

sSpecialMoveTable f_SpecialMovesFromJson(const nlohmann::json& l_jJ);   // keys starting with "_" are comments

// A show's end: its last beat's time plus its length (a hits beat: count x gapMs).
int f_ShowLength(const std::vector<sShowBeat>& l_vBeats);
// A beat's "when" against the play's outcome (full: every step done; landed: not fizzled, minHits reached): "" always,
// "full", "partial" (landed but not full), "landed" (full or partial).
bool f_BeatOn(const sShowBeat& l_oB, bool l_bFull, bool l_bLanded = true);
// The show's end counting only the beats on for this outcome.
int f_ShowLength(const std::vector<sShowBeat>& l_vBeats, bool l_bFull, bool l_bLanded = true);
// The beats whose time is in (fromMs, toMs] (fromMs < 0: from the start, the beats at 0 too).
std::vector<const sShowBeat*> f_BeatsDue(const std::vector<sShowBeat>& l_vBeats, int l_iFromMs, int l_iToMs);
// The move's name as far as a step: the first `done` of `total` shares of its letters (UTF-8 kept whole).
std::string f_NamePart(const std::string& l_strName, int l_iDone, int l_iTotal);

// A chained ultimate (a row of swipes or turns; the owner, 2027-01-02): it opens at `need` charge points like the others, but only as many
// steps as were charged: 3 points 3 steps, 4 points 4, ... up to the move's own count. A shape, a mash, arrows: never cut (docs/gameplay/22 §3).
inline bool f_Chained(const sSpecialMove& l_oM) { return f_IsSwipePlay(l_oM.m_oPlay.m_eType) || l_oM.m_oPlay.m_eType == ePlayType::eSPIN_CIRCLE; }
// Its steps for this charge. base: the points a first life needs (after a rebirth fewer are needed for the same steps).
int f_ChargeSteps(const sSpecialMove& l_oM, int l_iCharge, int l_iNeed, int l_iBase);
// How far the charge goes on filling with these moves: enough for the longest chain among them
int f_ChargeCap(const std::vector<const sSpecialMove*>& l_vMoves, int l_iNeed, int l_iBase);
// A chain cut to so many steps has this share of its time: a start of its own, then the same for each step
inline float f_ChainTimeShare(int l_iSteps, int l_iAll) { return 0.3f + 0.7f * (float)l_iSteps / (float)(l_iAll > 0 ? l_iAll : 1); }

// The damage x for so many turns (the highest row of turnDamage reached; 0: below the first row).
inline float f_TurnDamage(const sSkillPlaySpec& l_oP, int l_iTurns) {
    float l_fX = 0.0f;
    for (const auto& [l_iAt, l_fMul] : l_oP.m_vTurnDamage) if (l_iTurns >= l_iAt) l_fX = l_fMul;
    return l_fX;
}

} // namespace toms
