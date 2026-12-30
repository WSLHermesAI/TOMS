// job_play.cpp -- see job_play.h.
#include "job_play.h"

#include "field_keys.h"
#include "cinema_names.h"
#include "work_names.h"

#include <glm/glm.hpp>
#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <random>

namespace toms {
namespace {

constexpr float g_fPi = 3.14159265f;

float f_Pair(const nlohmann::json& l_jRules, const char* l_pszKey, size_t l_nAt, float l_fElse) {
    const auto l_it = l_jRules.find(l_pszKey);
    return l_it != l_jRules.end() && l_it->is_array() && l_it->size() > l_nAt ? (*l_it)[l_nAt].get<float>() : l_fElse;
}

// ---- chop wood: a mark goes to and fro over a bar; a tap while it is over the green part splits the log ----
class cChopPlay final : public cJobPlay {
public:
    cChopPlay(const nlohmann::json& l_jR, uint32_t l_uSeed) : m_oRng(l_uSeed) {
        m_iLogs = std::max(1, l_jR.value(field::g_pszLogs, 8));
        m_fGood0 = f_Pair(l_jR, field::g_pszGood, 0, 0.26f);
        m_fGood1 = f_Pair(l_jR, field::g_pszGood, 1, 0.14f);
        m_fPerfect = l_jR.value(field::g_pszPerfect, 0.34f);
        m_fSwing0 = f_Pair(l_jR, field::g_pszSwingMs, 0, 1900.0f) / 1000.0f;
        m_fSwing1 = f_Pair(l_jR, field::g_pszSwingMs, 1, 1200.0f) / 1000.0f;
        m_fLimit = l_jR.value(field::g_pszLimitMs, 5000) / 1000.0f;
        f_Next();
        m_bLogIn = true;   // (the first one stands already)
    }
    void f_Press() override {
        if (f_Over() || m_fStruck >= 0.0f) return;
        const float l_fOff = std::fabs(f_Mark() - m_fAt);
        const bool l_bGood = l_fOff <= m_fHalf, l_bPerfect = l_fOff <= m_fHalf * m_fPerfect;
        f_Strike(l_bPerfect ? 100 : l_bGood ? 70 : 0, l_bPerfect ? eJobCue::Perfect : l_bGood ? eJobCue::Good : eJobCue::Miss);
    }
    bool f_Over() const override { return m_iDone >= m_iLogs; }
    int f_Score() const override { return m_iPoints / m_iLogs; }
    float f_Left() const override { return f_Over() ? 0.0f : std::clamp(1.0f - m_fTime / m_fLimit, 0.0f, 1.0f); }
    std::string f_Count() const override { return std::to_string(std::min(m_iDone + 1, m_iLogs)) + "/" + std::to_string(m_iLogs); }

    void f_Draw(std::vector<sJobSprite>& l_vOut) const override {
        l_vOut.push_back({work_art::g_pszShadow, m_fX, m_fTop + 116.0f, 330.0f, 46.0f, 0.0f, 0.75f});
        l_vOut.push_back({work_art::g_pszStump, m_fX, m_fTop + 59.0f, 220.0f, 138.0f});
        const float l_fHit = m_fStruck - m_fImpactS;   // seconds since the axe was down
        if (m_fHalves >= 0.0f) {   // the last log's halves fly apart, lie, and fade once the next one stands
            const float l_fT = std::min(1.0f, m_fHalves / m_fFlyS), l_fAlpha = std::clamp(1.0f - (m_fHalves - 0.75f) / 0.35f, 0.0f, 1.0f);
            for (const float l_fSide : {-1.0f, 1.0f}) {
                const float l_fHx = m_fX + l_fSide * (20.0f + l_fT * 140.0f);
                l_vOut.push_back({work_art::g_pszShadow, l_fHx, m_fTop + 100.0f, 60.0f + 90.0f * l_fT, 26.0f, 0.0f, 0.6f * l_fT * l_fAlpha});
                l_vOut.push_back({l_fSide < 0 ? work_art::g_pszLogLeft : work_art::g_pszLogRight, l_fHx, m_fTop - 60.0f - std::sin(l_fT * g_fPi) * 58.0f + l_fT * l_fT * 128.0f, 56.0f, 134.0f, l_fSide * l_fT * 88.0f, l_fAlpha});
            }
        }
        if (!f_Over() && !(m_iLast > 0 && l_fHit >= 0.0f)) {   // the log: it drops onto the stump; a blow beside it makes it shake
            const float l_fIn = std::min(1.0f, m_fTime / m_fLogInS), l_fShake = m_iLast == 0 && l_fHit > 0.0f ? std::sin(l_fHit * 55.0f) * 6.0f * std::exp(-l_fHit * 7.0f) : 0.0f;
            l_vOut.push_back({work_art::g_pszLog, m_fX + l_fShake, m_fTop - 60.0f - (m_bLogIn ? 0.0f : (1.0f - l_fIn * l_fIn) * 120.0f), 101.0f, 136.0f, l_fShake * 0.7f, m_bLogIn ? 1.0f : 0.3f + 0.7f * l_fIn});
        }
        const float l_fNow = f_Down(m_fStruck);
        if (m_fStruck >= 0.0f && m_fStruck < m_fImpactS + 0.07f)   // where the axe just was: it is too fast to see
            for (int l_iK = 4; l_iK >= 1; l_iK--) if (const float l_fWas = f_Down(std::min(m_fStruck, m_fImpactS) - 0.013f * (float)l_iK); std::fabs(l_fNow - l_fWas) > 0.04f) f_Axe(l_vOut, l_fWas, 0.42f / (float)l_iK);
        f_Axe(l_vOut, l_fNow, 1.0f);
        l_vOut.push_back({work_art::g_pszTrack, m_fX, m_fBarY, m_fBarW + 12.0f, 32.0f});
        l_vOut.push_back({work_art::g_pszGood, m_fX + (m_fAt - 0.5f) * m_fBarW, m_fBarY, m_fHalf * 2.0f * m_fBarW, 24.0f});
        l_vOut.push_back({work_art::g_pszPerfect, m_fX + (m_fAt - 0.5f) * m_fBarW, m_fBarY, m_fHalf * 2.0f * m_fPerfect * m_fBarW, 24.0f, 0.0f, 0.82f + 0.18f * std::sin(m_fClock * 9.0f)});
        l_vOut.push_back({work_art::g_pszMark, m_fX + (f_Mark() - 0.5f) * m_fBarW, m_fBarY, 9.0f, 46.0f});
    }

protected:
    void f_Step(float l_fDt) override {
        m_fClock += l_fDt;
        if (m_fHalves >= 0.0f) {
            const bool l_bFlew = m_fHalves < m_fFlyS;
            m_fHalves += l_fDt;
            if (l_bFlew && m_fHalves >= m_fFlyS) for (const float l_fSide : {-1.0f, 1.0f}) f_Cue(eJobCue::Land, m_fX + l_fSide * 160.0f, m_fTop + 100.0f, (int)l_fSide);
            if (m_fHalves > 1.2f) m_fHalves = -1.0f;
        }
        if (f_Over()) return;
        if (m_fStruck >= 0.0f) {
            const bool l_bAbove = m_fStruck < m_fImpactS;
            m_fStruck += l_fDt;
            if (l_bAbove && m_fStruck >= m_fImpactS) {   // down: what it hit
                if (m_iLast > 0) m_fHalves = 0.0f;
                f_Cue(m_eVerdict, m_iLast > 0 ? m_fX + 6.0f : m_fX + 82.0f, m_iLast > 0 ? m_fTop - 112.0f : m_fTop - 2.0f);
            }
            if (m_fStruck < m_fStrikeS) return;
            m_iDone++;
            if (!f_Over()) f_Next();
            return;
        }
        m_fTime += l_fDt;
        m_fPhase += l_fDt / m_fSwing;
        if (!m_bLogIn && m_fTime >= m_fLogInS) { m_bLogIn = true; f_Cue(eJobCue::LogIn, m_fX, m_fTop + 4.0f); }
        if (m_fTime >= m_fLimit) f_Strike(0, eJobCue::Miss);
    }

private:
    static constexpr float m_fStrikeS = 0.62f, m_fImpactS = 0.17f, m_fFlyS = 0.36f, m_fLogInS = 0.2f;   // seconds: a blow, down to the log, its halves on their way, the next log's
    static constexpr float m_fX = 350.0f, m_fTop = 290.0f, m_fBarW = 560.0f, m_fBarY = 72.0f;            // the stump's top, where the log stands; the bar
    // how far down the axe is, so long after the tap: a little back first, then faster and faster; it stays a moment, then goes up again
    static float f_Down(float l_fSince) {
        if (l_fSince <= 0.0f) return 0.0f;
        if (l_fSince < m_fImpactS) { const float l_fU = l_fSince / m_fImpactS; return l_fU * l_fU * l_fU - 0.22f * std::sin(l_fU * g_fPi) * (1.0f - l_fU); }
        const float l_fU = std::clamp((l_fSince - m_fImpactS - 0.12f) / (m_fStrikeS - m_fImpactS - 0.12f), 0.0f, 1.0f);
        return 1.0f - l_fU * l_fU * (3.0f - 2.0f * l_fU);
    }
    void f_Axe(std::vector<sJobSprite>& l_vOut, float l_fDown, float l_fAlpha) const {   // it turns round its handle's end; a miss comes down beside the log
        constexpr float l_fLong = 200.0f;
        const float l_fMiss = m_iLast == 0 ? std::max(0.0f, l_fDown) : 0.0f;
        const float l_fPx = m_fX + 218.0f - 22.0f * l_fDown + 56.0f * l_fMiss, l_fPy = m_fTop - 26.0f - 18.0f * l_fDown + 74.0f * l_fMiss;
        const float l_fTurn = 30.0f + std::sin(m_fClock * 2.4f) * 1.6f - l_fDown * 98.0f, l_fA = l_fTurn * g_fPi / 180.0f;
        l_vOut.push_back({work_art::g_pszAxe, l_fPx + std::sin(l_fA) * l_fLong * 0.5f, l_fPy - std::cos(l_fA) * l_fLong * 0.5f, l_fLong * 0.34f, l_fLong, l_fTurn, l_fAlpha});
    }
    float f_Mark() const { return 0.5f - 0.5f * std::cos(m_fPhase * 2.0f * g_fPi); }
    void f_Next() {
        const float l_fT = m_iLogs > 1 ? (float)m_iDone / (float)(m_iLogs - 1) : 0.0f;
        m_fHalf = (m_fGood0 + (m_fGood1 - m_fGood0) * l_fT) * 0.5f;
        m_fSwing = m_fSwing0 + (m_fSwing1 - m_fSwing0) * l_fT;
        m_fAt = std::uniform_real_distribution<float>(0.22f, 0.78f)(m_oRng);
        m_fPhase = m_fTime = 0.0f;
        m_fStruck = -1.0f;
        m_iLast = -1;
        m_bLogIn = false;
    }
    void f_Strike(int l_iPoints, eJobCue l_eC) { m_iPoints += l_iPoints; m_iLast = l_iPoints; m_eVerdict = l_eC; m_fStruck = 0.0f; f_Cue(eJobCue::Swing, m_fX + 196.0f, m_fTop - 60.0f); }

    std::mt19937 m_oRng;
    int m_iLogs = 8, m_iDone = 0, m_iPoints = 0, m_iLast = -1;   // last: this log's points once struck
    float m_fGood0, m_fGood1, m_fPerfect, m_fSwing0, m_fSwing1, m_fLimit;
    float m_fHalf = 0.1f, m_fSwing = 1.0f, m_fAt = 0.5f, m_fPhase = 0.0f, m_fTime = 0.0f, m_fStruck = -1.0f, m_fHalves = -1.0f, m_fClock = 0.0f;   // struck, halves: seconds since, or -1
    eJobCue m_eVerdict = eJobCue::Miss;
    bool m_bLogIn = false;
};

// ---- carry water: the pole tips by itself, faster the more it leans; the arrows or a finger's side hold it level ----
class cWaterPlay final : public cJobPlay {
public:
    cWaterPlay(const nlohmann::json& l_jR, uint32_t l_uSeed) : m_oRng(l_uSeed) {
        m_fSeconds = std::max(1.0f, l_jR.value(field::g_pszSeconds, 15.0f));
        m_fLean = l_jR.value(field::g_pszLean, 2.4f);
        m_fPush = l_jR.value(field::g_pszPush, 1.5f);
        m_fPull = l_jR.value(field::g_pszSteer, 4.2f);
        m_fSafe = l_jR.value(field::g_pszSafe, 0.34f);
        m_fSpill = l_jR.value(field::g_pszSpill, 0.3f);
    }
    void f_Finger(bool l_bDown, float l_fX) override { m_iFinger = !l_bDown ? 0 : l_fX < m_fFieldW * 0.5f ? -1 : 1; }
    bool f_Over() const override { return m_fTime >= m_fSeconds || m_fWater <= 0.0f; }
    int f_Score() const override { return (int)std::lround(m_fWater * 100.0f); }
    float f_Left() const override { return std::clamp(1.0f - m_fTime / m_fSeconds, 0.0f, 1.0f); }
    std::string f_Count() const override { return std::to_string(f_Score()) + "%"; }
    float f_Near() const override { return std::min(1.0f, m_fTime / m_fSeconds); }

    void f_Draw(std::vector<sJobSprite>& l_vOut) const override {   // seen from behind, he walks into the picture (f_Near)
        if (const int l_iWay = f_Way()) l_vOut.push_back({work_art::g_pszGlow, l_iWay < 0 ? -50.0f : 750.0f, 210.0f, 460.0f, 900.0f, 0.0f, 0.3f});   // the side he leans to
        const float l_fTurn = m_fTilt * 26.0f, l_fX = f_X(), l_fBob = f_Bob();
        l_vOut.push_back({work_art::g_pszShadow, l_fX, 412.0f, 210.0f - l_fBob * 5.0f, 34.0f, 0.0f, 0.8f});
        l_vOut.push_back({work_art::g_pszCarrier, l_fX, 272.0f - l_fBob, 281.0f, 290.0f, m_fTilt * 4.0f + std::sin(m_fTime * 7.0f) * 0.8f});
        for (const float l_fSide : {-1.0f, 1.0f}) {
            const glm::vec2 l_v2End = f_End(l_fSide);
            const float l_fA = m_fSway * g_fPi / 180.0f;
            l_vOut.push_back({work_art::g_pszShadow, l_v2End.x, 408.0f, 104.0f, 22.0f, 0.0f, std::clamp(0.45f + l_fSide * m_fTilt * 0.4f, 0.1f, 0.85f)});
            l_vOut.push_back({m_fWater > 0.05f ? work_art::g_pszBucket : work_art::g_pszBucketEmpty, l_v2End.x - std::sin(l_fA) * 58.0f, l_v2End.y + std::cos(l_fA) * 58.0f, 88.0f, 124.0f, m_fSway});
        }
        l_vOut.push_back({work_art::g_pszPole, l_fX, f_Shoulder(), 390.0f, 10.0f, l_fTurn});
        l_vOut.push_back({work_art::g_pszTrack, 350.0f, m_fBarY, 372.0f, 30.0f});   // how it leans
        l_vOut.push_back({work_art::g_pszGood, 350.0f, m_fBarY, 360.0f * m_fSafe, 22.0f});
        l_vOut.push_back({work_art::g_pszMark, 350.0f + m_fTilt * 176.0f, m_fBarY, 9.0f, 44.0f});
    }

protected:
    void f_Step(float l_fDt) override {
        if (f_Over()) return;
        m_fTime += l_fDt;
        if ((m_fBumpIn -= l_fDt) <= 0.0f) {   // a stone in the way, a breath of wind
            m_fBump = std::uniform_real_distribution<float>(0.45f, 1.0f)(m_oRng) * (m_oRng() & 1u ? m_fPush : -m_fPush);
            m_fBumpIn = std::uniform_real_distribution<float>(0.7f, 1.3f)(m_oRng);
            f_Cue(eJobCue::Gust, 350.0f, 0.0f, m_fBump < 0.0f ? -1 : 1);
        }
        const int l_iWay = f_Way();
        if (l_iWay != 0 && l_iWay != m_iWasWay) { const glm::vec2 l_v2End = f_End((float)l_iWay); f_Cue(eJobCue::Push, l_v2End.x, l_v2End.y, l_iWay); }
        m_iWasWay = l_iWay;
        m_fSpeed += (m_fTilt * m_fLean + m_fBump + (float)l_iWay * m_fPull) * l_fDt;
        m_fSpeed *= std::exp(-2.2f * l_fDt);
        m_fTilt += m_fSpeed * l_fDt;
        if (std::fabs(m_fTilt) >= 1.0f) { m_fTilt = m_fTilt < 0 ? -1.0f : 1.0f; m_fSpeed = 0.0f; }
        m_fSwaySpeed += (-70.0f * m_fSway - 3.2f * m_fSwaySpeed + m_fSpeed * 1500.0f + std::sin(m_fTime * 7.0f) * 160.0f) * l_fDt;   // the buckets hang: they lag behind and swing on
        m_fSway = std::clamp(m_fSway + m_fSwaySpeed * l_fDt, -30.0f, 30.0f);
        if (const int l_iSteps = (int)(m_fTime * 7.0f / g_fPi); l_iSteps != m_iSteps) { m_iSteps = l_iSteps; f_Cue(eJobCue::Step, f_X() + (l_iSteps & 1 ? 26.0f : -26.0f), 410.0f, l_iSteps & 1 ? 1 : -1); }
        const bool l_bWas = m_bSpilt;
        m_bSpilt = f_Spills();
        if (m_bSpilt) {
            const int l_iSide = m_fTilt < 0.0f ? -1 : 1;
            const glm::vec2 l_v2End = f_End((float)l_iSide);
            if (!l_bWas) { f_Cue(eJobCue::Drop, l_v2End.x, l_v2End.y, l_iSide); m_fSpillIn = 0.0f; }
            if ((m_fSpillIn -= l_fDt) <= 0.0f) {
                m_fSpillIn = 0.075f;
                f_Cue(eJobCue::Spill, l_v2End.x + (float)l_iSide * 34.0f, l_v2End.y + 52.0f, l_iSide);
                f_Cue(eJobCue::Splash, l_v2End.x + (float)l_iSide * std::uniform_real_distribution<float>(40.0f, 96.0f)(m_oFxRng), 408.0f, l_iSide);
            }
        }
        if (m_bSpilt) m_fWater = std::max(0.0f, m_fWater - m_fSpill * (std::fabs(m_fTilt) - m_fSafe) / (1.0f - m_fSafe) * l_fDt);
    }

private:
    static constexpr float m_fBarY = 72.0f;
    bool f_Spills() const { return std::fabs(m_fTilt) > m_fSafe && m_fWater > 0.0f; }
    int f_Way() const { return m_iFinger ? m_iFinger : m_iSteer; }
    float f_X() const { return 350.0f + std::sin(m_fTime * 3.5f) * 6.0f; }
    float f_Bob() const { return std::fabs(std::sin(m_fTime * 7.0f)) * 5.0f; }
    float f_Shoulder() const { return 176.0f - f_Bob(); }
    glm::vec2 f_End(float l_fSide) const { const float l_fA = m_fTilt * 26.0f * g_fPi / 180.0f; return {f_X() + l_fSide * 176.0f * std::cos(l_fA), f_Shoulder() + l_fSide * 176.0f * std::sin(l_fA)}; }   // the pole's
    std::mt19937 m_oRng, m_oFxRng{7};
    float m_fSeconds, m_fLean, m_fPush, m_fPull, m_fSafe, m_fSpill;
    float m_fTime = 0.0f, m_fTilt = 0.0f, m_fSpeed = 0.0f, m_fBump = 0.0f, m_fBumpIn = 0.8f, m_fWater = 1.0f;
    float m_fSway = 0.0f, m_fSwaySpeed = 0.0f, m_fSpillIn = 0.0f;   // the buckets', degrees
    int m_iFinger = 0, m_iWasWay = 0, m_iSteps = 0;
    bool m_bSpilt = false;
};

// ---- pick fruit: the basket goes under what falls; a golden one counts three, a rotten one spoils one ----
class cFruitPlay final : public cJobPlay {
public:
    cFruitPlay(const nlohmann::json& l_jR, uint32_t l_uSeed) : m_oRng(l_uSeed) {
        const float l_fEvery = std::max(100, l_jR.value(field::g_pszEveryMs, 780)) / 1000.0f;
        m_fFall = std::max(300, l_jR.value(field::g_pszFallMs, 1700)) / 1000.0f;
        m_fSeconds = std::max(1.0f, l_jR.value(field::g_pszSeconds, 16.0f));
        const float l_fGolden = l_jR.value(field::g_pszGolden, 0.12f), l_fRotten = l_jR.value(field::g_pszRotten, 0.22f);
        std::uniform_real_distribution<float> l_oOne(0.0f, 1.0f);
        float l_fX = 350.0f;
        for (float l_fAt = 0.5f; l_fAt + m_fFall < m_fSeconds; l_fAt += l_fEvery) {   // all of them known at the start: the best score too
            sFruit l_oF;
            l_oF.m_fFrom = l_fAt;
            const float l_fStep = (140.0f + l_oOne(m_oRng) * 170.0f) * (l_oOne(m_oRng) < 0.5f ? -1.0f : 1.0f);   // never too far to run to, never where the last one fell
            l_fX += l_fX + l_fStep < 60.0f || l_fX + l_fStep > m_fFieldW - 60.0f ? -l_fStep : l_fStep;
            l_oF.m_fX = l_fX;
            const float l_fKind = l_oOne(m_oRng);
            l_oF.m_iWorth = l_fKind < l_fGolden ? 3 : l_fKind < l_fGolden + l_fRotten ? -1 : 1;
            m_iMost += std::max(0, l_oF.m_iWorth);
            m_vFruits.push_back(l_oF);
        }
    }
    void f_Finger(bool l_bDown, float l_fX) override { m_bFinger = l_bDown; m_fWant = l_fX; }
    bool f_Over() const override { return m_fTime >= m_fSeconds; }
    int f_Score() const override { return m_iMost > 0 ? std::clamp(m_iGot * 100 / m_iMost, 0, 100) : 0; }
    float f_Left() const override { return std::clamp(1.0f - m_fTime / m_fSeconds, 0.0f, 1.0f); }
    std::string f_Count() const override { return std::to_string(std::max(0, m_iGot)); }

    void f_Draw(std::vector<sJobSprite>& l_vOut) const override {
        for (const sFruit& l_oF : m_vFruits) {
            const float l_fT = f_T(l_oF);
            if (l_oF.m_bGone || l_fT < -0.35f || l_fT > m_fGroundT + m_fLieS / m_fFall) continue;
            const float l_fDown = std::max(0.0f, l_fT);   // it shakes on its branch before it falls
            float l_fX = l_oF.m_fX + (l_fT < 0.0f ? std::sin(m_fTime * 42.0f) * 3.0f : 0.0f), l_fY = f_Y(l_fDown), l_fAlpha = 1.0f, l_fTurn = l_fDown * 60.0f;
            if (l_fT >= m_fGroundT) {   // nobody caught it: it bounces, rolls on and is gone
                const float l_fS = (l_fT - m_fGroundT) * m_fFall, l_fWay = l_oF.m_fX < 350.0f ? 1.0f : -1.0f;
                l_fY = m_fGroundY - (l_fS < 0.28f ? std::sin(l_fS / 0.28f * g_fPi) * 24.0f : l_fS < 0.44f ? std::sin((l_fS - 0.28f) / 0.16f * g_fPi) * 8.0f : 0.0f);
                l_fX += l_fWay * l_fS * 46.0f;
                l_fTurn += l_fWay * l_fS * 190.0f;
                l_fAlpha = std::clamp((m_fLieS - l_fS) / 0.3f, 0.0f, 1.0f);
            }
            if (l_fT > 0.0f) l_vOut.push_back({work_art::g_pszShadow, l_fX, m_fGroundY + 22.0f, 26.0f + 44.0f * std::min(1.0f, l_fDown), 16.0f, 0.0f, (0.2f + 0.6f * std::min(1.0f, l_fDown)) * l_fAlpha});
            if (l_oF.m_iWorth > 1) l_vOut.push_back({work_art::g_pszGlow, l_fX, l_fY + 4.0f, 120.0f, 120.0f, 0.0f, (0.75f + 0.25f * std::sin(m_fTime * 12.0f)) * l_fAlpha});
            l_vOut.push_back(f_Picture(l_oF.m_iWorth, l_fX, l_fY, 1.0f, l_fTurn, l_fAlpha));
        }
        // the basket: what lies in it between its back and its front; it leans as it runs and gives under what falls in
        const float l_fGive = m_fCaught < 0.3f ? std::sin(m_fCaught / 0.3f * g_fPi) * std::exp(-m_fCaught * 4.0f) : 0.0f, l_fLean = std::clamp(m_fRunning / m_fRun, -1.0f, 1.0f) * 5.0f;
        const float l_fW = 150.0f * (1.0f + 0.07f * l_fGive), l_fH = 121.0f * (1.0f - 0.12f * l_fGive), l_fY = 416.0f - l_fH * 0.5f;
        l_vOut.push_back({work_art::g_pszShadow, m_fBasket, 411.0f, 190.0f, 28.0f, 0.0f, 0.8f});
        l_vOut.push_back({work_art::g_pszBasket, m_fBasket, l_fY, l_fW, l_fH, l_fLean});
        for (size_t l_nI = 0; l_nI < m_vInside.size(); l_nI++) {
            const float l_fRow = (float)(l_nI / 4), l_fAt = (float)(l_nI % 4) - 1.5f + (l_nI / 4 % 2 ? 0.45f : 0.0f);
            l_vOut.push_back(f_Picture(m_vInside[l_nI], m_fBasket + l_fAt * 29.0f, l_fY - l_fH * 0.2f - l_fRow * 8.0f + std::fabs(l_fAt) * -2.0f + (l_nI + 1 == m_vInside.size() ? -14.0f * l_fGive : 0.0f), 0.78f, l_fAt * 24.0f + l_fRow * 40.0f, 1.0f));
        }
        l_vOut.push_back({work_art::g_pszBasketFront, m_fBasket, l_fY, l_fW, l_fH, l_fLean});
    }

protected:
    void f_Step(float l_fDt) override {
        if (f_Over()) return;
        m_fTime += l_fDt;
        m_fCaught += l_fDt;
        const float l_fTo = m_bFinger ? m_fWant : m_iSteer ? m_fBasket + (float)m_iSteer * 1000.0f : m_fBasket, l_fWas = m_fBasket;
        m_fBasket = std::clamp(m_fBasket + std::clamp(l_fTo - m_fBasket, -m_fRun * l_fDt, m_fRun * l_fDt), 60.0f, m_fFieldW - 60.0f);
        m_fRunning += ((m_fBasket - l_fWas) / l_fDt - m_fRunning) * std::min(1.0f, l_fDt * 14.0f);
        if (std::fabs(m_fBasket - l_fWas) > m_fRun * l_fDt * 0.5f && (m_fDustIn -= l_fDt) <= 0.0f) { m_fDustIn = 0.13f; f_Cue(eJobCue::Run, m_fBasket - (m_fBasket > l_fWas ? 56.0f : -56.0f), 412.0f, m_fBasket > l_fWas ? 1 : -1); }
        for (sFruit& l_oF : m_vFruits) {
            const float l_fT = f_T(l_oF), l_fBefore = l_fT - l_fDt / m_fFall;
            if (l_oF.m_bGone || l_fT < 0.0f || l_fBefore > m_fGroundT) continue;
            if (l_fBefore < 0.0f) f_Cue(eJobCue::Fall, l_oF.m_fX, f_Y(0.0f) - 14.0f);
            if (l_fT >= m_fGroundT) { f_Cue(eJobCue::Ground, l_oF.m_fX, m_fGroundY + 16.0f, l_oF.m_iWorth); continue; }
            if (l_oF.m_iWorth > 1 && (int)(l_fT * 24.0f) != (int)(l_fBefore * 24.0f)) f_Cue(eJobCue::Trail, l_oF.m_fX, f_Y(l_fT));
            if (l_fT < 0.94f || l_fT > 1.03f || std::fabs(l_oF.m_fX - m_fBasket) > 66.0f) continue;
            l_oF.m_bGone = true;
            m_iGot += l_oF.m_iWorth;
            m_fCaught = 0.0f;
            if (m_vInside.size() >= 12) m_vInside.erase(m_vInside.begin(), m_vInside.begin() + 4);   // (more would stand over its rim)
            m_vInside.push_back(l_oF.m_iWorth);
            f_Cue(l_oF.m_iWorth > 1 ? eJobCue::Golden : l_oF.m_iWorth < 0 ? eJobCue::Bad : eJobCue::Get, m_fBasket, 318.0f);
        }
    }

private:
    struct sFruit { float m_fFrom = 0.0f, m_fX = 0.0f; int m_iWorth = 1; bool m_bGone = false; };
    static constexpr float m_fRun = 560.0f;   // the basket, pixels a second
    static constexpr float m_fGroundY = 384.0f, m_fGroundT = 1.074f, m_fLieS = 0.85f;   // where one nobody caught comes down, when (f_Y), how long it is seen there
    static float f_Y(float l_fT) { return 128.0f + l_fT * l_fT * 222.0f; }
    float f_T(const sFruit& l_oF) const { return (m_fTime - l_oF.m_fFrom) / m_fFall; }   // 0 it lets go, 1 at the basket
    static sJobSprite f_Picture(int l_iWorth, float l_fX, float l_fY, float l_fSize, float l_fTurn, float l_fAlpha) {
        return {l_iWorth > 1 ? work_art::g_pszGoldenApple : l_iWorth < 0 ? work_art::g_pszRottenApple : work_art::g_pszApple, l_fX, l_fY, (l_iWorth < 0 ? 47.0f : 45.0f) * l_fSize, (l_iWorth < 0 ? 46.0f : 60.0f) * l_fSize, l_fTurn, l_fAlpha};
    }
    std::mt19937 m_oRng;
    std::vector<sFruit> m_vFruits;
    float m_fFall, m_fSeconds, m_fTime = 0.0f, m_fBasket = 350.0f, m_fWant = 350.0f;
    float m_fRunning = 0.0f, m_fDustIn = 0.0f, m_fCaught = 9.0f;   // its speed; seconds since the last catch
    std::vector<int> m_vInside;                                     // what each is worth, the first one lowest
    int m_iGot = 0, m_iMost = 0;
    bool m_bFinger = false;
};

}  // namespace

std::unique_ptr<cJobPlay> cJobPlay::f_Make(const std::string& l_strPlay, const nlohmann::json& l_jRules, uint32_t l_uSeed) {
    if (l_strPlay == town_job::g_pszChop) return std::make_unique<cChopPlay>(l_jRules, l_uSeed);
    if (l_strPlay == town_job::g_pszWater) return std::make_unique<cWaterPlay>(l_jRules, l_uSeed);
    if (l_strPlay == town_job::g_pszFruit) return std::make_unique<cFruitPlay>(l_jRules, l_uSeed);
    return nullptr;
}

void cJobPlay::f_Update(int l_iDtMs) {
    for (float l_fLeft = (float)std::clamp(l_iDtMs, 0, 250) / 1000.0f; l_fLeft > 0.0f; l_fLeft -= 1.0f / 60.0f) f_Step(std::min(l_fLeft, 1.0f / 60.0f));
}

}  // namespace toms
