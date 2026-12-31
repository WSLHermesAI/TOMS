// scene_book.h -- a cinematic's file (docs/gameplay/48_CINEMATIC_STORY.md §5; assets/data/cinematics/<folder>/<id>.json) read into steps and what
// happens at which moment; the list of everything it uses, made from what it says; what is wrong with it. No drawing, no game:
// the game, the editor and the data test read a scene through here.
#pragma once

#include <json.hpp>   // a cue keeps its own fields

#include <functional>
#include <set>
#include <string>
#include <vector>

namespace toms {

enum class eSceneTrack { Camera, Actor, Words, Effect, Sound, Story };
enum class eSceneEnd { Time, Press, Choice, Play, Fight };

struct sSceneCue {
    int m_iAtMs = 0;
    eSceneTrack m_eTrack = eSceneTrack::Camera;
    nlohmann::json m_jData;
};

struct sSceneStep {
    std::string m_strId, m_strNext;
    eSceneEnd m_eEnd = eSceneEnd::Time;
    bool m_bFloor = false;              // on the floor he stands on, not at the scene's place
    bool m_bAgain = false;              // the next try starts here (the fight after it was lost)
    int m_iLengthMs = 0;                // until its last cue is over
    std::vector<sSceneCue> m_vCues;     // by time
    nlohmann::json m_jData;             // the step as written: choices, monsters, a play's fields
};

struct sScene {
    std::string m_strId, m_strPlace;
    nlohmann::json m_jTitle, m_jCast, m_jMarks;
    std::vector<sSceneStep> m_vSteps;
    int f_Step(const std::string& l_strId) const;   // -1: none of that name
    int f_Again() const;                            // the step marked "again", else 0
};

// The names a scene may use, for f_Problems. An empty set: that kind is not checked.
struct sSceneCatalog { std::set<std::string> m_setActors, m_setPlaces, m_setEffects, m_setSounds, m_setMonsters; };

class cSceneBook {
public:
    static sScene f_Read(const nlohmann::json& l_jFile);
    // The scene as it is played now: a step or an answer whose "requires" (condition.h) does not hold is left out
    static nlohmann::json f_ForNow(nlohmann::json l_jFile, const std::function<bool(const nlohmann::json&)>& l_fnHolds);
    static nlohmann::json f_ActionIn(const nlohmann::json& l_jActions);       // an event's "cinematic" action; null: it has none
    // {"actors", "places", "effects", "sounds", "music", "monsters"}: sorted, each once
    static nlohmann::json f_Uses(const nlohmann::json& l_jFile);
    static std::vector<std::string> f_Problems(const nlohmann::json& l_jFile, const sSceneCatalog& l_oCat);
    static int f_CueMs(eSceneTrack l_eTrack, const nlohmann::json& l_jCue);   // how long one takes ("ms", or what is usual)
    static const char* f_TrackField(eSceneTrack l_eTrack);                    // "camera", "actors", ...
};

}  // namespace toms
