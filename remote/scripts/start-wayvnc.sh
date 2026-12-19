#!/usr/bin/env bash
# Manual, foreground only. Run in a trusted single-user graphical session.
set -euo pipefail
export LC_ALL=C
(( UID != 0 )) || { echo "Usa el usuario del escritorio, no root." >&2; exit 1; }
for tool in wayvnc wlr-randr ss timeout; do
    command -v "$tool" >/dev/null || { echo "Falta $tool." >&2; exit 1; }
done
export XDG_RUNTIME_DIR=/run/user/$UID
[[ -d $XDG_RUNTIME_DIR && -O $XDG_RUNTIME_DIR ]] || { echo "No hay sesión de usuario." >&2; exit 1; }
listeners=$(ss -H -ltn 'sport = :5900')
[[ -z $listeners ]] || { echo "Puerto 5900 ocupado; revisa ss -ltn. No se cambió el servidor existente." >&2; exit 1; }
for socket in "$XDG_RUNTIME_DIR"/wayland-*; do
    [[ -S $socket && -O $socket ]] || continue
    export WAYLAND_DISPLAY=${socket##*/}
    if info=$(timeout 2 wlr-randr 2>/dev/null) && grep -Eq '^[[:space:]]*Enabled:[[:space:]]+yes' <<<"$info"; then
        echo "Salida activa en $WAYLAND_DISPLAY. Solo loopback; Ctrl+C para terminar." >&2
        exec wayvnc --config=/dev/null 127.0.0.1 5900
    fi
done
echo "No se encontró una salida Wayland activa. Revisa la sesión gráfica y wlr-randr." >&2
exit 1
