// play_names.h -- the names of the hint bar, the twin daggers' play (docs/gameplay/54_TWIN_DAGGERS.md). Small headers by area: docs/project/17.
#pragma once

namespace toms::field {   // data/weapon_play.json (with field_keys.h's)
inline constexpr const char g_pszAtkScale[]    = "atkScale";      // a weapon: times the hero's whole ATK while he holds it
inline constexpr const char g_pszHintBar[]     = "hintBar";       // a weapon: its bar's timing: leadMs, stepMs, windowMs, perfectMs, tapShare
inline constexpr const char g_pszLeadMs[]      = "leadMs";
inline constexpr const char g_pszWindowMs[]    = "windowMs";
inline constexpr const char g_pszPerfectMs[]   = "perfectMs";
inline constexpr const char g_pszTapShare[]    = "tapShare";
inline constexpr const char g_pszAnswerShare[] = "answerShare";   // a weapon: the share of a whole attack its answers deal; the closing blow deals the rest
inline constexpr const char g_pszQuicken[]     = "quicken";       // a weapon's track, or its hintBar: each step takes this many times the one before (1: evenly)
inline constexpr const char g_pszMinStepMs[]   = "minStepMs";     // ...hintBar: but never less than this
inline constexpr const char g_pszCueQuicken[]    = "cueQuicken";      // battle.json "plays": the sword's cues, the same way
inline constexpr const char g_pszCueMinInputMs[] = "cueMinInputMs";   // ...their window never shorter than this
inline constexpr const char g_pszCircleQuicken[] = "circleQuicken";   // ...the staff's circles: each has its own time, this many times the one before
inline constexpr const char g_pszComboDamage[] = "comboDamage";   // a weapon: each answer in a row is worth this much more than the first
}  // namespace toms::field

namespace toms::ui {   // battle.rcss .tp
inline constexpr const char g_pszTapDot[]    = "tap";      // a hint with no direction: just a click (with an "arrow ..." class: its state)
inline constexpr const char g_pszHintLine[]  = "hintline";
inline constexpr const char g_pszHintCombo[] = "hintcombo";
inline constexpr const char g_pszHintMark[]  = "hintmark";
}  // namespace toms::ui
