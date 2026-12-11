"""Collect test, coverage and static analysis results from build/ for the dashboard.

Inputs (written by the project tools, CLAUDE.md 4.1):
  build/<kind>/results/*.xml          Google Test JUnit XML      (run_tests.py)
  build/<kind>/report/coverage.json   llvm-cov export summary    (run_tests.py)
  build/system/report/summary.md      requirement coverage rows  (run_tests.py system)
  build/quality/cppcheck.txt          Cppcheck, gcc template     (quality_gate.py)
  build/quality/lizard_functions.csv  Lizard, every function     (quality_gate.py)
  build/quality/cloc.json             CLOC by file               (quality_gate.py)
Targets are those of CLAUDE.md 1.2 and 2.1-2.4.
"""
from __future__ import annotations

import csv
import io
import json
import os
import re
import shutil
import subprocess
import xml.etree.ElementTree as ET
from dataclasses import dataclass, field
from datetime import datetime, timezone
from pathlib import Path

LEVELS = (("tdd", "TDD 테스트"), ("unit", "단위 테스트"),
          ("integration", "통합 테스트"), ("system", "시스템 테스트"))
COV_METRICS = (("lines", "라인"), ("branches", "브랜치"), ("functions", "함수"), ("mcdc", "MC/DC"))
# CLAUDE.md 2.1 coverage targets (percent) per level; success rate 100% for every level
# (TDD: "TDD 테스트 통과" is the end condition of stage 4, CLAUDE.md 1.2).
COVERAGE_TARGETS = {"unit": {"mcdc": 100.0}, "integration": {"functions": 100.0}}
SUCCESS_TARGET = 100.0
REQUIREMENT_TARGET = 100.0
LIZARD_MAX_LENGTH = 50       # CLAUDE.md 2.3
LIZARD_MAX_CCN = 10
MIN_COMMENT_RATIO = 20.0     # CLAUDE.md 2.4
CPPCHECK_SEVERITIES = ("error", "warning", "style", "performance", "portability")


@dataclass
class Ratio:
    """A covered/total pair."""
    covered: int
    total: int

    @property
    def pct(self) -> float | None:
        """Percentage, or None when nothing was measured."""
        return 100.0 * self.covered / self.total if self.total else None


@dataclass
class TestCase:
    """One executed Google Test case."""
    suite: str
    name: str
    file: str
    line: int
    status: str          # passed | failed | skipped
    time: float
    message: str = ""


@dataclass
class TestFile:
    """Test results of one test source file."""
    name: str
    tests: int = 0
    passed: int = 0
    failed: int = 0
    skipped: int = 0
    time: float = 0.0


@dataclass
class Level:
    """Results of one test level (TDD, unit, integration, system)."""
    kind: str
    label: str
    available: bool = False
    cases: list[TestCase] = field(default_factory=list)
    coverage: dict[str, dict[str, Ratio]] = field(default_factory=dict)
    totals: dict[str, Ratio] = field(default_factory=dict)
    requirements: Ratio | None = None
    requirements_all: Ratio | None = None
    run_at: str = ""
    html_report: Path | None = None   # llvm-cov HTML report folder, copied into the dashboard

    @property
    def success(self) -> Ratio:
        """Passed over executed (skipped cases are not executed)."""
        run = [c for c in self.cases if c.status != "skipped"]
        return Ratio(sum(c.status == "passed" for c in run), len(run))

    def metric(self, key: str) -> Ratio | None:
        """Success rate or a coverage total by key."""
        return self.success if key == "success" else self.totals.get(key)

    def files(self) -> list[TestFile]:
        """Results grouped by test source file, in file name order."""
        groups: dict[str, TestFile] = {}
        for c in self.cases:
            g = groups.setdefault(c.file, TestFile(c.file))
            g.tests += 1
            g.time += c.time
            setattr(g, c.status, getattr(g, c.status) + 1)
        return [groups[k] for k in sorted(groups)]


@dataclass
class Finding:
    """One Cppcheck finding."""
    file: str
    line: int
    severity: str
    rule: str
    message: str


@dataclass
class Function:
    """One function measured by Lizard."""
    file: str
    name: str
    start: int
    end: int
    nloc: int
    ccn: int
    length: int
    params: int

    @property
    def ccn_ok(self) -> bool:
        """Cyclomatic complexity within the limit."""
        return self.ccn <= LIZARD_MAX_CCN

    @property
    def length_ok(self) -> bool:
        """Function length within the limit."""
        return self.length <= LIZARD_MAX_LENGTH


@dataclass
class CommentFile:
    """CLOC counts of one source file."""
    file: str
    code: int
    comment: int
    blank: int

    @property
    def ratio(self) -> float:
        """Comment ratio = comment / (code + comment), CLAUDE.md 2.4."""
        total = self.code + self.comment
        return 100.0 * self.comment / total if total else 100.0


@dataclass
class Quality:
    """Static analysis, metric and comment results."""
    source_files: list[str] = field(default_factory=list)
    cppcheck: list[Finding] | None = None
    functions: list[Function] | None = None
    comments: list[CommentFile] | None = None


@dataclass
class Goal:
    """One target shown in the status strip."""
    label: str
    value: str
    detail: str
    state: str           # ok | fail | na
    href: str
    group: str = "test"  # test | quality


@dataclass
class Dashboard:
    """Everything the pages show."""
    sprint: str
    branch: str
    commit: str
    generated: str
    levels: list[Level]
    quality: Quality


def rel_path(path: str) -> str:
    """Repository-relative path from an absolute path (Docker /work, Jenkins workspace or host)."""
    p = path.replace("\\", "/")
    m = re.search(r"(?:^|/)((?:src|test)/.+)$", p)
    return m.group(1) if m and (p.startswith("/") or re.match(r"^[A-Za-z]:/", p)) else p


def parse_junit(text: str) -> list[TestCase]:
    """Test cases of one Google Test JUnit XML document."""
    cases = []
    for tc in ET.fromstring(text).iter("testcase"):
        failure = tc.find("failure")
        if failure is None:
            failure = tc.find("error")
        skipped = tc.find("skipped") is not None or tc.get("status") == "notrun" \
            or tc.get("result") == "skipped"
        status = "failed" if failure is not None else ("skipped" if skipped else "passed")
        message = (failure.get("message") or failure.text or "") if failure is not None else ""
        cases.append(TestCase(tc.get("classname", ""), tc.get("name", ""), rel_path(tc.get("file", "")),
                              int(tc.get("line", "0") or 0), status, float(tc.get("time", "0") or 0),
                              message.strip()))
    return cases


def parse_coverage(text: str) -> tuple[dict[str, dict[str, Ratio]], dict[str, Ratio]]:
    """Per-file and total coverage from `llvm-cov export -summary-only` JSON."""
    data = json.loads(text)["data"][0]

    def pick(summary: dict) -> dict[str, Ratio]:
        return {k: Ratio(int(summary[k]["covered"]), int(summary[k]["count"]))
                for k, _ in COV_METRICS if k in summary}

    files = {rel_path(f["filename"]): pick(f["summary"]) for f in data.get("files", [])}
    return dict(sorted(files.items())), pick(data.get("totals", {}))


def parse_requirements(summary_md: str) -> tuple[Ratio | None, Ratio | None]:
    """(judged scope, whole SRS) requirement coverage rows of a system summary.md."""
    def row(name: str) -> Ratio | None:
        m = re.search(rf"^\| {re.escape(name)} \| [^|]*\| (\d+)/(\d+) \|", summary_md, re.M)
        return Ratio(int(m.group(1)), int(m.group(2))) if m else None
    scope = row("requirements")
    whole = row("requirements (whole SRS)")
    return scope, (whole if whole else scope)


def local_time(stamp: str) -> str:
    """Google Test timestamp written in the Docker container (UTC) as local 'YYYY-MM-DD HH:MM'."""
    try:
        t = datetime.fromisoformat(stamp).replace(tzinfo=timezone.utc).astimezone()
        return t.strftime("%Y-%m-%d %H:%M")
    except ValueError:
        return stamp[:16].replace("T", " ")


def collect_level(build: Path, kind: str, label: str) -> Level:
    """Read one level's results; available is False when it has not been run."""
    lv = Level(kind, label)
    xmls = sorted((build / kind / "results").glob("*.xml"))
    for x in xmls:
        lv.cases += parse_junit(x.read_text(encoding="utf-8"))
        m = re.search(r'timestamp="([^"]+)"', x.read_text(encoding="utf-8"))
        lv.run_at = max(lv.run_at, local_time(m.group(1))) if m else lv.run_at
    cov = build / kind / "report" / "coverage.json"
    if cov.is_file():
        lv.coverage, lv.totals = parse_coverage(cov.read_text(encoding="utf-8"))
    summary = build / kind / "report" / "summary.md"
    if kind == "system" and summary.is_file():
        lv.requirements, lv.requirements_all = parse_requirements(summary.read_text(encoding="utf-8"))
    html = build / kind / "report" / "html"
    lv.html_report = html if (html / "index.html").is_file() else None
    lv.available = bool(xmls)
    return lv


def parse_cppcheck(text: str) -> list[Finding]:
    """Findings of Cppcheck output in the gcc template."""
    out = []
    for ln in text.splitlines():
        m = re.match(r"^(.+?):(\d+):\d+: (\w+): (.*?)(?: \[([\w-]+)\])?$", ln.strip())
        if m and m.group(3) in CPPCHECK_SEVERITIES:
            out.append(Finding(rel_path(m.group(1)), int(m.group(2)), m.group(3), m.group(5) or "", m.group(4)))
    return out


def parse_lizard_csv(text: str) -> list[Function]:
    """Functions of `lizard --csv` (NLOC, CCN, token, PARAM, length, location, file, function, ...)."""
    out = []
    for row in csv.reader(io.StringIO(text)):
        if len(row) < 11 or not row[0].strip().isdigit():
            continue
        out.append(Function(rel_path(row[6]), row[7], int(row[9]), int(row[10]), int(row[0]),
                            int(row[1]), int(row[4]), int(row[3])))
    return sorted(out, key=lambda f: (f.file, f.start))


def parse_cloc(text: str) -> list[CommentFile]:
    """Per-file counts of `cloc --by-file --json`."""
    data = json.loads(text or "{}")
    return sorted((CommentFile(rel_path(k), v["code"], v["comment"], v["blank"])
                   for k, v in data.items() if k not in ("header", "SUM")), key=lambda c: c.file)


def collect_quality(root: Path) -> Quality:
    """Read build/quality; a missing log leaves its field None."""
    q = Quality()
    src = root / "src"
    q.source_files = sorted(p.relative_to(root).as_posix() for p in src.rglob("*")
                            if p.suffix in (".c", ".h")) if src.is_dir() else []
    qd = root / "build" / "quality"
    if (qd / "cppcheck.txt").is_file():
        q.cppcheck = parse_cppcheck((qd / "cppcheck.txt").read_text(encoding="utf-8"))
    if (qd / "lizard_functions.csv").is_file():
        q.functions = parse_lizard_csv((qd / "lizard_functions.csv").read_text(encoding="utf-8"))
    if (qd / "cloc.json").is_file():
        q.comments = parse_cloc((qd / "cloc.json").read_text(encoding="utf-8"))
    return q


def git(root: Path, *args: str) -> str:
    """Output of a git command, or '' when git is unavailable."""
    exe = shutil.which("git") or "C:/Program Files/Git/cmd/git.exe"
    try:
        r = subprocess.run([exe, "-C", str(root), *args], capture_output=True, text=True, timeout=20)
        return r.stdout.strip() if r.returncode == 0 else ""
    except OSError:
        return ""


def sprint_from_branch(branch: str) -> str:
    """SPRINT-nn from feature/sprint-nn-<topic>; otherwise the last part of the branch name."""
    m = re.search(r"sprint-(\d+)", branch)
    if m:
        return f"SPRINT-{int(m.group(1)):02d}"
    return re.sub(r"[^\w.-]", "_", branch.split("/")[-1]) or "local"


def collect(root: Path, sprint: str | None = None) -> Dashboard:
    """Collect every result under root/build."""
    branch = git(root, "branch", "--show-current") or os.environ.get("BRANCH_NAME", "")
    commit = git(root, "rev-parse", "--short", "HEAD") or os.environ.get("GIT_COMMIT", "")[:7]
    return Dashboard(sprint or sprint_from_branch(branch), branch, commit,
                     datetime.now().strftime("%Y-%m-%d %H:%M"),
                     [collect_level(root / "build", k, label) for k, label in LEVELS], collect_quality(root))


def pct_text(value: float | None) -> str:
    """'100%', '98.6%' or '–'."""
    if value is None:
        return "–"
    return f"{value:.0f}%" if abs(value - round(value)) < 0.05 else f"{value:.1f}%"


def _ratio_goal(label: str, r: Ratio | None, target: float, href: str, available: bool) -> Goal:
    """Goal for a percentage target."""
    if not available or r is None or r.pct is None:
        return Goal(label, "–", f"목표 {pct_text(target)}", "na", href)
    return Goal(label, pct_text(r.pct), f"{r.covered:,}/{r.total:,} · 목표 {pct_text(target)}",
                "ok" if r.pct >= target else "fail", href)


def _count_goal(label: str, items: list | None, bad: int, detail: str, href: str, group: str) -> Goal:
    """Goal for 'zero violations'."""
    if items is None:
        return Goal(label, "–", detail, "na", href, group)
    return Goal(label, f"{bad:,}건", detail, "ok" if bad == 0 else "fail", href, group)


def goals(d: Dashboard) -> list[Goal]:
    """Every target of CLAUDE.md 1.2 and 2.1-2.4 with its state."""
    out: list[Goal] = []
    for lv in d.levels:
        short = lv.label.replace(" 테스트", "")
        out.append(_ratio_goal(f"{short} 성공률", lv.success, SUCCESS_TARGET, f"{lv.kind}.html", lv.available))
        for key, target in COVERAGE_TARGETS.get(lv.kind, {}).items():
            name = dict(COV_METRICS)[key]
            out.append(_ratio_goal(f"{short} {name}" + ("" if key == "mcdc" else " 커버리지"), lv.totals.get(key), target,
                                   f"{lv.kind}.html", lv.available and key in lv.totals))
        if lv.kind == "system":
            out.append(_ratio_goal("요구사항 커버리지", lv.requirements, REQUIREMENT_TARGET,
                                   "system.html", lv.available and lv.requirements is not None))
    q = d.quality
    cpp = q.cppcheck
    out.append(_count_goal("Cppcheck 위반", cpp, len(cpp or []), f"파일 {len(q.source_files)}개 · 목표 0건",
                           "cppcheck.html", "quality"))
    fn = q.functions
    out.append(_count_goal("순환 복잡도 위반", fn, sum(not f.ccn_ok for f in fn or []),
                           f"CCN ≤ {LIZARD_MAX_CCN} · 함수 {len(fn or [])}개", "lizard.html", "quality"))
    out.append(_count_goal("함수 길이 위반", fn, sum(not f.length_ok for f in fn or []),
                           f"{LIZARD_MAX_LENGTH}라인 이하 · 함수 {len(fn or [])}개", "lizard.html", "quality"))
    cm = q.comments
    if cm:
        low = min(c.ratio for c in cm)
        out.append(Goal("주석률 (파일별 최저)", pct_text(low), f"전체 {pct_text(overall_comment_ratio(cm))} · 목표 {pct_text(MIN_COMMENT_RATIO)} 이상",
                        "ok" if low >= MIN_COMMENT_RATIO else "fail", "cloc.html", "quality"))
    else:
        out.append(Goal("주석률 (파일별 최저)", "–", f"목표 {pct_text(MIN_COMMENT_RATIO)} 이상", "na", "cloc.html", "quality"))
    return out


def overall_comment_ratio(files: list[CommentFile]) -> float:
    """Comment ratio over all files."""
    code = sum(c.code for c in files)
    comment = sum(c.comment for c in files)
    return 100.0 * comment / (code + comment) if code + comment else 100.0
