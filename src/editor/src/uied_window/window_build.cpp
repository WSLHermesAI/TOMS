// window_build.cpp -- the UI editor's window put together (uied_window.h): the panels, the actions, the menus, the tool bar.
#include "uied_window.h"
#include "bgfx_viewport.h"
#include "game.h"
#include "rml_ui.h"
#include "cursor_hint.h"
#include "uied_code_edit.h"

#include <QAction>
#include <QComboBox>
#include <QDockWidget>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QSplitter>
#include <QStatusBar>
#include <QToolBar>
#include <QVBoxLayout>

using toms::next::cRmlUi;

// what the menus and the tool bar share while the window is built
struct cUiEditorWindow::sActions {
    QAction *m_pSave = nullptr, *m_pSaveAll = nullptr, *m_pRevert = nullptr, *m_pInspect = nullptr, *m_pDebugger = nullptr;
    QAction *m_pRestart = nullptr, *m_pHint = nullptr;
    QDockWidget *m_pProblemsDock = nullptr, *m_pInspectDock = nullptr;
};

void cUiEditorWindow::f_BuildUi() {
    sActions l_oA;
    f_BuildPanels(l_oA);
    f_BuildActions(l_oA);
    f_BuildMenus(l_oA);
    f_BuildToolBar(l_oA);

    connect(m_pFiles, &QListWidget::currentRowChanged, this, [this](int l_iRow) {
        if (l_iRow >= 0) f_OpenFile(m_pFiles->item(l_iRow)->data(Qt::UserRole).toString());
    });
    connect(m_pProblems, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* l_pIt) { f_OpenProblem(m_pProblems->row(l_pIt)); });
    connect(m_pRules, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* l_pIt) { f_OpenRule(m_pRules->row(l_pIt)); });
    connect(m_pView, &cBgfxViewport::f_StatusMessage, this, [this](const QString& l_oM) { statusBar()->showMessage(l_oM, 4000); });
    connect(m_pView, &cBgfxViewport::f_StartFailed, this, [this](const QString& l_oTitle, const QString& l_oText) {
        if (m_bQuiet) { statusBar()->showMessage(l_oTitle + QStringLiteral(": ") + l_oText); return; }
        QMessageBox::warning(this, l_oTitle, l_oText);
    });
    statusBar()->showMessage(tr("Type to see the change in the game. Ctrl+S saves; nothing on disk changes before that."));
}

void cUiEditorWindow::f_BuildPanels(sActions& l_oA) {
    m_pFiles = new QListWidget;
    m_pEdit = new cUiCodeEdit;
    m_pEdit->setPlaceholderText(tr("Pick a file on the left"));
    m_pView = new cBgfxViewport;
    m_pView->setMinimumSize(512, 384);

    auto* l_pSplit = new QSplitter(Qt::Horizontal);
    l_pSplit->addWidget(m_pFiles);
    l_pSplit->addWidget(m_pEdit);
    l_pSplit->addWidget(m_pView);
    l_pSplit->setStretchFactor(0, 0);
    l_pSplit->setStretchFactor(1, 3);
    l_pSplit->setStretchFactor(2, 4);
    l_pSplit->setSizes({180, 620, 800});
    setCentralWidget(l_pSplit);

    m_pProblems = new QListWidget;
    l_oA.m_pProblemsDock = new QDockWidget(tr("Problems"), this);
    l_oA.m_pProblemsDock->setObjectName(QStringLiteral("ProblemsDock"));
    l_oA.m_pProblemsDock->setWidget(m_pProblems);
    addDockWidget(Qt::BottomDockWidgetArea, l_oA.m_pProblemsDock);

    auto* l_pInspector = new QWidget;
    auto* l_pIl = new QVBoxLayout(l_pInspector);
    l_pIl->setContentsMargins(4, 4, 4, 4);
    m_pInspectLabel = new QLabel(tr("Inspect (Ctrl+I), then click an element in the game."));
    m_pInspectLabel->setWordWrap(true);
    m_pInspectLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_pRules = new QListWidget;
    l_pIl->addWidget(m_pInspectLabel);
    l_pIl->addWidget(m_pRules);
    l_oA.m_pInspectDock = new QDockWidget(tr("Inspector"), this);
    l_oA.m_pInspectDock->setObjectName(QStringLiteral("InspectorDock"));
    l_oA.m_pInspectDock->setWidget(l_pInspector);
    addDockWidget(Qt::BottomDockWidgetArea, l_oA.m_pInspectDock);
    splitDockWidget(l_oA.m_pProblemsDock, l_oA.m_pInspectDock, Qt::Horizontal);
}

void cUiEditorWindow::f_BuildActions(sActions& l_oA) {
    l_oA.m_pSave = new QAction(tr("&Save"), this);
    l_oA.m_pSave->setShortcut(QKeySequence::Save);
    connect(l_oA.m_pSave, &QAction::triggered, this, [this] { if (!m_oCurrent.isEmpty()) f_Save(m_oCurrent); });
    l_oA.m_pSaveAll = new QAction(tr("Save &All"), this);
    l_oA.m_pSaveAll->setShortcut(QKeySequence(tr("Ctrl+Shift+S")));
    connect(l_oA.m_pSaveAll, &QAction::triggered, this, &cUiEditorWindow::f_SaveAll);
    l_oA.m_pRevert = new QAction(tr("&Revert File"), this);
    l_oA.m_pRevert->setToolTip(tr("Drop this file's changes: back to the text on disk"));
    connect(l_oA.m_pRevert, &QAction::triggered, this, [this] { if (!m_oCurrent.isEmpty()) f_Revert(m_oCurrent); });
    l_oA.m_pInspect = new QAction(tr("&Inspect"), this);
    l_oA.m_pInspect->setCheckable(true);
    l_oA.m_pInspect->setShortcut(QKeySequence(tr("Ctrl+I")));
    l_oA.m_pInspect->setToolTip(tr("A click in the game picks the UI element under the mouse instead of pressing it (Ctrl+I)"));
    connect(l_oA.m_pInspect, &QAction::toggled, this, [this](bool l_bOn) {
        m_pView->f_SetInspectMode(l_bOn);
        statusBar()->showMessage(l_bOn ? tr("Inspect: click an element in the game") : tr("Inspect off: clicks go to the game"), 4000);
    });
    connect(m_pView, &cBgfxViewport::f_InspectClicked, this, &cUiEditorWindow::f_InspectNow);
    l_oA.m_pDebugger = new QAction(tr("RmlUi &Debugger"), this);
    l_oA.m_pDebugger->setShortcut(QKeySequence(Qt::Key_F8));
    l_oA.m_pDebugger->setToolTip(tr("RmlUi's own inspector over the game: the element tree, computed styles, layout boxes (F8)"));
    connect(l_oA.m_pDebugger, &QAction::triggered, this, [this] {
        if (cRmlUi* l_pR = m_pView->f_Session().f_Rml()) l_pR->f_ToggleDebugger();
    });
    l_oA.m_pRestart = new QAction(tr("Restart &Preview"), this);
    l_oA.m_pRestart->setShortcut(QKeySequence(Qt::Key_F5));
    l_oA.m_pRestart->setToolTip(tr("Start the chosen preview again (F5)"));
    connect(l_oA.m_pRestart, &QAction::triggered, this, [this] { f_StartPreview(m_pPreview->currentIndex()); });

    l_oA.m_pHint = new QAction(tr("&Glow What the Cursor Is On"), this);
    l_oA.m_pHint->setCheckable(true);
    l_oA.m_pHint->setChecked(true);
    l_oA.m_pHint->setShortcut(QKeySequence(tr("Ctrl+G")));
    l_oA.m_pHint->setToolTip(tr("The element (in an .rml) or the rule's elements (in an .rcss) under the text cursor glow in the game (Ctrl+G)"));
    connect(l_oA.m_pHint, &QAction::toggled, this, [this](bool l_bOn) {
        if (!l_bOn) { m_pHint->f_SetOff(); return; }
        m_pHint->f_SetOn();
        f_CursorMoved();
    });
}

void cUiEditorWindow::f_BuildMenus(const sActions& l_oA) {
    QMenu* l_pFile = menuBar()->addMenu(tr("&File"));
    l_pFile->addAction(l_oA.m_pSave);
    l_pFile->addAction(l_oA.m_pSaveAll);
    l_pFile->addAction(l_oA.m_pRevert);
    l_pFile->addSeparator();
    l_pFile->addAction(tr("&Quit"), QKeySequence::Quit, this, &QWidget::close);
    QMenu* l_pViewMenu = menuBar()->addMenu(tr("&Preview"));
    l_pViewMenu->addAction(l_oA.m_pRestart);
    l_pViewMenu->addAction(l_oA.m_pInspect);
    l_pViewMenu->addAction(l_oA.m_pHint);
    l_pViewMenu->addAction(l_oA.m_pDebugger);
    l_pViewMenu->addSeparator();
    l_pViewMenu->addAction(l_oA.m_pProblemsDock->toggleViewAction());
    l_pViewMenu->addAction(l_oA.m_pInspectDock->toggleViewAction());
    QMenu* l_pHelp = menuBar()->addMenu(tr("&Help"));
    l_pHelp->addAction(tr("UI Editor &Tutorial"), QKeySequence(Qt::Key_F1), this, &cUiEditorWindow::f_OpenTutorial);
    l_pHelp->addAction(tr("Open &Practice Screen"), this, &cUiEditorWindow::f_OpenPracticeScreen);
}

void cUiEditorWindow::f_BuildToolBar(const sActions& l_oA) {
    m_pPreview = new QComboBox;
    m_pPreview->setToolTip(tr("What the game shows: the title, or a test scenario (tests/scenarios: a battle, a dialogue, the store, ...)"));
    m_pPreview->setMinimumContentsLength(28);
    connect(m_pPreview, qOverload<int>(&QComboBox::activated), this, &cUiEditorWindow::f_StartPreview);
    m_pLang = new QComboBox;
    m_pLang->setToolTip(tr("The game's text in this language (only here: the game's own setting is not changed)"));
    connect(m_pLang, qOverload<int>(&QComboBox::activated), this, [this](int l_iI) {
        if (cGame* l_pG = m_pView->f_Session().f_Game()) l_pG->f_PreviewLanguage(m_pLang->itemData(l_iI).toString().toStdString());
    });

    auto* l_pBar = addToolBar(tr("Main"));
    l_pBar->setObjectName(QStringLiteral("UiEditorToolBar"));
    l_pBar->setMovable(false);
    l_pBar->addAction(l_oA.m_pSave);
    l_pBar->addAction(l_oA.m_pRevert);
    l_pBar->addSeparator();
    l_pBar->addWidget(new QLabel(tr(" Preview ")));
    l_pBar->addWidget(m_pPreview);
    l_pBar->addAction(l_oA.m_pRestart);
    l_pBar->addSeparator();
    l_pBar->addWidget(new QLabel(tr(" Language ")));
    l_pBar->addWidget(m_pLang);
    l_pBar->addSeparator();
    l_pBar->addAction(l_oA.m_pInspect);
    l_pBar->addAction(l_oA.m_pDebugger);
}
