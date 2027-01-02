// job_play.h -- the little games of the town's jobs (docs/gameplay/50_TOWN_WORK.md §2): chop wood (in time), dig ore (tapped fast, but not
// too long: job_play_mine.h), carry water (keep the pole level in the wind), shoot animals (the bow drawn, aimed ahead of them, let go: job_play_hunt.h), pick fruit (the basket under what falls; harder: the branch shaken in time, job_moment.h). Each is made for one go with its rules
// (town_work.json "rules"), told what the player does, and says how it stands: a score 0..100 and the pictures to draw.
// No game, no window: town_work_test.cpp plays them.
#pragma once

#include "json_fwd.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace toms {

// What just happened and where on the field: the game plays its sound and shows its word (town_work.cpp), the view its effect
// and shake (job_view.cpp). The first row is a verdict or a word, the rest only what moves.
enum class eJobCue { Good, Perfect, Miss, Get, Golden, Bad, Drop,
                     Swing, LogIn, Land,              // chop: the axe starts down, a log stands, its halves lie
                     Step, Push, Gust, Spill, Splash, // water: a foot, the player's push, the wind's, water over the rim, on the ground
                     Fall, Trail, Ground, Run,        // fruit: one lets go, a golden one on its way, one on the ground, the basket runs
                     Shake, Slip, Charge,             // the branch shaken, or not; held, to let go in time
                     Hit, Hot, Boom, Keg, Blast,      // mine: a tap on the marked place; too hot; it blew up; a powder keg stands there, and is lit
                     Rustle, Shoot, Stray, Flee,      // hunt: a bush, an arrow off, into the ground; the animal is gone
                     Tap, Finish };                   // the player's finger; the job is done, well enough

struct sJobCue { eJobCue m_eKind = eJobCue::Tap; float m_fX = 0.0f, m_fY = 0.0f; int m_iWay = 0; };   // way: -1 left, 1 right

struct sJobSprite {               // a picture of work.atlas or a bar's part (work_art) by its middle, on the field
    const char* m_pszArt = "";
    float m_fX = 0.0f, m_fY = 0.0f, m_fW = 0.0f, m_fH = 0.0f, m_fTurn = 0.0f, m_fAlpha = 1.0f;   // turn: degrees
};

struct sJobScene {                // what the view draws: a job played, or what is behind the board and a result
    std::string m_strPlay;        // whose place
    bool m_bPlaying = false;
    float m_fLeft = 0.0f, m_fNear = 0.0f;
    std::vector<sJobSprite> m_vSprites;
};

class cJobPlay {
public:
    static constexpr float m_fFieldW = 700.0f, m_fFieldH = 420.0f;   // the field in design pixels; a phone held tall is 768 wide

    static std::unique_ptr<cJobPlay> f_Make(const std::string& l_strPlay, const nlohmann::json& l_jRules, uint32_t l_uSeed);   // null: no such play
    virtual ~cJobPlay() = default;

    virtual void f_Press() {}                       // a tap anywhere, Enter, Space
    virtual void f_Tap(float l_fX, float l_fY) { (void)l_fX; (void)l_fY; f_Press(); }   // a finger or the mouse, where
    virtual void f_Release() {}                     // ... let go
    void f_Steer(int l_iWay) { m_iSteer = l_iWay; } // the arrows held: -1, 0, 1
    void f_Lean(float l_fLean) { m_fLean = l_fLean; }   // the phone tilted (tilt_sense.h): -1 left .. 1 right, 0 level
    virtual void f_Finger(bool l_bDown, float l_fX, float l_fY) { (void)l_bDown; (void)l_fX; (void)l_fY; }   // a finger on the field held there
    void f_Update(int l_iDtMs);

    virtual bool f_Over() const = 0;
    virtual int f_Score() const = 0;                // 0..100 (so far)
    virtual float f_Left() const = 0;               // of its time, or of this log's: 1..0
    virtual std::string f_Count() const = 0;        // "3/8", "85%", "12"
    virtual float f_Near() const { return 0.0f; }   // how far into its place he has walked: 0..1
    virtual void f_Draw(std::vector<sJobSprite>& l_vOut) const = 0;   // from the back to the front
    std::vector<sJobCue> f_TakeCues() { std::vector<sJobCue> l_v; l_v.swap(m_vCues); return l_v; }

protected:
    virtual void f_Step(float l_fDt) = 0;           // seconds, never more than a sixtieth
    void f_Cue(eJobCue l_eC, float l_fX, float l_fY, int l_iWay = 0) { m_vCues.push_back({l_eC, l_fX, l_fY, l_iWay}); }
    int m_iSteer = 0;
    float m_fLean = 0.0f;

private:
    std::vector<sJobCue> m_vCues;
};

}  // namespace toms
