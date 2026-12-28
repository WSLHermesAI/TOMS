// actor_window.cpp -- see actor_window.h.
#include "actor_window.h"

#include "actor_boxes.h"
#include "actor_editor.h"
#include "actor_form.h"
#include "actor_line.h"
#include "actor_view.h"
#include "field_keys.h"
#include "game_names.h"

#include "Language.h"

#include <QAbstractSpinBox>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

namespace toms::next {

namespace {
QLabel* f_Head(const QString& l_oText) {
    auto* l_pL = new QLabel(l_oText);
    QFont l_oF = l_pL->font();
    l_oF.setBold(true);
    l_pL->setFont(l_oF);
    l_pL->setContentsMargins(0, 8, 0, 0);
    return l_pL;
}

void f_Paint(QLabel* l_pL, const QColor& l_oC) { QPalette l_oP = l_pL->palette(); l_oP.setColor(QPalette::WindowText, l_oC); l_pL->setPalette(l_oP); }

QColor f_ColorOf(const std::string& l_strDo) {
    if (l_strDo == actor_do::g_pszFx) return QColor(235, 170, 50);
    if (l_strDo == actor_do::g_pszSound) return QColor(90, 190, 115);
    return QColor(90, 165, 240);   // the arrow
}
}  // namespace

cActorWindow::cActorWindow(cActorEditor& l_oEditor) : m_oEd(l_oEditor) {
    setWindowTitle(tr("TOMS Actor Editor[*]"));
    resize(1640, 940);
    auto* l_pSplit = new QSplitter(Qt::Horizontal);
    m_pLeft = f_BuildLeft();
    l_pSplit->addWidget(m_pLeft);
    l_pSplit->addWidget(f_BuildMiddle());
    m_pForm = new cActorForm(m_oEd);
    m_pForm->m_fnChanged = [this] { f_ShowAll(); };
    l_pSplit->addWidget(m_pForm);
    l_pSplit->setStretchFactor(1, 1);
    l_pSplit->setSizes({270, 950, 420});
    setCentralWidget(l_pSplit);
    f_BuildMenus();
    connect(Language::cNotifier::f_Instance(), &Language::cNotifier::f_Changed, this, [this] { f_ShowAll(); });
    qApp->installEventFilter(this);
}

cActorWindow::~cActorWindow() {
    qApp->removeEventFilter(this);
    delete m_pView;   // it lets go of bgfx and the scene while its window and this one are there
}

bool cActorWindow::f_Start(const std::string& l_strAssetDir, const std::string& l_strRenderer, bool l_bHidden, std::string& l_strError) {
    if (!m_pView->f_Start(l_strAssetDir, l_strRenderer, l_bHidden, l_strError)) return false;
    m_pView->m_fnMarks = [this] { return f_Marks(); };
    m_pView->m_fnFrame = [this] { f_ShowTime(); };
    f_ShowAll();
    return true;
}

// ---- making it ----

void cActorWindow::f_BuildMenus() {
    QMenu* l_pFile = menuBar()->addMenu(tr("&File"));
    m_pSave = l_pFile->addAction(tr("&Save"), QKeySequence::Save, this, [this] { f_Save(); });
    m_pSave->setToolTip(tr("Write assets/data/actors3d.json. The game reads it at its next start."));
    l_pFile->addSeparator();
    l_pFile->addAction(tr("E&xit"), this, &QWidget::close);
    QMenu* l_pEdit = menuBar()->addMenu(tr("&Edit"));
    m_pUndo = l_pEdit->addAction(tr("Undo"), QKeySequence::Undo, this, [this] { f_Undo(); });
    m_pRedo = l_pEdit->addAction(tr("Redo"), QKeySequence::Redo, this, [this] { f_Redo(); });
    Language::f_AddToggle(menuBar());
}

QWidget* cActorWindow::f_BuildLeft() {
    auto* l_pW = new QWidget();
    l_pW->setMinimumWidth(230);
    auto* l_pV = new QVBoxLayout(l_pW);
    l_pV->setContentsMargins(8, 6, 4, 6);
    m_pState = new QLabel();
    m_pState->setWordWrap(true);
    l_pV->addWidget(m_pState);

    l_pV->addWidget(f_Head(tr("Fighter")));
    m_pWho = new cNameBox();
    m_pWho->setToolTip(tr("Type a part of a name to find it"));
    m_pWho->setMaxVisibleItems(24);
    m_pWho->m_fnSet = [this](const QString& l_oTo) {
        for (int l_iI = 0; l_iI < (int)m_oEd.f_Everyone().size(); l_iI++) {
            if (f_LabelOf(l_iI) != l_oTo) continue;
            m_pForm->f_PickEvent(-1);
            m_oEd.f_Pick(l_iI);
            f_ShowAll();
            return;
        }
    };
    l_pV->addWidget(m_pWho);
    m_pAbout = new QLabel();
    m_pAbout->setWordWrap(true);
    m_pAbout->setForegroundRole(QPalette::PlaceholderText);
    l_pV->addWidget(m_pAbout);
    m_pBad = new QLabel();
    m_pBad->setWordWrap(true);
    f_Paint(m_pBad, QColor(220, 70, 60));
    l_pV->addWidget(m_pBad);

    l_pV->addWidget(f_Head(tr("Target")));
    m_pTarget = new cNameBox();
    m_pTarget->setToolTip(tr("Type a part of a name to find it"));
    m_pTarget->m_fnSet = [this](const QString& l_oTo) {
        m_oEd.m_iTarget = 0;
        for (int l_iI = 0; l_iI < (int)m_oEd.f_Targets().size(); l_iI++) if (f_Shown(m_oEd.f_Targets()[(size_t)l_iI]) == l_oTo) m_oEd.m_iTarget = l_iI + 1;
    };
    l_pV->addWidget(m_pTarget);
    m_pLevelRow = new QWidget();
    auto* l_pH = new QHBoxLayout(m_pLevelRow);
    l_pH->setContentsMargins(0, 0, 0, 0);
    auto* l_pLevelName = new QLabel(tr("Weapon level"));
    m_pLevel = new QSpinBox();
    m_pLevel->setRange(1, 20);
    for (QWidget* l_pT : std::initializer_list<QWidget*>{l_pLevelName, m_pLevel})
        l_pT->setToolTip(tr("The weapon's own effects grow with its level (weapon_play.json): \"@release\" and the hit show this level's."));
    connect(m_pLevel, &QSpinBox::valueChanged, this, [this](int l_iTo) { m_oEd.m_iWeaponLevel = l_iTo; });
    l_pH->addWidget(l_pLevelName, 1);
    l_pH->addWidget(m_pLevel);
    l_pV->addWidget(m_pLevelRow);

    l_pV->addWidget(f_Head(tr("Camera")));
    auto* l_pViews = new QGridLayout();
    l_pViews->setSpacing(3);
    auto l_fnView = [&](const QString& l_oText, std::function<void()> l_fnDo) {
        auto* l_pB = new QPushButton(l_oText);
        connect(l_pB, &QPushButton::clicked, this, l_fnDo);
        l_pViews->addWidget(l_pB, l_pViews->count() / 2, l_pViews->count() % 2);
        return l_pB;
    };
    l_fnView(tr("In battle"), [this] { m_oEd.f_GameCamera(); })->setToolTip(tr("As the game shows it"));
    l_fnView(tr("Side"), [this] { m_oEd.f_ViewFrom(235.0f, 8.0f); });
    l_fnView(tr("Front"), [this] { m_oEd.f_ViewFrom(147.0f, 8.0f); });
    l_fnView(tr("Back"), [this] { m_oEd.f_ViewFrom(327.0f, 12.0f); });
    l_pV->addLayout(l_pViews);
    auto* l_pHow = new QLabel(tr("Over the picture: drag turns it, the right button moves it, the wheel comes closer."));
    l_pHow->setWordWrap(true);
    l_pHow->setForegroundRole(QPalette::PlaceholderText);
    l_pV->addWidget(l_pHow);
    m_pPlaces = new QCheckBox(tr("Show the places"));
    m_pPlaces->setToolTip(tr("Every bone and weapon point an effect or a weapon can be bound to"));
    l_pV->addWidget(m_pPlaces);

    l_pV->addWidget(f_Head(tr("Clips")));
    m_pClips = new QListWidget();
    connect(m_pClips, &QListWidget::itemClicked, this, [this](QListWidgetItem* l_pI) {
        const std::string l_strClip = l_pI->data(Qt::UserRole).toString().toStdString();
        QTimer::singleShot(0, this, [this, l_strClip] { m_pForm->f_PickEvent(-1); m_oEd.f_Play(l_strClip); f_ShowAll(); });   // (the list is filled again: not inside its own signal)
    });
    l_pV->addWidget(m_pClips, 1);
    return l_pW;
}

QWidget* cActorWindow::f_BuildMiddle() {
    auto* l_pW = new QWidget();
    auto* l_pV = new QVBoxLayout(l_pW);
    l_pV->setContentsMargins(0, 0, 0, 0);
    l_pV->setSpacing(0);
    m_pView = new cActorView(m_oEd);
    l_pV->addWidget(m_pView, 1);
    m_pLow = new QWidget();
    l_pV->addWidget(m_pLow);
    auto* l_pLowV = new QVBoxLayout(m_pLow);
    l_pLowV->setContentsMargins(4, 4, 4, 4);
    auto* l_pH = new QHBoxLayout();
    m_pPlay = new QPushButton(tr("Pause"));
    m_pPlay->setToolTip(tr("Play / pause (Space). Left and right: one frame back or on."));
    connect(m_pPlay, &QPushButton::clicked, this, [this] { m_oEd.f_SetPaused(!m_oEd.f_Paused()); });
    l_pH->addWidget(m_pPlay);
    auto* l_pStart = new QPushButton(tr("From the start"));
    connect(l_pStart, &QPushButton::clicked, this, [this] { m_oEd.f_Play(m_oEd.f_Clip()); });
    l_pH->addWidget(l_pStart);
    auto* l_pAgain = new QCheckBox(tr("Again and again"));
    l_pAgain->setChecked(m_oEd.m_bRepeat);
    connect(l_pAgain, &QCheckBox::toggled, this, [this](bool l_bOn) { m_oEd.m_bRepeat = l_bOn; });
    l_pH->addWidget(l_pAgain);
    auto* l_pSpeed = new cNumberBox(0.05, 2.0, 0.05, 2, QString());
    l_pSpeed->setPrefix(QStringLiteral("x "));
    l_pSpeed->f_Fill(m_oEd.m_fSpeed);
    l_pSpeed->m_fnSet = [this](double l_dV) { m_oEd.m_fSpeed = (float)l_dV; };
    l_pH->addWidget(new cDragLabel(tr("Speed"), l_pSpeed));
    l_pH->addWidget(l_pSpeed);
    m_pTime = new QLabel();
    m_pTime->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_pTime->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    l_pH->addWidget(m_pTime, 1);
    l_pLowV->addLayout(l_pH);
    m_pLine = new cActorLine();
    m_pLine->m_fnSeek = [this](float l_fMs) { m_oEd.f_Seek(l_fMs); };
    m_pLine->m_fnPick = [this](int l_iMark) { m_pForm->f_PickEvent(l_iMark); };
    m_pLine->m_fnMove = [this](int l_iMark, int l_iMs) { m_pForm->f_MoveMark(l_iMark, l_iMs); };
    m_pLine->m_fnDone = [this] { m_pForm->f_EndEdit(); };
    l_pLowV->addWidget(m_pLine);
    return l_pW;
}

// ---- showing ----

QString cActorWindow::f_Shown(const std::string& l_strId) const {
    const nlohmann::json l_jName = m_oEd.f_ShownName(l_strId);
    const QString l_oId = QString::fromStdString(l_strId);
    const char* l_pszIn = Language::f_Current() == Language::eLang::Chinese ? field::g_pszZhTW : field::g_pszEn;
    const std::string l_strName = l_jName.is_object() ? l_jName.value(l_pszIn, std::string()) : std::string();
    return l_strName.empty() ? l_oId : QStringLiteral("%1 (%2)").arg(QString::fromStdString(l_strName), l_oId);
}

QString cActorWindow::f_LabelOf(int l_iWho) const {
    const sWho& l_oW = m_oEd.f_Everyone()[(size_t)l_iWho];
    if (l_oW.f_Monster()) return tr("Monster: %1").arg(f_Shown(l_oW.m_strMonster));
    if (l_oW.m_strWeapon.empty()) return tr("Shared: %1").arg(QString::fromStdString(l_oW.m_strActor));
    return (l_oW.m_bWalk ? tr("Hero walking: %1") : tr("Hero in battle: %1")).arg(f_Shown(l_oW.m_strWeapon));
}

void cActorWindow::f_ShowAll() {
    if (m_bShowing || m_oEd.f_Who() < 0) return;
    m_bShowing = true;
    f_ShowLeft();
    m_pForm->f_Show();
    f_ShowLine();
    f_ShowTime();
    m_bShowing = false;
}

void cActorWindow::f_ShowLeft() {
    cActorFile& l_oF = m_oEd.f_File();
    const bool l_bChanged = l_oF.f_Changed();
    setWindowModified(l_bChanged);
    m_pSave->setEnabled(l_bChanged);
    m_pUndo->setEnabled(l_oF.f_CanUndo());
    m_pRedo->setEnabled(l_oF.f_CanRedo());
    if (!l_bChanged) m_oSaid.clear();
    m_pState->setText(!m_oSaid.isEmpty() ? tr("Could not be saved: %1").arg(m_oSaid) : l_bChanged ? tr("Changed, not saved yet") : m_bSaved ? tr("Saved") : tr("No changes"));
    f_Paint(m_pState, !m_oSaid.isEmpty() ? QColor(220, 70, 60) : l_bChanged ? QColor(215, 145, 30) : palette().color(QPalette::PlaceholderText));

    QStringList l_vWho, l_vTargets;
    for (int l_iI = 0; l_iI < (int)m_oEd.f_Everyone().size(); l_iI++) l_vWho << f_LabelOf(l_iI);
    m_pWho->f_Fill(l_vWho, QString(), l_vWho[m_oEd.f_Who()]);
    for (const std::string& l_strT : m_oEd.f_Targets()) l_vTargets << f_Shown(l_strT);
    m_pTarget->f_Fill(l_vTargets, tr("Practice post"), m_oEd.m_iTarget > 0 ? l_vTargets[m_oEd.m_iTarget - 1] : QString());
    const sActorDef& l_oD = m_oEd.f_Def();
    m_pAbout->setText(l_oD.m_strBase.empty() ? tr("Saved as \"%1\"").arg(QString::fromStdString(l_oD.m_strName))
                                             : tr("Saved as \"%1\", based on \"%2\"").arg(QString::fromStdString(l_oD.m_strName), QString::fromStdString(l_oD.m_strBase)));
    m_pAbout->setToolTip(l_oD.m_strBase.empty() ? QString() : tr("What is not changed here follows its base: a change to the base changes this one too."));
    m_pBad->setVisible(!m_oEd.f_Actor());
    if (!m_oEd.f_Actor()) {
        QStringList l_vBad;
        for (const std::string& l_strF : m_oEd.f_BadFiles()) l_vBad << QString::fromStdString(l_strF);
        m_pBad->setText(l_oD.m_strClips.empty() ? tr("It has no clips of its own: a weapon's hero is based on it.") : tr("A file of it does not load:") + QLatin1Char('\n') + l_vBad.join(QLatin1Char('\n')));
    }
    m_pLevelRow->setVisible(!m_oEd.f_Everyone()[(size_t)m_oEd.f_Who()].m_strWeapon.empty());
    m_pLevel->setValue(m_oEd.m_iWeaponLevel);

    QStringList l_vClips;
    int l_iNow = -1;
    if (cActor3D* l_pA = m_oEd.f_Actor())
        for (const std::string& l_strC : l_pA->f_ClipNames()) {
            if (l_strC == m_oEd.f_ClipName()) l_iNow = (int)l_vClips.size();
            l_vClips << QString::fromStdString(l_strC);
        }
    while (m_pClips->count() > l_vClips.size()) delete m_pClips->takeItem(m_pClips->count() - 1);
    while (m_pClips->count() < l_vClips.size()) m_pClips->addItem(QString());
    for (int l_iI = 0; l_iI < l_vClips.size(); l_iI++) {   // (the same items kept: the list does not jump)
        const auto l_itE = l_oD.m_mapEvents.find(l_vClips[l_iI].toStdString());
        const int l_nE = l_itE == l_oD.m_mapEvents.end() ? 0 : (int)l_itE->second.size();
        m_pClips->item(l_iI)->setText(l_nE ? tr("%1  (%2 bound)").arg(l_vClips[l_iI]).arg(l_nE) : l_vClips[l_iI]);
        m_pClips->item(l_iI)->setData(Qt::UserRole, l_vClips[l_iI]);
    }
    m_pClips->setCurrentRow(l_iNow);
}

void cActorWindow::f_ShowLine() {
    std::vector<cActorLine::sMark> l_vMarks;
    const bool l_bFlies = m_oEd.f_ArrowLandsMs() >= 0;
    for (const sActorEvent& l_oE : m_pForm->f_Events())
        l_vMarks.push_back({l_oE.m_iMs, l_bFlies && l_oE.m_strDo == actor_do::g_pszRelease ? m_oEd.f_Def().m_oShot.m_iFlightMs : 0, cActorForm::f_WordsFor(l_oE, true), f_ColorOf(l_oE.m_strDo)});
    m_pLine->f_Set(m_oEd.f_LengthMs(), m_oEd.f_Def().f_HitMs(m_oEd.f_ClipName()), tr("blow lands"), std::move(l_vMarks), m_pForm->f_Picked());
    m_pLow->setEnabled(m_oEd.f_Actor() != nullptr);
}

void cActorWindow::f_ShowTime() {
    m_pLine->f_SetNow(m_oEd.f_TimeMs());
    m_pTime->setText(tr("%1   %2 / %3 ms").arg(QString::fromStdString(m_oEd.f_ClipName())).arg((int)m_oEd.f_TimeMs()).arg(m_oEd.f_LengthMs()));
    if (m_bShowsPaused != m_oEd.f_Paused()) {
        m_bShowsPaused = m_oEd.f_Paused();
        m_pPlay->setText(m_bShowsPaused ? tr("Play") : tr("Pause"));
    }
}

std::vector<sPlaceMark> cActorWindow::f_Marks() const {
    std::vector<sPlaceMark> l_vOut;
    cActor3D* l_pA = m_oEd.f_Actor();
    if (!l_pA) return l_vOut;
    const double l_dPx = m_pView->devicePixelRatioF();
    auto l_fnMark = [&](const std::string& l_strPlace, const glm::vec3& l_v3Off, const QColor& l_oC, const std::string& l_strText, double l_dR) {
        glm::vec3 l_v3P;
        glm::vec2 l_v2S;
        if (l_pA->f_Point(l_strPlace, l_v3Off, l_v3P) && m_oEd.f_ToScreen(l_v3P, l_v2S)) l_vOut.push_back({QPointF(l_v2S.x / l_dPx, l_v2S.y / l_dPx), QString::fromStdString(l_strText), l_oC, l_dR});
    };
    if (m_pPlaces->isChecked()) for (const std::string& l_strP : l_pA->f_Places()) l_fnMark(l_strP, glm::vec3(0.0f), QColor(150, 215, 255), l_strP, 3.0);
    const std::vector<sActorEvent> l_vE = m_pForm->f_Events();
    const int l_iPicked = m_pForm->f_Picked();
    if (l_iPicked >= 0 && l_iPicked < (int)l_vE.size() && l_vE[(size_t)l_iPicked].m_strDo == actor_do::g_pszFx) {
        const sActorEvent& l_oE = l_vE[(size_t)l_iPicked];
        l_fnMark(l_oE.m_strOn.empty() ? m_oEd.f_Def().m_strFxAt : l_oE.m_strOn, l_oE.m_v3At, QColor(255, 210, 100), l_oE.m_strName, 7.0);
    }
    return l_vOut;
}

void cActorWindow::f_ShowPlaces(bool l_bOn) { m_pPlaces->setChecked(l_bOn); }

void cActorWindow::f_PictureOnly() {
    m_pLeft->hide();
    m_pForm->hide();
    m_pLow->hide();
    menuBar()->hide();
}

QImage cActorWindow::f_Grab(const QImage& l_oPicture) {
    QImage l_oAll = grab().toImage();
    QPainter l_oP(&l_oAll);
    l_oP.setRenderHint(QPainter::SmoothPixmapTransform);
    l_oP.translate(m_pView->mapTo(this, QPoint(0, 0)));
    l_oP.drawImage(m_pView->rect(), l_oPicture);
    m_pView->f_PaintMarks(l_oP);
    return l_oAll;
}

// ---- keys, saving, leaving ----

void cActorWindow::f_Undo() { m_pForm->f_EndEdit(); if (m_oEd.f_File().f_Undo()) m_oEd.f_ReloadDef(); f_ShowAll(); }
void cActorWindow::f_Redo() { m_pForm->f_EndEdit(); if (m_oEd.f_File().f_Redo()) m_oEd.f_ReloadDef(); f_ShowAll(); }

bool cActorWindow::f_Save() {
    m_pForm->f_EndEdit();
    std::string l_strWhy;
    m_bSaved = m_oEd.f_File().f_Save(l_strWhy);
    m_oSaid = m_bSaved ? QString() : QString::fromStdString(l_strWhy);
    std::fprintf(stderr, "[actor] %s\n", m_bSaved ? "saved" : l_strWhy.c_str());
    f_ShowAll();
    return m_bSaved;
}

void cActorWindow::closeEvent(QCloseEvent* l_pE) {
    if (!isVisible() || testAttribute(Qt::WA_DontShowOnScreen) || !m_oEd.f_File().f_Changed()) { l_pE->accept(); return; }
    QMessageBox l_oBox(QMessageBox::Question, tr("TOMS Actor Editor"), tr("The fighters were changed and not saved."), QMessageBox::NoButton, this);
    QPushButton* l_pSave = l_oBox.addButton(tr("Save and close"), QMessageBox::AcceptRole);
    QPushButton* l_pNo = l_oBox.addButton(tr("Close without saving"), QMessageBox::DestructiveRole);
    QPushButton* l_pStay = l_oBox.addButton(tr("Stay"), QMessageBox::RejectRole);
    l_oBox.setDefaultButton(l_pSave);
    l_oBox.setEscapeButton(l_pStay);
    l_oBox.exec();
    if (l_oBox.clickedButton() == l_pNo || (l_oBox.clickedButton() == l_pSave && f_Save())) l_pE->accept();
    else l_pE->ignore();
}

bool cActorWindow::eventFilter(QObject* l_pO, QEvent* l_pE) {
    if (l_pE->type() != QEvent::KeyPress || !l_pO->isWidgetType() || static_cast<QWidget*>(l_pO)->window() != this) return false;
    if (QApplication::activeModalWidget() || QApplication::activePopupWidget()) return false;
    QWidget* l_pAt = static_cast<QWidget*>(l_pO);
    if (qobject_cast<QLineEdit*>(l_pAt) || qobject_cast<QAbstractSpinBox*>(l_pAt) || qobject_cast<QComboBox*>(l_pAt) || qobject_cast<QMenuBar*>(l_pAt)) return false;   // typing
    const auto* l_pK = static_cast<QKeyEvent*>(l_pE);
    if (l_pK->modifiers() & ~Qt::KeypadModifier) return false;
    if (l_pK->key() == Qt::Key_Space) { if (!l_pK->isAutoRepeat()) m_oEd.f_SetPaused(!m_oEd.f_Paused()); return true; }
    if (l_pK->key() == Qt::Key_Left) { m_oEd.f_Seek(m_oEd.f_TimeMs() - 1000.0f / 60.0f); return true; }
    if (l_pK->key() == Qt::Key_Right) { m_oEd.f_Seek(m_oEd.f_TimeMs() + 1000.0f / 60.0f); return true; }
    return false;
}

}  // namespace toms::next
