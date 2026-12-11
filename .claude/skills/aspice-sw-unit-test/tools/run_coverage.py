#!/usr/bin/env python3
"""Build C tests with the bundled LLVM, run them, and measure line/branch/MC/DC coverage.

Only the files given with --src are instrumented and reported. Tests, stubs and
Unity are compiled without coverage so they never count toward (or dilute) the result.

Exit codes:
  0  tests passed and every target was met
  1  a test failed (or the test binary crashed)
  2  tests passed but a coverage target was missed
  3  build error or missing toolchain

Example (unit test of one module, ASIL B targets):
  python run_coverage.py --name SpeedLock \
      --src src/arbiter/speed_lock.c \
      --test test/unit/test_speed_lock.c --stub test/stubs/stub_clock.c \
      -I src/common -I src/arbiter -I test/stubs \
      --target-line 100 --target-branch 100 --target-mcdc 100
"""
from __future__ import annotations

import argparse
import glob
import json
import os
import re
import subprocess
import sys
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
LLVM_BIN = TOOLS / "llvm" / "bin"
UNITY_DIR = TOOLS / "unity"
EXE = ".exe" if os.name == "nt" else ""

COV_FLAGS = ["-fprofile-instr-generate", "-fcoverage-mapping", "-fcoverage-mcdc"]
BASE_FLAGS = ["-std=c11", "-g", "-O0"]
WARN_FLAGS = ["-Wall", "-Wextra", "-Wpedantic"]


def tool(name: str) -> str:
    """Return the path of an LLVM tool, failing clearly when the toolchain is missing."""
    path = LLVM_BIN / f"{name}{EXE}"
    if not path.exists():
        raise FileNotFoundError(
            f"{path} not found. Run setup_toolchain.ps1 in {TOOLS} first.")
    return str(path)


def run(cmd: list[str], **kw) -> subprocess.CompletedProcess:
    """Run a command, echoing it, and return the completed process."""
    print("$ " + " ".join(cmd), flush=True)
    return subprocess.run(cmd, text=True, encoding="utf-8", errors="replace", **kw)


def compile_all(args, out: Path) -> Path | None:
    """Compile sources (instrumented) and tests/stubs/Unity (plain), then link."""
    clang = tool("clang")
    incs = [f"-I{p}" for p in args.include]
    if not args.no_unity:
        incs.append(f"-I{UNITY_DIR}")
    extra = list(args.cflag or [])
    objs: list[str] = []

    def cc(src: str, instrument: bool) -> bool:
        # index prefix keeps objects apart when two directories hold files with the same name
        obj = out / "obj" / f"{len(objs):03d}_{Path(src).stem}{'.cov' if instrument else ''}.o"
        obj.parent.mkdir(parents=True, exist_ok=True)
        flags = BASE_FLAGS + WARN_FLAGS + (COV_FLAGS if instrument else [])
        if instrument and args.werror:
            flags.append("-Werror")
        res = run([clang, *flags, *incs, *extra, "-c", src, "-o", str(obj)])
        objs.append(str(obj))
        return res.returncode == 0

    ok = all([cc(s, True) for s in args.src])
    others = list(args.test) + list(args.stub or [])
    if not args.no_unity:
        others.append(str(UNITY_DIR / "unity.c"))
    ok = all([cc(s, False) for s in others]) and ok
    if not ok:
        return None
    exe = out / f"{args.name}{EXE}"
    res = run([clang, "-fprofile-instr-generate", *objs, "-o", str(exe)])
    return exe if res.returncode == 0 else None


def expand(patterns: list[str]) -> list[str]:
    """Expand wildcard patterns (e.g. src/input/*.c); keep plain paths as given."""
    files: list[str] = []
    for p in patterns:
        if any(ch in p for ch in "*?["):
            matches = sorted(glob.glob(p, recursive=True))
            if not matches:
                print(f"warning: no files match {p}", file=sys.stderr)
            files += matches
        else:
            files.append(p)
    return files


def extract_gaps(show_text: str, default_file: str = "") -> list[str]:
    """Pull the uncovered lines, branches and MC/DC pairs out of `llvm-cov show` text."""
    gaps: list[str] = []
    current_file = default_file  # llvm-cov omits the header when only one file is shown
    decision: list[str] = []
    in_decision = False
    for line in show_text.splitlines():
        if re.match(r"^\S.*\.(c|h):$", line):
            current_file = line[:-1]
            continue
        m = re.match(r"^\s*(\d+)\|\s*0\|(.*)$", line)
        if m:
            gaps.append(f"LINE   {current_file}:{m.group(1)}: {m.group(2).strip()}")
            continue
        b = re.search(r"Branch \((\d+:\d+)\): \[True: (\S+), False: (\S+)\]", line)
        if b and ("0" in (b.group(2).rstrip(","), b.group(3))):
            missing = "True" if b.group(2).rstrip(",") == "0" else "False"
            gaps.append(f"BRANCH {current_file}:{b.group(1)}: {missing} side never taken")
            continue
        if "MC/DC Decision Region" in line:
            in_decision, decision = True, [line.strip(" |-")]
            continue
        if in_decision:
            decision.append(line.strip(" |"))
            c = re.search(r"MC/DC Coverage for Decision: ([\d.]+)%", line)
            if c:
                in_decision = False
                if float(c.group(1)) < 100.0:
                    body = "\n         ".join(d for d in decision if d)
                    gaps.append(f"MCDC   {current_file}: {body}")
    return gaps


def main() -> int:
    """Parse arguments, build, run, report, and return the exit code described above."""
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--name", required=True, help="test binary / report name")
    ap.add_argument("--src", nargs="+", required=True, help="C sources under test (instrumented)")
    ap.add_argument("--test", nargs="+", required=True, help="test sources incl. the runner main")
    ap.add_argument("--stub", nargs="*", help="stub sources (not instrumented)")
    ap.add_argument("-I", "--include", action="append", default=[], help="include directory")
    ap.add_argument("--cflag", action="append", help="extra compiler flag (repeatable)")
    ap.add_argument("--out", default="build/coverage", help="output root (default build/coverage)")
    ap.add_argument("--no-unity", action="store_true", help="do not add the bundled Unity")
    ap.add_argument("--werror", action="store_true", help="treat warnings in --src as errors")
    ap.add_argument("--target-line", type=float, default=100.0)
    ap.add_argument("--target-branch", type=float, default=100.0)
    ap.add_argument("--target-mcdc", type=float, default=None,
                    help="MC/DC target in %%; omit for QM modules")
    ap.add_argument("--target-function", type=float, default=None,
                    help="function coverage target in %% (integration tests)")
    args = ap.parse_args()

    # Windows shells do not expand wildcards for native programs, so expand them here.
    args.src = expand(args.src)
    args.test = expand(args.test)
    args.stub = expand(args.stub or [])
    out = Path(args.out) / args.name
    out.mkdir(parents=True, exist_ok=True)
    try:
        exe = compile_all(args, out)
    except FileNotFoundError as e:
        print(e, file=sys.stderr)
        return 3
    if exe is None:
        print("BUILD FAILED", file=sys.stderr)
        return 3

    profraw = out / f"{args.name}.profraw"
    env = dict(os.environ, LLVM_PROFILE_FILE=str(profraw))
    test_res = run([str(exe)], env=env, capture_output=True)
    print(test_res.stdout, end="")
    print(test_res.stderr, end="", file=sys.stderr)
    (out / "test_output.txt").write_text(test_res.stdout + test_res.stderr, encoding="utf-8")
    if not profraw.exists():
        print("No profile written: the test binary crashed before exit.", file=sys.stderr)
        return 1

    profdata = out / f"{args.name}.profdata"
    if run([tool("llvm-profdata"), "merge", "-sparse", str(profraw), "-o", str(profdata)]).returncode:
        return 3
    cov = [tool("llvm-cov")]
    common = [str(exe), f"-instr-profile={profdata}"]
    srcs = [str(Path(s)) for s in args.src]

    report = run([*cov, "report", *common, "-show-mcdc-summary", *srcs], capture_output=True)
    (out / "summary.txt").write_text(report.stdout, encoding="utf-8")
    show = run([*cov, "show", *common, "-show-mcdc", "-show-branches=count",
                "-show-line-counts", *srcs], capture_output=True)
    (out / "annotated.txt").write_text(show.stdout, encoding="utf-8")
    run([*cov, "show", *common, "-show-mcdc", "-show-branches=count", "-format=html",
         f"-output-dir={out / 'html'}", *srcs], capture_output=True)
    export = run([*cov, "export", *common, "-summary-only", *srcs], capture_output=True)
    totals = json.loads(export.stdout)["data"][0]["totals"]
    (out / "totals.json").write_text(json.dumps(totals, indent=2), encoding="utf-8")

    gaps = extract_gaps(show.stdout, srcs[0] if len(srcs) == 1 else "")
    (out / "gaps.txt").write_text("\n".join(gaps) + "\n", encoding="utf-8")

    checks = [("line", "lines", args.target_line), ("branch", "branches", args.target_branch),
              ("mcdc", "mcdc", args.target_mcdc), ("function", "functions", args.target_function)]
    print("\n==== Coverage (files under test only) ====")
    missed = False
    for label, key, target in checks:
        t = totals.get(key, {})
        if not t.get("count"):
            pct = 100.0
            note = "n/a (no items)"
        else:
            pct = float(t["percent"])
            note = f"{t['covered']}/{t['count']}"
        verdict = ""
        if target is not None:
            ok = pct + 1e-9 >= target
            missed |= not ok
            verdict = "OK" if ok else f"BELOW TARGET {target:.0f}%"
        print(f"{label:9s} {pct:6.2f}%  {note:16s} {verdict}")
    print(f"\nGaps: {len(gaps)} (details in {out / 'gaps.txt'})")
    for g in gaps[:30]:
        print("  " + g)
    print(f"HTML report: {out / 'html' / 'index.html'}")

    if test_res.returncode != 0:
        print(f"\nTESTS FAILED (exit {test_res.returncode})")
        return 1
    return 2 if missed else 0


if __name__ == "__main__":
    sys.exit(main())
