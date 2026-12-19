#include "FramebufferRenderer.h"
#include "input/InputManager.h"

FramebufferRenderer::FramebufferRenderer()
{
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton | Qt::MiddleButton);
    setAcceptHoverEvents(true);
    setFillColor(Qt::black);
}

void FramebufferRenderer::setDisplay(DisplayBuffer *display)
{
    if (m_display == display)
        return;
    if (m_display)
        disconnect(m_display, nullptr, this, nullptr);
    m_display = display;
    if (display) {
        connect(display, &DisplayBuffer::changed, this, &FramebufferRenderer::refresh, Qt::QueuedConnection);
        refresh();
    }
    emit displayChanged();
}

void FramebufferRenderer::refresh()
{
    const auto before = m_size;
    const auto dirty = m_display->takeDirty(m_size);
    if (before != m_size) {
        releaseInput();
        emit resolutionChanged();
        update();
    } else if (!dirty.isEmpty() && !m_size.isEmpty()) {
        const auto view = InputManager::viewport(size(), m_size);
        QTransform t;
        t.translate(view.left(), view.top());
        t.scale(view.width()/m_size.width(), view.height()/m_size.height());
        update(t.mapRect(QRectF(dirty)).toAlignedRect().adjusted(-1,-1,1,1));
    }
}

void FramebufferRenderer::paint(QPainter *painter)
{
    if (m_display && !m_size.isEmpty()) {
        painter->setRenderHint(QPainter::SmoothPixmapTransform);
        m_display->draw(*painter, InputManager::viewport(size(), m_size));
    }
}

void FramebufferRenderer::pointer(QPointF point, int buttons)
{
    if (!m_display || m_size.isEmpty())
        return;
    const auto view = InputManager::viewport(size(), m_size);
    m_display->send({Input::Pointer, quint32(buttons), false, InputManager::position(point, view, m_size)});
}

void FramebufferRenderer::hoverMoveEvent(QHoverEvent *e)
{
    if (InputManager::viewport(size(), m_size).contains(e->position()))
        pointer(e->position(), 0);
}

void FramebufferRenderer::mousePressEvent(QMouseEvent *e)
{
    if (!InputManager::viewport(size(), m_size).contains(e->position())) {
        e->ignore();
        return;
    }
    forceActiveFocus();
    mouseMoveEvent(e);
}

void FramebufferRenderer::mouseMoveEvent(QMouseEvent *e) { pointer(e->position(), InputManager::buttons(e->buttons())); }
void FramebufferRenderer::mouseReleaseEvent(QMouseEvent *e) { mouseMoveEvent(e); }

void FramebufferRenderer::wheelEvent(QWheelEvent *e)
{
    if (!InputManager::viewport(size(), m_size).contains(e->position()))
        return;
    m_wheel += e->angleDelta().y();
    const int mask = InputManager::buttons(e->buttons());
    while (qAbs(m_wheel) >= 120) {
        pointer(e->position(), mask | (m_wheel > 0 ? 8 : 16));
        pointer(e->position(), mask);
        m_wheel += m_wheel > 0 ? -120 : 120;
    }
}

void FramebufferRenderer::key(QKeyEvent *event, bool down)
{
    if (!m_display || m_size.isEmpty())
        return;
    const auto id = event->nativeScanCode() ? event->nativeScanCode() : quint32(event->key());
    if (event->isAutoRepeat() && !down)
        return;
    const auto symbol = down ? InputManager::keysym(*event) : m_pressed.take(id);
    if (!symbol)
        return;
    if (down)
        m_pressed.insert(id, symbol);
    m_display->send({Input::Key, symbol, down});
}

void FramebufferRenderer::keyPressEvent(QKeyEvent *e) { key(e, true); }
void FramebufferRenderer::keyReleaseEvent(QKeyEvent *e) { key(e, false); }

void FramebufferRenderer::releaseInput()
{
    m_pressed.clear();
    m_wheel = 0;
    if (m_display)
        m_display->send({Input::Release});
}

void FramebufferRenderer::focusOutEvent(QFocusEvent *e)
{
    releaseInput();
    QQuickPaintedItem::focusOutEvent(e);
}

void FramebufferRenderer::mouseUngrabEvent() { releaseInput(); }
