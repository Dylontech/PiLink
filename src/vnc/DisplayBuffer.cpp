#include "DisplayBuffer.h"

void DisplayBuffer::publish(const QImage &pixels, QRect area)
{
    QMutexLocker lock(&m_lock);
    area = area.intersected(pixels.rect());
    if (area.isEmpty())
        return;
    const bool notify = m_dirty.isEmpty();
    if (m_image.size() != pixels.size()) {
        m_image = QImage(pixels.size(), QImage::Format_RGB32);
        m_image.fill(Qt::black);
        m_dirty = pixels.rect();
    }
    if (m_image.isNull())
        return;
    for (int y = area.top(); y <= area.bottom(); ++y) {
        auto *dest = reinterpret_cast<QRgb *>(m_image.scanLine(y));
        const auto *src = reinterpret_cast<const QRgb *>(pixels.constScanLine(y));
        for (int x = area.left(); x <= area.right(); ++x)
            dest[x] = src[x] | 0xff000000u;
    }
    m_dirty |= area;
    lock.unlock();
    if (notify)
        emit changed();
}

QRect DisplayBuffer::takeDirty(QSize &size)
{
    QMutexLocker lock(&m_lock);
    size = m_image.size();
    return std::exchange(m_dirty, {});
}

void DisplayBuffer::draw(QPainter &painter, const QRectF &target)
{
    QMutexLocker lock(&m_lock);
    painter.drawImage(target, m_image);
}

void DisplayBuffer::clear()
{
    QMutexLocker lock(&m_lock);
    m_image = {};
    m_dirty = {};
    m_events.clear();
    lock.unlock();
    emit changed();
}

void DisplayBuffer::send(Input input)
{
    QMutexLocker lock(&m_lock);
    if (input.kind == Input::Pointer && !m_events.isEmpty() && m_events.last().kind == Input::Pointer
        && m_events.last().code == input.code) {
        m_events.last() = input;
        return;
    }
    if (m_events.size() >= 2048)
        m_events = {{Input::Release}};
    m_events << input;
}

QList<Input> DisplayBuffer::takeInput()
{
    QMutexLocker lock(&m_lock);
    return std::exchange(m_events, {});
}
