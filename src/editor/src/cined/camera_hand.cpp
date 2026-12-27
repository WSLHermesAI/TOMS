// camera_hand.cpp -- see camera_hand.h.
#include "camera_hand.h"

#include <QMouseEvent>
#include <QWheelEvent>
#include <QWidget>

#include <algorithm>
#include <cmath>

namespace cined {

cCameraHand::cCameraHand(QWidget* l_pOver, std::function<void(const tView*)> l_fnShow) : QObject(l_pOver), m_pOver(l_pOver), m_fnShow(std::move(l_fnShow)) {
    l_pOver->installEventFilter(this);
}

void cCameraHand::f_Hold(bool l_bOn, const tView& l_oFrom) {
    m_bOn = l_bOn;
    if (l_bOn) m_oView = l_oFrom;
    m_fnShow(l_bOn ? &m_oView : nullptr);
}

void cCameraHand::f_Turn(float l_fX, float l_fY) {
    const glm::vec3 l_v3Arm = m_oView.m_v3Eye - m_oView.m_v3Look;
    const float l_fFar = std::max(0.05f, glm::length(l_v3Arm));
    const float l_fYaw = std::atan2(l_v3Arm.x, l_v3Arm.z) - glm::radians(l_fX);
    const float l_fUp = std::clamp(std::asin(std::clamp(l_v3Arm.y / l_fFar, -1.0f, 1.0f)) + glm::radians(l_fY), glm::radians(-60.0f), glm::radians(85.0f));
    m_oView.m_v3Eye = m_oView.m_v3Look + l_fFar * glm::vec3(std::sin(l_fYaw) * std::cos(l_fUp), std::sin(l_fUp), std::cos(l_fYaw) * std::cos(l_fUp));
    m_oView.m_v3Eye.y = std::max(0.15f, m_oView.m_v3Eye.y);
    m_fnShow(&m_oView);
}

void cCameraHand::f_Move(float l_fX, float l_fY) {
    const glm::vec3 l_v3Ahead = m_oView.m_v3Look - m_oView.m_v3Eye;
    const float l_fHigh = 2.0f * glm::length(l_v3Ahead) * std::tan(glm::radians(m_oView.m_fFovY) * 0.5f);
    const glm::vec3 l_v3Right = glm::normalize(glm::cross(l_v3Ahead, glm::vec3(0.0f, 1.0f, 0.0f))), l_v3Up = glm::normalize(glm::cross(l_v3Right, l_v3Ahead));
    const glm::vec3 l_v3By = (l_v3Up * l_fY - l_v3Right * l_fX) * l_fHigh;
    m_oView.m_v3Eye += l_v3By;
    m_oView.m_v3Look += l_v3By;
    m_oView.m_v3Eye.y = std::max(0.15f, m_oView.m_v3Eye.y);
    m_fnShow(&m_oView);
}

void cCameraHand::f_Near(float l_fSteps) {
    const glm::vec3 l_v3Arm = m_oView.m_v3Eye - m_oView.m_v3Look;
    const float l_fFar = glm::length(l_v3Arm);
    if (l_fFar < 1e-3f) return;
    m_oView.m_v3Eye = m_oView.m_v3Look + l_v3Arm / l_fFar * std::clamp(l_fFar * std::pow(0.88f, l_fSteps), 0.4f, 40.0f);
    m_fnShow(&m_oView);
}

bool cCameraHand::eventFilter(QObject* l_pO, QEvent* l_pE) {
    if (!m_bOn || l_pO != m_pOver) return false;
    if (l_pE->type() == QEvent::MouseButtonPress) { m_oWas = static_cast<QMouseEvent*>(l_pE)->position(); return true; }
    if (l_pE->type() == QEvent::MouseButtonRelease || l_pE->type() == QEvent::MouseButtonDblClick) return true;
    if (l_pE->type() == QEvent::Wheel) { f_Near((float)static_cast<QWheelEvent*>(l_pE)->angleDelta().y() / 120.0f); return true; }
    if (l_pE->type() != QEvent::MouseMove) return false;
    const auto* l_pM = static_cast<QMouseEvent*>(l_pE);
    const QPointF l_oBy = l_pM->position() - m_oWas;
    m_oWas = l_pM->position();
    if (l_pM->buttons() & Qt::LeftButton) f_Turn((float)l_oBy.x() * 0.35f, (float)l_oBy.y() * 0.35f);
    else if (l_pM->buttons() & (Qt::RightButton | Qt::MiddleButton)) f_Move((float)l_oBy.x() / (float)std::max(1, m_pOver->height()), (float)l_oBy.y() / (float)std::max(1, m_pOver->height()));
    return true;
}

}  // namespace cined
