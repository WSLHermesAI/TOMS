// actor_form.cpp -- see actor_form.h. The rows themselves are made in actor_form_build.cpp.
#include "actor_form.h"

#include "actor_boxes.h"
#include "actor_editor.h"
#include "game_names.h"

#include <QCheckBox>
#include <QGuiApplication>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QToolButton>

#include <algorithm>
#include <cmath>

namespace toms::next {

namespace {
// In time order; the one picked stays picked
void f_Sort(std::vector<sActorEvent>& l_vE, int& l_iPicked) {
    std::vector<int> l_vAt(l_vE.size());
    for (size_t l_nI = 0; l_nI < l_vAt.size(); l_nI++) l_vAt[l_nI] = (int)l_nI;
    std::stable_sort(l_vAt.begin(), l_vAt.end(), [&](int l_iA, int l_iB) { return l_vE[(size_t)l_iA].m_iMs < l_vE[(size_t)l_iB].m_iMs; });
    std::vector<sActorEvent> l_vSorted;
    int l_iNow = -1;
    for (int l_iFrom : l_vAt) {
        if (l_iFrom == l_iPicked) l_iNow = (int)l_vSorted.size();
        l_vSorted.push_back(l_vE[(size_t)l_iFrom]);
    }
    l_vE = std::move(l_vSorted);
    l_iPicked = l_iNow;
}
}  // namespace

std::string cActorForm::f_Clip() const { return m_oEd.f_ClipName(); }

std::vector<sActorEvent> cActorForm::f_Events() const {
    const auto l_itE = m_oEd.f_Def().m_mapEvents.find(f_Clip());
    return l_itE == m_oEd.f_Def().m_mapEvents.end() ? std::vector<sActorEvent>() : l_itE->second;
}

sActorEvent* cActorForm::f_PickedIn(sActorDef& l_oD) const {
    const auto l_itE = l_oD.m_mapEvents.find(f_Clip());
    return l_itE == l_oD.m_mapEvents.end() || m_iPicked < 0 || m_iPicked >= (int)l_itE->second.size() ? nullptr : &l_itE->second[(size_t)m_iPicked];
}

sActorAttach* cActorForm::f_AttachIn(sActorDef& l_oD) const {
    return m_iAttach < 0 || m_iAttach >= (int)l_oD.m_vAttach.size() ? nullptr : &l_oD.m_vAttach[(size_t)m_iAttach];
}

QString cActorForm::f_WordsFor(const sActorEvent& l_oE, bool l_bShort) {
    const QString l_oName = QString::fromStdString(l_oE.m_strName);
    if (l_oE.m_strDo == actor_do::g_pszNock) return tr("arrow on the string");
    if (l_oE.m_strDo == actor_do::g_pszRelease) return tr("arrow away");
    if (l_bShort) return l_oName;
    return (l_oE.m_strDo == actor_do::g_pszFx ? tr("effect %1") : tr("sound %1")).arg(l_oName);
}

// ---- changing ----

// One field's changes, one after the other, are one step of undo: another field, a moment's rest or f_EndEdit begins a new one
void cActorForm::f_Change(const void* l_pField, const std::function<void(sActorDef&)>& l_fnDo) {
    if (m_bShowing) return;
    if (l_pField != m_pLastField) m_oEd.f_File().f_EndEdit();
    m_pLastField = l_pField;
    sActorDef l_oD = m_oEd.f_Def();
    l_fnDo(l_oD);
    if (const auto l_itE = l_oD.m_mapEvents.find(f_Clip()); l_itE != l_oD.m_mapEvents.end()) f_Sort(l_itE->second, m_iPicked);
    m_oEd.f_SetDef(l_oD);
    m_oEndEdit.start();
    if (m_fnChanged) m_fnChanged();
}

void cActorForm::f_EndEdit() {
    m_oEndEdit.stop();
    m_pLastField = nullptr;
    m_oEd.f_File().f_EndEdit();
}

void cActorForm::f_PickEvent(int l_iAt) {
    if (l_iAt == m_iPicked) return;
    f_EndEdit();
    m_iPicked = l_iAt;
    if (m_fnChanged) m_fnChanged();
}

void cActorForm::f_MoveMark(int l_iMark, int l_iMs) {
    if (l_iMark >= 0) m_iPicked = l_iMark;
    f_Change(&m_iPicked, [&](sActorDef& l_oD) {
        if (l_iMark < 0) l_oD.m_mapHitMs[f_Clip()] = l_iMs;
        else if (sActorEvent* l_pE = f_PickedIn(l_oD)) l_pE->m_iMs = l_iMs;
    });
}

void cActorForm::f_AddEvent(const char* l_pszDo, const std::string& l_strName) {
    f_EndEdit();
    f_Change(m_pEvents, [&](sActorDef& l_oD) {
        sActorEvent l_oE;
        l_oE.m_iMs = (int)m_oEd.f_TimeMs();
        l_oE.m_strDo = l_pszDo;
        l_oE.m_strName = l_strName;
        std::vector<sActorEvent>& l_vE = l_oD.m_mapEvents[f_Clip()];
        l_vE.push_back(l_oE);
        m_iPicked = (int)l_vE.size() - 1;
    });
    f_EndEdit();
}

// ---- showing ----

void cActorForm::f_Show() {
    m_bShowing = true;
    sActorDef l_oD = m_oEd.f_Def();
    const int l_nEvents = (int)f_Events().size();
    if (m_iPicked >= l_nEvents) m_iPicked = -1;
    m_iAttach = std::clamp(m_iAttach, 0, std::max(0, (int)l_oD.m_vAttach.size() - 1));
    const bool l_bActor = m_oEd.f_Actor() != nullptr, l_bArrow = !l_oD.m_oShot.m_strModel.empty();

    m_pTitle->setVisible(l_bActor);
    m_pClipPart->setVisible(l_bActor);
    if (l_bActor) f_ShowClip(l_oD);
    for (auto& [l_pHead, l_bIs] : {std::pair<QToolButton*, bool>{m_pWeaponHead, l_bActor}, {m_pArrowHead, l_bActor && l_bArrow}}) {
        l_pHead->setVisible(l_bIs);
        if (auto* l_pBody = l_pHead->property("body").value<QWidget*>()) l_pBody->setVisible(l_bIs && l_pHead->property("open").toBool());
    }
    QStringList l_vHeld;
    for (const sActorAttach& l_oA : l_oD.m_vAttach) l_vHeld << QStringLiteral("%1: %2").arg(QString::fromStdString(l_oA.m_strName), QString::fromStdString(l_oA.m_strModel));
    m_pAttach->clear();
    m_pAttach->addItems(l_vHeld);
    m_pAttach->setCurrentIndex(l_vHeld.isEmpty() ? -1 : m_iAttach);
    m_pAttach->setVisible(l_vHeld.size() > 1);
    m_pHeld->setVisible(l_vHeld.size() < 2);
    m_pHeld->setText(l_vHeld.isEmpty() ? tr("Nothing is held.") : l_vHeld.first());
    m_pArrowModel->setText(tr("%1: the program holds it and sends it off").arg(QString::fromStdString(l_oD.m_oShot.m_strModel)));
    m_pModel->setText(tr("model: %1\nclips: %2").arg(QString::fromStdString(l_oD.m_strModel), QString::fromStdString(l_oD.m_strClips)));
    const std::string l_strClip = f_Clip();
    m_pLoops->setVisible(!l_strClip.empty());
    m_pLoops->setText(tr("\"%1\" repeats in the game").arg(QString::fromStdString(l_strClip)));
    m_pLoops->setChecked(l_oD.f_Loops(l_strClip));
    for (const auto& l_fnRow : m_vRows) l_fnRow(l_oD);
    m_bShowing = false;
    setMinimumWidth(widget()->minimumSizeHint().width() + verticalScrollBar()->sizeHint().width() + 4);   // (the words of this language: nothing cut off)
}

void cActorForm::f_ShowClip(const sActorDef& l_oD) {
    const std::string l_strClip = f_Clip();
    m_pTitle->setText(tr("During \"%1\"").arg(QString::fromStdString(l_strClip)));
    const int l_iBlow = l_oD.f_HitMs(l_strClip), l_iArrow = m_oEd.f_ArrowLandsMs(), l_iLong = std::max(1, m_oEd.f_LengthMs());
    m_pBlow->setChecked(l_iBlow >= 0);
    m_pBlowMs->setVisible(l_iBlow >= 0);
    {
        const QSignalBlocker l_oStill(m_pBlowMs), l_oStill2(m_pEventMs);   // (a shorter clip: a new limit, not a new value)
        m_pBlowMs->setMaximum(std::max(l_iLong, l_iBlow));
        int l_iLast = l_iLong;
        for (const sActorEvent& l_oE : f_Events()) l_iLast = std::max(l_iLast, l_oE.m_iMs);
        m_pEventMs->setMaximum(l_iLast);
    }
    if (l_iBlow >= 0) m_pBlowMs->f_Fill(l_iBlow);
    const bool l_bOff = l_iBlow >= 0 && l_iArrow >= 0 && std::abs(l_iArrow - l_iBlow) > 20;
    m_pArrowRow->setVisible(l_bOff);
    m_pArrowLands->setText(tr("the arrow lands at %1 ms").arg(l_iArrow));
    const auto l_itStep = l_oD.m_mapStepM.find(l_strClip);
    m_pStep->f_Fill(l_itStep == l_oD.m_mapStepM.end() ? 0.0 : l_itStep->second);

    const std::vector<sActorEvent> l_vE = f_Events();
    m_pEvents->clear();
    for (const sActorEvent& l_oE : l_vE) m_pEvents->addItem(tr("%1 ms   %2").arg(l_oE.m_iMs, 5).arg(f_WordsFor(l_oE, false)));
    m_pEvents->setCurrentRow(m_iPicked);
    m_pEvents->setVisible(!l_vE.empty());
    m_pEvents->setFixedHeight(8 + (int)std::clamp<size_t>(l_vE.size(), 1, 8) * (m_pEvents->fontMetrics().height() + 6));
    m_pNoEvents->setVisible(l_vE.empty());
    const bool l_bPicked = m_iPicked >= 0, l_bArrow = !l_oD.m_oShot.m_strModel.empty();
    m_pEventPart->setVisible(l_bPicked);
    const std::string l_strDo = l_bPicked ? l_vE[(size_t)m_iPicked].m_strDo : std::string();
    m_pTry->setVisible(l_strDo == actor_do::g_pszFx || l_strDo == actor_do::g_pszSound);
    m_pNock->setVisible(l_bArrow);
    m_pRelease->setVisible(l_bArrow);
}

}  // namespace toms::next
