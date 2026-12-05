#include "ParticleMainWindow.h"

#include "ParticleDocument.h"
#include "ParticleEditor.h"
#include "Theme.h"

#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QMenu>
#include <QStatusBar>

namespace {
constexpr int g_iStateVersion = 1;   // bump when the dock layout changes incompatibly
}

cParticleMainWindow::cParticleMainWindow(QWidget* l_pParent)
    : QMainWindow(l_pParent)
    , m_pEditor(new cParticleEditor(this))
{
    setObjectName(QStringLiteral("ParticleEditorMainWindow"));
    m_pEditor->f_Install();
    statusBar();

    m_pDarkAct = new QAction(tr("&Dark Theme"), this);
    m_pLightAct = new QAction(tr("&Light Theme"), this);
    auto* l_pThemes = new QActionGroup(this);
    for (QAction* l_pA : {m_pDarkAct, m_pLightAct}) {
        l_pA->setCheckable(true);
        l_pThemes->addAction(l_pA);
        m_pEditor->f_ViewMenu()->addAction(l_pA);
    }
    connect(m_pDarkAct, &QAction::triggered, this, [this] { f_SetDarkTheme(true); });
    connect(m_pLightAct, &QAction::triggered, this, [this] { f_SetDarkTheme(false); });
    connect(m_pEditor, &cParticleEditor::f_TitleChanged, this, &cParticleMainWindow::f_UpdateTitle);

    if (!qApp->property("toms.selftest").toBool()) {
        QSettings l_oS = cParticleEditor::f_Settings();
        f_SetDarkTheme(l_oS.value(QStringLiteral("theme"), QStringLiteral("dark")).toString() != QLatin1String("light"));
        if (!restoreGeometry(l_oS.value(QStringLiteral("geometry")).toByteArray())) resize(1500, 920);
        restoreState(l_oS.value(QStringLiteral("windowState")).toByteArray(), g_iStateVersion);
        m_pEditor->f_ReadSettings();
    }
    f_UpdateTitle();
}

void cParticleMainWindow::f_SetDarkTheme(bool l_bDark)
{
    Theme::f_Apply(l_bDark ? Theme::eMode::Dark : Theme::eMode::Light);
    (l_bDark ? m_pDarkAct : m_pLightAct)->setChecked(true);
    for (QWidget* l_pW : QApplication::allWidgets()) l_pW->update();
}

void cParticleMainWindow::f_UpdateTitle()
{
    setWindowTitle(m_pEditor->f_Title());
    setWindowModified(m_pEditor->f_Document()->f_IsDirty());
}

void cParticleMainWindow::closeEvent(QCloseEvent* l_pE)
{
    if (!m_pEditor->f_MaybeSave()) {
        l_pE->ignore();
        return;
    }
    if (!qApp->property("toms.selftest").toBool()) {
        QSettings l_oS = cParticleEditor::f_Settings();
        l_oS.setValue(QStringLiteral("geometry"), saveGeometry());
        l_oS.setValue(QStringLiteral("windowState"), saveState(g_iStateVersion));
        l_oS.setValue(QStringLiteral("theme"), Theme::f_Mode() == Theme::eMode::Dark ? QStringLiteral("dark") : QStringLiteral("light"));
        m_pEditor->f_WriteSettings();
    }
    l_pE->accept();
}
