// game_session.cpp -- see game_session.h. The input block was ported from the old GLFW main
// (src/game/core/main.cpp, removed 2026-09-27; GLFW keys -> toms::next::Key).
#include "perf.h"   // toms::perf: the performance checker (F4)
#include "ui_names.h"     // toms::ui: the names the .rml / .rcss files use
#include "game_session.h"
#include "title_scene.h"
#include "battle_stage.h"

#include "bgfx_host.h"       // the F3 HUD: debug text, backend name, compute caps
#include "bgfx_renderer.h"
#include "game.h"
#include "game_ui.h"
#include "log.h"
#include "rml_ui.h"
#include "job_system.h"
#include "save_slots.h"
#include "vfs.h"
#include "downloads.h"   // the web's files downloaded when needed (docs/engine/26)

#include <RmlUi/Core.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <imgui.h>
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

struct sListDrag {   // a press on a scrollable list, which may become a drag (Session::f_Frame)
    Rml::ObserverPtr<Rml::Element> m_oList;
    float m_fFromY = 0.0f, m_fFromScroll = 0.0f;
    bool m_bMoved = false;
};
sListDrag g_oListDrag;

// Settings > Graphics (docs/engine/27) on a 3D camera: the picture's size, the light, the moon's shadows.
void f_ApplyGfx(const ::cGame& l_oG, uint32_t l_uW, uint32_t l_uH, cBattleStage::sCamera& l_oCam) {
    const toms::gfx::sResolved l_oGfx = l_oG.f_Gfx();
    l_oG.f_Gfx3DSize(l_uW, l_uH, l_oCam.m_uTargetW, l_oCam.m_uTargetH);
    l_oCam.m_bSimpleLight = l_oGfx.m_bSimpleLight;
    l_oCam.m_bShadows = l_oGfx.m_bShadows;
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
    f_LoadKeyMap();   // which keys walk and turn (data/keymap.json)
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
    // The 3D scene behind the title: the sea, or a model; without either the title is plain.
    bool l_bOcean = l_oOpts.m_strTitleScene == "ocean";
    if (l_oOpts.m_bTitleSceneInTurns && l_oOpts.m_strTitleScene.empty()) l_bOcean = f_NextTitleBackground() % 2 == 0;
    if (l_bOcean) {
        m_upTitleScene = std::make_unique<cTitleScene>();
        std::string l_strWhy;
        if (!m_upTitleScene->f_LoadOcean(l_strWhy)) {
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

void cGameSession::f_StartDownloads(const sSessionOptions& l_oOpts) {
#if defined(__EMSCRIPTEN__)
    // the web package's list (the core holds it); IndexedDB at /dlcache (main_sdl.cpp) keeps what was downloaded
    const std::string l_strListPath = m_upGame ? m_upGame->f_PathOf(toms::key::g_pszWebFiles) : std::string();
    const std::string l_strCache = "/dlcache";
    auto l_upSource = std::make_unique<toms::dl::cWebSource>();
    const bool l_bMaterialize = true;
    (void)l_oOpts;
#else
    if (l_oOpts.m_strStreamTest.empty()) return;   // the desktop reads every file from disk
    const std::string l_strListPath = l_oOpts.m_strStreamTest + "/web_files.json";
    // a scratch cache beside the saves, emptied at each start (every run starts from the core only): the pages' ASTC
    // copies are read from there, the rest from the repository's own files
    const std::string l_strCache = toms::f_DefaultSaveDir() + "/stream_cache";
    { std::error_code l_oEc; std::filesystem::remove_all(toms::f_VfsPath(l_strCache), l_oEc); }
    // a slow line, so the boxes show: 40 ms a file plus 2 MB a second (--stream-speed)
    const double l_dMbps = l_oOpts.m_dStreamMbPerSec > 0.0 ? l_oOpts.m_dStreamMbPerSec : 2.0;
    auto l_upSource = std::make_unique<toms::dl::cFolderSource>(l_oOpts.m_strStreamTest, l_dMbps >= 50.0 ? 0 : 40, l_dMbps * 1024 * 1024);
    const bool l_bMaterialize = false;   // the files are on disk already: only their arrival is waited for
#endif
    std::string l_strText;
    if (l_strListPath.empty() || !toms::f_VfsReadAll(l_strListPath, l_strText)) {
        std::fprintf(stderr, "[download] no file list at %s: every file is read from the package\n", l_strListPath.c_str());
        return;
    }
    toms::dl::sFileList l_oList;
    std::string l_strWhy;
    if (!l_oList.f_Parse(l_strText, &l_strWhy)) {
        std::fprintf(stderr, "[download] %s: %s\n", l_strListPath.c_str(), l_strWhy.c_str());
        return;
    }
    m_upDownloads = std::make_unique<toms::dl::cDownloads>();
    m_upDownloads->f_Start(std::move(l_oList), m_strAssetDir, l_strCache, std::move(l_upSource), l_bMaterialize);
    // Settings > Download format (docs/engine/26 §4.6): the pages in the saved format, when this GPU can use it
    const std::string& l_strFormat = m_upGame->f_Settings().m_strDownloadFormat;
#if !defined(__EMSCRIPTEN__)
    m_upGame->f_SetEmulatedFormatsAllowed(l_oOpts.m_bStreamAstc);   // the stream test: ASTC on Windows, unpacked by bgfx
#endif
    const bool l_bUsable = l_strFormat == toms::download_format::g_pszWebp ||
                           (m_pRenderer && m_pRenderer->f_SupportsTextureFormat(l_strFormat, m_upGame->f_EmulatedFormatsAllowed()));
    if (!l_bUsable) std::fprintf(stderr, "[download] this GPU cannot use %s: the pages come as WebP\n", l_strFormat.c_str());
    m_upDownloads->f_SetFormat(l_bUsable ? l_strFormat : std::string(toms::download_format::g_pszWebp));
#if defined(__EMSCRIPTEN__)
    if (m_bDlCacheReady) m_upDownloads->f_LoadCache();   // IndexedDB was read before the session started
#else
    m_upDownloads->f_LoadCache();
#endif
    m_upGame->f_SetDownloads(m_upDownloads.get());
}

void cGameSession::f_DownloadsCacheReady() {
    m_bDlCacheReady = true;
    if (m_upDownloads && !m_upDownloads->f_Ready()) m_upDownloads->f_LoadCache();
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
    if (m_upWalkStage) m_upWalkStage->f_Shutdown();
    m_upWalkStage.reset();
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

bool f_KeyFromName(const std::string& l_strN, eKey& l_eOut) {
    static const struct { const char* m_pszName; eKey m_eKey; } l_arrTable[] = {
        {toms::field::g_pszUp, eKey::Up}, {toms::field::g_pszDown, eKey::Down}, {toms::field::g_pszLeft, eKey::Left}, {toms::field::g_pszRight, eKey::Right},
        {toms::field::g_pszW, eKey::W}, {toms::field::g_pszA, eKey::A}, {toms::field::g_pszS, eKey::S}, {toms::field::g_pszD, eKey::D},
        {toms::field::g_pszEnter, eKey::Enter}, {toms::field::g_pszSpace, eKey::Space}, {toms::field::g_pszEsc, eKey::Escape}, {toms::field::g_pszTab, eKey::Tab},
        {toms::field::g_pszF1, eKey::F1}, {toms::field::g_pszF2, eKey::F2}, {toms::field::g_pszF4, eKey::F4}, {toms::field::g_pszCtrl, eKey::Ctrl}, {toms::field::g_pszPlus, eKey::Plus}, {toms::field::g_pszMinus, eKey::Minus}, {toms::field::g_pszF5, eKey::F5}, {toms::field::g_pszF7, eKey::F7}, {toms::field::g_pszF8, eKey::F8}, {toms::field::g_pszF9, eKey::F9},
        {toms::field::g_pszI, eKey::I}, {toms::field::g_pszB, eKey::B}, {toms::field::g_pszC, eKey::C}, {toms::field::g_pszQ, eKey::Q}, {toms::field::g_pszE, eKey::E},
        {toms::field::g_pszF, eKey::F}, {toms::field::g_pszG, eKey::G}, {toms::field::g_pszH, eKey::H},   // the battle: guard, super, the active
        {"1", eKey::Num1}, {"2", eKey::Num2}, {"3", eKey::Num3}, {"4", eKey::Num4}, {"5", eKey::Num5}, {"6", eKey::Num6},   // the top row
        {"7", eKey::Num7}, {"8", eKey::Num8}, {"9", eKey::Num9},
        {toms::field::g_pszKp1, eKey::Kp1}, {toms::field::g_pszKp2, eKey::Kp2}, {toms::field::g_pszKp3, eKey::Kp3},   // the numpad (docs/gameplay/29)
        {toms::field::g_pszKp4, eKey::Kp4}, {toms::field::g_pszKp5, eKey::Kp5}, {toms::field::g_pszKp6, eKey::Kp6},
        {toms::field::g_pszKp7, eKey::Kp7}, {toms::field::g_pszKp8, eKey::Kp8}, {toms::field::g_pszKp9, eKey::Kp9},
    };
    for (auto& l_oE : l_arrTable) if (l_strN == l_oE.m_pszName) { l_eOut = l_oE.m_eKey; return true; }
    return false;
}

// data/keymap.json "walk" -> each walking action's keys (the owner, 2026-12-02: "not hard code key to game UI button, make
// a key map file"). A name the table does not know is said once and left out.
void cGameSession::f_LoadKeyMap() {
    for (int l_iA = 0; l_iA < toms::walk_action::g_iCount; ++l_iA) {
        m_arrWalkKeys[(size_t)l_iA].clear();
        for (const std::string& l_strName : m_upGame->f_KeysOf(toms::field::g_pszWalk, toms::walk_action::g_arrAll[l_iA])) {
            eKey l_eK = eKey::Count;
            if (f_KeyFromName(l_strName, l_eK)) m_arrWalkKeys[(size_t)l_iA].push_back(l_eK);
            else std::fprintf(stderr, "[keymap] walk %s: no key named \"%s\" (data/keymap.json)\n", toms::walk_action::g_arrAll[l_iA], l_strName.c_str());
        }
        if (m_arrWalkKeys[(size_t)l_iA].empty())
            std::fprintf(stderr, "[keymap] walk %s has no key (data/keymap.json)\n", toms::walk_action::g_arrAll[l_iA]);
    }
}

bool cGameSession::f_KeyPressed(const sInputState& l_oIn, eKey l_eK) {
    const bool l_bNow = l_oIn.f_IsDown(l_eK);
    const bool l_bFired = l_bNow && !m_arrKeyWas[(size_t)l_eK];
    m_arrKeyWas[(size_t)l_eK] = l_bNow;
    return l_bFired;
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

// ---- one frame: update, then render -------------------------------------------------------------------------------
// Update: the game's clocks, then what the player did (keys, the pointer). Render: the frame's draw calls, in bgfx's
// views: they are only recorded here (bgfx's command buffer); the host's bgfx::frame() hands them to the GPU.
bool cGameSession::f_Frame(int l_iDtMs, const sInputState& l_oIn, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    if (!m_upGame) return true;
    m_pRenderer->f_SetDeviceSize(l_uDeviceW, l_uDeviceH);
    f_FitCanvas(l_uDeviceW, l_uDeviceH);
    // ---- update
    const auto l_oT0 = std::chrono::steady_clock::now();
    sAudio::f_SetSkipSounds(m_bNoDraw || m_upGame->f_ReplayJumping());   // no sound started where none is heard (Audio.h)
    m_upGame->f_SetNoVisuals(m_bNoDraw || m_upGame->f_ReplayJumping());  // nor what only draws (cBattleSystem::f_SetNoVisuals)
    if (m_upGame->f_Replaying()) {   // a run played back (docs/gameplay/34 §6.2): its own step, as many as its speed asks
        // A jump runs off screen: nothing drawn, no sound started (above), as many updates as fit in about 100 ms a frame,
        // with a waiting circle (f_RenderJumping). Playing: what fits in 30 ms.
        const bool l_bJump = m_upGame->f_ReplayJumping();
        const auto l_oBudget = std::chrono::milliseconds(l_bJump ? 100 : 30);
        if (l_bJump && !m_bJumpTimed) { m_bJumpTimed = true; m_oJumpT0 = l_oT0; m_iJumpUpdates = 0; }
        const int l_iWant = m_upGame->f_ReplayUpdatesWanted(l_iDtMs);
        for (int l_iK = 0; l_iK < l_iWant && m_upGame->f_Replaying() && (l_iK == 0 || std::chrono::steady_clock::now() - l_oT0 < l_oBudget); l_iK++) {
            f_UpdateGame(m_upGame->f_ReplayDtMs(), l_uDeviceW, l_uDeviceH);
            if (l_bJump) m_iJumpUpdates++;
        }
        if (m_bJumpTimed && !m_upGame->f_ReplayJumping()) {
            m_bJumpTimed = false;
            const long long l_llMs = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - m_oJumpT0).count();
            std::fprintf(stderr, "[replay] jumped %d updates in %lld ms\n", m_iJumpUpdates, l_llMs);
        }
    } else if (l_iDtMs > 0) f_UpdateGame(l_iDtMs, l_uDeviceW, l_uDeviceH);
    // auto-play's speed (docs/gameplay/34 §3): more game updates a frame, drawn once; an offscreen run (--sim, nothing
    // drawn) as many as fit in about 30 ms, so the window still answers
    for (int l_iK = 1; l_iDtMs > 0 && m_upGame->f_AutoRunning() &&
                       (m_bNoDraw ? std::chrono::steady_clock::now() - l_oT0 < std::chrono::milliseconds(30) : l_iK < (int)std::lround(m_upGame->f_AutoSpeed()));
         l_iK++)
        f_UpdateGame(l_iDtMs, l_uDeviceW, l_uDeviceH);
    const bool l_bKeepRunning = f_ReadKeys(l_oIn, l_iDtMs);
    if (!m_upGame->f_Replaying()) f_ReadPointer(l_oIn);   // (a replay's game is not the player's)
    if (m_bNoDraw) {   // an offscreen run: the UI laid out, nothing drawn
        f_LayoutUi(l_iDtMs, l_uDeviceW, l_uDeviceH);
        return l_bKeepRunning;
    }
    if (m_upGame->f_ReplayJumping()) {   // a replay's jump, off screen: the waiting circle only
        f_LayoutUi(l_iDtMs, l_uDeviceW, l_uDeviceH);
        f_RenderJumping(l_iDtMs, l_oIn, l_uDeviceW, l_uDeviceH);
        return l_bKeepRunning;
    }
    // ---- render
    f_Render(l_iDtMs, l_oIn, l_uDeviceW, l_uDeviceH);
    return l_bKeepRunning;
}

// ---- update: the keys -------------------------------------------------------------------------------------------------
// Each key is read once a frame at most: f_KeyPressed is an edge (it keeps the key's state), so the same key read twice
// would only fire the first time. Which keys are read depends on the screen (the title, the game, a download's box).

cGameSession::sFrameKeys cGameSession::f_FrameKeys(const sInputState& l_oIn) {
    sFrameKeys l_oK;
    // "(Press any key to continue)" after a win means any key: one that just went down, read before the edge
    // triggers below take their state (it changes none of it).
    for (size_t l_nK = 0; l_nK < (size_t)eKey::Count; l_nK++)
        if (l_oIn.f_IsDown((eKey)l_nK) && !m_arrKeyWas[l_nK] && (eKey)l_nK != eKey::F3 && (eKey)l_nK != eKey::F4 &&
            (eKey)l_nK != eKey::Ctrl && (eKey)l_nK != eKey::Plus && (eKey)l_nK != eKey::Minus) l_oK.m_bAny = true;
    l_oK.m_bUp    = f_KeyPressed(l_oIn, eKey::Up)    || f_KeyPressed(l_oIn, eKey::W);
    l_oK.m_bDown  = f_KeyPressed(l_oIn, eKey::Down)  || f_KeyPressed(l_oIn, eKey::S);
    l_oK.m_bLeft  = f_KeyPressed(l_oIn, eKey::Left)  || f_KeyPressed(l_oIn, eKey::A);
    l_oK.m_bRight = f_KeyPressed(l_oIn, eKey::Right) || f_KeyPressed(l_oIn, eKey::D);
    l_oK.m_bEnter = f_KeyPressed(l_oIn, eKey::Enter);
    l_oK.m_bSpace = f_KeyPressed(l_oIn, eKey::Space);
    l_oK.m_bEsc   = f_KeyPressed(l_oIn, eKey::Escape);
    return l_oK;
}

bool cGameSession::f_ReadKeys(const sInputState& l_oIn, int l_iDtMs) {
    cGame& l_oG = *m_upGame;
    const sFrameKeys l_oK = f_FrameKeys(l_oIn);
    f_KeysAnywhere(l_oIn, l_iDtMs);
    bool l_bKeepRunning = true;
    if (l_oG.f_TitleOpen() && !l_oG.f_ReplayBrowsing()) l_bKeepRunning = f_KeysTitle(l_oK);   // (the list of runs: its own keys)
    // A screen opened by this frame's key (Enter on the System tab's Store row) does not also take
    // that key: the store only reads keys when it was already open at the start of the frame.
    const bool l_bStoreWasOpen = l_oG.f_StoreModal();
    // While the web downloads a floor's or a battle's files (docs/engine/26 §4.2) the game takes no keys: only the box's
    // buttons (Retry / Back to the title), through the UI.
    // a replay or the tuning pause: the game is not the player's (only the keys above: F9, F7, ...)
    if (!l_oG.f_TitleOpen() && !l_oG.f_FileGateOn() && !l_oG.f_Replaying() && !l_oG.f_TunePaused()) {
        f_KeysMenus(l_oIn, l_oK);
        f_KeysWalk(l_oIn);
        f_KeysConfirm(l_oK);
        f_KeysBattle(l_oIn, l_oK);
        f_KeysScreens(l_oIn, l_oK, l_bStoreWasOpen);
    }
    return l_bKeepRunning;
}

// The debug keys, on every screen (each switched on in debug.json) and the UI files watched
void cGameSession::f_KeysAnywhere(const sInputState& l_oIn, int l_iDtMs) {
    cGame& l_oG = *m_upGame;
    if (f_KeyPressed(l_oIn, eKey::F5) && l_oG.f_DebugOn(toms::field::g_pszF5UiReload)) m_upUi->f_Reload();              // re-read assets/media/ui/*.rml/.rcss
    if (m_bWatchUi && (m_iUiWatchMs += std::max(l_iDtMs, 1)) >= 500) {   // hot reload: a saved .rml / .rcss shows at once
        m_iUiWatchMs = 0;
        const std::string l_strChanged = m_upUi->f_ReloadIfChanged();
        if (!l_strChanged.empty()) l_oG.f_ShowNotice("UI reloaded: " + l_strChanged);
    }
    if (f_KeyPressed(l_oIn, eKey::F8) && l_oG.f_DebugOn(toms::field::g_pszF8UiInspector)) m_upRml->f_ToggleDebugger();     // RmlUi's element/style inspector
    if (f_KeyPressed(l_oIn, eKey::F7) && l_oG.f_DebugOn(toms::field::g_pszF7AutoPlay)) l_oG.f_AutoPanelShown() = !l_oG.f_AutoPanelShown();   // the Auto-play panel (docs/gameplay/34 §3.5)
    if (f_KeyPressed(l_oIn, eKey::F9) && l_oG.f_DebugOn(toms::field::g_pszF9TunePause)) l_oG.f_ToggleTunePause();   // the fight paused, its monsters tuned (34 §6.3)
    if (f_KeyPressed(l_oIn, eKey::F4) && l_oG.f_DebugOn(toms::field::g_pszF4Perf)) l_oG.f_SetPerfShown(!l_oG.f_PerfShown());   // the performance checker
    {   // Ctrl + / Ctrl -: its text larger / smaller (each key read once a frame: f_KeyPressed is an edge)
        const bool l_bPlus = f_KeyPressed(l_oIn, eKey::Plus), l_bMinus = f_KeyPressed(l_oIn, eKey::Minus);
        if (l_oG.f_PerfShown() && l_oIn.f_IsDown(eKey::Ctrl) && (l_bPlus || l_bMinus)) m_oPerfWindow.f_StepFont(l_bPlus ? 1 : -1);
    }
    if (f_KeyPressed(l_oIn, eKey::F3) && l_oG.f_DebugOn(toms::field::g_pszF3Hud)) {   // the HUD
        m_bShowHud = !m_bShowHud;
        f_BgfxHostSetHud(m_bShowHud);
    }
}

// The title's menu. False: Escape on its first page (quit).
bool cGameSession::f_KeysTitle(const sFrameKeys& l_oK) {
    cGame& l_oG = *m_upGame;
    if (l_oK.m_bUp)    l_oG.f_TitleMove(0, -1);
    if (l_oK.m_bDown)  l_oG.f_TitleMove(0,  1);
    if (l_oK.m_bLeft)  l_oG.f_TitleMove(-1, 0);
    if (l_oK.m_bRight) l_oG.f_TitleMove( 1, 0);
    if (l_oK.m_bEnter || l_oK.m_bSpace) l_oG.f_TitleConfirm();
    if (l_oK.m_bEsc) {
        if (l_oG.f_Title().f_Page() == toms::eTitlePage::Menu) return false;
        l_oG.f_TitleCancel();
    }
    return true;
}

// The debug windows (F1, F2), Escape (back / the player menu), Tab (the stage list), the menu's tabs (Q / E, C)
void cGameSession::f_KeysMenus(const sInputState& l_oIn, const sFrameKeys& l_oK) {
    cGame& l_oG = *m_upGame;
    if (f_KeyPressed(l_oIn, eKey::F1) && l_oG.f_DebugOn(toms::field::g_pszF1DebugWindow)) m_bShowDebugOverlay = !m_bShowDebugOverlay;
    if (f_KeyPressed(l_oIn, eKey::F2) && l_oG.f_DebugOn(toms::field::g_pszF2StylingSpike)) m_bShowStylingSpike = !m_bShowStylingSpike;
    if (l_oK.m_bEsc) {
        if (l_oG.f_MiniGameOpen()) l_oG.f_CloseMiniGame();
        else if (l_oG.f_EndingActive()) l_oG.f_DismissEndingScreen();
        else if (l_oG.f_NoticeOpen()) l_oG.f_DismissNotice();
        else if (l_oG.f_StoreModal()) l_oG.f_StoreKey(27);
        else if (l_oG.f_StairsConfirmOpen()) l_oG.f_CancelStageTransition();
        else if (l_oG.f_StageSelectOpen()) l_oG.f_CloseStageSelect();
        else if (l_oG.f_PlayerMenuOpen()) l_oG.f_PlayerMenuBack();
        else if (!l_oG.f_ModalActive()) { l_oG.f_CancelWalk(); l_oG.f_OpenPlayerMenu(); }
    }
    if (f_KeyPressed(l_oIn, eKey::Tab)) {
        if (l_oG.f_PlayerMenuOpen()) l_oG.f_PlayerMenuTab(1);
        else if (l_oG.f_StageSelectOpen()) l_oG.f_CloseStageSelect();
        else if (!l_oG.f_ModalActive()) l_oG.f_OpenStageSelect();
    }
    if (l_oG.f_PlayerMenuOpen() && f_KeyPressed(l_oIn, eKey::Q)) l_oG.f_PlayerMenuTab(-1);
    if (l_oG.f_PlayerMenuOpen() && f_KeyPressed(l_oIn, eKey::E)) l_oG.f_PlayerMenuTab(1);
    if (f_KeyPressed(l_oIn, eKey::C)) {   // the Status tab (closes the menu when it is already there)
        using Tab = ::cGame::eMenuTab;
        if (l_oG.f_PlayerMenuOpen() && l_oG.f_PlayerMenuTab() == Tab::Status) l_oG.f_ClosePlayerMenu();
        else if (l_oG.f_PlayerMenuOpen() || !l_oG.f_ModalActive()) { l_oG.f_CancelWalk(); l_oG.f_OpenPlayerMenu((int)Tab::Status); }
    }
}

// The walking actions' keys: data/keymap.json "walk" (m_arrWalkKeys, toms::walk_action's order). The steps go
// f_SetMoveHeldX / Y (held: they repeat, level state, not edge); a key just pressed lights its action's button and turns
// the turns. (The menus' own keys stay theirs: the menu's Q / E switch its tabs.)
void cGameSession::f_KeysWalk(const sInputState& l_oIn) {
    cGame& l_oG = *m_upGame;
    enum { eFORWARD, eBACK, eLEFT, eRIGHT, eTURN_LEFT, eTURN_RIGHT };
    auto l_fnHeld = [&](int l_iA) {
        for (eKey l_eK : m_arrWalkKeys[(size_t)l_iA]) if (l_oIn.f_IsDown(l_eK)) return true;
        return false;
    };
    int l_iPadDx = 0, l_iPadDy = 0;   // a step arrow on the screen held down counts as its key (phones)
    l_oG.f_FpPadHeldDir(l_iPadDx, l_iPadDy);
    l_oG.f_SetMoveHeldY(l_fnHeld(eFORWARD) ? -1 : l_fnHeld(eBACK) ? 1 : l_iPadDy);
    l_oG.f_SetMoveHeldX(l_fnHeld(eLEFT) ? -1 : l_fnHeld(eRIGHT) ? 1 : l_iPadDx);
    if (l_oG.f_PlayerMenuOpen() || l_oG.f_ModalActive()) return;
    for (int l_iA = 0; l_iA < toms::walk_action::g_iCount; ++l_iA) {
        bool l_bPressed = false;
        for (eKey l_eK : m_arrWalkKeys[(size_t)l_iA]) l_bPressed = l_bPressed || f_KeyPressed(l_oIn, l_eK);
        if (l_bPressed) l_oG.f_FpPadAction(toms::walk_action::g_arrAll[l_iA]);
    }
}

// The talk's choices (up / down), "press any key" after a win, and Enter / Space: what it means on the screen now
void cGameSession::f_KeysConfirm(const sFrameKeys& l_oK) {
    cGame& l_oG = *m_upGame;
    if (l_oG.f_InDialogueFlag()) {
        if (l_oK.m_bUp)   l_oG.f_DlgMoveSel(-1);
        if (l_oK.m_bDown) l_oG.f_DlgMoveSel(1);
    }
    if (l_oG.f_CombatWon() && l_oK.m_bAny && !(l_oK.m_bEnter || l_oK.m_bSpace)) l_oG.f_DismissVictory();   // any key, as it says
    if (!(l_oK.m_bEnter || l_oK.m_bSpace)) return;
    if (l_oG.f_EndingActive()) { if (!l_oG.f_Rebirth()) l_oG.f_DismissEndingScreen(); }
    else if (l_oG.f_NoticeOpen()) l_oG.f_DismissNotice();
    else if (l_oG.f_PlayerMenuOpen()) l_oG.f_PlayerMenuActivate();
    else if (l_oG.f_StairsConfirmOpen()) l_oG.f_ConfirmStageTransition();
    else if (l_oG.f_MiniGameOpen()) l_oG.f_MiniGameTap();
    else if (l_oG.f_CombatWon()) l_oG.f_DismissVictory();
    else if (l_oG.f_CombatActive()) l_oG.f_BattleTapAttack();
    else if (l_oG.f_InDialogueFlag()) l_oG.f_ChooseDialogue(l_oG.f_DialogueSel());
    else l_oG.f_Interact();
}

// The battle: guard (F), the cells or the target (the arrows), the super (G), the active (H)
void cGameSession::f_KeysBattle(const sInputState& l_oIn, const sFrameKeys& l_oK) {
    cGame& l_oG = *m_upGame;
    if (f_KeyPressed(l_oIn, eKey::F) && l_oG.f_CombatActive()) l_oG.f_BattleTapDefense();
    if (l_oG.f_BattleCellsOn()) {   // the arrows move the hero between the cells (docs/gameplay/19 §2.1); a monster is targeted by tapping it
        if (l_oK.m_bLeft || l_oK.m_bRight) l_oG.f_BattleStepCell(l_oK.m_bLeft ? -1 : 1, 0);
        if (l_oK.m_bUp || l_oK.m_bDown) l_oG.f_BattleStepCell(0, l_oK.m_bUp ? -1 : 1);
    } else if (l_oG.f_CombatActive() && (l_oK.m_bLeft || l_oK.m_bRight)) {
        l_oG.f_BattleCycleTarget(l_oK.m_bLeft ? -1 : 1);   // the target
    }
    if (f_KeyPressed(l_oIn, eKey::G) && l_oG.f_CombatActive()) l_oG.f_BattleTapSuper();
    if (f_KeyPressed(l_oIn, eKey::H) && l_oG.f_CombatActive()) l_oG.f_BattleTapActive();
}

// The bag (I), the store (B), the player menu's arrows, the store's keys
void cGameSession::f_KeysScreens(const sInputState& l_oIn, const sFrameKeys& l_oK, bool l_bStoreWasOpen) {
    cGame& l_oG = *m_upGame;
    if (f_KeyPressed(l_oIn, eKey::I)) l_oG.f_ToggleInventory();
    if (f_KeyPressed(l_oIn, eKey::B) && !l_oG.f_ModalActive()) l_oG.f_OpenStore();
    if (l_oG.f_PlayerMenuOpen()) {
        if (l_oK.m_bUp)    l_oG.f_PlayerMenuMove(0, -1);
        if (l_oK.m_bDown)  l_oG.f_PlayerMenuMove(0,  1);
        if (l_oK.m_bLeft)  l_oG.f_PlayerMenuMove(-1, 0);
        if (l_oK.m_bRight) l_oG.f_PlayerMenuMove( 1, 0);
    }
    if (l_oG.f_StoreModal() && l_bStoreWasOpen) {
        for (int l_iK = 0; l_iK < 9; ++l_iK)
            if (f_KeyPressed(l_oIn, (eKey)((int)eKey::Num1 + l_iK))) l_oG.f_StoreKey((char)('1' + l_iK));
        if (l_oK.m_bEnter) l_oG.f_StoreKey(13);
        if (l_oK.m_bLeft)  l_oG.f_StoreKey(263);
        if (l_oK.m_bRight) l_oG.f_StoreKey(262);
    }
}

// ---- update: the pointer ----------------------------------------------------------------------------------------------
// The UI first (design space). A press that lands on no UI element -- the HUD is pointer-events: none except its
// buttons -- goes on to the map (Game::f_HandleTouch).
void cGameSession::f_ReadPointer(const sInputState& l_oIn) {
    cGame& l_oG = *m_upGame;
    Rml::Context* l_pCtx = m_upRml->f_Context();
    float l_fBx = 0, l_fBy = 0;
    const bool l_bOnGame = l_oIn.m_bHasMouse && m_pRenderer->f_DeviceToDesign(l_oIn.m_fMouseX, l_oIn.m_fMouseY, l_fBx, l_fBy);
    if (l_bOnGame) l_pCtx->ProcessMouseMove((int)l_fBx, (int)l_fBy, 0);
    f_PointerToBattle(l_oIn, l_bOnGame, l_fBx, l_fBy);
    f_DragList(l_oIn, l_bOnGame, l_fBy);
    // A won battle waiting for "(press any key or click anywhere)": any mouse button, anywhere in the window (the
    // canvas, the bands beside it where the 3D stage is), goes on at once, before the UI sees the press; the UI
    // gets neither that press nor its release, so letting go clicks nothing on the screen that comes next (the
    // owner 2026-11-11: a click on the screen left it waiting).
    const bool l_bAnyButton = l_oIn.m_bMouseLeft || l_oIn.m_bMouseRight || l_oIn.m_bMouseMiddle;
    if (l_bAnyButton && !m_bAnyButtonWasDown && l_oG.f_CombatWon()) {
        l_oG.f_DismissVictory();
        m_bSwallowPress = true;
    }
    m_bAnyButtonWasDown = l_bAnyButton;
    if (m_bSwallowPress) {
        if (!l_bAnyButton) m_bSwallowPress = false;
    } else if (l_oIn.m_bMouseLeft && !m_bMouseWasDown && m_bDebugUi && ImGui::GetIO().WantCaptureMouse) {
        m_bMousePressFree = false;   // on an ImGui window (F1, Debug: gameplay): neither the UI nor the floor gets it
    } else if (l_oIn.m_bMouseLeft && !m_bMouseWasDown) {
        const bool l_bFree = l_pCtx->ProcessMouseButtonDown(0, 0);
        m_bMousePressFree = l_bFree && l_bOnGame && !l_oG.f_FileGateOn();
        if (m_bMousePressFree) l_oG.f_HandleTouch(l_fBx, l_fBy, 0);
    } else if (!l_oIn.m_bMouseLeft && m_bMouseWasDown) {
        l_pCtx->ProcessMouseButtonUp(0, 0);
        if (m_bMousePressFree) l_oG.f_HandleTouch(l_fBx, l_fBy, 2);
        m_bMousePressFree = false;
    }
    if (l_oIn.m_fWheel != 0) l_pCtx->ProcessMouseWheel(-l_oIn.m_fWheel, 0);
    m_bMouseWasDown = l_oIn.m_bMouseLeft;
}

// The battle's own plays read the pointer themselves (touch_play.h), but not a press on a button
void cGameSession::f_PointerToBattle(const sInputState& l_oIn, bool l_bOnGame, float l_fBx, float l_fBy) {
    cGame& l_oG = *m_upGame;
    if (l_bOnGame) {
        int l_iPhase = l_oIn.m_bMouseLeft ? (m_bMouseWasDown ? 1 : 0) : (m_bMouseWasDown ? 2 : -1);
        if (l_iPhase == 0 && !l_oG.f_FreePlayRunning())   // (a free mode's "anywhere" means a button too: 17 §5)
            for (Rml::Element* l_pE = m_upRml->f_Context()->GetHoverElement(); l_pE; l_pE = l_pE->GetParentNode())
                if (l_pE->IsClassSet(toms::ui::g_pszBtn)) { l_iPhase = -1; break; }
        if (l_iPhase >= 0 && !l_oG.f_FileGateOn()) l_oG.f_BattlePointer(l_iPhase, l_fBx, l_fBy);
        if (l_iPhase >= 0) { m_fLastBx = l_fBx; m_fLastBy = l_fBy; }
    } else if (l_oIn.m_bHasMouse && m_bMouseWasDown && !l_oG.f_FileGateOn()) {
        // a drag that left the game's picture (the bars beside it): its moves and its release still reach the battle,
        // at the last point inside, so a swipe let go out there is not lost (the owner, 2026-12-03)
        l_oG.f_BattlePointer(l_oIn.m_bMouseLeft ? 1 : 2, m_fLastBx, m_fLastBy);
    }
}

// A list follows a drag (RmlUi scrolls by the wheel and the scrollbar only; a finger has neither; 17 I4). A press on a
// scrollable list may become a drag; once it moved, the list follows and the press is no click on a row.
void cGameSession::f_DragList(const sInputState& l_oIn, bool l_bOnGame, float l_fBy) {
    Rml::Context* l_pCtx = m_upRml->f_Context();
    if (l_oIn.m_bMouseLeft && !m_bMouseWasDown) {
        g_oListDrag = sListDrag{};
        Rml::Element* l_pHover = l_bOnGame ? l_pCtx->GetHoverElement() : nullptr;
        bool l_bOnBar = false;
        for (Rml::Element* l_pE = l_pHover; l_pE; l_pE = l_pE->GetParentNode()) l_bOnBar = l_bOnBar || l_pE->GetTagName().rfind("scrollbar", 0) == 0;
        if (Rml::Element* l_pList = l_pHover && !l_bOnBar ? l_pHover->GetClosestScrollableContainer() : nullptr) {
            g_oListDrag.m_oList = l_pList->GetObserverPtr();
            g_oListDrag.m_fFromY = l_fBy;
            g_oListDrag.m_fFromScroll = l_pList->GetScrollTop();
        }
    } else if (l_oIn.m_bMouseLeft && g_oListDrag.m_oList && l_bOnGame) {
        const float l_fDy = l_fBy - g_oListDrag.m_fFromY;
        if (std::fabs(l_fDy) >= 10.0f) g_oListDrag.m_bMoved = true;
        if (g_oListDrag.m_bMoved) g_oListDrag.m_oList->SetScrollTop(g_oListDrag.m_fFromScroll - l_fDy);
    } else if (!l_oIn.m_bMouseLeft && m_bMouseWasDown && g_oListDrag.m_bMoved) {
        l_pCtx->ProcessMouseMove(-10000, -10000, 0);   // off everything, so letting go clicks nothing
    }
}

namespace {

// The design canvas inside the window (letterboxed): the device size and the canvas's rectangle in it
struct sViewFit { glm::vec2 m_v2Device{0.0f}; glm::vec4 m_v4Canvas{0.0f}; };

// The floor's camera for the 3D stage: the game's, its lights (the stairs', the nearest first) and its fog
// (docs/gameplay/28_STAGE_FOG.md), with Settings > Graphics (docs/engine/27)
cBattleStage::sCamera f_WalkCamera(cGame& l_oG, const cGame::sWalk3DCamera& l_oWc, int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    cBattleStage::sCamera l_oCam;
    l_oCam.m_v3Eye = l_oWc.m_v3Eye;
    l_oCam.m_v3Look = l_oWc.m_v3Look;
    l_oCam.m_fFovYDeg = l_oWc.m_fFovYDeg;
    l_oCam.m_v4SeeThrough = l_oWc.m_v4SeeThrough;   // the walls hiding the first-person hero (docs/gameplay/29)
    l_oCam.m_fSeeThroughAlpha = l_oWc.m_fSeeThroughAlpha;
    l_oCam.m_bLight = l_oG.f_Battle3DLight();   // Settings > 3D battle: light: no point lights here either
    f_ApplyGfx(l_oG, l_uDeviceW, l_uDeviceH, l_oCam);
    const toms::gfx::sResolved l_oGfx = l_oG.f_Gfx();
    for (const cGame::sBattle3DLight& l_oL : l_oG.f_Walk3DLights()) {
        if ((int)l_oCam.m_vPoints.size() >= l_oGfx.m_iStairLights) break;   // Settings > Graphics > Stair lights
        l_oCam.m_vPoints.push_back({l_oL.m_v3Pos, l_oL.m_v3Color, l_oL.m_fIntensity, l_oL.m_fRange});
    }
    const cGame::sWalk3DFog l_oWf = l_oG.f_Walk3DFog(l_iDtMs / 1000.0f);
    cBattleStage::sCamera::sFog& l_oFog = l_oCam.m_oFog;
    l_oFog.m_bOn = l_oWf.m_bOn;
    l_oFog.m_bCheap = l_oWf.m_bCheap || l_oGfx.m_bSimpleFog;   // Settings > Graphics > Fog: simple
    l_oFog.m_v2Center = l_oWf.m_v2Center;
    l_oFog.m_fClear = l_oWf.m_fClear;
    l_oFog.m_fFade = l_oWf.m_fFade;
    l_oFog.m_fSeenBright = l_oWf.m_fSeenBright;
    l_oFog.m_v3Color = l_oWf.m_v3Color;
    l_oFog.m_iW = l_oWf.m_iW;
    l_oFog.m_iH = l_oWf.m_iH;
    l_oFog.m_iVersion = l_oWf.m_iVersion;
    l_oFog.m_pSeen = l_oWf.m_pSeen;
    return l_oCam;
}

// The instanced walls (docs/gameplay/24 §8.2): chosen again only when the hero moves, turns, or the view or the window
// changes, for where the camera is and where it is easing to (a little wider: the path between)
void f_CullWalkWalls(cBattleStage& l_oStage, cGame& l_oG, const cGame::sWalk3DCamera& l_oWc, const cBattleStage::sCamera& l_oCam,
                     uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    const uint64_t l_u64Key = (l_oWc.m_u64PoseKey ^ ((uint64_t)l_uDeviceW << 40) ^ ((uint64_t)l_uDeviceH << 20)) | 1u;
    if (l_oStage.f_WallsNeedCull(l_u64Key)) {
        cBattleStage::sCamera l_oGo = l_oCam;
        l_oGo.m_v3Eye = l_oWc.m_v3EyeTarget;
        l_oGo.m_v3Look = l_oWc.m_v3LookTarget;
        std::vector<glm::mat4> l_vViews;   // (stage3d.json "cull" "view" off: every wall)
        if (l_oG.f_Walk3DCullView())
            l_vViews = {cBattleStage::f_ViewProj(l_oCam, l_uDeviceW, l_uDeviceH, 8.0f), cBattleStage::f_ViewProj(l_oGo, l_uDeviceW, l_uDeviceH, 8.0f)};
        l_oStage.f_CullWalls(l_u64Key, l_vViews);
        toms::perf::f_Count(toms::perf::counter::g_pszWalk3DWallCulls, 1);
    }
    if (l_oStage.f_WallPiecesShown() >= 0)
        toms::perf::f_Count(toms::perf::counter::g_pszWalk3DWallPieces, l_oStage.f_WallPiecesShown());
}

sViewFit f_Fit(uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    const auto l_oVp = cBgfxRenderer::f_ComputeAspectFitViewport(l_uDeviceW, l_uDeviceH, cBgfxRenderer::m_uDesignW, cBgfxRenderer::m_uDesignH);
    sViewFit l_oFit;
    l_oFit.m_v2Device = glm::vec2((float)l_uDeviceW, (float)l_uDeviceH);
    l_oFit.m_v4Canvas = glm::vec4(l_oVp.m_fX, l_oVp.m_fY, l_oVp.m_fWidth, l_oVp.m_fHeight);
    return l_oFit;
}

}  // namespace

// ---- render -----------------------------------------------------------------------------------------------------------
// In bgfx's views, back to front: the 3D scene of the screen (the title's, the battle's stage or the floor; one at most),
// the game's sprites, the UI, ImGui, the HUD.
void cGameSession::f_Render(int l_iDtMs, const sInputState& l_oIn, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    cGame& l_oG = *m_upGame;
    if (m_bDebugUi) f_BuildDebugWindows(l_iDtMs, l_oIn, l_uDeviceW, l_uDeviceH);   // built now, drawn over everything
    toms::perf::cProfiler::f_Get().f_SetShown(l_oG.f_PerfShown());
    // The title's 3D scene: its own views, run between the screen clear and the sprites.
    const bool l_bScene = m_upTitleScene && l_oG.f_TitleOpen();
    if (l_bScene) { toms::perf::cScope l_oP(toms::perf::section::g_pszRenderTitleScene); m_upTitleScene->f_Draw(l_iDtMs / 1000.0, l_uDeviceW, l_uDeviceH); }
    const sSceneShown l_oBattle = f_RenderBattleStage(l_bScene, l_iDtMs, l_uDeviceW, l_uDeviceH);
    const sSceneShown l_oWalk = f_RenderWalkStage(l_bScene || l_oBattle.m_bShown, l_iDtMs, l_uDeviceW, l_uDeviceH);
    // the next scene still on its way (the floor's model, the battle's stage): after a moment, the loading circle
    l_oG.f_SetSceneLoading(l_oWalk.m_bComing || l_oBattle.m_bComing, l_iDtMs);
    m_pRenderer->f_SetSceneViews(cTitleScene::m_u16FirstView, l_bScene ? m_upTitleScene->f_ViewCount()
                                 : l_oBattle.m_bShown ? m_upBattleStage->f_ViewCount() : l_oWalk.m_bShown ? m_upWalkStage->f_ViewCount() : 0);
    if (m_upUi) m_upUi->f_SetTitleScene(l_bScene);
    l_oG.f_Draw();   // the world -> BgfxRenderer::end(): views kViewClear + kViewGame
    {
        toms::perf::cScope l_oP(toms::perf::section::g_pszRenderStageSprites);
        if (l_oBattle.m_bShown) m_upBattleStage->f_DrawSprites(m_pRenderer->f_WorldGroups());   // the fighters' sprites, in the 3D scene
        if (l_oWalk.m_bShown) m_upWalkStage->f_DrawSprites(m_pRenderer->f_WorldGroups());       // the map's sprites, standing on the floor
    }
    f_RenderUi(l_iDtMs, l_uDeviceW, l_uDeviceH);   // the UI over it, under ImGui
    if (m_bDebugUi) { toms::perf::cScope l_oP(toms::perf::section::g_pszRenderImgui); m_oImgui.f_Render(cBgfxRenderer::m_u16ViewOverlay); }
    f_DrawHud();
}

void cGameSession::f_RenderJumping(int l_iDtMs, const sInputState& l_oIn, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    m_pRenderer->begin();   // nothing in it: the screen cleared
    m_pRenderer->end();
    if (!m_bDebugUi) return;
    cImGuiBgfx::sInput l_oMi;
    l_oMi.m_fMouseX = l_oIn.m_fMouseX; l_oMi.m_fMouseY = l_oIn.m_fMouseY; l_oMi.m_bHasMouse = l_oIn.m_bHasMouse;
    l_oMi.m_arrMouseDown[0] = l_oIn.m_bMouseLeft; l_oMi.m_arrMouseDown[1] = l_oIn.m_bMouseRight; l_oMi.m_arrMouseDown[2] = l_oIn.m_bMouseMiddle;
    m_oImgui.f_NewFrame(l_uDeviceW, l_uDeviceH, l_iDtMs / 1000.0f, l_oMi);
    m_upGame->f_ApplyUiSettings();   // (ImGui's size and style, as every frame)
    m_upGame->f_DrawReplayBar((float)l_uDeviceW, (float)l_uDeviceH);   // (the game's own bar; the battle editor has its own)
    m_upGame->f_DrawReplayJumping((float)l_uDeviceW, (float)l_uDeviceH);
    m_oImgui.f_Render(cBgfxRenderer::m_u16ViewOverlay);
}

// ImGui's windows this frame: F1, F2, System > Debug: gameplay, F4 (same order as the old main)
void cGameSession::f_BuildDebugWindows(int l_iDtMs, const sInputState& l_oIn, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    cGame& l_oG = *m_upGame;
    cImGuiBgfx::sInput l_oMi;
    l_oMi.m_fMouseX = l_oIn.m_fMouseX; l_oMi.m_fMouseY = l_oIn.m_fMouseY; l_oMi.m_bHasMouse = l_oIn.m_bHasMouse;
    l_oMi.m_arrMouseDown[0] = l_oIn.m_bMouseLeft; l_oMi.m_arrMouseDown[1] = l_oIn.m_bMouseRight; l_oMi.m_arrMouseDown[2] = l_oIn.m_bMouseMiddle;
    l_oMi.m_fWheel = l_oIn.m_fWheel;
    m_oImgui.f_NewFrame(l_uDeviceW, l_uDeviceH, l_iDtMs / 1000.0f, l_oMi);
    l_oG.f_ApplyUiSettings();
    if (m_bShowDebugOverlay) l_oG.f_DrawDebugOverlay();
    l_oG.f_DrawGameplayDebug();   // System > Debug: gameplay (docs/gameplay/29 §2)
    l_oG.f_DrawAutoPanel();       // the Auto-play panel (F7; docs/gameplay/34 §3.5)
    l_oG.f_DrawReplayBar((float)l_uDeviceW, (float)l_uDeviceH);   // a run played back: its bar (34 §6.2)
    l_oG.f_DrawTuner();           // paused in a fight: its monsters tuned (34 §6.3)
    l_oG.f_SetStylingSpikeVisible(false);
    if (m_bShowStylingSpike) l_oG.f_DrawStylingSpike();
    if (l_oG.f_PerfShown()) m_oPerfWindow.f_Draw(toms::perf::cProfiler::f_Get());   // F4 (perf_window.h)
}

// The battle's 3D stage (battle_stage.h, docs/gameplay/21), in the scene's views; the game stands its 2D fighters on it.
// It is loaded in the background as soon as the floor is entered (cBattleStage::f_Request), so a battle opens at once;
// a battle before it is ready keeps no backdrop until it is (m_bComing). A slow device keeps the 3D stage, slow (the
// owner, 2026-11-14, Q94; Settings > 3D battle: light / off).
cGameSession::sSceneShown cGameSession::f_RenderBattleStage(bool l_bTitleScene, int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    cGame& l_oG = *m_upGame;
    sSceneShown l_oOut;
    const nlohmann::json* l_pStage = l_bTitleScene ? nullptr : l_oG.f_Battle3DStage();
    const nlohmann::json l_jFloorStage = l_oG.f_Battle3DStageForFloor();
    if (l_pStage || !l_jFloorStage.is_null()) {
        toms::perf::cScope l_oP(toms::perf::section::g_pszUpdateStage3D);
        if (!m_upBattleStage) m_upBattleStage = std::make_unique<cBattleStage>();
        m_upBattleStage->f_Request(l_pStage ? *l_pStage : l_jFloorStage, m_strAssetDir, m_bBattle3DWait);
    }
    if (m_upBattleStage) {
        toms::perf::cScope l_oP(toms::perf::section::g_pszUpdateStage3D);
        std::string l_strWhy;
        if (!m_upBattleStage->f_Poll(l_strWhy)) std::fprintf(stderr, "[battle3d] no 3D stage (the painted backdrop): %s\n", l_strWhy.c_str());
    }
    if (l_pStage && l_uDeviceW > 0 && l_uDeviceH > 0 && m_upBattleStage->f_ReadyFor(l_pStage->dump())) {
        toms::perf::cScope l_oP(toms::perf::section::g_pszRenderStageBattle);
        const sViewFit l_oFit = f_Fit(l_uDeviceW, l_uDeviceH);
        const cGame::sBattle3DCamera l_oGc = l_oG.f_Battle3DCamera(l_oFit.m_v2Device, l_oFit.m_v4Canvas);
        cBattleStage::sCamera l_oCam;
        l_oCam.m_v3Eye = l_oGc.m_v3Eye;
        l_oCam.m_v3Look = l_oGc.m_v3Look;
        l_oCam.m_fFovYDeg = l_oGc.m_fFovYDeg;
        l_oCam.m_fDim = l_oGc.m_fDim;
        l_oCam.m_fMoon = l_oGc.m_fMoon;
        l_oCam.m_bLight = l_oG.f_Battle3DLight();
        f_ApplyGfx(l_oG, l_uDeviceW, l_uDeviceH, l_oCam);   // Settings > Graphics (docs/engine/27)
        for (const cGame::sBattle3DLight& l_oL : l_oG.f_Battle3DLights())
            l_oCam.m_vPoints.push_back({l_oL.m_v3Pos, l_oL.m_v3Color, l_oL.m_fIntensity, l_oL.m_fRange});
        const glm::mat4 l_mat4Vp = m_upBattleStage->f_Draw(l_iDtMs / 1000.0f, l_uDeviceW, l_uDeviceH, l_oCam, l_oG.f_Battle3DShadows());
        l_oG.f_SetBattle3DView(true, l_mat4Vp, l_oFit.m_v2Device, l_oFit.m_v4Canvas);
        l_oOut.m_bShown = true;
    } else {
        l_oG.f_SetBattle3DView(false, glm::mat4(1.0f), glm::vec2(0.0f), glm::vec4(0.0f));
        if (m_upBattleStage) m_upBattleStage->f_HiddenFrame();
    }
    // A stage still on its way (loading): the battle shows no painted backdrop meanwhile (it would pop, then the stage).
    l_oOut.m_bComing = l_pStage && !l_oOut.m_bShown && !(m_upBattleStage && m_upBattleStage->f_Failed(l_pStage->dump()));
    l_oG.f_SetBattle3DComing(l_oOut.m_bComing);
    return l_oOut;
}

// Walking a floor in 3D (docs/gameplay/24; there is no 2D map): its model made and loaded as soon as the floor is
// entered, drawn while the walking scene is on the screen (the same views: never with the battle's stage or the
// title's scene). Scripted runs wait for it (their pictures never depend on the disk's speed).
cGameSession::sSceneShown cGameSession::f_RenderWalkStage(bool l_bOtherScene, int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    cGame& l_oG = *m_upGame;
    sSceneShown l_oOut;
    // (the game keeps the row and its key, made again only when the floor changes: no json made or turned to text a frame)
    static const nlohmann::json l_jNoWalk;
    const bool l_bTitle = m_upTitleScene && l_oG.f_TitleOpen();
    const nlohmann::json& l_jWalk = l_bTitle ? l_jNoWalk : l_oG.f_Walk3DStage();
    const std::string& l_strWalkKey = l_oG.f_Walk3DStageKey();
    if (!l_jWalk.is_null()) {
        if (!m_upWalkStage) m_upWalkStage = std::make_unique<cBattleStage>();
        {
            toms::perf::cScope l_oP(toms::perf::section::g_pszUpdateStage3D);
            m_upWalkStage->f_Request(l_jWalk, l_strWalkKey, m_strAssetDir, m_bBattle3DWait);
        }
        std::string l_strWhy;
        if (!m_upWalkStage->f_Poll(l_strWhy)) std::fprintf(stderr, "[walk3d] the floor cannot load: %s\n", l_strWhy.c_str());
        if (!l_bOtherScene && l_uDeviceW > 0 && l_uDeviceH > 0 && l_oG.f_WalkSceneShown() && m_upWalkStage->f_ReadyFor(l_strWalkKey)) {
            toms::perf::cScope l_oP(toms::perf::section::g_pszRenderStageWalk);
            const cGame::sWalk3DCamera l_oWc = l_oG.f_Walk3DCamera(l_iDtMs / 1000.0f);
            const cBattleStage::sCamera l_oCam = f_WalkCamera(l_oG, l_oWc, l_iDtMs, l_uDeviceW, l_uDeviceH);
            f_CullWalkWalls(*m_upWalkStage, l_oG, l_oWc, l_oCam, l_uDeviceW, l_uDeviceH);
            const glm::mat4 l_mat4Vp = m_upWalkStage->f_Draw(l_iDtMs / 1000.0f, l_uDeviceW, l_uDeviceH, l_oCam, l_oG.f_Walk3DShadows());
            const sViewFit l_oFit = f_Fit(l_uDeviceW, l_uDeviceH);
            l_oG.f_SetWalk3DView(true, l_mat4Vp, l_oFit.m_v2Device, l_oFit.m_v4Canvas);
            l_oOut.m_bShown = true;
        }
    }
    if (!l_oOut.m_bShown) l_oG.f_SetWalk3DView(false, glm::mat4(1.0f), glm::vec2(0.0f), glm::vec4(0.0f));
    l_oOut.m_bComing = !l_bOtherScene && !l_oOut.m_bShown && !l_jWalk.is_null() && l_oG.f_WalkSceneShown() &&
                       !(m_upWalkStage && m_upWalkStage->f_Failed(l_strWalkKey));
    return l_oOut;
}

// The UI (RmlUi): its data from the game, its animations, then its draw calls in the UI's view
void cGameSession::f_UpdateGame(int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    m_upGame->f_Update(l_iDtMs);
    for (int l_iPass = 0; l_iPass < 3 && m_upGame->f_AutoDriving() && m_upGame->f_WantsUiLayout(); l_iPass++) f_LayoutUi(0, l_uDeviceW, l_uDeviceH);
}

void cGameSession::f_LayoutUi(int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    const sViewFit l_oFit = f_Fit(l_uDeviceW, l_uDeviceH);
    m_upRml->f_SetViewport(l_oFit.m_v4Canvas.x, l_oFit.m_v4Canvas.y, l_oFit.m_v4Canvas.z, l_oFit.m_v4Canvas.w);
    toms::perf::cScope l_oP(toms::perf::section::g_pszUpdateUi);
    f_ApplyLanguageFont();
    m_upUi->f_Sync();
    m_dUiTime += l_iDtMs / 1000.0;
    toms::perf::cScope l_oPr(toms::perf::section::g_pszUpdateUiRml);
    m_upRml->f_Update(m_dUiTime);
}

void cGameSession::f_RenderUi(int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    f_LayoutUi(l_iDtMs, l_uDeviceW, l_uDeviceH);
    toms::perf::cScope l_oP(toms::perf::section::g_pszRenderUi);
    m_upRml->f_Render(cBgfxRenderer::m_u16ViewUi);
}

// ---- the performance checker (docs/engine/25_PERFORMANCE.md) ----

void cGameSession::f_NameViews() {
    using namespace toms::perf::view;
    f_BgfxHostSetViewName(cBgfxRenderer::m_u16ViewClear, g_pszClear);
    f_BgfxHostSetViewName(cBgfxRenderer::m_u16ViewGame, g_pszGame);
    f_BgfxHostSetViewName(cBgfxRenderer::m_u16ViewUi, g_pszUi);
    f_BgfxHostSetViewName(cBgfxRenderer::m_u16ViewTop, g_pszTop);
    f_BgfxHostSetViewName(cBgfxRenderer::m_u16ViewOverlay, g_pszImgui);
    f_BgfxHostSetViewName(cBgfxRenderer::m_u16ViewCapture, g_pszCapture);
    for (int l_iI = 0; l_iI < cGltfRenderer::m_iMaxShadowTiles; l_iI++)   // the 3D scene's views (title, battle, floor)
        f_BgfxHostSetViewName((uint16_t)(cTitleScene::m_u16FirstView + l_iI), g_pszShadow);
    f_BgfxHostSetViewName((uint16_t)(cTitleScene::m_u16FirstView + cGltfRenderer::m_iMaxShadowTiles), g_pszOpaque);
    f_BgfxHostSetViewName((uint16_t)(cTitleScene::m_u16FirstView + cGltfRenderer::m_iMaxShadowTiles + 1), g_pszBlended);
    for (uint16_t l_u16I = cBgfxRenderer::m_u16ViewLayerFirst; l_u16I < cBgfxRenderer::m_u16ViewLayerFirst + 16; l_u16I++)
        f_BgfxHostSetViewName(l_u16I, g_pszLayer);
}

void cGameSession::f_EndPerfFrame() {
    toms::perf::cProfiler& l_oP = toms::perf::cProfiler::f_Get();
    if (m_pRenderer) toms::perf::f_Count(toms::perf::counter::g_pszSpriteQuads, (int64_t)m_pRenderer->f_LastDrawnQuads());
    if (m_upGame) l_oP.f_SetContext(f_BgfxHostRendererName() + ", " + toms::f_ToString(m_upGame->f_CurrentState()) + ", stage " + m_upGame->f_CurrentStageId());
    sBgfxFrameStats l_oS;
    f_BgfxHostFrameStats(l_oS);
    toms::perf::sGpuFrame l_oGpu;
    l_oGpu.m_dGpuMs = l_oS.m_dGpuMs;
    l_oGpu.m_uDrawCalls = l_oS.m_uDrawCalls;
    l_oGpu.m_uComputeCalls = l_oS.m_uComputeCalls;
    l_oGpu.m_u64Triangles = l_oS.m_u64Triangles;
    for (const sBgfxViewStats& l_oV : l_oS.m_vViews) l_oGpu.m_vViews.push_back({l_oV.m_pszName ? l_oV.m_pszName : "", l_oV.m_u16Id, l_oV.m_dGpuMs, l_oV.m_dCpuMs});
    l_oP.f_EndFrame(l_oGpu);
    f_BgfxHostSetProfiler(l_oP.f_WantGpuViews());
}

// FPS 60.0 (16.7 ms) | Direct3D 11 | sprites: GPU instancing | compute: yes | 1234 quads, 3 draws
void cGameSession::f_DrawHud() {
    const double l_dNow = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    if (m_dHudClock < 0) m_dHudClock = l_dNow;
    m_iHudFrames++;
    if (l_dNow - m_dHudClock >= 0.5 || (m_dHudFps == 0 && m_iHudFrames >= 10 && l_dNow > m_dHudClock)) {   // a first value soon
        m_dHudFps = m_iHudFrames / (l_dNow - m_dHudClock);
        m_dHudMs = (l_dNow - m_dHudClock) * 1000.0 / m_iHudFrames;
        m_dHudClock = l_dNow;
        m_iHudFrames = 0;
    }
    if (!m_bShowHud || !m_pRenderer) return;
    char l_pszLine[256];
    // "quads drawn/asked": a frame that could not draw everything shows it.
    std::snprintf(l_pszLine, sizeof l_pszLine,
                  "FPS %5.1f (%5.2f ms) | %s | sprites: %s | compute: %s | %zu/%zu quads, %u draws | fx %d alive, GPU %d/%d emitters (>%d)",
                  m_dHudFps, m_dHudMs, f_BgfxHostRendererName().c_str(),
                  cBgfxRenderer::f_SpritePathName(m_pRenderer->f_SpritePath()),
                  f_BgfxHostSupportsCompute() ? "yes" : "no", m_pRenderer->f_LastDrawnQuads(), m_pRenderer->f_LastQuadCount(),
                  m_pRenderer->f_LastDrawCalls(), m_upGame ? m_upGame->f_PreviewFxLive() : 0, m_upGame ? m_upGame->f_PreviewFxGpuEmitters() : 0,
                  m_upGame ? m_upGame->f_PreviewFxEmitters() : 0, m_upGame ? m_upGame->f_ParticleGpuThreshold() : 0);
    f_BgfxHostHudText(l_pszLine);
}

}  // namespace toms::next
