"""Test and static analysis dashboard (static HTML5) of the current sprint.

Usage (host Python 3.12, standard library only; run from anywhere):
  python tools/dashboard/dashboard.py                    # pages from the results already in build/
  python tools/dashboard/dashboard.py --refresh --open   # sprint end: rerun everything in Docker, then open
Options:
  --sprint SPRINT-nn   label (default: from the branch name feature/sprint-nn-*)
  --refresh            run run_tests.py tdd|unit|integration|system and quality_gate.py in Docker first
                       (system uses docs/06_sw_verification/scope_<sprint>.txt when it exists, DEC-025)
  --out DIR            output folder (default: build/dashboard/<sprint>)
  --open               open index.html in the default browser
Exit code: 0 when every target is met, 1 when one is not met or has no data, 2 on a refresh error.
"""
from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
import webbrowser
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

from collect import collect, goals, sprint_from_branch, git  # noqa: E402
from render import render_all  # noqa: E402

ROOT = HERE.parents[1]
IMAGE = "claudecodeclang"


def docker(root: Path, *cmd: str) -> int:
    """Run a command in the project Docker image with the repository at /work."""
    full = ["docker", "run", "--rm", "-v", f"{root}:/work", "-w", "/work", IMAGE, *cmd]
    print("$ " + " ".join(cmd), flush=True)
    return subprocess.run(full).returncode


def refresh(root: Path, sprint: str) -> bool:
    """Rerun every test level and the quality gate; False when a tool could not run."""
    ok = True
    for kind in ("tdd", "unit", "integration", "system"):
        args = ["python3", ".claude/skills/aspice-sw-unit-test/tools/run_tests.py", kind]
        scope = root / "docs" / "06_sw_verification" / f"scope_{sprint}.txt"
        if kind == "system" and scope.is_file():
            args += ["--scope", scope.relative_to(root).as_posix()]
        rc = docker(root, *args)
        ok = ok and rc in (0, 1, 2)   # 1 test failure, 2 target missed: still results to show; 3 = error
    rc = docker(root, "python3", ".claude/skills/aspice-sw-implementation/tools/quality_gate.py")
    return ok and rc in (0, 1)        # 1 = a check failed


def write(out: Path, pages: dict[str, str], levels: list) -> None:
    """Write the pages, the static assets and a copy of each llvm-cov HTML report (self-contained folder)."""
    (out / "assets").mkdir(parents=True, exist_ok=True)
    for name in ("style.css", "app.js"):
        shutil.copyfile(HERE / "static" / name, out / "assets" / name)
    for lv in levels:
        target = out / "coverage" / lv.kind
        shutil.rmtree(target, ignore_errors=True)
        if lv.html_report:
            shutil.copytree(lv.html_report, target)
    for name, html in pages.items():
        (out / name).write_text(html, encoding="utf-8", newline="\n")


def main(argv: list[str] | None = None) -> int:
    """Build the dashboard and return the exit code."""
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--root", type=Path, default=ROOT, help=argparse.SUPPRESS)
    ap.add_argument("--sprint")
    ap.add_argument("--refresh", action="store_true")
    ap.add_argument("--out", type=Path)
    ap.add_argument("--open", action="store_true")
    args = ap.parse_args(argv)
    root = args.root.resolve()
    sprint = args.sprint or sprint_from_branch(git(root, "branch", "--show-current"))
    if args.refresh and not refresh(root, sprint):
        print("refresh failed: a test or analysis tool could not run (see output above)")
        return 2
    d = collect(root, sprint)
    out = (args.out or root / "build" / "dashboard" / sprint).resolve()
    write(out, render_all(d), d.levels)
    gs = goals(d)
    for g in gs:
        print(f"  [{ {'ok': 'OK  ', 'fail': 'FAIL', 'na': 'N/A '}[g.state] }] {g.label}: {g.value} ({g.detail})")
    met = sum(g.state == "ok" for g in gs)
    print(f"\n{met}/{len(gs)} targets met -> {out / 'index.html'}")
    if args.open:
        webbrowser.open((out / "index.html").as_uri())
    return 0 if met == len(gs) else 1


if __name__ == "__main__":
    sys.exit(main())
