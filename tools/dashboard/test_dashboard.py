"""Tests of the dashboard: parsers, target judgement and HTML structure.

Run: python -m unittest discover -s tools/dashboard -v
"""
from __future__ import annotations

import json
import sys
import tempfile
import unittest
from html.parser import HTMLParser
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import collect as c  # noqa: E402
import dashboard  # noqa: E402
from render import render_all  # noqa: E402

JUNIT = """<?xml version="1.0" encoding="UTF-8"?>
<testsuites tests="3" failures="1" name="AllTests">
  <testsuite name="Arbiter" tests="3" failures="1" timestamp="2026-12-11T06:00:00.000">
    <testcase name="Ok" file="/work/test/unit/test_a.cpp" line="10" status="run" result="completed" time="0.002" classname="Arbiter" />
    <testcase name="Bad" file="/work/test/unit/test_a.cpp" line="20" status="run" result="completed" time="0.001" classname="Arbiter">
      <failure message="Expected equality" type=""><![CDATA[a != b]]></failure>
    </testcase>
    <testcase name="DISABLED_Skip" file="/work/test/unit/test_b.cpp" line="5" status="notrun" result="suppressed" time="0" classname="Arbiter" />
  </testsuite>
</testsuites>
"""

COVERAGE = {"data": [{"files": [
    {"filename": "/work/src/arbiter/arbiter.c", "summary": {
        "lines": {"count": 10, "covered": 9}, "branches": {"count": 4, "covered": 4},
        "functions": {"count": 2, "covered": 2}, "mcdc": {"count": 4, "covered": 3}}}],
    "totals": {"lines": {"count": 10, "covered": 9}, "branches": {"count": 4, "covered": 4},
               "functions": {"count": 2, "covered": 2}, "mcdc": {"count": 4, "covered": 3}}}]}

SUMMARY = """| metric | result | covered/total | target | verdict |
| requirements | 100.00% | 17/17 | 100% | OK |
| requirements (whole SRS) | 29.82% | 17/57 |  | info |
"""

LIZARD = ('10,3,44,2,12,"F@31-42@src/a.c","src/a.c","F","F( int x)",31,42\n'
          '40,11,300,2,55,"G@50-104@src/a.c","src/a.c","G","G( void)",50,104\n')

CLOC = {"header": {}, "src/a.c": {"blank": 1, "comment": 10, "code": 30, "language": "C"},
        "src/b.h": {"blank": 1, "comment": 1, "code": 9, "language": "C/C++ Header"}, "SUM": {}}


class ParserTest(unittest.TestCase):
    """Each input format."""

    def test_junit_states_and_paths(self) -> None:
        cases = c.parse_junit(JUNIT)
        self.assertEqual(["passed", "failed", "skipped"], [x.status for x in cases])
        self.assertEqual("test/unit/test_a.cpp", cases[0].file)
        self.assertEqual("Expected equality", cases[1].message)

    def test_success_excludes_skipped(self) -> None:
        lv = c.Level("unit", "단위 테스트", True, c.parse_junit(JUNIT))
        self.assertEqual((1, 2), (lv.success.covered, lv.success.total))
        files = lv.files()
        self.assertEqual(["test/unit/test_a.cpp", "test/unit/test_b.cpp"], [f.name for f in files])
        self.assertEqual((2, 1, 1, 0), (files[0].tests, files[0].passed, files[0].failed, files[0].skipped))

    def test_coverage_per_file_and_total(self) -> None:
        files, totals = c.parse_coverage(json.dumps(COVERAGE))
        self.assertEqual(["src/arbiter/arbiter.c"], list(files))
        self.assertAlmostEqual(75.0, files["src/arbiter/arbiter.c"]["mcdc"].pct)
        self.assertEqual(90.0, totals["lines"].pct)

    def test_requirements_scope_and_whole(self) -> None:
        scope, whole = c.parse_requirements(SUMMARY)
        self.assertEqual((17, 17), (scope.covered, scope.total))
        self.assertEqual((17, 57), (whole.covered, whole.total))

    def test_cppcheck_only_rule_severities(self) -> None:
        text = ("src/a.c:12:5: style: The scope of the variable 'i' can be reduced. [variableScope]\n"
                "nofile:0:0: information: Too many #ifdef configurations [toomanyconfigs]\n")
        found = c.parse_cppcheck(text)
        self.assertEqual(1, len(found))
        self.assertEqual(("src/a.c", 12, "style", "variableScope"),
                         (found[0].file, found[0].line, found[0].severity, found[0].rule))

    def test_lizard_limits(self) -> None:
        fs = c.parse_lizard_csv(LIZARD)
        self.assertEqual([(True, True), (False, False)], [(f.ccn_ok, f.length_ok) for f in fs])

    def test_lizard_limit_values_are_inclusive(self) -> None:
        f = c.Function("a.c", "F", 1, 50, 40, c.LIZARD_MAX_CCN, c.LIZARD_MAX_LENGTH, 1)
        self.assertTrue(f.ccn_ok and f.length_ok)

    def test_cloc_ratio(self) -> None:
        files = c.parse_cloc(json.dumps(CLOC))
        self.assertEqual([25.0, 10.0], [f.ratio for f in files])
        self.assertAlmostEqual(22.0, c.overall_comment_ratio(files))

    def test_rel_path_from_any_root(self) -> None:
        for p in ("/work/src/a/b.c", "/var/jenkins_home/workspace/20261209_Dev_develop/src/a/b.c",
                  "D:\\Childlock\\20261209_Dev\\src\\a\\b.c", "src/a/b.c"):
            self.assertEqual("src/a/b.c", c.rel_path(p), p)
        self.assertEqual("test/unit/t.cpp", c.rel_path("/var/jenkins_home/workspace/x/test/unit/t.cpp"))

    def test_sprint_label_from_branch(self) -> None:
        self.assertEqual("SPRINT-02", c.sprint_from_branch("feature/sprint-02-safety"))
        self.assertEqual("develop", c.sprint_from_branch("develop"))
        self.assertEqual("jenkins-ci", c.sprint_from_branch("feature/jenkins-ci"))
        self.assertEqual("local", c.sprint_from_branch(""))

    def test_local_time_converts_utc(self) -> None:
        self.assertRegex(c.local_time("2026-12-11T06:00:00.000"), r"^2026-12-1\d \d\d:00$")


def make_tree(root: Path, failing: bool) -> None:
    """A repository tree with results for every level and the quality logs."""
    for kind, _ in c.LEVELS:
        (root / "build" / kind / "results").mkdir(parents=True)
        (root / "build" / kind / "report").mkdir(parents=True)
        xml = JUNIT if failing else JUNIT.replace('<failure message="Expected equality" type=""><![CDATA[a != b]]></failure>', "")
        (root / "build" / kind / "results" / f"{kind}_A.xml").write_text(xml, encoding="utf-8")
        cov = json.loads(json.dumps(COVERAGE))
        if not failing:
            for part in (cov["data"][0]["files"][0]["summary"], cov["data"][0]["totals"]):
                part["mcdc"]["covered"] = 4
        (root / "build" / kind / "report" / "coverage.json").write_text(json.dumps(cov), encoding="utf-8")
    (root / "build" / "system" / "report" / "summary.md").write_text(SUMMARY, encoding="utf-8")
    q = root / "build" / "quality"
    q.mkdir(parents=True)
    (q / "cppcheck.txt").write_text("src/a.c:3:1: warning: x [y]\n" if failing else "", encoding="utf-8")
    (q / "lizard_functions.csv").write_text(LIZARD if failing else LIZARD.splitlines()[0] + "\n", encoding="utf-8")
    (q / "cloc.json").write_text(json.dumps(CLOC if failing else {"src/a.c": CLOC["src/a.c"]}), encoding="utf-8")
    (root / "src").mkdir()
    (root / "src" / "a.c").write_text("int a;\n", encoding="utf-8")


class GoalTest(unittest.TestCase):
    """Target judgement."""

    def test_all_met(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            make_tree(Path(tmp), failing=False)
            gs = c.goals(c.collect(Path(tmp), "SPRINT-99"))
            self.assertEqual(11, len(gs))
            self.assertEqual({"ok"}, {g.state for g in gs}, [g for g in gs if g.state != "ok"])

    def test_each_failure_is_reported(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            make_tree(Path(tmp), failing=True)
            states = {g.label: g.state for g in c.goals(c.collect(Path(tmp), "SPRINT-99"))}
            for label in ("TDD 성공률", "단위 성공률", "단위 MC/DC", "통합 성공률", "시스템 성공률",
                          "Cppcheck 위반", "순환 복잡도 위반", "함수 길이 위반", "주석률 (파일별 최저)"):
                self.assertEqual("fail", states[label], label)
            self.assertEqual("ok", states["통합 함수 커버리지"])

    def test_missing_results_are_not_met(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            gs = c.goals(c.collect(Path(tmp), "SPRINT-99"))
            self.assertEqual({"na"}, {g.state for g in gs})


class StructureCheck(HTMLParser):
    """Checks tag balance, required document parts and accessible chart marks."""
    VOID = {"meta", "link", "br", "img", "input", "hr", "line", "circle", "rect", "path"}

    def __init__(self) -> None:
        super().__init__()
        self.stack: list[str] = []
        self.errors: list[str] = []
        self.seen: set[str] = set()
        self.ids: set[str] = set()

    def handle_starttag(self, tag: str, attrs: list) -> None:
        a = dict(attrs)
        self.seen.add(tag)
        if a.get("id"):
            if a["id"] in self.ids:
                self.errors.append(f"duplicate id {a['id']}")
            self.ids.add(a["id"])
        if tag == "html" and a.get("lang") != "ko":
            self.errors.append("html lang")
        if "data-tip" in a and not a.get("aria-label"):
            self.errors.append("chart mark without aria-label")
        if tag not in self.VOID:
            self.stack.append(tag)

    def handle_startendtag(self, tag: str, attrs: list) -> None:
        self.seen.add(tag)

    def handle_endtag(self, tag: str) -> None:
        if tag in self.VOID:
            return
        if not self.stack or self.stack[-1] != tag:
            self.errors.append(f"unbalanced </{tag}> (open: {self.stack[-3:]})")
        else:
            self.stack.pop()


class HtmlTest(unittest.TestCase):
    """Every page is a complete, balanced HTML5 document."""

    def check_pages(self, failing: bool) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            make_tree(Path(tmp), failing)
            pages = render_all(c.collect(Path(tmp), "SPRINT-99"))
            self.assertEqual({"index.html", "tdd.html", "unit.html", "integration.html", "system.html",
                              "cppcheck.html", "lizard.html", "cloc.html"}, set(pages))
            for name, html in pages.items():
                self.assertTrue(html.startswith("<!DOCTYPE html>\n<html lang=\"ko\">"), name)
                chk = StructureCheck()
                chk.feed(html)
                self.assertEqual([], chk.errors, name)
                self.assertEqual([], chk.stack, name)
                self.assertTrue({"title", "main", "nav", "header"} <= chk.seen, name)

    def test_pages_all_met(self) -> None:
        self.check_pages(failing=False)

    def test_pages_with_failures(self) -> None:
        self.check_pages(failing=True)

    def test_no_external_resources(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            make_tree(Path(tmp), failing=True)
            for html in render_all(c.collect(Path(tmp), "SPRINT-99")).values():
                self.assertNotIn("http://", html)
                self.assertNotIn("https://", html)

    def test_main_writes_pages_and_exit_code(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            make_tree(Path(tmp), failing=True)
            out = Path(tmp) / "out"
            rc = dashboard.main(["--root", tmp, "--sprint", "SPRINT-99", "--out", str(out)])
            self.assertEqual(1, rc)
            self.assertTrue((out / "index.html").is_file())
            self.assertTrue((out / "assets" / "style.css").is_file())


if __name__ == "__main__":
    unittest.main()
