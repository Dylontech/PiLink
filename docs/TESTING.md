# Verificación

En la raíz del proyecto usa las instrucciones del [README](../README.md), después `ctest --preset debug -V`. No ejecutes como root. El entorno debe permitir sockets de usuario y loopback. No se necesita una Pi para las pruebas automáticas.

| Grupo | Cobertura | Límites |
|---|---|---|
| core | Subred /28, IP local, red, broadcast, destino ajeno, ámbito IPv6 de enlace local, rechazo de loopback como interfaz física, campos inválidos, interpretación de inspección, escalado, botones y keysyms | No ejercita un teclado físico |
| ui | Selector USB y Ethernet con cero, uno y varios puertos, cambio de modo, lista de interfaces inyectada solo en la vista, sugerencias IPv4 e IPv6 con ámbito sin truncar, rechazo de interfaz ficticia por el backend real, limpieza del secreto, navegación | No se inyecta éxito SSH ni se sustituye udev en producción |
| startup | Carga de QML sin advertencias, fin de la primera enumeración local del selector y captura offscreen en software | No sustituye Hyprland; para el host ejecutar `QT_QPA_PLATFORM=wayland ./build/debug/pilink --smoke-test` |
| loopback | OpenSSH no privilegiado y ssh-agent temporales, claves desechables, rechazo y alta de huella, clave ya conocida y cambiada, autenticación con llave, rechazo del método contraseña, inspección real, túnel y LibVNCServer local con imagen roja, cambio 160×120 → 320×240, ñ, clic, liberación y cierre | No prueba contraseña válida ni un servidor que admita contraseñas, USB, labwc o WayVNC. Si faltan herramientas devuelve 77 (omitido) |

El guion de loopback limita los servidores al equipo, crea sus claves en un directorio temporal privado y al salir detiene los procesos de prueba y borra solo ese directorio. No usa las claves personales ni edita la configuración de sshd. Para reproducir solo este caso: `ctest --preset debug -R loopback --output-on-failure`.

Para la detección automática, core comprueba respuestas mDNS, exclusión de direcciones del PC, ámbitos y ambigüedad entre vecinos. UI verifica llegada tardía, selección de IP, IPv6 USB y aviso de transmisión. El caso `mdnsLoopback` intercambia la consulta y una respuesta por `lo` (se omite si no puede usar UDP/5353). No sustituye una prueba en cable. Con una Pi y la caché de vecinos inicialmente vacía, verifica que se sugiera su IP sin ejecutar ping de antemano. Contrasta con la consola de la Pi y comprueba que una IP editada no cambie al actualizar.

Con IPv6 habilitado se verifica también la negociación, persistencia de clave temporal y autenticación por agente en ::1. Para probar aparte el cable RJ45, sigue la [guía de enlace local](HARDWARE_SETUP.md#ethernet-directo-sin-dhcp), ejecuta PiLink con `--ethernet INTERFAZ` y contrasta la dirección propuesta con `ip neigh show dev INTERFAZ`. Comprueba que la IPv6 del PC y una dirección con otra zona se rechacen, y que al cancelar la huella no se guarde la clave. No cuenta como prueba de USB Gadget.

## Matriz física pendiente

Usar una Pi de prueba, seguir [HARDWARE_SETUP.md](HARDWARE_SETUP.md) y registrar fecha, versiones, conexión, resolución y resultado real. No alterar instalaciones en uso para generar fallos.

- [x] Arranque en Arch/Hyprland sin Pi: cero interfaces Ethernet USB y sin errores de detección en el host de desarrollo.
- [ ] Conectar Pi 4B por USB-C sin HDMI. Contrastar hotplug e IP con ip, udevadm y NetworkManager. Probar modo de reserva y DHCP alternativo. Verificar que las rutas del host no se modifican por PiLink.
- [ ] SSH de la Pi: comparar huella por consola fiable; rechazar primero, autorizar después. Probar contraseña correcta e incorrecta y clave autorizada. Cambiar a otra placa con la misma IP: debe bloquearse sin enviar el secreto.
- [ ] Sin WayVNC, sin sesión, Lite, sin salida o con puerto público: explicar el requisito; nunca mostrar un escritorio conectado. Probar desconexión durante inspección.
- [ ] Probar TigerVNC por túnel independiente y después el visor integrado. Probar 1280×720 y 1920×1080, escalado, cambio de resolución, F11 y pérdida de foco con teclas y botones pulsados. Probar ñ, tildes, AltGr, combinaciones, rueda y arrastre.
- [ ] Tras preparar paquetes, repetir sin Internet, Wi-Fi, router ni monitor. Desconectar desde la UI, cortar el enlace de datos sin interrumpir alimentación y volver a conectar manualmente. Comprobar procesos y canales residuales. No interrumpir la escritura de la tarjeta.
- [ ] Revisar síntomas de alimentación con `vcgencmd get_throttled` si existe; no provocar subtensión. Medir latencia y CPU solo con datos reales.
- [ ] Fases posteriores: desconexión durante instalación, restauración, reconexión automática, reinicio remoto con autorización y transferencia SFTP. No están disponibles en esta versión.
