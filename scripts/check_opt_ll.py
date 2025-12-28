#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""Static checks on generated LLVM-like .ll files.

This script is meant to *audit* whether specific optimizations appear to have
been applied, based on structural properties of the emitted IR.

It is intentionally conservative:
- If a check fails, it suggests the optimization may be incomplete.
- Passing checks does not prove full correctness, but is a strong signal.

Usage:
  python3 scripts/check_opt_ll.py
  python3 scripts/check_opt_ll.py --root test_output
"""

import argparse
import os
import re
from collections import defaultdict


DEF_RE = re.compile(r"^\s*(%reg_(\d+))\s*=\s*(.+?)\s*$")
REG_USE_RE = re.compile(r"%reg_(\d+)")
BLOCK_RE = re.compile(r"^\s*Block(\d+):\s*$")
FUNC_RE = re.compile(r"^\s*define\s+.+?@([A-Za-z_.$][\w.$]*)\(.*\)\s*$")

# Pure-ish ops we can safely treat as removable if result unused.
PURE_DEF_OP_PREFIXES = (
    "add ", "sub ", "mul ", "sdiv ", "srem ",
    "fadd ", "fsub ", "fmul ", "fdiv ",
    "xor ", "and ",
    "shl ", "ashr ", "lshr ",
    "icmp ", "fcmp ",
    "zext ", "sitofp ", "fptosi ",
    "getelementptr ",
    "load ",
    "phi ",
)

COMMUTATIVE_OPS = {"add", "mul", "fadd", "fmul", "and", "xor"}


def parse_main_blocks(text: str) -> dict[int, str]:
    """Return {block_id: block_text} for @main only."""
    lines = text.splitlines()
    in_main = False
    blocks: dict[int, list[str]] = {}
    cur_bid: int | None = None

    for line in lines:
        fm = FUNC_RE.match(line)
        if fm:
            in_main = (fm.group(1) == "main")
            cur_bid = None
            continue
        if in_main and line.strip() == "}":
            break
        if not in_main:
            continue

        bm = BLOCK_RE.match(line)
        if bm:
            cur_bid = int(bm.group(1))
            blocks[cur_bid] = [line]
            continue
        if cur_bid is not None:
            blocks[cur_bid].append(line)

    return {k: "\n".join(v) for k, v in blocks.items()}


def build_succ_from_blocks(blocks: dict[int, str]) -> dict[int, list[int]]:
    succ: dict[int, list[int]] = {bid: [] for bid in blocks}
    for bid, btxt in blocks.items():
        # Find the last branch in this block.
        last_br = None
        for line in btxt.splitlines()[::-1]:
            if " br " in f" {line} " or line.strip().startswith("br "):
                last_br = line.strip()
                break
        if not last_br:
            continue
        m = re.search(r"\bbr\s+label\s+%Block(\d+)", last_br)
        if m:
            succ[bid].append(int(m.group(1)))
            continue
        m = re.search(r"\bbr\s+i1\s+[^,]+,\s*label\s+%Block(\d+),\s*label\s+%Block(\d+)", last_br)
        if m:
            succ[bid].append(int(m.group(1)))
            succ[bid].append(int(m.group(2)))
            continue
    return succ


def build_inv_from_succ(succ: dict[int, list[int]]) -> dict[int, list[int]]:
    inv: dict[int, list[int]] = {bid: [] for bid in succ}
    for u, vs in succ.items():
        for v in vs:
            if v in inv:
                inv[v].append(u)
    return inv


def detect_backedge(succ: dict[int, list[int]]) -> tuple[int, int] | None:
    """Heuristic: any edge u->v with v <= u is treated as a backedge."""
    best = None
    for u, vs in succ.items():
        for v in vs:
            if v <= u:
                cand = (v, u)  # (header, latch)
                if best is None or cand[0] < best[0] or (cand[0] == best[0] and cand[1] > best[1]):
                    best = cand
    return best


def natural_loop_blocks(header: int, latch: int, inv: dict[int, list[int]]) -> set[int]:
    loop = {header, latch}
    work = [latch]
    while work:
        x = work.pop()
        for p in inv.get(x, []):
            if p not in loop:
                loop.add(p)
                if p != header:
                    work.append(p)
    return loop


def count_divmod(text: str) -> int:
    return len(re.findall(r"\b(sdiv|srem)\b", text))


def read_text(path: str) -> str:
    with open(path, "r", encoding="utf-8", errors="ignore") as f:
        return f.read()


def iter_lines(path: str):
    with open(path, "r", encoding="utf-8", errors="ignore") as f:
        for line in f:
            yield line.rstrip("\n")


def find_group_ll_files(root: str) -> dict:
    """Return mapping: group -> [ll files]. Group is subfolder under root."""
    groups = defaultdict(list)
    for dirpath, _, filenames in os.walk(root):
        for fn in filenames:
            if not fn.endswith(".ll"):
                continue
            rel = os.path.relpath(dirpath, root)
            # Only consider optimize-style grouped outputs: root/<group>/*.ll
            if rel == ".":
                continue
            group = rel.split(os.sep)[0]
            groups[group].append(os.path.join(dirpath, fn))
    for g in groups:
        groups[g].sort()
    return dict(groups)


def collect_defs_uses(text: str):
    defs = {}  # regNum(int) -> full line
    uses = set()  # regNum(int)

    for line in text.splitlines():
        m = DEF_RE.match(line)
        if m:
            regnum = int(m.group(2))
            defs[regnum] = line
        # record uses in all lines (including def lines)
        for u in REG_USE_RE.findall(line):
            uses.add(int(u))

    # A def line includes its own %reg_N; remove those self-uses.
    for r in list(defs.keys()):
        # self reg always appears in its def line, so it's in uses.
        # We'll keep 'uses' as global and compute used-by-others below.
        pass

    return defs, uses


def get_def_rhs(line: str) -> str | None:
    m = DEF_RE.match(line)
    if not m:
        return None
    return m.group(3)


def adce_unused_pure_defs(text: str):
    defs, uses = collect_defs_uses(text)

    # Compute used-by-others: a reg is "used" if it appears somewhere outside its def.
    used_by_others = set()
    for line in text.splitlines():
        m = DEF_RE.match(line)
        if m:
            self_reg = int(m.group(2))
            # find all uses in rhs only
            rhs = m.group(3)
            for u in REG_USE_RE.findall(rhs):
                used_by_others.add(int(u))
        else:
            for u in REG_USE_RE.findall(line):
                used_by_others.add(int(u))

    unused_pure = []
    for r, defline in defs.items():
        rhs = get_def_rhs(defline) or ""
        # If result not used by others, it's a candidate dead def.
        if r not in used_by_others:
            if rhs.startswith(PURE_DEF_OP_PREFIXES):
                unused_pure.append(defline)

    return unused_pure


def parse_inst_signature(rhs: str) -> str | None:
    """Extract a coarse signature from RHS for CSE duplicate detection.

    Works on common IR patterns like:
      add i32 %reg_1, %reg_2
      icmp slt i32 %reg_1, %reg_2
      zext i1 %reg_1 to i32
      getelementptr i32, ptr %reg_1, i32 %reg_2

    Returns a normalized signature string.
    """
    rhs = rhs.strip()
    # ignore calls/stores/ret/br etc
    if rhs.startswith("call ") or rhs.startswith("store ") or rhs.startswith("br ") or rhs.startswith("ret "):
        return None

    # Arithmetic and bit ops
    m = re.match(r"^(?P<op>[a-z]+)\s+(?P<ty>[^\s]+)\s+(?P<a>[^,]+),\s*(?P<b>.+)$", rhs)
    if m and m.group("op") in {"add", "sub", "mul", "sdiv", "srem", "fadd", "fsub", "fmul", "fdiv", "xor", "and", "shl", "ashr", "lshr"}:
        op = m.group("op")
        ty = m.group("ty")
        a = m.group("a").strip()
        b = m.group("b").strip()
        if op in COMMUTATIVE_OPS and b < a:
            a, b = b, a
        return f"{op}|{ty}|{a}|{b}"

    # icmp / fcmp
    m = re.match(r"^(?P<op>icmp|fcmp)\s+(?P<cond>\w+)\s+(?P<ty>[^\s]+)\s+(?P<a>[^,]+),\s*(?P<b>.+)$", rhs)
    if m:
        return f"{m.group('op')}|{m.group('cond')}|{m.group('ty')}|{m.group('a').strip()}|{m.group('b').strip()}"

    # zext
    m = re.match(r"^(zext)\s+(?P<from>[^\s]+)\s+(?P<src>[^\s]+)\s+to\s+(?P<to>[^\s]+)$", rhs)
    if m:
        return f"zext|{m.group('from')}|{m.group('to')}|{m.group('src')}"

    # sitofp / fptosi (types may be implicit in your IR, so just key on op + src token)
    m = re.match(r"^(sitofp|fptosi)\s+(?P<src>.+)$", rhs)
    if m:
        return f"{m.group(1)}|{m.group('src').strip()}"

    # getelementptr
    if rhs.startswith("getelementptr "):
        # normalize whitespace
        return "gep|" + re.sub(r"\s+", " ", rhs)

    # load
    if rhs.startswith("load "):
        return "load|" + re.sub(r"\s+", " ", rhs)

    # phi (we do not treat duplicates as CSE targets here)
    return None


def find_local_cse_duplicates(text: str):
    """Find duplicate pure expressions within the same block."""
    dups = []
    cur_func = None
    cur_block = None
    seen = defaultdict(set)  # (func, blockId) -> set(signatures)

    for line in text.splitlines():
        fm = FUNC_RE.match(line)
        if fm:
            cur_func = fm.group(1)
            cur_block = None
            continue
        bm = BLOCK_RE.match(line)
        if bm:
            cur_block = int(bm.group(1))
            continue
        m = DEF_RE.match(line)
        if not m or cur_block is None or cur_func is None:
            continue
        rhs = m.group(3)
        sig = parse_inst_signature(rhs)
        if not sig:
            continue
        key = (cur_func, cur_block)
        if sig in seen[key]:
            dups.append((cur_func, cur_block, line.strip()))
        else:
            seen[key].add(sig)

    return dups


def check_group(group: str, paths: list[str]):
    results = []

    for p in paths:
        text = read_text(p)
        base = os.path.basename(p)

        if group == "basic_mem2reg":
            # Framework's expected check: stack allocas should be eliminated
            ok = ("alloca" not in text)
            results.append((base, ok, "contains 'alloca'" if not ok else "ok"))

        elif group == "inline":
            # Inline test requirement: ensure helper call is eliminated (as optimize_test does)
            ok = ("call i32 @add1" not in text)
            results.append((base, ok, "still has 'call i32 @add1'" if not ok else "ok"))

        elif group == "adce":
            unused = adce_unused_pure_defs(text)
            ok = (len(unused) == 0)
            msg = "ok" if ok else f"{len(unused)} unused pure defs (first: {unused[0].strip()})"
            results.append((base, ok, msg))

        elif group == "scalar_cse":
            dups = find_local_cse_duplicates(text)
            ok = (len(dups) == 0)
            msg = "ok" if ok else (
                f"{len(dups)} duplicate exprs (first: @{dups[0][0]} Block{dups[0][1]} {dups[0][2]})")
            results.append((base, ok, msg))

        elif group == "sccp":
            # SCCP should propagate constants to control flow.
            # A stable, low-false-positive signal is seeing constant conditions in branches:
            #   br i1 1, label %T, label %F
            #   br i1 0, label %T, label %F
            # We intentionally do NOT require terminators to be rewritten to br_uncond, since
            # the current pipeline may only rewrite operands.
            const_br = len(re.findall(r"\bbr\s+i1\s+(0|1)\b", text))
            ok = const_br > 0
            msg = "ok" if ok else "no constant conditional branch (expected 'br i1 0/1')"
            results.append((base, ok, msg))

        elif group == "scalar_licm":
            # Scalar LICM should hoist loop-invariant div/mod-heavy expressions out of the loop.
            # Heuristic check:
            # - Parse blocks in @main
            # - Detect a backedge (u -> v where v <= u)
            # - Build an approximate natural loop by backwards traversal from latch to header
            # - Expect div/mod count before loop header to be significantly larger than inside the loop
            blocks = parse_main_blocks(text)
            if not blocks:
                results.append((base, False, "no @main blocks found"))
                continue

            succ = build_succ_from_blocks(blocks)
            be = detect_backedge(succ)
            if not be:
                results.append((base, False, "no backedge found (cannot locate loop)"))
                continue
            header, latch = be
            inv = build_inv_from_succ(succ)
            loop = natural_loop_blocks(header, latch, inv)

            before_blocks = [bid for bid in blocks.keys() if bid < header]
            before_txt = "\n".join(blocks[bid] for bid in sorted(before_blocks))
            loop_txt = "\n".join(blocks[bid] for bid in sorted(loop) if bid in blocks)

            before_cnt = count_divmod(before_txt)
            loop_cnt = count_divmod(loop_txt)

            # For provided licm1, the hoisted expression contains many srem/sdiv; loop keeps only a few.
            ok = (before_cnt >= 5) and (before_cnt > loop_cnt) and (loop_cnt <= 6)
            msg = (
                "ok" if ok else f"div/mod not hoisted enough: before={before_cnt} loop={loop_cnt} (header=Block{header})"
            )
            results.append((base, ok, msg))

        else:
            # For other groups, just basic sanity: llvm-as-like undefined value is hard to detect
            # without llvm-as. We still report size and presence of obvious syntax tokens.
            ok = ("define" in text)
            results.append((base, ok, "ok" if ok else "no function definition found"))

    return results


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default="test_output", help="root output directory")
    args = ap.parse_args()

    groups = find_group_ll_files(args.root)
    if not groups:
        print(f"No grouped .ll files found under {args.root}/<group>/*.ll")
        return 1

    any_fail = False
    for group in sorted(groups.keys()):
        paths = groups[group]
        res = check_group(group, paths)
        fails = [r for r in res if not r[1]]
        if fails:
            any_fail = True
        print(f"[{group}] {len(res) - len(fails)}/{len(res)} pass")
        for base, ok, msg in res:
            if not ok:
                print(f"  FAIL {base}: {msg}")
        if not fails:
            print("  OK")

    return 2 if any_fail else 0


if __name__ == "__main__":
    raise SystemExit(main())
