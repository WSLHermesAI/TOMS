// battle_system_skills.cpp -- a special move as it runs (docs/gameplay/16) and the training ground (16 §5), part of cBattleSystem (battle_system.h).
#include "battle_system.h"

#include "Audio.h"
#include "arena_state.h"
#include "battle_rules.h"
#include "battle_signals.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "event_bus.h"
#include "climb_names.h"
#include "field_keys.h"
#include "floor_rules.h"
#include "game_content.h"
#include "game_events.h"
#include "game_helpers.h"
#include "game_names.h"
#include "game_settings.h"
#include "gesture.h"
#include "hero_progress.h"
#include "localization.h"
#include "menu_state.h"
#include "play_type.h"
#include "player.h"
#include "render_iface.h"
#include "res_keys.h"
#include "save_system.h"
#include "screen_size.h"
#include "special_moves.h"
#include "text_keys.h"
#include "touch_play.h"
#include "owned_gear.h"
#include "weapon_levels.h"
#include "weapon_play.h"

#include <json.hpp>
#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <random>
#include <string>
#include <vector>

using namespace toms::game_detail;

namespace {
std::string f_TodayString() {
    const std::time_t l_i64Now = std::time(nullptr);
    std::tm l_oTm{};
#ifdef _WIN32
    localtime_s(&l_oTm, &l_i64Now);
#else
    localtime_r(&l_i64Now, &l_oTm);
#endif
    char l_pszB[16];
    std::strftime(l_pszB, sizeof l_pszB, "%Y-%m-%d", &l_oTm);
    return l_pszB;
}
}  // namespace

glm::vec2 toms::cBattleSystem::f_SkillCentre() const {
    const glm::vec4 l_v4P = f_FighterBox(-1), l_v4F = f_FighterBox(std::clamp(m_oCs.m_iTarget, 0, std::max(0, (int)m_oCs.m_vFoes.size() - 1)));
    return {(l_v4P.x + l_v4P.z * 0.5f + l_v4F.x + l_v4F.z * 0.5f) * 0.5f, std::max(l_v4P.y + l_v4P.w, l_v4F.y + l_v4F.w) - 10.0f};
}

// A move's shape (drawShape) or ring (spinCircle) is drawn on the hero, where his attacks are drawn (the owner, 2026-11-19:
// the ring on his head; 2026-11-20: every weapon the same): his box's middle, ringY of its height down from its top, kept
// on the screen whole (size / 2 from each edge).
glm::vec2 toms::cBattleSystem::f_SkillShapeCentre(const toms::sSpecialMove& l_oD) const {
    const glm::vec4 l_v4Hero = f_FighterBox(-1);
    const float l_fR = l_oD.m_oPlay.m_fSize * 0.5f + 6.0f;
    const glm::vec2 l_v2Screen = toms::f_ScreenSize(m_pRen);
    const float l_fW = l_v2Screen.x, l_fH = l_v2Screen.y;
    if (l_oD.m_oPlay.m_strAround == toms::around::g_pszCenter)   // the middle of the screen (the bow's Cyclone Volley, the owner, 2026-11-25)
        return {l_fW * 0.5f, std::clamp(l_fH * 0.45f, l_fR, std::max(l_fR, l_fH - l_fR))};
    if (l_oD.m_oPlay.m_strAround == "monster" && !m_oCs.m_vFoes.empty()) {   // on the monster aimed at (the staff's Star Seal, 2026-11-23)
        const glm::vec4 l_v4Foe = f_FighterBox(std::clamp(m_oCs.m_iTarget, 0, (int)m_oCs.m_vFoes.size() - 1));
        return {std::clamp(l_v4Foe.x + l_v4Foe.z * 0.5f, l_fR, std::max(l_fR, l_fW - l_fR)),
                std::clamp(l_v4Foe.y + l_v4Foe.w * 0.5f, l_fR, std::max(l_fR, l_fH - l_fR))};
    }
    return {std::clamp(l_v4Hero.x + l_v4Hero.z * 0.5f, l_fR, std::max(l_fR, l_fW - l_fR)),
            std::clamp(l_v4Hero.y + l_v4Hero.w * l_oD.m_oPlay.m_fRingY, l_fR, std::max(l_fR, l_fH - l_fR))};
}

std::string toms::cBattleSystem::f_SkillName() const {
    if (!m_oCs.m_oSkill.m_pDef) return std::string();
    const std::string& l_strK = m_oCs.m_oSkill.m_pDef->m_strName;
    return m_oLocale.f_Has(l_strK) ? m_oLocale.f_Tr(l_strK) : l_strK;
}

void toms::cBattleSystem::f_StartSkill(const toms::sSpecialMove& l_oDef, int l_iOwner) {
    f_StopOwnAttack();
    m_oCs.m_oSkill = sCombatState::sSkillRun{};
    m_oCs.m_oSkill.m_bOn = true;
    m_oCs.m_oSkill.m_pDef = &l_oDef;
    m_oCs.m_oSkill.m_iOwner = l_iOwner;
    if (l_iOwner < 0) m_oCs.m_iComboCount = 0;   // a move builds its own combo
    f_BattleEvent(toms::battle_event::g_pszSkill, l_iOwner, m_oCs.m_iTarget, 0, l_oDef.m_strId);
    for (const toms::sShowBeat* l_pB : toms::f_BeatsDue(l_oDef.m_vDemo, -1, 0)) f_SkillBeat(*l_pB, f_SkillCentre());
}

void toms::cBattleSystem::f_SkillBeat(const toms::sShowBeat& l_oB, glm::vec2 l_v2At) {
    using P = sCombatState::sSkillRun::ePhase;
    const toms::sSpecialMove& l_oD = *m_oCs.m_oSkill.m_pDef;
    const int l_iT = m_oCs.m_oSkill.m_iOwner >= 0 ? m_oCs.m_oSkill.m_iOwner : m_oCs.m_iTarget;
    if (l_oB.m_strWhat == "pathFx") {   // particles along the shape in its drawing order, a bigger burst at each corner
        const std::string l_strShape = l_oB.m_strShape.empty() ? l_oD.m_oPlay.m_strShape : l_oB.m_strShape;
        const glm::vec2 l_v2C = f_SkillShapeCentre(l_oD);   // where the shape is traced
        const int l_iN = std::max(8, l_oB.m_iMs / 60);
        for (int l_iK = 0; l_iK < l_iN; l_iK++) {
            const float l_fF = (float)l_iK / (float)(l_iN - 1);
            const glm::vec2 l_v2P = toms::f_ShapePoint(l_strShape, l_v2C, l_oD.m_oPlay.m_fSize, l_fF);
            f_PlayBattleFxAt(l_oB.m_strFx, l_v2P.x, l_v2P.y, true, (int)std::lround(l_fF * (float)l_oB.m_iMs));
        }
        const std::vector<glm::vec2> l_vCorners = toms::f_ShapeCorners(l_strShape);
        float l_fTotal = 0.0f, l_fDone = 0.0f;
        for (size_t l_nK = 1; l_nK < l_vCorners.size(); l_nK++) l_fTotal += glm::length(l_vCorners[l_nK] - l_vCorners[l_nK - 1]);
        for (size_t l_nK = 1; l_nK < l_vCorners.size() && l_fTotal > 0.0f; l_nK++) {
            l_fDone += glm::length(l_vCorners[l_nK] - l_vCorners[l_nK - 1]);
            const glm::vec2 l_v2P = l_v2C + (l_vCorners[l_nK] - glm::vec2(0.5f)) * l_oD.m_oPlay.m_fSize;
            f_PlayBattleFxAt(l_oB.m_strCorner, l_v2P.x, l_v2P.y, true, (int)std::lround(l_fDone / l_fTotal * (float)l_oB.m_iMs));
        }
    } else if (l_oB.m_strWhat == "fx") {   // name-ok
        if (l_oB.m_strOn == "player") f_PlayBattleFx(l_oB.m_strFx, -1);
        else if (l_oB.m_strOn == "monster") f_PlayBattleFx(l_oB.m_strFx, l_iT);
        else f_PlayBattleFxAt(l_oB.m_strFx, l_v2At.x, l_v2At.y, true);
    } else if (l_oB.m_strWhat == "dim") {
        m_oCs.m_iDimMs = m_oSettings.m_bReduceEffects ? 0 : std::max(700, l_oB.m_iMs > 0 ? l_oB.m_iMs : 60000);   // until the move ends (endSkill)
    } else if (l_oB.m_strWhat == "banner") {
        f_ShowBanner(m_oLocale.f_Has(l_oB.m_strText) ? m_oLocale.f_Tr(l_oB.m_strText) : l_oB.m_strText, m_oCs.m_oSkill.m_iOwner >= 0 ? toms::banner::g_pszLine : toms::banner::g_pszUltimate, l_oB.m_iMs > 0 ? l_oB.m_iMs : 1500);
    } else if (l_oB.m_strWhat == "intro") {   // the special attack's introduction (22 §4.2): its maker's banner, the label, the name typed in
        m_oCs.m_iHeroIntroMs = m_oCs.m_iHeroIntroMsMax = l_oB.m_iMs > 0 ? l_oB.m_iMs : 1600;
        m_oCs.m_iIntroOwner = m_oCs.m_oSkill.m_iOwner;
        m_oCs.m_strHeroIntroLabel = !l_oB.m_strText.empty() ? l_oB.m_strText : m_oCs.m_oSkill.m_iOwner < 0 ? std::string(toms::BATTLE_TEXT::g_pszUltimateLabel) : std::string(toms::BATTLE_TEXT::g_pszFoeSpecialLabel);
        m_oCs.m_strIntroName = f_SkillName();
    } else if (l_oB.m_strWhat == "name") {
        f_ShowBanner(f_SkillName(), toms::banner::g_pszUltimate, l_oB.m_iMs > 0 ? l_oB.m_iMs : 1400);
    } else if (l_oB.m_strWhat == "namePart") {
        f_ShowBanner(toms::f_NamePart(f_SkillName(), m_oCs.m_oSkill.m_iSteps, m_oCs.m_oSkill.f_Points()), toms::banner::g_pszUltimate, l_oB.m_iMs > 0 ? l_oB.m_iMs : 900);
    } else if (l_oB.m_strWhat == "count") {
        f_PopWord(std::to_string(m_oCs.m_oSkill.m_iSteps) + "/" + std::to_string(m_oCs.m_oSkill.f_Points()), -1, toms::pop_style::g_pszChain);
    } else if (l_oB.m_strWhat == "camera") {   // name-ok: a beat of a move
        m_oCs.m_fCamZoom = m_oSettings.m_bReduceEffects ? 1.0f + (l_oB.m_fZoom - 1.0f) * 0.4f : l_oB.m_fZoom;
        m_oCs.m_iCamMs = m_oCs.m_iCamMsMax = std::max(300, l_oB.m_iMs);
        m_oCs.m_iCamOn = l_oB.m_strOn == "monster" ? l_iT : -1;
        m_oCs.m_strCamMove = m_oSettings.m_bReduceEffects ? std::string() : l_oB.m_strMove;   // (an orbit is a lot of motion)
        m_oCs.m_fCamDeg = l_oB.m_fDeg;
        m_oCs.m_fCamPan = std::clamp(l_oB.m_fValue, 0.0f, 1.0f);
    } else if (l_oB.m_strWhat == "clip") {
        if (m_oCs.m_oSkill.m_iOwner >= 0) f_FoeLook(l_iT, l_oB.m_strClip);   // a monster's move: its own look's state (its clip, else the shared one)
        else if (f_BattleRigReady()) {
            const bool l_bHas = m_oBView.m_upHero && !l_oB.m_strClip.empty() && m_oBView.m_upHero->f_Has(l_oB.m_strClip);
            f_SetBattleRigState(toms::state::g_pszAttack, true, l_bHas ? l_oB.m_strClip : std::string(), l_oB.m_fSpeed);
        }
    } else if (l_oB.m_strWhat == "hits") {   // the finish's hits share the move's damage (set when the finish began)
        if (m_oCs.m_oSkill.m_ePhase == P::Finish && m_oCs.m_oSkill.m_iOwner < 0 && m_oCs.m_oSkill.m_iHitDmg > 0) {
            const int l_iCount = std::max(1, l_oB.m_iCount);
            m_oCs.m_oSkill.m_iHitDmg = std::max(1, l_oB.m_fValue > 0.0f ? (int)std::lround((float)m_oCs.m_oSkill.m_iHitDmg * l_oB.m_fValue / (float)l_iCount)   // (this beat's blows weigh more or less)
                                                                               : m_oCs.m_oSkill.m_iHitDmg / l_iCount);
            m_oCs.m_oSkill.m_iHitsLeft = l_iCount;
            m_oCs.m_oSkill.m_iHitGapMs = std::max(30, l_oB.m_iGapMs);
            m_oCs.m_oSkill.m_iHitMs = 0;
            m_oCs.m_oSkill.m_strHitClip = l_oB.m_strClip;   // each hit its own shot (the bow's volley, 22 §4)
            m_oCs.m_oSkill.m_strHitFx = l_oB.m_strFx;
            m_oCs.m_oSkill.m_fHitClipSpeed = l_oB.m_fSpeed;
            m_oCs.m_oSkill.m_pRain = nullptr;
            if (!l_oB.m_strProjectile.empty()) {   // the shots go up and fall as projectiles: each hit lands when its projectile does
                m_oCs.m_oSkill.m_pRain = &l_oB;
                m_oCs.m_oSkill.m_iRainLeft = l_iCount;
                m_oCs.m_oSkill.m_iRainMs = 0;
                m_oCs.m_oSkill.m_iHitMs = l_oB.m_iFlightMs;
            }
        }
    } else if (l_oB.m_strWhat == "shake") {
        if (!m_oSettings.m_bReduceEffects) {
            m_oCs.m_fShakePx = l_oB.m_fValue > 0.0f ? l_oB.m_fValue : 8.0f;
            m_oCs.m_iShakeMs = m_oCs.m_iShakeMsMax = l_oB.m_iMs > 0 ? l_oB.m_iMs : 300;
        }
    } else if (l_oB.m_strWhat == "sound") {   // name-ok
        if (m_oCs.m_oSkill.m_iOwner >= 0) f_PlayFoeSound(l_iT, l_oB.m_strFx);   // a monster's: bound to it (the 2026-11-13 rule)
        else m_oAudio.f_Play(l_oB.m_strFx);
    }
}

void toms::cBattleSystem::f_UpdateSkill(int l_iDtMs) {
    using P = sCombatState::sSkillRun::ePhase;
    sCombatState::sSkillRun& l_oS = m_oCs.m_oSkill;
    const toms::sSpecialMove& l_oD = *l_oS.m_pDef;
    if (l_oS.m_ePhase == P::Finish && f_SkillJumpsIn(l_iDtMs)) return;   // a close weapon: to the monster first (41 §4)
    const int l_iBefore = l_oS.m_iPhaseMs;
    l_oS.m_iPhaseMs += l_iDtMs;
    if (l_oS.m_ePhase == P::Demo) {
        for (const toms::sShowBeat* l_pB : toms::f_BeatsDue(l_oD.m_vDemo, l_iBefore, l_oS.m_iPhaseMs)) f_SkillBeat(*l_pB, f_SkillCentre());
        if (l_oS.m_iPhaseMs < toms::f_ShowLength(l_oD.m_vDemo)) return;
        // the play (16 §6.1 step 4): the move's own kind and numbers
        const toms::ePlayType l_eType = l_oD.m_oPlay.m_eType;
        toms::sTouchPlaySettings l_oTs = f_TouchSettingsFor(l_eType);
        l_oTs.m_strShape = l_oD.m_oPlay.m_strShape;
        l_oTs.m_bShapeEveryPoint = l_oD.m_oPlay.m_bEveryPoint;
        l_oTs.m_fShapeSize = l_oD.m_oPlay.m_fSize;
        l_oTs.m_fShapeCornerRadius = l_oD.m_oPlay.m_fCornerRadius;
        l_oTs.m_iShapeTimeMs = l_oTs.m_iMashTimeMs = l_oTs.m_iFreeTimeMs = l_oD.m_oPlay.m_iTimeMs;
        const int l_iSteps = l_oS.f_Points();   // a chain may be cut to what was charged, its time with it
        const int l_iTimeMs = l_oS.m_iCut > 0 ? (int)((float)l_oD.m_oPlay.m_iTimeMs * toms::f_ChainTimeShare(l_iSteps, l_oD.m_oPlay.m_iPoints)) : l_oD.m_oPlay.m_iTimeMs;
        l_oS.m_iPlayMs = l_iTimeMs;
        l_oTs.m_iChainTimeMs = l_iTimeMs + (l_oTs.m_iChainTimeMs - m_oTouchSettings.m_iChainTimeMs);   // its time, and what DEX adds
        l_oTs.m_iSpinTimeMs = l_iTimeMs + (l_oTs.m_iSpinTimeMs - m_oTouchSettings.m_iSpinTimeMs);
        l_oTs.m_vSliceCues = l_oD.m_oPlay.m_vCues;
        l_oTs.m_bSpinFree = l_oD.m_oPlay.m_bAnyWay;   // the Taichi: either way
        const glm::vec2 l_v2C = f_SkillShapeCentre(l_oD);   // a shape or a ring: on the hero's head (22 §4)
        glm::vec4 l_v4Area = l_eType == toms::ePlayType::eDRAW_SHAPE ? glm::vec4(l_v2C.x - 100.0f, l_v2C.y - 100.0f, 200.0f, 200.0f) : f_TouchArea();
        if (l_eType == toms::ePlayType::eSPIN_CIRCLE) {   // its size from the move
            l_oTs.m_fSpinRadius = l_oD.m_oPlay.m_fSize * 0.5f;
            l_v4Area = glm::vec4(l_v2C.x - l_oTs.m_fSpinRadius, l_v2C.y - l_oTs.m_fSpinRadius, 2.0f * l_oTs.m_fSpinRadius, 2.0f * l_oTs.m_fSpinRadius);
        }
        m_oCs.m_oTouch.f_Start(l_eType, l_iSteps, true, l_v4Area, (uint32_t)m_oPlayRng(), l_oTs);
        m_oBView.m_bTouchHeld = false;
        l_oS.m_ePhase = P::Play;
        l_oS.m_iPhaseMs = 0;
        return;
    }
    if (l_oS.m_ePhase == P::Play) {
        if (l_oD.m_oPlay.m_eType == toms::ePlayType::eSPIN_CIRCLE && !l_oD.m_oPlay.m_strGuideFx.empty() && m_oCs.m_oTouch.f_Running()) {
            // the guide: three sparks going round the ring the way the turn due goes (22 §4), new ones every 60 ms
            const toms::cTouchPlay& l_oP = m_oCs.m_oTouch;
            for (l_oS.m_iGuideMs += l_iDtMs; l_oS.m_iGuideMs >= 60; l_oS.m_iGuideMs -= 60) {
                const float l_fWay = l_oP.f_SpinClockwise(l_oP.f_Index()) ? 1.0f : -1.0f;
                const float l_fBase = -90.0f + l_fWay * 360.0f * (float)l_oP.f_ClockMs() / (float)l_oD.m_oPlay.m_iGuidePeriodMs;
                for (int l_iK = 0; l_iK < 3; l_iK++) {
                    const float l_fRad = (l_fBase + 120.0f * (float)l_iK) / 57.29578f;
                    const glm::vec2 l_v2At = l_oP.f_SpinCentre() + glm::vec2(std::cos(l_fRad), std::sin(l_fRad)) * l_oP.f_SpinRadius();
                    f_PlayBattleFxAt(l_oD.m_oPlay.m_strGuideFx, l_v2At.x, l_v2At.y, true);
                }
            }
        }
        f_StepTouchPlay(l_iDtMs);
        if (m_oCs.m_oTouch.f_Running()) return;
        // the play is over: what was done counts (Q45: a share of the hits and the damage)
        l_oS.m_fShare = (float)m_oCs.m_oTouch.f_Result().m_iHits / (float)std::max(1, m_oCs.m_oTouch.f_Points());
        const int l_iAll = std::max(1, l_oD.m_oPlay.m_iPoints), l_iPlayed = l_oS.f_Points();
        const int l_iLeast = (l_oD.m_oPlay.m_iMinHits * l_iPlayed + l_iAll - 1) / l_iAll;   // (a cut chain: the same share of its steps)
        if (m_oCs.m_oTouch.f_Result().m_iHits < l_iLeast) l_oS.m_fShare = 0.0f;   // too few: it fizzles (22 §3)
        if (!l_oD.m_oPlay.m_vTurnDamage.empty())   // the Taichi (26 §6): any turns from the table's first row are the whole show
            l_oS.m_fShare = toms::f_TurnDamage(l_oD.m_oPlay, m_oCs.m_oTouch.f_Result().m_iHits) > 0.0f ? 1.0f : 0.0f;
        l_oS.m_ePhase = P::Finish;
        l_oS.m_iPhaseMs = 0;
        m_oCs.m_iDimMs = 0;
        if (l_oS.m_iOwner < 0) {
            const int l_iT = m_oCs.m_iTarget;
            const float l_fStagger = l_iT < (int)m_oCs.m_vFoes.size() ? m_oCs.m_vFoes[(size_t)l_iT].m_fStaggerDamage : 1.0f;
            const float l_fAwake = l_oS.m_pSpell ? 1.0f : m_oData.m_oUpgrade.f_UltimateX(m_oWeaponLevels.f_Level(m_oGear.f_WeaponKey()));   // an awakened weapon (docs/gameplay/49 §6.3)
            const float l_fMoveX = l_fAwake * (l_oD.m_oPlay.m_vTurnDamage.empty() ? l_oD.m_fDamage * (float)l_iPlayed / (float)l_iAll   // the Taichi: x by the turns done
                                                                                  : toms::f_TurnDamage(l_oD.m_oPlay, m_oCs.m_oTouch.f_Result().m_iHits));
            if (l_fAwake > 1.0f && l_oS.m_fShare > 0.0f && !m_oData.m_oUpgrade.m_strAwakeFx.empty()) f_PlayBattleFx(m_oData.m_oUpgrade.m_strAwakeFx, -1);
            l_oS.m_iHitDmg = f_MetalCap(l_iT, f_MemoryHit(l_iT, (int)std::lround((float)f_NormalHitDamage(l_iT) * l_fMoveX * l_oS.m_fShare * l_fStagger)), false);
            if (l_oS.m_pSpell && l_oS.m_fShare > 0.0f) {   // a spell (docs/gameplay/33 §4): the magic's own damage, INT's power on it, by the share drawn
                std::uniform_real_distribution<float> l_oU(0.0f, 1.0f);
                l_oS.m_iSpellRaw = m_oTuning.m_oMagic.f_HeroRaw(*l_oS.m_pSpell, l_oU(m_oPlayRng), m_oProgress.f_MagicPower());
                l_oS.m_iHitDmg = std::max(1, (int)std::lround((float)l_oS.m_iSpellRaw * l_oS.m_fShare));
            }
            if (l_oS.m_fShare <= 0.0f) f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszMoveDefaultMiss), -1, toms::pop_style::g_pszMoveMiss);
        }
        const bool l_bFull0 = l_oS.m_fShare >= 1.0f;   // a finish beat may be for the full play only, or the partial one (22 §3)
        if (l_oS.m_iOwner < 0) f_HeroShout(l_bFull0 ? "full" : l_oS.m_fShare > 0.0f ? "partial" : "fizzle");  // name-ok
        for (const toms::sShowBeat* l_pB : toms::f_BeatsDue(l_oD.m_vFinish, -1, 0)) if (toms::f_BeatOn(*l_pB, l_bFull0, l_oS.m_fShare > 0.0f)) f_SkillBeat(*l_pB, f_SkillCentre());
        return;
    }
    const bool l_bFull = l_oS.m_fShare >= 1.0f;
    const bool l_bLanded = l_oS.m_fShare > 0.0f;
    for (const toms::sShowBeat* l_pB : toms::f_BeatsDue(l_oD.m_vFinish, l_iBefore, l_oS.m_iPhaseMs)) if (toms::f_BeatOn(*l_pB, l_bFull, l_bLanded)) f_SkillBeat(*l_pB, f_SkillCentre());
    if (l_oS.m_pRain && l_oS.m_iRainLeft > 0) {   // a shot goes up, its projectile falls on the monster (the bow's meteors)
        for (l_oS.m_iRainMs -= l_iDtMs; l_oS.m_iRainMs <= 0 && l_oS.m_iRainLeft > 0; l_oS.m_iRainMs += std::max(30, l_oS.m_iHitGapMs)) {
            l_oS.m_iRainLeft--;
            if (!l_oS.m_strHitClip.empty() && f_BattleRigReady() && l_oS.m_iOwner < 0 && m_oBView.m_upHero && m_oBView.m_upHero->f_Has(l_oS.m_strHitClip))
                f_SetBattleRigState(toms::state::g_pszAttack, true, l_oS.m_strHitClip, l_oS.m_fHitClipSpeed);
            if (!l_oS.m_strHitFx.empty()) f_PlayBattleFx(l_oS.m_strHitFx, -1);
            f_LaunchRain(*l_oS.m_pRain, m_oCs.m_iTarget);
        }
    }
    if (l_oS.m_iHitsLeft > 0) {
        l_oS.m_iHitMs -= l_iDtMs;
        while (l_oS.m_iHitMs <= 0 && l_oS.m_iHitsLeft > 0 && m_oCs.m_oSkill.m_bOn) {
            l_oS.m_iHitsLeft--;
            l_oS.m_iHitMs += l_oS.m_iHitGapMs;
            const int l_iT = m_oCs.m_iTarget;
            if (l_iT < 0 || l_iT >= (int)m_oCs.m_vFoes.size() || m_oCs.m_vFoes[(size_t)l_iT].f_Down()) { l_oS.m_iHitsLeft = 0; break; }
            if (l_oS.m_pSpell) {   // a spell's hit: by each monster's resistance, maybe on all of them (battle_system_magic.cpp)
                if (f_SpellHit(l_oS.m_iHitDmg)) return;
                continue;
            }
            bool l_bSwings = false;   // a clip of his brings this hit; else it is there now (a projectile)
            if (!l_oS.m_pRain) {   // (with projectiles, the shot went up at its launch)
                if (!l_oS.m_strHitClip.empty() && f_BattleRigReady() && l_oS.m_iOwner < 0 && m_oBView.m_upHero && m_oBView.m_upHero->f_Has(l_oS.m_strHitClip)) {
                    f_SetBattleRigState(toms::state::g_pszAttack, true, l_oS.m_strHitClip, l_oS.m_fHitClipSpeed);   // a shot per hit
                    l_bSwings = true;
                }
                if (!l_oS.m_strHitFx.empty()) f_PlayBattleFx(l_oS.m_strHitFx, -1);
            }
            f_BattleEvent(toms::battle_event::g_pszHit, -1, l_iT, l_oS.m_iHitDmg, toms::battle_event::g_pszSkill);
            toms::sHeroBlow l_oB;
            l_oB.m_iFoe = l_iT;
            l_oB.m_iDamage = l_oS.m_iHitDmg;
            l_oB.m_strStyle = toms::pop_style::g_pszPerfect;
            l_oB.m_strFeel = toms::moment::g_pszHit;
            if (const toms::sWeaponFx* l_pFx = f_BattleWeaponFx(true)) l_oB.m_strFx = l_pFx->m_strHit;
            f_StartBlow(l_oB, l_bSwings ? f_ContactMs() : 0);
            f_DamageFoe(l_iT, l_oS.m_iHitDmg);
            if (m_oCs.m_vFoes[(size_t)l_iT].f_Down()) {   // it fell: the rest of the show is cut short
                const int l_iDmg = l_oS.m_iHitDmg;
                f_EndSkill();   // (resets cs.skill, so s with it)
                f_AfterPlayerHit(std::string(), f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCritWin), toms::field::g_pszDmg, std::to_string(l_iDmg)));
                return;
            }
        }
    }
    if (m_oCs.m_oSkill.m_bOn && l_oS.m_iPhaseMs >= toms::f_ShowLength(l_oD.m_vFinish, l_bFull, l_bLanded) && l_oS.m_iHitsLeft <= 0) f_EndSkill();
}

// The hero's shout when his move's play is over (the owner, 2026-11-25: "use human speak for the special attack ... Eat
// this, See my power ... more excited when it succeeds; when not all match a meme sound"): one line at random from
// battle.json "heroVoice" "full" / "partial" / "fizzle" (sound keys, resources.json), at its "volume".
void toms::cBattleSystem::f_HeroShout(const std::string& l_strOutcome) {
    const nlohmann::json l_jV = m_oTuning.m_jBattleJson.value(toms::field::g_pszHeroVoice, nlohmann::json::object());
    if (l_jV.value(toms::field::g_pszOff, false)) return;
    const nlohmann::json l_jPool = l_jV.value(l_strOutcome, nlohmann::json::array());
    if (!l_jPool.is_array() || l_jPool.empty()) return;
    const size_t l_nPick = (size_t)std::uniform_int_distribution<int>(0, (int)l_jPool.size() - 1)(m_oPlayRng);
    if (!l_jPool[l_nPick].is_string()) return;
    // an ultimate that landed: he calls its own name (special_moves.json "shout")
    const toms::sSpecialMove* const l_pMove = m_oCs.m_oSkill.m_pDef;
    const std::string l_strOwn = l_pMove && m_oCs.m_oSkill.m_fShare > 0.0f ? l_pMove->m_strShout : std::string();
    m_oAudio.f_Play(l_strOwn.empty() ? l_jPool[l_nPick].get<std::string>() : l_strOwn, 1.0f, std::clamp(l_jV.value(toms::field::g_pszVolume, 1.0f), 0.0f, 2.0f));
    f_BattleEvent(toms::battle_event::g_pszShout, -1, -1, 0, l_strOutcome);   // (a scenario counts it; the runs are silent)
}

// The hero's shout with an attack that lands: one of his weapon's few (hero_voice.h)
void toms::cBattleSystem::f_AttackCry() {
    const std::string l_strKey = m_oVoice.f_Attack(m_oGear.f_WeaponKey());
    if (l_strKey.empty()) return;
    m_oAudio.f_Play(l_strKey, 1.0f, m_oVoice.f_Volume());
    f_BattleEvent(toms::battle_event::g_pszAttackCry, -1, -1, 0, m_oGear.f_WeaponKey());
}

// One falling projectile at the monster, from high up and to its left (the hero's side), its impact where it lands; and
// the beat's "extra" ones round it, for show (no damage). The hit itself lands in updateSkill, flightMs later.
void toms::cBattleSystem::f_LaunchRain(const toms::sShowBeat& l_oB, int l_iFoe) {
    if (l_iFoe < 0 || l_iFoe >= (int)m_oCs.m_vFoes.size()) return;
    const glm::vec4 l_v4F = f_FighterBox(l_iFoe);
    std::uniform_real_distribution<float> l_oU(0.0f, 1.0f);
    for (int l_iK = 0; l_iK <= l_oB.m_iExtra; l_iK++) {
        const bool l_bMain = l_iK == 0;
        const glm::vec2 l_v2To(l_v4F.x + l_v4F.z * (l_bMain ? 0.35f + 0.3f * l_oU(m_oPlayRng) : -0.2f + 1.4f * l_oU(m_oPlayRng)),
                               l_v4F.y + l_v4F.w * (l_bMain ? 0.35f + 0.25f * l_oU(m_oPlayRng) : 0.55f + 0.4f * l_oU(m_oPlayRng)));
        glm::vec2 l_v2From(l_v2To.x - 180.0f - 160.0f * l_oU(m_oPlayRng), -60.0f - 80.0f * l_oU(m_oPlayRng));
        if (l_oB.m_strFrom == "player") l_v2From = f_WeaponPoint() + glm::vec2(0.0f, l_bMain ? 0.0f : -60.0f + 120.0f * l_oU(m_oPlayRng));   // a dark or poison spell: from the hero
        const int l_iFlight = l_bMain ? l_oB.m_iFlightMs : (int)((float)l_oB.m_iFlightMs * (0.8f + 0.5f * l_oU(m_oPlayRng)));
        const std::string l_strSound = l_bMain && m_oCs.m_oSkill.m_pSpell ? m_oCs.m_oSkill.m_pSpell->m_oFx.m_strHitSound : std::string();
        f_LaunchBattleFx(l_bMain ? l_oB.m_strProjectile : l_oB.m_strProjectile + "_small", l_v2From, l_v2To, l_iFlight,
                       l_bMain ? l_oB.m_strImpact : l_oB.m_strImpact + "_small", l_strSound);
    }
}

void toms::cBattleSystem::f_EndSkill() {
    const sCombatState::sSkillRun l_oS = m_oCs.m_oSkill;
    m_oCs.m_oSkill = sCombatState::sSkillRun{};
    m_oCs.m_iDimMs = 0;
    m_oCs.m_iHeroIntroMs = 0;
    m_oCs.m_iIntroOwner = -1;
    m_oCs.m_oTouch.f_Stop();
    m_oCs.m_bTouchPaid = false;
    if (!l_oS.m_pDef) return;
    if (l_oS.m_iOwner < 0) {   // the player's move: counted like an attack (the grade, the chain), then the cooldown
        m_oCs.m_bUltimate = false;
        m_oCs.m_iAttacksDone++;
        if (l_oS.m_fShare >= 1.0f) { m_oCs.m_iPerfects++; m_oCs.m_iChain = std::min(m_oTuning.m_oFeel.m_iChainMax, m_oCs.m_iChain + 1); }
        else if (l_oS.m_fShare <= 0.0f) m_oCs.m_iChain = 0;
        m_oCs.m_iBestChain = std::max(m_oCs.m_iBestChain, m_oCs.m_iChain);
        const int l_iT = m_oCs.m_iTarget;
        if (m_oCs.m_bActive && l_iT < (int)m_oCs.m_vFoes.size() && !m_oCs.m_vFoes[(size_t)l_iT].f_Down() && m_oCs.m_vFoes[(size_t)l_iT].m_iStaggerMs <= 0)
            if (toms::f_AddBreak(m_oCs.m_vFoes[(size_t)l_iT].m_fBreakGauge, (float)l_oS.m_iSteps, f_FoeBreakPoints(l_iT)))
                f_StunFoe(l_iT, m_oTuning.m_oBreakSettings.m_iBrokenMs, m_oTuning.m_oBreakSettings.m_fBrokenDamage, true);
        if (m_oCs.m_bActive) f_EndTurn();   // his command is finished: he recovers
        return;
    }
    // a monster's special guard play: its waiting hit lands now, less by the share done (16 §4.3)
    if (l_oS.m_iOwner < (int)m_oCs.m_vFoes.size() && m_oCs.m_bActive) {
        m_oCs.m_vFoes[(size_t)l_oS.m_iOwner].m_fGuardShare = l_oS.m_fShare;
        f_ResolveEnemyClockFire(l_oS.m_iOwner);
    }
}

int toms::cBattleSystem::f_TrainingRunsLeft() const {
    const nlohmann::json l_jTr = m_oTuning.m_jBattleJson.value(toms::field::g_pszTraining, nlohmann::json::object());
    const int l_iPerDay = std::max(0, l_jTr.value(toms::field::g_pszRunsPerDay, 3));
    const int l_iUsed = m_oMeta.m_strTrainDay == f_TodayString() ? m_oMeta.m_iTrainRuns : 0;
    return std::max(0, l_iPerDay - l_iUsed);
}

bool toms::cBattleSystem::f_StartTraining(const std::string& l_strMonster) {
    const nlohmann::json l_jTr = m_oTuning.m_jBattleJson.value(toms::field::g_pszTraining, nlohmann::json::object());
    const int l_iCost = std::max(0, l_jTr.value(toms::field::g_pszCards, 1));
    auto l_itIt = m_oMeta.m_mapCards.find(l_strMonster);
    sEnemyInst l_oProbe;
    if (l_itIt == m_oMeta.m_mapCards.end() || l_itIt->second.m_iCopies < l_iCost || f_TrainingRunsLeft() <= 0 ||
        !m_oFloorRules.f_EnemyFromData(l_strMonster, nlohmann::json::object(), l_oProbe)) {
        m_oAudio.f_Play(toms::key::g_pszSfxDeny);
        return false;
    }
    l_itIt->second.m_iCopies -= l_iCost;   // the run spends the card (the owner's rule; Q44)
    const std::string l_strToday = f_TodayString();
    if (m_oMeta.m_strTrainDay != l_strToday) { m_oMeta.m_strTrainDay = l_strToday; m_oMeta.m_iTrainRuns = 0; }
    m_oMeta.m_iTrainRuns++;
    m_oBus.f_Publish(toms::sProgressChanged{});
    if (m_oMenuState.m_bInGameMenuOpen) m_oBus.f_Publish(sPlayerMenuCloseAsked{});
    const int l_iHp = m_oPl.m_iHp;
    m_oArena = sArena{};
    m_oArena.m_bOn = true;
    m_oArena.m_bTraining = true;
    m_oArena.m_vEnemies = {l_strMonster};
    m_oArena.m_jOverrides = nlohmann::json::object();   // (the monster as it is; a null here would throw in enemyFromData)
    m_oArena.m_iFightsMax = std::max(1, l_jTr.value(toms::field::g_pszFights, 3));
    m_oArena.m_iHpBefore = l_iHp;
    m_oBus.f_Publish(sArenaNextAsked{});
    m_oCs.m_strLog = f_TrParam(f_TrParam(m_oLocale.f_Tr(toms::TRAINING_TEXT::g_pszStart), toms::field::g_pszName, l_oProbe.m_strName), toms::field::g_pszN, std::to_string(m_oArena.m_iFightsMax));
    return true;
}

void toms::cBattleSystem::f_EndTraining() {
    const sArena l_oA = m_oArena;
    m_oArena = sArena{};
    m_oCs = sCombatState{};
    m_oPl.m_iHp = l_oA.m_iHpBefore;
    m_oBus.f_Publish(sNotify{f_TrParam(f_TrParam(f_TrParam(m_oLocale.f_Tr(toms::TRAINING_TEXT::g_pszDone), toms::field::g_pszW, std::to_string(l_oA.m_iWins)), toms::field::g_pszExp, std::to_string(l_oA.m_iExpGained)),
                       "uses", std::to_string(l_oA.m_iWeaponExpGained))});
    m_oBus.f_Publish(toms::sProgressChanged{});
}
