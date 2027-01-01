// game_session.h -- runs the core `Game` on bgfx, independent of the windowing toolkit.
//
// Both hosts use it: the SDL3 game (main_sdl.cpp) and the Qt editor viewport. The host owns the
// window and bgfx (bgfx_host.h); the session owns the Game, its BgfxRenderer and ImGui, and turns
// platform-neutral input into Game calls. The input rules are a line-by-line port of the loop in
// the old GLFW main (removed 2026-09-27), so the game plays exactly as before.
#pragma once
#include "game_names.h"   // toms::walk_action::g_iCount
#include "canvas.h"   // toms::Canvas -- the design canvas for the screen
#include "imgui_bgfx.h"
#include "memory_keeper.h"  // toms::cMemoryKeeper -- when unused things are let go (docs/engine/33)
#include "system_memory.h"
#include "video_memory.h"   // toms::next::cVideoMemory -- the graphics card's memory
#include "perf_window.h"   // toms::perf::cPerfWindow -- the performance checker's window (F4)

#include <glm/glm.hpp>
#include <chrono>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class cGame;

namespace toms::dl { class cDownloads; }   // the web's downloads (downloads.h)

namespace toms::next {

class cBgfxRenderer;
class cRmlUi;
class cGameUi;

enum class eKey : uint8_t {
    Up, Down, Left, Right, W, A, S, D,
    Enter, Space, Escape, Tab, F1, F2, F3, F4,   // F4: the performance checker (docs/engine/25)
    F5, F7, F8, F9,                              // reload the UI files, RmlUi debugger, the tuning pause (docs/gameplay/34 §6.3)
    F, G, H, I, B,
    C, Q, E,                                 // the player menu: Status, previous / next tab
    Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,
    Ctrl, Plus, Minus,                       // Ctrl + / Ctrl -: the F4 window's text size
    Kp1, Kp2, Kp3, Kp4, Kp5, Kp6, Kp7, Kp8, Kp9,   // the numpad: the walking scene's buttons (docs/gameplay/29); Num1..9: the top row
    J, K, L, M, N, O, P, R, T, U, V, X, Y, Z, Shift, Backspace,   // for the player's own choice (docs/gameplay/46)
    PadA, PadB, PadX, PadY, PadL1, PadR1, PadL2, PadR2, PadL3, PadR3, PadSelect, PadStart,   // a gamepad's buttons, by their place
    PadUp, PadDown, PadLeft, PadRight,       // its cross, and its left stick
    PadRsLeft, PadRsRight,                   // its right stick
    Pause,                                   // auto-play's Pause / Continue (docs/gameplay/34 §3.5)
    Count
};

// A key by its name ("up", "w", "kp8", "1"; data/keymap.json, a scenario's "keys"). False: no key of that name.
bool f_KeyFromName(const std::string& l_strN, eKey& l_eOut);

struct sInputState {
    std::array<bool, (size_t)eKey::Count> m_arrDown{};   // level state of every key this frame
    float m_fMouseX = 0, m_fMouseY = 0;                  // backbuffer (device) pixels
    bool  m_bMouseLeft = false, m_bMouseRight = false, m_bMouseMiddle = false;
    float m_fWheel = 0;                               // wheel steps since last frame
    bool  m_bHasMouse = false;
    float m_fStickLX = 0, m_fStickLY = 0, m_fStickRX = 0, m_fStickRY = 0;   // a gamepad's sticks, -1..1 (y down)
    bool  m_bHasTilt = false;
    float m_fTilt = 0;                                // a phone tilted to its right, radians (app_tilt.cpp)
    bool  f_IsDown(eKey l_eK) const { return m_arrDown[(size_t)l_eK]; }
};

struct sSessionOptions {
    std::string m_strAssetDir;              // empty = auto (see defaultAssetDir)
    std::string m_strStartStage = "stage01";
    std::string m_strPreviewAnim;           // "<file>#<clip>": play this .anim clip over the screen (--anim)
    std::string m_strSpritePath = "auto";   // auto | compute | instancing | cpu (--sprite-path, bgfx_renderer.h)
    bool m_bShowFps = false;              // the F3 HUD from the start (--fps)
    int m_iFxGpuThreshold = -1;           // --fx-gpu-threshold (-1: GameSettings::particleGpuThreshold)
    bool m_bDefaultBattleTuning = false;  // --battle-tuning=default: ignore data/battle.json (tests)
    bool m_bBattleLog = false;            // --battle-log: each battle event as a line on stderr (docs/gameplay/13 §4.5)
    std::string m_strPreviewFx;             // "<file>#<effect>": play this particle effect over the screen (--fx)
    std::string m_strPreviewMesh;           // a game-atlas sprite drawn as a waving triangle mesh (--mesh-test)
    std::string m_strPreviewCharacter;      // --character: the character a --anim character clip is played by
    std::string m_strPreviewHeld;           // --held: a held thing's .anim, its clip of the same name at the hand
    int m_iPreviewCrowd = 0;              // --anim-crowd=N: the --anim clip N times in a grid (AnimPlayer each; a benchmark)
    bool        m_bEnableDebugUi = true;  // ImGui windows (F1 / F2 / Tab stage select / toasts)
    // Mobile: grow the UI objects (Game::setUiScale). 1.0 = unchanged. The web host sets these on small screens.
    float       m_fUiScale  = 1.0f;
    // A phone (Android, iOS; the web: a small or touch screen; --phone): Settings > Graphics' "Auto" is the phone's
    // (docs/engine/27: 720 3D, simple light and fog, one stair light).
    bool        m_bPhone = false;
    // The design canvas (canvas.h): 0 x 0 = follow the screen's shape (landscape or portrait, live; the owner
    // 2026-10-25); a size = always that one, letterboxed (--design=WxH; the screenshot tests pin 1024 x 768).
    uint32_t    m_uDesignW = 0, m_uDesignH = 0;
    // The 3D scene behind the title (title_scene.h): a .glb / .gltf path, "" = the default
    // (<assets>/models/VirtualCity.glb, when it exists), "none" = the plain title, "ocean" = the sea (--title-scene).
    std::string m_strTitleScene;
    // With "": the sea and the default model in turns, one each start (session_start.cpp f_NextTitleBackground). Normal play only: a
    // test must draw the same picture every time.
    bool m_bTitleSceneInTurns = false;
    bool m_bShowVersion = true;   // the published version in the title's corner (off in tests: their reference pictures)
    // The battle on a 3D stage (battle.json "stages3d", docs/gameplay/21_BATTLE_3D.md), where the floor has one: on in
    // normal play on the desktop; off in scripted runs (their reference pictures) unless --battle-3d=on.
    bool m_bBattle3D = false;
    bool m_bBattle3DWait = false;   // load the stage before going on (scripted runs: their pictures never wait on the disk)
    int m_iVramLimitMb = 0;         // --vram-limit: the graphics card treated as if it had only this much (0: as it is)
    // Read changed art, clips and effects again while running (Game::setHotReload, docs/engine/12_RESOURCE_MANAGER.md §4.6).
    bool m_bHotReload = false;
    // --stream-test=<folder> (desktop): play as the web does, from the core only, the other files "downloaded" from a
    // folder laid out like the server (<folder>/web_files.json, <folder>/assets/...; tools/web/file_plan.py). A read of
    // a file before it was asked for is reported (docs/engine/26 §6.2). The web itself always downloads so.
    std::string m_strStreamTest;
    double m_dStreamMbPerSec = 2.0;   // --stream-speed=<MB/s>: how fast the stream test "downloads" (tests: fast)
    bool m_bStreamAstc = true;        // --stream-astc=off: the stream test as a device without ASTC (no emulated ASTC)
    int m_iStreamLate = 0;            // --stream-late=<frames>: the stream test reads the saved quality and the kept files only then, as the web reads IndexedDB
    // An offscreen auto-play run (--sim; docs/gameplay/34 §4): game updates only, as many a frame as fit in about 30 ms;
    // the UI is laid out (the battle reads its layout) but nothing is drawn.
    bool m_bNoDraw = false;
};

class cTitleScene;
class cBattleStage;
class cStageModels;

class cGameSession {
public:
    cGameSession();
    ~cGameSession();
    cGameSession(const cGameSession&) = delete;
    cGameSession& operator=(const cGameSession&) = delete;

    // bgfx must already be initialized. On failure `error` is a user-facing explanation.
    bool f_Start(const sSessionOptions& l_oOpts, std::string& l_strError);
    void f_Stop();                       // frees the Game and every GPU handle it owns
    bool f_Running() const { return m_upGame != nullptr; }

    // One frame: update (the game's clocks, the keys, the pointer), then render (the 3D scene, the game, the UI, ImGui,
    // the HUD), recorded into the bgfx views; the host's bgfx::frame() submits them (f_Frame does NOT call it).
    // Returns false when the game asks to quit (Escape on the title menu).
    bool f_Frame(int l_iDtMs, const sInputState& l_oIn, uint32_t l_uDeviceW, uint32_t l_uDeviceH);

    cGame* f_Game() { return m_upGame.get(); }
    // The web's downloads (docs/engine/26): null on the desktop without --stream-test.
    toms::dl::cDownloads* f_Downloads() { return m_upDownloads.get(); }
    // The web: IndexedDB has been read (main_sdl.cpp jsDownloadsReady): the kept files count from now on.
    void f_DownloadsCacheReady();
    cRmlUi* f_Rml() { return m_upRml.get(); }   // the UI layer (the UI editor: unsaved files, the element under the mouse)
    void f_ReloadUi();                      // every .rml / .rcss again (F5; the UI editor after each edit)
    cBgfxRenderer* f_Renderer() { return m_pRenderer; }
    const std::string& f_AssetDir() const { return m_strAssetDir; }

    bool m_bShowDebugOverlay = false;     // F1
    bool m_bShowStylingSpike = false;     // F2
    bool m_bShowHud = false;              // F3: FPS, backend, sprite batch path (--fps starts with it on)

    // Asset folder resolution: env ASSET_DIR, else assets/media (baked in at build time).
    static std::string f_DefaultAssetDir();
    // The default UI font (assets/media/fonts/NotoSansCJKtc-TOMS.otf, tools/make_ui_font.py);
    // desktop only -- the web build lets the browser draw text.
    static std::string f_UiFontPath(const std::string& l_strAssetDir);

private:
    bool f_KeyPressed(const sInputState& l_oIn, eKey l_eK);
    // ---- one frame (f_Frame): update, then render
    struct sFrameKeys {   // this frame's edges of the keys most screens read (each key is read once a frame)
        bool m_bUp = false, m_bDown = false, m_bLeft = false, m_bRight = false;   // the arrows or W A S D
        bool m_bEnter = false, m_bSpace = false, m_bEsc = false;
        bool m_bAny = false;   // any key just pressed (not F3, F4, Ctrl, + / -): "press any key" after a win
    };
    struct sSceneShown { bool m_bShown = false, m_bComing = false; cBattleStage* m_pStage = nullptr; };   // a 3D scene: drawn this frame; still loading; what drew it
    sFrameKeys f_FrameKeys(const sInputState& l_oIn);
    bool f_ReadKeys(const sInputState& l_oRaw, int l_iDtMs);                       // false: quit (Escape on the title)
    void f_KeysAnywhere(const sInputState& l_oIn, int l_iDtMs);                    // F3, F4, F5, F8, Ctrl + / -
    bool f_KeysTitle(const sFrameKeys& l_oK);
    void f_KeysMenus(const sInputState& l_oIn, const sFrameKeys& l_oK);            // F1, F2, Escape, Tab, Q / E, C
    void f_KeysWalk(const sInputState& l_oRaw);                                    // data/keymap.json "walk" (the real keys)
    void f_KeysConfirm(const sFrameKeys& l_oK);                                    // Enter / Space, any key after a win
    void f_KeysBattle(const sInputState& l_oIn, const sFrameKeys& l_oK);           // F, G, H, the arrows
    void f_KeysScreens(const sInputState& l_oIn, const sFrameKeys& l_oK, bool l_bStoreWasOpen);   // I, B, the menu, the store
    void f_ReadPointer(const sInputState& l_oIn);
    void f_PointerToBattle(const sInputState& l_oIn, bool l_bOnGame, float l_fBx, float l_fBy);
    void f_DragList(const sInputState& l_oIn, bool l_bOnGame, float l_fBy);
    void f_Render(int l_iDtMs, const sInputState& l_oIn, uint32_t l_uDeviceW, uint32_t l_uDeviceH);
    void f_BuildDebugWindows(int l_iDtMs, const sInputState& l_oIn, uint32_t l_uDeviceW, uint32_t l_uDeviceH);   // ImGui
    sSceneShown f_RenderBattleStage(bool l_bTitleScene, int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH);
    void f_TownAhead();
    sSceneShown f_RenderWalkStage(bool l_bOtherScene, int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH);
    void f_RenderUi(int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH);
    void f_LayoutUi(int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH);   // the UI's data and layout, nothing drawn
    // a replay's jump (docs/gameplay/34 §6.2): the screen cleared, the waiting circle and the replay's bar only
    void f_RenderJumping(int l_iDtMs, const sInputState& l_oIn, uint32_t l_uDeviceW, uint32_t l_uDeviceH);
    // the jump's time, said in the log when it ends ("[replay] jumped N updates in X ms")
    bool m_bJumpTimed = false;
    std::chrono::steady_clock::time_point m_oJumpT0;
    int m_iJumpUpdates = 0;
    // In an auto-play run: the update that began a fight has its layout at once (twice: the boxes are read from the last
    // layout), so the run is the same however many updates a frame has (docs/gameplay/34 §4)
    void f_UpdateGame(int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH);
    bool m_bNoDraw = false;               // sSessionOptions::m_bNoDraw
    // Which key does what (session_controls.cpp; toms::cControls, docs/gameplay/46): each action's real keys, read again
    // when the player changed one
    std::vector<std::vector<eKey>> m_vActionKeys;
    int m_iControlsRevision = -1;
    std::array<bool, (size_t)eKey::Count> m_arrRawWas{};   // the real keys last frame
    void f_RefreshActionKeys();
    bool f_ActionHeld(const sInputState& l_oRaw, const char* l_pszAction) const;
    bool f_ActionPressed(const sInputState& l_oRaw, const char* l_pszAction) const;   // went down this frame
    sInputState f_MapKeys(const sInputState& l_oRaw) const;                        // the plain keys the screens read
    void f_KeysControls(const sInputState& l_oRaw);                                // Settings > Controls
    bool f_KeysPlay(const sInputState& l_oRaw, int l_iDtMs);                       // the fight's plays
    // a gamepad's pointer (its right stick), in the screen's pixels
    void f_PadPointer(sInputState& l_oIn, int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH);
    void f_DrawPadPointer() const;
    glm::vec2 m_v2PadPointer{0.0f}, m_v2RealMouse{0.0f};
    int m_iPadPointerMs = 0;              // time left on the screen
    bool m_bPadPointerDown = false;
    bool m_bKeysLast = false;             // the last thing used was a key or a gamepad (not the mouse, a finger)
    void f_ApplyLanguageFont();          // the UI font for the current language (on change)

    std::unique_ptr<cGame> m_upGame;
    cBgfxRenderer* m_pRenderer = nullptr;   // created by Game::loadAssets; owned (and freed) by us
    cImGuiBgfx m_oImgui;
    bool m_bDebugUi = true;
    // The HUD's frame rate: real time (not the game's dt, which --fixed-dt fakes), over half a second.
    double m_dHudClock = -1, m_dHudFps = 0, m_dHudMs = 0;
    int m_iHudFrames = 0;
    void f_DrawHud();
    // The performance checker's window (F4; docs/engine/25): its own object, made once with the session; drawn when the
    // game's setting shows it, handed the profiler each frame; its ✕ turns the setting off (set in f_Start).
    toms::perf::cPerfWindow m_oPerfWindow;
    // Memory (session_memory.cpp; docs/engine/33): what is used, and what is no longer used let go
    cVideoMemory m_oVideoMemory;
    sSystemMemory m_oRam;
    double m_dRamNextS = 0.0;
    int m_iMemoryLimitMb = 0;             // sSessionOptions::m_iVramLimitMb
    toms::cMemoryKeeper m_oMemoryKeeper;
    std::shared_ptr<cStageModels> m_spStageModels;   // the 3D models on the card, the three stages' together
    bool m_bSceneComing = false;          // the scene's 3D place is still loading
    void f_StepMemory(toms::perf::sGpuFrame& l_oGpu);
    std::string f_MemoryScene() const;
    std::unique_ptr<cBattleStage> f_MakeStage() const;
    void f_NameViews();                   // bgfx view names, for the GPU's per-view times
public:
    // The host, after bgfx::frame(): the frame's GPU numbers to the performance checker (docs/engine/25).
    void f_EndPerfFrame();
private:
    std::string m_strAssetDir;
    bool m_bWatchUi = false;   // hot reload: the UI files are watched and reloaded when saved (GameUi::reloadIfChanged)
    int m_iUiWatchMs = 0;
    std::array<bool, (size_t)eKey::Count> m_arrKeyWas{};
    bool m_bMouseWasDown = false;
    float m_fLastBx = 0.0f, m_fLastBy = 0.0f;   // the pointer's last place inside the game's picture (design px)
    bool m_bAnyButtonWasDown = false;              // any mouse button, last frame (a won battle goes on with any)
    bool m_bSwallowPress = false;                  // that press went on from a won battle: the UI never sees it
    bool m_bMousePressFree = false;                // the current press hit no UI element (map click)
    std::unique_ptr<cRmlUi> m_upRml;                 // RmlUi on bgfx (rml_ui.h)
    std::unique_ptr<cGameUi> m_upUi;                 // the game's documents + data model (game_ui.h)
    std::unique_ptr<cTitleScene> m_upTitleScene;     // the 3D scene behind the title (title_scene.h)
    int m_iSeaQuality = 0;                // the sea's (ocean::g_arrQualities)
    bool m_bSeaTried = false;             // the title's song asked for the sea over a model: once
    void f_SeaForSong();                  // while the song plays the title shows the sea, going into the night (docs/gameplay/52)
    std::unique_ptr<cBattleStage> m_upBattleStage;   // the battle's 3D stage (battle_stage.h), kept between battles
    std::unique_ptr<cBattleStage> m_upTownStage;     // the 3D town (docs/gameplay/39 §4.0): loaded while the main screen shows, freed when it closes
    std::unique_ptr<cBattleStage> m_upWalkStage;     // the floor in 3D (docs/gameplay/24): its walls and ground, the same renderer
    int m_iStreamLate = 0;                          // --stream-late: frames until f_DownloadsCacheReady (0: none to wait for)
    std::unique_ptr<toms::dl::cDownloads> m_upDownloads;   // the web's files downloaded when needed (docs/engine/26)
    bool m_bDlCacheReady = false;                   // jsDownloadsReady came before the downloads started
    void f_StartDownloads(const sSessionOptions& l_oOpts);
    bool m_bBattle3DWait = false;                   // SessionOptions::m_bBattle3DWait
    double m_dUiTime = 0;
    std::string m_strUiLanguage;                     // language the UI font was last chosen for
    uint32_t m_uPinW = 0, m_uPinH = 0;               // SessionOptions::designW / H
    toms::sCanvas m_oCanvas;                        // the canvas now (BgfxRenderer::kDesignW / H, the UI's size)
    void f_FitCanvas(uint32_t l_uDeviceW, uint32_t l_uDeviceH);   // the canvas for the screen; on a change, everyone is told
};

}  // namespace toms::next
