// AnimSetMenu.cpp -- File > Animation Set (AnimSetMenu.h).
#include "AnimSetMenu.h"

#include "AnimDocument.h"
#include "AnimEditor.h"
#include "anim_clip.h"

#include <QApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QMenu>
#include <QMessageBox>

#include <cstdio>

namespace animsetmenu {

namespace {
using eRole = cAnimSetView::eRole;

QString f_Tr(const char* l_pszText) { return QCoreApplication::translate("animsetmenu", l_pszText); }

QString f_StartDir(const cAnimDocument* l_pDoc) {
    const cAnimSetView& l_oSet = l_pDoc->f_SetView();
    if (!l_oSet.f_SetPath().isEmpty()) return QFileInfo(l_oSet.f_SetPath()).absolutePath();
    if (!l_pDoc->f_FilePath().isEmpty()) return QFileInfo(l_pDoc->f_FilePath()).absolutePath();
    const QString l_oRepo = cAnimEditor::f_RepoFile(QStringLiteral("assets/media/anim"));
    return l_oRepo.isEmpty() ? QString() : l_oRepo;
}

void f_Warn(QWidget* l_pHost, const QString& l_oTitle, const QString& l_oText) {
    if (!qApp->property("toms.selftest").toBool()) QMessageBox::warning(l_pHost, l_oTitle, l_oText);
}

// The document becomes a file of the set: its own role keeps its path (an untitled one is saved first).
bool f_DocumentInSet(cAnimEditor* l_pEd) {
    cAnimDocument* l_pDoc = l_pEd->f_Document();
    if (l_pDoc->f_FilePath().isEmpty() && !l_pEd->f_SaveAs()) return false;
    l_pDoc->f_SetView().f_SetPathOf(l_pDoc->f_SetView().f_Role(), QFileInfo(l_pDoc->f_FilePath()).absoluteFilePath());
    return true;
}

void f_Import(cAnimEditor* l_pEd, QWidget* l_pHost, eRole l_eRole) {
    cAnimDocument* l_pDoc = l_pEd->f_Document();
    cAnimSetView& l_oSet = l_pDoc->f_SetView();
    const QString l_oTitle = f_Tr("Import %1").arg(cAnimSetView::f_RoleName(l_eRole));
    const QString l_oPath = QFileDialog::getOpenFileName(l_pHost, l_oTitle, f_StartDir(l_pDoc), f_Tr("Animations (*.anim)"));
    if (l_oPath.isEmpty()) return;
    if (l_eRole == l_oSet.f_Role()) {   // the open file's own role: the imported file is opened in its place
        if (!l_pEd->f_MaybeSave()) return;
        l_oSet.f_SetPathOf(l_eRole, QFileInfo(l_oPath).absoluteFilePath());
        QString l_oErr;
        if (!f_EditRole(l_pEd, l_eRole, &l_oErr)) f_Warn(l_pHost, l_oTitle, l_oErr);
        return;
    }
    // The first import: the open file is the character when a weapon comes, a weapon when the character comes.
    if (!l_oSet.f_HasSet() && l_oSet.f_PathOf(l_oSet.f_Role()).isEmpty())
        l_oSet.f_SetRole(l_eRole == eRole::eCharacter ? eRole::eHeld : eRole::eCharacter);
    if (!f_DocumentInSet(l_pEd)) return;
    QString l_oErr;
    if (!l_oSet.f_LoadPart(l_eRole, l_oPath, &l_oErr)) { f_Warn(l_pHost, l_oTitle, l_oErr); return; }
    l_pDoc->f_SetViewChanged();
}

bool f_SaveSet(cAnimEditor* l_pEd, QWidget* l_pHost, bool l_bAs) {
    cAnimDocument* l_pDoc = l_pEd->f_Document();
    cAnimSetView& l_oSet = l_pDoc->f_SetView();
    if (!f_DocumentInSet(l_pEd)) return false;
    if (l_oSet.f_PathOf(eRole::eCharacter).isEmpty()) {
        f_Warn(l_pHost, f_Tr("Save Animation Set"), f_Tr("The set has no character yet: File > Animation Set > Import Character."));
        return false;
    }
    QString l_oPath = l_oSet.f_SetPath();
    if (l_bAs || l_oPath.isEmpty()) {
        const QString l_oStart = QDir(f_StartDir(l_pDoc)).filePath(QStringLiteral("sets/") +
                                                                    QFileInfo(l_oSet.f_PathOf(eRole::eHeld)).completeBaseName() + QStringLiteral(".animset"));
        l_oPath = QFileDialog::getSaveFileName(l_pHost, f_Tr("Save Animation Set"), l_oStart, f_Tr("Animation sets (*.animset)"));
        if (l_oPath.isEmpty()) return false;
        if (QFileInfo(l_oPath).suffix().isEmpty()) l_oPath += QStringLiteral(".animset");
    }
    QDir().mkpath(QFileInfo(l_oPath).absolutePath());
    QString l_oErr;
    if (!l_oSet.f_SaveSet(l_oPath, &l_oErr)) { f_Warn(l_pHost, f_Tr("Save Animation Set"), l_oErr); return false; }
    l_pDoc->f_SetViewChanged();
    return true;
}
}  // namespace

bool f_OpenSet(cAnimEditor* l_pEd, const QString& l_oPath, eRole l_eRole, QString* l_pError) {
    cAnimSetView l_oRead;
    if (!l_oRead.f_LoadSet(l_oPath, l_pError)) return false;
    if (l_oRead.f_PathOf(l_eRole).isEmpty()) {
        if (l_pError) *l_pError = f_Tr("%1 has no %2").arg(QDir::toNativeSeparators(l_oPath), cAnimSetView::f_RoleName(l_eRole));
        return false;
    }
    l_pEd->f_Document()->f_SetView() = l_oRead;
    return f_EditRole(l_pEd, l_eRole, l_pError);
}

bool f_EditRole(cAnimEditor* l_pEd, eRole l_eRole, QString* l_pError) {
    cAnimDocument* l_pDoc = l_pEd->f_Document();
    const QString l_oFile = l_pDoc->f_SetView().f_PathOf(l_eRole);
    if (l_oFile.isEmpty()) {
        if (l_pError) *l_pError = f_Tr("the set has no %1").arg(cAnimSetView::f_RoleName(l_eRole));
        return false;
    }
    const cAnimSetView l_oKeep = l_pDoc->f_SetView();   // (opening a file leaves the set alone; kept anyway)
    if (!l_pEd->f_OpenFile(l_oFile, false)) {
        if (l_pError) *l_pError = f_Tr("cannot open %1").arg(QDir::toNativeSeparators(l_oFile));
        return false;
    }
    cAnimSetView& l_oSet = l_pDoc->f_SetView();
    l_oSet = l_oKeep;
    l_oSet.f_SetRole(l_eRole);
    const bool l_bOk = l_oSet.f_LoadCompanions(l_pError);
    l_pDoc->f_SetViewChanged();
    return l_bOk;
}

void f_Install(QMenu* l_pFile, cAnimEditor* l_pEd, QWidget* l_pHost) {
    QMenu* l_pMenu = l_pFile->addMenu(f_Tr("Animation &Set"));
    l_pMenu->setToolTipsVisible(true);
    QObject::connect(l_pMenu, &QMenu::aboutToShow, l_pMenu, [l_pMenu, l_pEd, l_pHost] {
        l_pMenu->clear();
        cAnimDocument* l_pDoc = l_pEd->f_Document();
        const cAnimSetView& l_oSet = l_pDoc->f_SetView();
        QAction* l_pOpen = l_pMenu->addAction(f_Tr("&Open Set..."));
        l_pOpen->setToolTip(f_Tr("An .animset: the character opens, its weapons are drawn in its hands"));
        QObject::connect(l_pOpen, &QAction::triggered, l_pMenu, [l_pEd, l_pHost] {
            if (!l_pEd->f_MaybeSave()) return;
            const QString l_oPath = QFileDialog::getOpenFileName(l_pHost, f_Tr("Open Animation Set"), f_StartDir(l_pEd->f_Document()),
                                                                 f_Tr("Animation sets (*.animset)"));
            QString l_oErr;
            if (!l_oPath.isEmpty() && !f_OpenSet(l_pEd, l_oPath, eRole::eCharacter, &l_oErr)) f_Warn(l_pHost, f_Tr("Open Animation Set"), l_oErr);
        });
        QAction* l_pSave = l_pMenu->addAction(f_Tr("&Save Set"));
        l_pSave->setEnabled(l_oSet.f_HasSet());
        QObject::connect(l_pSave, &QAction::triggered, l_pMenu, [l_pEd, l_pHost] { f_SaveSet(l_pEd, l_pHost, false); });
        QAction* l_pSaveAs = l_pMenu->addAction(f_Tr("Save Set &As..."));
        l_pSaveAs->setEnabled(l_oSet.f_HasSet());
        QObject::connect(l_pSaveAs, &QAction::triggered, l_pMenu, [l_pEd, l_pHost] { f_SaveSet(l_pEd, l_pHost, true); });
        QAction* l_pClose = l_pMenu->addAction(f_Tr("&Close Set"));
        l_pClose->setEnabled(l_oSet.f_HasSet() || !l_pDoc->f_HeldFile().isEmpty());
        QObject::connect(l_pClose, &QAction::triggered, l_pMenu, [l_pDoc] {
            l_pDoc->f_SetView().f_Clear();
            l_pDoc->f_SetViewChanged();
        });
        l_pMenu->addSeparator();
        for (eRole l_eR : {eRole::eCharacter, eRole::eHeld, eRole::eHeldFar}) {
            QAction* l_pImp = l_pMenu->addAction(f_Tr("Import %1...").arg(cAnimSetView::f_RoleName(l_eR)));
            l_pImp->setToolTip(l_eR == eRole::eCharacter ? f_Tr("The body's moves: an .anim with the nodes 'hand' (and 'hand_far')")
                               : l_eR == eRole::eHeld   ? f_Tr("A weapon's .anim, drawn at the character's 'hand', in front")
                                                        : f_Tr("A second weapon, drawn at the character's 'hand_far', behind it"));
            QObject::connect(l_pImp, &QAction::triggered, l_pMenu, [l_pEd, l_pHost, l_eR] { f_Import(l_pEd, l_pHost, l_eR); });
        }
        if (!l_oSet.f_PathOf(eRole::eHeldFar).isEmpty() && l_oSet.f_Role() != eRole::eHeldFar) {
            QAction* l_pRemove = l_pMenu->addAction(f_Tr("Remove Far-Hand Weapon"));
            QObject::connect(l_pRemove, &QAction::triggered, l_pMenu, [l_pDoc] {
                l_pDoc->f_SetView().f_LoadPart(eRole::eHeldFar, QString(), nullptr);
                l_pDoc->f_SetViewChanged();
            });
        }
        l_pMenu->addSeparator();
        for (eRole l_eR : {eRole::eCharacter, eRole::eHeld, eRole::eHeldFar}) {   // which file is edited
            const QString l_oFile = l_oSet.f_PathOf(l_eR);
            QAction* l_pEdit = l_pMenu->addAction(f_Tr("Edit %1%2").arg(cAnimSetView::f_RoleName(l_eR),
                                                                    l_oFile.isEmpty() ? QString() : QStringLiteral(": ") + QFileInfo(l_oFile).fileName()));
            l_pEdit->setCheckable(true);
            l_pEdit->setChecked(l_oSet.f_HasSet() && l_oSet.f_Role() == l_eR);
            l_pEdit->setEnabled(!l_oFile.isEmpty() && l_oSet.f_Role() != l_eR);
            QObject::connect(l_pEdit, &QAction::triggered, l_pMenu, [l_pEd, l_pHost, l_eR] {
                if (!l_pEd->f_MaybeSave()) return;
                QString l_oErr;
                if (!f_EditRole(l_pEd, l_eR, &l_oErr)) f_Warn(l_pHost, f_Tr("Animation Set"), l_oErr);
            });
        }
    });
}

int f_HeadlessCheck(const QString& l_oPath) {
    cAnimSetView l_oSet;
    QString l_oErr;
    if (!l_oSet.f_LoadSet(l_oPath, &l_oErr)) { std::fprintf(stderr, "set: %s\n", qPrintable(l_oErr)); return 2; }
    int l_iProblems = 0;
    auto l_fnSay = [&](const QString& l_oText) { std::fprintf(stderr, "set %s: %s\n", qPrintable(QFileInfo(l_oPath).fileName()), qPrintable(l_oText)); l_iProblems++; };
    l_oSet.f_SetRole(eRole::eHeldFar);   // (every other role loads)
    if (!l_oSet.f_LoadPart(eRole::eCharacter, l_oSet.f_PathOf(eRole::eCharacter), &l_oErr)) l_fnSay(l_oErr);
    if (!l_oSet.f_LoadPart(eRole::eHeld, l_oSet.f_PathOf(eRole::eHeld), &l_oErr)) l_fnSay(l_oErr);
    const QString l_oFarPath = l_oSet.f_PathOf(eRole::eHeldFar);
    cAnimSetView l_oFar;
    if (!l_oFarPath.isEmpty() && !l_oFar.f_LoadPart(eRole::eHeldFar, l_oFarPath, &l_oErr)) l_fnSay(l_oErr);
    const cAnimSetView::sPart& l_oChar = l_oSet.f_Part(eRole::eCharacter);
    if (l_oChar.m_oPath.isEmpty()) l_fnSay(f_Tr("no character"));
    for (const toms::anim::sClip& l_oC : l_oChar.m_oFile.m_vClips) {
        if (!toms::anim::f_FindNode(l_oC.m_oRoot, "hand")) l_fnSay(f_Tr("the character's clip %1 has no node 'hand'").arg(QString::fromStdString(l_oC.m_strName)));
        if (!l_oFarPath.isEmpty() && !toms::anim::f_FindNode(l_oC.m_oRoot, "hand_far"))
            l_fnSay(f_Tr("the character's clip %1 has no node 'hand_far' (the far-hand weapon)").arg(QString::fromStdString(l_oC.m_strName)));
    }
    for (const cAnimSetView::sPart* l_pW : {&l_oSet.f_Part(eRole::eHeld), &l_oFar.f_Part(eRole::eHeldFar)}) {
        if (l_pW->m_oPath.isEmpty()) continue;
        if (!l_pW->m_oFile.f_Find(toms::anim::g_pszHeldIdleClip)) l_fnSay(f_Tr("%1 has no clip 'idle' (what it holds)").arg(QFileInfo(l_pW->m_oPath).fileName()));
        for (const cAnimSetView::sAtlas& l_oA : l_pW->m_vAtlases)
            if (!l_oA.m_bOk) l_fnSay(f_Tr("%1: its atlas %2 does not load").arg(QFileInfo(l_pW->m_oPath).fileName(), QDir::toNativeSeparators(l_oA.m_oPath)));
    }
    for (const cAnimSetView::sAtlas& l_oA : l_oChar.m_vAtlases)
        if (!l_oA.m_bOk) l_fnSay(f_Tr("the character's atlas %1 does not load").arg(QDir::toNativeSeparators(l_oA.m_oPath)));
    if (!l_iProblems) std::printf("%s: ok (%zu character clips)\n", qPrintable(QFileInfo(l_oPath).fileName()), l_oChar.m_oFile.m_vClips.size());
    return l_iProblems ? 2 : 0;
}

}  // namespace animsetmenu
