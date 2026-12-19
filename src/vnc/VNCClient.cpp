#include "VNCClient.h"
#include "ssh/SSHManager.h"
#include <QSet>
#include <QDeadlineTimer>
#include <rfb/rfbclient.h>
#include <unistd.h>

namespace {
struct Decoder {
    DisplayBuffer &display;
    QImage pixels;
    bool received = false;
};
char tag;
Decoder &context(rfbClient *client)
{
    return *static_cast<Decoder *>(rfbClientGetClientData(client, &tag));
}
rfbBool allocate(rfbClient *client)
{
    auto &image = context(client).pixels;
    if (client->width <= 0 || client->height <= 0 || client->width > 8192 || client->height > 8192
        || qint64(client->width) * client->height > 16777216)
        return FALSE;
    image = QImage(client->width, client->height, QImage::Format_RGB32);
    if (image.isNull())
        return FALSE;
    image.fill(Qt::black);
    client->frameBuffer = image.bits();
    return TRUE;
}
void update(rfbClient *client, int x, int y, int w, int h)
{
    auto &decoder = context(client);
    decoder.received = true;
    decoder.display.publish(decoder.pixels, QRect(x, y, w, h));
}

struct Controls {
    QSet<quint32> keys;
    QPoint point;
    int buttons = 0;
    bool send(rfbClient *client, const Input &event) {
        switch (event.kind) {
        case Input::Pointer:
            point = event.point;
            buttons = int(event.code);
            return SendPointerEvent(client, point.x(), point.y(), buttons);
        case Input::Key:
            if (event.down) keys.insert(event.code);
            else keys.remove(event.code);
            return SendKeyEvent(client, event.code, event.down);
        case Input::Release:
            for (const auto key : std::as_const(keys))
                SendKeyEvent(client, key, FALSE);
            keys.clear();
            if (buttons)
                SendPointerEvent(client, point.x(), point.y(), 0);
            buttons = 0;
            return true;
        }
        return false;
    }
};
}

void VNCClient::run(int fd, DisplayBuffer &display, std::stop_token stop, const std::function<void()> &connected)
{
    Decoder decoder{display, {}};
    std::unique_ptr<rfbClient, decltype(&rfbClientCleanup)> owner(rfbGetClient(8, 3, 4), rfbClientCleanup);
    auto *client = owner.get();
    if (!client) {
        close(fd);
        throw SessionError{QObject::tr("No se pudo iniciar LibVNCClient.")};
    }
    client->sock = fd;
    client->readTimeout = 8;
    client->canHandleNewFBSize = TRUE;
    client->format.redShift = 16;
    client->format.greenShift = 8;
    client->format.blueShift = 0;
    client->format.bigEndian = QSysInfo::ByteOrder == QSysInfo::BigEndian;
    client->MallocFrameBuffer = allocate;
    client->GotFrameBufferUpdate = update;
    client->GetPassword = [](rfbClient *) -> char * { return nullptr; };
    rfbClientSetClientData(client, &tag, &decoder);
    // The private socket is already connected; do not ask LibVNC to open a TCP port.
    const uint32_t schemes[] = {rfbNoAuth};
    SetClientAuthSchemes(client, schemes, 1);
    if (!SetNonBlocking(fd) || !InitialiseRFBConnection(client))
        throw SessionError{QObject::tr("Falló VNC. Se requiere WayVNC local con autenticación delegada a SSH.")};
    client->width = client->si.framebufferWidth;
    client->height = client->si.framebufferHeight;
    client->updateRect = {0, 0, client->width, client->height};
    client->isUpdateRectManagedByLib = TRUE;
    if (!allocate(client) || !SetFormatAndEncodings(client)
        || !SendFramebufferUpdateRequest(client, 0, 0, client->width, client->height, FALSE))
        throw SessionError{QObject::tr("Formato o resolución de pantalla no admitidos.")};
    Controls controls;
    bool first = true;
    QDeadlineTimer deadline(12000);
    while (!stop.stop_requested()) {
        for (const auto &input : display.takeInput())
            if (!controls.send(client, input))
                throw SessionError{QObject::tr("Se interrumpió la entrada remota.")};
        const int ready = client->buffered ? 1 : WaitForMessage(client, 15000);
        if (ready < 0 || (ready && !HandleRFBServerMessage(client)))
            break;
        if (first && deadline.hasExpired())
            throw SessionError{QObject::tr("WayVNC no envió una imagen a tiempo.")};
        if (first && decoder.received) {
            connected();
            first = false;
        }
    }
    controls.send(client, {Input::Release});
    if (!stop.stop_requested())
        throw SessionError{QObject::tr("Se cerró el escritorio remoto. Comprueba el cable y WayVNC.")};
}
