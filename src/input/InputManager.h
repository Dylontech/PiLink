#pragma once
#include <QKeyEvent>
#include <QRectF>

namespace InputManager {
quint32 keysym(const QKeyEvent &event);
QRectF viewport(QSizeF window, QSize remote);
QPoint position(QPointF point, QRectF viewport, QSize remote);
int buttons(Qt::MouseButtons pressed);
}
