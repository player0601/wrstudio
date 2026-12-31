#!/bin/sh
set -e
HERE=$(cd "$(dirname "$0")/../.." && pwd)
T=$(mktemp -d)
mkdir -p "$T/include"
cp "$HERE/build/wrxcc.exe" "$T/"
cp "$HERE/wramx/include/"*.inc "$T/include/"
export WINEPREFIX="${WINEPREFIX:-$HOME/.wine-wrml}" WINEDEBUG=-all
fail=0; n=0
for src in "$HERE"/wramx/scripting/*.sma; do
    b=$(basename "$src" .sma)
    cp "$src" "$T/$b.sma"
    sed 's/$/\r/' "$src" > "$T/${b}_crlf.sma"
    "$HERE/build/linux/wrxcc" -i"$HERE/wramx/include" "$src" -o"$T/$b.linux.wrx" -v0 >/dev/null
    (cd "$T" && wine wrxcc.exe "$b.sma" -o"$b.win.wrx" -v0 >/dev/null 2>&1 \
             && wine wrxcc.exe "${b}_crlf.sma" -o"$b.crlf.wrx" -v0 >/dev/null 2>&1) || true
    for v in win crlf; do
        n=$((n + 1))
        if ! python3 - "$T/$b.linux.wrx" "$T/$b.$v.wrx" <<'PY'
import struct, sys
try:
    a = open(sys.argv[1], 'rb').read(); b = open(sys.argv[2], 'rb').read()
except OSError:
    sys.exit(1)
n = struct.unpack('<I', a[:4])[0]
sys.exit(0 if a[:n] == b[:n] else 1)
PY
        then echo "  $b ($v): differs or failed to compile"; fail=$((fail + 1)); fi
    done
done
rm -rf "$T"
echo "$((n - fail))/$n Windows compiler builds match"
[ "$fail" = 0 ]
