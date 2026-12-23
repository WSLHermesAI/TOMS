// main.cpp -- actor_editor: the window, its input and the loop of the 3D fighters' binding editor (actor_editor.h).
//
//   actor_editor [--actor=<name>] [--clip=<name>] [--target=<n>]
//   --self-test                    every actor and clip played hidden; exit 1 when something is missing
//   --pictures=<folder> [--size=WxH] [--view=...] [--target=<n>] [--level=<n>]   six moments of each of --actor's clips, hidden
//   --screenshot=<png> [--time=<ms>] [--size=WxH] [--view=side|front|back] [--no-ui]   one hidden picture
#include "actor_editor.h"
#include "actor_panels.h"
#include "bgfx_host.h"
#include "imgui_bgfx.h"

#include <SDL3/SDL.h>
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>

using namespace toms::next;

namespace {

struct sArgs {
    std::string m_strActor, m_strClip, m_strScreenshot, m_strPictures, m_strView, m_strRenderer = "auto";
    float m_fTime = 0.0f;
    int m_iW = 1500, m_iH = 860, m_iTarget = 0, m_iLevel = 1;
    bool m_bSelfTest = false, m_bUi = true;
    bool f_Hidden() const { return m_bSelfTest || !m_strScreenshot.empty() || !m_strPictures.empty(); }
};

sArgs f_ParseArgs(int l_iArgc, char** l_pArgv) {
    sArgs l_oA;
    for (int l_iI = 1; l_iI < l_iArgc; l_iI++) {
        const std::string l_strS = l_pArgv[l_iI];
        auto l_fnValue = [&](const char* l_pszKey) { return l_strS.compare(0, std::strlen(l_pszKey), l_pszKey) == 0 ? l_strS.c_str() + std::strlen(l_pszKey) : nullptr; };
        if (const char* l_pszV = l_fnValue("--actor=")) l_oA.m_strActor = l_pszV;
        else if (const char* l_pszV = l_fnValue("--clip=")) l_oA.m_strClip = l_pszV;
        else if (const char* l_pszV = l_fnValue("--target=")) l_oA.m_iTarget = std::atoi(l_pszV);
        else if (const char* l_pszV = l_fnValue("--screenshot=")) l_oA.m_strScreenshot = l_pszV;
        else if (const char* l_pszV = l_fnValue("--pictures=")) l_oA.m_strPictures = l_pszV;
        else if (const char* l_pszV = l_fnValue("--level=")) l_oA.m_iLevel = std::atoi(l_pszV);
        else if (const char* l_pszV = l_fnValue("--time=")) l_oA.m_fTime = (float)std::atof(l_pszV);
        else if (const char* l_pszV = l_fnValue("--view=")) l_oA.m_strView = l_pszV;
        else if (const char* l_pszV = l_fnValue("--renderer=")) l_oA.m_strRenderer = l_pszV;
        else if (const char* l_pszV = l_fnValue("--size=")) std::sscanf(l_pszV, "%dx%d", &l_oA.m_iW, &l_oA.m_iH);
        else if (l_strS == "--self-test") l_oA.m_bSelfTest = true;
        else if (l_strS == "--no-ui") l_oA.m_bUi = false;
        else std::fprintf(stderr, "[actor] unknown: %s\n", l_strS.c_str());
    }
    return l_oA;
}

std::string f_AssetDir() {
    if (const char* l_pszEnv = std::getenv("ASSET_DIR")) return l_pszEnv;
    return TOMS_DEFAULT_ASSET_DIR;
}

ImGuiKey f_KeyOf(SDL_Keycode l_uK) {
    switch (l_uK) {
    case SDLK_BACKSPACE: return ImGuiKey_Backspace;
    case SDLK_DELETE: return ImGuiKey_Delete;
    case SDLK_RETURN: return ImGuiKey_Enter;
    case SDLK_KP_ENTER: return ImGuiKey_KeypadEnter;
    case SDLK_ESCAPE: return ImGuiKey_Escape;
    case SDLK_TAB: return ImGuiKey_Tab;
    case SDLK_SPACE: return ImGuiKey_Space;
    case SDLK_LEFT: return ImGuiKey_LeftArrow;
    case SDLK_RIGHT: return ImGuiKey_RightArrow;
    case SDLK_UP: return ImGuiKey_UpArrow;
    case SDLK_DOWN: return ImGuiKey_DownArrow;
    case SDLK_HOME: return ImGuiKey_Home;
    case SDLK_END: return ImGuiKey_End;
    case SDLK_A: return ImGuiKey_A;
    case SDLK_C: return ImGuiKey_C;
    case SDLK_S: return ImGuiKey_S;
    case SDLK_V: return ImGuiKey_V;
    case SDLK_X: return ImGuiKey_X;
    case SDLK_Y: return ImGuiKey_Y;
    case SDLK_Z: return ImGuiKey_Z;
    default: return ImGuiKey_None;
    }
}

struct sWindow {
    SDL_Window* m_pWindow = nullptr;
    cImGuiBgfx m_oGui;
    int m_iW = 0, m_iH = 0;
    float m_fUiScale = 1.0f, m_fWheel = 0.0f;
    bool m_bTurn = false, m_bMove = false;
};

bool f_Open(sWindow& l_oW, const sArgs& l_oA, std::string& l_strError) {
    if (!SDL_Init(SDL_INIT_VIDEO)) { l_strError = SDL_GetError(); return false; }
    l_oW.m_pWindow = SDL_CreateWindow("TOMS 3D fighters: weapons, effects, timing", l_oA.m_iW, l_oA.m_iH,
                                      SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (l_oA.f_Hidden() ? SDL_WINDOW_HIDDEN : SDL_WindowFlags(0)));
    if (!l_oW.m_pWindow) { l_strError = SDL_GetError(); return false; }
    sBgfxHostConfig l_oCfg;
#ifdef _WIN32
    l_oCfg.m_pNativeWindow = SDL_GetPointerProperty(SDL_GetWindowProperties(l_oW.m_pWindow), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
#else
    l_oCfg.m_pNativeWindow = (void*)(uintptr_t)SDL_GetNumberProperty(SDL_GetWindowProperties(l_oW.m_pWindow), SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
    l_oCfg.m_pNativeDisplay = SDL_GetPointerProperty(SDL_GetWindowProperties(l_oW.m_pWindow), SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr);
#endif
    SDL_GetWindowSizeInPixels(l_oW.m_pWindow, &l_oW.m_iW, &l_oW.m_iH);
    l_oCfg.m_uWidth = (uint32_t)l_oW.m_iW;
    l_oCfg.m_uHeight = (uint32_t)l_oW.m_iH;
    l_oCfg.m_strRenderer = l_oA.m_strRenderer;
    l_oCfg.m_bVsync = !l_oA.f_Hidden();
    if (!f_BgfxHostInit(l_oCfg, l_strError)) return false;
    if (!l_oW.m_oGui.f_Init()) { l_strError = "ImGui could not start"; return false; }
    l_oW.m_fUiScale = std::max(1.0f, SDL_GetWindowDisplayScale(l_oW.m_pWindow));
    ImGui::GetIO().FontGlobalScale = l_oW.m_fUiScale;
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::GetStyle().ScaleAllSizes(l_oW.m_fUiScale);
    for (ImVec4& l_v4C : ImGui::GetStyle().Colors) {   // the backbuffer is sRGB (the 3D scene needs it): the theme as it was meant
        l_v4C.x = std::pow(l_v4C.x, 2.2f);
        l_v4C.y = std::pow(l_v4C.y, 2.2f);
        l_v4C.z = std::pow(l_v4C.z, 2.2f);
    }
    SDL_StartTextInput(l_oW.m_pWindow);
    return true;
}

void f_OnEvent(sWindow& l_oW, cActorEditor& l_oEd, const SDL_Event& l_oE, bool& l_bClose) {
    ImGuiIO& l_oIo = ImGui::GetIO();
    const float l_fPs = SDL_GetWindowPixelDensity(l_oW.m_pWindow);
    switch (l_oE.type) {
    case SDL_EVENT_QUIT: l_bClose = true; break;
    case SDL_EVENT_TEXT_INPUT: l_oIo.AddInputCharactersUTF8(l_oE.text.text); break;
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        l_oIo.AddKeyEvent(ImGuiMod_Ctrl, (l_oE.key.mod & SDL_KMOD_CTRL) != 0);
        l_oIo.AddKeyEvent(ImGuiMod_Shift, (l_oE.key.mod & SDL_KMOD_SHIFT) != 0);
        l_oIo.AddKeyEvent(ImGuiMod_Alt, (l_oE.key.mod & SDL_KMOD_ALT) != 0);
        if (f_KeyOf(l_oE.key.key) != ImGuiKey_None) l_oIo.AddKeyEvent(f_KeyOf(l_oE.key.key), l_oE.key.down);
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        if (l_oIo.WantCaptureMouse) l_oW.m_fWheel += l_oE.wheel.y; else l_oEd.f_Zoom(l_oE.wheel.y);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (l_oIo.WantCaptureMouse) break;
        (l_oE.button.button == SDL_BUTTON_LEFT ? l_oW.m_bTurn : l_oW.m_bMove) = true;
        break;
    case SDL_EVENT_MOUSE_BUTTON_UP: (l_oE.button.button == SDL_BUTTON_LEFT ? l_oW.m_bTurn : l_oW.m_bMove) = false; break;
    case SDL_EVENT_MOUSE_MOTION:
        if (l_oW.m_bTurn) l_oEd.f_Orbit(l_oE.motion.xrel * l_fPs, l_oE.motion.yrel * l_fPs);
        else if (l_oW.m_bMove) l_oEd.f_Pan(l_oE.motion.xrel * l_fPs, l_oE.motion.yrel * l_fPs);
        break;
    default: break;
    }
}

// One picture on the screen
void f_Frame(sWindow& l_oW, cActorEditor& l_oEd, cActorPanels& l_oPanels, float l_fMs, bool l_bUi, bool l_bStill) {
    int l_iW = 0, l_iH = 0;
    SDL_GetWindowSizeInPixels(l_oW.m_pWindow, &l_iW, &l_iH);
    if (l_iW != l_oW.m_iW || l_iH != l_oW.m_iH) {
        l_oW.m_iW = l_iW;
        l_oW.m_iH = l_iH;
        f_BgfxHostReset((uint32_t)l_iW, (uint32_t)l_iH);
    }
    cImGuiBgfx::sInput l_oIn;
    const SDL_MouseButtonFlags l_uB = SDL_GetMouseState(&l_oIn.m_fMouseX, &l_oIn.m_fMouseY);
    l_oIn.m_fMouseX *= SDL_GetWindowPixelDensity(l_oW.m_pWindow);
    l_oIn.m_fMouseY *= SDL_GetWindowPixelDensity(l_oW.m_pWindow);
    l_oIn.m_arrMouseDown[0] = (l_uB & SDL_BUTTON_LMASK) != 0 && !l_bStill;
    l_oIn.m_arrMouseDown[1] = (l_uB & SDL_BUTTON_RMASK) != 0 && !l_bStill;
    l_oIn.m_bHasMouse = !l_bStill;
    l_oIn.m_fWheel = std::exchange(l_oW.m_fWheel, 0.0f);
    l_oW.m_oGui.f_NewFrame((uint32_t)l_iW, (uint32_t)l_iH, std::max(0.001f, l_fMs / 1000.0f), l_oIn);
    l_oEd.f_Update(l_fMs);
    if (l_bUi) { l_oPanels.f_Shortcuts(); l_oPanels.f_Draw(l_oW.m_fUiScale, (uint32_t)l_iW, (uint32_t)l_iH); }
    l_oEd.f_Draw(l_fMs / 1000.0f, (uint32_t)l_iW, (uint32_t)l_iH, l_bUi ? l_oPanels.f_FreePart() : sFree{0.0f, (float)l_iW, (float)l_iH});
    l_oW.m_oGui.f_Render(cBgfxRenderer::m_u16ViewOverlay);
}

// Every fighter, every clip, against each target: it loads, plays to its end, and every effect it names is there. Then an edit, its
// undo, and the text that would be saved reads back the same. Nothing is written.
int f_SelfTest(sWindow& l_oW, cActorEditor& l_oEd, cActorPanels& l_oPanels) {
    int l_iBad = 0, l_iClips = 0;
    auto l_fnCheck = [&](bool l_bOk, const std::string& l_strWhat) { if (!l_bOk) { l_iBad++; std::fprintf(stderr, "[self-test] FAILED: %s\n", l_strWhat.c_str()); } };
    for (int l_iWho = 0; l_iWho < (int)l_oEd.f_Everyone().size(); l_iWho++) {
        l_oEd.m_iTarget = l_iWho % ((int)l_oEd.f_Targets().size() + 1);
        l_oEd.f_Pick(l_iWho);
        const std::string l_strWho = l_oEd.f_Everyone()[(size_t)l_iWho].m_strLabel;
        if (!l_oEd.f_Actor()) { l_fnCheck(l_oEd.f_Def().m_strClips.empty(), l_strWho + " does not load"); continue; }
        for (const std::string& l_strClip : l_oEd.f_Actor()->f_ClipNames()) {
            l_iClips++;
            l_oEd.f_Play(l_strClip);
            for (float l_fMs = 0.0f; l_fMs < (float)l_oEd.f_LengthMs() + 200.0f; l_fMs += 33.0f) l_oEd.f_Update(33.0f);
            l_fnCheck(l_oEd.f_LengthMs() > 0, l_strWho + " " + l_strClip + " has no length");
            f_Frame(l_oW, l_oEd, l_oPanels, 16.0f, true, true);
            f_BgfxHostFrame();
        }
        for (const auto& [l_strClip, l_vE] : l_oEd.f_Def().m_mapEvents) l_fnCheck(l_oEd.f_Actor()->f_Has(l_strClip), l_strWho + ": things are bound to \"" + l_strClip + "\", which it does not have");
        for (const auto& [l_strClip, l_iMs] : l_oEd.f_Def().m_mapHitMs) l_fnCheck(!l_oEd.f_Actor()->f_Has(l_strClip) || l_iMs <= l_oEd.f_Actor()->f_LengthMs(l_strClip), l_strWho + ": the blow of \"" + l_strClip + "\" is after its end");
    }
    l_fnCheck(l_oEd.f_EffectsMissing() == 0, "an effect is not in battle.particle");
    l_fnCheck(l_oEd.f_EffectsPlayed() > 0, "no effect played");
    l_oEd.f_Pick(0);
    const nlohmann::json l_jBefore = l_oEd.f_File().f_Book().f_Json();
    toms::sActorDef l_oD = l_oEd.f_Def();
    l_oD.m_mapHitMs["attack"] = 77;
    l_oEd.f_SetDef(l_oD);
    l_fnCheck(l_oEd.f_File().f_Changed(), "an edit is not noticed");
    const nlohmann::json l_jRead = nlohmann::json::parse(l_oEd.f_File().f_Book().f_Text(), nullptr, false);
    l_fnCheck(l_jRead == l_oEd.f_File().f_Book().f_Json(), "the text to save is not the same data");
    l_fnCheck(l_oEd.f_File().f_Undo() && l_oEd.f_File().f_Book().f_Json() == l_jBefore && !l_oEd.f_File().f_Changed(), "undo");
    std::printf("[self-test] %d fighters, %d clips, %d effects played: %s\n", (int)l_oEd.f_Everyone().size(), l_iClips, (int)l_oEd.f_EffectsPlayed(), l_iBad ? "FAILED" : "ok");
    return l_iBad ? 1 : 0;
}

int f_Screenshot(sWindow& l_oW, cActorEditor& l_oEd, cActorPanels& l_oPanels, const sArgs& l_oA) {
    for (int l_iI = 0; l_iI < 90; l_iI++) { l_oEd.f_SetPaused(true); f_Frame(l_oW, l_oEd, l_oPanels, 16.0f, l_oA.m_bUi, true); f_BgfxHostFrame(); }   // (the stage fades in)
    l_oEd.f_Play(l_oEd.f_Clip());
    for (float l_fMs = 0.0f; l_fMs + 16.0f <= l_oA.m_fTime; l_fMs += 16.0f) l_oEd.f_Update(16.0f);
    l_oEd.f_SetPaused(true);
    const int l_iBefore = f_BgfxHostScreenshotsWritten();
    f_Frame(l_oW, l_oEd, l_oPanels, 16.0f, l_oA.m_bUi, true);
    f_Frame(l_oW, l_oEd, l_oPanels, 16.0f, l_oA.m_bUi, true);
    l_oEd.f_SavePicture(l_oA.m_strScreenshot);
    for (int l_iI = 0; l_iI < 60 && f_BgfxHostScreenshotsWritten() == l_iBefore; l_iI++) { f_BgfxHostFrame(); f_Frame(l_oW, l_oEd, l_oPanels, 16.0f, l_oA.m_bUi, true); }
    return f_BgfxHostScreenshotsWritten() > l_iBefore ? 0 : 1;
}

int f_Pictures(sWindow& l_oW, cActorEditor& l_oEd, cActorPanels& l_oPanels, const sArgs& l_oA) {
    if (!l_oEd.f_Actor()) return 1;
    for (int l_iI = 0; l_iI < 90; l_iI++) { l_oEd.f_SetPaused(true); f_Frame(l_oW, l_oEd, l_oPanels, 16.0f, false, true); f_BgfxHostFrame(); }
    int l_iAsked = f_BgfxHostScreenshotsWritten();
    l_oEd.m_bRepeat = false;
    for (const std::string& l_strClip : l_oEd.f_Actor()->f_ClipNames()) {
        if (!l_oA.m_strClip.empty() && l_strClip != l_oA.m_strClip) continue;
        l_oEd.f_Play(l_strClip);
        const float l_fPart = (float)l_oEd.f_LengthMs() / 5.0f;
        for (int l_iP = 0; l_iP < 6; l_iP++) {
            for (float l_fMs = 0.0f; l_iP > 0 && l_fMs < l_fPart; l_fMs += 8.0f) l_oEd.f_Update(std::min(8.0f, l_fPart - l_fMs));
            f_Frame(l_oW, l_oEd, l_oPanels, 0.0f, l_oA.m_bUi, true);
            l_oEd.f_SavePicture(l_oA.m_strPictures + "/" + l_strClip + "_" + std::to_string(l_iP) + ".png");
            f_BgfxHostFrame();
            l_iAsked++;
        }
    }
    for (int l_iI = 0; l_iI < 60 && f_BgfxHostScreenshotsWritten() < l_iAsked; l_iI++) { f_Frame(l_oW, l_oEd, l_oPanels, 0.0f, false, true); f_BgfxHostFrame(); }
    return f_BgfxHostScreenshotsWritten() >= l_iAsked ? 0 : 1;
}

void f_Loop(sWindow& l_oW, cActorEditor& l_oEd, cActorPanels& l_oPanels) {
    uint64_t l_u64Last = SDL_GetTicksNS();
    bool l_bStarred = false;
    while (!l_oPanels.f_Quit()) {
        bool l_bClose = false;
        SDL_Event l_oE;
        while (SDL_PollEvent(&l_oE)) f_OnEvent(l_oW, l_oEd, l_oE, l_bClose);
        if (l_bClose && !l_oEd.f_File().f_Changed()) break;
        if (l_bClose) l_oPanels.f_AskToQuit();
        const SDL_WindowFlags l_u64F = SDL_GetWindowFlags(l_oW.m_pWindow);   // nothing is heard from the background (CLAUDE.md)
        sAudio::f_SetBackgroundMuted((l_u64F & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED)) != 0 || (l_u64F & SDL_WINDOW_INPUT_FOCUS) == 0);
        const uint64_t l_u64Now = SDL_GetTicksNS();
        const float l_fMs = std::min(100.0f, (float)((double)(l_u64Now - l_u64Last) * 1e-6));
        l_u64Last = l_u64Now;
        f_Frame(l_oW, l_oEd, l_oPanels, l_fMs, true, false);
        f_BgfxHostFrame();
        if (l_bStarred != l_oEd.f_File().f_Changed()) {
            l_bStarred = !l_bStarred;
            SDL_SetWindowTitle(l_oW.m_pWindow, l_bStarred ? "* TOMS 3D fighters: weapons, effects, timing" : "TOMS 3D fighters: weapons, effects, timing");
        }
    }
}

}  // namespace

int main(int l_iArgc, char** l_pArgv) {
    const sArgs l_oA = f_ParseArgs(l_iArgc, l_pArgv);
    sAudio::f_SetBackgroundMuted(l_oA.f_Hidden());
    sWindow l_oW;
    std::string l_strError;
    int l_iResult = 1;
    if (f_Open(l_oW, l_oA, l_strError)) {
        cActorEditor l_oEd;
        cActorPanels l_oPanels(l_oEd);
        if (l_oEd.f_Start(f_AssetDir(), l_oA.f_Hidden(), l_strError)) {
            if (!l_oA.m_strActor.empty() && !l_oEd.f_PickByName(l_oA.m_strActor)) std::fprintf(stderr, "[actor] no actor \"%s\"\n", l_oA.m_strActor.c_str());
            l_oEd.m_iTarget = std::clamp(l_oA.m_iTarget, 0, (int)l_oEd.f_Targets().size());
            l_oEd.m_iWeaponLevel = l_oA.m_iLevel;
            if (!l_oA.m_strClip.empty()) l_oEd.f_Play(l_oA.m_strClip);
            if (l_oA.m_strView == "side") l_oEd.f_ViewFrom(235.0f, 8.0f);
            if (l_oA.m_strView == "front") l_oEd.f_ViewFrom(147.0f, 8.0f);
            if (l_oA.m_strView == "back") l_oEd.f_ViewFrom(327.0f, 12.0f);
            l_iResult = 0;
            if (l_oA.m_bSelfTest) l_iResult = f_SelfTest(l_oW, l_oEd, l_oPanels);
            else if (!l_oA.m_strPictures.empty()) l_iResult = f_Pictures(l_oW, l_oEd, l_oPanels, l_oA);
            else if (!l_oA.m_strScreenshot.empty()) l_iResult = f_Screenshot(l_oW, l_oEd, l_oPanels, l_oA);
            else f_Loop(l_oW, l_oEd, l_oPanels);
        }
        l_oEd.f_Stop();
        l_oW.m_oGui.f_Shutdown();
        f_BgfxHostShutdown();
    }
    if (!l_strError.empty()) {
        std::fprintf(stderr, "[actor] %s\n", l_strError.c_str());
        if (!l_oA.f_Hidden()) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "3D fighters", l_strError.c_str(), l_oW.m_pWindow);
    }
    if (l_oW.m_pWindow) SDL_DestroyWindow(l_oW.m_pWindow);
    SDL_Quit();
    return l_iResult;
}
