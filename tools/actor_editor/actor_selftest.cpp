// actor_selftest.cpp -- see actor_selftest.h.
#include "actor_selftest.h"

#include "actor_boxes.h"
#include "actor_editor.h"
#include "actor_form.h"
#include "actor_line.h"
#include "actor_view.h"
#include "actor_window.h"

#include "Language.h"

#include <QAbstractButton>
#include <QApplication>
#include <QCheckBox>
#include <QImage>
#include <QLabel>
#include <QMouseEvent>

#include <algorithm>
#include <cstdio>
#include <map>

namespace toms::next {

namespace {

int g_iBad = 0;
void f_Check(bool l_bOk, const std::string& l_strWhat) { if (!l_bOk) { g_iBad++; std::fprintf(stderr, "[self-test] FAILED: %s\n", l_strWhat.c_str()); } }

// Every fighter, every clip, against each target: it loads, plays to its end, and every effect it names is there
int f_PlayEverything(cActorWindow& l_oW, cActorEditor& l_oEd) {
    int l_iClips = 0;
    for (int l_iWho = 0; l_iWho < (int)l_oEd.f_Everyone().size(); l_iWho++) {
        l_oEd.m_iTarget = l_iWho % ((int)l_oEd.f_Targets().size() + 1);
        l_oEd.f_Pick(l_iWho);
        l_oW.f_ShowAll();
        const std::string l_strWho = l_oEd.f_Everyone()[(size_t)l_iWho].m_strActor;
        if (!l_oEd.f_Actor()) { f_Check(l_oEd.f_Def().m_strClips.empty(), l_strWho + " does not load"); continue; }
        for (const std::string& l_strClip : l_oEd.f_Actor()->f_ClipNames()) {
            l_iClips++;
            l_oEd.f_Play(l_strClip);
            for (float l_fMs = 0.0f; l_fMs < (float)l_oEd.f_LengthMs() + 200.0f; l_fMs += 33.0f) l_oEd.f_Update(33.0f);
            f_Check(l_oEd.f_LengthMs() > 0, l_strWho + " " + l_strClip + " has no length");
            l_oW.f_View()->f_Frame(16.0f);
        }
        for (const auto& [l_strClip, l_vE] : l_oEd.f_Def().m_mapEvents) f_Check(l_oEd.f_Actor()->f_Has(l_strClip), l_strWho + ": things are bound to \"" + l_strClip + "\", which it does not have");
        for (const auto& [l_strClip, l_iMs] : l_oEd.f_Def().m_mapHitMs) f_Check(!l_oEd.f_Actor()->f_Has(l_strClip) || l_iMs <= l_oEd.f_Actor()->f_LengthMs(l_strClip), l_strWho + ": the blow of \"" + l_strClip + "\" is after its end");
    }
    f_Check(l_oEd.f_EffectsMissing() == 0, "an effect is not in battle.particle");
    f_Check(l_oEd.f_EffectsPlayed() > 0, "no effect played");
    return l_iClips;
}

// The first fighter and clip with a blow and something bound
bool f_PickBound(cActorEditor& l_oEd) {
    for (int l_iWho = 0; l_iWho < (int)l_oEd.f_Everyone().size(); l_iWho++) {
        l_oEd.f_Pick(l_iWho);
        if (!l_oEd.f_Actor()) continue;
        for (const auto& [l_strClip, l_vE] : l_oEd.f_Def().m_mapEvents)
            if (!l_vE.empty() && l_oEd.f_Def().f_HitMs(l_strClip) >= 0 && l_oEd.f_Actor()->f_Has(l_strClip)) { l_oEd.f_Play(l_strClip); return l_oEd.f_ClipName() == l_strClip; }
    }
    return false;
}

void f_Mouse(QWidget* l_pTo, QEvent::Type l_eType, const QPoint& l_oAt) {
    const Qt::MouseButton l_eB = l_eType == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton;
    QMouseEvent l_oE(l_eType, QPointF(l_oAt), QPointF(l_pTo->mapToGlobal(l_oAt)), l_eB, l_eType == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(l_pTo, &l_oE);
}

// The form typed in and the time line dragged: each is in the data, each is one step of undo. Nothing is written.
void f_Edit(cActorWindow& l_oW, cActorEditor& l_oEd) {
    const nlohmann::json l_jBefore = l_oEd.f_File().f_Book().f_Json();
    auto l_fnBack = [&](const char* l_pszWhat) {
        f_Check(l_oEd.f_File().f_Changed(), std::string(l_pszWhat) + ": the edit is not noticed");
        f_Check(nlohmann::json::parse(l_oEd.f_File().f_Book().f_Text(), nullptr, false) == l_oEd.f_File().f_Book().f_Json(), std::string(l_pszWhat) + ": the text to save is not the same data");
        l_oW.f_Undo();
        f_Check(l_oEd.f_File().f_Book().f_Json() == l_jBefore && !l_oEd.f_File().f_Changed(), std::string(l_pszWhat) + ": one undo does not take it back");
    };
    f_Check(f_PickBound(l_oEd), "no clip has a blow and something bound");
    l_oW.f_ShowAll();
    const std::string l_strClip = l_oEd.f_ClipName();
    cActorForm* l_pF = l_oW.f_Form();
    for (int l_iMs : {7, 77}) l_pF->f_BlowMs()->setValue(l_iMs);   // typed, digit by digit
    f_Check(l_oEd.f_Def().f_HitMs(l_strClip) == 77, "the blow typed in the form");
    l_fnBack("the blow");
    f_Check(l_pF->f_BlowMs()->value() == l_oEd.f_Def().f_HitMs(l_strClip), "the form after an undo");

    l_pF->f_PickEvent(0);
    l_pF->f_EventMs()->setValue(l_oEd.f_LengthMs());               // past the others: it is still the one picked
    f_Check(l_pF->f_Picked() == (int)l_pF->f_Events().size() - 1 && l_pF->f_Events().back().m_iMs == l_oEd.f_LengthMs(), "an event typed to the clip's end");
    l_fnBack("an event's time");

    cActorLine* l_pL = l_oW.f_Line();
    l_pL->resize(700, 100);
    const QPoint l_oFrom = l_pL->f_MarkAt(-1);
    const int l_iTo = l_oEd.f_LengthMs() / 3 + 40;
    f_Mouse(l_pL, QEvent::MouseButtonPress, l_oFrom);
    for (int l_iI = 1; l_iI <= 4; l_iI++) f_Mouse(l_pL, QEvent::MouseMove, QPoint(l_oFrom.x() + (l_pL->f_XOf((float)l_iTo) - l_oFrom.x()) * l_iI / 4, l_oFrom.y()));
    f_Mouse(l_pL, QEvent::MouseButtonRelease, QPoint(l_pL->f_XOf((float)l_iTo), l_oFrom.y()));
    f_Check(std::abs(l_oEd.f_Def().f_HitMs(l_strClip) - l_iTo) <= 8, "the blow dragged on the time line");
    l_fnBack("the time line");
}

std::map<const QWidget*, QString> f_Words(const cActorWindow& l_oW) {
    std::map<const QWidget*, QString> l_mapOut;
    for (const QLabel* l_pL : l_oW.findChildren<QLabel*>()) l_mapOut[l_pL] = l_pL->text();
    for (const QAbstractButton* l_pB : l_oW.findChildren<QAbstractButton*>()) l_mapOut[l_pB] = l_pB->text();
    return l_mapOut;
}

// To 中文 and back: nothing that has Chinese words stays English, and the English is the same again
void f_Languages(cActorWindow& l_oW) {
    const auto l_mapEnglish = f_Words(l_oW);
    Language::f_Set(Language::eLang::Chinese);
    int l_iChinese = 0;
    for (const auto& [l_pW, l_oText] : f_Words(l_oW)) {
        const QString l_oZh = Language::f_Chinese(l_oText);
        f_Check(l_oZh.isEmpty() || l_oZh == l_oText, "still English: " + l_oText.toStdString());
        for (const QChar l_oC : l_oText) if (l_oC.unicode() >= 0x4e00 && l_oC.unicode() < 0xa000) { l_iChinese++; break; }
    }
    f_Check(l_iChinese > 30, "only " + std::to_string(l_iChinese) + " texts are Chinese");
    Language::f_Set(Language::eLang::English);
    for (const auto& [l_pW, l_oText] : f_Words(l_oW)) {
        const auto l_itWas = l_mapEnglish.find(l_pW);
        f_Check(l_itWas == l_mapEnglish.end() || l_itWas->second == l_oText, "\"" + (l_itWas == l_mapEnglish.end() ? std::string() : l_itWas->second.toStdString()) + "\" came back as \"" + l_oText.toStdString() + "\"");
    }
}

void f_FadeIn(cActorWindow& l_oW, cActorEditor& l_oEd) { for (int l_iI = 0; l_iI < 90; l_iI++) { l_oEd.f_SetPaused(true); l_oW.f_View()->f_Frame(16.0f); } }   // (the stage)

bool f_WaitForPictures(cActorWindow& l_oW, int l_iUntil) {
    for (int l_iI = 0; l_iI < 60 && cActorView::f_PicturesWritten() < l_iUntil; l_iI++) l_oW.f_View()->f_Frame(0.0f);
    return cActorView::f_PicturesWritten() >= l_iUntil;
}

}  // namespace

int f_SelfTest(cActorWindow& l_oW, cActorEditor& l_oEd) {
    const int l_iClips = f_PlayEverything(l_oW, l_oEd);
    f_Edit(l_oW, l_oEd);
    f_Languages(l_oW);
    std::printf("[self-test] %d fighters, %d clips, %d effects played: %s\n", (int)l_oEd.f_Everyone().size(), l_iClips, (int)l_oEd.f_EffectsPlayed(), g_iBad ? "FAILED" : "ok");
    return g_iBad ? 1 : 0;
}

int f_Screenshot(cActorWindow& l_oW, cActorEditor& l_oEd, const QString& l_oFile, float l_fMs, bool l_bUi) {
    f_FadeIn(l_oW, l_oEd);
    l_oEd.f_Play(l_oEd.f_Clip());
    for (float l_fAt = 0.0f; l_fAt + 16.0f <= l_fMs; l_fAt += 16.0f) l_oEd.f_Update(16.0f);
    l_oEd.f_SetPaused(true);
    const int l_iBefore = cActorView::f_PicturesWritten();
    l_oW.f_View()->f_SavePicture(l_oFile);
    if (!f_WaitForPictures(l_oW, l_iBefore + 1)) return 1;
    if (!l_bUi) return 0;
    QApplication::processEvents();
    const QImage l_oPicture(l_oFile);
    return !l_oPicture.isNull() && l_oW.f_Grab(l_oPicture).save(l_oFile) ? 0 : 1;   // the window round it
}

int f_Pictures(cActorWindow& l_oW, cActorEditor& l_oEd, const QString& l_oFolder, const std::string& l_strOnly) {
    if (!l_oEd.f_Actor()) return 1;
    f_FadeIn(l_oW, l_oEd);
    int l_iAsked = cActorView::f_PicturesWritten();
    l_oEd.m_bRepeat = false;
    for (const std::string& l_strClip : l_oEd.f_Actor()->f_ClipNames()) {
        if (!l_strOnly.empty() && l_strClip != l_strOnly) continue;
        l_oEd.f_Play(l_strClip);
        const float l_fPart = (float)l_oEd.f_LengthMs() / 5.0f;
        for (int l_iP = 0; l_iP < 6; l_iP++) {
            for (float l_fMs = 0.0f; l_iP > 0 && l_fMs < l_fPart; l_fMs += 8.0f) l_oEd.f_Update(std::min(8.0f, l_fPart - l_fMs));
            l_oW.f_View()->f_SavePicture(QStringLiteral("%1/%2_%3.png").arg(l_oFolder, QString::fromStdString(l_strClip)).arg(l_iP));
            l_oW.f_View()->f_Frame(0.0f);
            l_iAsked++;
        }
    }
    return f_WaitForPictures(l_oW, l_iAsked) ? 0 : 1;
}

}  // namespace toms::next
