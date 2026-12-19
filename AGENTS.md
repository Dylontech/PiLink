# PiLink · instrucciones de desarrollo

- Leer docs/PROGRESS.md, docs/ROADMAP.md y docs/SECURITY.md. La especificación de producto está en PiLink_Prompt_Copilot.txt; este archivo concentra las instrucciones operativas.
- Avanzar por tareas verificables. C++20, Qt Quick 6, CMake + Ninja; QML solo para presentación. Separar UI, descubrimiento, transporte y renderizado. Usar RAII y mantener E/S bloqueante fuera del hilo gráfico.
- No simular dispositivos, estados ni métricas en producción. No sondear otras redes, guardar contraseñas, omitir la verificación SSH ni publicar VNC. Solicitar autorización antes de instalar paquetes, modificar configuración privilegiada o borrar datos. Preservar cambios ajenos.
- Compilar tras cada hito y ejecutar las pruebas del README. Documentar en docs/PROGRESS.md cambios, pruebas reales, limitaciones y siguiente paso. Distinguir las pruebas locales de las físicas. No implementar el agente ni funciones de fases posteriores para desbloquear el MVP.
