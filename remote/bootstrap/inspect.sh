#!/usr/bin/env bash
# Solo lectura. No confiar en el entorno gráfico heredado de una shell SSH.
set -u
export LC_ALL=C
printf 'arch=%s\n' "$(uname -m)"
if [[ -r /etc/os-release ]]; then
    awk -F= '/^PRETTY_NAME=/{gsub(/"/,""); print "os=" $2; exit}' /etc/os-release
fi
if [[ -r /proc/device-tree/model ]]; then
    printf 'model=%s\n' "$(tr -d '\0\n' </proc/device-tree/model)"
fi
finish() { printf 'status=%s\n' "$1"; exit 0; }
(( UID != 0 )) || finish root
command -v wayvnc >/dev/null || finish no-wayvnc
command -v wlr-randr >/dev/null || finish no-wlr-randr
command -v ss >/dev/null || finish no-ss
export XDG_RUNTIME_DIR=/run/user/$UID
[[ -d $XDG_RUNTIME_DIR && -O $XDG_RUNTIME_DIR ]] || finish no-session
session=false
output=false
for socket in "$XDG_RUNTIME_DIR"/*; do
    [[ -S $socket && -O $socket && ${socket##*/} == wayland-* ]] || continue
    session=true
    if info=$(WAYLAND_DISPLAY="${socket##*/}" timeout 2 wlr-randr 2>/dev/null) &&
       grep -Eq '^[[:space:]]*Enabled:[[:space:]]+yes' <<<"$info"; then
        output=true
        break
    fi
done
$session || finish no-session
$output || finish no-output
listeners=$(ss -H -ltn 'sport = :5900') || finish no-ss
found=false
while read -r state recv send local_addr rest; do
    case $local_addr in
        127.0.0.1:5900) found=true ;;
        '[::1]:5900'|'') ;;
        *) finish public ;;
    esac
done <<<"$listeners"
$found || finish no-listener
finish ready
