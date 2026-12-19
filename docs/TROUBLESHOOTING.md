# Diagnóstico

| Síntoma | Comprobación |
|---|---|
| CMake no encuentra VNC | En Arch lo proporciona libvncserver; usa 0.9.15 o posterior. Si está extraído, configura el prefijo local como indica el README. No muevas la biblioteca sin volver a configurar y compilar. |
| No se puede consultar la red | Comprueba que PiLink se ejecute como usuario de escritorio con acceso a /sys/class/net y netlink. Una sesión aislada puede ocultar ambos. |
| Cero interfaces | Compara `ip -br link` antes y después de conectar. Comprueba puerto de datos, cable, alimentación y estado de rpi-usb-gadget en la Pi. No todas las interfaces USB son Raspberry Pi. |
| Sin IP o sin sugerencia | Espera DHCP, consulta `nmcli device show INTERFAZ`, `ip neigh show dev INTERFAZ` y las concesiones del host. Introduce la IP remota de esa subred. Si el enlace no usa IPv4 no será compatible. |
| SSH no responde | Comprueba SSH en Imager o en la consola de la Pi. Usa `ssh -v usuario@IP` en el enlace correcto; no publiques la salida sin revisar identificadores y rutas. PiLink no interpreta alias de ssh_config. |
| Huella cambiada | No borres la entrada sin investigar. Revisa `ssh-keygen -F IP`, confirma la clave por un medio independiente y corrige known_hosts solo si el cambio es legítimo. |
| Clave rechazada | Comprueba `ssh-add -l`, SSH_AUTH_SOCK y el usuario. Revisa que la clave pública esté autorizada en la Pi. |
| SSH funciona pero no el visor | Consulta la [preparación](HARDWARE_SETUP.md). Comprueba Wayland, salida habilitada, wlr-randr, WayVNC solo en 127.0.0.1:5900 y AllowTcpForwarding. Autenticación RFB adicional no compatible aún. |
| Se corta la conexión | Comprueba enlace, alimentación y sesión gráfica. PiLink no puede distinguir todos los fallos eléctricos de una pérdida de red. Conecta de nuevo manualmente cuando se estabilice el enlace. |
