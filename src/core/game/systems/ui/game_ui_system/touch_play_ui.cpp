// touch_play_ui.cpp -- see touch_play_ui.h.
#include "touch_play_ui.h"

#include "battle_state.h"
#include "battle_system.h"
#include "battle_tuning.h"
#include "cue_track.h"
#include "field_keys.h"
#include "game_helpers.h"
#include "game_names.h"
#include "game_settings.h"
#include "gesture.h"
#include "localization.h"
#include "owned_gear.h"
#include "perf.h"
#include "play_names.h"
#include "play_type.h"
#include "render_iface.h"
#include "screen_size.h"
#include "special_moves.h"
#include "text_keys.h"
#include "touch_play.h"
#include "ui_names.h"
#include "ui_state.h"

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

using namespace toms::game_detail;

constexpr float g_fTargetArt = 2.0f * 256.0f / 236.0f;   // bow_target.png: its rim at the target's edge, the glow outside

// The play's boxes: a box by its middle, a line, a prompt, the swipe so far.
struct toms::cTouchPlayUi::sPen {
    const cTouchPlay& m_oP;
    std::vector<sUiTouchItem>& m_vOut;

    void f_Add(const std::string& l_strCls, float l_fCx, float l_fCy, float l_fW, float l_fH, float l_fRot = 0.0f, float l_fRadius = 0.0f,
               float l_fOpacity = 1.0f, std::string l_strText = {}) {
        m_vOut.push_back({l_strCls, l_fCx - l_fW * 0.5f, l_fCy - l_fH * 0.5f, l_fW, l_fH, l_fRot, l_fRadius, l_fOpacity, std::move(l_strText)});
    }
    void f_Line(const std::string& l_strCls, glm::vec2 l_v2A, glm::vec2 l_v2C, float l_fThick, float l_fOpacity = 1.0f) {
        const glm::vec2 l_v2D = l_v2C - l_v2A;
        const float l_fLen = std::sqrt(l_v2D.x * l_v2D.x + l_v2D.y * l_v2D.y);
        if (l_fLen >= 2.0f) f_Add(l_strCls, (l_v2A.x + l_v2C.x) * 0.5f, (l_v2A.y + l_v2C.y) * 0.5f, l_fLen, l_fThick, std::atan2(l_v2D.y, l_v2D.x) * 57.29578f, l_fThick * 0.5f, l_fOpacity);
    }
    // one prompt, a way's arrow or a shape's outline, at `at`, `pop` times its size (the sword's, the recall's, the chain's)
    void f_Cue(int l_iK, glm::vec2 l_v2At, float l_fPop, const std::string& l_strCls) {
        if (m_oP.f_CueKind(l_iK) == toms::gesture::g_pszWay) {
            const float l_fAng = (float)(m_oP.f_CueDir(l_iK) + (m_oP.f_CueReversed(l_iK) ? 4 : 0)) * 45.0f;
            f_Add(l_strCls + " " + toms::ui::g_pszWay, l_v2At.x, l_v2At.y, 88 * l_fPop, 88 * l_fPop, l_fAng);
            return;
        }
        const std::string& l_strCue = m_oP.f_CueKind(l_iK);   // a shape to draw: its outline
        std::vector<glm::vec2> l_vC = toms::f_ShapeCorners(l_strCue);
        if (l_strCue == toms::gesture::g_pszV || l_strCue == toms::gesture::g_pszM) {   // a tick or an M can face any way (17 §4.2): each prompt turned its own way
            const float l_fTurn = (float)m_oP.f_CueDir(l_iK) * 45.0f / 57.29578f, l_fCos = std::cos(l_fTurn), l_fSin = std::sin(l_fTurn);
            for (glm::vec2& l_v2C : l_vC) {
                const glm::vec2 l_v2D = l_v2C - glm::vec2(0.5f);
                l_v2C = glm::vec2(0.5f) + glm::vec2(l_v2D.x * l_fCos - l_v2D.y * l_fSin, l_v2D.x * l_fSin + l_v2D.y * l_fCos);
            }
        }
        for (size_t l_nI = 1; l_nI < l_vC.size(); l_nI++)
            f_Line(l_strCls, l_v2At + (l_vC[l_nI - 1] - glm::vec2(0.5f)) * 70.0f * l_fPop, l_v2At + (l_vC[l_nI] - glm::vec2(0.5f)) * 70.0f * l_fPop, std::max(3.0f, 7.0f * l_fPop));
    }
    // the bow's arrow on the string, its point to the aim, and round it the pull's strength
    void f_Nock(glm::vec2 l_v2At, glm::vec2 l_v2Aim, float l_fCharge) {
        const glm::vec2 l_v2D = l_v2Aim - l_v2At;
        const float l_fLen = glm::length(l_v2D), l_fAng = l_fLen > 1.0f ? std::atan2(l_v2D.y, l_v2D.x) * 57.29578f : -90.0f, l_fS = 46.0f + 52.0f * l_fCharge;
        f_Add(l_fCharge >= 1.0f ? toms::ui::g_pszChargeFull : toms::ui::g_pszCharge, l_v2At.x, l_v2At.y, l_fS, l_fS, 0.0f, 0.0f, 0.55f + 0.45f * l_fCharge);
        const glm::vec2 l_v2Dir = l_fLen > 1.0f ? l_v2D / l_fLen : glm::vec2(0.0f, -1.0f), l_v2C = l_v2At + l_v2Dir * (34.0f - 24.0f * l_fCharge);   // (drawn back)
        f_Add(toms::ui::g_pszNock, l_v2C.x, l_v2C.y, 132, 33, l_fAng);
    }
    void f_Swipe(float l_fThick) {
        if (!m_oP.f_Swiping()) return;
        const std::vector<glm::vec2> l_vStroke = toms::f_ThinStroke(m_oP.f_Stroke());
        for (size_t l_nI = 1; l_nI < l_vStroke.size(); l_nI++) f_Line(toms::ui::g_pszSwipe, l_vStroke[l_nI - 1], l_vStroke[l_nI], l_fThick);
    }
};

namespace {

float f_PopScale(int l_iAge) {   // a prompt pops in with a little bounce (16 §3.1)
    return l_iAge < 180 ? 0.5f + 0.7f * std::sin((float)l_iAge / 180.0f * 1.5708f) : l_iAge < 260 ? 1.2f - 0.2f * (float)(l_iAge - 180) / 80.0f : 1.0f;
}

std::string f_Count(const toms::cTouchPlay& l_oP) {
    return std::to_string(std::min(l_oP.f_Index() + 1, l_oP.f_Points())) + "/" + std::to_string(l_oP.f_Points());
}

}  // namespace

// Plain boxes (battle.rcss .tp): the bow's moving target, its pull, charge and crosshair (and the first-pull tutorial);
// the sword's prompt popping in (a way, or a shape) and its input window; the staff's circles counting, hiding, the
// "!" and the taps; a move's shape and its corners; and where each answer landed (a ring, or a cross), fading.
void toms::cTouchPlayUi::f_Draw(toms::sUiBattle& l_oB) const {
    const toms::cTouchPlay& l_oP = m_oCs.m_oTouch;
    l_oB.m_strTouchKind = toms::f_PlayTypeName(m_oCs.m_oSkill.m_bOn ? l_oP.f_Type() : m_oBattleSys.f_BattlePlayType());   // (set first: '' shows the old combo bar)
    if (m_oCs.m_iIntroFoeFire >= 0 && !m_oCs.m_oSkill.m_bOn) return;   // a monster about to attack: the player's play waits, unseen
    sPen l_oPen{l_oP, l_oB.m_vTouch};
    const bool l_bShow = m_oCs.m_oSkill.m_bOn && m_oCs.m_oSkill.m_ePhase != sCombatState::sSkillRun::ePhase::Play;   // (a move's show: its marks no longer age)
    for (const toms::cTouchPlay::sMark& l_oM : l_oP.f_Marks()) {
        if (l_oM.m_iAgeMs >= 500 || l_bShow) continue;
        const float l_fK = (float)l_oM.m_iAgeMs / 500.0f, l_fS = 34.0f + 30.0f * l_fK;
        if (l_oM.m_bOk) l_oPen.f_Add(toms::ui::g_pszMarkOk, l_oM.m_fX, l_oM.m_fY, l_fS, l_fS, 0.0f, l_fS * 0.5f, 1.0f - l_fK);
        else { l_oPen.f_Add(toms::ui::g_pszMarkBad, l_oM.m_fX, l_oM.m_fY, 40, 7, 45.0f, 3.5f, 1.0f - l_fK); l_oPen.f_Add(toms::ui::g_pszMarkBad, l_oM.m_fX, l_oM.m_fY, 40, 7, -45.0f, 3.5f, 1.0f - l_fK); }
    }
    if (!l_oP.f_Running() || l_bShow) return;
    switch (l_oP.f_Type()) {
    case toms::ePlayType::ePULL_RELEASE: f_PullRelease(l_oP, l_oPen, l_oB); break;
    case toms::ePlayType::eFREE_SWIPE:
    case toms::ePlayType::eFREE_TAP:
    case toms::ePlayType::eFREE_SHOT: f_Free(l_oP, l_oPen); break;
    case toms::ePlayType::eSWIPE_WAY:
    case toms::ePlayType::eSWIPE_GESTURE: f_Swipe(l_oP, l_oPen); break;
    case toms::ePlayType::eSWIPE_RECALL: f_Recall(l_oP, l_oPen); break;
    case toms::ePlayType::eSWIPE_CHAIN: f_Chain(l_oP, l_oPen); break;
    case toms::ePlayType::eSEQUENCE_CLICK: f_Circles(l_oP, l_oPen); break;
    case toms::ePlayType::eDRAW_SHAPE: f_Shape(l_oP, l_oPen); break;
    case toms::ePlayType::eSPIN_CIRCLE: f_Spin(l_oP, l_oPen); break;
    case toms::ePlayType::eHINT_BAR: f_HintBar(l_oP, l_oPen); break;
    case toms::ePlayType::eMASH: f_Mash(l_oP, l_oPen); break;
    default: break;
    }
}

void toms::cTouchPlayUi::f_PullRelease(const cTouchPlay& l_oP, sPen& l_oPen, const sUiBattle& l_oB) const {
    const std::string l_strCount = f_Count(l_oP);
    const toms::cTouchPlay::sTarget& l_oT = l_oP.f_Target();
    l_oPen.f_Add(l_oP.f_Started() ? toms::ui::g_pszTarget : toms::ui::g_pszTargetIdle, l_oT.m_fX, l_oT.m_fY, g_fTargetArt * l_oT.m_fR, g_fTargetArt * l_oT.m_fR);
    if (l_oP.f_Points() > 1) l_oPen.f_Add(toms::ui::g_pszCount, l_oT.m_fX, l_oT.m_fY - l_oT.m_fR - 18.0f, 80, 24, 0.0f, 0.0f, 1.0f, l_strCount);
    if (l_oP.f_Started()) l_oPen.f_Add(toms::ui::g_pszTime, l_oT.m_fX, l_oT.m_fY + l_oT.m_fR + 10.0f, 2 * l_oT.m_fR * l_oP.f_TimeLeft(), 5, 0.0f, 2.5f);
    if (l_oP.f_Aiming() && l_oP.f_GrowMode()) {   // the long bow (docs/gameplay/26): the line from the bow hand, the rest of the way faint
        const glm::vec2 l_v2O = l_oP.f_BowOrigin(), l_v2Tip = l_oP.f_Crosshair(), l_v2Dir = l_oP.f_AimDir();
        const float l_fCh = l_oP.f_Charge();
        const glm::vec2 l_v2Drag = l_oP.f_AimTo() - l_oP.f_AimFrom();
        if (l_v2Drag.x * l_v2Drag.x + l_v2Drag.y * l_v2Drag.y > 9.0f) l_oPen.f_Line(toms::ui::g_pszPull, l_oP.f_AimFrom(), l_oP.f_AimTo(), 4, 0.6f);
        if (!l_oP.f_AimStopped()) l_oPen.f_Line(toms::ui::g_pszShot, l_v2Tip, l_v2O + l_v2Dir * l_oP.f_TargetDistance(), 2, 0.35f);
        l_oPen.f_Line(toms::ui::g_pszShot, l_v2O, l_v2Tip, 4);
        l_oPen.f_Nock(l_v2O, l_v2Tip, l_fCh);
        const bool l_bOn = l_oP.f_TipTier() >= 1.0f;   // within the two inner rings: gold
        l_oPen.f_Add(l_bOn ? toms::ui::g_pszCrossOn : toms::ui::g_pszCross, l_v2Tip.x, l_v2Tip.y, 72, 72);
    } else if (l_oP.f_Aiming()) {
        const glm::vec2 l_v2C = l_oP.f_Crosshair(), l_v2A = l_oP.f_AimFrom();
        const float l_fCh = l_oP.f_Charge();
        l_oPen.f_Line(toms::ui::g_pszPull, l_v2A, l_oP.f_AimTo(), 5);
        l_oPen.f_Line(toms::ui::g_pszShot, l_v2A, l_v2C, 2);
        l_oPen.f_Nock(l_v2A, l_v2C, l_fCh);   // the pull's charge (16 §3.2)
        l_oPen.f_Add(glm::length(l_v2C - glm::vec2(l_oT.m_fX, l_oT.m_fY)) <= l_oT.m_fR * 0.4f ? toms::ui::g_pszCrossOn : toms::ui::g_pszCross, l_v2C.x, l_v2C.y, 72, 72);
    } else if ((!m_oSettings.m_bBowTutorialDone || l_oB.m_strTutorialMark == toms::ui::g_pszAttack) && (l_oB.m_strTutorial.empty() || l_oB.m_strTutorialMark == toms::ui::g_pszAttack)
               && !l_oP.f_Started() && !m_oCs.m_oSkill.m_bOn && !l_oP.f_GrowMode()) {   // (the long bow: its own hint says it)
        // the first pull's tutorial: a ghost finger touches under the target, drags back and lets go (16 §3.2)
        const float l_fK = (float)(m_oCs.m_iClockMs % 1600) / 1600.0f;
        const float l_fDrag = std::clamp((l_fK - 0.25f) / 0.45f, 0.0f, 1.0f);
        const glm::vec2 l_v2From(l_oT.m_fX, l_oT.m_fY + 90.0f), l_v2To(l_oT.m_fX, l_oT.m_fY + 150.0f);
        const glm::vec2 l_v2F = l_v2From + (l_v2To - l_v2From) * l_fDrag;
        if (l_fK < 0.85f) {
            if (l_fDrag > 0.0f) l_oPen.f_Line(toms::ui::g_pszPull, l_v2From, l_v2F, 4, 0.6f);
            l_oPen.f_Add(toms::ui::g_pszGhost, l_v2F.x + 3.0f, l_v2F.y + 25.0f, 86, 86, 0.0f, 0.0f, l_fK < 0.15f ? l_fK / 0.15f : 1.0f);
        }
        if (l_oB.m_strTutorial.empty()) {   // its words along the top of the attack's area, over the hero (not on his face)
            const glm::vec4 l_v4Band = m_oBattleSys.f_TouchArea();
            l_oPen.f_Add(toms::ui::g_pszTutorial, l_v4Band.x + l_v4Band.z * 0.5f, l_v4Band.y + 6.0f, 360, 28, 0.0f, 0.0f, 1.0f, m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszPlayHintPullRelease));
        }
    }
}

// the ultimates (17 §5): the time left, how many so far, the swipe's trail
void toms::cTouchPlayUi::f_Free(const cTouchPlay& l_oP, sPen& l_oPen) const {
    const glm::vec4 l_v4A = m_oBattleSys.f_TouchArea();
    const float l_fCx = l_v4A.x + l_v4A.z * 0.5f, l_fBase = l_v4A.y + l_v4A.w;
    l_oPen.f_Add(toms::ui::g_pszCount, l_fCx, l_fBase - 24.0f, 120, 28, 0.0f, 0.0f, 1.0f, std::to_string(l_oP.f_Hits()));
    l_oPen.f_Add(toms::ui::g_pszTimeOpen, l_fCx, l_fBase + 6.0f, 320.0f * l_oP.f_TimeLeft(), 8, 0.0f, 4.0f);
    l_oPen.f_Swipe(8);
}

void toms::cTouchPlayUi::f_Swipe(const cTouchPlay& l_oP, sPen& l_oPen) const {
    const std::string l_strCount = f_Count(l_oP);
    const toms::cCueTrack& l_oCues = l_oP.f_Cues();
    const glm::vec2 l_v2At = l_oP.f_PromptAt();
    l_oPen.f_Add(toms::ui::g_pszCount, l_v2At.x, l_v2At.y - 56.0f, 80, 24, 0.0f, 0.0f, 1.0f, l_strCount);
    const int l_iAge = l_oCues.f_CueAgeMs();
    if (!l_oCues.f_Done() && l_iAge >= 0) {   // the prompt pops in with a little bounce (16 §3.1)
        const int l_iK = l_oCues.f_Index();
        l_oPen.f_Cue(l_iK, l_v2At, f_PopScale(l_iAge), l_oCues.f_Open() ? toms::ui::g_pszArrowNowOpen : toms::ui::g_pszArrowNow);
        l_oPen.f_Add(l_oCues.f_Open() ? toms::ui::g_pszTimeOpen : toms::ui::g_pszTime, l_v2At.x, l_v2At.y + 46.0f, 160.0f * l_oCues.f_TimeLeft(), 6, 0.0f, 3.0f);
    }
    l_oPen.f_Swipe(8);
}

// the memory blade (22 §2): shown one by one, "Go!", then swiped back from memory
void toms::cTouchPlayUi::f_Recall(const cTouchPlay& l_oP, sPen& l_oPen) const {
    const glm::vec2 l_v2At = l_oP.f_PromptAt();
    const int l_iN = l_oP.f_Points();
    const auto l_ePhase = l_oP.f_RecallPhase();
    const int l_iShown = l_oP.f_RecallShowing();
    if (l_iShown >= 0) l_oPen.f_Cue(l_iShown, l_v2At, f_PopScale(l_oP.f_RecallShownAgeMs()), l_oP.f_CueReversed(l_iShown) ? toms::ui::g_pszArrowNowRev : toms::ui::g_pszArrowNow);
    if (l_ePhase == toms::cTouchPlay::eRecallPhase::Ready) l_oPen.f_Add(toms::ui::g_pszGo, l_v2At.x, l_v2At.y, 160, 44, 0.0f, 0.0f, 1.0f, m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszRecallGo));
    // a dot for each prompt: lit as each is shown; then done, the one due, those to come
    const float l_fGap = 22.0f, l_fX0 = l_v2At.x - l_fGap * (float)(l_iN - 1) * 0.5f;
    const int l_iSeen = l_ePhase == toms::cTouchPlay::eRecallPhase::Show ? std::max(l_iShown + 1, 0) : l_iN;
    for (int l_iK = 0; l_iK < l_iN; l_iK++) {
        std::string l_strCls = toms::ui::g_pszSlot;
        if (l_ePhase != toms::cTouchPlay::eRecallPhase::Answer) { if (l_iK < l_iSeen) l_strCls = toms::ui::g_pszSlotSeen; }
        else if (l_iK < l_oP.f_Index()) l_strCls = toms::ui::g_pszSlotDone;
        else if (l_iK == l_oP.f_Index()) l_strCls = toms::ui::g_pszSlotNow;
        l_oPen.f_Add(l_strCls, l_fX0 + l_fGap * (float)l_iK, l_v2At.y - 52.0f, 14, 14, 0.0f, 7);
    }
    if (l_ePhase == toms::cTouchPlay::eRecallPhase::Answer) {
        l_oPen.f_Add(toms::ui::g_pszCount, l_v2At.x, l_v2At.y, 80, 30, 0.0f, 0.0f, 1.0f, "?");
        l_oPen.f_Add(toms::ui::g_pszTimeOpen, l_v2At.x, l_v2At.y + 46.0f, 200.0f * l_oP.f_TimeLeft(), 6, 0.0f, 3.0f);
    }
    l_oPen.f_Swipe(8);
}

// a skill's commands (22 §3): the row on a bar at the top centre, the one due big over the hero
void toms::cTouchPlayUi::f_Chain(const cTouchPlay& l_oP, sPen& l_oPen) const {
    const float l_fW = toms::f_ScreenSize(m_pRen).x;
    const int l_iN = l_oP.f_Points(), l_iNow = l_oP.f_Index();
    const float l_fCell = std::min(54.0f, (l_fW - 120.0f) / (float)std::max(1, l_iN)), l_fBarY = 150.0f;   // under the fight's title and the monsters' HP
    const float l_fX0 = l_fW * 0.5f - l_fCell * (float)(l_iN - 1) * 0.5f;
    l_oPen.f_Add(toms::ui::g_pszChainbar, l_fW * 0.5f, l_fBarY, l_fCell * (float)l_iN + 16.0f, l_fCell + 12.0f, 0.0f, 10.0f);
    const auto& l_vMarks = l_oP.f_Marks();   // one mark per answer, in order: what each came to
    // the weapon's own memory chain (the memory blade, the owner 2026-11-27): once the first is drawn the rest hide, an
    // empty slot each, the one due lit, "?" over the hero: drawn from memory
    const bool l_bHidden = !m_oCs.m_oSkill.m_bOn && l_iNow >= 1 && m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()).m_bChainMemory;
    for (int l_iK = 0; l_iK < l_iN; l_iK++) {
        if (l_iK < l_iNow && !m_oCs.m_oSkill.m_bOn) continue;   // the weapon's own: a command drawn disappears (the memory blade, the owner 2026-11-27)
        if (l_bHidden) {
            const float l_fDot = l_fCell * (l_iK == l_iNow ? 0.42f : 0.3f);
            l_oPen.f_Add(l_iK == l_iNow ? toms::ui::g_pszSlotNow : toms::ui::g_pszSlot, l_fX0 + l_fCell * (float)l_iK, l_fBarY, l_fDot, l_fDot, 0.0f, l_fDot * 0.5f);
            continue;
        }
        std::string l_strCls = toms::ui::g_pszArrow;
        if (l_iK < l_iNow) l_strCls = l_iK < (int)l_vMarks.size() && l_vMarks[(size_t)l_iK].m_bOk ? toms::ui::g_pszArrowCut : toms::ui::g_pszArrowMissed;
        else if (l_iK == l_iNow) l_strCls = toms::ui::g_pszArrowNowOpen;
        l_oPen.f_Cue(l_iK, {l_fX0 + l_fCell * (float)l_iK, l_fBarY}, l_fCell / 90.0f * (l_iK == l_iNow ? 1.25f : 1.0f), l_strCls);
    }
    if (l_bHidden && l_iNow < l_iN)
        l_oPen.f_Add(toms::ui::g_pszCount, l_oP.f_PromptAt().x, l_oP.f_PromptAt().y, 80, 30, 0.0f, 0.0f, 1.0f, "?");
    else if (l_iNow < l_iN)   // the one due, big over the hero's head as every attack command is (the owner, 2026-11-13), popping in as it comes due
        l_oPen.f_Cue(l_iNow, l_oP.f_PromptAt(), 1.3f * f_PopScale(l_vMarks.empty() ? l_oP.f_ClockMs() : l_vMarks.back().m_iAgeMs), toms::ui::g_pszArrowNowOpen);
    l_oPen.f_Add(toms::ui::g_pszCount, l_fW * 0.5f + l_fCell * (float)l_iN * 0.5f + 48.0f, l_fBarY, 80, 28, 0.0f, 0.0f, 1.0f, std::to_string(std::min(l_iNow, l_iN)) + "/" + std::to_string(l_iN));
    l_oPen.f_Add(toms::ui::g_pszTimeOpen, l_fW * 0.5f, l_fBarY + l_fCell * 0.5f + 16.0f, l_fCell * (float)l_iN * l_oP.f_TimeLeft(), 6, 0.0f, 3.0f);
    l_oPen.f_Swipe(8);
}

void toms::cTouchPlayUi::f_Circles(const cTouchPlay& l_oP, sPen& l_oPen) const {
    const auto& l_vCircles = l_oP.f_Circles();
    const float l_fR = 34.0f;
    const auto l_ePhase = l_oP.f_CirclePhase();
    for (size_t l_nK = 0; l_nK < l_vCircles.size(); l_nK++) {
        const toms::cTouchPlay::sCircle& l_oC = l_vCircles[l_nK];
        if (l_oC.m_iState != 0 || l_ePhase == toms::cTouchPlay::eCirclePhase::Hide) continue;
        if (l_ePhase == toms::cTouchPlay::eCirclePhase::Count) {   // lit in turn with its number (16 §3.3)
            const bool l_bLit = (int)l_nK < l_oP.f_CirclesLit();
            l_oPen.f_Add(l_bLit ? toms::ui::g_pszCircle : toms::ui::g_pszCircleIdle, l_oC.m_fX, l_oC.m_fY, 2 * l_fR, 2 * l_fR, 0.0f, l_fR, l_bLit ? 1.0f : 0.35f, l_bLit ? std::to_string(l_nK + 1) : std::string());
            continue;
        }
        if (l_ePhase == toms::cTouchPlay::eCirclePhase::Tap && (int)l_nK >= l_oP.f_CirclesShown()) continue;   // not back yet (20 §2)
        // back one by one with their numbers, which go once all are back (20 §2)
        l_oPen.f_Add(toms::ui::g_pszCircle, l_oC.m_fX, l_oC.m_fY, 2 * l_fR, 2 * l_fR, 0.0f, l_fR, 1.0f, l_oP.f_CircleNumbersShown() ? std::to_string(l_nK + 1) : std::string());
        if (l_ePhase == toms::cTouchPlay::eCirclePhase::Warn) l_oPen.f_Add(toms::ui::g_pszWarn, l_oC.m_fX, l_oC.m_fY - l_fR - 18.0f, 30, 34, 0.0f, 0.0f, 1.0f, "!");
    }
    if (glm::vec2 l_v2Ring(0.0f); m_oBattleSys.f_FingerRing(l_v2Ring)) l_oPen.f_Add(toms::ui::g_pszRing, l_v2Ring.x, l_v2Ring.y, 96, 96, 0.0f, 48);   // by keys: what confirm taps
    if (l_ePhase == toms::cTouchPlay::eCirclePhase::Tap) {
        const glm::vec4 l_v4A = m_oBattleSys.f_TouchArea();
        l_oPen.f_Add(toms::ui::g_pszTime, l_v4A.x + l_v4A.z * 0.5f, l_v4A.y + l_v4A.w + 6.0f, 200.0f * l_oP.f_TimeLeft(), 6, 0.0f, 3.0f);
    }
}

// a move's shape: its lines, the corners reached, the next one (16 §6.1)
void toms::cTouchPlayUi::f_Shape(const cTouchPlay& l_oP, sPen& l_oPen) const {
    const toms::cShapeTrace& l_oTr = l_oP.f_Trace();
    const auto& l_vPts = l_oTr.f_Points();
    const std::string l_strMore = l_oTr.f_EveryPoint() ? toms::ui::g_pszNumbered : "";
    for (size_t l_nI = 1; l_nI < l_vPts.size(); l_nI++) l_oPen.f_Line(((int)l_nI < l_oTr.f_Reached() ? toms::ui::g_pszStarDone : toms::ui::g_pszStar) + l_strMore, l_vPts[l_nI - 1], l_vPts[l_nI], 6);
    const float l_fDot = l_oTr.f_EveryPoint() ? 64.0f : 34.0f;   // points to tap one by one: big, with their numbers
    const bool l_bClosed = l_vPts.size() > 1 && glm::length(l_vPts.front() - l_vPts.back()) < 0.5f;   // its end is its start
    for (size_t l_nI = 0; l_nI < l_vPts.size() - (l_bClosed ? 1 : 0); l_nI++) {
        const bool l_bDone = (int)l_nI < l_oTr.f_Reached(), l_bNext = (int)l_nI == l_oTr.f_Reached();
        l_oPen.f_Add((l_bDone ? toms::ui::g_pszCornerDone : l_bNext ? toms::ui::g_pszCornerNext : toms::ui::g_pszCorner) + l_strMore, l_vPts[l_nI].x, l_vPts[l_nI].y, l_fDot, l_fDot, 0.0f, l_fDot * 0.5f, 1.0f, l_oTr.f_EveryPoint() ? std::to_string(l_nI + 1) : std::string());
    }
    if (l_oTr.f_Drawing()) l_oPen.f_Add(toms::ui::g_pszCross, l_oTr.f_Last().x, l_oTr.f_Last().y, 64, 64);
}

// the bow's volley (22 §4): circles round the ring, the way the label and the sparks go
void toms::cTouchPlayUi::f_Spin(const cTouchPlay& l_oP, sPen& l_oPen) const {
    const glm::vec2 l_v2C = l_oP.f_SpinCentre();
    const float l_fR = l_oP.f_SpinRadius();
    const int l_iN = l_oP.f_Points(), l_iNow = std::min(l_oP.f_Index(), l_iN - 1);
    const bool l_bCw = l_oP.f_SpinClockwise(l_iNow);
    l_oPen.f_Add(toms::ui::g_pszSpinring, l_v2C.x, l_v2C.y, 2.0f * l_fR, 2.0f * l_fR, 0.0f, l_fR);
    const toms::sSpecialMove* l_pMove = m_oCs.m_oSkill.m_bOn ? m_oCs.m_oSkill.m_pDef : nullptr;
    if (l_pMove && !l_pMove->m_oPlay.m_strPicture.empty())   // the Taichi: its picture in the ring, turning with the finger
        l_oPen.f_Add(std::string(toms::ui::g_pszSpinPic) + " " + l_pMove->m_oPlay.m_strPicture, l_v2C.x, l_v2C.y, 1.7f * l_fR, 1.7f * l_fR, l_oP.f_SpinAngle(), 0.0f);
    // the turn so far: ticks lit round the ring from the top, the way it goes
    const int l_iTicks = 24, l_iLit = (int)std::floor(l_oP.f_SpinProgress() * (float)l_iTicks + 0.001f);
    for (int l_iK = 0; l_iK < l_iTicks; l_iK++) {
        const float l_fRad = (-90.0f + (l_bCw ? 1.0f : -1.0f) * 360.0f * (float)l_iK / (float)l_iTicks) / 57.29578f;
        l_oPen.f_Add(l_iK < l_iLit ? toms::ui::g_pszSpintickOn : toms::ui::g_pszSpintick, l_v2C.x + std::cos(l_fRad) * l_fR, l_v2C.y + std::sin(l_fRad) * l_fR, 10, 10, 0.0f, 5);
    }
    // the way and how many of it: "clockwise 2/3"; the turns of the same way in a row are counted together
    int l_iRunFrom = l_iNow, l_iRunTo = l_iNow;
    while (l_iRunFrom > 0 && l_oP.f_SpinClockwise(l_iRunFrom - 1) == l_bCw) l_iRunFrom--;
    while (l_iRunTo + 1 < l_iN && l_oP.f_SpinClockwise(l_iRunTo + 1) == l_bCw) l_iRunTo++;
    if (l_pMove && !l_pMove->m_oPlay.m_vTurnDamage.empty()) {   // the Taichi: the turns so far and the damage they make, under the ring
        const int l_iPct = (int)std::lround(100.0f * toms::f_TurnDamage(l_pMove->m_oPlay, l_oP.f_Index()));
        l_oPen.f_Add(toms::ui::g_pszCount, l_v2C.x, l_v2C.y + l_fR + 66.0f, 2.0f * l_fR, 30, 0.0f, 0.0f, 1.0f,
                f_TrParam(f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszSpinTurns), toms::field::g_pszN, std::to_string(l_oP.f_Index())),
                          toms::field::g_pszPct, std::to_string(l_iPct)));
    } else {
        const std::string l_strWay = m_oLocale.f_Tr(l_bCw ? toms::BATTLE_TEXT::g_pszSpinCw : toms::BATTLE_TEXT::g_pszSpinCcw);
        l_oPen.f_Add(l_bCw ? toms::ui::g_pszSpinlabel : toms::ui::g_pszSpinlabelCcw, l_v2C.x, l_v2C.y - 14.0f, 2.0f * l_fR, 30, 0.0f, 0.0f, 1.0f, l_strWay);
        l_oPen.f_Add(toms::ui::g_pszCount, l_v2C.x, l_v2C.y + 18.0f, 90, 30, 0.0f, 0.0f, 1.0f,
                std::to_string(std::min(l_oP.f_Index(), l_iRunTo + 1) - l_iRunFrom + (l_oP.f_Index() <= l_iRunTo ? 1 : 0)) + "/" + std::to_string(l_iRunTo - l_iRunFrom + 1));
    }
    // a dot per turn under the ring: done, missed, due, to come (the ones the other way in their own colour)
    const auto& l_vMarks = l_oP.f_Marks();
    const float l_fGap = 22.0f, l_fX0 = l_v2C.x - l_fGap * (float)(l_iN - 1) * 0.5f;
    for (int l_iK = 0; l_iK < l_iN; l_iK++) {
        std::string l_strCls = l_oP.f_SpinClockwise(l_iK) ? toms::ui::g_pszSlot : toms::ui::g_pszSlotSeen;
        if (l_iK < l_oP.f_Index()) l_strCls = l_iK < (int)l_vMarks.size() && l_vMarks[(size_t)l_iK].m_bOk ? toms::ui::g_pszSlotDone : toms::ui::g_pszSlotMissed;
        else if (l_iK == l_oP.f_Index()) l_strCls = toms::ui::g_pszSlotNow;
        l_oPen.f_Add(l_strCls, l_fX0 + l_fGap * (float)l_iK, l_v2C.y + l_fR + 22.0f, 14, 14, 0.0f, 7);
    }
    l_oPen.f_Add(toms::ui::g_pszTimeOpen, l_v2C.x, l_v2C.y + l_fR + 42.0f, 2.0f * l_fR * l_oP.f_TimeLeft(), 6, 0.0f, 3.0f);
    l_oPen.f_Swipe(8);
}

// the twin daggers' bar (docs/gameplay/54): each hint an arrow to swipe or a dot to click, the marker running along them; the one
// due grows as the marker comes and turns gold while it takes its answer
void toms::cTouchPlayUi::f_HintBar(const cTouchPlay& l_oP, sPen& l_oPen) const {
    const toms::cHintBar& l_oBar = l_oP.f_Bar();
    const auto& l_vHints = l_oBar.f_Hints();
    const glm::vec2 l_v2A = l_oP.f_BarAt(0.0f), l_v2B = l_oP.f_BarAt(1.0f);
    const float l_fStep = l_vHints.size() > 1 ? l_oP.f_BarAt(l_oBar.f_At(1)).x - l_oP.f_BarAt(l_oBar.f_At(0)).x : 96.0f;
    const float l_fSize = std::min(72.0f, l_fStep * 0.86f);
    l_oPen.f_Add(toms::ui::g_pszChainbar, (l_v2A.x + l_v2B.x) * 0.5f, l_v2A.y, l_v2B.x - l_v2A.x + 28.0f, 78.0f, 0.0f, 14.0f);
    l_oPen.f_Line(toms::ui::g_pszHintLine, l_v2A, l_v2B, 6);
    for (int l_iK = 0; l_iK < (int)l_vHints.size(); l_iK++) {
        const glm::vec2 l_v2At = l_oP.f_BarAt(l_oBar.f_At(l_iK));
        const bool l_bNow = l_iK == l_oBar.f_Next(), l_bOpen = l_bNow && l_oBar.f_Open();
        const std::string l_strState = l_iK < l_oBar.f_Next() ? toms::ui::g_pszArrowCut : l_bOpen ? toms::ui::g_pszArrowNowOpen : l_bNow ? toms::ui::g_pszArrowNow : toms::ui::g_pszArrow;
        const float l_fS = l_fSize * (l_bOpen ? 1.3f : l_bNow ? 1.1f : 0.95f);
        l_oPen.f_Add(l_strState + " " + (l_vHints[(size_t)l_iK].m_bTap ? toms::ui::g_pszTapDot : toms::ui::g_pszWay), l_v2At.x, l_v2At.y, l_fS, l_fS,
                     l_vHints[(size_t)l_iK].m_bTap ? 0.0f : 45.0f * (float)l_vHints[(size_t)l_iK].m_iDir);
    }
    if (m_oCs.m_iComboCount >= 1 && l_oP.f_Hits() > 0)   // each cut in a row hits harder: how many so far
        l_oPen.f_Add(toms::ui::g_pszHintCombo, (l_v2A.x + l_v2B.x) * 0.5f, l_v2A.y + 58.0f, 220, 30, 0.0f, 0.0f, 1.0f,
                     f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordCombo), toms::field::g_pszN, std::to_string(m_oCs.m_iComboCount)));
    const glm::vec2 l_v2M = l_oP.f_BarAt(l_oBar.f_Marker());
    l_oPen.f_Add(toms::ui::g_pszHintMark, l_v2M.x, l_v2M.y, 6, 86, 0.0f, 3.0f);
    l_oPen.f_Swipe(8);
}

void toms::cTouchPlayUi::f_Mash(const cTouchPlay& l_oP, sPen& l_oPen) const {
    const std::string l_strCount = f_Count(l_oP);
    const glm::vec4 l_v4A = m_oBattleSys.f_TouchArea();
    const float l_fPulse = 1.0f + 0.08f * std::sin((float)l_oP.f_ClockMs() * 0.025f);
    l_oPen.f_Add(toms::ui::g_pszCircle, l_v4A.x + l_v4A.z * 0.5f, l_v4A.y + l_v4A.w * 0.5f, 110 * l_fPulse, 110 * l_fPulse, 0.0f, 55 * l_fPulse, 1.0f, l_strCount);
}
