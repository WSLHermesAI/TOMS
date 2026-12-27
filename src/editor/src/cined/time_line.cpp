// time_line.cpp -- see time_line.h.
#include "time_line.h"

#include "cinema_names.h"
#include "field_keys.h"

#include <QMouseEvent>
#include <QPainter>

#include <algorithm>
#include <array>

namespace cined {
namespace {

using namespace toms;

constexpr int g_iLeft = 78, g_iRuler = 22, g_iRow = 24, g_iSnap = 50, g_iEdge = 6;
constexpr std::array<eSceneTrack, 6> g_arrTracks = {eSceneTrack::Camera, eSceneTrack::Actor, eSceneTrack::Words, eSceneTrack::Effect, eSceneTrack::Sound, eSceneTrack::Story};
const QColor g_arrColors[] = {QColor(74, 126, 196), QColor(86, 152, 92), QColor(196, 150, 60), QColor(170, 92, 170), QColor(80, 150, 160), QColor(190, 96, 84)};

QString f_Str(const ojson& l_jIn, const char* l_pszKey) {
    return l_jIn.contains(l_pszKey) && l_jIn[l_pszKey].is_string() ? QString::fromStdString(l_jIn[l_pszKey].get<std::string>()) : QString();
}

}  // namespace

cTimeLine::cTimeLine(QWidget* l_pParent) : QWidget(l_pParent) {
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    f_SetStep(ojson::object());
}

QString cTimeLine::f_Said(eSceneTrack l_eTrack, const ojson& l_jCue) {
    switch (l_eTrack) {
        case eSceneTrack::Camera: {
            QStringList l_vWho;
            if (l_jCue.contains(field::g_pszOf)) for (const auto& l_jW : l_jCue[field::g_pszOf]) if (l_jW.is_string()) l_vWho << QString::fromStdString(l_jW.get<std::string>());
            const QString l_oShot = f_Str(l_jCue, field::g_pszShot);
            return (l_oShot.isEmpty() && l_jCue.contains(field::g_pszShake) ? QStringLiteral("shake") : l_oShot) + QStringLiteral(" ") + l_vWho.join(QStringLiteral(", "));
        }
        case eSceneTrack::Actor: {
            const QString l_oDo = f_Str(l_jCue, field::g_pszDo), l_oClip = f_Str(l_jCue, field::g_pszClip), l_oTo = f_Str(l_jCue, field::g_pszTo), l_oSign = f_Str(l_jCue, field::g_pszSign);
            return f_Str(l_jCue, field::g_pszWho) + QStringLiteral(": ") + (l_oDo == QLatin1String(cinema_do::g_pszClip) ? l_oClip : l_oDo) + (l_oTo.isEmpty() ? QString() : QStringLiteral(" → ") + l_oTo) +
                   (l_oSign.isEmpty() ? QString() : QStringLiteral(" ") + l_oSign);
        }
        case eSceneTrack::Words: {
            const ojson l_jT = l_jCue.value(field::g_pszText, ojson::object());
            const QString l_oWho = f_Str(l_jCue, field::g_pszWho);
            return (l_oWho.isEmpty() ? QString() : l_oWho + QStringLiteral(": ")) + (l_jT.is_object() ? f_Str(l_jT, "zh_TW") : QString());
        }
        case eSceneTrack::Effect: return f_Str(l_jCue, field::g_pszDo) + f_Str(l_jCue, field::g_pszFx);
        case eSceneTrack::Sound: return l_jCue.value(field::g_pszStop, false) ? QStringLiteral("♪ ■") : f_Str(l_jCue, field::g_pszSound) + (l_jCue.contains(field::g_pszMusic) ? QStringLiteral("♪ ") : QString()) + f_Str(l_jCue, field::g_pszMusic);
        default: return f_Str(l_jCue, field::g_pszType);
    }
}

void cTimeLine::f_SetStep(const ojson& l_jStep) {
    m_vBlocks.clear();
    m_vTop.clear();
    m_vRows.clear();
    const std::string l_strAll = ojson{{field::g_pszSteps, ojson::array({l_jStep})}}.dump();
    const sScene l_oS = cSceneBook::f_Read(nlohmann::json::parse(l_strAll, nullptr, false));
    m_iLength = l_oS.m_vSteps.empty() ? 0 : l_oS.m_vSteps[0].m_iLengthMs;
    int l_iTop = g_iRuler;
    for (size_t l_nT = 0; l_nT < g_arrTracks.size(); l_nT++) {
        const char* l_pszField = cSceneBook::f_TrackField(g_arrTracks[l_nT]);
        std::vector<int> l_vFree;   // each row's end: cues that would lie over one another go below
        const ojson l_jCues = l_jStep.is_object() ? l_jStep.value(l_pszField, ojson::array()) : ojson::array();
        for (size_t l_nC = 0; l_nC < l_jCues.size(); l_nC++) {
            if (!l_jCues[l_nC].is_object()) continue;
            const nlohmann::json l_jPlain = nlohmann::json::parse(l_jCues[l_nC].dump());
            sBlock l_oB{(int)l_nT, (int)l_nC, std::max(0, l_jPlain.value(field::g_pszAt, 0)), cSceneBook::f_CueMs(g_arrTracks[l_nT], l_jPlain), 0, f_Said(g_arrTracks[l_nT], l_jCues[l_nC])};
            const int l_iUntil = l_oB.m_iAt + std::max(l_oB.m_iMs, 700);   // (its words need a place too)
            while (l_oB.m_iRow < (int)l_vFree.size() && l_vFree[(size_t)l_oB.m_iRow] > l_oB.m_iAt && l_oB.m_iRow < 3) l_oB.m_iRow++;
            if (l_oB.m_iRow >= (int)l_vFree.size()) l_vFree.resize((size_t)l_oB.m_iRow + 1, 0);
            l_vFree[(size_t)l_oB.m_iRow] = l_iUntil;
            m_vBlocks.push_back(l_oB);
        }
        m_vTop.push_back(l_iTop);
        m_vRows.push_back(std::max<int>(1, (int)l_vFree.size()));
        l_iTop += m_vRows.back() * g_iRow + 4;
    }
    setFixedHeight(l_iTop + 4);
    update();
}

void cTimeLine::f_SetHead(int l_iMs) { if (m_iHead != l_iMs) { m_iHead = l_iMs; update(); } }
void cTimeLine::f_SetPicked(int l_iTrack, int l_iCue) { m_iTrack = l_iTrack; m_iCue = l_iCue; update(); }

int cTimeLine::f_XOf(int l_iMs) const { return g_iLeft + (int)((qint64)l_iMs * (width() - g_iLeft - 12) / std::max(1000, m_iLength + 500)); }
int cTimeLine::f_MsAt(int l_iX) const { return std::max(0, (int)((qint64)(l_iX - g_iLeft) * std::max(1000, m_iLength + 500) / std::max(1, width() - g_iLeft - 12))); }

QRect cTimeLine::f_RectOf(const sBlock& l_oB) const {
    const int l_iX = f_XOf(l_oB.m_iAt), l_iTo = f_XOf(l_oB.m_iAt + l_oB.m_iMs);
    return {l_iX, m_vTop[(size_t)l_oB.m_iTrack] + l_oB.m_iRow * g_iRow + 1, std::max(16, l_iTo - l_iX), g_iRow - 3};
}

QRect cTimeLine::f_BlockRect(int l_iTrack, int l_iCue) const {
    for (const sBlock& l_oB : m_vBlocks) if (l_oB.m_iTrack == l_iTrack && l_oB.m_iCue == l_iCue) return f_RectOf(l_oB);
    return {};
}

void cTimeLine::paintEvent(QPaintEvent*) {
    const QString l_arrNames[] = {tr("Camera"), tr("People"), tr("Words"), tr("Effects"), tr("Sounds"), tr("Story")};
    QPainter l_oP(this);
    l_oP.fillRect(rect(), QColor(34, 36, 42));
    for (size_t l_nT = 0; l_nT < m_vTop.size(); l_nT++) {
        l_oP.fillRect(QRect(0, m_vTop[l_nT], width(), m_vRows[l_nT] * g_iRow), l_nT % 2 ? QColor(42, 45, 52) : QColor(48, 51, 59));
        l_oP.setPen(QColor(215, 218, 226));
        l_oP.drawText(QRect(6, m_vTop[l_nT], g_iLeft - 8, g_iRow), Qt::AlignVCenter | Qt::AlignLeft, l_arrNames[l_nT]);
    }
    l_oP.fillRect(QRect(f_XOf(m_iLength), 0, width(), height()), QColor(0, 0, 0, 90));   // after its end
    const int l_iTick = m_iLength > 12000 ? 2000 : m_iLength > 5000 ? 1000 : 500;
    for (int l_iMs = 0; f_XOf(l_iMs) < width() - 20; l_iMs += l_iTick) {
        l_oP.setPen(QColor(90, 95, 106));
        l_oP.drawLine(f_XOf(l_iMs), g_iRuler - 6, f_XOf(l_iMs), height());
        l_oP.setPen(QColor(190, 194, 204));
        l_oP.drawText(QRect(f_XOf(l_iMs) + 3, 2, 60, g_iRuler - 4), Qt::AlignVCenter, QString::number(l_iMs / 1000.0, 'f', 1));
    }
    for (const sBlock& l_oB : m_vBlocks) {
        const QRect l_oR = f_RectOf(l_oB);
        const bool l_bPicked = l_oB.m_iTrack == m_iTrack && l_oB.m_iCue == m_iCue;
        l_oP.setPen(l_bPicked ? QPen(QColor(255, 226, 120), 2) : QPen(QColor(20, 22, 26)));
        l_oP.setBrush(g_arrColors[l_oB.m_iTrack]);
        l_oP.drawRoundedRect(l_oR, 3, 3);
        l_oP.setPen(Qt::white);
        const int l_iRoom = std::max(l_oR.width(), f_XOf(l_oB.m_iAt + 700) - l_oR.x()) - 6;
        l_oP.drawText(QRect(l_oR.x() + 4, l_oR.y(), l_iRoom, l_oR.height()), Qt::AlignVCenter, l_oP.fontMetrics().elidedText(l_oB.m_oText, Qt::ElideRight, l_iRoom));
    }
    l_oP.setPen(QPen(QColor(255, 90, 80), 2));
    l_oP.drawLine(f_XOf(m_iHead), 0, f_XOf(m_iHead), height());
}

void cTimeLine::mousePressEvent(QMouseEvent* l_pE) {
    if (l_pE->button() != Qt::LeftButton) return;
    const QPoint l_oAt = l_pE->position().toPoint();
    for (auto l_oIt = m_vBlocks.rbegin(); l_oIt != m_vBlocks.rend(); ++l_oIt) {
        const QRect l_oR = f_RectOf(*l_oIt);
        if (!l_oR.contains(l_oAt)) continue;
        m_oGrab = *l_oIt;
        m_eDrag = l_oIt->m_iMs > 0 && l_oR.width() > 3 * g_iEdge && l_oAt.x() > l_oR.right() - g_iEdge ? eDrag::Length : eDrag::Move;
        m_iGrabMs = f_MsAt(l_oAt.x());
        m_iGrabX = l_oAt.x();
        if (m_fnPicked) m_fnPicked(m_oGrab.m_iTrack, m_oGrab.m_iCue);
        return;
    }
    m_eDrag = eDrag::Seek;
    if (m_fnSeek) m_fnSeek(std::min(f_MsAt(l_oAt.x()), m_iLength));
}

void cTimeLine::mouseMoveEvent(QMouseEvent* l_pE) {
    const int l_iX = l_pE->position().toPoint().x();
    if (m_eDrag == eDrag::None) {
        bool l_bEdge = false;
        for (const sBlock& l_oB : m_vBlocks) { const QRect l_oR = f_RectOf(l_oB); l_bEdge = l_bEdge || (l_oB.m_iMs > 0 && l_oR.width() > 3 * g_iEdge && l_oR.contains(l_pE->position().toPoint()) && l_iX > l_oR.right() - g_iEdge); }
        setCursor(l_bEdge ? Qt::SizeHorCursor : Qt::ArrowCursor);
        return;
    }
    if (m_eDrag == eDrag::Seek) { if (m_fnSeek) m_fnSeek(std::min(f_MsAt(l_iX), m_iLength)); return; }
    if (std::abs(l_iX - m_iGrabX) < 4) return;   // (a click, not a drag)
    auto l_fnSnap = [](int l_iMs) { return std::max(0, (l_iMs + g_iSnap / 2) / g_iSnap * g_iSnap); };
    const int l_iBy = f_MsAt(l_iX) - m_iGrabMs;
    if (m_eDrag == eDrag::Move && m_fnMoved) m_fnMoved(m_oGrab.m_iTrack, m_oGrab.m_iCue, l_fnSnap(m_oGrab.m_iAt + l_iBy));
    if (m_eDrag == eDrag::Length && m_fnLength) m_fnLength(m_oGrab.m_iTrack, m_oGrab.m_iCue, std::max(g_iSnap, l_fnSnap(m_oGrab.m_iMs + l_iBy)));
}

void cTimeLine::mouseReleaseEvent(QMouseEvent*) { m_eDrag = eDrag::None; }

}  // namespace cined
