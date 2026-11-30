#!/bin/sh
# SPDX-License-Identifier: MIT
# Smoke test for unix domain sockets in qemu-system-x86_64, against upstream gvproxy
# (https://github.com/containers/gvisor-tap-vsock): -netdev stream connects to gvproxy's QEMU
# socket, a -netdev stream server listens, and -vnc listens on a unix socket.
# On Windows the sockets are AF_UNIX files under a native path (C:/...).
# Usage: ./scripts/smoke_test_gvproxy.sh "sh /path/to/qemu-system-x86_64.com"
# GVPROXY names a gvproxy executable; without it the pinned release is downloaded.

set -eu

QEMU="${1:-${QEMU_SYSTEM:-}}"
if [ -z "$QEMU" ]; then
    echo "usage: $0 <qemu-system-x86_64 command>" >&2
    exit 2
fi

. "$(dirname "$0")/lib/smoke_common.sh"

# Release of gvproxy to test against; assets and SHA-256 per host
GVPROXY_VERSION="v0.9.1"
GVPROXY_URL="https://github.com/containers/gvisor-tap-vsock/releases/download/${GVPROXY_VERSION}"

TMP="$(mktemp -d)"
gvpid=""
cleanup() {
    [ -z "$gvpid" ] || stop_pid "$gvpid"
    rm -rf "$TMP"
}
trap cleanup EXIT
cd "$TMP"

TIMEOUT="${SMOKE_TIMEOUT:-60}"

fetch_gvproxy() {
    case "$host:$(uname -m)" in
    linux:x86_64) asset=gvproxy-linux-amd64; sha=57130c0ca7f7d26e6980a8065afb097b7081bda81f866c87357b3eb614b8b4e3 ;;
    linux:aarch64|linux:arm64) asset=gvproxy-linux-arm64; sha=f5aa87a85f24d644b9533db705d874409d4ac4729e3d28e9f3c17928ab816300 ;;
    macos:*) asset=gvproxy-darwin; sha=25d14c07b1aa04a99ceca014be7fb723be045a8884320b59e5b14dbe58e1eff3 ;;
    windows:*) asset=gvproxy-windows.exe; sha=67d39fd25bb883814c4d0e6d914d717e3795719a08818c516391f032a2d171dc ;;
    *) fail "no gvproxy release for $host $(uname -m)" ;;
    esac
    curl -sSLf --retry 3 -o "$asset" "${GVPROXY_URL}/${asset}" || fail "download gvproxy ${GVPROXY_VERSION}"
    if command -v sha256sum >/dev/null 2>&1; then
        got=$(sha256sum "$asset" | cut -d' ' -f1)
    else
        got=$(shasum -a 256 "$asset" | cut -d' ' -f1)
    fi
    [ "$got" = "$sha" ] || fail "gvproxy ${GVPROXY_VERSION} ${asset} does not match its pinned SHA-256"
    chmod +x "$asset"
    GVPROXY="$TMP/$asset"
}

if [ -z "${GVPROXY:-}" ]; then
    fetch_gvproxy
fi

# The directory for the sockets as the executables see it, and as a unix:// URL path
# (gvproxy wants unix:///c:/dir on Windows)
if [ "$host" = windows ]; then
    SOCKDIR="$(cygpath -m "$TMP")"
    URLDIR="/${SOCKDIR}"
else
    SOCKDIR="$TMP"
    URLDIR="$TMP"
fi
# sun_path holds 108 bytes
[ "${#SOCKDIR}" -le 90 ] || fail "socket directory ${SOCKDIR} is too long for a unix socket"

MACHINE_ARGS="-machine pc -accel tcg"

# monitor_cmds <monitor commands> <qemu args...>: run the commands in a paused emulator's monitor
# after a delay (a netdev connects at start up), output to out.txt
monitor_cmds() {
    cmds=$1; shift
    : > out.txt
    { sleep 3; printf '%s\nquit\n' "$cmds"; } \
        | $QEMU -S -display none -serial none -parallel none -monitor stdio -m 64 $MACHINE_ARGS "$@" \
        > out.txt 2>&1 &
    pid=$!
    n=0
    while [ $n -lt "$TIMEOUT" ] && kill -0 $pid 2>/dev/null; do
        sleep 1
        n=$((n + 1))
    done
    if kill -0 $pid 2>/dev/null; then
        stop_pid $pid
        return 1
    fi
    wait $pid 2>/dev/null || true
}

# QEMU connects to gvproxy's QEMU socket
MSYS2_ARG_CONV_EXCL='*' "$GVPROXY" -debug \
    -listen "unix://${URLDIR}/control.sock" \
    -listen-qemu "unix://${URLDIR}/qemu.sock" > gvproxy.log 2>&1 &
gvpid=$!
n=0
until grep -a -q 'waiting for clients' gvproxy.log 2>/dev/null; do
    kill -0 $gvpid 2>/dev/null || { cat gvproxy.log >&2; fail "gvproxy exited at start"; }
    [ $n -lt 20 ] || { cat gvproxy.log >&2; fail "gvproxy did not listen on its unix sockets"; }
    sleep 1
    n=$((n + 1))
done
pass "gvproxy ${GVPROXY_VERSION} listens on unix sockets"

monitor_cmds "info network" \
    -netdev "stream,id=n0,server=off,addr.type=unix,addr.path=${SOCKDIR}/qemu.sock" \
    -device "virtio-net-pci,netdev=n0" \
    || fail "-netdev stream unix client (monitor did not finish)"
grep -a -q 'type=stream' out.txt || fail "-netdev stream unix client is listed"
grep -a -q 'qemu.sock' out.txt || fail "-netdev stream unix client reports its socket"
grep -a -q 'new connection' gvproxy.log \
    || { cat gvproxy.log >&2; fail "gvproxy accepted the QEMU connection"; }
pass "-netdev stream connects to gvproxy over a unix socket"

# QEMU listens
monitor_cmds "info network" \
    -netdev "stream,id=n0,server=on,addr.type=unix,addr.path=${SOCKDIR}/listen.sock" \
    -device "virtio-net-pci,netdev=n0" \
    || fail "-netdev stream unix server (monitor did not finish)"
grep -a -q 'listening' out.txt || fail "-netdev stream unix server listens"
pass "-netdev stream listens on a unix socket"

# VNC
monitor_cmds "info vnc" -vnc "unix:${SOCKDIR}/vnc.sock" \
    || fail "-vnc unix (monitor did not finish)"
grep -a -q 'vnc.sock' out.txt || fail "-vnc unix reports its socket"
pass "-vnc listens on a unix socket"

echo "All gvproxy smoke tests passed"
