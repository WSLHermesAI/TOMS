// cursor_hint.cpp -- see cursor_hint.h.
#include "cursor_hint.h"
#include "bgfx_viewport.h"
#include "rml_ui.h"
#include "uied_logic.h"

#include <RmlUi/Core.h>

#include <QFileInfo>

#include <algorithm>
#include <string>

using toms::next::cRmlUi;

cUiHint::cUiHint(cBgfxViewport* l_pView, QObject* l_pParent) : QObject(l_pParent), m_pView(l_pView) {
    m_oTimer.setInterval(60);
    connect(&m_oTimer, &QTimer::timeout, this, &cUiHint::f_Update);
}

void cUiHint::f_SetOff() {
    m_bOn = false;
    f_Drop();
    m_oTimer.stop();
}

void cUiHint::f_SetCursor(const QString& l_oFile, const QString& l_oT, int l_iPos) {
    if (!m_bOn || l_oFile.isEmpty()) return;
    QStringList l_oSel;
    if (l_oFile.endsWith(QStringLiteral(".rml"))) l_oSel = uied::f_SelectorsAtRml(l_oT, l_iPos);
    else if (l_oFile.endsWith(QStringLiteral(".rcss"))) l_oSel = uied::f_SelectorsAtRcss(l_oT, l_iPos);
    m_oFile = l_oFile.endsWith(QStringLiteral(".rml")) ? l_oFile : QString();
    if (l_oSel == m_oSelectors) return;
    m_oSelectors = l_oSel;
    f_Update();
    if (l_oSel.isEmpty()) m_oTimer.stop();
    else m_oTimer.start();
}

void cUiHint::f_Drop() {
    cRmlUi* l_pR = m_pView->f_Session().f_Rml();
    if (m_pDoc && l_pR && l_pR->f_Context() == m_pCtx) m_pDoc->Close();
    m_pDoc = nullptr;
    m_pCtx = nullptr;
}

// the elements: in the shown documents (an .rml's hint only in its own), each selector of the cursor's
std::vector<Rml::Element*> cUiHint::f_Find(Rml::Context* l_pCtx) const {
    std::vector<Rml::Element*> l_vFound;
    for (int l_iI = 0; l_iI < l_pCtx->GetNumDocuments() && !m_oSelectors.isEmpty(); l_iI++) {
        Rml::ElementDocument* l_pD = l_pCtx->GetDocument(l_iI);
        if (!l_pD || l_pD == m_pDoc || !l_pD->IsVisible()) continue;
        if (!m_oFile.isEmpty() && QFileInfo(QString::fromStdString(l_pD->GetSourceURL())).fileName() != m_oFile) continue;
        for (const QString& l_oS : m_oSelectors) {
            Rml::ElementList l_vEls;
            l_pD->QuerySelectorAll(l_vEls, l_oS.toStdString());
            for (Rml::Element* l_pE : l_vEls)
                if (l_pE->IsVisible() && l_vFound.size() < 64 && std::find(l_vFound.begin(), l_vFound.end(), l_pE) == l_vFound.end()) l_vFound.push_back(l_pE);
        }
    }
    return l_vFound;
}

void cUiHint::f_Update() {
    cRmlUi* l_pR = m_pView->f_Session().f_Rml();
    Rml::Context* l_pCtx = l_pR && l_pR->f_Ready() ? l_pR->f_Context() : nullptr;
    if (!l_pCtx) return;
    if (l_pCtx != m_pCtx) { m_pDoc = nullptr; m_pCtx = l_pCtx; }   // a restarted game: its old document went with it
    const std::vector<Rml::Element*> l_vFound = f_Find(l_pCtx);
    m_iCount = (int)l_vFound.size();
    if (l_vFound.empty()) {   // nothing on screen: no frame (the status says why)
        if (m_pDoc) while (m_pDoc->GetNumChildren() > 0) m_pDoc->RemoveChild(m_pDoc->GetChild(0));
        if (!m_oSelectors.isEmpty())
            m_fnSay(tr("%1: nothing on screen now (hidden, or another screen)").arg(m_oSelectors.join(QStringLiteral(", "))), 2000);
        return;
    }
    if (!m_pDoc) {
        m_pDoc = l_pCtx->LoadDocumentFromMemory(R"RML(<rml><head><style>
body { position: absolute; left: 0; top: 0; width: 100%; height: 100%; z-index: 100000; pointer-events: none; }
.uied-hint { position: absolute; border-width: 3px; border-color: #ffd54a; background-color: #ffd54a2c;
             pointer-events: none; animation: 0.7s cubic-in-out infinite alternate uied-pulse; }
@keyframes uied-pulse { from { opacity: 0.25; } to { opacity: 1; } }
</style></head><body></body></rml>)RML", "[ui_editor hint]");
        if (!m_pDoc) return;
        m_pDoc->Show(Rml::ModalFlag::None, Rml::FocusFlag::None);
        m_fnSay(tr("Glowing %1 (%2 on screen)").arg(m_oSelectors.join(QStringLiteral(", "))).arg(l_vFound.size()), 3000);
    }
    m_pDoc->PullToFront();
    // one frame per element, where it is now (things move: a damage number, a rotated screen)
    while (m_pDoc->GetNumChildren() > (int)l_vFound.size()) m_pDoc->RemoveChild(m_pDoc->GetChild(m_pDoc->GetNumChildren() - 1));
    while (m_pDoc->GetNumChildren() < (int)l_vFound.size()) {
        Rml::ElementPtr l_upBox = m_pDoc->CreateElement("div");
        l_upBox->SetClass("uied-hint", true);
        m_pDoc->AppendChild(std::move(l_upBox));
    }
    for (size_t l_nK = 0; l_nK < l_vFound.size(); l_nK++) {
        const Rml::Vector2f l_oO = l_vFound[l_nK]->GetAbsoluteOffset(Rml::BoxArea::Border);
        const Rml::Vector2f l_oSz = l_vFound[l_nK]->GetBox().GetSize(Rml::BoxArea::Border);
        Rml::Element* l_pBox = m_pDoc->GetChild((int)l_nK);
        l_pBox->SetProperty("left", std::to_string(l_oO.x - 3.0f) + "px");
        l_pBox->SetProperty("top", std::to_string(l_oO.y - 3.0f) + "px");
        l_pBox->SetProperty("width", std::to_string(std::max(l_oSz.x, 2.0f)) + "px");
        l_pBox->SetProperty("height", std::to_string(std::max(l_oSz.y, 2.0f)) + "px");
    }
}
