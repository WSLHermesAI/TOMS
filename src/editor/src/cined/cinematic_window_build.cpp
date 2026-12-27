// cinematic_window_build.cpp -- the Cinematic Editor's widgets, and what its lists show (cinematic_window.h).
#include "cinematic_window.h"

#include "camera_hand.h"
#include "property_panel.h"
#include "time_line.h"

#include "AutoBackup.h"
#include "Language.h"
#include "bed_window/aspect_box.h"
#include "bgfx_viewport.h"
#include "cinema_names.h"
#include "cinema_system.h"
#include "field_keys.h"

#include <QAction>
#include <QComboBox>
#include <QDir>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QMenuBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStatusBar>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace cined {
using namespace toms;

cCinematicWindow::cCinematicWindow() {
    setWindowTitle(tr("TOMS Cinematic Editor"));
    resize(1640, 960);
    m_pView = new cBgfxViewport();
    const QString l_oAssets = QDir::cleanPath(QDir(m_pView->f_AssetDir()).filePath(QStringLiteral("..")));
    const QString l_oTmp = QDir::cleanPath(l_oAssets + QStringLiteral("/../Build/tmp/cinematic_editor"));   // (in the project, git-ignored)
    QDir().mkpath(l_oTmp);
    m_oScratch = l_oTmp + QStringLiteral("/scenario.json");
    m_oCatalog = sCatalog::f_Read(l_oAssets);
    m_upDoc = std::make_unique<cSceneDoc>(l_oAssets + QStringLiteral("/data/cinematics"));
    m_upDoc->m_fnChanged = [this] { f_Changed(); };

    auto* l_pSplit = new QSplitter(Qt::Horizontal);
    l_pSplit->addWidget(f_BuildLeft());
    l_pSplit->addWidget(f_BuildMiddle());
    l_pSplit->addWidget(f_BuildRight());
    l_pSplit->setStretchFactor(1, 1);
    l_pSplit->setSizes({250, 980, 410});
    setCentralWidget(l_pSplit);
    f_BuildMenus();

    m_oPicture.setSingleShot(true);
    connect(&m_oPicture, &QTimer::timeout, this, [this] {
        cCinemaSystem* l_pC = f_Cinema();
        if (!l_pC || m_upDoc->f_Name().isEmpty()) return;
        l_pC->f_Preview(m_upDoc->f_Plain(), m_oPick.m_iStep, m_pLine->f_Head(), !m_bPlaying);
        if (!l_pC->f_On()) f_Say(tr("The scene cannot be shown: it needs a place and at least one step."));
    });
    connect(&m_oTick, &QTimer::timeout, this, &cCinematicWindow::f_Tick);
    m_oTick.start(33);
    statusBar()->showMessage(tr("Play the scene, click the time line for a moment of it, change what is picked on the right."));
}

cCinematicWindow::~cCinematicWindow() { m_upDoc->m_fnChanged = nullptr; }

void cCinematicWindow::f_BuildMenus() {
    QMenu* l_pFile = menuBar()->addMenu(tr("&File"));
    l_pFile->addAction(tr("&New scene..."), QKeySequence::New, this, [this] {
        if (!f_LetGo()) return;
        const QString l_oName = QInputDialog::getText(this, tr("New scene"), tr("Folder and name, in small letters:"), QLineEdit::Normal, QStringLiteral("ch01/c1_"));
        if (!l_oName.isEmpty()) f_New(l_oName.trimmed());
    });
    l_pFile->addAction(tr("&Save"), QKeySequence::Save, this, [this] { f_Save(); });
    m_pBackup = new cAutoBackup(&m_upDoc->f_Undo(), QStringLiteral(".json"), [this] { return m_upDoc->f_Path(); },
        [this](const QString& l_oPath, QString* l_pError) { return m_upDoc->f_WriteTo(l_oPath, l_pError); }, this);
    m_pBackup->f_AddMenu(l_pFile, this);
    connect(m_pBackup, &cAutoBackup::f_Message, this, [this](const QString& l_oT) { f_Say(l_oT); });
    l_pFile->addSeparator();
    l_pFile->addAction(tr("E&xit"), this, &QWidget::close);
    QMenu* l_pEdit = menuBar()->addMenu(tr("&Edit"));
    QAction* l_pUndo = m_upDoc->f_Undo().createUndoAction(this, tr("Undo"));
    l_pUndo->setShortcut(QKeySequence::Undo);
    QAction* l_pRedo = m_upDoc->f_Undo().createRedoAction(this, tr("Redo"));
    l_pRedo->setShortcut(QKeySequence::Redo);
    l_pEdit->addAction(l_pUndo);
    l_pEdit->addAction(l_pRedo);
    l_pEdit->addSeparator();
    l_pEdit->addAction(tr("Duplicate"), QKeySequence(Qt::CTRL | Qt::Key_D), this, [this] { f_Duplicate(); });
    l_pEdit->addAction(tr("Delete"), QKeySequence::Delete, this, [this] { f_Delete(); });
    Language::f_AddToggle(menuBar());
    connect(Language::cNotifier::f_Instance(), &Language::cNotifier::f_Changed, this, [this] { if (!m_upDoc->f_Name().isEmpty()) f_Changed(); });
}

QWidget* cCinematicWindow::f_BuildLeft() {
    auto* l_pW = new QWidget();
    auto* l_pV = new QVBoxLayout(l_pW);
    l_pV->setContentsMargins(4, 4, 4, 4);
    m_pScenes = new QComboBox();
    m_pScenes->addItems(m_upDoc->f_Scenes());
    connect(m_pScenes, &QComboBox::activated, this, [this] {
        const QString l_oTo = m_pScenes->currentText();
        if (l_oTo == m_upDoc->f_Name()) return;
        if (f_LetGo()) f_Open(l_oTo);
        else { const QSignalBlocker l_oStill(m_pScenes); m_pScenes->setCurrentText(m_upDoc->f_Name()); }
    });
    l_pV->addWidget(m_pScenes);
    m_pPlayedBy = new QLabel();
    m_pPlayedBy->setWordWrap(true);
    m_pPlayedBy->setTextInteractionFlags(Qt::TextSelectableByMouse);
    l_pV->addWidget(m_pPlayedBy);
    m_pTree = new QTreeWidget();
    m_pTree->setHeaderHidden(true);
    connect(m_pTree, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* l_pI) {
        if (m_bShowing || !l_pI || l_pI->data(0, Qt::UserRole).isNull()) return;
        sPick l_oP = m_oPick;
        l_oP.m_eKind = (sPick::eKind)l_pI->data(0, Qt::UserRole).toInt();
        l_oP.m_strName = l_pI->data(0, Qt::UserRole + 1).toString().toStdString();
        if (l_oP.m_eKind == sPick::eKind::Step) l_oP.m_iStep = l_pI->data(0, Qt::UserRole + 2).toInt();
        QTimer::singleShot(0, this, [this, l_oP] { f_Pick(l_oP); });   // (the tree is made again: not inside its own signal)
    });
    l_pV->addWidget(m_pTree, 1);
    struct sButton { QString m_oText; std::function<void()> m_fn; };
    const std::vector<std::vector<sButton>> l_vRows = {
        {{tr("+ Step"), [this] { f_AddStep(); }}, {tr("+ Person"), [this] { f_AddPerson(); }}, {tr("+ Mark"), [this] { f_AddMark(); }}},
        {{tr("Step up"), [this] { f_MoveStep(-1); }}, {tr("Step down"), [this] { f_MoveStep(1); }}, {tr("Delete"), [this] { f_Delete(); }}}};
    for (const auto& l_vRow : l_vRows) {
        auto* l_pH = new QHBoxLayout();
        for (const sButton& l_oB : l_vRow) { auto* l_pB = new QPushButton(l_oB.m_oText); connect(l_pB, &QPushButton::clicked, this, l_oB.m_fn); l_pH->addWidget(l_pB); }
        l_pV->addLayout(l_pH);
    }
    return l_pW;
}

QWidget* cCinematicWindow::f_BuildMiddle() {
    auto* l_pW = new QWidget();
    auto* l_pV = new QVBoxLayout(l_pW);
    l_pV->setContentsMargins(4, 4, 4, 4);
    auto* l_pTop = new QHBoxLayout();
    m_pPlay = new QPushButton(tr("Play"));
    m_pPlay->setShortcut(QKeySequence(Qt::Key_F5));
    m_pPlay->setToolTip(tr("Play / pause (F5). In the picture: Enter goes on, up and down choose an answer."));
    connect(m_pPlay, &QPushButton::clicked, this, [this] { f_Play(!m_bPlaying); });
    l_pTop->addWidget(m_pPlay);
    auto* l_pStart = new QPushButton(tr("From the start"));
    connect(l_pStart, &QPushButton::clicked, this, [this] { f_Play(false); sPick l_oP; l_oP.m_eKind = sPick::eKind::Step; f_Pick(l_oP); m_pLine->f_SetHead(0); f_Play(true); });
    l_pTop->addWidget(l_pStart);
    auto* l_pSpeed = new QComboBox();
    for (double l_dS : {0.25, 0.5, 1.0, 2.0}) l_pSpeed->addItem(QStringLiteral("x %1").arg(l_dS), l_dS);
    l_pSpeed->setCurrentIndex(2);
    connect(l_pSpeed, &QComboBox::currentIndexChanged, this, [this, l_pSpeed] { m_pView->f_SetTimeScale(l_pSpeed->currentData().toDouble()); });
    l_pTop->addWidget(l_pSpeed);
    auto* l_pShape = new QComboBox();
    l_pShape->addItem(tr("Fill"), 0.0);
    l_pShape->addItem(tr("Wide 16:9"), 16.0 / 9.0);
    l_pShape->addItem(tr("Upright 9:16"), 9.0 / 16.0);
    connect(l_pShape, &QComboBox::currentIndexChanged, this, [this, l_pShape] { m_pBox->f_SetAspect(l_pShape->currentData().toDouble()); f_ShowPicture(); });
    l_pTop->addWidget(l_pShape);
    m_pWhere = new QLabel();
    l_pTop->addWidget(m_pWhere, 1);
    m_pHandButton = new QPushButton(tr("Move the camera"));
    m_pHandButton->setCheckable(true);
    m_pHandButton->setToolTip(tr("Over the picture: left button turns the view, right button moves it, wheel nearer or farther. Then \"Take this view\"."));
    l_pTop->addWidget(m_pHandButton);
    auto* l_pTake = new QPushButton(tr("Take this view"));
    l_pTake->setToolTip(tr("The picture as it stands becomes the picked camera cue, or a new one at this moment."));
    connect(l_pTake, &QPushButton::clicked, this, [this] { f_TakeView(); });
    l_pTop->addWidget(l_pTake);
    l_pV->addLayout(l_pTop);

    m_pBox = new bed::cAspectBox();
    m_pBox->f_SetChild(m_pView);
    l_pV->addWidget(m_pBox, 1);
    m_pHand = new cCameraHand(m_pView, [this](const sSceneView* l_pV) { if (cCinemaSystem* l_pC = f_Cinema()) l_pC->f_TakeCamera(l_pV); });
    connect(m_pHandButton, &QPushButton::toggled, this, [this](bool l_bOn) {
        if (l_bOn) f_Play(false);
        if (const cCinemaSystem* l_pC = f_Cinema()) m_pHand->f_Hold(l_bOn, l_pC->f_ViewNow());
    });

    auto* l_pCues = new QHBoxLayout();
    const QString l_arrAdd[] = {tr("+ Camera"), tr("+ Movement"), tr("+ Words"), tr("+ Effect"), tr("+ Sound"), tr("+ Story")};
    for (int l_iT = 0; l_iT < 6; l_iT++) {
        auto* l_pB = new QPushButton(l_arrAdd[l_iT]);
        connect(l_pB, &QPushButton::clicked, this, [this, l_iT] { f_AddCue(l_iT); });
        l_pCues->addWidget(l_pB);
    }
    l_pCues->addStretch(1);
    l_pV->addLayout(l_pCues);
    m_pLine = new cTimeLine();
    m_pLine->m_fnSeek = [this](int l_iMs) { f_SeekTo(l_iMs); };
    m_pLine->m_fnPicked = [this](int l_iTrack, int l_iCue) { sPick l_oP = m_oPick; l_oP.m_eKind = sPick::eKind::Cue; l_oP.m_iTrack = l_iTrack; l_oP.m_iCue = l_iCue; f_Pick(l_oP); };
    m_pLine->m_fnMoved = [this](int, int, int l_iAt) { f_SetField(field::g_pszAt, l_iAt); };
    m_pLine->m_fnLength = [this](int, int, int l_iMs) { f_SetField(field::g_pszMs, l_iMs); };
    auto* l_pScroll = new QScrollArea();
    l_pScroll->setWidgetResizable(true);
    l_pScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    l_pScroll->setFixedHeight(250);
    l_pScroll->setWidget(m_pLine);
    l_pV->addWidget(l_pScroll);
    return l_pW;
}

QWidget* cCinematicWindow::f_BuildRight() {
    auto* l_pSplit = new QSplitter(Qt::Vertical);
    m_pPanel = new cPropertyPanel();
    m_pPanel->m_fnSet = [this](const std::string& l_strKey, const ojson& l_jV) { f_SetField(l_strKey, l_jV); };
    m_pPanel->m_fnWhole = [this](const ojson& l_jV) { f_SetWhole(l_jV); };
    l_pSplit->addWidget(m_pPanel);
    auto* l_pW = new QWidget();
    auto* l_pV = new QVBoxLayout(l_pW);
    l_pV->setContentsMargins(4, 0, 4, 4);
    l_pV->addWidget(new QLabel(tr("The scene uses (written into its file; red: missing or wrong):")));
    m_pUses = new QListWidget();
    l_pV->addWidget(m_pUses);
    l_pSplit->addWidget(l_pW);
    l_pSplit->setSizes({640, 240});
    return l_pSplit;
}

// ---- the lists ----

void cCinematicWindow::f_ShowTree() {
    m_bShowing = true;
    m_pTree->clear();
    const ojson& l_jS = m_upDoc->f_Json();
    auto l_fnItem = [&](QTreeWidgetItem* l_pIn, const QString& l_oText, sPick::eKind l_eKind, const std::string& l_strName, int l_iStep) {
        auto* l_pI = l_pIn ? new QTreeWidgetItem(l_pIn, {l_oText}) : new QTreeWidgetItem(m_pTree, {l_oText});
        l_pI->setData(0, Qt::UserRole, (int)l_eKind);
        l_pI->setData(0, Qt::UserRole + 1, QString::fromStdString(l_strName));
        l_pI->setData(0, Qt::UserRole + 2, l_iStep);
        const bool l_bCue = m_oPick.m_eKind == sPick::eKind::Cue && l_eKind == sPick::eKind::Step && l_iStep == m_oPick.m_iStep;
        if (l_bCue || (l_eKind == m_oPick.m_eKind && (l_eKind == sPick::eKind::Scene || (l_eKind == sPick::eKind::Step ? l_iStep == m_oPick.m_iStep : l_strName == m_oPick.m_strName)))) m_pTree->setCurrentItem(l_pI);
        return l_pI;
    };
    auto l_fnHead = [&](const QString& l_oText) { auto* l_pI = new QTreeWidgetItem(m_pTree, {l_oText}); l_pI->setFlags(Qt::ItemIsEnabled); return l_pI; };
    if (l_jS.is_object()) {
        l_fnItem(nullptr, tr("The scene"), sPick::eKind::Scene, std::string(), 0);
        QTreeWidgetItem* l_pSteps = l_fnHead(tr("Steps"));
        int l_iN = 0;
        if (l_jS.contains(field::g_pszSteps)) for (const auto& l_jT : l_jS[field::g_pszSteps]) {
            l_fnItem(l_pSteps, QStringLiteral("%1. %2  (%3)").arg(l_iN + 1).arg(QString::fromStdString(l_jT.value(field::g_pszId, "")), QString::fromStdString(l_jT.value(field::g_pszEnd, cinema_end::g_pszTime))), sPick::eKind::Step, std::string(), l_iN);
            l_iN++;
        }
        QTreeWidgetItem* l_pPeople = l_fnHead(tr("People"));
        if (l_jS.contains(field::g_pszCast)) for (auto l_oIt = l_jS[field::g_pszCast].begin(); l_oIt != l_jS[field::g_pszCast].end(); ++l_oIt)
            l_fnItem(l_pPeople, QString::fromStdString(l_oIt.key() + "  (" + l_oIt.value().value(field::g_pszActor, "") + ")"), sPick::eKind::Person, l_oIt.key(), 0);
        QTreeWidgetItem* l_pMarks = l_fnHead(tr("Marks"));
        if (l_jS.contains(field::g_pszMarks)) for (auto l_oIt = l_jS[field::g_pszMarks].begin(); l_oIt != l_jS[field::g_pszMarks].end(); ++l_oIt)
            l_fnItem(l_pMarks, QString::fromStdString(l_oIt.key()), sPick::eKind::Mark, l_oIt.key(), 0);
    }
    m_pTree->expandAll();
    m_bShowing = false;
}

void cCinematicWindow::f_ShowUses() {
    m_pUses->clear();
    m_iMissing = 0;
    nlohmann::json l_jS = m_upDoc->f_Plain();
    const nlohmann::json l_jUses = cSceneBook::f_Uses(l_jS);
    l_jS[field::g_pszUses] = l_jUses;   // (saving writes it: not a mistake of the author's)
    for (const std::string& l_strP : cSceneBook::f_Problems(l_jS, m_oCatalog.m_oNames)) {
        auto* l_pI = new QListWidgetItem(QStringLiteral("✖ ") + QString::fromStdString(l_strP), m_pUses);
        l_pI->setForeground(QColor(220, 70, 60));
        m_iMissing++;
    }
    for (auto l_oIt = l_jUses.begin(); l_oIt != l_jUses.end(); ++l_oIt)
        for (const auto& l_jN : l_oIt.value()) m_pUses->addItem(QStringLiteral("%1:  %2").arg(QString::fromStdString(l_oIt.key()), QString::fromStdString(l_jN.get<std::string>())));
    const std::string l_strName = m_upDoc->f_Name().toStdString();
    const auto l_itE = m_oCatalog.m_mapEventOf.find(l_strName), l_itF = m_oCatalog.m_mapFloorOf.find(l_strName);
    m_pPlayedBy->setText(l_itE == m_oCatalog.m_mapEventOf.end()
        ? tr("No event plays it yet. Give an event this action: %1").arg(QStringLiteral("{\"type\": \"cinematic\", \"scene\": \"%1\"}").arg(m_upDoc->f_Name()))
        : tr("Played by %1 on %2").arg(QString::fromStdString(l_itE->second), l_itF == m_oCatalog.m_mapFloorOf.end() ? QStringLiteral("?") : QString::fromStdString(l_itF->second)));
}

}  // namespace cined
