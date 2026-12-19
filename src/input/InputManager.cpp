#include "InputManager.h"
#include <xkbcommon/xkbcommon.h>

quint32 InputManager::keysym(const QKeyEvent &event)
{
    // Qt Wayland exposes the layout-resolved XKB keysym, including dead keys.
    if (event.nativeVirtualKey())
        return event.nativeVirtualKey();
    const int key = event.key();
    switch (key) {
    case Qt::Key_Shift: return XKB_KEY_Shift_L;
    case Qt::Key_Control: return XKB_KEY_Control_L;
    case Qt::Key_Alt: return XKB_KEY_Alt_L;
    case Qt::Key_AltGr: return XKB_KEY_ISO_Level3_Shift;
    case Qt::Key_Meta: return XKB_KEY_Super_L;
    case Qt::Key_Backspace: return XKB_KEY_BackSpace;
    case Qt::Key_Escape: return XKB_KEY_Escape;
    case Qt::Key_Delete: return XKB_KEY_Delete;
    case Qt::Key_Return: return XKB_KEY_Return;
    case Qt::Key_Enter: return XKB_KEY_KP_Enter;
    case Qt::Key_Tab: return XKB_KEY_Tab;
    case Qt::Key_PageUp: return XKB_KEY_Page_Up;
    case Qt::Key_PageDown: return XKB_KEY_Page_Down;
    }
    if (key >= Qt::Key_Escape && key <= Qt::Key_F35)
        return xkb_keysym_from_name(QKeySequence(key).toString(QKeySequence::PortableText).toLatin1(),
                                    XKB_KEYSYM_CASE_INSENSITIVE);
    const auto chars = event.text().toUcs4();
    return chars.size() == 1 ? xkb_utf32_to_keysym(chars.front()) : 0;
}

QRectF InputManager::viewport(QSizeF window, QSize remote)
{
    if (remote.isEmpty() || window.isEmpty())
        return {};
    auto size = QSizeF(remote).scaled(window, Qt::KeepAspectRatio);
    return QRectF((window.width()-size.width())/2, (window.height()-size.height())/2, size.width(), size.height());
}

QPoint InputManager::position(QPointF point, QRectF view, QSize remote)
{
    if (view.isEmpty() || remote.isEmpty())
        return {};
    return {qBound(0, int((point.x()-view.left()) * remote.width()/view.width()), remote.width()-1),
            qBound(0, int((point.y()-view.top()) * remote.height()/view.height()), remote.height()-1)};
}

int InputManager::buttons(Qt::MouseButtons pressed)
{
    return (pressed & Qt::LeftButton ? 1 : 0) | (pressed & Qt::MiddleButton ? 2 : 0)
           | (pressed & Qt::RightButton ? 4 : 0);
}
