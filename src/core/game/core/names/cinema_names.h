// cinema_names.h -- the names of the story's cinematics (docs/gameplay/48_CINEMATIC_STORY.md; systems/cinema/): the fields of a scene file
// that field_keys.h does not have yet, the words it is written in, the names cinema.rml binds. An area's own small header
// (docs/project/17_BUILD_SPEED.md): a new name here compiles only the files of the cinematics again, not the whole game.
#pragma once

namespace toms {

namespace field {   // assets/data/cinematics/**/*.json (with field_keys.h's)
inline constexpr const char g_pszBubble[]     = "bubble";       // words: over the head, not at the bottom
inline constexpr const char g_pszCut[]        = "cut";          // camera: there at once, not gliding
inline constexpr const char g_pszDist[]       = "dist";         // camera: times the distance that fits everybody
inline constexpr const char g_pszEnds[]       = "ends";
inline constexpr const char g_pszFace[]       = "face";         // cast: whom or what he looks at
inline constexpr const char g_pszGood[]       = "good";         // a play in time: what follows
inline constexpr const char g_pszCinematic[]  = "cinematic";    // a test scenario's scene, and what it expects
inline constexpr const char g_pszHidden[]     = "hidden";       // cast: not there until "show"
inline constexpr const char g_pszHoldPose[]   = "holdPose";     // a clip's last picture stays
inline constexpr const char g_pszLate[]       = "late";         // ...too late
inline constexpr const char g_pszOf[]         = "of";           // camera: whom it shows
inline constexpr const char g_pszPart[]       = "part";         // show, hide: only what he carries by this name (actors3d.json "attach")
inline constexpr const char g_pszPlaces[]     = "places";       // uses
inline constexpr const char g_pszShake[]      = "shake";        // camera: metres
inline constexpr const char g_pszSide[]       = "side";         // camera: 1 or -1
inline constexpr const char g_pszTilt[]       = "tilt";         // cast, "do": "tilt": [forward, sideways] degrees round his middle: [-90, 0] lies on the back, [0, 180] hangs upside down
inline constexpr const char g_pszTile[]       = "tile";         // cast: where on the floor
inline constexpr const char g_pszWatch[]      = "watch";        // fight: who stands by
inline constexpr const char g_pszWords[]      = "words";
}  // namespace field

namespace download_part {   // (with game_names.h's)
inline constexpr const char g_pszScene[] = "scene/";   // + a scene ("ch01/c1_rescue_baker"): its people, their things, its music, whom it fights
}  // namespace download_part

namespace cinema_shot {   // camera "shot"
inline constexpr const char g_pszWide[]     = "wide";
inline constexpr const char g_pszTwo[]      = "two";
inline constexpr const char g_pszShoulder[] = "shoulder";
inline constexpr const char g_pszClose[]    = "close";
inline constexpr const char g_pszLow[]      = "low";
inline constexpr const char g_pszFollow[]   = "follow";
inline constexpr const char g_pszOrbit[]    = "orbit";
inline constexpr const char g_pszPath[]     = "path";
inline constexpr const char g_pszFree[]     = "free";
inline constexpr const char* const g_arrAll[] = {g_pszWide, g_pszTwo, g_pszShoulder, g_pszClose, g_pszLow, g_pszFollow, g_pszOrbit, g_pszPath, g_pszFree};
}  // namespace cinema_shot

namespace cinema_end {   // a step's "end"
inline constexpr const char g_pszTime[]   = "time";
inline constexpr const char g_pszPress[]  = "press";
inline constexpr const char g_pszChoice[] = "choice";
inline constexpr const char g_pszPlay[]   = "play";
inline constexpr const char g_pszFight[]  = "fight";
inline constexpr const char* const g_arrAll[] = {g_pszTime, g_pszPress, g_pszChoice, g_pszPlay, g_pszFight};
}  // namespace cinema_end

namespace cinema_do {   // an actor's "do"
inline constexpr const char g_pszClip[] = "clip";
inline constexpr const char g_pszWalk[] = "walk";
inline constexpr const char g_pszRun[]  = "run";
inline constexpr const char g_pszFace[] = "face";
inline constexpr const char g_pszPut[]  = "put";    // there at once
inline constexpr const char g_pszShow[] = "show";
inline constexpr const char g_pszHide[] = "hide";
inline constexpr const char g_pszSign[] = "sign";   // a sign over the head
inline constexpr const char g_pszTilt[] = "tilt";   // turned round his middle, in "ms"
inline constexpr const char* const g_arrAll[] = {g_pszClip, g_pszWalk, g_pszRun, g_pszFace, g_pszPut, g_pszShow, g_pszHide, g_pszSign, g_pszTilt};
}  // namespace cinema_do

namespace cinema_word {
inline constexpr const char g_pszHero[]  = "@hero";   // cast "actor": the player's figure with the weapon he holds
inline constexpr const char g_pszFloor[] = "floor";   // a step's "place": the tower's floor he stands on
inline constexpr const char g_pszFade[]  = "fade";    // effects "do": the picture to black ("to" 1) or back ("to" 0)
inline constexpr const char g_pszEnd[]   = "end";     // "next": the scene is over
inline constexpr const char g_pszElseHero[] = "sword"; // his figure when the weapon he holds has none
}  // namespace cinema_word

namespace story_action { inline constexpr const char g_pszCinematic[] = "cinematic"; }   // {scene, talk}: play it; where it cannot be shown, the talk
namespace run_flag { inline constexpr const char g_pszSceneAgain[] = "cinema.again."; }   // + a scene's id: its fight was lost
namespace scene { inline constexpr const char g_pszCinematic[] = "cinematic"; }

namespace ui {   // cinema.rml
inline constexpr const char g_pszCinema[]      = "cinema";
inline constexpr const char g_pszBars[]        = "bars";
inline constexpr const char g_pszBlack[]       = "black";
inline constexpr const char g_pszColor[]       = "color";
inline constexpr const char g_pszKeyMark[]     = "key_mark";
inline constexpr const char g_pszPlayGoodAt[]  = "play_good_at";
inline constexpr const char g_pszPlayGoodW[]   = "play_good_w";
inline constexpr const char g_pszPlayMark[]    = "play_mark";
inline constexpr const char g_pszPlayOn[]      = "play_on";
inline constexpr const char g_pszPlayText[]    = "play_text";
inline constexpr const char g_pszSigns[]       = "signs";
inline constexpr const char g_pszSkipLabel[]   = "skip_label";
inline constexpr const char g_pszSkipShare[]   = "skip_share";
inline constexpr const char g_pszTitleCard[]   = "title_card";
inline constexpr const char g_pszCinPress[]    = "cin_press";    // act('...')
inline constexpr const char g_pszCinChoose[]   = "cin_choose";
inline constexpr const char g_pszCinHover[]    = "cin_hover";
inline constexpr const char g_pszCinSkip[]     = "cin_skip";
inline constexpr const char g_pszCinSkipNow[]  = "cin_skip_now";   // (a test's)
}  // namespace ui

}  // namespace toms
