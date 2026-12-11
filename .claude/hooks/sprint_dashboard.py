#!/usr/bin/env python3
"""Claude Code PostToolUse hook (Write|Edit): sprint-end dashboard (CLAUDE.md 1.4).

When Confirm.md gains a new "## SPRINT-nn 확인" record, i.e. the sprint has been confirmed by
the user, build the quality dashboard of that sprint from the results in build/ and open it
in the default browser. Each sprint opens once (last one kept in build/dashboard/.confirmed).

- Another file edited, or no new sprint record -> nothing to do
- The dashboard fails                          -> not blocked, the user is warned
The full rerun of tests and analysis (--refresh) belongs to the confirmation request step,
not to this hook, so the hook stays fast.
"""
from __future__ import annotations

import json
import os
import re
import subprocess
import sys
from pathlib import Path


def emit(obj: dict) -> int:
    """Print the hook's JSON answer; always exit 0 (never blocks)."""
    print(json.dumps(obj, ensure_ascii=False))
    return 0


def main() -> int:
    """Run the hook."""
    try:
        event = json.load(sys.stdin)
    except (json.JSONDecodeError, ValueError):
        return 0
    path = (event.get("tool_input") or {}).get("file_path", "")
    if Path(path).name != "Confirm.md":
        return 0
    root = Path(os.environ.get("CLAUDE_PROJECT_DIR") or Path(__file__).resolve().parents[2])
    text = (root / "Confirm.md").read_text(encoding="utf-8") if (root / "Confirm.md").is_file() else ""
    sprints = re.findall(r"^## (SPRINT-\d{2}) 확인\s*$", text, re.M)
    if not sprints:
        return 0
    sprint = sprints[-1]
    marker = root / "build" / "dashboard" / ".confirmed"
    if marker.is_file() and marker.read_text(encoding="utf-8").strip() == sprint:
        return 0
    r = subprocess.run([sys.executable, str(root / "tools" / "dashboard" / "dashboard.py"),
                        "--sprint", sprint, "--open"], capture_output=True, text=True,
                       encoding="utf-8", errors="replace")
    if r.returncode not in (0, 1):
        return emit({"systemMessage": f"스프린트 대시보드 생성 실패 ({sprint}): {r.stderr.strip()[-300:]}"})
    marker.parent.mkdir(parents=True, exist_ok=True)
    marker.write_text(sprint + "\n", encoding="utf-8")
    summary = (r.stdout.strip().splitlines() or [""])[-1]
    return emit({"systemMessage": f"{sprint} 확인 기록됨: 품질 대시보드를 열었습니다. {summary}"})


if __name__ == "__main__":
    sys.exit(main())
