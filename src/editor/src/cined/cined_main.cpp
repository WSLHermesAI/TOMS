// cined_main.cpp -- cinematic_editor: the story's cinematics beside the running game (docs/gameplay/48_CINEMATIC_STORY.md §6).
//   cinematic_editor [ch01/c1_rescue_baker]   the editor, on that scene (else the first one)
//   cinematic_editor --selftest               -platform offscreen: the file, the time line, the form, undo; no GPU (exit 0 = ok)
//   cinematic_editor --smoke=<png>            with a GPU: a scene shown, played, its camera taken (exit 0 = ok)
#include "cined_selftest.h"
#include "cinematic_window.h"

#include "Language.h"
#include "bgfx_viewport.h"
#include "object.h"
#include "singletons.h"

#include <QApplication>
#include <QMessageBox>
#include <QTimer>

int main(int l_iArgc, char** l_pArgv) {
    int l_iRc = 0;
    {
        QApplication l_oApp(l_iArgc, l_pArgv);
        QApplication::setApplicationName(QStringLiteral("TOMS Cinematic Editor"));
        QApplication::setOrganizationName(QStringLiteral("TOMS"));
        Language::f_Init();
        QString l_oScene, l_oSmoke;
        bool l_bSelftest = false;
        for (const QString& l_oA : QApplication::arguments().mid(1)) {
            if (l_oA == QStringLiteral("--selftest")) l_bSelftest = true;
            else if (l_oA.startsWith(QStringLiteral("--smoke="))) l_oSmoke = l_oA.mid(8);
            else if (!l_oA.startsWith(QLatin1Char('-'))) l_oScene = l_oA;
        }
        cined::cCinematicWindow l_oW;
        QObject::connect(l_oW.f_Viewport(), &cBgfxViewport::f_StartFailed, &l_oW, [&l_oW, l_oSmoke](const QString& l_oTitle, const QString& l_oText) {
            std::fprintf(stderr, "%s: %s\n", l_oTitle.toStdString().c_str(), l_oText.toStdString().c_str());
            if (l_oSmoke.isEmpty()) QMessageBox::critical(&l_oW, l_oTitle, l_oText);
            else QApplication::exit(1);
        });
        if (l_bSelftest) {
            l_oW.f_SetQuiet(true);
            l_iRc = cined::f_SelfTest(l_oW) ? 1 : 0;
        } else {
            const QStringList l_vAll = l_oW.f_Doc().f_Scenes();
            if (l_oScene.isEmpty() && !l_vAll.isEmpty()) l_oScene = l_vAll.first();
            if (!l_oSmoke.isEmpty()) {
                l_oW.f_SetQuiet(true);
                l_oScene = QStringLiteral("ch01/c1_rescue_baker");
                l_oW.setAttribute(Qt::WA_ShowWithoutActivating);
                l_oW.move(-8000, 0);   // (off the screen, still drawn)
            }
            l_oW.show();
            if (!l_oScene.isEmpty()) l_oW.f_Open(l_oScene);
            if (!l_oSmoke.isEmpty()) cined::f_StartSmoke(l_oW, l_oSmoke);
            l_iRc = l_oApp.exec();
        }
        Language::f_Shutdown();
    }
    toms::f_ReleaseSingletons();
    cObject::f_DumpLeaks();
    return l_iRc;
}
