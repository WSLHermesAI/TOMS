// graphics_options_test.cpp -- graphics_options.h (Settings > Graphics, docs/engine/27): the device defaults, the
// choices, the 3D view's size; and their place in settings.json (game_settings.cpp). Exits 0 on success.
#include "game_settings.h"
#include "graphics_options.h"

#include <algorithm>
#include <cstdio>
#include <iterator>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    using namespace toms::gfx;
    // The defaults: a phone gets the 720 3D view, simple light and fog, one stair light; a desktop everything.
    const sResolved l_oPhone = f_Resolve(nullptr, true);
    CHECK(l_oPhone.m_iRes3DShort == 720, "a phone's 3D view is 720 high");
    CHECK(l_oPhone.m_bSimpleLight && l_oPhone.m_bSimpleFog, "a phone's light and fog are simple");
    CHECK(l_oPhone.m_iStairLights == 1, "a phone has one stair light");
    CHECK(l_oPhone.m_iFps == 0 && !l_oPhone.m_bShadows, "a phone's frame rate is the screen's, no shadows");
    const sResolved l_oDesk = f_Resolve(nullptr, false);
    CHECK(l_oDesk.m_iRes3DShort == 0 && !l_oDesk.m_bSimpleLight && !l_oDesk.m_bSimpleFog, "a desktop: full");
    CHECK(l_oDesk.m_iStairLights == 3 && l_oDesk.m_bShadows, "a desktop: three stair lights, shadows");
    CHECK(l_oDesk.m_iEdgeSamples == 4 && l_oPhone.m_iEdgeSamples == 2, "smooth edges: 4 samples, a phone 2");

    // A choice wins over the default; -1 or out of range is the default.
    int l_arrC[g_iCount] = {3, 0, 2, 2, 0, 1, 2, 0, 1, 1, -1};
    const sResolved l_oChosen = f_Resolve(l_arrC, true);
    CHECK(l_oChosen.m_iRes3DShort == 540 && !l_oChosen.m_bSimpleLight && l_oChosen.m_iStairLights == 0, "chosen: 540, full, none");
    CHECK(l_oChosen.m_iFps == 30 && !l_oChosen.m_bSimpleFog && !l_oChosen.m_bShadows, "chosen: 30 fps, smooth fog, no shadows");
    CHECK(l_oChosen.m_iEdgeSamples == 0, "chosen: edges as they are");
    CHECK(f_Choice(g_iRes3D, 9, true) == 2 && f_Choice(g_iRes3D, -1, false) == 0, "out of range = the default");
    CHECK(f_Next(g_iRes3D, -1) == 0 && f_Next(g_iRes3D, 2) == 3 && f_Next(g_iRes3D, 3) == -1, "the next choice, round through auto");
    CHECK(f_Next(g_iShadows, 0) == 1 && f_Next(g_iShadows, 1) == -1, "shadows on -> off -> auto");

    // The bright light, its glow, the haze (docs/gameplay/39 §9.3): all of it on a PC, half the glow on the web, a phone the haze only.
    const sResolved l_oPc = f_Resolve(nullptr, false, false), l_oWeb = f_Resolve(nullptr, false, true), l_oWebPhone = f_Resolve(nullptr, true, true);
    CHECK(l_oPc.m_bHdr && l_oPc.m_iGlow == 2 && l_oPc.m_bHaze, "a PC: all of it");
    CHECK(l_oWeb.m_bHdr && l_oWeb.m_iGlow == 1 && l_oWeb.m_bHaze, "the web: half the glow");
    CHECK(!l_oWebPhone.m_bHdr && l_oWebPhone.m_iGlow == 0 && l_oWebPhone.m_bHaze, "a phone: the haze");
    int l_arrNoHdr[g_iCount];
    std::fill(std::begin(l_arrNoHdr), std::end(l_arrNoHdr), -1);
    l_arrNoHdr[g_iHdr] = 1;
    l_arrNoHdr[g_iGlow] = 0;
    CHECK(f_Resolve(l_arrNoHdr, false).m_iGlow == 0, "no glow without the bright light");
    CHECK(l_oPc.m_bShade && l_oPc.m_bSunAreas && !l_oWeb.m_bShade && !l_oWebPhone.m_bShade && !l_oWebPhone.m_bSunAreas, "contact shading, sharp sun shadows: a PC's");
    CHECK(!f_Resolve(l_arrNoHdr, false).m_bShade, "no contact shading without the bright light");

    CHECK(l_oPc.m_fGrass == 1.0f && l_oWeb.m_fGrass == g_arrGrass[1] && l_oWebPhone.m_fGrass == g_arrGrass[2], "grass: thick, on the web thin, on a phone few");
    CHECK(f_Next(g_iGrass, 3) == -1, "no grass -> auto");

    // The realistic look (docs/engine/34): the PC's at High or Auto; never on the web or a phone, whatever is chosen.
    CHECK(l_oPc.m_bRealArt && l_oPc.m_bReflections && l_oPc.m_bShafts, "a PC: the realistic look, reflections, light in the air");
    int l_arrReal[g_iCount];
    std::fill(std::begin(l_arrReal), std::end(l_arrReal), 0);
    CHECK(!f_Resolve(l_arrReal, false, true).m_bRealArt && !f_Resolve(l_arrReal, true, false).m_bRealArt, "chosen on the web or a phone: still off");
    CHECK(f_LevelChoice(g_iLevelHigh, g_iRealArt, false) == 0 && f_LevelChoice(g_iLevelMedium, g_iRealArt, false) == 1 && f_LevelChoice(g_iLevelLow, g_iRealArt, false) == 1, "High only");
    l_arrReal[g_iHdr] = 1;
    CHECK(f_Resolve(l_arrReal, false, false).m_bRealArt && !f_Resolve(l_arrReal, false, false).m_bReflections && !f_Resolve(l_arrReal, false, false).m_bShafts, "no reflections or shafts without the bright light");

    g_bStrongCard = false;
    const sResolved l_oWeak = f_Resolve(nullptr, false, false);
    CHECK(!l_oWeak.m_bRealArt && !l_oWeak.m_bReflections && !l_oWeak.m_bShafts && l_oWeak.m_bHdr && l_oWeak.m_iEdgeSamples == 4, "a weak card: Auto is as before the realistic look");
    CHECK(f_LevelChoice(g_iLevelHigh, g_iRealArt, false) == 1, "a weak card: High leaves it off too");
    l_arrReal[g_iHdr] = 0;
    CHECK(f_Resolve(l_arrReal, false, false).m_bRealArt, "a weak card: chosen by hand, on");
    g_bStrongCard = true;

    // Settings > Graphics quality: a level sets every option but the text's size.
    for (const bool l_bPhone : {false, true}) for (int l_iL = 0; l_iL < g_iLevelCount; ++l_iL) {
        int l_arrL[g_iCount];
        for (int l_iO = 0; l_iO < g_iCount; ++l_iO) l_arrL[l_iO] = f_LevelChoice(l_iL, l_iO, l_bPhone);
        const int l_iB = f_LevelBattle3D(l_iL);
        CHECK(f_LevelOf(l_arrL, l_iB, l_bPhone) == l_iL, "a level is known by its options");
        l_arrL[g_iTextSize] = 1;
        CHECK(f_LevelOf(l_arrL, l_iB, l_bPhone) == l_iL, "the text's size is not part of it");
        l_arrL[g_iHaze] = 1;
        CHECK(f_LevelOf(l_arrL, l_iB, l_bPhone) == g_iLevelCustom, "one option changed: custom");
        l_arrL[g_iHaze] = f_LevelChoice(l_iL, g_iHaze, l_bPhone);
        CHECK(f_LevelOf(l_arrL, 2, l_bPhone) == g_iLevelCustom, "no 3D battle: custom");
        if (l_bPhone) {   // a phone's own High and Medium
            const sResolved l_oP = f_Resolve(l_arrL, true, true);
            CHECK(l_oP.m_iRes3DShort == 720 && l_oP.m_iStairLights == 1 && l_oP.m_iEdgeSamples == 2 && !l_oP.m_bSunAreas && !l_oP.m_bShade, "a phone: 720, never the costly parts");
            CHECK(l_oP.m_bShadows == (l_iL == g_iLevelHigh), "a phone: shadows at High only");
            if (l_iL <= g_iLevelMedium) CHECK(l_oP.m_bHdr && !l_oP.m_bSimpleLight, "a phone's High and Medium: the full light");
            continue;
        }
        // the same picture on a PC and on the web, except Auto
        const sResolved l_oA = f_Resolve(l_arrL, false, false), l_oB = f_Resolve(l_arrL, true, true);
        const bool l_bSame = l_oA.m_iRes3DShort == l_oB.m_iRes3DShort && l_oA.m_bShadows == l_oB.m_bShadows && l_oA.m_iGlow == l_oB.m_iGlow &&
                             l_oA.m_bSunAreas == l_oB.m_bSunAreas && l_oA.m_fGrass == l_oB.m_fGrass && l_oA.m_iEdgeSamples == l_oB.m_iEdgeSamples;
        CHECK(l_bSame == (l_iL != g_iLevelAuto), "a level looks the same on a PC and on the web");
        if (l_iL == g_iLevelHigh)
            CHECK(l_oB.m_iRes3DShort == 0 && l_oB.m_bShadows && l_oB.m_bSunAreas && l_oB.m_bShade && l_oB.m_iGlow == 2 && l_oB.m_fGrass == 1.0f, "high: all of it");
        if (l_iL == g_iLevelLow) CHECK(l_oA.m_iRes3DShort == 720 && l_oA.m_bSimpleLight && !l_oA.m_bShadows && l_oA.m_iFps == 60, "low: a phone's");
    }

    for (int l_iL = 0; l_iL < g_iLevelCount; ++l_iL) {   // saved on a phone before it had its own levels
        int l_arrOld[g_iCount];
        for (int l_iO = 0; l_iO < g_iCount; ++l_iO) l_arrOld[l_iO] = f_LevelChoice(l_iL, l_iO, false);
        l_arrOld[g_iTextSize] = 1;
        CHECK(f_PcLevelToPhone(l_arrOld, f_LevelBattle3D(l_iL)) == (l_iL <= g_iLevelMedium), "only the PC's High and Medium change");
        CHECK(f_LevelOf(l_arrOld, f_LevelBattle3D(l_iL), true) == l_iL && l_arrOld[g_iTextSize] == 1, "the same level, now the phone's; the text as it was");
    }

    // The UI's text: a phone's largest, a window under 768 high larger, else as laid out; a choice wins.
    CHECK(f_DefaultText(true, 1080) == 2 && f_DefaultText(false, 720) == 1 && f_DefaultText(false, 1080) == 0, "the text's default size");
    CHECK(f_TextScale(-1, false, 1080) == 1.0f && f_TextScale(-1, false, 720) == 1.15f && f_TextScale(-1, true, 1080) == 1.3f, "auto text");
    CHECK(f_TextScale(0, true, 1080) == 1.0f && f_TextScale(2, false, 2160) == 1.3f && f_TextScale(9, false, 1080) == 1.0f, "chosen text");
    CHECK(f_Next(g_iTextSize, 2) == -1, "extra large -> auto");

    // The 3D view's size: the short side, the same shape.
    uint32_t l_uW = 0, l_uH = 0;
    f_Target3D(2400, 1080, 720, l_uW, l_uH);
    CHECK(l_uW == 1600 && l_uH == 720, "2400 x 1080 at 720: 1600 x 720");
    f_Target3D(1920, 1080, 720, l_uW, l_uH);
    CHECK(l_uW == 1280 && l_uH == 720, "1920 x 1080 at 720: 1280 x 720");
    f_Target3D(1080, 1920, 720, l_uW, l_uH);
    CHECK(l_uW == 720 && l_uH == 1280, "portrait 1080 x 1920 at 720: 720 x 1280");
    f_Target3D(1280, 720, 1080, l_uW, l_uH);
    CHECK(l_uW == 1280 && l_uH == 720, "a screen smaller than the choice keeps its size");
    f_Target3D(1600, 900, 0, l_uW, l_uH);
    CHECK(l_uW == 1600 && l_uH == 900, "0: the screen's own");

    // settings.json: only the chosen options are written, under "graphics"; a bad value reads as -1.
    toms::sGameSettings l_oS;
    CHECK(!toms::f_ToJson(l_oS).contains("graphics"), "nothing chosen: no \"graphics\"");
    l_oS.m_arrGfx[g_iRes3D] = 2;
    l_oS.m_arrGfx[g_iFrameRate] = 1;
    nlohmann::json l_jJ = toms::f_ToJson(l_oS);
    CHECK(l_jJ["graphics"].size() == 2 && l_jJ["graphics"]["res3d"] == 2 && l_jJ["graphics"]["frameRate"] == 1, "two chosen, two written");
    l_jJ["graphics"]["shadows"] = 7;
    const toms::sGameSettings l_oBack = toms::f_GameSettingsFromJson(l_jJ);
    CHECK(l_oBack.m_arrGfx[g_iRes3D] == 2 && l_oBack.m_arrGfx[g_iFrameRate] == 1, "read back");
    CHECK(l_oBack.m_arrGfx[g_iShadows] == -1 && l_oBack.m_arrGfx[g_iLighting] == -1, "out of range and missing: -1");

    if (g_iFail == 0) std::printf("graphics_options_test: all passed\n");
    return g_iFail == 0 ? 0 : 1;
}
