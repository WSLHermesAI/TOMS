// actor_view.cpp -- see actor_view.h.
#include "actor_view.h"

#include "actor_editor.h"
#include "bgfx_host.h"

#include <QGuiApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <utility>

namespace toms::next {

// ---- the marks over the picture ----

cPlaceMarks::cPlaceMarks(QWidget* l_pOver)
    : QWidget(l_pOver, Qt::Tool | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint | Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus), m_pOver(l_pOver) {
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

void cPlaceMarks::f_Show(std::vector<sPlaceMark> l_vMarks, bool l_bOnScreen) {
    m_vMarks = std::move(l_vMarks);
    if (m_vMarks.empty() || !l_bOnScreen) { if (isVisible()) hide(); return; }
    const QRect l_oTo(m_pOver->mapToGlobal(QPoint(0, 0)), m_pOver->size());
    if (geometry() != l_oTo) setGeometry(l_oTo);
    if (!isVisible()) show();
    update();
}

void cPlaceMarks::f_Paint(QPainter& l_oP) const {
    l_oP.setRenderHint(QPainter::Antialiasing);
    l_oP.setBrush(Qt::NoBrush);
    for (const sPlaceMark& l_oM : m_vMarks) {
        l_oP.setPen(QPen(l_oM.m_oColor, 1.5));
        l_oP.drawEllipse(l_oM.m_oAt, l_oM.m_dRadius, l_oM.m_dRadius);
        const QPointF l_oText = l_oM.m_oAt + QPointF(l_oM.m_dRadius + 3.0, 4.0);
        l_oP.setPen(QColor(0, 0, 0, 200));
        l_oP.drawText(l_oText + QPointF(1, 1), l_oM.m_oText);
        l_oP.setPen(l_oM.m_oColor);
        l_oP.drawText(l_oText, l_oM.m_oText);
    }
}

void cPlaceMarks::paintEvent(QPaintEvent*) { QPainter l_oP(this); f_Paint(l_oP); }

// ---- the picture ----

cActorView::cActorView(cActorEditor& l_oEditor, QWidget* l_pParent) : QWidget(l_pParent), m_oEd(l_oEditor) {
    setAttribute(Qt::WA_NativeWindow);
    setAttribute(Qt::WA_PaintOnScreen);
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(320, 240);
    m_pMarks = new cPlaceMarks(this);
    connect(&m_oTimer, &QTimer::timeout, this, [this] { f_Frame(std::min(100.0f, (float)m_oClock.nsecsElapsed() * 1e-6f)); });
}

cActorView::~cActorView() {
    m_oTimer.stop();
    if (m_bBgfx) {   // the scene's GPU handles, then bgfx, while this widget's window is still there
        m_oEd.f_Stop();
        f_BgfxHostShutdown();
    }
}

uint32_t cActorView::f_PixelW() const { return (uint32_t)std::lround(width() * devicePixelRatioF()); }
uint32_t cActorView::f_PixelH() const { return (uint32_t)std::lround(height() * devicePixelRatioF()); }

bool cActorView::f_Start(const std::string& l_strAssetDir, const std::string& l_strRenderer, bool l_bHidden, std::string& l_strError) {
    m_bHidden = l_bHidden;
    sBgfxHostConfig l_oCfg;
    l_oCfg.m_pNativeWindow = reinterpret_cast<void*>(winId());
    l_oCfg.m_uWidth = f_PixelW();
    l_oCfg.m_uHeight = f_PixelH();
    l_oCfg.m_strRenderer = l_strRenderer;
    l_oCfg.m_bVsync = !l_bHidden;
    if (!f_BgfxHostInit(l_oCfg, l_strError)) return false;
    m_bBgfx = true;
    sAudio::f_SetBackgroundMuted(l_bHidden);
    if (!m_oEd.f_Start(l_strAssetDir, l_bHidden, l_strError)) return false;
    m_bScene = true;
    m_oClock.start();
    if (!l_bHidden) m_oTimer.start(0);   // as fast as vsync allows: the frame below waits for it
    return true;
}

void cActorView::f_Frame(float l_fMs) {
    if (!m_bScene) return;
    m_oClock.restart();
    const bool l_bFront = !m_bHidden && isVisible() && !window()->isMinimized() && QGuiApplication::applicationState() == Qt::ApplicationActive;
    sAudio::f_SetBackgroundMuted(!l_bFront);   // nothing is heard from the background (CLAUDE.md)
    if (window()->isMinimized()) { m_pMarks->f_Show({}, false); return; }
    m_oEd.f_Update(l_fMs);
    m_oEd.f_Draw(l_fMs / 1000.0f, f_PixelW(), f_PixelH());
    f_BgfxHostFrame();
    m_pMarks->f_Show(m_fnMarks ? m_fnMarks() : std::vector<sPlaceMark>(), l_bFront);
    if (m_fnFrame) m_fnFrame();
}

void cActorView::f_SavePicture(const QString& l_oFile) { m_oEd.f_SavePicture(l_oFile.toStdString()); }
int cActorView::f_PicturesWritten() { return f_BgfxHostScreenshotsWritten(); }

void cActorView::resizeEvent(QResizeEvent* l_pE) {
    QWidget::resizeEvent(l_pE);
    if (m_bBgfx) f_BgfxHostReset(f_PixelW(), f_PixelH());
}

// ---- the camera: left drag turns, right drag moves, the wheel comes closer ----

void cActorView::mousePressEvent(QMouseEvent* l_pE) { m_oLast = l_pE->position(); }

void cActorView::mouseMoveEvent(QMouseEvent* l_pE) {
    const QPointF l_oBy = (l_pE->position() - m_oLast) * devicePixelRatioF();
    m_oLast = l_pE->position();
    if (!m_bScene) return;
    if (l_pE->buttons() & Qt::LeftButton) m_oEd.f_Orbit((float)l_oBy.x(), (float)l_oBy.y());
    else if (l_pE->buttons() & (Qt::RightButton | Qt::MiddleButton)) m_oEd.f_Pan((float)l_oBy.x(), (float)l_oBy.y());
}

void cActorView::wheelEvent(QWheelEvent* l_pE) { if (m_bScene) m_oEd.f_Zoom((float)l_pE->angleDelta().y() / 120.0f); l_pE->accept(); }

}  // namespace toms::next
