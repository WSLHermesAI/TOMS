// work_names.h -- the names of the town's jobs and quests (docs/gameplay/50_TOWN_WORK.md). Small headers by area: docs/project/17.
#pragma once

namespace toms::field {   // data/town_work.json (with field_keys.h's)
inline constexpr const char g_pszJobs[]       = "jobs";
inline constexpr const char g_pszJob[]        = "job";          // a quest's goal: that job, "count" times well enough
inline constexpr const char g_pszHow[]        = "how";          // a job: how it is played
inline constexpr const char g_pszPaidTimes[]  = "paidTimes";    // jobs paid between two climbs
inline constexpr const char g_pszPassScore[]  = "passScore";    // from this score a job counts for a quest and may bring a find
inline constexpr const char g_pszPerChapter[] = "perChapter";   // the pay grows by this share with each chapter cleared
inline constexpr const char g_pszFinds[]      = "finds";        // a job: what may be found at it
inline constexpr const char g_pszMinScore[]   = "minScore";
inline constexpr const char g_pszGoals[]      = "goals";
inline constexpr const char g_pszAfterQuest[] = "afterQuest";   // a quest: open once that one is done
inline constexpr const char g_pszOpens[]      = "opens";        // town_work.json: a quest: a text key, what else it opens
inline constexpr const char g_pszQuest[]      = "quest";        // town.json: a prop or tree that stands once this quest is done
inline constexpr const char g_pszUntilQuest[] = "untilQuest";   // ... that lies there only until it is done
inline constexpr const char g_pszBuildQuest[] = "build";        // ... a plot: the quest that builds its house; its "ruin" until then (docs/gameplay/53)
inline constexpr const char g_pszBuilt[]      = "built";        // ... false: a ruin or a building site stands there (cTownWorkBook::f_BuiltTown writes it)
inline constexpr const char g_pszRescued[]    = "rescued";      // a quest: open once this villager is home
inline constexpr const char g_pszLogs[]       = "logs";         // chop: how many; good: the green part, first and last log; perfect: its middle; swingMs: there and back
inline constexpr const char g_pszSwingMs[]    = "swingMs";
inline constexpr const char g_pszLimitMs[]    = "limitMs";
inline constexpr const char g_pszPush[]       = "push";         // water ("lean": how fast a tilt grows): the wind; steer: the player's; safe: tilt with no spill, the share of the bar that is green; spill: a second
inline constexpr const char g_pszSteer[]      = "steer";
inline constexpr const char g_pszSafe[]       = "safe";
inline constexpr const char g_pszSpill[]      = "spill";
inline constexpr const char g_pszFallMs[]     = "fallMs";       // fruit ("everyMs": one falls): how long; golden, rotten: how many of them are
inline constexpr const char g_pszGolden[]     = "golden";
inline constexpr const char g_pszRotten[]     = "rotten";
inline constexpr const char g_pszBlows[]      = "blows";        // chop (docs/gameplay/50 §2.2): how many a log takes ("hold": held and let go)
inline constexpr const char g_pszMoment[]     = "moment";       // fruit: to be answered in time (job_moment.h): hold, firstMs, everyMs, runMs [slow, fast], good, perfect
inline constexpr const char g_pszFirstMs[]    = "firstMs";
inline constexpr const char g_pszRunMs[]      = "runMs";
inline constexpr const char g_pszWindMs[]     = "windMs";       // water: the wind blows one way so long [shortest, longest]; "hint": an arrow shows its way
inline constexpr const char g_pszRocks[]      = "rocks";        // mine: how many stand at once (3 to 5); opened: so many for 100 points
inline constexpr const char g_pszOpened[]     = "opened";
inline constexpr const char g_pszTaps[]       = "taps";         // ... to open one; heatTaps: so many without a pause and it blows up; cool: its heat lost a second, left alone
inline constexpr const char g_pszHeatTaps[]   = "heatTaps";
inline constexpr const char g_pszDecay[]      = "decay";        // mine: a rock left alone loses so many taps a second
inline constexpr const char g_pszDrawMs[]     = "drawMs";       // hunt: the bow held so long is fully drawn; an arrow flies so long [fully drawn, hardly]
inline constexpr const char g_pszFlyMs[]      = "flyMs";
inline constexpr const char g_pszCool[]       = "cool";
inline constexpr const char g_pszSpotTaps[]   = "spotTaps";     // ... the marked place moves after so many; 0: it stays
inline constexpr const char g_pszKegMs[]      = "kegMs";        // ... between two powder kegs; kegStayMs: how long one stands
inline constexpr const char g_pszKegStayMs[]  = "kegStayMs";
inline constexpr const char g_pszAnimals[]    = "animals";      // hunt ("count" of them): which (work_art); they stop so long, cross the whole field so fast [first, last one]
inline constexpr const char g_pszStandMs[]    = "standMs";
inline constexpr const char g_pszCrossMs[]    = "crossMs";
inline constexpr const char g_pszWaitMs[]     = "waitMs";       // ... before the next one [shortest, longest]; quickMs: hit so soon, it counts fully; reloadMs: until the next arrow
inline constexpr const char g_pszQuickMs[]    = "quickMs";
inline constexpr const char g_pszReloadMs[]   = "reloadMs";
inline constexpr const char g_pszShower[]     = "shower";       // fruit: how many fall when the branch is shaken in time
inline constexpr const char g_pszFindCount[]  = "findCount";    // a level: how many things are found at it
inline constexpr const char g_pszLevelScore[] = "levelScore";   // the next level opens after "levelGood" goes over this score, or after "levelPlays" goes
inline constexpr const char g_pszLevelGood[]  = "levelGood";
inline constexpr const char g_pszLevelPlays[] = "levelPlays";
inline constexpr const char g_pszEventFolders[] = "eventFolders";   // tower_run.json, a story: whose events are its own (the folder's first letters)
inline constexpr const char g_pszQuests[]     = "quests";
inline constexpr const char g_pszHigh[]       = "high";         // a text: the pay from {low} to {high}
inline constexpr const char g_pszWorkPage[]   = "workPage";     // a scenario: sTownWorkState, 0 closed
inline constexpr const char g_pszWorkRows[]   = "workRows";     // a scenario: the board shows at least so many rows
}  // namespace toms::field

namespace toms::town_job {   // the plays (job_play.h), "play" in town_work.json
inline constexpr const char g_pszChop[]  = "chop";
inline constexpr const char g_pszWater[] = "water";
inline constexpr const char g_pszFruit[] = "fruit";
inline constexpr const char g_pszMine[]  = "mine";
inline constexpr const char g_pszHunt[]  = "hunt";
inline constexpr const char g_pszDefeat[] = "defeat";   // no play: a quest's goal, so many monsters beaten in the tower
}  // namespace toms::town_job

namespace toms::quest_kind {   // the board's sections
inline constexpr const char g_pszRebuild[] = "rebuild";  // a house of the village built again (docs/gameplay/53)
inline constexpr const char g_pszBuild[]  = "build";     // the town grows
inline constexpr const char g_pszHelp[]   = "help";      // a villager's part-time job
inline constexpr const char g_pszWeapon[] = "weapon";    // a material the store builds a weapon from
}  // namespace toms::quest_kind

namespace toms::run_flag {
inline constexpr const char g_pszWorkPaid[] = "town.work_paid";   // a run variable: jobs paid since the last climb
inline constexpr const char g_pszWorkNews[] = "town.news_told";    // the first news of the ruined village was told
inline constexpr const char g_pszNewsInTest[] = "town.news_in_test"; // a test scenario that wants the news (the others are not stopped by it)
}  // namespace toms::run_flag

namespace toms::key_prefix {
inline constexpr const char g_pszWorkPass[]  = "town.work.";         // a run variable: that job done well enough so many times
inline constexpr const char g_pszQuestOn[]   = "town.quest_on.";     // a run flag: that quest was taken
inline constexpr const char g_pszQuestDone[] = "town.quest_done.";   // ... and done
inline constexpr const char g_pszQuestTold[] = "town.quest_told.";   // ... and told as news
inline constexpr const char g_pszQuestFrom[] = "town.quest_from.";   // a run variable, + quest + "." + job: the job's count when it was taken
inline constexpr const char g_pszWorkPlays[] = "town.work_plays.";   // run variables, + job + "." + level: goes played, goes over "levelScore"
inline constexpr const char g_pszWorkHigh[]  = "town.work_high.";
inline constexpr const char g_pszWorkLevel[] = "town.work_level.";   // a run variable, + job: the level chosen
inline constexpr const char g_pszWorkEvent[] = "work_";              // the board's UI events
inline constexpr const char g_pszWorkJob[]   = "work_job_";          // ... + a job's id: that job at once (a sign in the town)
}  // namespace toms::key_prefix

namespace toms::work_art {   // the pictures in atlas/work.atlas (tools/art/make_work_art.py); the last five are drawn as bars (job_view.cpp)
inline constexpr const char g_pszStump[]       = "stump";
inline constexpr const char g_pszLog[]         = "log";
inline constexpr const char g_pszLogLeft[]     = "log_left";
inline constexpr const char g_pszLogRight[]    = "log_right";
inline constexpr const char g_pszAxe[]         = "axe";
inline constexpr const char g_pszRock[]        = "rock";
inline constexpr const char g_pszRockLeft[]    = "rock_left";
inline constexpr const char g_pszRockRight[]   = "rock_right";
inline constexpr const char g_pszPickaxe[]     = "pickaxe";
inline constexpr const char g_pszCarrier[]     = "carrier";
inline constexpr const char g_pszPole[]        = "pole";
inline constexpr const char g_pszBucket[]      = "bucket";
inline constexpr const char g_pszBucketEmpty[] = "bucket_empty";
inline constexpr const char g_pszApple[]       = "apple";
inline constexpr const char g_pszGoldenApple[] = "golden";
inline constexpr const char g_pszRottenApple[] = "rotten";
inline constexpr const char g_pszBasket[]      = "basket";
inline constexpr const char g_pszBasketFront[] = "basket_front"; // over what lies in it
inline constexpr const char g_pszKeg[]         = "keg";
inline constexpr const char g_pszRabbit[]      = "rabbit";
inline constexpr const char g_pszPheasant[]    = "pheasant";
inline constexpr const char g_pszDeer[]        = "deer";
inline constexpr const char g_pszFox[]         = "fox";
inline constexpr const char g_pszBoar[]        = "boar";
inline constexpr const char g_pszWolf[]        = "wolf";
inline constexpr const char g_pszBow[]         = "bow";
inline constexpr const char g_pszShaft[]       = "shaft";        // an arrow for the bow
inline constexpr const char g_pszArrow[]       = "arrow";        // the wind's
inline constexpr const char g_pszRing[]        = "ring";         // the place to tap
inline constexpr const char g_pszSparkle[]     = "star";
inline constexpr const char g_pszShadow[]      = "shadow";
inline constexpr const char g_pszGlow[]        = "glow";         // light, added
inline constexpr const char g_pszBar[]         = "bar";          // a rounded bar, its middle stretched
inline constexpr const char g_pszShade[]       = "shade";        // dark at one edge, for the words over it
inline constexpr const char g_pszTrack[]       = "track";        // a bar, its good part, the middle of it, the mark over it
inline constexpr const char g_pszGood[]        = "good";
inline constexpr const char g_pszPerfect[]     = "perfect";
inline constexpr const char g_pszMark[]        = "mark";
inline constexpr const char g_pszHot[]         = "hot";          // how near a rock is to blowing up
}  // namespace toms::work_art

namespace toms::work_fx {   // fx/town_work.particle (tools/art/make_work_fx.py)
inline constexpr const char g_pszTap[]         = "tap";
inline constexpr const char g_pszChopGood[]    = "chop_good";
inline constexpr const char g_pszChopPerfect[] = "chop_perfect";
inline constexpr const char g_pszChopMiss[]    = "chop_miss";
inline constexpr const char g_pszLogIn[]       = "log_in";
inline constexpr const char g_pszLand[]        = "land";
inline constexpr const char g_pszStep[]        = "step";
inline constexpr const char g_pszPushL[]       = "push_l";
inline constexpr const char g_pszPushR[]       = "push_r";
inline constexpr const char g_pszSpillL[]      = "spill_l";
inline constexpr const char g_pszSpillR[]      = "spill_r";
inline constexpr const char g_pszSplash[]      = "splash";
inline constexpr const char g_pszGustL[]       = "gust_l";
inline constexpr const char g_pszGustR[]       = "gust_r";
inline constexpr const char g_pszFall[]        = "fall";
inline constexpr const char g_pszTrail[]       = "trail";
inline constexpr const char g_pszCatch[]       = "catch";
inline constexpr const char g_pszGoldenCatch[] = "golden_catch";
inline constexpr const char g_pszRottenCatch[] = "rotten_catch";
inline constexpr const char g_pszGround[]      = "ground";
inline constexpr const char g_pszHit[]         = "hit";
inline constexpr const char g_pszSteam[]       = "steam";
inline constexpr const char g_pszBoom[]        = "boom";
inline constexpr const char g_pszBlast[]       = "blast";
inline constexpr const char g_pszRustle[]      = "rustle";
inline constexpr const char g_pszFinish[]      = "finish";
inline constexpr const char g_pszAir[]         = "air_";         // + the job's play: what always floats in its place
}  // namespace toms::work_fx

namespace toms::work_card {   // a row's picture (.pic.<name>): a job's play, a quest's kind, or this
inline constexpr const char g_pszTower[] = "tower";
}  // namespace toms::work_card

namespace toms::scenario_act {
inline constexpr const char g_pszJobLevel[]  = "jobLevel";       // the job played now, again at this level, open or not
inline constexpr const char g_pszFinishJob[] = "finishJob";      // the job played now is over with this score
}  // namespace toms::scenario_act

namespace toms::work_state {   // a row's look in work.rcss
inline constexpr const char g_pszOpen[]   = "open";
inline constexpr const char g_pszTaken[]  = "taken";
inline constexpr const char g_pszReady[]  = "ready";
inline constexpr const char g_pszDone[]   = "done";
inline constexpr const char g_pszLocked[] = "locked";
inline constexpr const char g_pszPlain[]  = "plain";             // a tower's: only to read
}  // namespace toms::work_state

namespace toms::ui {   // work.rml: work.* (sUiWork) and its events
inline constexpr const char g_pszWork[]       = "work";
inline constexpr const char g_pszWorkOpen[]   = "work_open";     // the board, on this tab
inline constexpr const char g_pszWorkTab[]    = "work_tab";
inline constexpr const char g_pszWorkRow[]    = "work_row";
inline constexpr const char g_pszWorkHover[]  = "work_hover";
inline constexpr const char g_pszWorkClose[]  = "work_close";
inline constexpr const char g_pszWorkQuit[]   = "work_quit";     // the job given up, or its result closed: the board again
inline constexpr const char g_pszWorkAgain[]  = "work_again";
inline constexpr const char g_pszWorkLevelPick[] = "work_level";    // arg: the row * 10 + the level, from 1
inline constexpr const char g_pszWorkNext[]   = "work_next";     // the result: the next level at once
inline constexpr const char g_pszWorkDebug[]  = "work_debug";    // a developer's run: everything on the board open, or as it was
inline constexpr const char g_pszDebugText[]  = "debug_text";
inline constexpr const char g_pszDebugOn[]    = "debug_on";
inline constexpr const char g_pszWorkTryLevel[] = "work_try_level";   // a developer's run, a job or its result: that job at once at this level, open or not
inline constexpr const char g_pszDebugLevels[] = "debug_levels";
inline constexpr const char g_pszWorkRowSelected[] = ".wrow.selected";
inline constexpr const char g_pszNoteLine[]   = "note_line";
inline constexpr const char g_pszCloseText[]  = "close_text";
inline constexpr const char g_pszPic[]        = "pic";
inline constexpr const char g_pszWorkLook[]   = "look";
inline constexpr const char g_pszGoal[]       = "goal";
inline constexpr const char g_pszReward[]     = "reward";
inline constexpr const char g_pszButton[]     = "button";
inline constexpr const char g_pszPlace[]      = "place";
inline constexpr const char g_pszHowText[]    = "how_text";
inline constexpr const char g_pszShout[]      = "shout";
inline constexpr const char g_pszShoutGood[]  = "shout_good";
inline constexpr const char g_pszShoutSize[]  = "shout_size";
inline constexpr const char g_pszResultTitle[] = "result_title";
inline constexpr const char g_pszResultScore[] = "result_score";
inline constexpr const char g_pszResultLines[] = "result_lines";
inline constexpr const char g_pszAgainText[]  = "again_text";
inline constexpr const char g_pszBackText[]   = "back_text";
inline constexpr const char g_pszNextText[]   = "next_text";
}  // namespace toms::ui
