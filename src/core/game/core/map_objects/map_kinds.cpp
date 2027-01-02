// map_kinds.cpp -- the things on the floor, kind by kind: a monster, an item, an event, an NPC, a gate, a door, a cage,
// the player. What each does when the hero touches it and what it draws besides its look.
#include "anim_clip.h"
#include "chest_book.h"
#include "condition.h"
#include "entity_status.h"
#include "event_bus.h"
#include "field_keys.h"
#include "footprint.h"
#include "game.h"
#include "floor_rules.h"
#include "quick_kill.h"
#include "floor_props.h"
#include "floor_scenery.h"
#include "hero_progress.h"
#include "overlays.h"
#include "story_system.h"
#include "game_condition.h"
#include "game_events.h"
#include "game_names.h"
#include "game_ui_system.h"
#include "map_looks.h"
#include "map_objects.h"
#include "monster_mood.h"
#include "res_keys.h"
#include "stage.h"
#include "text_keys.h"
#include "walk_view3d.h"

#include <json.hpp>
#include <glm/glm.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <utility>

using namespace toms::game_detail;
using namespace map_detail;

// S1: a multi-grid monster is not walked into: entering a 4-grid boss's cell would put the player inside it, so big
// footprints are fought from the adjacent tile (doc F4: the player can only circle it).
// A small star at the monster's shoulder: others fight beside it. The same star for any number: the player finds out how many in the fight (docs/gameplay/19 §2.0).
sMapRect cMonsterObject::f_Rect(const sMapView& l_oV) const {
    sMapRect l_oR = cMapObject::f_Rect(l_oV);
    const glm::vec2 l_v2Off = m_oG.m_oFloorRules.f_BehaviorDrawOffset(m_iIndex);
    l_oR.m_fX += l_v2Off.x * l_oV.m_fTs;
    l_oR.m_fY += l_v2Off.y * l_oV.m_fTs;
    if (const sEntity* l_pE = f_Entity(); l_pE && l_pE->m_jElite.is_object()) {   // an elite: a head taller, on the same feet
        const float l_fMore = 0.3f;
        l_oR.m_fX -= l_oR.m_fW * l_fMore * 0.5f;
        l_oR.m_fY -= l_oR.m_fH * l_fMore;
        l_oR.m_fW *= 1.0f + l_fMore;
        l_oR.m_fH *= 1.0f + l_fMore;
    }
    return l_oR;
}

// Over its head, on a maze (docs/gameplay/38 §4, §4b): an elite's gold crown, and a red "!" while it would join a fight.
void cMonsterObject::f_DrawMarks(const sMapView& l_oV) {
    const bool l_bElite = f_Entity()->m_jElite.is_object(), l_bJoin = m_oG.m_oFloorRules.f_PackMarked(m_iIndex);
    if (!m_oG.m_pRen || (!l_bElite && !l_bJoin)) return;
    const sMapRect l_oR = f_Rect(l_oV);
    const float l_fMid = l_oR.m_fX + l_oR.m_fW * 0.5f, l_fU = l_oV.m_fSSize * 0.06f;
    float l_fTop = l_oR.m_fY - l_fU;   // the next mark's lower edge
    const auto l_fnBar = [&](float l_fX, float l_fY, float l_fW, float l_fH, float l_fEdge, float l_fR, float l_fG, float l_fB) {   // in l_fU, from the middle and the lower edge up
        sQuad l_oQ; l_oQ.m_arrRect[0] = l_fMid + (l_fX - l_fEdge) * l_fU; l_oQ.m_arrRect[1] = l_fTop - (l_fY + l_fH + l_fEdge) * l_fU;
        l_oQ.m_arrRect[2] = (l_fW + 2 * l_fEdge) * l_fU; l_oQ.m_arrRect[3] = (l_fH + 2 * l_fEdge) * l_fU;
        l_oQ.m_arrUv[0] = 0; l_oQ.m_arrUv[1] = 0; l_oQ.m_arrUv[2] = 1; l_oQ.m_arrUv[3] = 1; l_oQ.m_bSolid = true;
        l_oQ.m_arrTint[0] = l_fR; l_oQ.m_arrTint[1] = l_fG; l_oQ.m_arrTint[2] = l_fB; l_oQ.m_arrTint[3] = 1.0f;
        m_oG.m_pRen->f_DrawSprite(l_oQ);
    };
    static const float l_arrCrown[4][4] = {{-3.0f, 0.0f, 6.0f, 1.6f}, {-3.0f, 1.6f, 1.2f, 2.0f}, {-0.6f, 1.6f, 1.2f, 2.8f}, {1.8f, 1.6f, 1.2f, 2.0f}};
    static const float l_arrBang[2][4] = {{-0.9f, 0.0f, 1.8f, 1.6f}, {-0.9f, 2.6f, 1.8f, 3.8f}};
    for (const bool l_bEdge : {true, false}) {   // the dark edge first
        if (l_bElite) for (const auto& l_arrB : l_arrCrown) l_fnBar(l_arrB[0], l_arrB[1], l_arrB[2], l_arrB[3], l_bEdge ? 0.5f : 0.0f, l_bEdge ? 0.03f : 1.0f, l_bEdge ? 0.015f : 0.62f, l_bEdge ? 0.0f : 0.08f);
    }
    if (l_bElite) l_fTop -= 6.0f * l_fU;
    for (const bool l_bEdge : {true, false}) {
        if (l_bJoin) for (const auto& l_arrB : l_arrBang) l_fnBar(l_arrB[0], l_arrB[1], l_arrB[2], l_arrB[3], l_bEdge ? 0.5f : 0.0f, l_bEdge ? 0.03f : 1.0f, 0.02f, 0.02f);
    }
}

// A common monster's own way of standing there (monster_mood.h); an elite, a boss of four tiles: none.
static uint32_t f_MoodHash(const std::string& l_strFloor, int l_iIndex) { return toms::f_TileHash(toms::f_TextHash(l_strFloor), l_iIndex, 0, 77u); }

void cMonsterObject::f_Render(const sMapView& l_oV) {
    const sEntity* l_pE = f_Entity();
    const bool l_bMood = l_pE && m_oG.m_oWalkView.f_MoodsOn() && !l_pE->m_jElite.is_object() && l_pE->m_oFp.m_iW == 1 && l_pE->m_oFp.m_iH == 1;
    toms::sMonsterMood l_oM = l_bMood ? toms::f_MonsterMood(f_MoodHash(m_oG.m_oSt.m_strId, m_iIndex), m_oG.m_oWalk.m_dIdleClockMs, m_oG.m_oWalkView.f_HeroNear(l_pE->m_iX, l_pE->m_iY) > 0.4f) : toms::sMonsterMood();
    const bool l_bCut = m_oG.m_oQuickKill.f_On() && m_oG.m_oQuickKill.f_Entity() == m_iIndex;   // cut down by the hero (docs/gameplay/58)
    const toms::cQuickKill::sFoeLook l_oCut = l_bCut ? m_oG.m_oQuickKill.f_FoeLook() : toms::cQuickKill::sFoeLook();
    if (l_bCut) {
        l_oM.m_fHop = 0.0f; l_oM.m_eEmote = toms::eEmote::None;
        l_oM.m_fWide *= l_oCut.m_fWide; l_oM.m_fHigh *= l_oCut.m_fHigh;
        l_oM.m_arrTint[0] *= 1.0f + 1.5f * l_oCut.m_fFlash; l_oM.m_arrTint[1] *= 1.0f - 0.45f * (1.0f - l_oCut.m_fAlpha); l_oM.m_arrTint[2] *= 1.0f - 0.45f * (1.0f - l_oCut.m_fAlpha);
        l_oM.m_arrTint[3] *= l_oCut.m_fAlpha;
    }
    float l_fHop = m_oG.m_oFloorRules.f_BehaviorHop(m_iIndex) * l_oV.m_fTs;   // up from its feet, in map pixels (3D: straight up)
    if (f_Status() != toms::state::g_pszGone) {
        const sLookChain* l_pC = f_Look(f_Status());
        if (!l_pC) l_pC = f_Look(toms::state::g_pszIdle);
        sMapRect l_oUp = f_Rect(l_oV);
        if (l_fHop <= 0.0f) l_fHop = l_oM.m_fHop * l_oUp.m_fH;
        const float l_fW = l_oUp.m_fW * l_oM.m_fScale * l_oM.m_fWide, l_fH = l_oUp.m_fH * l_oM.m_fScale * l_oM.m_fHigh;
        l_oUp = {l_oUp.m_fX + (l_oUp.m_fW - l_fW) * 0.5f + l_oCut.m_fSide * l_oUp.m_fW, l_oUp.m_fY + l_oUp.m_fH - l_fH - l_fHop, l_fW, l_fH};   // on the same feet
        if ((l_bMood || l_bCut) && m_oG.m_pRen) m_oG.m_pRen->f_SetWorldTint(l_oM.m_arrTint);
        m_bDrawn = l_pC && l_pE && l_pC->f_Draw(m_oG, l_oV, l_oUp, l_pE->m_iX, l_pE->m_iY, m_fStatusMs);
        if ((l_bMood || l_bCut) && m_oG.m_pRen) {
            m_oG.m_pRen->f_SetWorldTint(g_arrWhite);
            if (l_oCut.m_fSlash >= 0.0f) toms::f_DrawSlash(m_oG.m_pRen, l_oUp.m_fX, l_oUp.m_fY, l_oUp.m_fW, l_oUp.m_fH, l_oCut.m_fSlash);
            if (!m_oG.m_oFloorRules.f_PackMarked(m_iIndex)) toms::f_DrawEmote(m_oG.m_pRen, l_oM.m_eEmote, l_oUp.m_fX + l_oUp.m_fW * 0.72f, l_oUp.m_fY + l_oUp.m_fH * 0.10f, l_oV.m_fSSize * 0.038f, l_oM.m_fEmoteT);
        }
    }
    if (!l_pE || f_Status() == toms::state::g_pszGone) return;
    {   // what it carries over its head (a treasure box)
        const sMapRect l_oR = f_Rect(l_oV);
        m_oG.m_oFloorRules.f_DrawCarried(m_iIndex, l_oR.m_fX, l_oR.m_fY - l_fHop, l_oR.m_fW, l_oR.m_fH);
    }
    f_DrawMarks(l_oV);
    bool l_bParty = !l_pE->m_vParty.empty();
    if (!l_bParty) {
        auto l_itT = m_oG.m_oData.m_mapEnemyTpl.find(l_pE->m_strId);
        l_bParty = l_itT != m_oG.m_oData.m_mapEnemyTpl.end() && l_itT->second.contains(toms::field::g_pszParty) && l_itT->second[toms::field::g_pszParty].is_array() && !l_itT->second[toms::field::g_pszParty].empty();
    }
    if (!l_bParty || !m_oG.m_upRes) return;
    if (!m_bPartyHintMade) {
        m_bPartyHintMade = true;
        auto l_upHint = std::make_unique<cRenderLook>();
        l_upHint->f_Add(cRenderLook::f_ClipObject(m_oG, toms::key::g_pszAnimMapHint, "party_hint", g_arrWhite), 32.0f, 32.0f);
        if (!l_upHint->f_Empty()) m_oPartyHint.m_vLooks.push_back(std::move(l_upHint));
    }
    sMapRect l_oR = f_Rect(l_oV);
    l_oR.m_fX += l_oR.m_fW * 0.5f;
    l_oR.m_fY -= l_oR.m_fH * 0.2f;
    l_oR.m_fW *= 0.62f;
    l_oR.m_fH *= 0.62f;
    m_oPartyHint.f_Draw(m_oG, l_oV, l_oR, l_pE->m_iX, l_pE->m_iY, 0.0f);
}

// Every monster is fought from the tile beside it (the owner, 2026-12-07): the player stays on their own tile, so after a
// fight, or a fight not started (no stamina), they are where they were. The bump takes the turn: the roamers step first.
bool cMonsterObject::f_BumpBig(int l_iX, int l_iY) {
    const sEntity* l_pE = f_Entity();
    if (!l_pE || l_pE->m_bConsumed || !f_Covers(l_iX, l_iY)) return false;
    m_oG.m_oFloorRules.f_AdvanceRoamers();
    if (!m_oG.m_oOverlays.f_ModalActive() && f_Entity() && !f_Entity()->m_bConsumed) m_oG.m_oFloorRules.f_EngageMonster(*f_Entity());   // a roamer's turn may start a fight first
    return true;
}

cMapObject::eTouch cMonsterObject::f_OnTouch(int, int) {
    m_oG.m_oFloorRules.f_EngageMonster(*f_Entity());
    return eTouch::Stop;
}

nlohmann::json cMonsterObject::f_Details() const {
    nlohmann::json l_jJ = cMapObject::f_Details();
    if (const sEntity* l_pE = f_Entity()) {
        auto l_itT = m_oG.m_oData.m_mapEnemyTpl.find(l_pE->m_strId);
        if (l_itT != m_oG.m_oData.m_mapEnemyTpl.end())
            for (const char* l_pszK : {toms::field::g_pszHp, toms::field::g_pszAtk, toms::field::g_pszDef, toms::field::g_pszExp, toms::field::g_pszGold})
                if (l_itT->second.contains(l_pszK)) l_jJ[l_pszK] = l_itT->second[l_pszK];
    }
    return l_jJ;
}

// ---- in a box (docs/gameplay/44 §4) ----
bool cItemObject::f_BoxLook(toms::sBoxLook& l_oOut) const {
    const sEntity* l_pE = f_Entity();
    if (!l_pE || !m_oG.m_oWalkView.f_BoxesOn() || f_Status() == toms::state::g_pszGone || l_pE->m_jLook.is_object() || m_oG.m_oItems.f_Type(l_pE->m_strId) == toms::item_type::g_pszSpring) return false;
    l_oOut.m_v3Color = m_oG.m_oWalkView.f_BoxColor(l_pE->m_strId);
    l_oOut.m_fOpenMs = m_strStatus == toms::state::g_pszOpening ? m_fStatusMs : -1.0f;
    return true;
}

void cItemObject::f_Update(int l_iDtMs) {
    cMapObject::f_Update(l_iDtMs);
    if (m_strStatus == toms::state::g_pszOpening && m_fStatusMs >= (float)m_oG.m_oWalkView.f_BoxOpenMs()) f_SetStatus(toms::state::g_pszGone);
}

void cItemObject::f_Render(const sMapView& l_oV) {
    toms::sBoxLook l_oB;
    const sEntity* l_pE = f_Entity();
    if (!f_BoxLook(l_oB)) { if (m_strStatus != toms::state::g_pszOpening) cMapObject::f_Render(l_oV); return; }
    const sLookChain* l_pC = f_Look(toms::state::g_pszIdle);
    m_bDrawn = true;   // (its box: cWalkView3D::f_DrawScenery)
    const sMapRect l_oR = cMapObject::f_Rect(l_oV);
    float l_fSize = 0.0f, l_fUp = 0.0f, l_fAlpha = 1.0f;   // of its rect; up from its feet in its heights
    if (l_oB.m_fOpenMs >= 0.0f) {   // out of it, over his head, and gone
        const float l_fT = l_oB.m_fOpenMs / (float)std::max(1, m_oG.m_oWalkView.f_BoxOpenMs());
        const float l_fRise = std::clamp((l_fT - 0.12f) / 0.4f, 0.0f, 1.0f), l_fOut = 1.0f - (1.0f - l_fRise) * (1.0f - l_fRise);
        l_fSize = 0.35f + 0.75f * l_fOut;
        l_fUp = 0.3f + 1.75f * l_fOut;
        l_fAlpha = l_fRise <= 0.0f ? 0.0f : 1.0f - std::clamp((l_fT - 0.82f) / 0.18f, 0.0f, 1.0f);
    } else if (m_oG.m_oWalkView.f_BoxPeek()) {   // he is close: a look at what is inside
        const float l_fNear = m_oG.m_oWalkView.f_HeroNear(l_pE->m_iX, l_pE->m_iY);
        l_fSize = 0.55f * l_fNear;
        l_fUp = 0.45f + 0.30f * l_fNear + 0.03f * std::sin((float)std::fmod(m_oG.m_oWalk.m_dIdleClockMs, 1400.0) / 1400.0f * 6.2831853f);
        l_fAlpha = l_fNear;
    }
    if (l_fSize <= 0.05f || l_fAlpha <= 0.02f || !l_pC || !m_oG.m_pRen) return;
    const float l_arrTint[4] = {1.0f, 1.0f, 1.0f, l_fAlpha};
    m_oG.m_pRen->f_SetWorldTint(l_arrTint);
    const float l_fW = l_oR.m_fW * l_fSize, l_fH = l_oR.m_fH * l_fSize;
    l_pC->f_Draw(m_oG, l_oV, {l_oR.m_fX + (l_oR.m_fW - l_fW) * 0.5f, l_oR.m_fY + l_oR.m_fH - l_fH - l_fUp * l_oR.m_fH, l_fW, l_fH}, l_pE->m_iX, l_pE->m_iY, m_fStatusMs);
    m_oG.m_pRen->f_SetWorldTint(g_arrWhite);
}

// Keys and coins apply at once; usable items (gems, potions, scrolls) go into the inventory.
cMapObject::eTouch cItemObject::f_OnTouch(int, int) {
    sEntity& l_oE = *f_Entity();
    if (m_oG.m_oItems.f_Type(l_oE.m_strId) == toms::item_type::g_pszSpring) {   // a spring stays: each step on it gives its stats
        const int l_iMpBefore = m_oG.m_oProgress.f_Mp();
        const int l_iHpBefore = m_oG.m_oPl.m_iHp;
        m_oG.m_oStory.f_ApplyStats(l_oE.m_strId, m_oG.m_oItems.f_Stats(l_oE.m_strId));
        if (m_oG.m_oProgress.f_Mp() != l_iMpBefore || m_oG.m_oPl.m_iHp != l_iHpBefore) {   // nothing to fill: no word
            m_oG.m_vNotifications.push_back({m_oG.m_oLocale.f_Tr(toms::MAGIC_TEXT::g_pszSpring), 2600});
            m_oG.m_oAudio.f_Play(toms::key::g_pszSfxMagicLightCast);
        }
        m_oG.m_oStory.f_FireLinkedEvents(l_oE);
        return eTouch::Pass;
    }
    m_oG.m_oStory.f_ReceiveItem(l_oE.m_strId);
    // a story item, a chest's key: a dialog with its words (announce.h); the door keys are many, the HUD counts them
    if (m_oG.m_oItems.f_Important(l_oE.m_strId) && m_oG.m_oItems.f_Type(l_oE.m_strId) != toms::item_type::g_pszKey) {
        std::string l_strLine = toms::f_FillText(m_oG.m_oLocale.f_Tr(toms::EVENT_TEXT::g_pszGotItem), {{toms::field::g_pszItem, m_oG.m_oItems.f_Name(l_oE.m_strId, m_oG.m_oLocale)}});
        const std::string l_strDesc = m_oG.m_oItems.f_Desc(l_oE.m_strId, m_oG.m_oLocale);
        if (!l_strDesc.empty()) l_strLine += "\n" + l_strDesc;
        m_oG.m_oBus.f_Publish(toms::sAnnounce{m_oG.m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszItemTitle), l_strLine});
    }
    l_oE.m_bConsumed = true;
    m_oG.m_oSt.m_vTiles[(size_t)l_oE.m_iY][(size_t)l_oE.m_iX] = '.';
    // Milestone 7: the clear survives a reload of this floor (entityStatus_).
    toms::f_SetEntityStatus(m_oG.m_mapEntityStatus, m_oG.m_oFloorRules.f_StatusKeyAt(l_oE.m_iX, l_oE.m_iY), toms::eEntityStatus::Collected);
    toms::f_GlobalEventBus().f_Publish(toms::sItemCollected{l_oE.m_strId, m_oG.m_strCurStage});
    if (m_oG.m_oWalkView.f_BoxesOn()) f_SetStatus(toms::state::g_pszOpening);   // its box opens (the item is his already)
    m_oG.m_oStory.f_FireLinkedEvents(l_oE);
    return eTouch::Pass;
}

// S3.5 (d): a floor event. Its text comes from the i18n table; what the tile gives or costs from its "pickup": a memory
// shard, HP (a trap takes some), gold.
cMapObject::eTouch cEventObject::f_OnTouch(int, int) {
    sEntity& l_oE = *f_Entity();
    cGame& l_oG = m_oG;
    const std::string l_strEvId = l_oE.m_strId;
    // An event whose `requires` does not hold yet only becomes "started": it stays on its tile, and the event log
    // lists it as in progress (docs/gameplay/event_editor/06_EVENT_LOGIC.md section 7).
    auto l_itDef = l_oG.m_oData.m_mapEventDefs.find(l_strEvId);
    if (l_itDef != l_oG.m_oData.m_mapEventDefs.end() && !l_itDef->second.m_jRequires.is_null() &&
        !toms::f_Evaluate(l_itDef->second.m_jRequires, cGameConditionContext(l_oG.m_oPl, l_oG.m_oMeta, l_oG.m_mapMissionTrackers, l_oG.m_oRun, l_oG.m_oGear.f_Equipped()))) {
        {   // said each time he comes to it, with what has to be done first and where
            const bool l_bNew = !l_oG.m_oRun.f_EventStarted(l_strEvId);
            if (l_bNew) l_oG.m_oRun.f_MarkEventStarted(l_strEvId);
            const std::string l_strTitle = l_oG.m_oLocale.f_Tr(l_itDef->second.m_strTitleKey);
            std::string l_strLine = l_strTitle == l_itDef->second.m_strTitleKey ? l_strEvId : l_strTitle;
            const std::string l_strDesc = l_oG.m_oLocale.f_Tr(l_itDef->second.m_strDescKey);
            if (!l_itDef->second.m_strDescKey.empty() && l_strDesc != l_itDef->second.m_strDescKey) l_strLine += "\n" + l_strDesc;
            if (const std::string l_strFirst = l_oG.m_oUi.f_WhatFirst(l_strEvId); !l_strFirst.empty()) l_strLine += "\n" + l_strFirst;
            l_oG.m_oBus.f_Publish(toms::sAnnounce{l_oG.m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszHintTitle), l_strLine});   // (a dialog: announce.h)
            if (l_bNew) l_oG.m_oBus.f_Publish(toms::sProgressChanged{});
        }
        return eTouch::Stop;
    }
    if (l_oG.f_PlayEventScene(l_strEvId)) return eTouch::Stop;   // its cinematic first (docs/gameplay/48); this again when it was seen (f_StepCinema)
    const bool l_bShown = l_oG.m_oCinemaRun.m_strShownFor == l_strEvId;
    std::string l_strText = l_oG.m_oLocale.f_Tr(l_strEvId + ".text");
    if (l_strText.empty() || l_strText == l_strEvId + ".text") l_strText = l_strEvId;   // missing -> the id, not blank
    // its words: a dialog under its title, else "Hint" (announce.h; the owner, 2026-12-18)
    std::string l_strEvTitle = l_oG.m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszHintTitle);
    if (l_itDef != l_oG.m_oData.m_mapEventDefs.end() && !l_itDef->second.m_strTitleKey.empty() && l_oG.m_oLocale.f_Tr(l_itDef->second.m_strTitleKey) != l_itDef->second.m_strTitleKey)
        l_strEvTitle = l_oG.m_oLocale.f_Tr(l_itDef->second.m_strTitleKey);
    auto l_fnSay = [&](const std::string& l_strLine) { l_oG.m_oBus.f_Publish(toms::sAnnounce{l_strEvTitle, l_strLine}); };
    const toms::sEventPickup l_oPick = l_itDef != l_oG.m_oData.m_mapEventDefs.end() ? l_itDef->second.m_oPickup : toms::sEventPickup{};
    std::string l_strGot;   // "+10 HP, +12 GOLD"
    auto l_fnGot = [&](const std::string& l_strWhat) { l_strGot += (l_strGot.empty() ? "" : ", ") + l_strWhat; };
    auto l_fnSigned = [](int l_iN) { return (l_iN > 0 ? "+" : "") + std::to_string(l_iN); };
    if (l_oPick.m_bShard) {
        l_oG.m_oRun.f_AddShard(l_strEvId);
        l_fnGot("memory shard " + std::to_string(l_oG.m_oRun.f_ShardCount()));
    }
    if (l_oPick.m_iHp != 0) {
        const int l_iHp = l_oG.m_oPl.m_iHp + l_oPick.m_iHp;
        l_oG.m_oPl.m_iHp = l_oPick.m_iHp < 0 ? std::max(1, l_iHp) : std::min(l_oG.m_oProgress.f_EffectiveMaxHp(), l_iHp);
        l_fnGot(l_fnSigned(l_oPick.m_iHp) + " HP");
    }
    if (l_oPick.m_iGold != 0) {
        l_oG.m_oPl.m_iGold = std::max(0, l_oG.m_oPl.m_iGold + l_oPick.m_iGold);
        l_fnGot(l_fnSigned(l_oPick.m_iGold) + " GOLD");
    }
    if (!l_bShown || !l_strGot.empty()) l_fnSay(l_bShown ? l_strGot : l_strGot.empty() ? l_strText : l_strText + "  [" + l_strGot + "]");
    // The record's `actions`, then finished the first time (06 section 6 item 2): the run flag, the event log, its
    // `next` events woken, and the stairs it opens say so (Q7).
    const int l_iGen = l_oG.m_oFloor.f_Generation();
    l_oG.m_oStory.f_CompleteEvent(l_strEvId);
    if (l_oG.m_oFloor.f_Generation() != l_iGen) return eTouch::Stop;   // its actions took the player to another floor
    l_oG.m_oStory.f_FireLinkedEvents(*f_Entity());
    // A repeatable event ("once": false) stays on its tile until its last run (08 section 11.1).
    // (in the dungeon tower it is gone once met: it may come again on another floor, another climb)
    if (l_oG.m_oSt.m_iDungeon == 0 && l_oG.m_oStory.f_CanRepeat(l_strEvId)) return eTouch::Stop;
    sEntity& l_oDone = *f_Entity();
    l_oDone.m_bConsumed = true;
    l_oG.m_oSt.m_vTiles[(size_t)l_oDone.m_iY][(size_t)l_oDone.m_iX] = '.';
    toms::f_SetEntityStatus(l_oG.m_mapEntityStatus, l_oG.m_oFloorRules.f_StatusKeyAt(l_oDone.m_iX, l_oDone.m_iY), toms::eEntityStatus::Collected);
    return eTouch::Stop;
}

// NPCs and their events (docs/gameplay/event_editor/08_NPC_DIALOGUE.md): the linked events first (a linked talk event is then
// one of this talk's topics), then its NPC file decides between a chat line, a topic and the topic menu.
// An NPC is not stepped onto (the owner, 2026-12-07): walking into it talks and the player stays on their own tile, so
// walking into it again talks again. A caged one is the cage's (cCageObject).
bool cNpcObject::f_BumpBeforeStep(int l_iX, int l_iY) {
    const sEntity* l_pE = f_Entity();
    if (!l_pE || l_pE->m_bConsumed || !f_Covers(l_iX, l_iY) || f_Caged()) return false;
    f_Talk();
    return true;
}

cMapObject::eTouch cNpcObject::f_OnTouch(int, int) {   // only if the player is put on its tile (a jump, a loaded save)
    f_Talk();
    return eTouch::Pass;
}

// Enter: an NPC on the player's tile or on a tile beside it.
bool cNpcObject::f_OnInteract() {
    const sEntity* l_pE = f_Entity();
    if (!l_pE || l_pE->m_bConsumed || f_Caged()) return false;
    const int l_iPx = m_oG.m_oPl.m_iX, l_iPy = m_oG.m_oPl.m_iY;
    if (!f_Covers(l_iPx, l_iPy) && !f_Covers(l_iPx + 1, l_iPy) && !f_Covers(l_iPx - 1, l_iPy) && !f_Covers(l_iPx, l_iPy + 1) && !f_Covers(l_iPx, l_iPy - 1))
        return false;
    f_Talk();
    return true;
}

void cNpcObject::f_Talk() {
    m_oG.m_oStory.f_FireLinkedEvents(*f_Entity());
    m_oG.m_oStory.f_TalkTo(f_Entity()->m_strId);
}

bool cNpcObject::f_Caged() const {
    const sEntity* l_pE = f_Entity();
    if (!l_pE) return false;
    for (const sEntity& l_oO : m_oG.m_oSt.m_vEntities)
        if (!l_oO.m_bConsumed && l_oO.m_strKind == std::string(toms::key_prefix::g_pszCage) + l_pE->m_strId) return true;
    return false;
}

sMapRect cGateObject::f_Rect(const sMapView& l_oV) const {
    const sEntity* l_pE = f_Entity();
    sMapRect l_oR;
    if (l_pE) { l_oR.m_fX = l_oV.m_fOx + l_pE->m_iX * l_oV.m_fTs; l_oR.m_fY = l_oV.m_fOy + l_pE->m_iY * l_oV.m_fTs; l_oR.m_fW = l_oV.m_fTs; l_oR.m_fH = l_oV.m_fTs; }
    return l_oR;
}

// A gate opens only for its own key item; the player stays put this turn either way.
bool cGateObject::f_BumpBeforeStep(int l_iX, int l_iY) {
    const sEntity* l_pE = f_Entity();
    if (!l_pE || l_pE->m_bConsumed || l_pE->m_iX != l_iX || l_pE->m_iY != l_iY) return false;
    m_oG.m_oFloorRules.f_BumpGate(*f_Entity());
    if (f_Entity()->m_bConsumed) f_Play(toms::state::g_pszOpening);   // the key went in: the door-opening clip plays on its tile
    return true;
}

void cGateObject::f_RenderUnderlay(const sMapView& l_oV) {
    if (m_strStatus != toms::state::g_pszOpening) return;
    if (const sLookChain* l_pC = f_Look(toms::state::g_pszOpening)) l_pC->f_Draw(m_oG, l_oV, f_Rect(l_oV), f_Entity()->m_iX, f_Entity()->m_iY, m_fStatusMs);
}

bool cCageObject::f_BumpBeforeStep(int l_iX, int l_iY) {
    const sEntity* l_pE = f_Entity();
    if (!l_pE || l_pE->m_bConsumed) return false;
    const std::string l_strNpc = l_pE->m_strKind.substr(std::string(toms::key_prefix::g_pszCage).size());
    bool l_bHit = l_pE->m_iX == l_iX && l_pE->m_iY == l_iY;
    for (const sEntity& l_oO : m_oG.m_oSt.m_vEntities)   // the villager inside
        l_bHit = l_bHit || (!l_oO.m_bConsumed && l_oO.m_iX == l_iX && l_oO.m_iY == l_iY && l_oO.m_strKind == toms::key_prefix::g_pszNpc + l_strNpc);
    if (!l_bHit) return false;
    m_oG.m_oStory.f_TalkTo(l_strNpc);
    return true;
}

// A chest stands on its tile, a little smaller than it, while it is shown (not used up: hidden or opened).
bool cChestObject::f_BoxLook(toms::sBoxLook& l_oOut) const {   // in 3D: a bigger box, its level's colour
    const sEntity* l_pE = f_Entity();
    if (!l_pE || !m_oG.m_oWalkView.f_BoxesOn() || f_Status() == toms::state::g_pszGone) return false;
    if (const toms::sChestDef* l_pC = m_oG.m_oFloorRules.f_Chests().f_Find(l_pE->m_strId)) l_oOut.m_v3Color = glm::vec3(l_pC->m_arrColor[0], l_pC->m_arrColor[1], l_pC->m_arrColor[2]);
    l_oOut.m_fScale = 1.35f;
    l_oOut.m_fOpenMs = m_strStatus == toms::state::g_pszOpening ? m_fStatusMs : -1.0f;
    return true;
}

void cChestObject::f_Update(int l_iDtMs) {
    cMapObject::f_Update(l_iDtMs);
    if (m_strStatus == toms::state::g_pszOpening && m_fStatusMs >= (float)m_oG.m_oWalkView.f_BoxOpenMs()) f_SetStatus(toms::state::g_pszGone);
}

void cChestObject::f_Render(const sMapView& l_oV) {
    const sEntity* l_pE = f_Entity();
    if (toms::sBoxLook l_oB; f_BoxLook(l_oB)) { m_bDrawn = true; return; }   // (its box: cWalkView3D::f_DrawScenery)
    if (!l_pE || l_pE->m_bConsumed) return;
    const sMapRect l_oR = cMapObject::f_Rect(l_oV);
    const float l_fW = l_oR.m_fW * 0.86f, l_fH = l_oR.m_fW * 0.62f;
    const toms::sChestDef* l_pC = m_oG.m_oFloorRules.f_Chests().f_Find(l_pE->m_strId);
    m_oG.m_oFloorRules.f_DrawChest(l_oR.m_fX + (l_oR.m_fW - l_fW) * 0.5f, l_oR.m_fY + l_oR.m_fH - l_fH, l_fW, l_fH, l_pC ? l_pC->m_arrColor : nullptr);
    m_bDrawn = true;
}

bool cChestObject::f_BumpBeforeStep(int l_iX, int l_iY) {
    const sEntity* l_pE = f_Entity();
    if (!l_pE || l_pE->m_bConsumed || l_pE->m_iX != l_iX || l_pE->m_iY != l_iY) return false;
    if (const toms::sChestDef* l_pC = m_oG.m_oFloorRules.f_BumpChest(*f_Entity()))   // opened: its level's items, as if picked up
    {
        if (m_oG.m_oWalkView.f_BoxesOn()) f_SetStatus(toms::state::g_pszOpening);
        for (const toms::sChestItem& l_oI : l_pC->m_vItems) {
            for (int l_iN = 0; l_iN < l_oI.m_iCount; ++l_iN) m_oG.m_oStory.f_ReceiveItem(l_oI.m_strItem);
            std::string l_strName = m_oG.m_oItems.f_Name(l_oI.m_strItem, m_oG.m_oLocale);
            if (l_oI.m_iCount > 1) l_strName += " x" + std::to_string(l_oI.m_iCount);
            m_oG.m_oBus.f_Publish(toms::sAnnounce{m_oG.m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszItemTitle),
                                                  toms::f_FillText(m_oG.m_oLocale.f_Tr(toms::EVENT_TEXT::g_pszGotItem), {{toms::field::g_pszItem, l_strName}})});   // with the chest's own line: one dialog
        }
    }
    return true;
}

sMapRect cDoorObject::f_Rect(const sMapView& l_oV) const {   // the full tile; a gate west to east: all of its tiles, north to south: its middle
    const sEntity* l_pE = f_Entity();
    sMapRect l_oR;
    const float l_fMore = (float)(m_iGate - 1);
    if (l_pE) {
        l_oR.m_fX = l_oV.m_fOx + l_pE->m_iX * l_oV.m_fTs;
        l_oR.m_fY = l_oV.m_fOy + (l_pE->m_iY + (m_bGateAlongX ? 0.0f : l_fMore * 0.5f)) * l_oV.m_fTs;
        l_oR.m_fW = l_oV.m_fTs * (m_bGateAlongX ? 1.0f + l_fMore : 1.0f);
        l_oR.m_fH = l_oV.m_fTs;
    }
    return l_oR;
}

void cDoorObject::f_RenderUnderlay(const sMapView& l_oV) {
    if (m_strStatus != toms::state::g_pszOpening) return;
    if (const sLookChain* l_pC = f_Look(toms::state::g_pszOpening)) l_pC->f_Draw(m_oG, l_oV, f_Rect(l_oV), f_Entity()->m_iX, f_Entity()->m_iY, m_fStatusMs);
}

sMapRect cPlayerObject::f_Rect(const sMapView& l_oV) const {
    sMapRect l_oR;
    l_oR.m_fW = l_oV.m_fSSize;
    l_oR.m_fH = l_oV.m_fSSize;
    l_oR.m_fX = l_oV.m_fOx + m_oG.m_oPl.m_iX * l_oV.m_fTs + l_oV.m_fInset;
    l_oR.m_fY = l_oV.m_fOy + m_oG.m_oPl.m_iY * l_oV.m_fTs + l_oV.m_fInset;
    return l_oR;
}

int cPlayerObject::f_SortKey() const { return m_oG.f_FootprintSortKeyT(m_oG.m_oPl.m_iX, m_oG.m_oPl.m_iY, toms::sFootprint{}); }
int cPlayerObject::f_TieX() const { return m_oG.m_oPl.m_iX; }

nlohmann::json cPlayerObject::f_Details() const {
    nlohmann::json l_jJ = cMapObject::f_Details();
    l_jJ[toms::field::g_pszCell] = {m_oG.m_oPl.m_iX, m_oG.m_oPl.m_iY};
    l_jJ[toms::field::g_pszHp] = m_oG.m_oPl.m_iHp;
    l_jJ[toms::field::g_pszAtk] = m_oG.m_oPl.m_iAtk;
    l_jJ[toms::field::g_pszDef] = m_oG.m_oPl.m_iDef;
    l_jJ[toms::field::g_pszGold] = m_oG.m_oPl.m_iGold;
    return l_jJ;
}
