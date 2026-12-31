#!/usr/bin/env python3
"""
hookgen.py -- prepare an inline detour for WRML's api->Detour().

    hookgen.py <addr|Class::Method> [name]

Disassembles the function entry out of db/WillRock.exe, picks the smallest
run of whole instructions covering 5 bytes, and emits the C constants the
mod passes to Detour(): the expected bytes, the steal length and the
relocation mask (bit i = an E8/E9 rel32 instruction starts at offset i).

It refuses when:
  * the stolen range holds a short/conditional/indirect-relative branch
    (Jcc, JMP rel8, LOOP, JECXZ) -- moving those would change their meaning;
  * any branch inside the function lands strictly inside the stolen range
    (the tail of the patch would be jumped into).

Prefer events or RedirectCall when they fit: they need none of this.
"""
import sys, os, json, struct
import pefile, capstone

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
pe = pefile.PE(os.path.join(ROOT, "db", "WillRock.exe"), fast_load=True)
BASE = pe.OPTIONAL_HEADER.ImageBase
SECS = [(BASE + s.VirtualAddress, s.get_data()) for s in pe.sections]
syms = json.load(open(os.path.join(ROOT, "db", "symbols.json")))["symbols"]
starts = sorted(s["rva"] for s in syms if s["kind"] in ("func", "ctor", "dtor", "deleting_dtor"))

def rd(va, n):
    for lo, d in SECS:
        if lo <= va < lo + len(d):
            return d[va - lo: va - lo + n]
    return b""

def resolve(k):
    try:
        return int(k, 16)
    except ValueError:
        for s in syms:
            if k in (s["demangled"] or "") and s["kind"] in ("func", "ctor", "dtor"):
                return s["rva"]
    raise SystemExit(f"hookgen: cannot resolve {k}")

def func_end(a):
    import bisect
    i = bisect.bisect_right(starts, a)
    return starts[i] if i < len(starts) else a + 0x1000

def plan(addr):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    code = rd(addr, 64)
    steal, mask, insns = 0, 0, []
    for ins in md.disasm(code, addr):
        g = set(ins.groups)
        rel_branch = (capstone.CS_GRP_JUMP in g or capstone.CS_GRP_CALL in g) and \
                     any(op.type == capstone.x86.X86_OP_IMM for op in ins.operands)
        if rel_branch:
            if ins.bytes[0] in (0xE8, 0xE9) and ins.size == 5:
                mask |= 1 << steal
            else:
                raise SystemExit(f"hookgen: {ins.address:08X} {ins.mnemonic} {ins.op_str} "
                                 "is a short/conditional branch inside the stolen bytes")
        if capstone.CS_GRP_RET in g and steal + ins.size < 5:
            raise SystemExit("hookgen: function returns before 5 bytes -- too short to detour")
        insns.append(ins)
        steal += ins.size
        if steal >= 5:
            break
    end = func_end(addr)
    body = rd(addr, end - addr)
    for ins in md.disasm(body, addr):
        if capstone.CS_GRP_JUMP in set(ins.groups):
            for op in ins.operands:
                if op.type == capstone.x86.X86_OP_IMM and addr < op.imm < addr + steal:
                    raise SystemExit(f"hookgen: {ins.address:08X} jumps to {op.imm:08X}, "
                                     "inside the stolen range")
    return steal, mask, insns

def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 1
    addr = resolve(sys.argv[1])
    name = sys.argv[2] if len(sys.argv) > 2 else f"H_{addr:08X}"
    steal, mask, insns = plan(addr)
    b = rd(addr, steal)
    sym = next((s["demangled"] for s in syms if s["rva"] == addr and s["demangled"]), "?")
    print(f"/* {sym} */")
    for i in insns:
        print(f"/*   {i.address:08X}  {i.bytes.hex():<16} {i.mnemonic} {i.op_str} */")
    print(f"#define {name}_ADDR  0x{addr:08X}u")
    print(f"#define {name}_STEAL {steal}")
    print(f"#define {name}_RELOC 0x{mask:08X}u")
    print(f"static const uint8_t {name}_BYTES[{steal}] = {{" + ", ".join(f"0x{x:02X}" for x in b) + "};")
    print(f"/* api->Detour({name}_ADDR, {name}_BYTES, {name}_STEAL, {name}_RELOC, my_fn, &trampoline); */")
    return 0

if __name__ == "__main__":
    sys.exit(main())
