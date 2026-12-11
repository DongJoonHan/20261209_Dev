"""Convert the project's test and quality results for the Jenkins JUnit and Warnings NG plugins.

Usage (in the claudecodeclang image or on the host, after run_tests.py and quality_gate.py):
  python3 tools/ci/ci_reports.py [--root .] [--out build/ci]

Writes
  build/ci/junit/<kind>_<name>.xml  Google Test XML of every level, with the level as the
                                    package (classname "unit.Arbiter"), so TDD, unit, integration
                                    and system cases with the same suite name stay apart in Jenkins
  build/ci/issues/lizard.json       functions over the Lizard limits (CLAUDE.md 2.3)
  build/ci/issues/cloc.json         files below the comment ratio (CLAUDE.md 2.4)
  build/ci/issues/coding-rules.json violations of quality_check.py (CR-02..04, DOC-01)
The issues files use the Warnings NG native JSON format (tool: issues(pattern: ...)).
Cppcheck needs no conversion: Warnings NG reads build/quality/cppcheck.xml directly.
Exit code: 0 (an empty list is still written when a tool has no findings).
"""
from __future__ import annotations

import argparse
import json
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "dashboard"))

from collect import (LEVELS, LIZARD_MAX_CCN, LIZARD_MAX_LENGTH, MIN_COMMENT_RATIO,  # noqa: E402
                     parse_cloc, parse_lizard_csv, rel_path)


def junit(root: Path, out: Path) -> int:
    """Copy every level's JUnit XML with the level prefixed to the class names; return the file count."""
    out.mkdir(parents=True, exist_ok=True)
    count = 0
    for kind, _ in LEVELS:
        for src in sorted((root / "build" / kind / "results").glob("*.xml")):
            tree = ET.parse(src)
            for tc in tree.iter("testcase"):
                tc.set("classname", f"{kind}.{tc.get('classname', '')}")
                if tc.get("file"):
                    tc.set("file", rel_path(tc.get("file")))
            for ts in tree.iter("testsuite"):
                ts.set("name", f"{kind}.{ts.get('name', '')}")
            tree.write(out / f"{kind}_{src.stem}.xml", encoding="UTF-8", xml_declaration=True)
            count += 1
    return count


def issue(file: str, line: int, severity: str, category: str, typ: str, message: str) -> dict:
    """One Warnings NG native issue."""
    return {"fileName": file, "lineStart": line, "severity": severity, "category": category,
            "type": typ, "message": message}


def lizard_issues(root: Path) -> list[dict]:
    """Functions over the length or complexity limit."""
    path = root / "build" / "quality" / "lizard_functions.csv"
    out = []
    for f in parse_lizard_csv(path.read_text(encoding="utf-8")) if path.is_file() else []:
        if not f.ccn_ok:
            out.append(issue(f.file, f.start, "ERROR", "Lizard", "CCN",
                             f"{f.name}: cyclomatic complexity {f.ccn} > {LIZARD_MAX_CCN}"))
        if not f.length_ok:
            out.append(issue(f.file, f.start, "ERROR", "Lizard", "LENGTH",
                             f"{f.name}: function length {f.length} lines > {LIZARD_MAX_LENGTH}"))
    return out


def cloc_issues(root: Path) -> list[dict]:
    """Files whose comment ratio is below the minimum."""
    path = root / "build" / "quality" / "cloc.json"
    files = parse_cloc(path.read_text(encoding="utf-8")) if path.is_file() else []
    return [issue(c.file, 1, "ERROR", "CLOC", "COMMENT_RATIO",
                  f"comment ratio {c.ratio:.1f}% < {MIN_COMMENT_RATIO:.0f}% "
                  f"(comment {c.comment}, code {c.code})")
            for c in files if c.ratio < MIN_COMMENT_RATIO]


def coding_rule_issues(root: Path) -> list[dict]:
    """Violations listed by quality_check.py ('  CR-02 src/a.c:12: message')."""
    path = root / "build" / "quality" / "quality_check.txt"
    text = path.read_text(encoding="utf-8") if path.is_file() else ""
    out = []
    for m in re.finditer(r"^\s+([A-Z]+-\d+) (.+?):(\d+): (.*)$", text, re.M):
        out.append(issue(rel_path(m.group(2)), int(m.group(3)), "ERROR", "Coding rules", m.group(1), m.group(4)))
    return out


def main(argv: list[str] | None = None) -> int:
    """Write all CI report files."""
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--root", type=Path, default=Path("."))
    ap.add_argument("--out", type=Path)
    args = ap.parse_args(argv)
    root = args.root.resolve()
    out = (args.out or root / "build" / "ci").resolve()
    n = junit(root, out / "junit")
    (out / "issues").mkdir(parents=True, exist_ok=True)
    counts = {}
    for name, items in (("lizard", lizard_issues(root)), ("cloc", cloc_issues(root)),
                        ("coding-rules", coding_rule_issues(root))):
        (out / "issues" / f"{name}.json").write_text(json.dumps({"issues": items}, ensure_ascii=False, indent=1),
                                                    encoding="utf-8")
        counts[name] = len(items)
    print(f"junit files {n}; issues " + ", ".join(f"{k} {v}" for k, v in counts.items()) + f" -> {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
