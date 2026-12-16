// window_inspect.cpp -- the UI editor's Problems list and Inspector (uied_window.h): RmlUi's warnings with their places, the
// element under the mouse, its line and the rules that name it.
#include "uied_window.h"
#include "bgfx_viewport.h"
#include "rml_ui.h"
#include "uied_code_edit.h"
#include "uied_logic.h"

#include <RmlUi/Core.h>

#include <QFileInfo>
#include <QLabel>
#include <QListWidget>

using toms::next::cRmlUi;

void cUiEditorWindow::f_AddProblem(int l_iLevel, const QString& l_oMessage) {
    const uied::sProblem l_oP = uied::f_ParseProblem(l_iLevel, l_oMessage);
    QString l_oWhere = l_oP.m_oFile.isEmpty() ? QString() : l_oP.m_iLine ? QStringLiteral("%1:%2  ").arg(l_oP.m_oFile).arg(l_oP.m_iLine) : l_oP.m_oFile + QStringLiteral("  ");
    auto* l_pIt = new QListWidgetItem((l_iLevel >= 2 ? QStringLiteral("⛔ ") : QStringLiteral("⚠ ")) + l_oWhere + l_oP.m_oText);
    m_pProblems->addItem(l_pIt);
    m_oProblemTargets << (l_oP.m_oFile.isEmpty() ? QString() : QStringLiteral("%1:%2").arg(l_oP.m_oFile).arg(l_oP.m_iLine));
}

int cUiEditorWindow::f_ProblemCount() const { return m_pProblems->count(); }

int cUiEditorWindow::f_ProblemAt(const QString& l_oFile) const {
    for (const QString& l_oT : m_oProblemTargets)
        if (l_oT.startsWith(l_oFile + QLatin1Char(':'))) return l_oT.section(QLatin1Char(':'), 1).toInt();
    return 0;
}

void cUiEditorWindow::f_OpenProblem(int l_iRow) {
    if (l_iRow < 0 || l_iRow >= m_oProblemTargets.size() || m_oProblemTargets[l_iRow].isEmpty()) return;
    const QStringList l_oParts = m_oProblemTargets[l_iRow].split(QLatin1Char(':'));
    if (f_OpenFile(l_oParts[0]) && l_oParts.size() > 1 && l_oParts[1].toInt() > 0) m_pEdit->f_GoToLine(l_oParts[1].toInt());
}

void cUiEditorWindow::f_OpenRule(int l_iRow) {
    if (l_iRow < 0 || l_iRow >= m_oRuleTargets.size()) return;
    const QStringList l_oParts = m_oRuleTargets[l_iRow].split(QLatin1Char(':'));
    if (l_oParts.size() == 2 && f_OpenFile(l_oParts[0])) m_pEdit->f_GoToLine(l_oParts[1].toInt());
}

void cUiEditorWindow::f_InspectNow() {
    m_pRules->clear();
    m_oRuleTargets.clear();
    cRmlUi* l_pR = m_pView->f_Session().f_Rml();
    Rml::Context* l_pCtx = l_pR ? l_pR->f_Context() : nullptr;
    Rml::Element* l_pEl = l_pCtx ? l_pCtx->GetHoverElement() : nullptr;
    if (!l_pEl || l_pEl == l_pEl->GetOwnerDocument()) {
        m_pInspectLabel->setText(tr("Nothing under the mouse: point at a part of the screen and click again."));
        return;
    }
    auto l_fnDescribe = [](Rml::Element* l_pE) {
        QString l_oS = QString::fromStdString(l_pE->GetTagName());
        if (!l_pE->GetId().empty()) l_oS += QLatin1Char('#') + QString::fromStdString(l_pE->GetId());
        for (const QString& l_oC : QString::fromStdString(l_pE->GetClassNames()).split(QLatin1Char(' '), Qt::SkipEmptyParts))
            l_oS += QLatin1Char('.') + l_oC;
        return l_oS;
    };
    QStringList l_oChain;
    for (Rml::Element* l_pE = l_pEl; l_pE && l_pE != l_pEl->GetOwnerDocument(); l_pE = l_pE->GetParentNode()) l_oChain.prepend(l_fnDescribe(l_pE));
    const QString l_oDocFile = QFileInfo(QString::fromStdString(l_pEl->GetOwnerDocument()->GetSourceURL())).fileName();
    m_pInspectLabel->setText(tr("<b>%1</b> in %2<br>%3").arg(l_fnDescribe(l_pEl).toHtmlEscaped(), l_oDocFile, l_oChain.join(QStringLiteral(" › ")).toHtmlEscaped()));

    // its line in the .rml: its id, else the first element like it, else the nearest parent with an id
    if (f_OpenFile(l_oDocFile)) {
        const QString l_oRml = f_Text(l_oDocFile);
        int l_iLine = 0;
        for (Rml::Element* l_pE = l_pEl; l_pE && !l_iLine && l_pE != l_pEl->GetOwnerDocument(); l_pE = l_pE->GetParentNode()) {
            l_iLine = uied::f_LineOfId(l_oRml, QString::fromStdString(l_pE->GetId()));
            if (!l_iLine && l_pE == l_pEl)
                l_iLine = uied::f_LineOfTagWithClasses(l_oRml, QString::fromStdString(l_pE->GetTagName()),
                                                   QString::fromStdString(l_pE->GetClassNames()).split(QLatin1Char(' '), Qt::SkipEmptyParts));
        }
        if (l_iLine) m_pEdit->f_GoToLine(l_iLine);
        // the rules of the sheets this document links that name it
        const QString l_oId = QString::fromStdString(l_pEl->GetId());
        const QStringList l_oClasses = QString::fromStdString(l_pEl->GetClassNames()).split(QLatin1Char(' '), Qt::SkipEmptyParts);
        const QString l_oTag = QString::fromStdString(l_pEl->GetTagName());
        for (const QString& l_oHref : uied::f_LinkedStyleSheets(l_oRml)) {
            const QString l_oSheet = QFileInfo(l_oHref).fileName();
            const QString l_oCss = m_oBuffers.contains(l_oSheet) ? f_Text(l_oSheet) : f_ReadDisk(l_oSheet);
            for (const uied::sRuleHit& l_oH : uied::f_RulesFor(l_oSheet, l_oCss, l_oId, l_oClasses, l_oTag)) {
                m_pRules->addItem(QStringLiteral("%1:%2   %3").arg(l_oH.m_oFile).arg(l_oH.m_iLine).arg(l_oH.m_oText));
                m_oRuleTargets << QStringLiteral("%1:%2").arg(l_oH.m_oFile).arg(l_oH.m_iLine);
            }
        }
        if (m_pRules->count() == 0) m_pRules->addItem(tr("(no rule names it: it takes only what it inherits)"));
    }
}

QString cUiEditorWindow::f_InspectSummary() const { return m_pInspectLabel->text(); }
int cUiEditorWindow::f_InspectRuleCount() const { return m_oRuleTargets.size(); }
