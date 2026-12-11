#!/usr/bin/env python3
"""PICT(Pairwise Independent Combinatorial Testing) 실행 도우미.

스킬 내부의 bin/pict.exe 를 우선 사용하고, 없으면 PATH 의 pict 를 찾는다.
둘 다 없고 Windows 이면 Microsoft 공식 GitHub 릴리스에서 내려받아 SHA-256 을 검증한다.

사용법:
  python pict_tool.py setup                         # PICT 준비 상태 확인/설치
  python pict_tool.py run MODEL.txt --out OUT.json  # 모델 실행 → JSON 저장
        [--order 2] [--seed 0] [--case-sensitive]

OUT.json 형식:
  {"model_file":..., "model":"<모델 원문>", "order":2, "pict_version":"3.7.4",
   "parameters":[...], "rows":[{"A":"1","B":"x"}, ...],
   "row_count":N, "exhaustive_count":M}
"""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import os
import platform
import shutil
import subprocess
import sys
import tempfile
import urllib.request
from pathlib import Path

SKILL_DIR = Path(__file__).resolve().parent.parent
BIN_DIR = SKILL_DIR / "bin"
PICT_VERSION = "3.7.4"
PICT_URL = f"https://github.com/microsoft/pict/releases/download/v{PICT_VERSION}/pict.exe"
PICT_SHA256 = "80ABA862739CF18B4FAA13D408163324D188A1C4EFCCDD977D9C5BA3F8950BBD"


def _sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest().upper()


def find_pict() -> Path | None:
    local = BIN_DIR / ("pict.exe" if os.name == "nt" else "pict")
    if local.exists():
        return local
    on_path = shutil.which("pict")
    return Path(on_path) if on_path else None


def setup() -> Path:
    exe = find_pict()
    if exe:
        return exe
    if os.name != "nt":
        sys.exit(
            "PICT 실행 파일이 없습니다. 비 Windows 환경에서는 소스에서 빌드하세요:\n"
            "  git clone https://github.com/microsoft/pict && cd pict && make\n"
            f"  빌드된 pict 를 {BIN_DIR} 에 두거나 PATH 에 추가하세요."
        )
    BIN_DIR.mkdir(parents=True, exist_ok=True)
    target = BIN_DIR / "pict.exe"
    tmp = target.with_suffix(".download")
    print(f"PICT {PICT_VERSION} 내려받는 중: {PICT_URL}", file=sys.stderr)
    urllib.request.urlretrieve(PICT_URL, tmp)
    digest = _sha256(tmp)
    if digest != PICT_SHA256:
        tmp.unlink(missing_ok=True)
        sys.exit(f"SHA-256 불일치로 설치 중단: {digest}")
    tmp.replace(target)
    return target


def _exhaustive(params: list[str], rows: list[dict]) -> int:
    values = {p: {r[p] for r in rows} for p in params}
    return math.prod(len(v) for v in values.values()) if params else 0


def run(model_file: Path, out: Path | None, order: int, seed: int | None, case_sensitive: bool) -> dict:
    exe = setup()
    # BOM 이 있으면 PICT 가 첫 파라미터 이름에 포함시키므로 BOM 없는 사본으로 실행한다
    model_text = model_file.read_text(encoding="utf-8-sig")
    tmp_model = Path(tempfile.gettempdir()) / f"pict_model_{os.getpid()}.txt"
    tmp_model.write_text(model_text, encoding="utf-8")
    cmd = [str(exe), str(tmp_model), f"/o:{order}"]
    if seed is not None:
        cmd.append(f"/r:{seed}")
    if case_sensitive:
        cmd.append("/c")
    proc = subprocess.run(cmd, capture_output=True)
    tmp_model.unlink(missing_ok=True)
    stdout = proc.stdout.decode("utf-8", errors="replace")
    stderr = proc.stderr.decode("utf-8", errors="replace")
    if proc.returncode != 0:
        sys.exit(f"PICT 실패 (exit {proc.returncode}):\n{stderr or stdout}")
    lines = [ln for ln in stdout.splitlines() if ln.strip()]
    params = lines[0].split("\t")
    rows = [dict(zip(params, ln.split("\t"))) for ln in lines[1:]]
    result = {
        "model_file": str(model_file),
        "model": model_text,
        "order": order,
        "seed": seed,
        "pict_version": PICT_VERSION,
        "command": " ".join([model_file.name] + cmd[2:]),
        "parameters": params,
        "rows": rows,
        "row_count": len(rows),
        "exhaustive_count": _exhaustive(params, rows),
        # "Used seed: N" 은 PICT 의 정상 안내 메시지이므로 경고에서 뺀다
        "warnings": "\n".join(ln for ln in stderr.splitlines()
                              if ln.strip() and not ln.strip().startswith("Used seed")),
    }
    if out:
        out.write_text(json.dumps(result, ensure_ascii=False, indent=2), encoding="utf-8")
    return result


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("setup")
    r = sub.add_parser("run")
    r.add_argument("model", type=Path)
    r.add_argument("--out", type=Path)
    r.add_argument("--order", type=int, default=2)
    r.add_argument("--seed", type=int)
    r.add_argument("--case-sensitive", action="store_true")
    a = ap.parse_args()
    if a.cmd == "setup":
        exe = setup()
        ver = subprocess.run([str(exe)], capture_output=True).stdout.decode(errors="replace").splitlines()
        print(f"PICT 준비됨: {exe} ({platform.system()})")
        if ver:
            print(ver[0])
        return
    res = run(a.model, a.out, a.order, a.seed, a.case_sensitive)
    print(
        f"{res['row_count']} 조합 생성 (전수 조합 {res['exhaustive_count']}개 대비, order={a.order})"
        + (f" → {a.out}" if a.out else "")
    )
    if res["warnings"]:
        print("PICT 경고:\n" + res["warnings"], file=sys.stderr)
    if not a.out:
        print(json.dumps(res["rows"], ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()
