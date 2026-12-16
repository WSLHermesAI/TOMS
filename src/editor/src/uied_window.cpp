// uied_window.cpp -- see uied_window.h: the window made, the preview, and which files it shows. The rest is in uied_window/:
//   window_build.cpp    the panels, the actions, the menus, the tool bar
//   window_files.cpp    the file list, the open texts, Save and Revert
//   window_inspect.cpp  the Problems list and the Inspector
//   cursor_hint.h           cUiHint: what the text cursor is on glows in the game
#include "uied_window.h"

#include "Language.h"
#include "bgfx_viewport.h"
#include "game.h"
#include "rml_ui.h"
#include "uied_code_edit.h"
#include "uied_logic.h"
#include "uied_window/cursor_hint.h"

#include <RmlUi/Core.h>

#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QTextCursor>
#include <QTextDocument>
#include <QUrl>

#include <algorithm>

using toms::next::cRmlUi;

cUiEditorWindow::cUiEditorWindow(QWidget* l_pParent) : QMainWindow(l_pParent) {
    setWindowTitle(tr("TOMS UI Editor"));
    resize(1600, 900);
    m_oPreviewTimer.setSingleShot(true);
    m_oPreviewTimer.setInterval(300);
    connect(&m_oPreviewTimer, &QTimer::timeout, this, &cUiEditorWindow::f_PreviewNow);
    f_BuildUi();
    m_oUiDir = QDir(m_pView->f_AssetDir()).filePath(QStringLiteral("ui"));
    m_oScenariosDir = QDir::cleanPath(QDir(m_pView->f_AssetDir()).filePath(QStringLiteral("../../tests/scenarios")));
    m_oDocsDir = QDir::cleanPath(QDir(m_pView->f_AssetDir()).filePath(QStringLiteral("../../docs")));
    m_oTutorialDir = QDir(m_oDocsDir).filePath(QStringLiteral("examples/ui_tutorial"));
    m_oTutorialFiles = uied::f_UiFiles(m_oTutorialDir);
    m_oPracticeTimer.setInterval(200);
    connect(&m_oPracticeTimer, &QTimer::timeout, this, &cUiEditorWindow::f_LoadPractice);
    f_RefreshFileList();
    f_FillPreviewList();
    m_pWatcher = new QFileSystemWatcher(this);
    for (const QString& l_oF : uied::f_UiFiles(m_oUiDir) + m_oTutorialFiles) m_pWatcher->addPath(f_PathOf(l_oF));
    connect(m_pWatcher, &QFileSystemWatcher::fileChanged, this, &cUiEditorWindow::f_DiskChanged);
    // RmlUi's warnings and errors: the Problems list (queued: RmlUi may log in the middle of a reload).
    cRmlUi::f_SetLogListener([this](int l_iLevel, const std::string& l_strMessage) {
        if (l_iLevel < 1) return;
        const QString l_oM = QString::fromStdString(l_strMessage);
        QMetaObject::invokeMethod(this, [this, l_iLevel, l_oM] { f_AddProblem(l_iLevel, l_oM); }, Qt::QueuedConnection);
    });
    // The languages are known once the game runs.
    m_oLangTimer.setInterval(500);
    connect(&m_oLangTimer, &QTimer::timeout, this, &cUiEditorWindow::f_FillLanguages);
    m_oLangTimer.start();
    // The hint: what the text cursor is on glows in the game (cUiHint), re-placed as things move.
    m_pHint = new cUiHint(m_pView, this);
    m_pHint->m_fnSay = [this](const QString& l_oText, int l_iMs) { statusBar()->showMessage(l_oText, l_iMs); };
    connect(m_pEdit, &QPlainTextEdit::cursorPositionChanged, this, &cUiEditorWindow::f_CursorMoved);
    // What the preview shows: its documents and their style sheets, at the top of the file list.
    m_oRelatedTimer.setInterval(500);
    connect(&m_oRelatedTimer, &QTimer::timeout, this, &cUiEditorWindow::f_UpdateRelated);
    m_oRelatedTimer.start();
    const QStringList l_oAll = uied::f_UiFiles(m_oUiDir);
    if (l_oAll.contains(QStringLiteral("battle.rml"))) f_OpenFile(QStringLiteral("battle.rml"));
    else if (!l_oAll.isEmpty()) f_OpenFile(l_oAll.first());
}

cUiEditorWindow::~cUiEditorWindow() {
    cRmlUi::f_SetLogListener(nullptr);
    for (auto l_oIt = m_oBuffers.begin(); l_oIt != m_oBuffers.end(); ++l_oIt) cRmlUi::f_ClearVirtualFile(l_oIt.key().toStdString());
}

// ---- the preview ----

void cUiEditorWindow::f_FillPreviewList() {
    m_pPreview->clear();
    m_oPreviewPaths.clear();
    m_pPreview->addItem(tr("Title screen"));
    m_oPreviewPaths << QString();
    if (!m_oTutorialFiles.isEmpty()) {
        m_pPreview->addItem(tr("Practice screen (tutorial)"));
        m_oPreviewPaths << QStringLiteral("practice");
    }
    // the test scenarios by screen (the player menu's tabs each their own), in the game's order
    QDir l_oD(m_oScenariosDir);
    struct sEntry { int m_iOrder; QString m_oLabel, m_oPath; };
    QList<sEntry> l_oEntries;
    for (const QString& l_oName : l_oD.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
        const QString l_oFile = l_oD.filePath(l_oName + QStringLiteral("/scenario.json"));
        if (!QFileInfo::exists(l_oFile)) continue;
        int l_iOrder = 0;
        const QString l_oLabel = uied::f_PreviewLabel(uied::f_ReadScenario(l_oFile), l_oName, &l_iOrder);
        l_oEntries.push_back({l_iOrder, l_oLabel, l_oD.filePath(l_oName)});
    }
    std::stable_sort(l_oEntries.begin(), l_oEntries.end(), [](const sEntry& l_oA, const sEntry& l_oB) { return l_oA.m_iOrder < l_oB.m_iOrder; });
    for (const sEntry& l_oE : l_oEntries) {
        m_pPreview->addItem(l_oE.m_oLabel);
        m_oPreviewPaths << l_oE.m_oPath;
    }
}

void cUiEditorWindow::f_StartPreviewAt(int l_iIndex) {
    m_pPreview->setCurrentIndex(l_iIndex);
    f_StartPreview(l_iIndex);
}

void cUiEditorWindow::f_StartPreview(int l_iIndex) {
    if (l_iIndex < 0 || l_iIndex >= m_oPreviewPaths.size()) return;
    m_bOpenRelated = true;   // its first document opens once the game shows it (updateRelated)
    m_bPracticeOn = m_oPreviewPaths[l_iIndex] == QStringLiteral("practice");
    m_pPracticeDoc = nullptr;   // a restarted game has a new UI context: the old document went with the old one
    m_pPracticeCtx = nullptr;
    f_PreviewNow();
    if (m_bPracticeOn) {   // over the map of a new game, so the HUD's values ({{hud.res_line}}) are real
        QString l_oErr;
        if (!m_pView->f_StartScenario(QDir(m_oScenariosDir).filePath(QStringLiteral("stage_new_game")), l_oErr))
            statusBar()->showMessage(l_oErr);
        m_oPracticeTimer.start();
        return;
    }
    if (m_oPreviewPaths[l_iIndex].isEmpty()) {
        m_pView->f_RestartGame();
        return;
    }
    QString l_oErr;
    if (!m_pView->f_StartScenario(m_oPreviewPaths[l_iIndex], l_oErr)) {
        if (m_bQuiet) statusBar()->showMessage(l_oErr);
        else QMessageBox::warning(this, tr("Preview"), tr("The scenario could not start:\n%1").arg(l_oErr));
    }
}

void cUiEditorWindow::f_LoadPractice() {
    cRmlUi* l_pR = m_pView->f_Session().f_Rml();
    if (!m_bPracticeOn) { m_oPracticeTimer.stop(); return; }
    if (!l_pR || !l_pR->f_Ready() || !m_pView->f_Session().f_Game() || m_pPracticeDoc) return;   // not up yet: the timer tries again
    m_oPracticeTimer.stop();
    Rml::Context* l_pCtx = l_pR->f_Context();
    m_pPracticeDoc = l_pCtx->LoadDocument(f_PathOf(QStringLiteral("practice.rml")).toStdString());
    m_pPracticeCtx = l_pCtx;
    if (m_pPracticeDoc) m_pPracticeDoc->Show();
    else statusBar()->showMessage(tr("practice.rml could not be loaded: see Problems"));
}

void cUiEditorWindow::f_OpenPracticeScreen() {
    const int l_iI = m_oPreviewPaths.indexOf(QStringLiteral("practice"));
    if (l_iI < 0) {
        statusBar()->showMessage(tr("The practice screen (docs/examples/ui_tutorial) is not in this copy of the editor's repo"));
        return;
    }
    f_StartPreviewAt(l_iI);
    f_OpenFile(QStringLiteral("practice.rcss"));
}

void cUiEditorWindow::f_OpenTutorial() {
    const QString l_oDoc = QDir(m_oDocsDir).filePath(Language::f_Current() == Language::eLang::Chinese ? QStringLiteral("zh_TW/37_UI_EDITOR.md")
                                                                                                : QStringLiteral("10_UI_EDITOR.md"));
    if (!QFileInfo::exists(l_oDoc) || !QDesktopServices::openUrl(QUrl::fromLocalFile(l_oDoc))) {
        const QString l_oMsg = tr("The tutorial is docs/gameplay/10_UI_EDITOR.md in the TOMS repo; it could not be opened from here.");
        if (m_bQuiet) statusBar()->showMessage(l_oMsg);
        else QMessageBox::information(this, tr("UI Editor Tutorial"), l_oMsg);
    }
}

void cUiEditorWindow::f_FillLanguages() {
    cGame* l_pG = m_pView->f_Session().f_Game();
    if (!l_pG) return;
    m_oLangTimer.stop();
    const QSignalBlocker l_oBlock(m_pLang);
    m_pLang->clear();
    for (const auto& l_oLi : l_pG->f_Locale().f_Languages())
        m_pLang->addItem(QStringLiteral("%1  (%2)").arg(QString::fromStdString(l_oLi.m_strName), QString::fromStdString(l_oLi.m_strCode)),
                       QString::fromStdString(l_oLi.m_strCode));
    m_pLang->setCurrentIndex(m_pLang->findData(QString::fromStdString(l_pG->f_Locale().f_LanguageCode())));
}

void cUiEditorWindow::f_PlaceCursor(int l_iPos) {
    QTextCursor l_oC = m_pEdit->textCursor();
    l_oC.setPosition(std::clamp(l_iPos, 0, m_pEdit->document()->characterCount() - 1));
    m_pEdit->setTextCursor(l_oC);
}

// the hint's and the preview's own files, asked by the tests
QStringList cUiEditorWindow::f_HintSelectors() const { return m_pHint->f_Selectors(); }
int cUiEditorWindow::f_HintCount() const { return m_pHint->f_Count(); }
void cUiEditorWindow::f_UpdateHint() { m_pHint->f_Update(); }

void cUiEditorWindow::f_CursorMoved() {
    m_pHint->f_SetCursor(m_oCurrent, m_pEdit->toPlainText(), m_pEdit->textCursor().position());
}

// The documents the game's UI shows now (each .rml), then the style sheets each links, in that order without repeats.
void cUiEditorWindow::f_UpdateRelated() {
    cRmlUi* l_pR = m_pView->f_Session().f_Rml();
    Rml::Context* l_pCtx = l_pR && l_pR->f_Ready() ? l_pR->f_Context() : nullptr;
    if (!l_pCtx) return;
    QStringList l_oFiles;
    QMap<QString, QString> l_oWhy;
    for (int l_iI = 0; l_iI < l_pCtx->GetNumDocuments(); l_iI++) {
        Rml::ElementDocument* l_pD = l_pCtx->GetDocument(l_iI);
        if (!l_pD || !l_pD->IsVisible() || m_pHint->f_IsOurs(l_pD)) continue;   // (the hint is ours, not a screen of the game)
        const QString l_oRml = QFileInfo(QString::fromStdString(l_pD->GetSourceURL())).fileName();
        if (l_oRml.isEmpty() || l_oFiles.contains(l_oRml)) continue;
        l_oFiles << l_oRml;
        l_oWhy[l_oRml] = QStringLiteral("shown");
        const QString l_oSrc = m_oBuffers.contains(l_oRml) ? f_Text(l_oRml) : f_ReadDisk(l_oRml);
        for (const QString& l_oHref : uied::f_LinkedStyleSheets(l_oSrc)) {
            const QString l_oSheet = QFileInfo(l_oHref).fileName();
            if (l_oFiles.contains(l_oSheet)) continue;
            l_oFiles << l_oSheet;
            l_oWhy[l_oSheet] = l_oRml;
        }
    }
    // the .rml files first (what is on screen), then the sheets
    std::stable_partition(l_oFiles.begin(), l_oFiles.end(), [](const QString& l_oF) { return l_oF.endsWith(QStringLiteral(".rml")); });
    if (l_oFiles == m_oRelated) return;
    m_oRelated = l_oFiles;
    m_oRelatedWhy = l_oWhy;
    f_RefreshFileList();
    QStringList l_oRmls;
    for (const QString& l_oF : l_oFiles)
        if (l_oF.endsWith(QStringLiteral(".rml"))) l_oRmls << l_oF;
    if (!l_oRmls.isEmpty())
        statusBar()->showMessage(tr("This preview shows %1 (its files are at the top of the list)").arg(l_oRmls.join(QStringLiteral(", "))), 6000);
    // a new preview: open its document, unless the file being edited is already one of its files
    if (m_bOpenRelated && !l_oRmls.isEmpty()) {
        m_bOpenRelated = false;
        if (!m_oRelated.contains(m_oCurrent)) f_OpenFile(l_oRmls.last());   // the last shown is the one on top
    }
}
