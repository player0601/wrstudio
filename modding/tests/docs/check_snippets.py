#!/usr/bin/env python3
"""Compiles every ```pawn block in SCRIPTING.md with the WRAMX compiler.
Blocks without #include get one; blocks of bare statements are wrapped in a
function. Fails on any compile error."""
import os, re, subprocess, sys, tempfile

here = os.path.dirname(os.path.abspath(__file__))
root = os.path.normpath(os.path.join(here, "..", ".."))
doc = open(os.path.join(root, "wramx", "SCRIPTING.md"), encoding="utf-8").read()
cc = os.path.join(root, "build", "linux", "wrxcc")
inc = os.path.join(root, "wramx", "include")
blocks = re.findall(r"```pawn\n(.*?)```", doc, re.S)
fails = 0
with tempfile.TemporaryDirectory() as t:
    for i, b in enumerate(blocks):
        src = b
        toplevel = re.search(r"^(public|stock|new|forward|native|#include|[a-z_]+\(.*\)\s*$)", b, re.M)
        statements_only = not re.search(r"^(public|stock|new |#include)", b, re.M)
        if statements_only:
            src = "public snippet()\n{\n" + b + "}\n"
        if "#include" not in src:
            src = "#include <wramx>\n" + src
        if "cmd_infight" in src and "plugin_init" not in src:
            src += '\npublic plugin_init() { register_concmd("infight", "cmd_infight"); }\n'
        if "set_task" in src:
            src += "\npublic tick(id) { }\npublic once(id) { }\n"
        path = os.path.join(t, "snippet%d.sma" % i)
        open(path, "w").write(src)
        r = subprocess.run([cc, "-i" + inc, path, "-o" + os.path.join(t, "s.wrx"), "-v0"],
                           capture_output=True, text=True)
        out = (r.stdout + r.stderr).strip()
        if r.returncode != 0 or " error " in out:
            fails += 1
            print("---- block %d FAILED:\n%s\n%s" % (i, src, out))
        elif "warning" in out:
            print("block %d: %s" % (i, out.replace("\n", " | ")))
print("%d/%d documentation snippets compile" % (len(blocks) - fails, len(blocks)))
sys.exit(1 if fails else 0)
