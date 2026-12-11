#!/usr/bin/env python3
"""Claude Code Stop hook: Lizard gate for src/ (CLAUDE.md 2.3).

When Claude finishes a turn and C sources under src/ changed since the last
passing check, run Lizard (function length <= 50, CCN <= 10) inside the
claudecodeclang image. On violations the stop is blocked and the findings are
returned to Claude, so implementation cannot end until they are fixed.

- No C files under src/          -> nothing to check
- Sources unchanged since a pass -> skipped (fingerprint in build/.lizard_ok)
- Docker or image unavailable    -> not blocked, the user is warned instead
"""
from __future__ import annotations

import hashlib
import json
import os
import subprocess
import sys
from pathlib import Path

IMAGE = "claudecodeclang"
LIZARD = ["lizard", "-l", "c", "-L", "50", "-C", "10", "-w", "src"]


def emit(obj: dict) -> int:
    """Print the hook's JSON answer and return the exit code (always 0 for JSON answers)."""
    print(json.dumps(obj, ensure_ascii=False))
    return 0


def fingerprint(files: list[Path]) -> str:
    """Hash of path, size and mtime of every source file."""
    h = hashlib.sha256()
    for f in files:
        st = f.stat()
        h.update(f"{f.as_posix()}|{st.st_size}|{st.st_mtime_ns}\n".encode())
    return h.hexdigest()


def main() -> int:
    """Run the gate and return the hook exit code."""
    try:
        json.load(sys.stdin)
    except (json.JSONDecodeError, ValueError):
        pass
    root = Path(os.environ.get("CLAUDE_PROJECT_DIR") or os.getcwd())
    src = root / "src"
    files = sorted(p for p in src.rglob("*") if p.suffix in (".c", ".h")) if src.is_dir() else []
    if not files:
        return 0
    stamp = root / "build" / ".lizard_ok"
    fp = fingerprint(files)
    if stamp.exists() and stamp.read_text(encoding="utf-8").strip() == fp:
        return 0

    try:
        img = subprocess.run(["docker", "image", "inspect", IMAGE], capture_output=True, timeout=60)
    except (OSError, subprocess.TimeoutExpired):
        img = None
    if img is None or img.returncode != 0:
        return emit({"systemMessage": f"Lizard 검사 건너뜀: Docker 또는 이미지 '{IMAGE}'를 사용할 수 없습니다. "
                                      f"`docker build -t {IMAGE} docker/`로 이미지를 만든 뒤 다시 확인하세요."})

    res = subprocess.run(["docker", "run", "--rm", "-v", f"{root}:/work", "-w", "/work", IMAGE, *LIZARD],
                         capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=300)
    warnings = [ln for ln in (res.stdout + res.stderr).splitlines() if "warning:" in ln]
    if res.returncode == 0 and not warnings:
        stamp.parent.mkdir(parents=True, exist_ok=True)
        stamp.write_text(fp, encoding="utf-8")
        return 0
    detail = "\n".join(warnings) or (res.stdout + res.stderr).strip()[:2000]
    return emit({"decision": "block",
                 "reason": "구현 완료 Hook: Lizard 기준(함수 50라인 이하, 순환 복잡도 10 이하) 위반이 있습니다. "
                           "함수를 나누거나 단순화해서 고친 뒤 마치세요.\n" + detail})


if __name__ == "__main__":
    sys.exit(main())
