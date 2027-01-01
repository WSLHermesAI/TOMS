// session_start.cpp -- see game_session.h: the session started (files, renderer, game, UI) and stopped; the canvas, the fonts.
#include "game_session.h"

#include "battle_stage.h"
#include "battle_stage/stage_models.h"
#include "bgfx_host.h"
#include "bgfx_renderer.h"
#include "downloads.h"
#include "game.h"
#include "game_ui.h"
#include "job_system.h"
#include "log.h"
#include "perf.h"
#include "rml_ui.h"
#include "save_slots.h"
#include "title_scene.h"
#include "ui_names.h"
#include "vfs.h"

#include <RmlUi/Core.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <vector>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>   // f_NextTitleBackground: localStorage
#endif

namespace fs = std::filesystem;

namespace toms::next {

namespace {

// The title's background, in turns: no value yet = 0; else the value + 1, kept for the next start. Even: the sea, odd: the
// model. The web keeps it in the browser's localStorage ("background"), the desktop in a file beside the saves.
int f_NextTitleBackground() {
#ifdef __EMSCRIPTEN__
    return EM_ASM_INT({
        var l_iNext = 0;
        try {
            var l_s = localStorage.getItem('background');
            if (l_s !== null && /^[0-9]+$/.test(l_s)) l_iNext = parseInt(l_s) + 1;
            localStorage.setItem('background', String(l_iNext));
        } catch (e) {}
        return l_iNext;
    });
#else
    const std::string l_strPath = toms::f_DefaultSaveDir() + "/title_background.txt";
    int l_iNext = 0, l_iValue = 0;
    {
        std::ifstream l_oIn(l_strPath);
        if (l_oIn >> l_iValue && l_iValue >= 0) l_iNext = l_iValue + 1;
    }
    std::error_code l_oEc;
    fs::create_directories(toms::f_DefaultSaveDir(), l_oEc);
    std::ofstream l_oOut(l_strPath);
    l_oOut << l_iNext << "\n";
    return l_iNext;
#endif
}

}  // namespace

cGameSession::cGameSession() = default;
cGameSession::~cGameSession() { f_Stop(); }

std::string cGameSession::f_DefaultAssetDir() {
    if (const char* l_pszEnv = std::getenv("ASSET_DIR")) return l_pszEnv;
#ifdef TOMS_DEFAULT_ASSET_DIR
    return TOMS_DEFAULT_ASSET_DIR;
#else
    return "assets";
#endif
}

bool cGameSession::f_Start(const sSessionOptions& l_oOpts, std::string& l_strError) {
    f_Stop();
    m_bDebugUi = l_oOpts.m_bEnableDebugUi;
    m_bNoDraw = l_oOpts.m_bNoDraw;
    m_strAssetDir = l_oOpts.m_strAssetDir.empty() ? f_DefaultAssetDir() : l_oOpts.m_strAssetDir;
    m_uPinW = l_oOpts.m_uDesignW;
    m_uPinH = l_oOpts.m_uDesignH;
    m_oCanvas = m_uPinW && m_uPinH ? toms::sCanvas{m_uPinW, m_uPinH} : toms::sCanvas{};   // the screen's own on the first frame
    cBgfxRenderer::f_SetDesignSizeExact(m_oCanvas.m_uW, m_oCanvas.m_uH);

    // vfs, not std::filesystem: on Android these are entries inside the APK (folders via vfsListDir).
    if (toms::f_VfsListDir(m_strAssetDir + "/atlas").empty()) {
        l_strError = "Game assets were not found at:\n  " + m_strAssetDir +
                "\n\nExpected the game's media folder (assets/media, with atlas/ and fonts/). "
                "Set the environment variable ASSET_DIR, or restore the content with: git checkout -- assets";
        return false;
    }
    if (toms::f_VfsListDir(m_strAssetDir + "/../data/stages").empty()) {
        l_strError = "Game data was not found next to the assets folder:\n  " +
                (fs::path(m_strAssetDir) / ".." / "data").lexically_normal().string();
        return false;
    }
#ifdef __EMSCRIPTEN__
    const bool l_bUiFiles = toms::f_VfsExists(m_strAssetDir + "/ui/hud.rml");   // the browser draws the text
#else
    const bool l_bUiFiles = toms::f_VfsExists(f_UiFontPath(m_strAssetDir)) && toms::f_VfsExists(m_strAssetDir + "/ui/hud.rml");
#endif
    if (!l_bUiFiles) {
        l_strError = "The UI files were not found in\n  " + m_strAssetDir +
                "\n\nExpected fonts/NotoSansCJKtc-TOMS.otf and ui/*.rml (restore them with: git checkout -- assets)";
        return false;
    }

    if (m_bDebugUi && !m_oImgui.f_Init()) {
        l_strError = "ImGui could not be initialized (shader program missing for this renderer).";
        return false;
    }

    toms::cJobSystem::f_Start();   // worker threads for parallel work (once; none in the single-threaded web build)
    {   // the log in log/ (with the perf dumps, log/perf_dumps): a folder git ignores wherever the game runs from
        std::error_code l_oEc;
        std::filesystem::create_directories("log", l_oEc);
        toms::cLogger::f_Instance().f_SetFile("log/toms.log");
    }
    toms::cLogger::f_Instance().f_SetLevel(toms::eLogLevel::Info);
    TOMS_LOG_INFO("TOMS start (bgfx host, C++{})", __cplusplus / 100);

    m_upGame = std::make_unique<cGame>();
    if (l_oOpts.m_fUiScale != 1.0f) m_upGame->f_SetUiScale(l_oOpts.m_fUiScale);
    m_upGame->f_SetPhone(l_oOpts.m_bPhone);
    const sVideoMemory& l_oCard = m_oVideoMemory.f_Read();
    toms::gfx::g_bStrongCard = f_StrongCard(l_oCard);
    std::fprintf(stderr, "[gfx] the card: %llu MB of its own%s: %s\n", (unsigned long long)(l_oCard.m_u64Own >> 20), l_oCard.m_bShared ? ", shares the RAM" : "",
                 toms::gfx::g_bStrongCard ? "strong, the realistic look by itself" : "the realistic look only by hand");
    if (!m_upGame->f_LoadAssets(m_strAssetDir)) {   // creates the renderer: `new Renderer()` = BgfxRenderer
        l_strError = "Game::loadAssets failed for\n  " + m_strAssetDir + "\nSee the console / log/toms.log for the file that failed.";
        m_pRenderer = dynamic_cast<cBgfxRenderer*>(m_upGame->f_Renderer());
        f_Stop();
        return false;
    }
    m_pRenderer = dynamic_cast<cBgfxRenderer*>(m_upGame->f_Renderer());
    f_StartDownloads(l_oOpts);   // before the first floor: its files are checked (the web, --stream-test)
    f_NameViews();   // the GPU's time per view, by name (the performance checker, F4)
    m_oPerfWindow.f_SetOnClose([this] { if (m_upGame) m_upGame->f_SetPerfShown(false); });   // its ✕: the game's setting off
    m_upGame->f_SetHotReload(l_oOpts.m_bHotReload);
    m_bWatchUi = l_oOpts.m_bHotReload;
    if (!m_pRenderer) {
        l_strError = "internal: Game did not create a BgfxRenderer (is game/compat first on the include path?)";
        f_Stop();
        return false;
    }
    if (const char* l_pszHm = std::getenv("TOMS_HIDE")) m_upGame->m_iHideMask = std::atoi(l_pszHm);
    if (const char* l_pszSn = std::getenv("TOMS_SPLIT_NODE")) m_pRenderer->f_SetNodeFilter((uint8_t)std::atoi(l_pszSn));
    m_bShowHud = l_oOpts.m_bShowFps;
    if (l_oOpts.m_iFxGpuThreshold >= 0) m_upGame->f_OverrideParticleGpuThreshold(l_oOpts.m_iFxGpuThreshold);
    if (l_oOpts.m_bDefaultBattleTuning) m_upGame->f_UseDefaultBattleTuning();
    if (l_oOpts.m_bBattleLog) m_upGame->f_SetBattleLogToStderr(true);
    m_upGame->f_SetShowVersion(l_oOpts.m_bShowVersion);
    m_upGame->f_SetBattle3DAllowed(l_oOpts.m_bBattle3D);
    m_bBattle3DWait = l_oOpts.m_bBattle3DWait;
    m_spStageModels = std::make_shared<cStageModels>();
    m_oMemoryKeeper.f_SetRules(m_upGame->f_MemoryRules());
    m_iMemoryLimitMb = l_oOpts.m_iVramLimitMb;
    m_upGame->f_SetActors3D(l_oOpts.m_bBattle3D, l_oOpts.m_bBattle3DWait);
    // The 3D scene behind the title: the sea, or a model; without either the title is plain.
    bool l_bOcean = l_oOpts.m_strTitleScene == "ocean";
#if defined(__EMSCRIPTEN__) || defined(__ANDROID__)   // one thread on the web, a phone's GPU: "low"; Graphics quality High: "medium"
    const auto& l_oSet = m_upGame->f_Settings();
    m_iSeaQuality = toms::gfx::f_LevelOf(l_oSet.m_arrGfx.data(), l_oSet.m_iBattle3D, l_oOpts.m_bPhone) == toms::gfx::g_iLevelHigh ? 1 : 2;
#else
    m_iSeaQuality = 0;   // "high"
#endif
    m_bSeaTried = false;
    if (l_oOpts.m_bTitleSceneInTurns && l_oOpts.m_strTitleScene.empty()) l_bOcean = f_NextTitleBackground() % 2 == 0;
    if (l_bOcean) {
        m_upTitleScene = std::make_unique<cTitleScene>();
        std::string l_strWhy;
        if (!m_upTitleScene->f_LoadOcean(l_strWhy, m_iSeaQuality)) {
            std::fprintf(stderr, "[title] no ocean: %s\n", l_strWhy.c_str());
            m_upTitleScene->f_Shutdown();
            m_upTitleScene.reset();
        }
    }
    if (!m_upTitleScene && l_oOpts.m_strTitleScene != "none") {   // (the sea could not start: the model after all)
        const bool l_bDefault = l_oOpts.m_strTitleScene.empty() || l_oOpts.m_strTitleScene == "ocean";
        const std::string l_strPath = l_bDefault ? m_strAssetDir + "/models/VirtualCity.glb" : l_oOpts.m_strTitleScene;
        if (!l_bDefault || toms::f_VfsExists(l_strPath)) {
            m_upTitleScene = std::make_unique<cTitleScene>();
            std::string l_strWhy;
            if (!m_upTitleScene->f_Load(l_strPath, l_strWhy)) {
                std::fprintf(stderr, "[title] no 3D scene: %s\n", l_strWhy.c_str());
                m_upTitleScene->f_Shutdown();
                m_upTitleScene.reset();
            }
        }
    }
    f_BgfxHostSetHud(m_bShowHud);
    if (l_oOpts.m_strSpritePath != "auto") {   // --sprite-path / --no-instancing
        using P = cBgfxRenderer::eSpritePath;
        const P l_eP = l_oOpts.m_strSpritePath == "compute" ? P::Compute : l_oOpts.m_strSpritePath == "instancing" ? P::Instancing
                  : l_oOpts.m_strSpritePath == "cpu"     ? P::Cpu     : P::Auto;
        m_pRenderer->f_SetSpritePath(l_eP);
        std::fprintf(stderr, "[toms] sprite batch: %s (asked for %s)\n", cBgfxRenderer::f_SpritePathName(m_pRenderer->f_SpritePath()),
                     l_oOpts.m_strSpritePath.c_str());
    }
    m_upGame->f_LoadStage(l_oOpts.m_strStartStage);
    m_arrKeyWas.fill(false);
    m_upGame->f_SetPreviewCharacter(l_oOpts.m_strPreviewCharacter);   // --character (before the clip starts: it is fitted then)
    m_upGame->f_SetPreviewHeld(l_oOpts.m_strPreviewHeld);             // --held (bound when the clip starts)
    m_upGame->f_SetPreviewCrowd(l_oOpts.m_iPreviewCrowd);           // --anim-crowd
    if (!l_oOpts.m_strPreviewAnim.empty()) {   // --anim=<file>#<clip> (a developer/test option)
        const size_t l_nHash = l_oOpts.m_strPreviewAnim.rfind('#');
        std::string l_strAnimError;
        if (l_nHash == std::string::npos ||
            !m_upGame->f_PlayPreviewAnim(l_oOpts.m_strPreviewAnim.substr(0, l_nHash), l_oOpts.m_strPreviewAnim.substr(l_nHash + 1), l_strAnimError))
            std::fprintf(stderr, "[anim] --anim=%s: %s\n", l_oOpts.m_strPreviewAnim.c_str(),
                         l_nHash == std::string::npos ? "expected <file>#<clip>" : l_strAnimError.c_str());
    }
    if (!l_oOpts.m_strPreviewFx.empty()) {     // --fx=<file>#<effect> (a developer/test option)
        const size_t l_nHash = l_oOpts.m_strPreviewFx.rfind('#');
        std::string l_strFxError;
        if (l_nHash == std::string::npos ||
            !m_upGame->f_PlayPreviewFx(l_oOpts.m_strPreviewFx.substr(0, l_nHash), l_oOpts.m_strPreviewFx.substr(l_nHash + 1), l_strFxError))
            std::fprintf(stderr, "[fx] --fx=%s: %s\n", l_oOpts.m_strPreviewFx.c_str(),
                         l_nHash == std::string::npos ? "expected <file>#<effect>" : l_strFxError.c_str());
    }
    if (!l_oOpts.m_strPreviewMesh.empty()) {   // --mesh-test=<sprite> (a developer/test option)
        std::string l_strMeshError;
        if (!m_upGame->f_PlayPreviewMesh(l_oOpts.m_strPreviewMesh, l_strMeshError))
            std::fprintf(stderr, "[mesh] --mesh-test=%s: %s\n", l_oOpts.m_strPreviewMesh.c_str(), l_strMeshError.c_str());
    }

    // The UI: RmlUi on bgfx (view kViewUi), every screen bound to the game (game_ui.h).
    m_upRml = std::make_unique<cRmlUi>();
    m_upUi = std::make_unique<cGameUi>();
    if (!m_upRml->f_Init((int)cBgfxRenderer::m_uDesignW, (int)cBgfxRenderer::m_uDesignH, f_UiFontPath(m_strAssetDir), l_strError) ||
        !m_upUi->f_Init(m_upRml->f_Context(), m_upGame.get(), (fs::path(m_strAssetDir) / "ui").string(), l_strError)) {
        l_strError = "The game UI could not start:\n" + l_strError;
        f_Stop();
        return false;
    }
    m_strUiLanguage.clear();
    f_ApplyLanguageFont();
    return true;
}

void cGameSession::f_ReloadUi() {
    if (m_upUi) m_upUi->f_Reload();
}

// The UI font follows the game's language (text.json: "font" on desktop, "web_font" on the web).
void cGameSession::f_ApplyLanguageFont() {
    const toms::cLocale& l_oL = m_upGame->f_Locale();
    if (l_oL.f_LanguageCode() == m_strUiLanguage) return;
    m_strUiLanguage = l_oL.f_LanguageCode();
    const toms::sLanguageInfo* l_pInfo = nullptr;
    for (const auto& l_oLi : l_oL.f_Languages()) if (l_oLi.m_strCode == m_strUiLanguage) l_pInfo = &l_oLi;
    std::string l_strFile;
    if (l_pInfo && !l_pInfo->m_strFont.empty()) {
        fs::path l_oP(l_pInfo->m_strFont);
        l_strFile = (l_oP.is_absolute() ? l_oP : fs::path(m_strAssetDir) / l_oP).generic_string();
    }
    m_upUi->f_SetFontFamily(m_upRml->f_LanguageFont(m_strUiLanguage, l_strFile, l_pInfo ? l_pInfo->m_strWebFont : std::string()));
}

std::string cGameSession::f_UiFontPath(const std::string& l_strAssetDir) {
    return (fs::path(l_strAssetDir) / "fonts" / "NotoSansCJKtc-TOMS.otf").generic_string();
}

void cGameSession::f_Stop() {
    // Game never deletes its renderer (the old main called Renderer::destroy() by hand), so the
    // session frees it. Order: the UI (it points at Game and owns bgfx handles), Game, then the
    // renderer's GPU handles.
    if (m_upTitleScene) m_upTitleScene->f_Shutdown();   // its GPU buffers, while bgfx is up
    m_upTitleScene.reset();
    if (m_upBattleStage) m_upBattleStage->f_Shutdown();
    m_upBattleStage.reset();
    if (m_upTownStage) m_upTownStage->f_Shutdown();
    m_upTownStage.reset();
    if (m_upWalkStage) m_upWalkStage->f_Shutdown();
    m_upWalkStage.reset();
    m_spStageModels.reset();   // (the figures on the card, while bgfx is up)
    if (m_upUi) m_upUi->f_Shutdown();
    if (m_upRml) m_upRml->f_Shutdown();
    m_upUi.reset();
    m_upRml.reset();
    if (m_upGame) m_upGame->f_SetDownloads(nullptr);
    m_upGame.reset();
    if (m_upDownloads) m_upDownloads->f_Stop();   // the vfs hook off before it goes
    m_upDownloads.reset();
    if (m_pRenderer) {
        m_pRenderer->f_Destroy();
        delete m_pRenderer;
        m_pRenderer = nullptr;
    }
    if (m_oImgui.f_Ready()) m_oImgui.f_Shutdown();
}

// The design canvas for the screen (canvas.h): when the screen turns or the window changes shape, the renderer, the UI
// (its documents lay out again and match their @media rules) and the game (the camera) move to the new one at once.
void cGameSession::f_FitCanvas(uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    const toms::sCanvas l_oWant = m_uPinW && m_uPinH ? toms::sCanvas{m_uPinW, m_uPinH} : toms::f_CanvasFor(l_uDeviceW, l_uDeviceH);
    if (l_oWant == m_oCanvas) return;
    m_oCanvas = l_oWant;
    cBgfxRenderer::f_SetDesignSizeExact(l_oWant.m_uW, l_oWant.m_uH);
    if (m_upRml) m_upRml->f_SetDesignSize((int)l_oWant.m_uW, (int)l_oWant.m_uH);
    if (m_upGame) m_upGame->f_CanvasChanged();
    std::fprintf(stderr, "[toms] canvas %ux%u (%s)\n", l_oWant.m_uW, l_oWant.m_uH, l_oWant.f_Portrait() ? "portrait" : "landscape");
}

}  // namespace toms::next
