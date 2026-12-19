# Plan de implementación

## 0 · Viabilidad
1. Inventariar host, toolchain, bibliotecas y licencias. Consultar las API oficiales; contrastar con cabeceras instaladas.
2. Buscar interfaces USB sin tocar perfiles ni rutas. Verificar el modo de rpi-usb-gadget y la alimentación en una Pi 4B.
3. Con equipo preparado, probar SSH, salida Wayland activa sin HDMI y TigerVNC sobre un túnel. Sin hardware, registrar el bloqueo y probar los transportes por separado.

## 1 · MVP para una Pi preparada
1. Crear la estructura, presets y una ventana Qt Quick. Verificar arranque sin dispositivo.
2. Enumerar interfaces Ethernet USB con udev, observar cambios y dirección local; leer gateway por D-Bus. Probar selección de candidato, desconexión y ausencia de permisos.
3. Conectar solo a una IPv4 de ese enlace. Validar identidad antes de autenticarse; probar rechazo, alta y cambio de clave. Inspección de solo lectura mediante Bash.
4. Abrir direct-tcpip al loopback remoto. Decodificar con LibVNCClient; comprobar píxeles, escalado, entrada y cierre, sin visor externo.
5. Ejecutar la matriz física de TESTING.md. No declarar completado el MVP hasta validar sus diez criterios en Arch/Hyprland con la Pi.

## Después del MVP
- 2: bootstrap autorizado e idempotente con copias y reversión, salida headless, perfiles, reintentos limitados y diagnóstico.
- 3: PTY con emulador, SFTP, monitor, portapapeles optativo, energía con confirmación y varias sesiones.
- 4: ICS opcional, servicios, contenedores, GPIO, microSD, instalación offline y posible agente.
- 5: medir antes de optimizar; evaluar H.264, GStreamer, audio y otros modelos. Distribución: Arch primero, después AppImage y DEB.
