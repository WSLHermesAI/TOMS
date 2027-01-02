// app.h -- the running program around one game (main_sdl.cpp): its window, its session and the steps of a frame.
//   app_start.cpp        the window, bgfx and the session started; stopped again
//   app_frame.cpp        one frame: events, size, sound, the game, its picture (screenshot, record, benchmark)
//   app_input.cpp        the keyboard, the pointer and a scripted run's keys, clicks, drags and wheel
//   app_gamepad.cpp      a gamepad
//   app_tilt.cpp         a phone tilted: its gyroscope and accelerometer
//   app_run_options.cpp  the options that act once the game is up: --scenario, --autoplay, --replay, --give, ...
#pragma once
#include "game_session.h"
#include "launch_args.h"
#include "perf_run.h"
#include "tilt_sense.h"

#include <SDL3/SDL.h>

#include <cstdint>
#include <string>

namespace toms::next {

// Everything one running game needs. Heap-allocated: on the web, main() returns while the
// browser keeps calling appFrame(), so nothing may live on main()'s stack.
struct sApp {
    bool m_bSuspended = false;     // Android: set while backgrounded, so we do not render a suspended app
    bool m_bResumed = false;       // Android: back in the foreground -- the surface is a new one
    void* m_pNativeWindow = nullptr;   // the window handle bgfx draws on
    sArgs m_oArgs;
    SDL_Window* m_pWindow = nullptr;
    cGameSession m_oSession;
    sInputState m_oIn;
    uint64_t m_u64LastTicks = 0;
    uint64_t m_u64NextFrameNs = 0;   // Settings > Graphics > Frame rate: the next frame starts no sooner (f_CapFrameRate)
    int m_iFrameNo = 0;
    bool m_bGave = false;          // --give applied
    bool m_bCloudStarted = false;     // the cloud saves (docs/gameplay/59)
    bool m_bScenarioStarted = false;   // --scenario applied
    bool m_bAutoStarted = false;       // --autoplay applied
    int m_iExitCode = 0;           // 3: --scenario-test found the scene it expected not showing
    int m_iBackW = 0, m_iBackH = 0;   // size bgfx was last initialized/reset with
    bool m_arrPressedKeys[SDL_SCANCODE_COUNT] = {};   // went down during this frame's events (readKeyboard)
    bool m_bPressedLeft = false;                    // the same for the left button / a touch
    bool m_bPressQueued = false;                    // a touch: hovered this frame, pressed the next
    float m_fLastMx = -1, m_fLastMy = -1;
    SDL_Gamepad* m_pGamepad = nullptr;              // the first one connected (app_gamepad.cpp)
    cTiltSense m_oTilt;                             // app_tilt.cpp
    SDL_Sensor* m_arrSensors[2] = {};               // the accelerometer, the gyroscope; open while they are wanted
    bool m_bTiltOpen = false;
    uint64_t m_u64TiltTicks = 0;
    cPerfRun m_oPerfRun;                            // --perf-record
};

bool f_AppInit(sApp& l_oApp);
bool f_AppFrame(sApp& l_oApp);   // one frame; false when the game should end (desktop only)
void f_AppShutdown(sApp& l_oApp);

// The steps of f_AppFrame in files of their own:
void f_AppInput(sApp& l_oApp, int& l_iPw, int& l_iPh);   // the frame's input; l_iPw, l_iPh: the window in pixels
void f_ReadGamepad(sApp& l_oApp, sInputState& l_oIn);    // its buttons and sticks into the frame's input
void f_ReadTilt(sApp& l_oApp, sInputState& l_oIn);       // how far the phone is tilted, while the game wants it
bool f_AppRunOptions(sApp& l_oApp);                      // true: the run ends (an option failed, or its run is over)

int f_FrameRateCap(sApp& l_oApp);   // Settings > Graphics > Frame rate: 0 = the screen's
void f_FatalBox(SDL_Window* l_pWindow, const std::string& l_strTitle, const std::string& l_strText);

}  // namespace toms::next
