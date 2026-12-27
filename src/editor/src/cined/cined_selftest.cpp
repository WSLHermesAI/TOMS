// cined_selftest.cpp -- see cined_selftest.h.
#include "cined_selftest.h"

#include "camera_hand.h"
#include "cinematic_window.h"
#include "property_panel.h"
#include "time_line.h"

#include "bgfx_viewport.h"
#include "cinema_system.h"

#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QTimer>

#include <cstdio>

namespace cined {
namespace {

int g_iFailed = 0;
void f_Check(bool l_bOk, const char* l_pszWhat) {
    std::printf("%s %s\n", l_bOk ? "ok  " : "FAIL", l_pszWhat);
    if (!l_bOk) g_iFailed++;
}

void f_Mouse(QWidget* l_pW, QEvent::Type l_eType, const QPoint& l_oAt) {
    QMouseEvent l_oE(l_eType, QPointF(l_oAt), QPointF(l_oAt), Qt::LeftButton, l_eType == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(l_pW, &l_oE);
}

const QString g_oBaker = QStringLiteral("ch01/c1_rescue_baker");

}  // namespace

int f_SelfTest(cCinematicWindow& l_oW) {
    cSceneDoc& l_oD = l_oW.f_Doc();
    f_Check(l_oD.f_Scenes().contains(g_oBaker) && l_oW.f_Open(g_oBaker) && !l_oD.f_Dirty(), "the baker's scene opens");
    f_Check(l_oW.f_MissingCount() == 0, "nothing it uses is missing");
    const ojson l_jFirst = l_oD.f_Json();
    f_Check(ojson::parse(cSceneDoc::f_Text(l_jFirst)) == l_jFirst, "written and read again: the same scene, its keys in their order");
    const size_t l_nSteps = l_jFirst["steps"].size();

    // the time line: the second step's words dragged, picked, its text changed in the form
    sPick l_oP;
    l_oP.m_eKind = sPick::eKind::Step;
    l_oP.m_iStep = 1;
    l_oW.f_Pick(l_oP);
    cTimeLine* l_pL = l_oW.f_Line();
    l_pL->resize(800, l_pL->height());
    f_Check(l_pL->f_BlockCount() > 8 && l_pL->f_LengthMs() >= 3000, "a step's cues are on the time line");
    const int l_iWas = l_jFirst["steps"][1]["words"][1]["at"].get<int>();
    const QRect l_oR = l_pL->f_BlockRect(2, 1);
    f_Mouse(l_pL, QEvent::MouseButtonPress, l_oR.topLeft() + QPoint(5, 6));
    f_Check(l_oW.f_Picked().m_eKind == sPick::eKind::Cue && l_oW.f_Picked().m_iTrack == 2 && l_oW.f_Picked().m_iCue == 1, "a click picks a cue");
    f_Mouse(l_pL, QEvent::MouseMove, l_oR.topLeft() + QPoint(-20, 6));
    f_Mouse(l_pL, QEvent::MouseMove, l_oR.topLeft() + QPoint(-55, 6));
    f_Mouse(l_pL, QEvent::MouseButtonRelease, l_oR.topLeft() + QPoint(-55, 6));
    const int l_iIs = l_oD.f_Json()["steps"][1]["words"][1]["at"].get<int>();
    f_Check(l_iIs < l_iWas && l_iIs % 50 == 0, "dragged earlier, on a 50 ms step");
    auto* l_pText = qobject_cast<QPlainTextEdit*>(l_oW.f_Panel()->f_Box(QStringLiteral("text.en")));
    f_Check(l_pText != nullptr, "words have a box for each language");
    if (l_pText) { l_pText->setPlainText(QStringLiteral("One")); l_pText->setPlainText(QStringLiteral("One two")); }
    f_Check(l_oD.f_Json()["steps"][1]["words"][1]["text"]["en"] == "One two" && l_oD.f_Undo().count() == 2, "typed: in the scene, one undo step for the drag and one for the typing");
    l_oD.f_Undo().undo();
    l_oD.f_Undo().undo();
    f_Check(l_oD.f_Json() == l_jFirst && !l_oD.f_Dirty(), "undone: as it was");

    // a new camera cue, its shot changed (the form gets other rows while its own box tells the change)
    l_pL->f_SetHead(1200);
    l_oW.f_AddCue(0);
    f_Check(l_oW.f_Picked().m_eKind == sPick::eKind::Cue && l_oD.f_Json()["steps"][1]["camera"].back()["at"] == 1200, "a new camera cue at the play head");
    if (auto* l_pShot = qobject_cast<QComboBox*>(l_oW.f_Panel()->f_Box(QStringLiteral("shot")))) l_pShot->setCurrentText(QStringLiteral("free"));
    f_Check(l_oD.f_Json()["steps"][1]["camera"].back()["shot"] == "free" && l_oW.f_Panel()->f_Box(QStringLiteral("eye")) != nullptr, "its shot picked in the form: the rows of that shot");
    if (auto* l_pEye = qobject_cast<QLineEdit*>(l_oW.f_Panel()->f_Box(QStringLiteral("eye")))) { l_pEye->setText(QStringLiteral("1, 2, 3.5")); Q_EMIT l_pEye->textEdited(l_pEye->text()); }
    f_Check(l_oD.f_Json()["steps"][1]["camera"].back().value("eye", ojson()) == ojson::array({1.0, 2.0, 3.5}), "a place typed as x, y, z");
    l_oW.f_Delete();
    f_Check(l_oD.f_Json()["steps"][1]["camera"].size() == l_jFirst["steps"][1]["camera"].size(), "deleted");

    // steps, people, marks; a name the game does not have shows as missing
    l_oW.f_AddStep();
    f_Check(l_oD.f_Json()["steps"].size() == l_nSteps + 1 && l_oW.f_Picked().m_iStep == 2, "a new step after the picked one");
    l_oW.f_MoveStep(1);
    f_Check(l_oW.f_Picked().m_iStep == 3, "moved down");
    l_oW.f_Duplicate();
    f_Check(l_oD.f_Json()["steps"].size() == l_nSteps + 2, "duplicated");
    l_oW.f_AddMark();
    l_oW.f_AddPerson();
    f_Check(l_oW.f_MissingCount() == 0, "still a good scene");
    if (auto* l_pActor = qobject_cast<QComboBox*>(l_oW.f_Panel()->f_Box(QStringLiteral("actor")))) l_pActor->setCurrentText(QStringLiteral("mon_nobody"));
    f_Check(l_oW.f_MissingCount() == 1, "a figure the game does not have is told");
    while (l_oD.f_Undo().canUndo()) l_oD.f_Undo().undo();
    f_Check(l_oD.f_Json() == l_jFirst, "everything undone");

    {   // a new scene written, with the list of what it uses, and opened again -- in the project's own scratch folder
        const QString l_oDir = QDir::cleanPath(QDir(l_oW.f_Viewport()->f_AssetDir()).filePath(QStringLiteral("../../Build/tmp/cinematic_editor/selftest")));
        QFile::remove(l_oDir + QStringLiteral("/ch01/t1.json"));
        cSceneDoc l_oNew(l_oDir);
        QString l_oError;
        f_Check(!l_oNew.f_New(QStringLiteral("No Folder"), l_oError), "a name that is no name is not taken");
        f_Check(l_oNew.f_New(QStringLiteral("ch01/t1"), l_oError) && l_oNew.f_Dirty() && l_oNew.f_Save(l_oError) && !l_oNew.f_Dirty(), "a new scene is saved");
        cSceneDoc l_oAgain(l_oDir);
        f_Check(l_oAgain.f_Open(QStringLiteral("ch01/t1"), l_oError) && toms::cSceneBook::f_Problems(l_oAgain.f_Plain(), {}).empty() && l_oAgain.f_Json()["uses"]["actors"] == ojson::array({"folk_baker"}),
                "read again: a good scene, with what it uses");
        QFile::remove(l_oDir + QStringLiteral("/ch01/t1.json"));
    }
    std::printf(g_iFailed ? "cinematic_editor selftest: %d failed\n" : "cinematic_editor selftest: all passed\n", g_iFailed);
    return g_iFailed;
}

void f_StartSmoke(cCinematicWindow& l_oW, const QString& l_oPng) {
    l_oW.f_Viewport()->f_SetScripted(true);
    auto l_fnEnd = [] { std::printf(g_iFailed ? "cinematic_editor smoke: %d failed\n" : "cinematic_editor smoke: all passed\n", g_iFailed); QApplication::exit(g_iFailed ? 1 : 0); };
    auto* l_pPoll = new QTimer(&l_oW);
    sPick l_oP;
    l_oP.m_eKind = sPick::eKind::Step;
    l_oP.m_iStep = 1;
    l_oW.f_Pick(l_oP);
    l_oW.f_SeekTo(1500);
    auto* l_pStage = new int(0);
    auto* l_pWaited = new int(0);
    QObject::connect(l_pPoll, &QTimer::timeout, &l_oW, [&l_oW, l_pPoll, l_pStage, l_pWaited, l_fnEnd, l_oPng] {
        toms::cCinemaSystem* l_pC = l_oW.f_Cinema();
        if (++*l_pWaited > 300) { f_Check(false, "finished within 60 s"); l_pPoll->stop(); l_fnEnd(); return; }
        if (!l_pC || !l_pC->f_On() || l_pC->f_Waiting()) return;
        if (*l_pStage == 0) {   // the play head's moment stands still
            const toms::sScenePerson* l_pB = l_pC->f_People().f_Find("baker");
            f_Check(l_pB && l_pB->m_upActor && l_pC->f_Player().f_StepIndex() == 1 && l_pC->f_Player().f_TimeMs() == 1500, "the picture is the play head's moment, with the baker's figure");
            const int l_iMs = l_pC->f_Player().f_TimeMs();
            l_oW.f_Play(true);
            f_Check(l_oW.f_Playing() && l_pC->f_Player().f_TimeMs() >= l_iMs, "it plays from there");
            *l_pStage = 1;
            *l_pWaited = 0;
        } else if (*l_pStage == 1 && l_oW.f_Line()->f_Head() > 2600) {
            l_oW.f_Play(false);
            const size_t l_nCues = l_oW.f_Doc().f_Json()["steps"][1]["camera"].size();
            l_oW.f_TakeView();
            f_Check(l_oW.f_Doc().f_Json()["steps"][1]["camera"].size() == l_nCues + 1 && l_oW.f_Doc().f_Json()["steps"][1]["camera"].back()["shot"] == "free", "the view taken as a camera cue");
            *l_pStage = 2;
            *l_pWaited = 0;
        } else if (*l_pStage == 2 && *l_pWaited > 5) {
            const auto l_jEye = l_oW.f_Doc().f_Json()["steps"][1]["camera"].back()["eye"];
            f_Check(std::abs(l_pC->f_ViewNow().m_v3Eye.x - l_jEye[0].get<float>()) < 0.05f, "and the picture stands there");
            l_pPoll->stop();
            QObject::connect(l_oW.f_Viewport(), &cBgfxViewport::f_SmokeTestDone, &l_oW, [&l_oW, l_fnEnd, l_oPng] {
                l_oW.grab().save(QString(l_oPng).replace(QStringLiteral(".png"), QStringLiteral("_window.png")));
                l_fnEnd();
            });
            l_oW.f_Viewport()->f_RunSmokeTest(l_oW.f_Viewport()->f_FrameCount() + 5, l_oPng);
            delete l_pStage;
            delete l_pWaited;
        }
    });
    l_pPoll->start(200);
}

}  // namespace cined
