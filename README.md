# PiLink

Cliente nativo de Linux para controlar una Raspberry Pi por USB Gadget o Ethernet directo (RJ45), con SSH y un escritorio Wayland ya preparado. C++20, Qt Quick 6, LibSSH, libudev y LibVNCClient. Sin nube, servidor local de red ni agente residente propio.

**0.1.0 · Validación parcial del MVP.** Se comprobó la conexión a WayVNC por Ethernet directo en una Pi 4B sin HDMI. La aceptación por USB sigue pendiente. Consulta [progreso](docs/PROGRESS.md).

## AppImage para el PC Linux x86_64

El paquete de prueba se genera en `build/PiLink-0.1.0-x86_64.AppImage`. Es para el PC, no para instalar en la Raspberry Pi. Desde la raíz del proyecto:

```bash
cd build
sha256sum -c PiLink-0.1.0-x86_64.AppImage.sha256
chmod +x PiLink-0.1.0-x86_64.AppImage
./PiLink-0.1.0-x86_64.AppImage
```

Al abrir PiLink elige **Usar USB** o **Usar Ethernet**. Para saltar el selector, añade `--usb` o `--ethernet eno1` (sustituye `eno1` por el puerto del PC). No combines ambas opciones.

Sin FUSE, usa `--appimage-extract-and-run` como primer argumento. El paquete incluye Qt Quick, los plugins Wayland y XCB, LibSSH y LibVNCClient. Requiere glibc, libudev y controladores gráficos compatibles en el host. Probado en Arch Linux, no en distribuciones antiguas. [Cómo empaquetar](packaging/appimage/README.md).

## Compilar y abrir en Arch Linux

Dependencias de Arch: `base-devel cmake ninja pkgconf qt6-base qt6-declarative qt6-svg qt6-wayland libssh libvncserver libxkbcommon systemd-libs`. Para las pruebas locales también se necesitan `openssh python bash`. NetworkManager es opcional. Usa Qt 6.5 o posterior y LibVNCClient 0.9.15. Ejecuta como usuario normal.

```bash
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
./build/debug/pilink
```

Si usas una copia local verificada del paquete de Arch extraída en `.deps/usr` en vez de instalar libvncserver, sustituye la primera orden por `cmake --preset debug -DCMAKE_PREFIX_PATH="$PWD/.deps/usr"`. No borres esa carpeta mientras uses la compilación local. No se descargan dependencias durante la compilación. Para optimizar, usa el preset `release` al configurar y compilar; el binario queda en `build/release/pilink`. Con bibliotecas instaladas, se puede instalar solo el ejecutable con `cmake --install build/release --prefix "$HOME/.local"` y desinstalar retirando ese ejecutable de `~/.local/bin`.

## Primer uso

1. Sigue la [preparación de hardware](docs/HARDWARE_SETUP.md). Necesitas SSH y, solo para USB, USB Gadget. El visor requiere Wayland con salida activa y WayVNC **solo en loopback**. No basta con conectar una placa sin preparar.
2. En **Dispositivos**, elige **Usar USB** para el cable de datos del USB-C de la Pi 4B o **Usar Ethernet** para el cable RJ45 directo. Si hay varios puertos Ethernet, selecciona el del cable antes de continuar. Revisa la IP sugerida y escribe el usuario de la Pi. Usa contraseña o una clave cargada en ssh-agent.
3. **Probar SSH** verifica la identidad, autentica, ejecuta la [inspección de solo lectura](remote/bootstrap/inspect.sh) y cierra la conexión. Compara la huella de primera conexión por un medio independiente. Nunca aceptes una clave a ciegas.
4. En una Pi personal, si no hay servidor, marca **Iniciar WayVNC si está apagado (solo esta sesión)**. **Abrir escritorio** repite la verificación y abre el túnel para la sesión gráfica. Haz clic en el visor para darle foco. F11 alterna pantalla completa. **Desconectar** cierra la sesión y el túnel, y detiene solo el servidor iniciado por PiLink.

En **Dispositivos → Cambiar conexión** puedes volver al selector sin reiniciar PiLink. Primero cancela o desconecta cualquier sesión activa. Al cambiar se borran la dirección y la contraseña y se desmarca el inicio de WayVNC.

Solo se admite una sesión por vez. No incluye instalación automática, reconexión automática, terminal, SFTP, monitor, portapapeles ni operaciones de energía. La interfaz es en español con tema claro u oscuro. No se guardan contraseñas.

### Detección automática de IP

Elige el cable y espera unos segundos. PiLink rellena la IP si encuentra un candidato único. Si el mismo equipo tiene IPv4 e IPv6, prefiere IPv4. Si hay varias opciones, puedes elegir una en la lista o escribirla. La IP del PC se muestra aparte. Una sugerencia no confirma la identidad de la Pi.

PiLink consulta los vecinos del cable y, por USB, la puerta de enlace. Si no encuentra una dirección, intenta localizar `raspberrypi.local` por mDNS IPv4 y luego pide un eco IPv6 en el enlace. Esta búsqueda activa solo se hace en el puerto Ethernet directo elegido o cuando el único adaptador USB es el Raspberry Pi USB Gadget oficial (`2e8a:0013`). No se buscan equipos por Wi-Fi. En USB, `10.12.194.1` es una sugerencia de reserva solo si pertenece a la subred del PC.

Ambos extremos necesitan direcciones compatibles. Si la placa usa otro nombre, no responde o el PC no tiene IP, consulta el [diagnóstico](docs/TROUBLESHOOTING.md). PiLink no cambia la configuración de red.

### Prueba por Ethernet directo (RJ45)

Alimenta la placa por separado y selecciona **Usar Ethernet**. No necesitas USB Gadget. El selector muestra los puertos Ethernet físicos no USB. El acceso directo `./build/debug/pilink --ethernet eno1` permite indicar explícitamente el puerto físico del PC.

PiLink acepta IPv4 de esa subred o IPv6 de enlace local (`fe80::…`). Para un cable sin DHCP consulta la [guía de enlace local](docs/HARDWARE_SETUP.md#ethernet-directo-sin-dhcp). SSH, la comprobación de huella y los requisitos del escritorio son los mismos que por USB.

[Arquitectura](docs/ARCHITECTURE.md) · [Seguridad](docs/SECURITY.md) · [Protocolo](docs/PROTOCOL.md) · [Pruebas](docs/TESTING.md) · [Problemas](docs/TROUBLESHOOTING.md) · [Plan](docs/ROADMAP.md)

Licencia del código de PiLink: [GPL-3.0-only](LICENSE). Las dependencias conservan sus licencias. Se revisaron los metadatos de Arch: LibVNCServer/Client GPL-2.0-or-later, Qt Base/Declarative LGPL-3.0-only o GPL-3.0-only entre sus opciones, LibSSH y libudev LGPL-2.1-or-later. Revisar avisos y obligaciones de redistribución antes de empaquetar.
