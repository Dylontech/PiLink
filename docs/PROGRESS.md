# 23 dic · Detección física por Ethernet tras el reinicio

- En Linux Zen 7.3.9, eno1 negoció 1 Gbps sin errores, pero no tenía IP porque el perfil manual PiLink-directo estaba inactivo. Con autorización se activó ese perfil existente, sin habilitar autoconexión ni rutas predeterminadas por eno1.
- El AppImage en modo Ethernet completó automáticamente la IPv6 de enlace local de la Pi con ámbito antes del ping. Ya había un vecino en caché; esta prueba no valida el descubrimiento con caché vacía. Respondieron 3/3 ecos y OpenSSH verificó la clave ED25519 conocida, sin enviar credenciales. No se probó el escritorio.
- Si se pierde el enlace, volver a seleccionar PiLink-directo en NetworkManager. El fallo de transmisión USB sigue pendiente de diagnóstico desde la placa.

# 23 dic · Comparación del kernel del PC

- El 19 dic con Linux Zen 7.3.7, el mismo puerto USB obtuvo 10.12.194.6 por DHCP en unos tres segundos, sin avisos de bloqueo TX de cdc_ether en ese arranque. Pacman actualizó Zen a 7.3.9 el 22 dic a las 22:06. En dos arranques del 23 con Zen 7.3.9 se repitieron los bloqueos TX y falló DHCP. El reinicio de las 17:16 no cambió la versión del kernel.
- Es una correlación, no una causa confirmada. Solo se leyeron registros y archivos de arranque. Siguiente prueba: comparar en el mismo puerto y con el mismo cable usando Linux LTS 6.18.70, ya instalado, sin desinstalar Zen. No se reinició ni se cambió el arranque.

# 23 dic · Revisión física tras cambiar el cable USB

- Arch registró la desconexión y una nueva enumeración a 480 Mb/s del Gadget 2e8a:0013 en el mismo puerto. La suspensión automática estaba desactivada. Volvieron los tiempos de espera de transmisión de cdc_ether y NetworkManager no obtuvo concesión DHCP.
- Con autorización se probó un perfil en memoria solo en ese USB, sin ruta predeterminada, con 10.12.194.6/28 e IPv6 local. Apareció 10.12.194.1 en estado PROBE, sin responder al ping. Solo el PC contestó al eco IPv6. RX pasó de 208 a 217 paquetes, TX permaneció en 3 y los errores TX pasaron de 151 a 181. Se retiró el perfil de prueba. No se autenticó ni modificó la Pi.
- El fallo se reproduce fuera de PiLink y sin depender de DHCP. Coincide con un [bloqueo de recepción de USB Gadget descrito en el proyecto](https://github.com/raspberrypi/rpi-usb-gadget/pull/31), no confirmado en esta placa. Siguiente paso: contrastar registros de dwc2, recepción de usb0 y alimentación desde la Pi por consola o Ethernet.

# 23 dic · Detección automática de IP por cable

- **Cambios:** UsbDetector y NetworkManagerAdapter filtran vecinos por enlace y agrupan IPv4 e IPv6 de una misma MAC. LinkDiscovery añade mDNS IPv4 y eco IPv6 en segundo plano si faltan candidatos. Solo se emiten por Ethernet directo elegido o por el Gadget oficial `2e8a:0013` cuando es la única interfaz Ethernet USB. El Gadget también admite IPv6 de enlace local con ámbito. El formulario separa la IP del PC, completa la sugerencia, permite elegir entre varias direcciones y avisa de errores TX sin cambiar una IP editada.
- **Pruebas locales:** compilación debug y 4/4 grupos de CMake Tools aprobados (core, ui, startup y loopback). Filtrado, respuestas mDNS inválidas, doble pila, ambigüedad, llegada tardía de IP, IPv6 USB, selección y aviso de errores. Intercambio mDNS real con respuesta de prueba limitada a loopback. AppImage Release reconstruido; arranque y SHA-256 verificados.
- **Prueba física parcial:** el PC reconoció Raspberry Pi USB Gadget en `enp7s0f4u1`. Solo hubo IPv6 local del PC durante un intento de DHCP, sin vecinos. No se recibieron ecos IPv6 por el cable. NetworkManager agotó DHCP y retiró las direcciones; el kernel registró tiempos de espera de transmisión en cdc_ether. El AppImage identificó el adaptador y mostró la advertencia de transmisión sin inventar una IP. Ethernet sin enlace. No se cambió la configuración ni se inició SSH.
- **Siguiente paso:** comprobar alimentación, cable de datos y puerto USB. Con el enlace operativo, contrastar la IP sugerida con la consola de la Pi y probar también Ethernet directo sin vecinos previos. Aún no se verificó físicamente una respuesta de descubrimiento con esta versión.

# 22 dic · AppImage recompilado

- **Paquete:** compilación Release aislada desde el código actual y generación de `build/PiLink-0.1.0-x86_64.AppImage` con su SHA-256. La versión de producto sigue siendo 0.1.0.
- **Verificación local:** el empaquetador validó las sumas de las herramientas, creó el paquete y completó el arranque smoke test (`--appimage-extract-and-run --smoke-test`); detectó eno1 en el entorno. `sha256sum -c` confirmó la suma del artefacto. `ctest --preset debug`: 4/4 grupos aprobados (core, ui, startup y loopback).
- **Límites:** no se realizó una prueba física con la Raspberry Pi ni se cambió la versión del producto.
- **Siguiente paso:** continuar las pruebas físicas pendientes de conexión y escritorio descritas en las entradas siguientes.

# Progreso · 19 de diciembre de 2026

## 19 dic · Selector USB y Ethernet al iniciar

- **Cambios:** el AppImage sin argumentos muestra las opciones USB y Ethernet antes del formulario. Si hay varios puertos Ethernet físicos no USB, permite elegir uno. Se conserva `--ethernet INTERFAZ` y se añade `--usb`. En Dispositivos → Cambiar conexión se puede volver al selector sin cerrar la aplicación cuando no hay sesión en curso.
- **Aislamiento:** la pantalla de elección solo enumera hardware local. Al cambiar, el gestor descarta la detección pendiente y limpia la lista. El formulario borra la IP y la contraseña y desmarca el inicio temporal de WayVNC. No hay cambios automáticos de perfiles, rutas o credenciales.
- **Pruebas locales:** compilación debug y Release para AppImage. CMake Tools: core, ui, startup y loopback aprobados. Se comprobaron cambios rápidos con una detección en curso, rechazo de loopback, clics en ambos modos a 860×620, cero, uno y varios puertos, borrado de secretos y escritura sin IP.
- **Prueba física:** en Arch/Hyprland, con ambos cables conectados, el selector del AppImage mostró una interfaz USB y el puerto eno1. Se reactivó fuera de PiLink el perfil manual PiLink-directo de eno1, que no tenía dirección. Las rutas predeterminadas no cambiaron. Al abrir cada modo se comprobó su sugerencia: 10.12.194.1 por USB y la IPv6 local con ámbito por Ethernet. Ping y OpenSSH vinculados a cada puerto confirmaron respuesta y la misma clave ED25519 verificada, sin autenticar.
- **Pendiente:** comprobar el escritorio con credenciales por USB y luego por Ethernet desde el selector en una misma ejecución. Si al reconectar el RJ45 no hay DHCP, puede ser necesario volver a seleccionar PiLink-directo en NetworkManager.

## 19 dic · Detección USB física confirmada en la Pi 4B

- Tras invertir el cable (USB-A en el PC, USB-C en la Pi), Arch identificó Raspberry Pi USB Gadget 2e8a:0013 con cdc_ether. Hubo dos esperas agotadas al leer el descriptor antes de la enumeración correcta. NetworkManager obtuvo 10.12.194.6/28 en enp7s0f4u1 y dio prioridad a la ruta predeterminada de la Pi sobre la de Wi-Fi. PiLink no modificó las rutas.
- El AppImage en Wayland detectó una interfaz USB y propuso 10.12.194.1. La Pi contestó 3/3 pings por esa interfaz. La primera consulta de clave no devolvió resultado; OpenSSH vinculado al USB verificó después la misma clave ED25519 conocida por Ethernet, sin enviar credenciales.
- Pendiente: autenticación y escritorio por USB, estabilidad de alimentación y prueba sin Ethernet ni Wi-Fi. Esta prueba no confirma el funcionamiento del visor por USB ni la conectividad a Internet.

## 19 dic · Diagnóstico físico de USB Gadget tras la instalación

- **Pi 4B por SSH sobre Ethernet:** `rpi-usb-gadget` 1.0.6 instalado, overlay dwc2 en modo periférico, módulo g_ether cargado y servicio ICS activo. El controlador fe980000.usb indicó `not attached`; usb0 tenía 10.12.194.1/28 pero sin enlace (carrier 0). `vcgencmd get_throttled` devolvió 0x0.
- **PC Arch:** no apareció la Pi en lsusb ni una interfaz de red USB en sysfs o NetworkManager. El módulo cdc_ether está disponible. Concuerda con las cero interfaces del AppImage en modo USB. No se estableció un enlace de datos; la IP configurada en la Pi no prueba que haya conexión.
- **Siguiente paso:** comprobar el cable de datos y el puerto USB del PC, sin cortar la alimentación de la Pi en marcha. Repetir la comprobación de enumeración, DHCP y SSH por USB. No se cambió la configuración de los equipos ni el ejecutable.

## 19 dic · Formulario de conexión sin IP local

- **Diagnóstico y corrección:** el cable tenía enlace, pero DHCP agotó la espera y el PC se quedó sin IP. El formulario desactivaba todos los campos. Ahora se puede escribir mientras llega la IP; solo se habilitan las acciones de conexión con enlace, dirección local y datos completos. Actualizar los vecinos del mismo puerto conserva la IP editada y la contraseña. Cambiar de puerto o perder el enlace físico borra la contraseña y desmarca el inicio de WayVNC.
- **Pruebas locales:** la prueba de interfaz reprodujo el bloqueo antes del arreglo y comprobó después la escritura en los tres campos, la recuperación de la IP y la pérdida de enlace. Compilación debug y 4/4 grupos aprobados. AppImage reconstruido en Release; suma SHA-256 y arranque sin pantalla verificados.
- **Prueba física:** con autorización se guardó y activó en el PC el perfil manual `PiLink-directo` en `eno1`, con IPv4 e IPv6 de enlace local, sin autoconexión ni ruta por defecto. La Pi respondió por IPv6 y la huella ED25519 coincidió con la de su consola. El AppImage en Wayland detectó el puerto y sugirió la dirección de la Pi.
- **Pendiente:** no se encontró un volcado que explique el cierre anterior. No se repitió la autenticación con el paquete corregido. Verificar la reconexión al escritorio tras reiniciar y volver a seleccionar el perfil manual.

## 19 dic · AppImage x86_64

- CMakeLists.txt y packaging/appimage/: objetivo appimage con Release aislada, lanzador, entrada de escritorio, icono PNG/SVG, módulos QML Basic, plugins Wayland/XCB y dependencias de Qt, LibSSH y LibVNCClient. Herramientas oficiales verificadas mediante SHA-256 en .deps/appimage, sin instalación de sistema. Paquete y suma en build/. Instrucciones en README.
- Verificación local: CMake Tools + Ninja, cuatro grupos de pruebas debug aprobados. Validación de escritorio, SHA-256, arranque del paquete extraído en offscreen y montaje FUSE en Arch/Hyprland con Wayland en modo USB (0 interfaces) y Ethernet (eno1 detectada, sin IP en ese momento). Se corrigió el icono de miniatura a PNG. No se inició otra sesión remota desde el AppImage.
- Límites: solo probado en el PC Arch x86_64. Pendiente validar conexión con la Pi desde el paquete y probar otras distribuciones antes de publicar.

## 19 dic · Escritorio sin HDMI por Ethernet

- El usuario confirmó imagen con HDMI. Por SSH se comprobó Raspberry Pi 4 Model B Rev 1.5, Debian 13 aarch64, labwc 0.9.8. Con ambos conectores desconectados se observó NOOP-1 activo a 1920×1080 y sin listener tras quitar HDMI.
- CMake, formulario, ConnectionManager, SSHManager, SSHTunnelManager y remote/scripts/start-wayvnc.sh: inicio temporal opcional de WayVNC limitado a loopback con comprobación de PID, reinspección y cierre por EOF o por falta de renovación. Sin cambios de arranque de la placa. Pruebas locales de casilla, rechazo de puerto ocupado y cierre del hijo en CoreTest y UiTest.
- Prueba física con el ejecutable debug: negociación RFB 3.8 con WayVNC por SSH sin HDMI y tráfico mantenido más de 30 s. No se confirmó visualmente el control sin HDMI ni el arranque en frío. La prueba física de USB sigue pendiente.

## 19 dic · Verificación por consola de la Pi

- El usuario comprobó la clave pública ED25519 en la consola de la Raspberry. Su huella SHA-256 coincide exactamente con la observada desde el PC antes y después de reactivar el perfil temporal de eno1. Confirmó sesión Wayland y presencia de wayvnc y wlr-randr.
- La salida de wlr-randr aportada por el usuario confirma HDMI-A-1 activo en un televisor LG a 1360×768 y 60,015 Hz. No es una prueba sin HDMI. El fragmento de ss muestra solo parte del encabezado, sin confirmar un listener en 5900.
- No había agente SSH ni claves predeterminadas disponibles en el PC. Se abrió PiLink para autenticación local por el usuario. Pendientes: verificar WayVNC en 127.0.0.1:5900 y validar el escritorio por el túnel. No se modificó la Pi.

## 19 dic · Prueba por cable Ethernet directo (no sustituye la aceptación USB)

- **Enlace físico:** eno1 negoció 1000 Mb/s; DHCP no obtuvo IPv4 y NetworkManager retiró las direcciones. Con autorización se activó fuera de PiLink el perfil en memoria `PiLink-prueba-local`, sin autoconexión ni ruta por defecto. El Wi-Fi conservó la ruta predeterminada. Se observó un vecino IPv6 de enlace local por ese cable.
- **SSH real:** en TCP/22 respondió OpenSSH 10.0p2 de Debian 13. OpenSSH con comprobación estricta detuvo el primer contacto por clave desconocida. Una prueba temporal del detector y SSHManager contra ese vecino obtuvo la misma huella ED25519 y rechazó el alta, sin autenticar ni guardar la clave. La prueba física se retiró antes de repetir la suite local. La identidad, el modelo y el escritorio de la placa siguen sin confirmar.
- **Cambios:** src/main.cpp, devices/, network/, connection/ y ssh/ bajo src/, panel, formulario, guía y diagnóstico QML. Opción `--ethernet INTERFAZ` exclusiva para un puerto físico, sugerencias pasivas por iproute2, IPv4 de la subred e IPv6 de enlace local con ámbito. USB por defecto sigue limitado a IPv4. Actualizados README, documentación y pruebas de núcleo, interfaz y transporte.
- **Verificación local:** compilación debug con CMake Tools y Ninja; core, ui, startup y loopback aprobados (4/4). Corregida una espera agotada de la prueba de UI al simular el cambio de modo sin retirar antes la interfaz. OpenSSH temporal en ::1 comprobó alta, clave conocida y autenticación por agente. En Wayland se comprobó visualmente que PiLink seleccionó eno1 y completó la IPv6 real con su ámbito.
- **Siguiente paso:** contrastar la huella por un medio independiente e iniciar sesión con el usuario de la Pi. Verificar la inspección y WayVNC en loopback, y repetir aparte la matriz USB. Sin DHCP se necesita que ambos extremos mantengan IP locales; si la caché está vacía, introducir la IP manualmente. Ver [preparación](HARDWARE_SETUP.md#ethernet-directo-sin-dhcp).

## Registro del 15 de diciembre

## Fase 0 — validación parcial
- Repositorio inicialmente solo con la especificación. Se inicializó Git (main), estructura, instrucciones, licencia, arquitectura y plan.
- Arch x86_64, sesión Hyprland/Wayland. Consultados pacman, pkg-config, ip, sysfs y nmcli: GCC 16.2.1, CMake 4.5.1, Ninja 1.13.2, Qt 6.12.1, LibSSH 0.12.2, libudev 262, NetworkManager 1.58.1 y OpenSSH 10.6p2.
- LibVNCClient no estaba instalado. Se extrajo libvncserver 0.9.15-1 en .deps/ (ignorado), tras comprobar SHA-256 contra los metadatos de Arch. ldd resolvió sus dependencias. Sin instalación de sistema. TigerVNC no está instalado.
- No hay interfaz de red con ancestro USB en el host. El aislamiento de desarrollo, además, oculta sysfs y netlink; no confundir esa restricción con ausencia física. Pendientes: USB real, SSH a la Pi, salida sin monitor, prueba TigerVNC, alimentación y funcionamiento offline en hardware. Próximo hito: panel con detección real.
- Referencias consultadas: [USB Gadget](https://github.com/raspberrypi/rpi-usb-gadget/blob/master/README.md), [SSH en Raspberry Pi OS](https://github.com/raspberrypi/documentation/blob/master/documentation/asciidoc/computers/remote-access/ssh.adoc) (la página web devolvió 403), [WayVNC](https://github.com/any1/wayvnc), [LibVNC](https://github.com/LibVNC/libvncserver), [LibSSH](https://api.libssh.org/stable/libssh_tutor_guided_tour.html), [Qt Quick](https://doc.qt.io/qt-6/qquickpainteditem.html), [NetworkManager](https://networkmanager.dev/docs/api/latest/gdbus-org.freedesktop.NetworkManager.IP4Config.html), [Arch](https://wiki.archlinux.org/title/Pacman) y [CMake](https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html).

- **Conexión física (15 dic)**: la Pi conectada por USB-C al PC no apareció en el host: 0 interfaces Ethernet USB, ningún dispositivo nuevo en `lsusb`, sin eventos USB/red al reconectar el cable, sin partner en el puerto Type-C y `pilink --smoke-test` con 0 interfaces. No hubo enumeración; comprobar encendido y alimentación, cable de datos, puerto USB-C de datos de la Pi y `rpi-usb-gadget status` en la Pi antes de repetir la matriz.

## Fase 1 — implementación del MVP, aceptación física pendiente

- **Archivos y funciones**: CMakeLists.txt, CMakePresets.json, src/main.cpp, qml/ y resources/icons/ (panel, guía, diagnóstico y visor). src/devices/ y src/network/ (hotplug udev, IPv4, D-Bus y ARP). src/connection/, src/ssh/, src/input/ y src/vnc/ (estados, autenticación por contraseña o agente, huella SHA-256, túnel, regiones de imagen, escalado e interacción). remote/bootstrap/inspect.sh y remote/scripts/start-wayvnc.sh (inspección y ayuda manual). tests/, README, CHANGELOG y docs/ (uso y verificación).
- **Compilación**: presets debug y release con Ninja y prefijo local de LibVNC correctos. ldd resolvió LibVNCClient local, LibSSH, libudev y Qt. CMake informó que no encontró WrapVulkanHeaders, opcional; no impidió compilar ni visualizar la ventana.
- **Pruebas ejecutadas**: ctest --preset debug, 4/4 grupos aprobados (core, ui, startup, loopback). Qt Test comprobó validación de subred, entrada, estados de inspección y navegación. La lista USB inyectada solo en pruebas no permite saltar la verificación del backend. OpenSSH temporal en loopback: rechazo de clave desconocida, alta explícita, clave conocida, bloqueo de cambio, clave válida mediante agente y rechazo del método contraseña deshabilitado. El comando de inspección identificó Arch x86_64 sin WayVNC. Se recibió una imagen por el túnel con LibVNCServer de prueba, se verificaron píxeles rojos, cambio de resolución, evento de ñ, botón, liberación de tecla y cierre. bash -n válido para los tres guiones.
- **Host real**: se ejecutó pilink --smoke-test con QT_QPA_PLATFORM=wayland en Hyprland y se revisó visualmente la captura de su ventana. El resultado fue cero interfaces USB, sin error. En aislamiento se comprobó además el aviso de falta de acceso al sistema. El primer arranque QML detectó un conflicto de propiedad de icono ya corregido; las pruebas de sockets se ejecutaron fuera del aislamiento.
- **Límites conocidos**: solo IPv4, SSH/22, WayVNC ya preparado en 127.0.0.1:5900 con autenticación delegada al túnel en equipos de confianza, una sesión, reintento manual. Sin instalación automática, traducción al inglés ni funciones de administración posteriores. No hay datos medidos de FPS, consumo ni latencia. El helper de arranque de WayVNC solo se comprobó sintácticamente.
- **Siguiente objetivo**: ejecutar la [matriz física](TESTING.md) con una Pi 4B preparada, verificar SSH por contraseña válida e incorrecta en un servidor que admita ese método, WayVNC con labwc sin HDMI, teclado español real, desconexión, alimentación y uso sin Internet. Sin esa evidencia no se da por aceptado el MVP.
