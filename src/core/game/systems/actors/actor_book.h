// actor_book.h -- the 3D fighters' data (assets/data/actors3d.json; docs/engine/29_3D_HERO.md §4): which model, which clips and
// which weapon go together, and what happens during a clip. Nothing of it is in the model files: a model, a hero's clips for one
// weapon, a weapon and the arrow are each a file of their own, so any one is changed without the others.
//
// actors3d.json:
//   "hero":     { "<weapon id>": { "battle": "<actor>", "walk": "<actor>" } }   the player with that weapon worn; none: 2D
//   "monsters": { "<monster id>": "<actor>" }        or { "<weapon id>": "<actor>" }: one that fights with the hero's weapon (the Boy, docs/gameplay/49)
//   "actors":   { "<actor>": {
//       "base": "<actor>"           every field it does not have itself is that one's
//       "model", "clips"            .glb under assets/media: the model 1 unit tall, its feet at the origin, facing +Z
//       "moreClips"                 a second file of clips, beside those (the bosses' ultimates, docs/gameplay/56)
//       "real": "<actor>"           the one that plays it with Settings > Graphics > Realistic look on (docs/engine/34)
//       "tall"                      a monster's height in a fight, times; the camera and its name follow
//       "skin", "wet"               living skin: the light under it, its wet coat, 0..1
//       "blendMs", "turn", "scale"  from one clip into the next; degrees about +Y; times the height the scene gives it
//       "fxAt"                      where the battle's effects on it start: a place (below)
//       "loops": [clips]            "aliases": { "<a clip the game asks for>": "<the clip that plays>" }
//       "hitMs": { clip: ms }       when that clip's blow lands (a monster's attack is started this long before its hit)
//       "stepM": { clip: metres }   how far a clip carries it to its target as its blow lands, and back
//       "pace": { clip: heights }   how far a walk or run carries it in a second, in its heights (tools/model3d/gait.py): played by the
//                                   speed it really goes at, so its feet do not slide
//       "fadeMs": ms                when it has died: gone after this (0: it stays)
//       "attach": [ { "name", "model", "clips", "bone", "at", "turn", "scale" } ]
//       "events": { clip: [ { "ms", "do": "fx" | "sound" | "nock" | "release", "name", "on", "at", "scale", "turn", "follow" } ] }
//                                   (an effect named "@release": the one its weapon's level has, weapon_play.json "fx" "release")
//       "shot": { "model", "on", "toward", "at", "scale", "flightMs", "speed", "flightMostMs", "arc", "stickMs", "trailFx", "trailEveryMs", "hitFx", "hitSound" } } }
//
// A place is "<bone>" of the model, "<attached name>" (its grip) or "<attached name>:<its bone>"; "at" moves it, in that bone's
// directions, in heights of the fighter.
#pragma once

#include <glm/glm.hpp>
#include <json.hpp>

#include <map>
#include <string>
#include <vector>

namespace toms {

struct sActorEvent {
    int m_iMs = 0;                        // into the clip
    std::string m_strDo;                  // toms::actor_do
    std::string m_strName;                // an effect of battle.particle, or a sound's key
    std::string m_strOn;                  // a place; empty: the actor's fxAt
    glm::vec3 m_v3At{0.0f};
    float m_fScale = 1.0f, m_fTurn = 0.0f;
    bool m_bFollow = false;               // moves on with its place, else stays where it started
};

struct sActorAttach {
    std::string m_strName, m_strModel, m_strClips, m_strBone;
    glm::vec3 m_v3At{0.0f}, m_v3Turn{0.0f};   // from the bone; degrees about x, y, z
    float m_fScale = 1.0f;
};

// What the program holds on the string and sends flying (the arrow)
struct sActorShot {
    std::string m_strModel;               // empty: this actor shoots nothing
    std::string m_strOn, m_strToward;     // its end is at the one place, and it points to the other
    glm::vec3 m_v3At{0.0f};
    float m_fScale = 1.0f;
    int m_iFlightMs = 180;                // on its way; with a speed (metres a second) longer to a far target, up to the most
    int m_iFlightMostMs = 0;
    float m_fSpeed = 0.0f;
    int m_iStickMs = 0;                   // it stays in the target this long
    float m_fArc = 0.0f;                  // metres above the straight way, in its middle
    std::string m_strTrailFx, m_strHitFx, m_strHitSound;
    int m_iTrailEveryMs = 30;
};

struct sActorDef {
    std::string m_strName, m_strBase;
    std::string m_strModel, m_strClips, m_strMoreClips, m_strFxAt;   // (more clips: a second file of them)
    int m_iBlendMs = 120;
    float m_fTurn = 0.0f, m_fScale = 1.0f;
    std::vector<std::string> m_vLoops;
    std::map<std::string, std::string> m_mapAliases;
    std::map<std::string, int> m_mapHitMs;
    std::map<std::string, float> m_mapStepM, m_mapPace;
    int m_iFadeMs = 0;
    int m_iSmooth = 0;                                             // "smooth": the body rounded at load, 0..2 (docs/engine/30)
    float m_fRim = 0.0f, m_fSoft = 0.0f;                           // "rim": light along the outline; "soft": softer light, 0..1
    float m_fShine = 0.0f;                                         // "shine": a bright window its glossy parts reflect (docs/gameplay/42 §5.1)
    float m_fTall = 1.0f;                                          // "tall": a monster this much taller than its fight says; its name, its HP and the camera follow ("scale": only its picture)
    float m_fSkin = 0.0f, m_fWet = 0.0f;                           // "skin", "wet" (docs/engine/34 R5)
    std::string m_strReal;                                         // "real": who plays it with the realistic look on
    std::vector<sActorAttach> m_vAttach;
    std::map<std::string, std::vector<sActorEvent>> m_mapEvents;   // each clip's, by time
    sActorShot m_oShot;

    bool f_Loops(const std::string& l_strClip) const;
    int f_HitMs(const std::string& l_strClip) const;               // -1: not said
    bool f_HasEvent(const std::string& l_strClip, const std::string& l_strName) const;   // one with that name
    std::vector<std::string> f_Files() const;                      // every .glb it needs
};

class cActorBook {
public:
    bool f_Load(const nlohmann::json& l_jFile, std::string* l_pError = nullptr);
    const nlohmann::json& f_Json() const { return m_jFile; }
    std::string f_Text() const;                                    // the file to save, laid out to be read
    const sActorDef* f_Find(const std::string& l_strActor) const;
    const sActorDef* f_Find(const std::string& l_strActor, bool l_bReal) const;   // with the realistic look: its "real" actor, when it has one
    std::vector<std::string> f_Names() const;
    // The actor of the player with this weapon ("": bare hands), and of this monster; empty: none, nobody is drawn
    std::string f_Hero(const std::string& l_strWeapon, bool l_bWalk, const std::string& l_strStory = std::string()) const;   // (a story with a figure of its own: "heroOfStory")
    std::string f_Monster(const std::string& l_strMonster, const std::string& l_strHeroWeapon = std::string()) const;
    // An actor changed (the actor editor): only what differs from its "base" is written.
    void f_Set(const sActorDef& l_oDef);

private:
    nlohmann::json m_jFile = nlohmann::json::object();
    std::map<std::string, sActorDef> m_mapActors;
};

}  // namespace toms
