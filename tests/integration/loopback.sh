#!/usr/bin/env bash
# Non-root OpenSSH confined to loopback, temporary keys and agent.
set -euo pipefail
[[ $(id -u) != 0 ]] || exit 77
for exe in ssh-agent sshd ssh-keygen ssh-add python3; do
    command -v "$exe" >/dev/null || exit 77
done
dir=$(mktemp -d)
cleanup() {
    if [[ -n ${server:-} ]]; then kill "$server" 2>/dev/null || :; wait "$server" || :; fi
    if [[ -n ${agent:-} ]]; then ssh-agent -k >/dev/null; fi
    rm -rf -- "$dir"
}
trap cleanup EXIT
for key in host user other; do
    ssh-keygen -q -t ed25519 -N '' -f "$dir/$key"
done
unset SSH_AUTH_SOCK SSH_AGENT_PID
agent_env=$(ssh-agent -s -a "$dir/agent")
eval "$agent_env" >/dev/null
agent=yes
ssh-add "$dir/user"
free_port() { python3 -c 'import socket; s=socket.socket(); s.bind(("127.0.0.1",0)); print(s.getsockname()[1])'; }
port=$(free_port)
cat > "$dir/config" <<CONFIG
Port $port
ListenAddress 127.0.0.1
ListenAddress ::1
HostKey $dir/host
PidFile $dir/sshd.pid
AuthorizedKeysFile $dir/user.pub
StrictModes no
PasswordAuthentication no
KbdInteractiveAuthentication no
UsePAM no
AllowUsers $(id -un)
AllowTcpForwarding local
PermitOpen 127.0.0.1:*
CONFIG
"$(command -v sshd)" -D -e -f "$dir/config" &
server=$!
for i in {1..60}; do
    [[ -s $dir/sshd.pid ]] && break
    sleep .05
done
[[ -s $dir/sshd.pid ]]
echo "[127.0.0.1]:$port $(cat "$dir/other.pub")" > "$dir/changed"
export PILINK_VNC_PORT="$(free_port)"
export PILINK_TEST_DIR="$dir" PILINK_TEST_PORT="$port" PILINK_TEST_USER="$(id -un)"
"$1"
