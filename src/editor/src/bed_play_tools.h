// bed_play_tools.h -- the battle editor's auto-play tools (docs/gameplay/34 §6.6; the owner, 2026-12-14: "replay control go
// with battle editor", "F9 and F7 should move to BattleEditor", "make battle editor run the same resolution in replay
// mode"). Three tabs and a bar, each its own object, over the editor's game view (cBgfxViewport):
//
//   cReplayTab     the runs of a folder (log/autoplay, or one chosen); a double-click plays one, at the speed chosen, in
//                  the game view, which starts again in replay mode (the design canvas pinned at 1280 x 720, no 3D
//                  battle stage, no opening story: the way the run was made).
//   cReplayBar     under the game view while a replay plays: play / pause, the speed, the clock, the timeline
//                  (cReplayTimeline: floors named, fights, talks, the stop; drag its playhead, it jumps when let go),
//                  where the game went another way, Stop.
//   cTuningTab     the F9 panel: the fight's monsters, their numbers in the fight and in enemies.json; pause the fight,
//                  change them, Apply (this fight), Save (enemies.json and the tuning log).
//   cAutoPlayTab   the F7 panel: the settings (a ready-made one from data/autoplay.json, changed by hand), auto-play here
//                  in the game view, runs offscreen (toms_game.exe hidden), the results, compared side by side.
//
// The three tabs and the bar are in bed_play_tools/ (replay_tab.h, replay_bar.h, tuning_tab.h, auto_play_tab.h); this file
// has what they share.
//
// The game keeps the tools themselves (cRunReplay, cMonsterTuner's file edits, cAutoLaunch, cAutoPanel's reading); these
// are their Qt faces. The game draws none of its own in the editor (cGame::f_SetHostTools(false)); toms_game keeps its own
// replay list and bar (a replay may become a tutorial or a game feature later).
#pragma once
#include <QString>

namespace bed {

// x0.25 .. x32 on a slider of 0 .. 140 (x2 every 20 steps)
float f_SpeedOfSlider(int l_iPos);
int f_SliderOfSpeed(float l_fSpeed);
QString f_Clock(int l_iMs);   // 1:02:03 / 2:03

}  // namespace bed
