// touch_play_json.cpp -- the plays' settings from data/battle.json "plays" (touch_play.h).
#include "field_keys.h"    // toms::field: every data field by its constant
#include "names/play_names.h"
#include "touch_play.h"

#include <json.hpp>

#include <algorithm>
#include <utility>

namespace toms {

sTouchPlaySettings f_TouchPlayFromJson(const nlohmann::json& l_jB) {
    sTouchPlaySettings l_oS;
    if (!l_jB.is_object() || !l_jB.contains(toms::field::g_pszPlays) || !l_jB[toms::field::g_pszPlays].is_object()) return l_oS;
    const nlohmann::json& l_jJ = l_jB[toms::field::g_pszPlays];
    l_oS.m_iBowTimeMs = std::max(500, l_jJ.value(toms::field::g_pszBowTimeMs, l_oS.m_iBowTimeMs));
    l_oS.m_fBowRadius = std::max(8.0f, l_jJ.value(toms::field::g_pszBowRadius, l_oS.m_fBowRadius));
    l_oS.m_fBowPull = std::max(0.1f, l_jJ.value(toms::field::g_pszBowPull, l_oS.m_fBowPull));
    if (l_jJ.contains(toms::field::g_pszBowRings) && l_jJ[toms::field::g_pszBowRings].is_array()) {   // the long bow's rings (26 §3)
        l_oS.m_vBowRings.clear();
        for (const auto& l_jR : l_jJ[toms::field::g_pszBowRings])
            if (l_jR.is_array() && l_jR.size() == 2 && l_jR[0].is_number() && l_jR[1].is_number())
                l_oS.m_vBowRings.push_back({std::max(0.0f, l_jR[0].get<float>()), std::max(0.0f, l_jR[1].get<float>())});
        std::sort(l_oS.m_vBowRings.begin(), l_oS.m_vBowRings.end(), [](const glm::vec2& l_v2A, const glm::vec2& l_v2B) { return l_v2A.x < l_v2B.x; });
    }
    for (const auto& [l_pszKey, l_pV2] : {std::pair<const char*, glm::vec2*>{toms::field::g_pszBowDex, &l_oS.m_v2BowDex},
                                          std::pair<const char*, glm::vec2*>{toms::field::g_pszBowStr, &l_oS.m_v2BowStr}})
        if (l_jJ.contains(l_pszKey) && l_jJ[l_pszKey].is_array() && l_jJ[l_pszKey].size() == 2)
            *l_pV2 = {std::max(0.0f, l_jJ[l_pszKey][0].get<float>()), std::max(1.0f, l_jJ[l_pszKey][1].get<float>())};
    l_oS.m_iBowMoveMs = std::max(0, l_jJ.value(toms::field::g_pszBowMoveMs, l_oS.m_iBowMoveMs));
    l_oS.m_fBowMoveDist = std::max(0.0f, l_jJ.value(toms::field::g_pszBowMoveDist, l_oS.m_fBowMoveDist));
    l_oS.m_iBowHoldMs = std::max(200, l_jJ.value(toms::field::g_pszBowHoldMs, l_oS.m_iBowHoldMs));
    l_oS.m_fBowShakePx = std::max(0.0f, l_jJ.value(toms::field::g_pszBowShakePx, l_oS.m_fBowShakePx));
    l_oS.m_iBowHoldPerStr = std::max(0, l_jJ.value(toms::field::g_pszBowHoldPerStr, l_oS.m_iBowHoldPerStr));
    l_oS.m_fBowShakePerDex = std::max(0.0f, l_jJ.value(toms::field::g_pszBowShakePerDex, l_oS.m_fBowShakePerDex));
    l_oS.m_oSliceCue.m_iCueMs = std::max(200, l_jJ.value(toms::field::g_pszCueMs, l_oS.m_oSliceCue.m_iCueMs));
    l_oS.m_oSliceCue.m_iInputMs = std::clamp(l_jJ.value(toms::field::g_pszInputMs, l_oS.m_oSliceCue.m_iInputMs), 50, l_oS.m_oSliceCue.m_iCueMs);
    l_oS.m_oSliceCue.m_bWindowAtEnd = l_jJ.value(toms::field::g_pszInputAtEnd, l_oS.m_oSliceCue.m_bWindowAtEnd);
    l_oS.m_oSliceCue.m_iGapMs = std::max(0, l_jJ.value(toms::field::g_pszCueGapMs, l_oS.m_oSliceCue.m_iGapMs));
    l_oS.m_oSliceCue.m_fQuicken = std::clamp(l_jJ.value(toms::field::g_pszCueQuicken, l_oS.m_oSliceCue.m_fQuicken), 0.5f, 1.0f);
    l_oS.m_oSliceCue.m_iMinInputMs = std::max(50, l_jJ.value(toms::field::g_pszCueMinInputMs, l_oS.m_oSliceCue.m_iMinInputMs));
    l_oS.m_iRecallShowMs = std::max(100, l_jJ.value(toms::field::g_pszRecallShowMs, l_oS.m_iRecallShowMs));
    l_oS.m_iRecallGapMs = std::max(0, l_jJ.value(toms::field::g_pszRecallGapMs, l_oS.m_iRecallGapMs));
    l_oS.m_iRecallReadyMs = std::max(0, l_jJ.value(toms::field::g_pszRecallReadyMs, l_oS.m_iRecallReadyMs));
    l_oS.m_iRecallAnswerMs = std::max(200, l_jJ.value(toms::field::g_pszRecallAnswerMs, l_oS.m_iRecallAnswerMs));
    l_oS.m_iRecallPerCueMs = std::max(0, l_jJ.value(toms::field::g_pszRecallPerCueMs, l_oS.m_iRecallPerCueMs));
    l_oS.m_fRecallReverse = std::clamp(l_jJ.value(toms::field::g_pszRecallReverse, l_oS.m_fRecallReverse), 0.0f, 1.0f);
    l_oS.m_iChainTimeMs = std::max(500, l_jJ.value(toms::field::g_pszChainTimeMs, l_oS.m_iChainTimeMs));
    l_oS.m_iSpinTimeMs = std::max(500, l_jJ.value(toms::field::g_pszSpinTimeMs, l_oS.m_iSpinTimeMs));
    l_oS.m_fSpinRadius = std::max(30.0f, l_jJ.value(toms::field::g_pszSpinRadius, l_oS.m_fSpinRadius));
    l_oS.m_fSpinMinRadius = std::max(0.0f, l_jJ.value(toms::field::g_pszSpinMinRadius, l_oS.m_fSpinMinRadius));
    l_oS.m_fSpinTurnDeg = std::clamp(l_jJ.value(toms::field::g_pszSpinTurnDeg, l_oS.m_fSpinTurnDeg), 90.0f, 720.0f);
    l_oS.m_iSpinPerfectMs = std::max(0, l_jJ.value(toms::field::g_pszSpinPerfectMs, l_oS.m_iSpinPerfectMs));
    l_oS.m_iCircleCountMs = std::max(100, l_jJ.value(toms::field::g_pszCircleCountMs, l_oS.m_iCircleCountMs));
    l_oS.m_iCircleHideMs = std::max(0, l_jJ.value(toms::field::g_pszCircleHideMs, l_oS.m_iCircleHideMs));
    l_oS.m_iCircleWarnMs = std::max(0, l_jJ.value(toms::field::g_pszCircleWarnMs, l_oS.m_iCircleWarnMs));
    l_oS.m_iCircleReturnMs = std::max(0, l_jJ.value(toms::field::g_pszCircleReturnMs, l_oS.m_iCircleReturnMs));
    l_oS.m_iCircleTapMs = std::max(200, l_jJ.value(toms::field::g_pszCircleTapMs, l_oS.m_iCircleTapMs));
    l_oS.m_fCircleQuicken = std::clamp(l_jJ.value(toms::field::g_pszCircleQuicken, l_oS.m_fCircleQuicken), 0.5f, 1.0f);
    l_oS.m_iCirclePerfectMs = std::max(0, l_jJ.value(toms::field::g_pszCirclePerfectMs, l_oS.m_iCirclePerfectMs));
    l_oS.m_bCircleSlide = l_jJ.value(toms::field::g_pszCircleSlide, l_oS.m_bCircleSlide);
    l_oS.m_fCircleSlideWrong = std::clamp(l_jJ.value(toms::field::g_pszCircleSlideWrong, l_oS.m_fCircleSlideWrong), 0.0f, 1.5f);
    if (l_jJ.contains(toms::field::g_pszCueExtraMs) && l_jJ[toms::field::g_pszCueExtraMs].is_object())
        for (auto l_oIt = l_jJ[toms::field::g_pszCueExtraMs].begin(); l_oIt != l_jJ[toms::field::g_pszCueExtraMs].end(); ++l_oIt)
            if (l_oIt.value().is_number()) l_oS.m_mapCueExtraMs[l_oIt.key()] = std::max(0, l_oIt.value().get<int>());
    l_oS.m_fFreeMinSwipe = std::max(1.0f, l_jJ.value(toms::field::g_pszFreeMinSwipe, l_oS.m_fFreeMinSwipe));
    l_oS.m_fDexWayDeg = std::max(0.0f, l_jJ.value(toms::field::g_pszDexWayDeg, l_oS.m_fDexWayDeg));
    l_oS.m_fDexWayMaxDeg = std::max(0.0f, l_jJ.value(toms::field::g_pszDexWayMaxDeg, l_oS.m_fDexWayMaxDeg));
    l_oS.m_fDexGestureMaxDeg = std::max(0.0f, l_jJ.value(toms::field::g_pszDexGestureMaxDeg, l_oS.m_fDexGestureMaxDeg));
    l_oS.m_fDexCornerPct = std::max(0.0f, l_jJ.value(toms::field::g_pszDexCornerPct, l_oS.m_fDexCornerPct));
    l_oS.m_iDexWindowMs = std::max(0, l_jJ.value(toms::field::g_pszDexWindowMs, l_oS.m_iDexWindowMs));
    return l_oS;
}

}  // namespace toms
