#!/bin/sh
set -e
HERE=$(cd "$(dirname "$0")/../.." && pwd)
PAWN=$HERE/../third_party/pawn
gcc -m32 -O1 -w -DAMX_ANSIONLY -DAMX_NODYNALOAD -DHAVE_STDINT_H -I$PAWN/amx -I$PAWN/linux \
    $HERE/tests/pawn/vmrun.c $PAWN/amx/amx.c $PAWN/amx/amxcore.c $PAWN/amx/amxfloat.c $PAWN/amx/amxaux.c \
    -lm -o $HERE/build/vmrun
$HERE/build/linux/wrxcc -i$HERE/wramx/include $HERE/tests/pawn/dialect.p -o$HERE/build/dialect.amx -v0
echo "dialect:"
$HERE/build/vmrun $HERE/build/dialect.amx
