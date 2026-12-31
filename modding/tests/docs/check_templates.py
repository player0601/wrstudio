#!/usr/bin/env python3
"""Every WR Studio File > New template must compile."""
import os, re, subprocess, sys, tempfile
root = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
s = open(os.path.join(root, "studio", "templates.h")).read()
tpls = re.findall(r'\{ "([^"]+)", "([^"]+)",\nR"\((.*?)\)" \}', s, re.S)
bad = 0
with tempfile.TemporaryDirectory() as t:
    for name, file, body in tpls:
        src = os.path.join(t, file)
        open(src, "w").write(body)
        r = subprocess.run([os.path.join(root, "build", "linux", "wrxcc"), "-i" + os.path.join(root, "wramx", "include"),
                            src, "-o" + os.path.join(t, "x.wrx"), "-v0"], capture_output=True, text=True)
        if r.returncode != 0 or " error " in r.stdout:
            bad += 1
            print("  %s: %s" % (name, r.stdout.strip()))
print("%d/%d WR Studio templates compile" % (len(tpls) - bad, len(tpls)))
sys.exit(1 if bad else 0)
