#pragma once
#include "DisplayBuffer.h"
#include <QQuickPaintedItem>

class FramebufferRenderer : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(DisplayBuffer *display READ display WRITE setDisplay NOTIFY displayChanged)
    Q_PROPERTY(QSize resolution READ resolution NOTIFY resolutionChanged)
public:
    FramebufferRenderer();
    DisplayBuffer *display() const { return m_display; }
    void setDisplay(DisplayBuffer *display);
    QSize resolution() const { return m_size; }
    Q_INVOKABLE void releaseInput();
    void paint(QPainter *painter) override;
signals:
    void displayChanged();
    void resolutionChanged();
protected:
    void hoverMoveEvent(QHoverEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void wheelEvent(QWheelEvent *) override;
    void keyPressEvent(QKeyEvent *) override;
    void keyReleaseEvent(QKeyEvent *) override;
    void focusOutEvent(QFocusEvent *) override;
    void mouseUngrabEvent() override;
private:
    void refresh();
    void pointer(QPointF point, int buttons);
    void key(QKeyEvent *event, bool down);
    DisplayBuffer *m_display = nullptr;
    QSize m_size;
    QHash<quint32, quint32> m_pressed;
    int m_wheel = 0;
};
