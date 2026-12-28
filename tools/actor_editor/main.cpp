// main.cpp -- actor_editor: the binding editor of the 3D fighters (actor_editor.h) in its Qt window (actor_window.h), 中文 / English.
//
//   actor_editor [--actor=<name>] [--clip=<name>] [--target=<n>]
//   --self-test                    every actor and clip played hidden, the form, the time line, both languages; exit 1 when something is wrong
//   --pictures=<folder> [--size=WxH] [--view=...] [--target=<n>] [--level=<n>]   six moments of each of --actor's clips, hidden
//   --screenshot=<png> [--time=<ms>] [--size=WxH] [--view=side|front|back] [--places] [--no-ui]   one hidden picture
//   (TOMS_LANGUAGE=zh: a picture of the Chinese window)
#include "actor_editor.h"
#include "actor_selftest.h"
#include "actor_window.h"

#include "Language.h"
#include "object.h"
#include "singletons.h"

#include <QApplication>
#include <QMessageBox>
#include <QStatusBar>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

using namespace toms::next;

namespace {

struct sArgs {
    std::string m_strActor, m_strClip, m_strScreenshot, m_strPictures, m_strView, m_strRenderer = "auto";
    float m_fTime = 0.0f;
    int m_iW = 0, m_iH = 0, m_iTarget = 0, m_iLevel = 1;
    bool m_bSelfTest = false, m_bUi = true, m_bPlaces = false;
    bool f_PictureOnly() const { return !m_strPictures.empty() || !m_bUi; }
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
        else if (l_strS == "--self-test" || l_strS == "--selftest") l_oA.m_bSelfTest = true;
        else if (l_strS == "--no-ui") l_oA.m_bUi = false;
        else if (l_strS == "--places") l_oA.m_bPlaces = true;
        else std::fprintf(stderr, "[actor] unknown: %s\n", l_strS.c_str());
    }
    return l_oA;
}

std::string f_AssetDir() {
    if (const char* l_pszEnv = std::getenv("ASSET_DIR")) return l_pszEnv;
    return TOMS_DEFAULT_ASSET_DIR;
}

// What the command line asks for, once the fighters are there
void f_Apply(const sArgs& l_oA, cActorWindow& l_oW, cActorEditor& l_oEd) {
    if (!l_oA.m_strActor.empty() && !l_oEd.f_PickByName(l_oA.m_strActor)) std::fprintf(stderr, "[actor] no actor \"%s\"\n", l_oA.m_strActor.c_str());
    l_oEd.m_iTarget = std::clamp(l_oA.m_iTarget, 0, (int)l_oEd.f_Targets().size());
    l_oEd.m_iWeaponLevel = std::clamp(l_oA.m_iLevel, 1, 20);
    if (!l_oA.m_strClip.empty()) l_oEd.f_Play(l_oA.m_strClip);
    if (l_oA.m_strView == "side") l_oEd.f_ViewFrom(235.0f, 8.0f);
    if (l_oA.m_strView == "front") l_oEd.f_ViewFrom(147.0f, 8.0f);
    if (l_oA.m_strView == "back") l_oEd.f_ViewFrom(327.0f, 12.0f);
    l_oW.f_ShowPlaces(l_oA.m_bPlaces);
    l_oW.f_ShowAll();
}

int f_Run(const sArgs& l_oA) {
    cActorEditor l_oEd;
    cActorWindow l_oW(l_oEd);
    if (l_oA.m_iW > 0 && l_oA.m_iH > 0) l_oW.resize(QSize(l_oA.m_iW, l_oA.m_iH) / (l_oA.f_PictureOnly() ? l_oW.devicePixelRatioF() : 1.0));   // (of the picture alone: its pixels)
    if (l_oA.f_PictureOnly()) l_oW.f_PictureOnly();
    if (l_oA.f_Hidden()) l_oW.setAttribute(Qt::WA_DontShowOnScreen);   // laid out and drawn, never seen
    l_oW.show();
    l_oW.statusBar()->showMessage(QObject::tr("Loading the fighters..."));
    QApplication::processEvents();
    std::string l_strError;
    if (!l_oW.f_Start(f_AssetDir(), l_oA.m_strRenderer, l_oA.f_Hidden(), l_strError)) {
        std::fprintf(stderr, "[actor] %s\n", l_strError.c_str());
        if (!l_oA.f_Hidden()) QMessageBox::critical(&l_oW, QObject::tr("TOMS Actor Editor"), QObject::tr("The editor could not start: %1").arg(QString::fromStdString(l_strError)));
        return 1;
    }
    l_oW.setStatusBar(nullptr);
    f_Apply(l_oA, l_oW, l_oEd);
    QApplication::processEvents();
    if (l_oA.m_bSelfTest) return f_SelfTest(l_oW, l_oEd);
    if (!l_oA.m_strPictures.empty()) return f_Pictures(l_oW, l_oEd, QString::fromStdString(l_oA.m_strPictures), l_oA.m_strClip);
    if (!l_oA.m_strScreenshot.empty()) return f_Screenshot(l_oW, l_oEd, QString::fromStdString(l_oA.m_strScreenshot), l_oA.m_fTime, l_oA.m_bUi);
    return QApplication::exec();
}

}  // namespace

int main(int l_iArgc, char** l_pArgv) {
    const sArgs l_oA = f_ParseArgs(l_iArgc, l_pArgv);
    if (l_oA.m_bSelfTest) qputenv("TOMS_LANGUAGE", "en");                // and its changes of language are not saved
    int l_iRc = 1;
    {
        QApplication l_oApp(l_iArgc, l_pArgv);
        QApplication::setApplicationName(QStringLiteral("TOMS Actor Editor"));
        QApplication::setOrganizationName(QStringLiteral("TOMS"));
        Language::f_Init();
        l_iRc = f_Run(l_oA);
        Language::f_Shutdown();
    }
    toms::f_ReleaseSingletons();
    cObject::f_DumpLeaks();
    return l_iRc;
}
