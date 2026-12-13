#!/bin/sh
# SPDX-License-Identifier: MIT
# Smoke test for QMP, the machine protocol. QMP runs on QEMU's monitor I/O thread, unlike the
# human monitor (HMP), which every other smoke test uses on the main thread. Each check is
# independent: all of them run and every failure is reported at the end.
#  1. HMP over a live stdin pipe        (baseline: main thread)
#  2. QMP over stdio, live pipe         (greeting, qmp_capabilities, query-status, quit)
#  3. QMP over a unix socket           (python3, or pwsh on Windows)
#  4. QMP over TCP on 127.0.0.1        (tells a unix-socket problem from a socket problem)
# Usage: ./scripts/smoke_test_qmp.sh "sh /path/to/qemu-system-x86_64.com"

set -eu

QEMU="${1:-${QEMU_SYSTEM:-}}"
if [ -z "$QEMU" ]; then
    echo "usage: $0 <qemu-system-x86_64 command>" >&2
    exit 2
fi

. "$(dirname "$0")/lib/smoke_common.sh"

TMP="$(mktemp -d)"
cleanup() { rm -rf "$TMP"; }
trap cleanup EXIT
cd "$TMP"

TIMEOUT="${SMOKE_TIMEOUT:-40}"
BASE="-S -M none -display none -serial none -parallel none -net none -m 16"
failures=""
note_fail() {
    echo "FAIL - $1" >&2
    [ -f "${2:-}" ] && { echo "--- ${2} ---" >&2; cat "$2" >&2; echo "---" >&2; }
    failures="${failures}
  $1"
}

# wait_exit <pid>: wait up to $TIMEOUT seconds for the emulator to exit on its own
wait_exit() {
    n=0
    while [ $n -lt "$TIMEOUT" ] && kill -0 "$1" 2>/dev/null; do
        sleep 1
        n=$((n + 1))
    done
    if kill -0 "$1" 2>/dev/null; then
        stop_pid "$1"
        return 1
    fi
    wait "$1" 2>/dev/null || true
}

# 1. HMP baseline: commands arrive on a pipe that stays open between them
: > hmp.txt
{ sleep 3; echo "info status"; sleep 2; echo "quit"; sleep 1; } \
    | $QEMU $BASE -monitor stdio > hmp.txt 2>&1 &
wait_exit $! || note_fail "HMP over a live stdin pipe did not finish (the baseline)" hmp.txt
if grep -a -q "VM status" hmp.txt; then
    pass "HMP over a live stdin pipe answers"
else
    note_fail "HMP over a live stdin pipe gave no 'info status' reply" hmp.txt
fi

# 2. QMP over stdio
: > qmp.txt
{ sleep 3
  echo '{"execute":"qmp_capabilities"}'; sleep 2
  echo '{"execute":"query-status"}'; sleep 2
  echo '{"execute":"quit"}'; sleep 1; } \
    | $QEMU $BASE -qmp stdio > qmp.txt 2>&1 &
wait_exit $! || note_fail "QMP over stdio: the emulator did not exit after the quit command" qmp.txt
grep -a -q '"QMP"' qmp.txt || note_fail "QMP over stdio: no greeting" qmp.txt
grep -a -q '"return": *{}' qmp.txt || note_fail "QMP over stdio: no reply to qmp_capabilities" qmp.txt
grep -a -q '"status": *"prelaunch"' qmp.txt || note_fail "QMP over stdio: no reply to query-status" qmp.txt
if grep -a -q '"QMP"' qmp.txt && grep -a -q '"status": *"prelaunch"' qmp.txt; then
    pass "QMP over stdio answers"
fi

# 3. QMP over a unix socket
# The client: Python on Linux and macOS; on Windows Python has no AF_UNIX, so PowerShell (.NET).
# Its argument is unix:<path> or tcp:<host>:<port>.
CLIENT=""
if [ "$host" = windows ]; then
    for cand in pwsh powershell; do
        command -v "$cand" >/dev/null 2>&1 && CLIENT=$cand && break
    done
else
    for cand in python3 python; do
        command -v "$cand" >/dev/null 2>&1 && "$cand" -c 'import socket; socket.AF_UNIX' 2>/dev/null && CLIENT=$cand && break
    done
fi

cat > client.py <<'PYEOF'
import json, socket, sys, time
kind, _, rest = sys.argv[1].partition(":")
deadline = time.time() + 30
while True:
    if kind == "unix":
        s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM); addr = rest
    else:
        host, _, port = rest.rpartition(":")
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM); addr = (host, int(port))
    try:
        s.connect(addr)
        break
    except OSError as e:
        s.close()
        if time.time() > deadline:
            print("connect failed:", e); sys.exit(2)
        time.sleep(0.5)
print("connected", flush=True)
s.settimeout(15)
f = s.makefile("rw", newline="\n")
def read():
    try:
        line = f.readline()
    except OSError as e:
        print("read failed:", e); sys.exit(3)
    if not line:
        print("connection closed"); sys.exit(4)
    print("<-", line.strip(), flush=True)
    return json.loads(line)
def cmd(name):
    print("->", name, flush=True)
    f.write(json.dumps({"execute": name}) + "\n"); f.flush()
    while True:
        r = read()
        if "return" in r or "error" in r:
            return r
read()  # greeting
assert "return" in cmd("qmp_capabilities")
r = cmd("query-status")
assert r["return"]["status"] == "prelaunch", r
# QEMU exits on quit, so the connection may close or reset before the reply is read
print("-> quit", flush=True)
try:
    f.write(json.dumps({"execute": "quit"}) + "\n"); f.flush()
    while True:
        line = f.readline()
        if not line:
            break
        print("<-", line.strip(), flush=True)
except OSError as e:
    print("(connection ended after quit:", e, ")", flush=True)
print("client ok")
PYEOF

cat > client.ps1 <<'PSEOF'
param([string]$Target)
$ErrorActionPreference = 'Stop'
# Write-Host, not Write-Output: output inside a function would be swallowed by "$null = ..."
$kind, $rest = $Target.Split(':', 2)
$deadline = (Get-Date).AddSeconds(30)
while ($true) {
    try {
        if ($kind -eq 'unix') {
            $sock = [System.Net.Sockets.Socket]::new([System.Net.Sockets.AddressFamily]::Unix, [System.Net.Sockets.SocketType]::Stream, [System.Net.Sockets.ProtocolType]::Unspecified)
            $sock.Connect([System.Net.Sockets.UnixDomainSocketEndPoint]::new($rest))
        } else {
            $h, $p = $rest.Split(':')
            $sock = [System.Net.Sockets.Socket]::new([System.Net.Sockets.AddressFamily]::InterNetwork, [System.Net.Sockets.SocketType]::Stream, [System.Net.Sockets.ProtocolType]::Tcp)
            $sock.Connect([System.Net.IPAddress]::Parse($h), [int]$p)
        }
        break
    } catch {
        if ($sock) { $sock.Dispose() }
        if ((Get-Date) -gt $deadline) { Write-Host "connect failed: $_"; exit 2 }
        Start-Sleep -Milliseconds 500
    }
}
Write-Host "connected"
$stream = [System.Net.Sockets.NetworkStream]::new($sock)
$stream.ReadTimeout = 15000
$utf8 = [System.Text.UTF8Encoding]::new($false)
$reader = [System.IO.StreamReader]::new($stream, $utf8)
$writer = [System.IO.StreamWriter]::new($stream, $utf8)
$writer.NewLine = "`n"; $writer.AutoFlush = $true
function Read-Msg {
    try { $line = $reader.ReadLine() } catch { Write-Host "read failed: $_"; exit 3 }
    if ($null -eq $line) { Write-Host "connection closed"; exit 4 }
    Write-Host "<- $line"
    return ($line | ConvertFrom-Json)
}
function Invoke-Qmp([string]$name) {
    Write-Host "-> $name"
    $writer.WriteLine("{`"execute`":`"$name`"}")
    while ($true) {
        $r = Read-Msg
        if ($r.PSObject.Properties.Name -contains 'return' -or $r.PSObject.Properties.Name -contains 'error') { return $r }
    }
}
$null = Read-Msg
$r = Invoke-Qmp 'qmp_capabilities'
if (-not ($r.PSObject.Properties.Name -contains 'return')) { Write-Host "qmp_capabilities failed"; exit 5 }
$r = Invoke-Qmp 'query-status'
if ($r.return.status -ne 'prelaunch') { Write-Host "unexpected status"; exit 6 }
# QEMU exits on quit, so the connection may close or reset before the reply is read
Write-Host "-> quit"
try {
    $writer.WriteLine('{"execute":"quit"}')
    while ($null -ne ($line = $reader.ReadLine())) { Write-Host "<- $line" }
} catch { Write-Host "(connection ended after quit: $_)" }
Write-Host "client ok"
PSEOF

# qmp_socket_check <name> <-qmp argument> <client target>
qmp_socket_check() {
    name=$1; qmparg=$2; target=$3
    if [ -z "$CLIENT" ]; then
        echo "skip - $name (no client: python3 or pwsh)"
        return
    fi
    : > sock.txt
    $QEMU $BASE -qmp "$qmparg" > sock.txt 2>&1 &
    pid=$!
    rc=0
    if [ "$host" = windows ]; then
        "$CLIENT" -NoProfile -File client.ps1 "$target" > client.txt 2>&1 || rc=$?
    else
        "$CLIENT" client.py "$target" > client.txt 2>&1 || rc=$?
    fi
    alive=exited
    kill -0 $pid 2>/dev/null && alive=running
    if [ "$rc" = 0 ]; then
        pass "$name answers"
    else
        { echo "== qemu output (the emulator is $alive)"; cat sock.txt; echo "== client"; cat client.txt; } > both.txt
        note_fail "$name: the client got no answer (exit $rc, emulator $alive)" both.txt
    fi
    wait_exit $pid || stop_pid $pid
}

if [ "$host" = windows ]; then SOCK="$(cygpath -m "$TMP")/qmp.sock"; else SOCK="$TMP/qmp.sock"; fi
qmp_socket_check "QMP over a unix socket" "unix:${SOCK},server=on,wait=off" "unix:${SOCK}"
PORT=$((20000 + $$ % 20000))
qmp_socket_check "QMP over TCP" "tcp:127.0.0.1:${PORT},server=on,wait=off" "tcp:127.0.0.1:${PORT}"

if [ -n "$failures" ]; then
    echo "QMP smoke tests FAILED:${failures}" >&2
    exit 1
fi
echo "All QMP smoke tests passed"
