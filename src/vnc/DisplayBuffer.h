#pragma once
#include <QImage>
#include <QMutex>
#include <QObject>
#include <QPainter>

struct Input {
    enum Kind { Key, Pointer, Release } kind;
    quint32 code = 0;
    bool down = false;
    QPoint point{};
};

class DisplayBuffer : public QObject {
    Q_OBJECT
public:
    void publish(const QImage &pixels, QRect area);
    void draw(QPainter &painter, const QRectF &target);
    QRect takeDirty(QSize &size);
    void clear();
    void send(Input input);
    QList<Input> takeInput();
signals:
    void changed();
private:
    QMutex m_lock;
    QImage m_image;
    QRect m_dirty;
    QList<Input> m_events;
};
