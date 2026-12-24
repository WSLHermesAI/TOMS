// bgfx_viewport.cpp -- see bgfx_viewport.h.
#include "bgfx_viewport.h"

#include <QFileInfo>
#include <QGuiApplication>

#include "bgfx_host.h"
#include "bgfx_renderer.h"
#include "game.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QShowEvent>
#include <QWheelEvent>

#include <cmath>
#include <cstdlib>

using namespace toms::next;

cBgfxViewport::cBgfxViewport(QWidget* l_pParent) : QWidget(l_pParent) {
    setAttribute(Qt::WA_NativeWindow);
    setAttribute(Qt::WA_PaintOnScreen);
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setMinimumSize(320, 240);
    connect(&m_oTimer, &QTimer::timeout, this, &cBgfxViewport::f_Tick);
}

cBgfxViewport::~cBgfxViewport() {
    m_oTimer.stop();
    m_oSession.f_Stop();          // GPU handles first...
    f_BgfxHostShutdown();       // ...then bgfx, while this widget's HWND still exists
}

uint32_t cBgfxViewport::f_PixelWidth() const  { return (uint32_t)std::lround(width()  * devicePixelRatioF()); }
uint32_t cBgfxViewport::f_PixelHeight() const { return (uint32_t)std::lround(height() * devicePixelRatioF()); }

bool cBgfxViewport::f_EnsureBgfx() {
    if (m_bBgfxReady) return true;
    if (m_bFailed) return false;
    sBgfxHostConfig l_oCfg;
    l_oCfg.m_pNativeWindow = reinterpret_cast<void*>(winId());
    l_oCfg.m_uWidth = f_PixelWidth();
    l_oCfg.m_uHeight = f_PixelHeight();
    if (const char* l_pszR = std::getenv("TOMS_RENDERER")) l_oCfg.m_strRenderer = l_pszR;
    std::string l_strErr;
    if (!f_BgfxHostInit(l_oCfg, l_strErr)) {
        m_bFailed = true;
        Q_EMIT f_StartFailed(tr("Graphics could not start"), QString::fromStdString(l_strErr));
        return false;
    }
    m_bBgfxReady = true;
    return true;
}

bool cBgfxViewport::f_RestartGame(const QString& l_oStage) {
    m_oPendingStage = l_oStage;
    if (!f_EnsureBgfx()) return false;
    sSessionOptions l_oOpts;
    l_oOpts.m_strAssetDir = cGameSession::f_DefaultAssetDir();
    l_oOpts.m_strStartStage = l_oStage.toStdString();
    l_oOpts.m_bHotReload = true;   // art, clips and effects saved in the tools show up in the running game
    l_oOpts.m_bBattle3D = l_oOpts.m_bActors3D = true;   // the battle as the game itself shows it: its 3D stage, its 3D fighters
    if (m_bReplayMode) { l_oOpts.m_bActors3D = false; l_oOpts.m_uDesignW = m_uReplayW; l_oOpts.m_uDesignH = m_uReplayH; l_oOpts.m_bBattle3D = false; }
    std::string l_strErr;
    if (!m_oSession.f_Start(l_oOpts, l_strErr)) {
        m_oTimer.stop();
        Q_EMIT f_StartFailed(tr("The game could not start"), QString::fromStdString(l_strErr));
        return false;
    }
    if (cGame* l_pG = m_oSession.f_Game()) {
        l_pG->f_SetHostTools(false);   // the editor's tabs are its auto-play, tuning and replay tools (docs/gameplay/34 §6.6)
        if (m_bReplayMode) l_pG->f_SetSkipStartStory(true);
    }
    m_oInput = sInputState{};
    m_oClock.start();
    m_oTimer.start(0);   // as fast as vsync allows; bgfx::frame() blocks on present
    Q_EMIT f_StatusMessage(tr("Playing %1 on %2").arg(l_oStage, f_RendererName()));
    return true;
}

bool cBgfxViewport::f_SetReplayMode(bool l_bOn) {
    if (m_bReplayMode == l_bOn && m_oSession.f_Running()) return true;
    m_bReplayMode = l_bOn;
    m_dTimeScale = 1.0;   // (a replay has its own speed)
    return f_RestartGame(m_oPendingStage);
}

void cBgfxViewport::f_LoadStage(const QString& l_oId) {
    if (!m_oSession.f_Running()) { f_RestartGame(l_oId); return; }
    m_oSession.f_Game()->f_LoadStage(l_oId.toStdString());
    Q_EMIT f_StatusMessage(tr("Loaded %1").arg(l_oId));
    setFocus();
}

bool cBgfxViewport::f_StartScenario(const QString& l_oPath, QString& l_oError) {
    if (!m_bBgfxReady) {   // the Play tab is not shown yet: start it with the game
        m_oPendingScenario = l_oPath;
        return true;
    }
    if (!f_RestartGame()) { l_oError = tr("The game could not start."); return false; }
    std::string l_strErr;
    if (!m_oSession.f_Game()->f_StartScenario(l_oPath.toStdString(), l_strErr)) {
        l_oError = QString::fromStdString(l_strErr);
        return false;
    }
    Q_EMIT f_StatusMessage(tr("Scenario %1").arg(QFileInfo(l_oPath).fileName()));
    setFocus();
    return true;
}

void cBgfxViewport::f_SetShowStats(bool l_bOn) { f_BgfxHostSetDebugText(l_bOn); }

void cBgfxViewport::f_RunSmokeTest(int l_iFrames, const QString& l_oPng) {
    m_iSmokeFrames = l_iFrames;
    m_oSmokePng = l_oPng;
}
void cBgfxViewport::f_SetDebugOverlay(bool l_bOn) { m_oSession.m_bShowDebugOverlay = l_bOn; }

QString cBgfxViewport::f_RendererName() const {
    return m_bBgfxReady ? QString::fromStdString(f_BgfxHostRendererName()) : tr("(not started)");
}

QString cBgfxViewport::f_AssetDir() const { return QString::fromStdString(cGameSession::f_DefaultAssetDir()); }

void cBgfxViewport::showEvent(QShowEvent* l_pE) {
    QWidget::showEvent(l_pE);
    if (!m_bBgfxReady && !m_bFailed && f_RestartGame(m_oPendingStage) && !m_oPendingScenario.isEmpty()) {
        const QString l_oPath = m_oPendingScenario;
        m_oPendingScenario.clear();
        QString l_oErr;
        if (!f_StartScenario(l_oPath, l_oErr)) Q_EMIT f_StartFailed(tr("The scenario could not start"), l_oErr);
    }
}

void cBgfxViewport::resizeEvent(QResizeEvent* l_pE) {
    QWidget::resizeEvent(l_pE);
    if (m_bBgfxReady) f_BgfxHostReset(f_PixelWidth(), f_PixelHeight());
}

void cBgfxViewport::f_Tick() {
    // A project rule (CLAUDE.md): nothing is heard from a run in the background, or from an editor's self-test.
    sAudio::f_SetBackgroundMuted(QGuiApplication::applicationState() != Qt::ApplicationActive || !isVisible() || m_iSmokeFrames > 0 || m_bScripted);
    if (!m_bBgfxReady || !m_oSession.f_Running() || !isVisible()) return;
    const qint64 l_i64Dt = m_oClock.restart();
    const double l_dScaled = l_i64Dt * m_dTimeScale + m_dTimeCarry;   // setTimeScale (1: as is)
    const int l_iGameDt = (int)l_dScaled;
    m_dTimeCarry = l_dScaled - l_iGameDt;
    const bool l_bKeep = m_oSession.f_Frame(l_iGameDt, m_oInput, f_PixelWidth(), f_PixelHeight());
    m_oInput.m_fWheel = 0;
    ++m_iFrameCount;
    if (m_iSmokeFrames > 0 && m_iFrameCount == m_iSmokeFrames && m_oSession.f_Renderer())
        m_oSession.f_Renderer()->f_SavePNG(m_oSmokePng.toStdString());
    f_BgfxHostFrame();
    if (m_iSmokeFrames > 0 && m_iFrameCount == m_iSmokeFrames + 3) Q_EMIT f_SmokeTestDone();
    if (!l_bKeep) {   // Escape on the title menu quits the game; in the editor just start again
        Q_EMIT f_StatusMessage(tr("The game asked to quit -- restarted"));
        f_RestartGame(m_oPendingStage);
        return;
    }
    ++m_iFramesSinceReport;
    m_i64MsSinceReport += l_i64Dt;
    if (m_i64MsSinceReport >= 500) {
        const double l_dFps = m_iFramesSinceReport * 1000.0 / (double)m_i64MsSinceReport;
        cBgfxRenderer* l_pR = m_oSession.f_Renderer();
        Q_EMIT f_FrameInfo(l_dFps, l_pR ? (int)l_pR->f_LastQuadCount() : 0, l_pR ? (int)l_pR->f_LastDrawCalls() : 0);
        m_iFramesSinceReport = 0;
        m_i64MsSinceReport = 0;
    }
}

void cBgfxViewport::f_SetKey(int l_iQtKey, bool l_bDown) {
    auto l_fnSet = [&](eKey l_eK) { m_oInput.m_arrDown[(size_t)l_eK] = l_bDown; };
    switch (l_iQtKey) {
    case Qt::Key_Up: l_fnSet(eKey::Up); break;
    case Qt::Key_Down: l_fnSet(eKey::Down); break;
    case Qt::Key_Left: l_fnSet(eKey::Left); break;
    case Qt::Key_Right: l_fnSet(eKey::Right); break;
    case Qt::Key_W: l_fnSet(eKey::W); break;
    case Qt::Key_A: l_fnSet(eKey::A); break;
    case Qt::Key_S: l_fnSet(eKey::S); break;
    case Qt::Key_D: l_fnSet(eKey::D); break;
    case Qt::Key_Return: case Qt::Key_Enter: l_fnSet(eKey::Enter); break;
    case Qt::Key_Space: l_fnSet(eKey::Space); break;
    case Qt::Key_Escape: l_fnSet(eKey::Escape); break;
    case Qt::Key_Tab: l_fnSet(eKey::Tab); break;
    case Qt::Key_F1: l_fnSet(eKey::F1); break;
    case Qt::Key_F2: l_fnSet(eKey::F2); break;
    case Qt::Key_F3: l_fnSet(eKey::F3); break;
    case Qt::Key_F5: l_fnSet(eKey::F5); break;
    case Qt::Key_F8: l_fnSet(eKey::F8); break;
    case Qt::Key_Pause: l_fnSet(eKey::Pause); break;   // auto-play's Pause / Continue
    case Qt::Key_F: l_fnSet(eKey::F); break;
    case Qt::Key_G: l_fnSet(eKey::G); break;
    case Qt::Key_H: l_fnSet(eKey::H); break;
    case Qt::Key_I: l_fnSet(eKey::I); break;
    case Qt::Key_B: l_fnSet(eKey::B); break;
    default:
        if (l_iQtKey >= Qt::Key_1 && l_iQtKey <= Qt::Key_9) m_oInput.m_arrDown[(size_t)eKey::Num1 + (l_iQtKey - Qt::Key_1)] = l_bDown;
        break;
    }
}

void cBgfxViewport::keyPressEvent(QKeyEvent* l_pE) { f_SetKey(l_pE->key(), true); l_pE->accept(); }

void cBgfxViewport::keyReleaseEvent(QKeyEvent* l_pE) {
    if (l_pE->isAutoRepeat()) { l_pE->accept(); return; }   // held keys stay down between repeats
    f_SetKey(l_pE->key(), false);
    l_pE->accept();
}

void cBgfxViewport::f_UpdateMouse(const QPointF& l_oP, Qt::MouseButtons l_oButtons) {
    const double l_dDpr = devicePixelRatioF();
    m_oInput.m_fMouseX = (float)(l_oP.x() * l_dDpr);
    m_oInput.m_fMouseY = (float)(l_oP.y() * l_dDpr);
    m_oInput.m_bMouseLeft = l_oButtons & Qt::LeftButton;
    m_oInput.m_bMouseRight = l_oButtons & Qt::RightButton;
    m_oInput.m_bMouseMiddle = l_oButtons & Qt::MiddleButton;
    m_oInput.m_bHasMouse = true;
}

void cBgfxViewport::mousePressEvent(QMouseEvent* l_pE) {
    setFocus();
    if (m_bInspectMode && l_pE->button() == Qt::LeftButton) {   // the UI editor picks the element; the game sees no click
        f_UpdateMouse(l_pE->position(), l_pE->buttons() & ~Qt::LeftButton);
        Q_EMIT f_InspectClicked();
        return;
    }
    f_UpdateMouse(l_pE->position(), l_pE->buttons());
}
void cBgfxViewport::mouseReleaseEvent(QMouseEvent* l_pE) {
    f_UpdateMouse(l_pE->position(), m_bInspectMode ? (l_pE->buttons() & ~Qt::LeftButton) : l_pE->buttons());
}
void cBgfxViewport::mouseMoveEvent(QMouseEvent* l_pE) {
    f_UpdateMouse(l_pE->position(), m_bInspectMode ? (l_pE->buttons() & ~Qt::LeftButton) : l_pE->buttons());
}
void cBgfxViewport::wheelEvent(QWheelEvent* l_pE)        { m_oInput.m_fWheel += l_pE->angleDelta().y() / 120.0f; }

void cBgfxViewport::focusOutEvent(QFocusEvent* l_pE) {
    QWidget::focusOutEvent(l_pE);
    m_oInput.m_arrDown.fill(false);   // no stuck keys after Alt+Tab
}

void cBgfxViewport::leaveEvent(QEvent* l_pE) {
    QWidget::leaveEvent(l_pE);
    m_oInput.m_bHasMouse = false;
}
