#!/usr/bin/env python3
"""Injects (or removes) inline fast-path calls to tdu2_dll_natives.h and Mandatory 03 optional
compatibility fallbacks into the recompiled Mandatory 04 TestDrive2_DLL.xex sources.

Because direct_calls.py rewrites call sites to call __imp__sub_XXXXXXXX directly, injecting at the
entry of DEFINE_REX_FUNC(sub_XXXXXXXX) gives zero-overhead dispatch for both direct and indirect
calls while preserving GCC PGO .gcda profiles for all other ~77,400 TestDrive2_DLL functions.
"""
import argparse
import glob
import os
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parent.parent
GEN_DIR = ROOT / "app" / "generated" / "tdu2_dll"

NATIVE_HEADERS = [
    ROOT / "app" / "src" / "tdu2_dll_natives.h",
    ROOT / "app" / "src" / "tdu2_gfx_tweaks.h",
    ROOT / "app" / "src" / "tdu2_hot_natives2.h",
]
PCH_INC = '#include "../../src/tdu2_dll_natives.h"'


def collect_natives() -> list[str]:
    natives: list[str] = []
    for hp in NATIVE_HEADERS:
        if not hp.is_file():
            continue
        txt = hp.read_text(encoding="utf-8")
        for addr in re.findall(r"inline bool n_([0-9A-Fa-f]{8})\(PPCContext&", txt):
            addr_u = addr.upper()
            if addr_u not in natives:
                natives.append(addr_u)
    return natives


def patch_pch(revert: bool) -> None:
    pch_p = GEN_DIR / "renut_pch.h"
    if not pch_p.is_file():
        return
    txt = pch_p.read_text(encoding="utf-8")
    if revert:
        new_txt = txt.replace(PCH_INC + "\n", "")
        if new_txt != txt:
            pch_p.write_text(new_txt, encoding="utf-8", newline="\n")
            print(f"[pch] Removed {PCH_INC}")
    else:
        if PCH_INC not in txt:
            pch_p.write_text(txt.rstrip() + "\n" + PCH_INC + "\n", encoding="utf-8", newline="\n")
            print(f"[pch] Added {PCH_INC}")


def patch_natives(natives: list[str], revert: bool) -> None:
    injected: set[str] = set()
    files_touched = 0
    for p in sorted(glob.glob(str(GEN_DIR / "renut_recomp.*.cpp"))):
        txt = pathlib.Path(p).read_text(encoding="utf-8")
        orig = txt
        if revert:
            txt = re.sub(
                r"^\tif \(::tdu2::natives::n_[0-9A-Fa-f]{8}\(ctx, base\)\) (?:\[\[likely\]\] )?return;(?: // tdu2-natives)?\n",
                "",
                txt,
                flags=re.M,
            )
        else:
            for addr in natives:
                if addr in injected:
                    continue
                call_stmt = f"if (::tdu2::natives::n_{addr}(ctx, base)) return;"
                pat = re.compile(
                    r"((?:DEFINE_REX_FUNC\(sub_"
                    + addr
                    + r"\)|PPC_FUNC_IMPL\(__imp__sub_"
                    + addr
                    + r"\))\s*\{\n(?:\tREX_FUNC_PROLOGUE\(\);\n)?)"
                )
                m = pat.search(txt)
                if m:
                    if call_stmt not in txt[m.end() : m.end() + 200]:
                        txt = txt[: m.end()] + f"\t{call_stmt}\n" + txt[m.end() :]
                    injected.add(addr)
        if txt != orig:
            pathlib.Path(p).write_text(txt, encoding="utf-8", newline="\n")
            files_touched += 1

    if revert:
        print(f"[natives] Reverted {files_touched} files.")
    else:
        missing = [a for a in natives if a not in injected]
        print(f"[natives] Injected {len(injected)}/{len(natives)} natives across {files_touched} files.")
        if missing:
            raise RuntimeError(f"Missing native targets in {GEN_DIR}: {missing}")


def patch_m03_fallbacks() -> None:
    """Apply automatic Mandatory 03 (Bike Pack) compatibility fallbacks for Mandatory 04 builds."""
    cpp_files = sorted(glob.glob(str(GEN_DIR / "renut_recomp.*.cpp")))

    # 1. Bike shaders fallback in sub_88F46F58 (GSRender_ShaderMng::LoadShader)
    for p in cpp_files:
        txt = pathlib.Path(p).read_text(encoding="utf-8")
        if "DEFINE_REX_FUNC(sub_88F46F58)" not in txt:
            continue
        if "tdu2_retried_bike_shader" not in txt:
            txt = txt.replace(
                "DEFINE_REX_FUNC(sub_88F46F58) {\n\tREX_FUNC_PROLOGUE();\n",
                "DEFINE_REX_FUNC(sub_88F46F58) {\n\tREX_FUNC_PROLOGUE();\n\tbool tdu2_retried_bike_shader = false;\n",
                1,
            )
            txt = txt.replace(
                "loc_88F4703C:\n\t// li r3,0\n\tctx.r3.s64 = 0;",
                "loc_88F4703C:\n\tif (!tdu2_retried_bike_shader) {\n"
                "\t\tconst char* sname = reinterpret_cast<const char*>(base + r1l.u32 + 80);\n"
                "\t\tconst char* fb = nullptr;\n"
                '\t\tif (std::strcmp(sname, "td_clothe2bike.sob") == 0) fb = "Euro/Shaders/td_clothe2.sox";\n'
                '\t\telse if (std::strcmp(sname, "td_helmet.sob") == 0) fb = "Euro/Shaders/td_carpaint.sox";\n'
                '\t\telse if (std::strcmp(sname, "td_visor.sob") == 0) fb = "Euro/Shaders/td_carglassdirt.sox";\n'
                "\t\tif (fb) {\n"
                "\t\t\ttdu2_retried_bike_shader = true;\n"
                "\t\t\tstd::memcpy(base + r1l.u32 + 160, fb, std::strlen(fb) + 1);\n"
                "\t\t\tgoto loc_88F46FF4;\n"
                "\t\t}\n"
                "\t}\n\t// li r3,0\n\tctx.r3.s64 = 0;",
                1,
            )
            pathlib.Path(p).write_text(txt, encoding="utf-8", newline="\n")
            print(f"[bike-shader fallback] Patched sub_88F46F58 in {os.path.basename(p)}")
        break

    # 2. Tire skidmarks permutation fallback in sub_88DF65F0 (Mandatory 04 params[1]=1 -> 2010 params[1]=2)
    for p in cpp_files:
        txt = pathlib.Path(p).read_text(encoding="utf-8")
        if "DEFINE_REX_FUNC(sub_88DF65F0)" not in txt:
            continue
        if "EDRENDER_DBG_BADSHADER" not in txt:
            old = "\t// bl 0x889e1e58\n\t{ REX_CARD_FLUSH_G(); __imp__sub_889E1E58(ctx, base); } REX_R1_ASSUMED();\nloc_88DF6814:"
            new = (
                "\t// bl 0x889e1e58\n"
                "\t{ REX_CARD_FLUSH_G(); __imp__sub_889E1E58(ctx, base); } REX_R1_ASSUMED();\n"
                "\t// Mandatory 04 sets td_tireskid params[1]=1 (expects Mandatory 03's updated td_tireskid.sox).\n"
                "\t// If only the base 2010 td_tireskid.sox is present, sub_889E1B08 falls back to\n"
                "\t// EDRENDER_DBG_BADSHADER (solid pink). Detect that fallback and retry with 2010's params[1]=2.\n"
                "\t{\n"
                "\t\tconst uint32_t bad_wrap = REX_LOAD_D_U32(0x890BA548u, 0);\n"
                "\t\tconst uint32_t bad_mat  = bad_wrap ? REX_LOAD_D_U32(bad_wrap, 4) : 0u;\n"
                "\t\tif (bad_mat &&\n"
                "\t\t    REX_LOAD_D_U32(r30.u32, 112) == REX_LOAD_D_U32(bad_mat, 112) &&\n"
                "\t\t    REX_LOAD_D_U32(r30.u32, 116) == REX_LOAD_D_U32(bad_mat, 116)) {\n"
                "\t\t\tif (REX_LOAD_D_U32(r30.u32, 40) & 1u) {\n"
                "\t\t\t\tconst uint32_t cnt = REX_LOAD_D_U32(0x890C80C0u, 0);\n"
                "\t\t\t\tif (cnt > 0u) REX_STORE_D_U32(0x890C80C0u, 0, cnt - 1u);\n"
                "\t\t\t}\n"
                "\t\t\tREX_STORE_D_U8_C(r29.u32, 17, 2);\n"
                "\t\t\tctx.r3.u64 = r30.u64;\n"
                "\t\t\t{ REX_CARD_FLUSH_G(); __imp__sub_889E1E58(ctx, base); } REX_R1_ASSUMED();\n"
                "\t\t}\n"
                "\t}\n"
                "loc_88DF6814:"
            )
            assert old in txt, "sub_88DF65F0 target block not found"
            pathlib.Path(p).write_text(txt.replace(old, new, 1), encoding="utf-8", newline="\n")
            print(f"[tireskid fallback] Patched sub_88DF65F0 in {os.path.basename(p)}")
        break

    # 3a. XML DBCarPhysicsData braking friction fallback in sub_88F8CBF8
    for p in cpp_files:
        txt = pathlib.Path(p).read_text(encoding="utf-8")
        if "DEFINE_REX_FUNC(sub_88F8CBF8)" not in txt:
            continue
        if "Braking_Friction_Percent_Front" not in txt:
            for lbl, off, label_name in [
                ("loc_88F8D6E0", "116", "Braking_Friction_Percent_Front"),
                ("loc_88F8D770", "120", "Braking_Friction_Percent_Rear"),
            ]:
                old = (
                    f"{lbl}:\n"
                    "\t// bl 0x88aab668\n"
                    "\t{ REX_CARD_FLUSH_G(); __imp__sub_88AAB668(ctx, base); } REX_R1_ASSUMED();\n"
                    "\t// li r4,0\n"
                    "\tctx.r4.s64 = 0;\n"
                    "\t// lwz r3,352(r1)\n"
                    "\tctx.r3.u64 = REX_LOAD_D_U32(r1l.u32, 352);\n"
                    "\t// bl 0x8860cea8\n"
                    "\t{ REX_CARD_FLUSH_G(); __imp__sub_8860CEA8(ctx, base); } REX_R1_ASSUMED();\n"
                    "\t// frsp f0,f1\n"
                    "\tctx.fpscr.disableFlushMode();\n"
                    "\tf0.f64 = double(float(ctx.f1.f64));\n"
                    f"\t// stfs f0,{off}(r29)\n"
                    f"\tREX_STORE_D_F32BE_C(r29.u32, {off}, f0.f64);"
                )
                new = old.replace(
                    f"\t// stfs f0,{off}(r29)",
                    f"\t// Mandatory 04 expects {label_name} from Mandatory 03's DB.bnk.\n"
                    '\t// Without Mandatory 03, strtod("") returns 0.0 -> BrakingFrictionScale = 0.0 (ice under braking).\n'
                    "\tif (f0.f64 <= 0.0) f0.f64 = 100.0;\n"
                    f"\t// stfs f0,{off}(r29)",
                )
                assert old in txt, f"{lbl} not found in sub_88F8CBF8"
                txt = txt.replace(old, new, 1)
            pathlib.Path(p).write_text(txt, encoding="utf-8", newline="\n")
            print(f"[xml braking-friction fallback] Patched sub_88F8CBF8 in {os.path.basename(p)}")
        break

    # 3b. Binary DB.bnk DBCarPhysicsData braking friction fallback in sub_88F78A00
    for p in cpp_files:
        txt = pathlib.Path(p).read_text(encoding="utf-8")
        if "DEFINE_REX_FUNC(sub_88F78A00)" not in txt:
            continue
        if "_braking_friction_percent_front" not in txt:
            for lbl, bge, jmp, col in [
                ("loc_88F792AC", "loc_88F792BC", "loc_88F792D0", "_braking_friction_percent_front"),
                ("loc_88F79310", "loc_88F79320", "loc_88F79334", "_braking_friction_percent_rear"),
            ]:
                old = (
                    f"{lbl}:\n"
                    "\t// cmpwi cr6,r10,0\n"
                    "\tcr6.compare<int32_t>(ctx.r10.s32, 0, xer);\n"
                    f"\t// bge cr6,0x{bge[4:].lower()}\n"
                    f"\tif (!cr6.lt) goto {bge};\n"
                    "\t// fmr f1,f31\n"
                    "\tctx.f1.f64 = f31.f64;\n"
                    f"\t// b 0x{jmp[4:].lower()}\n"
                    f"\tgoto {jmp};"
                )
                new = old.replace(
                    "\tctx.f1.f64 = f31.f64;",
                    f"\t// Mandatory 04 binary DBCarPhysicsData: {col} missing without Mandatory 03 -> default 100.0% (1.0x) instead of 0.0% (ice).\n"
                    "\tctx.f1.f64 = 100.0;",
                )
                assert old in txt, f"{lbl} not found in sub_88F78A00"
                txt = txt.replace(old, new, 1)
            pathlib.Path(p).write_text(txt, encoding="utf-8", newline="\n")
            print(f"[binary DB braking-friction fallback] Patched sub_88F78A00 in {os.path.basename(p)}")
        break


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--revert", action="store_true", help="Remove injected native calls")
    args = ap.parse_args()

    natives = collect_natives()
    print(f"Discovered {len(natives)} native hooks across {[p.name for p in NATIVE_HEADERS]}")
    patch_pch(args.revert)
    patch_natives(natives, args.revert)
    if not args.revert:
        patch_m03_fallbacks()


if __name__ == "__main__":
    main()
