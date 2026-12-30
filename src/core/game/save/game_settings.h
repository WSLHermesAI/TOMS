// game_settings.h — persisted, game-wide player settings (title phase's Settings page).
//
// Kept separate from save_system.h's Meta/Run saves: those are *progress*, this is
// *preferences* (they survive New Game, wiping a slot, and a schema migration of either save).
//
// Stored at save/settings.json (desktop) or /save/settings.json (browser, IDBFS).
#pragma once
#include "graphics_options.h"   // toms::gfx: Settings > Graphics
#include <array>
#include <json.hpp>
#include <string>

namespace toms {

// 2: English became the default language (2026-10-12); a version-1 file's language is reset to it.
// 3: Traditional Chinese became the default (the owner, 2026-11-02); an older file's language is reset to it.
constexpr int g_iGameSettingsSchemaVersion = 4;   // 4: a phone has its own High and Medium (toms::gfx::f_PcLevelToPhone)

// Particle emitters with more than this many particles (maxParticles) are simulated on the GPU,
// where the renderer has compute shaders (docs/engine/07_PARTICLES.md); 0 = always on the CPU. Phones get
// a lower default: their CPUs are slower, so the GPU pays off sooner.
#if defined(__ANDROID__) || defined(TOMS_IOS)
constexpr int g_iDefaultParticleGpuThreshold = 3000;
#else
constexpr int g_iDefaultParticleGpuThreshold = 5000;
#endif

struct sGameSettings {
    int m_iSchemaVersion = g_iGameSettingsSchemaVersion;
    // Language code into data/text.json's "languages" list. Traditional Chinese is the default (the owner,
    // 2026-11-02); only it and English are offered for now (text.json "offered"), and a saved language that is not
    // offered plays in English. The environment variable TOMS_LANGUAGE overrides it without saving (the tests: "en").
    std::string m_strLanguage = "zh_TW";
    // How many save files the Continue page offers.
    int m_iSlotCount = 3;
    // ImGui font scale for the desktop debug/overlay UI (kept here so it finally persists
    // instead of resetting every launch — see uiFontScale_ in game.h).
    float m_fUiFontScale = 1.5f;
    // Art style: the folder name under assets/media/styles/ whose sprites replace the original
    // ones ("" = the original art). Read once at startup (Game::loadAssets), so changing it in
    // Settings takes effect after a restart -- the Settings dialog says so.
    std::string m_strArtStyle;
    // The player's look: a sprite name in the atlas ("player_mage" ...; docs/engine/14_AI_SPRITES.md). "" or a sprite the atlas
    // lacks = the original "player".
    std::string m_strPlayerLook;
    // See kDefaultParticleGpuThreshold. Read whenever a particle effect starts.
    int m_iParticleGpuThreshold = g_iDefaultParticleGpuThreshold;
    // Settings > "Reduce shaking and flashes" (docs/gameplay/15 §3.8): the battle's hit stops and shakes a quarter as
    // strong, no flashes, no slow motion.
    bool m_bReduceEffects = false;
    int m_iBattle3D = 0;               // Settings > 3D battle (the owner, 2026-11-14, Q95): 0 full, 1 light (no shadows, no point lights)
    float m_fBattleSpeed = 1.0f;       // Settings > Battle speed (docs/gameplay/17 I10): the battle's own time
    float m_fViewScale = 1.5f;         // Settings > View size (docs/gameplay/24 §2): x the walking camera's distance (1 = about 12 tiles across; x1.5 by default, the owner 2026-11-22)
    int m_iCameraLevel = -1;           // the walking camera's level (docs/gameplay/45): -1 automatic, 0 close, 1 normal, 2 far, 3 the whole floor
    // Settings > Controls: a finger dragged right turns the camera to the right (the owner, 2026-12-27: the other way round
    // than before is the default); reversed: the place follows the finger, as it was
    bool m_bSwipeReversed = false;
    int m_iTouchPad = 0;               // ...the arrows on the screen: 0 automatic (in first person), 1 always, 2 never
    nlohmann::json m_jControls = nlohmann::json::object();   // ...the keys the player changed: action -> its keys (controls.h)
    bool m_bBowTutorialDone = false;   // the bow's first-pull tutorial was shown and followed (docs/gameplay/16 §3.2)
    // The web: Settings > Download quality (docs/engine/32 §7), toms::download_quality "high" or "small"; "" = not chosen
    // yet, asked before the first download. Changing it later relaunches the page.
    std::string m_strDownloadQuality;
    // System > Debug: gameplay (docs/gameplay/29 §2): what was changed there, kept from one run to the next: "viewMode",
    // "camera" (its place, "eyeHeight", "back", "pitch", "fov"), "fog" (stage3d.json's fog keys). Empty: stage3d.json's
    // (Set all to default empties it). toms::cGameplayDebug (gameplay_debug.h) writes it (f_Save) and reads it (f_Apply).
    nlohmann::json m_jGameplayDebug = nlohmann::json::object();
    // Settings > Graphics (docs/engine/27): each option's chosen index (toms::gfx::Option), -1 = the device's default
    // (a phone's or a desktop's). Saved under "graphics", only the chosen ones.
    std::array<int, toms::gfx::g_iCount> m_arrGfx = f_GfxAuto();
    static std::array<int, toms::gfx::g_iCount> f_GfxAuto() { std::array<int, toms::gfx::g_iCount> l_arrA{}; l_arrA.fill(-1); return l_arrA; }
};

// Settings > Graphics: an option's name under "graphics" in settings.json ("res3d", "lighting", ...).
const char* f_GfxKey(int l_iOption);

nlohmann::json f_ToJson(const sGameSettings& l_oS);
sGameSettings f_GameSettingsFromJson(const nlohmann::json& l_jJ);
// Reads `path`; missing/unreadable file yields defaults and sets *found=false (not an error).
sGameSettings f_LoadGameSettings(const std::string& l_strPath, bool* l_pFound = nullptr);
bool f_SaveGameSettings(const std::string& l_strPath, const sGameSettings& l_oS);

} // namespace toms
