# Diagnóstico

| Síntoma | Comprobación |
|---|---|
| CMake no encuentra VNC | En Arch lo proporciona libvncserver; usa 0.9.15 o posterior. Si está extraído, configura el prefijo local como indica el README. No muevas la biblioteca sin volver a configurar y compilar. |
| No se puede consultar la red | Comprueba que PiLink se ejecute como usuario de escritorio con acceso a /sys/class/net y netlink. Una sesión aislada puede ocultar ambos. |
| Cero interfaces | Compara `ip -br link` antes y después de conectar. Comprueba puerto de datos, cable, alimentación y estado de rpi-usb-gadget en la Pi. No todas las interfaces USB son Raspberry Pi. |
| La Pi tiene IP en usb0, pero no aparece en el PC | En la Pi consulta `cat /sys/class/udc/*/state` y en el PC `lsusb`. Si indica `not attached` y la Pi no aparece, aún no hay conexión USB de datos. Con un cable A a C, el extremo **USB-A va al PC y el USB-C a la Pi 4B**, no al revés. Apaga la Pi antes de retirar su alimentación. Si persiste, prueba un cable que transfiera archivos y otro puerto del PC. |
| Sin IP o sin sugerencia | Consulta `nmcli device show INTERFAZ` e `ip neigh show dev INTERFAZ`. Si la Pi no publica raspberrypi.local y no responde al eco IPv6, comprueba su IP en la consola de la placa. El Gadget `2e8a:0013` y [Ethernet directo](HARDWARE_SETUP.md#ethernet-directo-sin-dhcp) admiten IPv6 local sin DHCP; otros adaptadores USB necesitan IPv4. |
| El PC detecta el Gadget, pero hay errores de transmisión | Comprueba si aumentan los errores TX con `ip -s link show dev INTERFAZ`. El contador es acumulativo. Si DHCP falla y el kernel registra `NETDEV WATCHDOG` en cdc_ether, comprueba alimentación, cable de datos y puerto. No retires el USB en marcha si también alimenta la placa. Escribir una IP no repara el enlace. |
| Después de reiniciar, Ethernet directo sigue esperando IP | Si ya guardaste el perfil manual `PiLink-directo` para ese cable, selecciónalo en NetworkManager o usa `nmcli connection up id PiLink-directo ifname eno1` con el puerto correspondiente. Puedes rellenar los campos mientras llega la IP. Para escribir la contraseña, desmarca **Usar clave de ssh-agent**. |
| SSH no responde | Comprueba SSH en Imager o en la consola de la Pi. Usa `ssh -v usuario@IP` en el enlace correcto; no publiques la salida sin revisar identificadores y rutas. PiLink no interpreta alias de ssh_config. |
| Huella cambiada | No borres la entrada sin investigar. Revisa `ssh-keygen -F IP`, confirma la clave por un medio independiente y corrige known_hosts solo si el cambio es legítimo. |
| Clave rechazada | Comprueba `ssh-add -l`, SSH_AUTH_SOCK y el usuario. Revisa que la clave pública esté autorizada en la Pi. |
| SSH funciona pero no el visor | Consulta la [preparación](HARDWARE_SETUP.md). Comprueba Wayland, salida habilitada, wlr-randr, WayVNC solo en 127.0.0.1:5900 y AllowTcpForwarding. Autenticación RFB adicional no compatible aún. |
| Se corta la conexión | Comprueba enlace, alimentación y sesión gráfica. PiLink no puede distinguir todos los fallos eléctricos de una pérdida de red. Conecta de nuevo manualmente cuando se estabilice el enlace. |
