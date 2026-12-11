#!/usr/bin/env python3
"""Generate MC/DC test inputs for one C function with CBMC (+ the bundled MiniSat SAT solver).

    docker/run.ps1 python3 .claude/skills/aspice-sw-unit-test/tools/cbmc_mcdc.py \
        --function SpeedLock_Evaluate src/arbiter/speed_lock.c -I src/common -I src/arbiter

CBMC treats the function's parameters (and the globals it reads) as free inputs,
builds MC/DC coverage goals for every decision, and asks the SAT solver for inputs
that reach each goal. The result is a list of input vectors: candidates only.
The expected value of each test must still be derived from the detailed design,
never copied from running the code.

Output: build/cbmc/<function>.txt (goals + test suite) and a summary on stdout.
Exit code: 0 all goals covered, 2 some goals not covered, 3 CBMC error.
"""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
from pathlib import Path


def readable(vector: str) -> str:
    """Make CBMC pointer notation readable: &x!0@1 -> <valid pointer>, ((T *)NULL) -> NULL."""
    vector = re.sub(r"\(\([^()]*\*\)NULL\)", "NULL", vector)
    return re.sub(r"&\w+!\d+@\d+", "<valid pointer>", vector)


def main() -> int:
    """Run CBMC and summarise the MC/DC goals and the generated inputs."""
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("sources", nargs="+", help="C files: the function's file and any it needs")
    ap.add_argument("--function", required=True, help="entry function to generate inputs for")
    ap.add_argument("-I", "--include", action="append", default=[], help="include directory")
    ap.add_argument("--unwind", type=int, default=0,
                    help="loop unwinding bound (use the loop's constant upper bound + 1); 0 = none")
    ap.add_argument("--cbmc-arg", action="append", default=[], help="extra argument passed to cbmc")
    args = ap.parse_args()

    cmd = ["cbmc", *args.sources, *[f"-I{d}" for d in args.include],
           "--function", args.function, "--cover", "mcdc", "--show-test-suite"]
    if args.unwind:
        cmd += ["--unwind", str(args.unwind), "--unwinding-assertions"]
    cmd += args.cbmc_arg
    print("$ " + " ".join(cmd), flush=True)
    res = subprocess.run(cmd, text=True, encoding="utf-8", errors="replace", capture_output=True)
    out = res.stdout + res.stderr

    goals = re.findall(r"^\[(\S+)\] file (\S+) line (\d+) function \S+ (.*): (SATISFIED|FAILED)$", out, re.M)
    summary = re.search(r"\*\* (\d+) of (\d+) covered \(([\d.]+)%\)", out)
    suite_part = out.split("Test suite:", 1)[1] if "Test suite:" in out else ""
    vectors = [ln.strip() for ln in suite_part.splitlines() if "=" in ln]
    if not summary:
        print(out[-3000:])
        print("CBMC did not produce coverage results.", file=sys.stderr)
        return 3

    report = [f"# CBMC MC/DC inputs: {args.function}", "",
              f"Goals covered: {summary.group(1)} of {summary.group(2)} ({summary.group(3)}%)", "",
              "## Goals"]
    report += [f"- [{st}] line {line}: {desc}" for _, _, line, desc, st in goals]
    report += ["", "## Generated input vectors (candidates — derive expected values from the design)"]
    report += [f"{i}. {readable(v)}" for i, v in enumerate(vectors, 1)]
    text = "\n".join(report) + "\n"
    dest = Path("build/cbmc") / f"{args.function}.txt"
    dest.parent.mkdir(parents=True, exist_ok=True)
    dest.write_text(text + "\n## Raw CBMC output (tail)\n" + out[-4000:], encoding="utf-8")
    print("\n" + text + f"\nSaved: {dest}")
    return 0 if summary.group(1) == summary.group(2) else 2


if __name__ == "__main__":
    sys.exit(main())
