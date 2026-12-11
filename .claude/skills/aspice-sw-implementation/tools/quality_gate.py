#!/usr/bin/env python3
"""Run every source-quality check of CLAUDE.md chapter 2 on src/ (inside claudecodeclang).

    docker/run.ps1 python3 .claude/skills/aspice-sw-implementation/tools/quality_gate.py

Checks, all mandatory, no exceptions:
  1. Cppcheck default rules  (CLAUDE.md 2.2)  no --suppress, no inline suppressions
  2. Lizard: function length <= 50, cyclomatic complexity <= 10  (2.3)
  3. CLOC: comment ratio >= 20 % per file = comment / (code + comment)  (2.4)
  4. quality_check.py: CR-02..CR-04 coding rules and DOC-01 function header fields  (2.4, 2.5)
Results go to build/quality/ (one log per check + summary.md).
Exit code: 0 = all checks pass, 1 = at least one check failed, 2 = setup error.
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
CPPCHECK = ["cppcheck", "--enable=warning,style,performance,portability", "--inconclusive",
            "--std=c11", "--error-exitcode=1", "--quiet", "--template=gcc"]
LIZARD = ["lizard", "-l", "c", "-L", "50", "-C", "10", "-w"]


def run(cmd: list[str]) -> subprocess.CompletedProcess:
    """Run a command, echo it, and capture its output."""
    print("$ " + " ".join(cmd), flush=True)
    return subprocess.run(cmd, text=True, encoding="utf-8", errors="replace", capture_output=True)


def main() -> int:
    """Run all checks and return the exit code."""
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("src", nargs="?", default="src")
    ap.add_argument("--min-comment-ratio", type=float, default=20.0)
    args = ap.parse_args()
    src = Path(args.src)
    files = sorted(str(p) for p in src.rglob("*") if p.suffix in (".c", ".h")) if src.is_dir() else []
    if not files:
        print(f"no C files under {src}")
        return 2
    out = Path("build/quality")
    out.mkdir(parents=True, exist_ok=True)
    incs = sorted({f"-I{Path(f).parent}" for f in files if f.endswith(".h")})
    results: list[tuple[str, bool, str]] = []

    # 1. Cppcheck. Inline suppressions are forbidden, so their presence is itself a failure.
    suppress = [f for f in files if re.search(r"cppcheck-suppress", Path(f).read_text(encoding="utf-8", errors="replace"))]
    # Cppcheck only picks up .c files from a directory; with headers alone, name them explicitly.
    targets = [str(src)] if any(f.endswith(".c") for f in files) else files
    r = run(CPPCHECK + incs + targets)
    log = r.stdout + r.stderr
    (out / "cppcheck.txt").write_text(log, encoding="utf-8")
    # Same check as XML (version 2) for CI tools such as the Jenkins Warnings NG plugin
    xml_cmd = [a for a in CPPCHECK if not a.startswith("--template")] + ["--xml", "--xml-version=2"]
    rx = run(xml_cmd + incs + targets)
    (out / "cppcheck.xml").write_text(rx.stderr, encoding="utf-8")
    findings = [ln for ln in log.splitlines() if re.search(r": (error|warning|style|performance|portability):", ln)]
    ok = r.returncode == 0 and not findings and not suppress
    note = f"{len(findings)} findings" + (f"; inline suppressions in {', '.join(suppress)}" if suppress else "")
    results.append(("Cppcheck default rules", ok, note))

    # 2. Lizard
    r = run(LIZARD + [str(src)])
    log = r.stdout + r.stderr
    (out / "lizard.txt").write_text(log, encoding="utf-8")
    warns = [ln for ln in log.splitlines() if "warning:" in ln]
    # Every function (NLOC, CCN, token, PARAM, length, location, file, function, ...) for the dashboard
    r_all = run(["lizard", "-l", "c", "--csv", str(src)])
    (out / "lizard_functions.csv").write_text(r_all.stdout, encoding="utf-8")
    results.append(("Lizard length<=50, CCN<=10", r.returncode == 0 and not warns, f"{len(warns)} warnings"))

    # 3. CLOC comment ratio per file
    r = run(["cloc", "--by-file", "--json", "--quiet", "--include-lang=C,C/C++ Header", str(src)])
    (out / "cloc.json").write_text(r.stdout, encoding="utf-8")
    low: list[str] = []
    try:
        data = json.loads(r.stdout or "{}")
        for name, d in data.items():
            if name in ("header", "SUM"):
                continue
            total = d["code"] + d["comment"]
            ratio = 100.0 * d["comment"] / total if total else 100.0
            if ratio < args.min_comment_ratio:
                low.append(f"{name} {ratio:.1f}%")
        sum_ = data.get("SUM", {})
        overall = 100.0 * sum_.get("comment", 0) / max(1, sum_.get("code", 0) + sum_.get("comment", 0))
        results.append((f"CLOC comment ratio >= {args.min_comment_ratio:.0f}%", not low,
                        f"overall {overall:.1f}%" + (f"; below: {', '.join(low)}" if low else "")))
    except (json.JSONDecodeError, KeyError) as e:
        results.append(("CLOC comment ratio", False, f"could not parse cloc output: {e}"))

    # 4. Coding rules and function header fields
    r = run([sys.executable, str(HERE / "quality_check.py"), str(src)])
    (out / "quality_check.txt").write_text(r.stdout + r.stderr, encoding="utf-8")
    m = re.search(r"Violations: (\d+)", r.stdout)
    results.append(("Coding rules CR-02..04, DOC-01", r.returncode == 0, f"{m.group(1) if m else '?'} violations"))

    lines = ["# Source quality gate", "", "| check | result | detail |", "|-------|--------|--------|"]
    lines += [f"| {n} | {'PASS' if ok else 'FAIL'} | {d} |" for n, ok, d in results]
    lines += ["", "Logs: build/quality/cppcheck.txt, cppcheck.xml, lizard.txt, lizard_functions.csv, cloc.json, quality_check.txt"]
    (out / "summary.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("\n" + "\n".join(lines))
    return 0 if all(ok for _, ok, _ in results) else 1


if __name__ == "__main__":
    sys.exit(main())
