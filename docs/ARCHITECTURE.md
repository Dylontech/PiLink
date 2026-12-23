# Arquitectura

PiLink Desktop es una aplicación Linux de usuario, de una sola sesión. No depende de Internet, XEmbed, de un daemon propio ni de APIs externas. Las carpetas sin implementación quedan reservadas para las fases del [plan](ROADMAP.md); Git no conserva directorios vacíos.

```text
Qt Quick ── DeviceManager ── udev net + QNetworkInterface + D-Bus de NetworkManager
    │
    ├── ConnectionManager ── SSHManager (LibSSH, hilo de sesión)
    │                           ├── exec: inspección Bash de solo lectura
    │                           └── direct-tcpip → 127.0.0.1:5900 de la Pi
    │                                     ↕ socketpair privado
    └── FramebufferRenderer  ↔  VNCClient (hilo RFB, LibVNCClient)
```

- Detección por ancestro USB del dispositivo de red, no por prefijo del nombre. Una interfaz no acredita modelo ni identidad. El sondeo periódico cubre cambios de IP sin eventos USB. D-Bus solo aporta pistas, no es obligatorio.
- El selector cuenta las interfaces USB y enumera los puertos Ethernet físicos no USB. No consulta vecinos hasta elegir el modo. `--usb` y `--ethernet INTERFAZ` permiten entrar directamente. El hilo de detección consulta las cachés ARP y de iproute2. Si faltan pistas, LinkDiscovery usa mDNS IPv4 y eco IPv6 limitados al cable según el [protocolo](PROTOCOL.md). UsbDetector filtra las direcciones y determina la sugerencia. La aplicación no cambia perfiles.
- ConnectionManager bloquea el cambio durante una sesión. Al cambiar, DeviceManager limpia la lista, descarta el resultado pendiente del modo anterior y lanza otra detección en segundo plano.
- La UI elige interfaz, IP y usuario. Una máquina de estados publica el progreso y permite cancelar. El hilo SSH es el único propietario de la sesión y los canales. La UI decide sobre la huella; sin aceptación no se envían credenciales.
- La Pi preparada aporta SSH, escritorio Wayland del usuario, salida habilitada y WayVNC en loopback. Bootstrap solo inspecciona en esta fase. No se inicia un compositor como root ni se presupone que WayVNC crea una pantalla.
- Un par de sockets Unix evita exponer un puerto local a otros procesos. El hilo RFB recibe eventos de entrada y devuelve cambios de imagen. Qt Quick conserva la proporción y traduce coordenadas con la misma geometría. Al terminar se cierra el transporte y se reúnen los hilos antes de destruir los recursos.
- No hay persistencia de credenciales. El archivo de hosts conocidos de OpenSSH conserva claves públicas. Ver [seguridad](SECURITY.md) y [protocolo](PROTOCOL.md).
