#!/usr/bin/env bash
# Foreground by default. In --session mode fd 3 is the SSH lifetime channel.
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
        if [[ ${1:-} != --session ]]; then
            echo "Salida activa en $WAYLAND_DISPLAY. Solo loopback; Ctrl+C para terminar." >&2
            exec wayvnc --config=/dev/null 127.0.0.1 5900
        fi
        wayvnc --config=/dev/null 127.0.0.1 5900 3<&- </dev/null >/dev/null 2>&1 &
        server=$!
        cleanup() {
            kill "$server" 2>/dev/null || :
            wait "$server" 2>/dev/null || :
        }
        trap cleanup EXIT
        trap 'exit 1' HUP INT TERM
        for ((attempt=0; attempt<50; attempt++)); do
            kill -0 "$server" 2>/dev/null || exit 1
            listeners=$(ss -H -ltnp 'sport = :5900')
            if [[ -n $listeners ]]; then
                # A concurrent listener must not be mistaken for our instance.
                [[ $listeners != *$'\n'* && $listeners == *"pid=$server,"* ]] || exit 1
                read -r state recv send address rest <<<"$listeners"
                [[ $address == 127.0.0.1:5900 ]] || exit 1
                echo ready
                # EOF closes the session normally; the timeout also covers cable loss.
                while IFS= read -r -t 30 -u 3 && kill -0 "$server" 2>/dev/null; do :; done
                exit 0
            fi
            sleep .1
        done
        exit 1
    fi
done
echo "No se encontró una salida Wayland activa. Revisa la sesión gráfica y wlr-randr." >&2
exit 1
