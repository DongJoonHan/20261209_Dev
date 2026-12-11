"""Tests of the Jenkins report converter.

Run: python -m unittest discover -s tools/ci -v
"""
from __future__ import annotations

import json
import shutil
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(HERE.parent / "dashboard"))

import ci_reports  # noqa: E402
import test_dashboard as fixtures  # noqa: E402


class CiReportsTest(unittest.TestCase):
    """JUnit prefixing and Warnings NG issues."""

    def build(self, failing: bool) -> tuple[Path, Path]:
        tmp = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, tmp, True)
        fixtures.make_tree(tmp, failing)
        (tmp / "build" / "quality" / "quality_check.txt").write_text(
            "Checked 1 files. Violations: 1\n  CR-02 /work/src/a.c:7: function has 2 return statements\n"
            if failing else "Checked 1 files. Violations: 0\n", encoding="utf-8")
        self.assertEqual(0, ci_reports.main(["--root", str(tmp)]))
        return tmp, tmp / "build" / "ci"

    def issues(self, out: Path, name: str) -> list[dict]:
        return json.loads((out / "issues" / f"{name}.json").read_text(encoding="utf-8"))["issues"]

    def test_junit_classnames_prefixed_per_level(self) -> None:
        _, out = self.build(failing=True)
        files = sorted(p.name for p in (out / "junit").glob("*.xml"))
        self.assertEqual(["integration_integration_A.xml", "system_system_A.xml", "tdd_tdd_A.xml",
                          "unit_unit_A.xml"], files)
        tree = ET.parse(out / "junit" / "unit_unit_A.xml")
        classes = {tc.get("classname") for tc in tree.iter("testcase")}
        self.assertEqual({"unit.Arbiter"}, classes)
        self.assertEqual(1, sum(1 for tc in tree.iter("testcase") if tc.find("failure") is not None))
        self.assertEqual("test/unit/test_a.cpp", next(tree.iter("testcase")).get("file"))

    def test_violations_become_issues(self) -> None:
        _, out = self.build(failing=True)
        self.assertEqual({("CCN", 50), ("LENGTH", 50)},
                         {(i["type"], i["lineStart"]) for i in self.issues(out, "lizard")})
        cloc = self.issues(out, "cloc")
        self.assertEqual(["src/b.h"], [i["fileName"] for i in cloc])
        rules = self.issues(out, "coding-rules")
        self.assertEqual([("src/a.c", 7, "CR-02")], [(i["fileName"], i["lineStart"], i["type"]) for i in rules])

    def test_clean_results_give_empty_lists(self) -> None:
        _, out = self.build(failing=False)
        for name in ("lizard", "cloc", "coding-rules"):
            self.assertEqual([], self.issues(out, name), name)


if __name__ == "__main__":
    unittest.main()
