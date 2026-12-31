// app_tilt.cpp -- see app.h: a phone's gyroscope and accelerometer, open only while the game plays something that is steered by
// tilting it (carrying water, docs/gameplay/50 §2.5). On a PC and in a scripted run: --tilt=<degrees@frame,...> stands for them.
// (A browser on an iPhone gives no motion without asking the player first: there it stays unknown, and a finger steers.)
#include "app.h"

#include "game.h"
#include "tilt_sense.h"
#include "town_work.h"

namespace toms::next {

namespace {

void f_CloseTilt(sApp& l_oApp) {
    for (SDL_Sensor*& l_pS : l_oApp.m_arrSensors) if (l_pS) { SDL_CloseSensor(l_pS); l_pS = nullptr; }
    if (SDL_WasInit(SDL_INIT_SENSOR)) SDL_QuitSubSystem(SDL_INIT_SENSOR);
    l_oApp.m_oTilt.f_Reset();
    l_oApp.m_bTiltOpen = false;
}

void f_OpenTilt(sApp& l_oApp) {
    l_oApp.m_bTiltOpen = true;   // (tried once each time it is wanted)
    if (!SDL_InitSubSystem(SDL_INIT_SENSOR)) { SDL_Log("[tilt] no sensors: %s", SDL_GetError()); return; }
    int l_iN = 0;
    SDL_SensorID* l_pIds = SDL_GetSensors(&l_iN);
    for (int l_iI = 0; l_pIds && l_iI < l_iN; l_iI++) {
        const SDL_SensorType l_eT = SDL_GetSensorTypeForID(l_pIds[l_iI]);
        const int l_iAt = l_eT == SDL_SENSOR_ACCEL ? 0 : l_eT == SDL_SENSOR_GYRO ? 1 : -1;
        if (l_iAt >= 0 && !l_oApp.m_arrSensors[l_iAt]) l_oApp.m_arrSensors[l_iAt] = SDL_OpenSensor(l_pIds[l_iI]);
    }
    SDL_free(l_pIds);
    SDL_Log("[tilt] accelerometer %s, gyroscope %s", l_oApp.m_arrSensors[0] ? "yes" : "no", l_oApp.m_arrSensors[1] ? "yes" : "no");
}

int f_Quarters(SDL_Window* l_pWindow) {   // how often the screen is turned from the phone's natural way, its right side going up
    auto l_fnAt = [](SDL_DisplayOrientation l_eO) { return l_eO == SDL_ORIENTATION_LANDSCAPE ? 1 : l_eO == SDL_ORIENTATION_PORTRAIT_FLIPPED ? 2 : l_eO == SDL_ORIENTATION_LANDSCAPE_FLIPPED ? 3 : 0; };
    const SDL_DisplayID l_uD = SDL_GetDisplayForWindow(l_pWindow);
    return l_fnAt(SDL_GetCurrentDisplayOrientation(l_uD)) - l_fnAt(SDL_GetNaturalDisplayOrientation(l_uD));
}

}  // namespace

void f_ReadTilt(sApp& l_oApp, sInputState& l_oIn) {
    l_oIn.m_bHasTilt = false;
    for (const auto& l_oT : l_oApp.m_oArgs.m_vTilts)   // the last one up to now
        if (l_oApp.m_iFrameNo >= l_oT.m_iFrame) { l_oIn.m_bHasTilt = true; l_oIn.m_fTilt = SDL_PI_F / 180.0f * l_oT.m_fDegrees; }
#if defined(__ANDROID__) || defined(__EMSCRIPTEN__) || defined(SDL_PLATFORM_IOS)
    const bool l_bWanted = l_oApp.m_oSession.f_Game() && l_oApp.m_oSession.f_Game()->f_Work().f_WantsTilt();
    if (!l_bWanted) { if (l_oApp.m_bTiltOpen) f_CloseTilt(l_oApp); return; }
    if (!l_oApp.m_bTiltOpen) f_OpenTilt(l_oApp);
    if (!l_oApp.m_arrSensors[0]) return;
    const uint64_t l_u64Now = SDL_GetTicks();
    const float l_fDt = l_oApp.m_u64TiltTicks ? (float)(l_u64Now - l_oApp.m_u64TiltTicks) / 1000.0f : 0.0f;
    l_oApp.m_u64TiltTicks = l_u64Now;
    float l_arrV[3] = {};
#if !defined(__EMSCRIPTEN__)   // (a browser's turn rates come with their axes in another order: the accelerometer alone)
    if (l_oApp.m_arrSensors[1] && SDL_GetSensorData(l_oApp.m_arrSensors[1], l_arrV, 3)) l_oApp.m_oTilt.f_Gyro({l_arrV[0], l_arrV[1], l_arrV[2]}, l_fDt);
    const float l_fTrust = l_oApp.m_arrSensors[1] ? l_fDt : l_fDt * 4.0f;   // (no gyroscope: down is followed faster)
#else
    const float l_fTrust = l_fDt * 4.0f;
#endif
    if (SDL_GetSensorData(l_oApp.m_arrSensors[0], l_arrV, 3)) l_oApp.m_oTilt.f_Accel({l_arrV[0], l_arrV[1], l_arrV[2]}, l_fTrust);
    if (!l_oApp.m_oTilt.f_Known()) return;
    l_oIn.m_bHasTilt = true;
    l_oIn.m_fTilt = l_oApp.m_oTilt.f_Angle(f_Quarters(l_oApp.m_pWindow));
#endif
}

}  // namespace toms::next
