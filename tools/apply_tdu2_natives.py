#!/usr/bin/env python3
"""Injects (or removes) inline fast-path calls to tdu2_dll_natives.h in the 14 hot TestDrive2_DLL functions.

Because tools/direct_calls.py rewrote all 4,642 call sites to call __imp__sub_XXXXXXXX directly,
injecting at the entry of DEFINE_REX_FUNC(sub_XXXXXXXX) gives zero-overhead dispatch for both
direct __imp__ calls and indirect PPCFuncMappings calls, while preserving 100% of GCC PGO .gcda
profiles for all other ~76,193 TestDrive2_DLL functions!
"""
import argparse
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parent.parent
GEN_DIR = ROOT / "app" / "generated" / "tdu2_dll"

TARGETS = {
    "renut_recomp.119.cpp": ["88FA4EB0"],
    "renut_recomp.237.cpp": ["88FA4BA0"],
    "renut_recomp.218.cpp": ["88342E70"],
    "renut_recomp.132.cpp": ["889A2548"],
    "renut_recomp.126.cpp": ["889C3148"],
    "renut_recomp.118.cpp": ["889C3060"],
    "renut_recomp.225.cpp": ["8839B768"],
    "renut_recomp.153.cpp": ["8839B840", "88F07C38"],
    "renut_recomp.150.cpp": ["88600BC0"],
    "renut_recomp.155.cpp": ["886018F0"],
    "renut_recomp.88.cpp":  ["885FC600"],
    "renut_recomp.213.cpp": ["88601048"],
    "renut_recomp.101.cpp": ["885FC208"],
    "renut_recomp.211.cpp": ["885FDBC0"],
    "renut_recomp.142.cpp": ["886CB2D0", "881A9A40"],
    "renut_recomp.86.cpp":  ["886CB6F0"],
    "renut_recomp.77.cpp":  ["886CAEB0"],
    "renut_recomp.208.cpp": ["889A8A08"],
    # Internal TDU2 graphics/LOD/shadow/cubemap/grass hooks (boot-time only, zero per-frame cost):
    "renut_recomp.186.cpp": ["88F09770"],
    "renut_recomp.152.cpp": ["88F07C18"],
    "renut_recomp.141.cpp": ["88F03A80"],
    "renut_recomp.67.cpp":  ["88F07960"],
    "renut_recomp.48.cpp":  ["88F04570"],
    "renut_recomp.240.cpp": ["88F08448", "88F03A60", "88F14460"],
    "renut_recomp.120.cpp": ["88F08408"],
    "renut_recomp.99.cpp":  ["88F083C8"],
    "renut_recomp.192.cpp": ["88F08128"],
    "renut_recomp.123.cpp": ["88F05A18"],
    "renut_recomp.102.cpp": ["88F03AB8"],
    "renut_recomp.56.cpp":  ["88F09C50"],
    "renut_recomp.111.cpp": ["88F09C88"],
    "renut_recomp.235.cpp": ["88F04620"],
    "renut_recomp.219.cpp": ["88F07A88"],
    "renut_recomp.231.cpp": ["88F088C8"],
    "renut_recomp.38.cpp":  ["88C37640"],
    "renut_recomp.176.cpp": ["88F13930"],
    # Round 6 internal engine natives (+23.1% of ALL real-Switch TDU2 guest execution!):
    "renut_recomp.23.cpp":  ["886DB588"],
    "renut_recomp.113.cpp": ["886DAE28"],
    "renut_recomp.168.cpp": ["889CD3F8"],
    "renut_recomp.127.cpp": ["882DE928"],
    "renut_recomp.0.cpp":   ["881CB6F0"],
    "renut_recomp.197.cpp": ["889DA738"],
    # Round 7 per-pass render rate throttling (edRender::BuildRenderPassJobs / ExecuteRenderPasses):
    "renut_recomp.87.cpp":  ["889D8C08"],
    "renut_recomp.241.cpp": ["889D8B48"],
}

INC_LINE = '#include "../../src/tdu2_dll_natives.h" // tdu2-natives'
HOOK_TAG = " // tdu2-natives"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--revert", action="store_true")
    args = ap.parse_args()

    changed = 0
    for fname, addrs in TARGETS.items():
        p = GEN_DIR / fname
        txt = p.read_text(encoding="utf-8")
        orig = txt

        # Always strip any prior injection first for idempotency.
        txt = txt.replace(INC_LINE + "\n", "")
        txt = re.sub(r"^\tif \(::tdu2::natives::n_[0-9A-F]{8}\(ctx, base\)\) \[\[likely\]\] return; // tdu2-natives\n",
                     "", txt, flags=re.M)

        if not args.revert:
            # Insert include right after #include "renut_funcs.N.h"
            m_inc = re.search(r'^#include "renut_funcs\.\d+\.h"\n', txt, re.M)
            if not m_inc:
                raise RuntimeError(f"Could not find renut_funcs include in {fname}")
            txt = txt[:m_inc.end()] + INC_LINE + "\n" + txt[m_inc.end():]

            for a in addrs:
                needle = f"DEFINE_REX_FUNC(sub_{a}) {{\n"
                pos = txt.find(needle)
                if pos == -1:
                    raise RuntimeError(f"Could not find {needle.strip()} in {fname}")
                inject = f"\tif (::tdu2::natives::n_{a}(ctx, base)) [[likely]] return;{HOOK_TAG}\n"
                # Insert right after REX_FUNC_PROLOGUE(); if present, else right after '{'
                after_open = pos + len(needle)
                prologue = "\tREX_FUNC_PROLOGUE();\n"
                if txt.startswith(prologue, after_open):
                    ins_at = after_open + len(prologue)
                else:
                    ins_at = after_open
                txt = txt[:ins_at] + inject + txt[ins_at:]

        if txt != orig:
            with open(p, "w", encoding="utf-8", newline="\n") as f:
                f.write(txt)
            changed += 1
            print(f"{'Reverted' if args.revert else 'Patched'} {fname}: {', '.join('sub_' + a for a in addrs)}")
        else:
            print(f"Unchanged {fname}")

    print(f"Done ({changed}/{len(TARGETS)} files modified).")


if __name__ == "__main__":
    main()
