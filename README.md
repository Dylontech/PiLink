# PiLink

Cliente nativo de Linux para controlar una Raspberry Pi mediante Ethernet por USB, SSH y un escritorio Wayland ya preparado. C++20, Qt Quick 6, LibSSH, libudev y LibVNCClient. Sin nube, servidor local de red ni agente residente propio.

**0.1.0 · Validación parcial del MVP.** El panel, SSH y el visor están implementados. Se probó la ventana en Arch/Hyprland sin Pi y el transporte con OpenSSH y LibVNCServer locales. La sesión con una Pi 4B física sin monitor sigue pendiente. Consulta [progreso](docs/PROGRESS.md).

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

1. Sigue la [preparación de hardware](docs/HARDWARE_SETUP.md). Necesitas USB Gadget y SSH. El visor requiere Wayland con salida activa y WayVNC **solo en loopback**. No basta con conectar una placa sin preparar.
2. Conecta el cable de datos y abre **Dispositivos**. Elige interfaz, revisa la IP sugerida y escribe el usuario de la Pi. Usa contraseña o una clave cargada en ssh-agent.
3. **Probar SSH** verifica la identidad, autentica, ejecuta la [inspección de solo lectura](remote/bootstrap/inspect.sh) y cierra la conexión. Compara la huella de primera conexión por un medio independiente. Nunca aceptes una clave a ciegas.
4. **Abrir escritorio** repite la verificación y abre el túnel para la sesión gráfica. Haz clic en el visor para darle foco. F11 alterna pantalla completa. **Desconectar** cierra la sesión y el túnel, no detiene el servidor que preparaste.

Solo se admite una sesión IPv4 por vez. No incluye instalación automática, reconexión automática, terminal, SFTP, monitor, portapapeles ni operaciones de energía. La interfaz es en español con tema claro u oscuro. No se guardan contraseñas.

[Arquitectura](docs/ARCHITECTURE.md) · [Seguridad](docs/SECURITY.md) · [Protocolo](docs/PROTOCOL.md) · [Pruebas](docs/TESTING.md) · [Problemas](docs/TROUBLESHOOTING.md) · [Plan](docs/ROADMAP.md)

Licencia del código de PiLink: [GPL-3.0-only](LICENSE). Las dependencias conservan sus licencias. Se revisaron los metadatos de Arch: LibVNCServer/Client GPL-2.0-or-later, Qt Base/Declarative LGPL-3.0-only o GPL-3.0-only entre sus opciones, LibSSH y libudev LGPL-2.1-or-later. Revisar avisos y obligaciones de redistribución antes de empaquetar.
