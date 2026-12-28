#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_settings.h"
#include "save_slots.h"
#include "save_system.h"

namespace toms {

namespace {
// Settings > Graphics: each option's name under "graphics", in toms::gfx::Option's order.
constexpr const char* g_arrGfxKeys[toms::gfx::g_iCount] = {
    toms::field::g_pszRes3d, toms::field::g_pszLighting, toms::field::g_pszStairLights,
    toms::field::g_pszFrameRate, toms::field::g_pszFog, toms::field::g_pszShadows, toms::field::g_pszSmoothEdges,
    toms::field::g_pszHdrLight, toms::field::g_pszGlow, toms::field::g_pszHaze,
    toms::field::g_pszContactShade, toms::field::g_pszSunShadows, toms::field::g_pszGrass, toms::field::g_pszTextSize};
}  // namespace

const char* f_GfxKey(int l_iOption) { return l_iOption >= 0 && l_iOption < toms::gfx::g_iCount ? g_arrGfxKeys[l_iOption] : ""; }

nlohmann::json f_ToJson(const sGameSettings& l_oS) {
    nlohmann::json l_jJ;
    l_jJ[toms::field::g_pszSchemaVersion] = l_oS.m_iSchemaVersion;
    l_jJ[toms::field::g_pszLanguage] = l_oS.m_strLanguage;
    l_jJ[toms::field::g_pszSlotCount] = l_oS.m_iSlotCount;
    l_jJ[toms::field::g_pszUiFontScale] = l_oS.m_fUiFontScale;
    l_jJ[toms::field::g_pszArtStyle] = l_oS.m_strArtStyle;
    if (!l_oS.m_strPlayerLook.empty()) l_jJ[toms::field::g_pszPlayerLook] = l_oS.m_strPlayerLook;
    l_jJ[toms::field::g_pszParticleGpuThreshold] = l_oS.m_iParticleGpuThreshold;
    l_jJ[toms::field::g_pszReduceEffects] = l_oS.m_bReduceEffects;
    l_jJ[toms::field::g_pszBattle3d] = l_oS.m_iBattle3D;
    l_jJ[toms::field::g_pszBattleSpeed] = l_oS.m_fBattleSpeed;
    l_jJ[toms::field::g_pszViewScale] = l_oS.m_fViewScale;
    l_jJ[toms::field::g_pszCameraLevel] = l_oS.m_iCameraLevel;
    l_jJ[toms::field::g_pszSwipeReversed] = l_oS.m_bSwipeReversed;
    l_jJ[toms::field::g_pszTouchPad] = l_oS.m_iTouchPad;
    if (l_oS.m_jControls.is_object() && !l_oS.m_jControls.empty()) l_jJ[toms::field::g_pszControls] = l_oS.m_jControls;
    l_jJ[toms::field::g_pszBowTutorialDone] = l_oS.m_bBowTutorialDone;
    l_jJ[toms::field::g_pszDownloadQuality] = l_oS.m_strDownloadQuality;
    if (l_oS.m_jGameplayDebug.is_object() && !l_oS.m_jGameplayDebug.empty()) l_jJ[toms::field::g_pszGameplayDebug] = l_oS.m_jGameplayDebug;
    nlohmann::json l_jGfx = nlohmann::json::object();
    for (int l_iO = 0; l_iO < toms::gfx::g_iCount; ++l_iO)
        if (l_oS.m_arrGfx[l_iO] >= 0) l_jGfx[g_arrGfxKeys[l_iO]] = l_oS.m_arrGfx[l_iO];
    if (!l_jGfx.empty()) l_jJ[toms::field::g_pszGraphics] = l_jGfx;
    return l_jJ;
}

sGameSettings f_GameSettingsFromJson(const nlohmann::json& l_jJ) {
    sGameSettings l_oS;
    if (!l_jJ.is_object()) return l_oS;
    l_oS.m_iSchemaVersion = l_jJ.value(toms::field::g_pszSchemaVersion, g_iGameSettingsSchemaVersion);
    std::string l_strLang = l_jJ.value(toms::field::g_pszLanguage, std::string("zh_TW"));
    if (!l_strLang.empty()) l_oS.m_strLanguage = l_strLang;
    if (l_oS.m_iSchemaVersion < 3) l_oS.m_strLanguage = "zh_TW";   // saved while English was the default: Traditional Chinese now (v3)
    int l_iSlots = l_jJ.value(toms::field::g_pszSlotCount, 3);
    if (l_iSlots < 1) l_iSlots = 1;
    if (l_iSlots > 8) l_iSlots = 8;      // the Continue page lays out at most 8 rows
    l_oS.m_iSlotCount = l_iSlots;
    float l_fFs = l_jJ.value(toms::field::g_pszUiFontScale, 1.5f);
    if (l_fFs < 0.5f || l_fFs > 4.0f) l_fFs = 1.5f;
    l_oS.m_fUiFontScale = l_fFs;
    l_oS.m_strArtStyle = l_jJ.value(toms::field::g_pszArtStyle, std::string());
    l_oS.m_strPlayerLook = l_jJ.value(toms::field::g_pszPlayerLook, std::string());
    l_oS.m_iParticleGpuThreshold = std::max(0, l_jJ.value(toms::field::g_pszParticleGpuThreshold, g_iDefaultParticleGpuThreshold));
    l_oS.m_bReduceEffects = l_jJ.value(toms::field::g_pszReduceEffects, false);
    l_oS.m_iBattle3D = std::clamp(l_jJ.value(toms::field::g_pszBattle3d, 0), 0, 1);   // (2 was "off", the 2D battle: light now)
    const float l_fSpeed = l_jJ.value(toms::field::g_pszBattleSpeed, 1.0f);
    l_oS.m_fBattleSpeed = l_fSpeed >= 0.25f && l_fSpeed <= 3.0f ? l_fSpeed : 1.0f;
    const float l_fView = l_jJ.value(toms::field::g_pszViewScale, 1.5f);
    l_oS.m_fViewScale = l_fView >= 0.5f && l_fView <= 4.0f ? l_fView : 1.5f;
    l_oS.m_iCameraLevel = std::clamp(l_jJ.value(toms::field::g_pszCameraLevel, -1), -1, 3);
    l_oS.m_bSwipeReversed = l_jJ.value(toms::field::g_pszSwipeReversed, false);
    l_oS.m_iTouchPad = std::clamp(l_jJ.value(toms::field::g_pszTouchPad, 0), 0, 2);
    const nlohmann::json l_jControls = l_jJ.value(toms::field::g_pszControls, nlohmann::json::object());
    if (l_jControls.is_object()) l_oS.m_jControls = l_jControls;
    l_oS.m_bBowTutorialDone = l_jJ.value(toms::field::g_pszBowTutorialDone, false);
    l_oS.m_strDownloadQuality = l_jJ.value(toms::field::g_pszDownloadQuality, std::string(l_oS.m_strDownloadQuality));
    const nlohmann::json l_jGd = l_jJ.value(toms::field::g_pszGameplayDebug, nlohmann::json::object());
    if (l_jGd.is_object()) l_oS.m_jGameplayDebug = l_jGd;
    const nlohmann::json l_jGfx = l_jJ.value(toms::field::g_pszGraphics, nlohmann::json::object());
    if (l_jGfx.is_object())
        for (int l_iO = 0; l_iO < toms::gfx::g_iCount; ++l_iO) {
            const int l_iC = l_jGfx.value(g_arrGfxKeys[l_iO], -1);
            l_oS.m_arrGfx[l_iO] = l_iC >= 0 && l_iC < toms::gfx::f_ChoiceCount(l_iO) ? l_iC : -1;
        }
    return l_oS;
}

sGameSettings f_LoadGameSettings(const std::string& l_strPath, bool* l_pFound) {
    if (l_pFound) *l_pFound = false;
    nlohmann::json l_jJ = f_ReadJsonFileSafe(l_strPath);
    if (l_jJ.is_null()) return sGameSettings{};
    if (l_pFound) *l_pFound = true;
    return f_GameSettingsFromJson(l_jJ);
}

bool f_SaveGameSettings(const std::string& l_strPath, const sGameSettings& l_oS) {
    sGameSettings l_oCopy = l_oS;
    l_oCopy.m_iSchemaVersion = g_iGameSettingsSchemaVersion;
    const bool l_bOk = f_WriteJsonAtomic(l_strPath, f_ToJson(l_oCopy));
    if (l_bOk) f_FlushSaveDir();   // (the web: into IndexedDB now, not only with the next save)
    return l_bOk;
}

} // namespace toms
