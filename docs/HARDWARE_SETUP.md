# Preparar una Raspberry Pi 4B con Raspberry Pi OS Trixie

## 1. Acceso inicial

- En Raspberry Pi Imager selecciona la placa correcta y Raspberry Pi OS de 64 bits **con escritorio**, no Lite. Configura un usuario normal, su método de autenticación y activa SSH en la personalización de acceso remoto. La grabación borra la tarjeta: revisa el destino antes de confirmar. PiLink no escribe en la microSD.
- Activa USB Gadget en la imagen si la herramienta lo ofrece. Si la imagen no lo trae activo necesitarás **una vez** una consola o una red autorizada para prepararla. SSH y USB desactivados no se pueden habilitar desde un host sin acceso.
- Comprueba `rpi-usb-gadget status` y `apt-cache policy rpi-usb-gadget`. Si tu versión ofrece el paquete y autorizas su instalación, en la **Pi** usa `sudo apt update`, `sudo apt install rpi-usb-gadget`, `sudo rpi-usb-gadget on` y reinicia cuando sea seguro. Si falta el paquete consulta la [guía oficial](https://github.com/raspberrypi/rpi-usb-gadget). No se descargan binarios desde PiLink. Sin repositorios disponibles prepara los paquetes antes de desconectar Internet.
- Utiliza el puerto USB-C de datos de la **Pi 4B** y un cable de datos, no uno de carga. El host puede no suministrar la corriente necesaria (la fuente recomendada para 4B es 5 V/3 A). Emplea una solución de alimentación compatible que mantenga los datos sin realimentar puertos. No conectes dos fuentes en paralelo. Revisa los requisitos propios de otros modelos.

## 2. Red y confianza

En Arch consulta `ip -br address` y `nmcli device`. Debe aparecer una interfaz Ethernet USB. En modo compartido oficial la Pi suele ser 10.12.194.1/28 y el host recibe otra IP; si el host proporciona DHCP, revisa la concesión o los vecinos de esa interfaz (`ip neigh show dev INTERFAZ`). No confundir el gateway del host con la Pi. No cambies la ruta predeterminada para usar PiLink.

Obtén la huella del servidor mediante una consola de confianza de la Pi, por ejemplo `ssh-keygen -lf /etc/ssh/ssh_host_ed25519_key.pub -E sha256`. Si negocia otro algoritmo, comprueba la clave pública correspondiente. Para diagnóstico usa `ssh usuario@IP_DE_LA_PI`. La autenticación con clave de PiLink requiere que `ssh-add -l` muestre la identidad autorizada. El servidor debe permitir reenvío TCP local hacia 127.0.0.1:5900.

## 3. Escritorio sin HDMI

1. En la Pi configura el inicio de una sesión gráfica Wayland del usuario (labwc). Si decides habilitar inicio gráfico automático en `sudo raspi-config`, ten en cuenta el acceso físico que concede. En las opciones de pantalla, configura la resolución VNC/headless si la versión la ofrece. Empieza con 1280×720. Reinicia cuando corresponda y prueba sin HDMI. No hay un nombre de salida universal.
2. En la sesión gráfica verifica `wlr-randr`: debe existir una salida con `Enabled: yes`. Si falta, corrige primero la configuración headless del compositor o la distribución. WayVNC no crea un escritorio. En Lite prepara una imagen Desktop o instala un escritorio compatible de manera independiente.
3. Comprueba `command -v wayvnc wlr-randr ss timeout`. Si faltan y autorizas la instalación, los paquetes habituales son `wayvnc wlr-randr iproute2 coreutils`. Revisa `ss -ltn 'sport = :5900'`. **No uses un servidor publicado en todas las interfaces.** PiLink no reconfigura ni detiene servicios ajenos.
4. Para una Pi de **usuario único de confianza**, si el puerto está libre, desde la raíz del proyecto en Arch ejecuta:

   ```bash
   ssh -t usuario@IP_DE_LA_PI "bash -s <<'PILINK_SCRIPT'
   $(cat remote/scripts/start-wayvnc.sh)
   PILINK_SCRIPT"
   ```

   El script [start-wayvnc.sh](../remote/scripts/start-wayvnc.sh) busca un socket del usuario con salida activa. Inicia un WayVNC temporal en primer plano con configuración vacía y dirección 127.0.0.1. Mantén esa sesión abierta. No lo uses en un sistema multiusuario: otros procesos de la Pi pueden acceder al loopback. No desactives la autenticación de un servidor existente. Para terminar, interrumpe el comando y verifica que el puerto se cerró. No se instala ninguna unidad systemd.
5. En otra terminal puedes verificar `ssh usuario@IP_DE_LA_PI 'bash -s' < remote/bootstrap/inspect.sh`. Busca `status=ready`. Esto comprueba requisitos, no demuestra que el protocolo VNC funcione. Abre **Probar SSH** y después **Abrir escritorio** en PiLink.
6. Opcional para aislar fallos: con TigerVNC instalado, abre `ssh -N -o ExitOnForwardFailure=yes -L 127.0.0.1:15900:127.0.0.1:5900 usuario@IP_DE_LA_PI` y después `vncviewer 127.0.0.1::15900`. Cierra el túnel al terminar. PiLink no necesita ese puerto ni TigerVNC.

Toda esta secuencia física, incluido el arranque temporal de WayVNC, está pendiente de verificación en la placa objetivo.
