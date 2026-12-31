// play_type.h -- every way of playing an attack is one play type, named in data (docs/gameplay/17_WEAPONS_AND_PLAYS.md §4.1):
// weapon_play.json "play", special_moves.json "play": { "kind": ... }, a scenario's battle "play".
// The types still to come (rhythmTap, holdCharge, tapTarget, reload, volleySet) join this list with their plays.
//
// Pure: no Game dependency.
#pragma once
#include <string>

namespace toms {

enum class ePlayType {
    eTRACK,            // "track"          the point track (a scenario's default; a weapon with no play of its own)
    eSWIPE_WAY,        // "swipeWay"       swipe one of 8 ways; the prompts may also ask for gestures
    eSWIPE_GESTURE,    // "swipeGesture"   a gesture (V, M, square), any direction
    eSWIPE_RECALL,     // "swipeRecall"    the ways shown one by one, then hidden: swiped back from memory in a time (docs/gameplay/22 §2)
    eSWIPE_CHAIN,      // "swipeChain"     a row of commands on the top bar, swiped in order in one time (a skill, 22 §3)
    eDRAW_SHAPE,       // "drawShape"      trace a shown shape, point by point
    eSEQUENCE_CLICK,   // "sequenceClick"  tap the shown spots in order
    ePULL_RELEASE,     // "pullRelease"    drag back and let go at a target
    eMASH,             // "mash"           tap as fast as possible
    eFREE_SWIPE,       // "freeSwipe"      any swipe anywhere counts, for a time
    eFREE_TAP,         // "freeTap"        any tap anywhere counts, for a time
    eFREE_SHOT,        // "freeShot"       any swipe shoots and always hits, for a time
    eHINT_BAR,         // "hintBar"        a marker runs along hints: each a way to swipe or a click, in time; a miss stops the attack (docs/gameplay/54)
    eSPIN_CIRCLE,      // "spinCircle"     circles drawn round a ring, clockwise or anticlockwise, each turn one step (a skill, 22 §4)
};

// A data name; the older names still work (a saved battle setup may use them). Anything else: the track.
inline ePlayType f_PlayTypeFromString(const std::string& l_strS) {
    if (l_strS == "swipeWay" || l_strS == "slice") return ePlayType::eSWIPE_WAY;
    if (l_strS == "swipeGesture") return ePlayType::eSWIPE_GESTURE;
    if (l_strS == "swipeRecall") return ePlayType::eSWIPE_RECALL;
    if (l_strS == "swipeChain") return ePlayType::eSWIPE_CHAIN;
    if (l_strS == "drawShape" || l_strS == "shape") return ePlayType::eDRAW_SHAPE;   // name-ok: a play type's old data name
    if (l_strS == "sequenceClick" || l_strS == "circles") return ePlayType::eSEQUENCE_CLICK;
    if (l_strS == "pullRelease" || l_strS == "bow") return ePlayType::ePULL_RELEASE;
    if (l_strS == "mash") return ePlayType::eMASH;
    if (l_strS == "freeSwipe") return ePlayType::eFREE_SWIPE;
    if (l_strS == "freeTap") return ePlayType::eFREE_TAP;
    if (l_strS == "freeShot") return ePlayType::eFREE_SHOT;
    if (l_strS == "hintBar") return ePlayType::eHINT_BAR;
    if (l_strS == "spinCircle") return ePlayType::eSPIN_CIRCLE;
    return ePlayType::eTRACK;
}

inline const char* f_PlayTypeName(ePlayType l_eT) {
    switch (l_eT) {
    case ePlayType::eSWIPE_WAY: return "swipeWay";
    case ePlayType::eSWIPE_GESTURE: return "swipeGesture";
    case ePlayType::eSWIPE_RECALL: return "swipeRecall";
    case ePlayType::eSWIPE_CHAIN: return "swipeChain";
    case ePlayType::eDRAW_SHAPE: return "drawShape";
    case ePlayType::eSEQUENCE_CLICK: return "sequenceClick";
    case ePlayType::ePULL_RELEASE: return "pullRelease";
    case ePlayType::eMASH: return "mash";
    case ePlayType::eFREE_SWIPE: return "freeSwipe";
    case ePlayType::eFREE_TAP: return "freeTap";
    case ePlayType::eFREE_SHOT: return "freeShot";
    case ePlayType::eHINT_BAR: return "hintBar";
    case ePlayType::eSPIN_CIRCLE: return "spinCircle";
    default: return "track";
    }
}

// The swipe family: each answer a cut that hits at once (the sword's slash, its combo clips); the two with their own clock
// (recall, chain) do not run on the cue track.
inline bool f_IsSwipePlay(ePlayType l_eT) {
    return l_eT == ePlayType::eSWIPE_WAY || l_eT == ePlayType::eSWIPE_GESTURE || l_eT == ePlayType::eSWIPE_RECALL || l_eT == ePlayType::eSWIPE_CHAIN;
}
inline bool f_IsCueTrackSwipe(ePlayType l_eT) { return l_eT == ePlayType::eSWIPE_WAY || l_eT == ePlayType::eSWIPE_GESTURE; }
// Each answer hits the monster at once; the end of the play only deals the rest
inline bool f_HitsAtOnce(ePlayType l_eT) { return f_IsSwipePlay(l_eT) || l_eT == ePlayType::eSEQUENCE_CLICK || l_eT == ePlayType::eHINT_BAR; }
inline bool f_IsFreePlay(ePlayType l_eT) { return l_eT == ePlayType::eFREE_SWIPE || l_eT == ePlayType::eFREE_TAP || l_eT == ePlayType::eFREE_SHOT; }

} // namespace toms
