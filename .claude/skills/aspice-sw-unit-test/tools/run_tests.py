#!/usr/bin/env python3
"""Build, run and measure one kind of test inside the claudecodeclang image.

    docker/run.ps1 python3 .claude/skills/aspice-sw-unit-test/tools/run_tests.py unit

Kinds and default targets (CLAUDE.md 2.1):
  tdd          TDD tests (test/tdd)            report only, never merged with unit results
  unit         unit tests (test/unit)          MC/DC 100 %, test success 100 %
  integration  integration tests (test/integration)  function coverage 100 %, test success 100 %
  system       system tests (test/system)      requirement coverage 100 %, test success 100 %
               (--scope FILE: coverage judged on the IDs in FILE, e.g. a sprint scope, DEC-025)

Steps: cmake configure (build/<kind>, coverage on) -> build -> ctest -> Google Test
XML results -> llvm-profdata merge -> llvm-cov report/show/export over the sources
registered with add_sw_test -> target check -> build/<kind>/report/.

Exit codes: 0 all targets met, 1 test failure, 2 target missed, 3 build/setup error.
"""
from __future__ import annotations

import argparse
import json
import re
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

KINDS = ("tdd", "unit", "integration", "system")
DEFAULT_TARGETS = {          # metric -> percent
    "tdd": {},
    "unit": {"mcdc": 100.0, "success": 100.0},
    "integration": {"functions": 100.0, "success": 100.0},
    "system": {"requirements": 100.0, "success": 100.0},
}
REQ_ID = r"(?:SWR-\d{3}|NFR-[QLC]-\d{3})"


def run(cmd: list[str], **kw) -> subprocess.CompletedProcess:
    """Run a command and echo it; output is captured only when the caller asks."""
    print("$ " + " ".join(cmd), flush=True)
    return subprocess.run(cmd, text=True, encoding="utf-8", errors="replace", **kw)


def read_manifests(build: Path) -> tuple[list[str], list[str]]:
    """Return (test executables, sources under test) from the add_sw_test manifests."""
    exes: list[str] = []
    sources: list[str] = []
    for mf in sorted((build / "manifest").glob("*.txt")):
        lines = [ln.strip() for ln in mf.read_text(encoding="utf-8").splitlines() if ln.strip()]
        if lines:
            exes.append(lines[0])
            sources += [s for s in lines[1:] if s not in sources]
    return exes, sources


def read_results(build: Path) -> list[dict]:
    """Parse Google Test XML files into [{suite, name, passed, message}]."""
    cases: list[dict] = []
    for xf in sorted((build / "results").glob("*.xml")):
        root = ET.parse(xf).getroot()
        for tc in root.iter("testcase"):
            if tc.get("status") == "notrun" or tc.get("result") == "skipped":
                continue
            fail = tc.find("failure")
            cases.append({"suite": tc.get("classname", ""), "name": tc.get("name", ""),
                          "passed": fail is None,
                          "message": (fail.get("message", "") if fail is not None else "")})
    return cases


def extract_gaps(show_text: str, default_file: str = "") -> list[str]:
    """Uncovered lines, branches and MC/DC pairs from `llvm-cov show` text output."""
    gaps: list[str] = []
    current = default_file
    decision: list[str] = []
    in_decision = False
    for line in show_text.splitlines():
        if re.match(r"^\S.*\.(c|h):$", line):
            current = line[:-1]
            continue
        m = re.match(r"^\s*(\d+)\|\s*0\|(.*)$", line)
        if m:
            gaps.append(f"LINE   {current}:{m.group(1)}: {m.group(2).strip()}")
            continue
        b = re.search(r"Branch \((\d+:\d+)\): \[True: (\S+), False: (\S+)\]", line)
        if b:
            t, f = b.group(2).rstrip(","), b.group(3)
            if "0" in (t, f):
                side = "True" if t == "0" else "False"
                gaps.append(f"BRANCH {current}:{b.group(1)}: {side} side never taken")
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
                    gaps.append(f"MCDC   {current}: {body}")
    return gaps


def coverage(build: Path, report: Path) -> tuple[dict, list[str]]:
    """Merge profiles and produce coverage totals and gaps for the registered sources."""
    exes, sources = read_manifests(build)
    profraws = sorted(str(p) for p in (build / "profiles").glob("*.profraw"))
    if not exes or not profraws:
        return {}, []
    profdata = build / "merged.profdata"
    if run(["llvm-profdata", "merge", "-sparse", *profraws, "-o", str(profdata)]).returncode:
        raise RuntimeError("llvm-profdata merge failed")
    objs = [exes[0]] + [a for e in exes[1:] for a in ("-object", e)]
    common = [*objs, f"-instr-profile={profdata}"]
    rep = run(["llvm-cov", "report", *common, "-show-mcdc-summary", *sources], capture_output=True)
    (report / "coverage_summary.txt").write_text(rep.stdout + rep.stderr, encoding="utf-8")
    show = run(["llvm-cov", "show", *common, "-show-mcdc", "-show-branches=count",
                "-show-line-counts", *sources], capture_output=True)
    (report / "coverage_annotated.txt").write_text(show.stdout, encoding="utf-8")
    run(["llvm-cov", "show", *common, "-show-mcdc", "-show-branches=count", "-format=html",
         f"-output-dir={report / 'html'}", *sources], capture_output=True)
    exp = run(["llvm-cov", "export", *common, "-summary-only", *sources], capture_output=True)
    (report / "coverage.json").write_text(exp.stdout, encoding="utf-8")  # per-file summary (dashboard)
    totals = json.loads(exp.stdout)["data"][0]["totals"]
    gaps = extract_gaps(show.stdout, sources[0] if len(sources) == 1 else "")
    (report / "coverage_gaps.txt").write_text("\n".join(gaps) + "\n", encoding="utf-8")
    return totals, gaps


def requirement_coverage(root: Path, cases: list[dict],
                         scope: set[str] | None = None) -> tuple[float, list[str], int]:
    """Share of SRS requirement IDs traced (@trace) by at least one passing system test.

    With scope, only the SRS IDs listed in the scope file count (sprint scope, DEC-025).
    """
    srs = root / "docs" / "01_requirements" / "SRS.md"
    if not srs.exists():
        return 0.0, ["docs/01_requirements/SRS.md not found"], 0
    req_ids = sorted(set(re.findall(rf"^\|\s*({REQ_ID})\s*\|", srs.read_text(encoding="utf-8"), re.M)))
    if scope is not None:
        req_ids = [r for r in req_ids if r in scope]
    passed = {(c["suite"], c["name"]) for c in cases if c["passed"]}
    covered: set[str] = set()
    test_re = re.compile(r"/\*\*(.*?)\*/\s*TEST(?:_F|_P)?\s*\(\s*(\w+)\s*,\s*(\w+)\s*\)", re.S)
    for f in (root / "test" / "system").rglob("*.cpp"):
        for doc, suite, name in test_re.findall(f.read_text(encoding="utf-8", errors="replace")):
            if (suite, name) in passed:
                for tl in re.findall(r"@trace\s+([^\n]*)", doc):
                    covered.update(re.findall(REQ_ID, tl))
    missing = [r for r in req_ids if r not in covered]
    pct = 100.0 * (len(req_ids) - len(missing)) / len(req_ids) if req_ids else 0.0
    return pct, missing, len(req_ids)


def main() -> int:
    """Run the pipeline for one test kind and return the exit code described above."""
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("kind", choices=KINDS)
    ap.add_argument("-R", "--regex", help="ctest -R filter (run a subset of test executables)")
    ap.add_argument("--target", action="append", default=[], metavar="METRIC=PCT",
                    help="override a target, e.g. --target lines=100 (metrics: lines, branches, "
                         "functions, mcdc, success, requirements)")
    ap.add_argument("--scope", type=Path, metavar="FILE",
                    help="system only: judge requirement coverage on the IDs listed in FILE "
                         "(sprint scope, DEC-025); coverage of the whole SRS is reported as info")
    args = ap.parse_args()

    root = Path.cwd()
    build = root / "build" / args.kind
    report = build / "report"
    targets = dict(DEFAULT_TARGETS[args.kind])
    for t in args.target:
        k, v = t.split("=")
        targets[k] = float(v)

    if run(["cmake", "-S", ".", "-B", str(build), "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Debug",
            f"-DTEST_KIND={args.kind}", "-DENABLE_COVERAGE=ON"]).returncode:
        return 3
    if run(["cmake", "--build", str(build)]).returncode:
        print("BUILD FAILED")
        return 3
    for d in ("profiles", "results", "report"):
        shutil.rmtree(build / d, ignore_errors=True)
    report.mkdir(parents=True)

    ctest = ["ctest", "--test-dir", str(build), "--output-on-failure"]
    if args.regex:
        ctest += ["-R", args.regex]
    run(ctest)
    cases = read_results(build)
    n_pass = sum(c["passed"] for c in cases)
    success = 100.0 * n_pass / len(cases) if cases else 0.0

    try:
        totals, gaps = coverage(build, report)
    except RuntimeError as e:
        print(e)
        return 3
    metrics = {k: float(totals[k]["percent"]) if totals.get(k, {}).get("count") else None
               for k in ("lines", "branches", "functions", "mcdc")}
    metrics["success"] = success
    missing_reqs: list[str] = []
    n_reqs = 0
    full_line = ""
    if args.kind == "system":
        scope = None
        if args.scope is not None:
            scope = set(re.findall(REQ_ID, args.scope.read_text(encoding="utf-8")))
            pct_all, miss_all, n_all = requirement_coverage(root, cases)
            full_line = (f"| requirements (whole SRS) | {pct_all:.2f}% | {n_all - len(miss_all)}/{n_all} "
                         f"|  | info |")
        metrics["requirements"], missing_reqs, n_reqs = requirement_coverage(root, cases, scope)

    lines = [f"# {args.kind} test report", "",
             f"Tests: {len(cases)}, passed {n_pass}, failed {len(cases) - n_pass}", "",
             "| metric | result | covered/total | target | verdict |",
             "|--------|--------|---------------|--------|---------|"]
    missed = False
    for k in ("success", "requirements", "lines", "branches", "functions", "mcdc"):
        if k not in metrics:
            continue
        v = metrics[k]
        t = totals.get(k, {})
        ratio = f"{t.get('covered')}/{t.get('count')}" if t.get("count") else "-"
        if k == "success":
            ratio = f"{n_pass}/{len(cases)}"
        if k == "requirements":
            ratio = f"{n_reqs - len(missing_reqs)}/{n_reqs}"
        tgt = targets.get(k)
        if tgt is None:
            verdict = "info"
        elif v is None:
            verdict, missed = "no data", True
        elif v + 1e-9 >= tgt:
            verdict = "OK"
        else:
            verdict, missed = "BELOW TARGET", True
        shown = "n/a" if v is None else f"{v:.2f}%"
        lines.append(f"| {k} | {shown} | {ratio} | {'' if tgt is None else f'{tgt:.0f}%'} | {verdict} |")
        if k == "requirements" and full_line:
            lines.append(full_line)
    if not cases:
        lines.append("\nNo test results found.")
        missed = True
    failed = [c for c in cases if not c["passed"]]
    if failed:
        lines += ["", "## Failed tests"] + [f"- {c['suite']}.{c['name']}: {c['message'][:200]}" for c in failed]
    if missing_reqs:
        title = "in scope " + str(args.scope) if args.scope is not None else ""
        lines += ["", f"## Requirements without a passing system test {title}".rstrip()] + [f"- {r}" for r in missing_reqs]
    lines += ["", f"Coverage gaps: {len(gaps)} (see coverage_gaps.txt)"]
    (report / "summary.md").write_text("\n".join(lines) + "\n", encoding="utf-8")

    print("\n" + "\n".join(lines))
    for g in gaps[:30]:
        print("  " + g)
    print(f"\nReport: {report}")
    if failed:
        return 1
    return 2 if missed else 0


if __name__ == "__main__":
    sys.exit(main())
