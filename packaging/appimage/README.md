# AppImage local · Arch x86_64

En VS Code con el proyecto configurado, selecciona el objetivo **appimage** de CMake Tools. Este genera una compilación Release aislada sin RPATH del proyecto. No instala paquetes ni realiza descargas. Requiere las dependencias del [README](../../README.md), Ninja, Bash, librsvg (`rsvg-convert`), coreutils, ldd y las herramientas siguientes en `.deps/appimage/`:

- [appimagetool-x86_64.AppImage](https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage), ejecutable. Recurso de GitHub 715388534.
- [runtime-x86_64](https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-x86_64). Recurso de GitHub 657374641.

Las publicaciones continuous pueden cambiar. [package.sh](package.sh) verifica ambas sumas SHA-256 antes de empaquetar. Si difieren, revisa la procedencia y los nuevos artefactos antes de actualizar los valores. El empaquetador usa el runtime local y comprueba el arranque sin FUSE antes de publicar el AppImage y su suma en `build/`.

El paquete incluye los módulos QML de la interfaz Basic, plugins de Qt, bibliotecas y avisos disponibles en el sistema de compilación. El cargador, glibc, libudev y los controladores gráficos son del host. Para sugerir vecinos por Ethernet directo también se usa `/usr/bin/ip` del host. No se incluyen credenciales, perfiles de red ni archivos de diagnóstico. Antes de redistribuir, revisa las licencias, fuentes correspondientes y compatibilidad de la distribución de destino.
