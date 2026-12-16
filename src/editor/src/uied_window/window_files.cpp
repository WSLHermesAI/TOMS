// window_files.cpp -- the UI editor's files (uied_window.h): the list, the open texts, the preview of what is typed, Save,
// Revert, and a file changed by another program.
#include "uied_window.h"
#include "bgfx_viewport.h"
#include "rml_ui.h"
#include "cursor_hint.h"
#include "uied_code_edit.h"
#include "uied_logic.h"

#include <RmlUi/Core.h>

#include <QCloseEvent>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QFont>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextDocumentLayout>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QTextCursor>
#include <QTextDocument>

using toms::next::cRmlUi;

QString cUiEditorWindow::f_PathOf(const QString& l_oName) const {
    return QDir(m_oTutorialFiles.contains(l_oName) ? m_oTutorialDir : m_oUiDir).filePath(l_oName);
}

QString cUiEditorWindow::f_ReadDisk(const QString& l_oName, bool* l_pCrlf) const {
    QFile l_oF(f_PathOf(l_oName));
    if (!l_oF.open(QIODevice::ReadOnly)) return QString();
    QString l_oT = QString::fromUtf8(l_oF.readAll());
    if (l_pCrlf) *l_pCrlf = l_oT.contains(QStringLiteral("\r\n"));
    l_oT.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    return l_oT;
}

void cUiEditorWindow::f_RefreshFileList() {
    const QSignalBlocker l_oBlock(m_pFiles);
    const QStringList l_oAll = uied::f_UiFiles(m_oUiDir);
    m_pFiles->clear();
    auto l_fnHeader = [this](const QString& l_oTitle) {   // a group's title: not a file, not selectable
        auto* l_pIt = new QListWidgetItem(l_oTitle);
        l_pIt->setFlags(Qt::NoItemFlags);
        QFont l_oF = l_pIt->font();
        l_oF.setBold(true);
        l_pIt->setFont(l_oF);
        m_pFiles->addItem(l_pIt);
    };
    auto l_fnAddFile = [this](const QString& l_oF) {
        auto* l_pIt = new QListWidgetItem((f_IsModified(l_oF) ? QStringLiteral("● ") : QStringLiteral("   ")) + l_oF);
        l_pIt->setData(Qt::UserRole, l_oF);
        const QString l_oWhy = m_oRelatedWhy.value(l_oF);
        if (l_oWhy == QStringLiteral("shown")) l_pIt->setToolTip(tr("The game shows this document now"));
        else if (!l_oWhy.isEmpty()) l_pIt->setToolTip(tr("A style sheet %1 links").arg(l_oWhy));
        m_pFiles->addItem(l_pIt);
        if (l_oF == m_oCurrent) m_pFiles->setCurrentItem(l_pIt);
    };
    QStringList l_oShown;
    for (const QString& l_oF : m_oRelated)
        if (l_oAll.contains(l_oF)) l_oShown << l_oF;
    if (!l_oShown.isEmpty()) {
        l_fnHeader(tr("In this preview"));
        for (const QString& l_oF : l_oShown) l_fnAddFile(l_oF);
        l_fnHeader(tr("Other files"));
    }
    for (const QString& l_oF : l_oAll)
        if (!l_oShown.contains(l_oF)) l_fnAddFile(l_oF);
    for (const QString& l_oF : m_oTutorialFiles) {   // the tutorial's practice screen, after the game's own files
        auto* l_pIt = new QListWidgetItem((f_IsModified(l_oF) ? QStringLiteral("● ") : QStringLiteral("   ")) + l_oF + tr("  (tutorial)"));
        l_pIt->setData(Qt::UserRole, l_oF);
        l_pIt->setToolTip(tr("The UI editor tutorial's practice screen (docs/examples/ui_tutorial): Preview \"Practice screen\" shows it"));
        m_pFiles->addItem(l_pIt);
        if (l_oF == m_oCurrent) m_pFiles->setCurrentItem(l_pIt);
    }
}

int cUiEditorWindow::f_FileCount() const { return m_pFiles->count(); }

bool cUiEditorWindow::f_OpenFile(const QString& l_oName) {
    if (!QFileInfo::exists(f_PathOf(l_oName))) return false;
    if (!m_oBuffers.contains(l_oName)) {
        sBuffer l_oB;
        l_oB.m_oDisk = f_ReadDisk(l_oName, &l_oB.m_bCrlf);
        l_oB.m_pDoc = new QTextDocument(this);
        l_oB.m_pDoc->setDocumentLayout(new QPlainTextDocumentLayout(l_oB.m_pDoc));
        l_oB.m_pDoc->setDefaultFont(m_pEdit->font());
        m_bLoading = true;
        l_oB.m_pDoc->setPlainText(l_oB.m_oDisk);
        m_bLoading = false;
        l_oB.m_pDoc->setModified(false);
        l_oB.m_pHighlighter = new cUiHighlighter(l_oB.m_pDoc, l_oName.endsWith(QStringLiteral(".rcss")) ? cUiHighlighter::eKind::Rcss
                                                                                      : cUiHighlighter::eKind::Rml);
        connect(l_oB.m_pDoc, &QTextDocument::contentsChanged, this, [this, l_oName] { if (!m_bLoading) f_Edited(l_oName); });
        m_oBuffers.insert(l_oName, l_oB);
    }
    m_oCurrent = l_oName;
    m_pEdit->setDocument(m_oBuffers[l_oName].m_pDoc);
    f_RefreshFileList();
    setWindowTitle(tr("TOMS UI Editor — %1").arg(l_oName));
    return true;
}

QString cUiEditorWindow::f_Text(const QString& l_oName) const {
    return m_oBuffers.contains(l_oName) ? m_oBuffers[l_oName].m_pDoc->toPlainText() : QString();
}

void cUiEditorWindow::f_SetText(const QString& l_oName, const QString& l_oT) {
    if (!f_OpenFile(l_oName)) return;
    QTextCursor l_oC(m_oBuffers[l_oName].m_pDoc);
    l_oC.select(QTextCursor::Document);
    l_oC.insertText(l_oT);   // one undo step, like a paste
}

bool cUiEditorWindow::f_IsModified(const QString& l_oName) const {
    return m_oBuffers.contains(l_oName) && m_oBuffers[l_oName].m_pDoc->toPlainText() != m_oBuffers[l_oName].m_oDisk;
}

void cUiEditorWindow::f_Edited(const QString& l_oName) {
    Q_UNUSED(l_oName);
    f_RefreshFileList();
    m_oPreviewTimer.start();   // a pause in typing previews it
}

void cUiEditorWindow::f_PreviewNow() {
    m_oPreviewTimer.stop();
    for (auto l_oIt = m_oBuffers.begin(); l_oIt != m_oBuffers.end(); ++l_oIt) {
        if (f_IsModified(l_oIt.key())) cRmlUi::f_SetVirtualFile(l_oIt.key().toStdString(), l_oIt.value().m_pDoc->toPlainText().toStdString());
        else cRmlUi::f_ClearVirtualFile(l_oIt.key().toStdString());
    }
    m_pProblems->clear();
    m_oProblemTargets.clear();
    m_pHint->f_Drop();   // ours, not the game's: made again over the reloaded documents
    m_pView->f_Session().f_ReloadUi();
    if (m_bPracticeOn) {   // the game reloads its own documents; the practice screen is ours
        cRmlUi* l_pR = m_pView->f_Session().f_Rml();
        if (m_pPracticeDoc && l_pR && l_pR->f_Context() == m_pPracticeCtx) m_pPracticeDoc->Close();
        m_pPracticeDoc = nullptr;
        f_LoadPractice();
    }
}

bool cUiEditorWindow::f_Save(const QString& l_oName) {
    if (!m_oBuffers.contains(l_oName)) return false;
    sBuffer& l_oB = m_oBuffers[l_oName];
    QString l_oT = l_oB.m_pDoc->toPlainText();
    QString l_oOut = l_oB.m_bCrlf ? QString(l_oT).replace(QStringLiteral("\n"), QStringLiteral("\r\n")) : l_oT;
    m_oOwnWrite = l_oName;
    QSaveFile l_oF(f_PathOf(l_oName));
    const bool l_bOk = l_oF.open(QIODevice::WriteOnly) && l_oF.write(l_oOut.toUtf8()) >= 0 && l_oF.commit();
    if (!l_bOk) {
        m_oOwnWrite.clear();
        const QString l_oMsg = tr("%1 could not be saved: %2").arg(l_oName, l_oF.errorString());
        if (m_bQuiet) statusBar()->showMessage(l_oMsg);
        else QMessageBox::warning(this, tr("Save"), l_oMsg);
        return false;
    }
    l_oB.m_oDisk = l_oT;
    l_oB.m_pDoc->setModified(false);
    // QSaveFile replaces the file: watch the new one
    const QString l_oPath = f_PathOf(l_oName);
    m_pWatcher->removePath(l_oPath);
    m_pWatcher->addPath(l_oPath);
    f_PreviewNow();   // the file on disk is the preview now
    f_RefreshFileList();
    statusBar()->showMessage(tr("Saved %1").arg(l_oName), 3000);
    return true;
}

bool cUiEditorWindow::f_SaveAll() {
    bool l_bOk = true;
    for (const QString& l_oN : m_oBuffers.keys())
        if (f_IsModified(l_oN)) l_bOk = f_Save(l_oN) && l_bOk;
    return l_bOk;
}

void cUiEditorWindow::f_Revert(const QString& l_oName) {
    if (!m_oBuffers.contains(l_oName)) return;
    sBuffer& l_oB = m_oBuffers[l_oName];
    l_oB.m_oDisk = f_ReadDisk(l_oName, &l_oB.m_bCrlf);
    QTextCursor l_oC(l_oB.m_pDoc);
    l_oC.select(QTextCursor::Document);
    l_oC.insertText(l_oB.m_oDisk);
    l_oB.m_pDoc->setModified(false);
    f_PreviewNow();
    f_RefreshFileList();
}

void cUiEditorWindow::f_DiskChanged(const QString& l_oPath) {
    const QString l_oName = QFileInfo(l_oPath).fileName();
    if (l_oName == m_oOwnWrite) { m_oOwnWrite.clear(); return; }
    if (!m_pWatcher->files().contains(l_oPath) && QFileInfo::exists(l_oPath)) m_pWatcher->addPath(l_oPath);
    if (!m_oBuffers.contains(l_oName)) return;
    sBuffer& l_oB = m_oBuffers[l_oName];
    const QString l_oNow = f_ReadDisk(l_oName, &l_oB.m_bCrlf);
    if (l_oNow == l_oB.m_oDisk) return;
    if (!f_IsModified(l_oName)) {   // not changed here: take the new text
        l_oB.m_oDisk = l_oNow;
        m_bLoading = true;
        l_oB.m_pDoc->setPlainText(l_oNow);
        m_bLoading = false;
        l_oB.m_pDoc->setModified(false);
        statusBar()->showMessage(tr("%1 changed on disk: reloaded").arg(l_oName), 4000);
    } else {
        l_oB.m_oDisk = l_oNow;   // ours stays; saving it replaces theirs
        statusBar()->showMessage(tr("%1 changed on disk, and here too: your text is kept (Revert File takes theirs)").arg(l_oName));
    }
    f_RefreshFileList();
}

bool cUiEditorWindow::f_AskToSave() {
    QStringList l_oChanged;
    for (const QString& l_oN : m_oBuffers.keys())
        if (f_IsModified(l_oN)) l_oChanged << l_oN;
    if (l_oChanged.isEmpty() || m_bQuiet) return true;
    const auto l_eR = QMessageBox::question(this, tr("Unsaved changes"),
                                         tr("These files have changes that are not saved:\n%1\n\nSave them?").arg(l_oChanged.join(QLatin1Char('\n'))),
                                         QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    if (l_eR == QMessageBox::Cancel) return false;
    return l_eR == QMessageBox::Discard || f_SaveAll();
}

void cUiEditorWindow::closeEvent(QCloseEvent* l_pE) {
    if (!f_AskToSave()) { l_pE->ignore(); return; }
    l_pE->accept();
}
