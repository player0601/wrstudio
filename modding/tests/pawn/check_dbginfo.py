#!/usr/bin/env python3
"""Every compiled plugin's debug block must be exactly as long as its header
says (a Pawn 4 compiler bug under-stated it for array symbols) and walk
cleanly to its end."""
import glob, os, struct, sys
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
bad = 0
files = sorted(glob.glob(os.path.join(root, "build", "game", "wramx", "plugins", "*.wrx")))
for f in files:
    d = open(f, "rb").read()
    size = struct.unpack_from("<I", d, 0)[0]
    hsz, magic, _, _, _, nf, nl, ns, nt, na, nst = struct.unpack_from("<iHbbhhhhhhh", d, size)
    p = size + 22
    for _ in range(nf): p = d.index(b"\0", p + 4) + 1
    p += nl * 8
    for _ in range(ns):
        dim = struct.unpack_from("<h", d, p + 16)[0]
        p = d.index(b"\0", p + 18) + 1 + dim * 6
    for _ in range(nt): p = d.index(b"\0", p + 2) + 1
    for _ in range(na): p = d.index(b"\0", p + 6) + 1
    for _ in range(nst): p = d.index(b"\0", p + 4) + 1
    ok = magic == 0xF1EF and hsz == len(d) - size and p == len(d)
    if not ok:
        bad += 1
        print("  %s: declared %d, file %d, walked %d" % (os.path.basename(f), hsz, len(d) - size, p - size))
print("%d/%d plugin debug blocks consistent" % (len(files) - bad, len(files)))
sys.exit(1 if bad else 0)
