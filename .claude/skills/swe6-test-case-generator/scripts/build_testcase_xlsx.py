#!/usr/bin/env python3
"""SWE.6 SW Verification 테스트 케이스 JSON → 가독성 좋은 Excel 생성 + 커버리지 검증.

사용법:
  python build_testcase_xlsx.py SPEC.json OUT.xlsx [--allow-gaps]

SPEC.json 의 형식은 references/testcase-json-schema.md 를 따른다.
검증 오류(요구사항 미커버, 기능 요구의 긍정/부정 누락, 필수 항목 누락 등)가 있으면
Excel 을 만들지 않고 exit 1 로 종료한다. --allow-gaps 는 초안 확인용이다.
"""
from __future__ import annotations

import argparse
import json
import math
import sys
import unicodedata
from collections import Counter, defaultdict
from pathlib import Path

from openpyxl import Workbook
from openpyxl.formatting.rule import CellIsRule
from openpyxl.styles import Alignment, Border, Font, PatternFill, Side
from openpyxl.utils import get_column_letter
from openpyxl.worksheet.datavalidation import DataValidation

# ---------------------------------------------------------------- 스타일
FONT = "맑은 고딕"
NAVY = "1F3864"
HEAD_FILL = PatternFill("solid", fgColor=NAVY)
SUB_FILL = PatternFill("solid", fgColor="D9E1F2")
BAND_FILL = PatternFill("solid", fgColor="F7F9FC")
EXEC_FILL = PatternFill("solid", fgColor="FFF8E1")  # 실행 시 기입하는 칸
PROPOSAL_FILL = PatternFill("solid", fgColor="EDE7F6")
POS_FILL = PatternFill("solid", fgColor="E2F0D9")
NEG_FILL = PatternFill("solid", fgColor="FBE5D6")
OK_FILL = PatternFill("solid", fgColor="C6EFCE")
NG_FILL = PatternFill("solid", fgColor="FFC7CE")
WARN_FILL = PatternFill("solid", fgColor="FFEB9C")
GREY_FILL = PatternFill("solid", fgColor="EDEDED")
THIN = Side(style="thin", color="BFBFBF")
BORDER = Border(left=THIN, right=THIN, top=THIN, bottom=THIN)
WRAP_TOP = Alignment(wrap_text=True, vertical="top")
CENTER = Alignment(horizontal="center", vertical="center", wrap_text=True)

PASS_VALUES = ["Pass", "Fail", "Blocked", "N/A"]
POLARITY = {"긍정", "부정"}
CASE_KINDS = {"일반", "엣지", "스트레스"}
KNOWN_TECHNIQUES = {
    "요구사항 기반", "동치 분할", "경계값 분석", "페어와이즈", "결정 테이블", "상태 전이",
    "원인-결과 그래프", "유스케이스", "오류 추정", "탐색적", "성능 측정", "부하 시험",
    "스트레스 시험", "내구 시험", "회귀", "보안 시험", "사용성 평가", "정적 분석",
    "구조 커버리지 측정", "결함 주입", "재현성 시험", "이식성 시험", "호환성 시험",
}

# (헤더, JSON 키, 폭, 정렬) — 기능 시트
FUNC_COLS = [
    ("No", "_no", 5, "c"),
    ("테스트 베이시스 ID", "basis_ids", 13, "c"),
    ("테스트 케이스 ID", "id", 14, "c"),
    ("테스트 목적", "objective", 32, "l"),
    ("제한 사항", "limitations", 22, "l"),
    ("사전 조건", "preconditions", 28, "l"),
    ("입력값", "inputs", 34, "l"),
    ("절차", "procedure", 38, "l"),
    ("예상 출력값", "expected", 36, "l"),
    ("실제 출력값", "_actual", 22, "l"),
    ("테스트 기법", "technique", 16, "c"),
    ("도출 근거\n(테스트 설계 시트)", "_derivation", 30, "l"),
    ("긍정/부정", "polarity", 9, "c"),
    ("케이스 유형", "case_kind", 9, "c"),
    ("테스트 날짜", "_date", 12, "c"),
    ("통과 여부", "_result", 10, "c"),
    ("제안", "_proposal", 7, "c"),
]
NFR_COLS = [
    ("No", "_no", 5, "c"),
    ("테스트 베이시스 ID", "basis_ids", 13, "c"),
    ("테스트 케이스 ID", "id", 14, "c"),
    ("품질 특성\n(ISO/IEC 25010)", "quality_characteristic", 13, "c"),
    ("품질 부특성", "sub_characteristic", 13, "c"),
    ("테스트 목적", "objective", 30, "l"),
    ("제한 사항", "limitations", 22, "l"),
    ("사전 조건", "preconditions", 26, "l"),
    ("입력값", "inputs", 30, "l"),
    ("절차", "procedure", 36, "l"),
    ("측정 방법\n(메트릭/도구/증거)", "measurement", 30, "l"),
    ("합격 기준", "acceptance_criteria", 24, "l"),
    ("예상 출력값", "expected", 30, "l"),
    ("실제 출력값", "_actual", 22, "l"),
    ("테스트 기법", "technique", 16, "c"),
    ("도출 근거\n(테스트 설계 시트)", "_derivation", 28, "l"),
    ("긍정/부정", "polarity", 9, "c"),
    ("케이스 유형", "case_kind", 9, "c"),
    ("테스트 날짜", "_date", 12, "c"),
    ("통과 여부", "_result", 10, "c"),
    ("제안", "_proposal", 7, "c"),
]
# 도출 과정을 테스트 설계 시트에 반드시 남겨야 하는 구조적 기법
STRUCTURED_TECHNIQUES = {"동치 분할", "경계값 분석", "결정 테이블", "상태 전이", "원인-결과 그래프"}
REQUIRED_TC_FIELDS = ["id", "basis_ids", "objective", "limitations", "preconditions", "inputs",
                      "procedure", "expected", "technique", "polarity"]
REQUIRED_NFR_FIELDS = ["quality_characteristic", "sub_characteristic", "measurement", "acceptance_criteria"]


# ---------------------------------------------------------------- 유틸
def as_text(v) -> str:
    if v is None:
        return ""
    if isinstance(v, (list, tuple)):
        return "\n".join(as_text(x) for x in v)
    if isinstance(v, dict):
        return "\n".join(f"{k} = {as_text(x)}" for k, x in v.items())
    return str(v)


def techniques_of(tc: dict) -> list[str]:
    return [x.strip() for x in as_text(tc.get("technique")).replace("\n", ",").split(",") if x.strip()]


def design_index(spec: dict) -> dict:
    """도출 항목 ID → (설계 블록, 항목)"""
    idx = {}
    for d in spec.get("test_design", []):
        for it in d.get("items", []):
            idx[it["id"]] = (d, it)
    return idx


def derivation_text(tc: dict, idx: dict) -> str:
    parts = []
    for did in tc.get("derivation_ids", []):
        if did in idx:
            _, it = idx[did]
            val = f" = {it['value']}" if it.get("value") not in (None, "") else ""
            parts.append(f"{did}: {it.get('description', '')}{val}")
        else:
            parts.append(did)
    pw = tc.get("pairwise")
    if pw:
        parts.append(f"{pw['model']} 행 {pw['row']} (페어와이즈 시트)")
    if tc.get("derivation"):
        parts.append(as_text(tc["derivation"]))
    return "\n".join(parts)


def numbered(v) -> str:
    if isinstance(v, (list, tuple)):
        return "\n".join(f"{i}. {as_text(x)}" for i, x in enumerate(v, 1))
    return as_text(v)


def display_width(s: str) -> int:
    return sum(2 if unicodedata.east_asian_width(ch) in "WF" else 1 for ch in s)


def lines_needed(text: str, col_width: float) -> int:
    usable = max(col_width * 1.1 - 1, 4)
    return sum(max(1, math.ceil(display_width(line) / usable)) for line in text.split("\n"))


def style_header(ws, row: int, ncols: int, fill=HEAD_FILL, color="FFFFFF"):
    for c in range(1, ncols + 1):
        cell = ws.cell(row=row, column=c)
        cell.font = Font(name=FONT, bold=True, color=color, size=10)
        cell.fill = fill
        cell.alignment = CENTER
        cell.border = BORDER


def title_block(ws, title: str, subtitle: str, ncols: int):
    ws.merge_cells(start_row=1, start_column=1, end_row=1, end_column=ncols)
    ws["A1"] = title
    ws["A1"].font = Font(name=FONT, bold=True, size=14, color=NAVY)
    ws["A1"].alignment = Alignment(vertical="center")
    ws.row_dimensions[1].height = 26
    ws.merge_cells(start_row=2, start_column=1, end_row=2, end_column=ncols)
    ws["A2"] = subtitle
    ws["A2"].font = Font(name=FONT, size=9, color="595959")
    ws["A2"].alignment = Alignment(vertical="center", wrap_text=True)
    ws.row_dimensions[2].height = 30


def page_setup(ws, header_row: int):
    ws.page_setup.orientation = "landscape"
    ws.page_setup.paperSize = ws.PAPERSIZE_A4
    ws.page_setup.fitToWidth = 1
    ws.page_setup.fitToHeight = 0
    ws.sheet_properties.pageSetUpPr.fitToPage = True
    ws.print_title_rows = f"{header_row}:{header_row}"
    ws.sheet_view.zoomScale = 90


# ---------------------------------------------------------------- 검증
def validate(spec: dict) -> tuple[list[str], list[str]]:
    errors, warnings = [], []
    reqs = {r["id"]: r for r in spec.get("requirements", [])}
    tcs = spec.get("test_cases", [])
    if not reqs:
        errors.append("requirements 가 비어 있습니다.")
    ids = Counter(tc.get("id") for tc in tcs)
    for tid, n in ids.items():
        if n > 1:
            errors.append(f"테스트 케이스 ID 중복: {tid} ({n}회)")
    pw_models = {m["id"]: m for m in spec.get("pict_models", [])}
    didx = design_index(spec)

    for tc in tcs:
        tid = tc.get("id", "?")
        fields = REQUIRED_TC_FIELDS + (REQUIRED_NFR_FIELDS if tc.get("type") == "non-functional" else [])
        for f in fields:
            if not as_text(tc.get(f)).strip():
                errors.append(f"{tid}: 필수 항목 '{f}' 누락")
        if tc.get("type") not in ("functional", "non-functional"):
            errors.append(f"{tid}: type 은 functional/non-functional 중 하나여야 합니다.")
        if tc.get("polarity") and tc["polarity"] not in POLARITY:
            errors.append(f"{tid}: polarity 는 긍정/부정 중 하나여야 합니다.")
        if tc.get("case_kind", "일반") not in CASE_KINDS:
            errors.append(f"{tid}: case_kind 는 일반/엣지/스트레스 중 하나여야 합니다.")
        for b in tc.get("basis_ids", []):
            if b not in reqs:
                errors.append(f"{tid}: 테스트 베이시스 ID '{b}' 가 requirements 에 없습니다.")
        for t in [x.strip() for x in as_text(tc.get("technique")).replace("\n", ",").split(",") if x.strip()]:
            if t not in KNOWN_TECHNIQUES:
                warnings.append(f"{tid}: 표준 목록에 없는 기법명 '{t}' (의도한 것인지 확인)")
        pw = tc.get("pairwise")
        if "페어와이즈" in as_text(tc.get("technique")):
            if not pw or pw.get("model") not in pw_models:
                errors.append(f"{tid}: 페어와이즈 기법인데 pairwise.model 이 pict_models 에 없습니다.")
        if pw and pw.get("model") in pw_models:
            rows = pw_models[pw["model"]].get("rows", [])
            if not (1 <= int(pw.get("row", 0)) <= len(rows)):
                errors.append(f"{tid}: pairwise.row {pw.get('row')} 가 {pw['model']} 결과 범위(1~{len(rows)}) 밖입니다.")
        # 도출 근거: 적용했다고 적은 기법마다 그 기법의 도출 항목에서 나온 케이스여야 한다
        if not derivation_text(tc, didx).strip():
            errors.append(f"{tid}: 도출 근거가 없습니다 (derivation_ids, pairwise 또는 derivation).")
        for did in tc.get("derivation_ids", []):
            if did not in didx:
                errors.append(f"{tid}: 도출 항목 '{did}' 가 test_design 에 없습니다.")
        used_techs = {didx[d][0].get("technique") for d in tc.get("derivation_ids", []) if d in didx}
        for t in techniques_of(tc):
            if t in STRUCTURED_TECHNIQUES and t not in used_techs:
                errors.append(f"{tid}: '{t}' 를 적용했다고 했지만 그 기법의 도출 항목(derivation_ids)이 없습니다.")

    # 설계 블록 검증: 도출 과정이 있고, 도출 항목은 케이스로 옮겨졌거나 제외 사유가 있어야 한다
    referenced = defaultdict(list)
    for tc in tcs:
        for did in tc.get("derivation_ids", []):
            referenced[did].append(tc.get("id"))
    seen = Counter()
    for d in spec.get("test_design", []):
        did = d.get("id", "?")
        if not as_text(d.get("analysis")).strip():
            errors.append(f"{did}: 도출 과정(analysis)이 비어 있습니다.")
        for r in d.get("requirement_ids", []):
            if r not in reqs:
                errors.append(f"{did}: 요구사항 '{r}' 가 requirements 에 없습니다.")
        if not d.get("items"):
            errors.append(f"{did}: 도출 항목(items)이 없습니다.")
        for it in d.get("items", []):
            seen[it["id"]] += 1
            if not referenced.get(it["id"]) and not it.get("excluded_reason"):
                errors.append(f"{it['id']}: 어떤 케이스로도 옮겨지지 않았고 제외 사유(excluded_reason)도 없습니다.")
    for k, n in seen.items():
        if n > 1:
            errors.append(f"도출 항목 ID 중복: {k}")

    # 커버리지 (제안 케이스는 커버리지 산정에서 제외: 기본 세트만으로 100% 여야 한다)
    base = [tc for tc in tcs if not tc.get("proposal")]
    by_req = defaultdict(list)
    for tc in base:
        for b in tc.get("basis_ids", []):
            by_req[b].append(tc)
    for rid, r in reqs.items():
        cov = by_req.get(rid, [])
        if not cov:
            errors.append(f"요구사항 미커버: {rid}")
            continue
        pols = {tc.get("polarity") for tc in cov}
        if r.get("type") == "functional" and not POLARITY <= pols:
            errors.append(f"{rid}: 기능 요구사항에 긍정/부정 케이스가 각각 1개 이상 필요합니다 (현재 {sorted(pols)}).")
        if r.get("type") == "non-functional" and not any(tc.get("type") == "non-functional" for tc in cov):
            warnings.append(f"{rid}: 비기능 요구사항인데 비기능 시트 케이스가 없습니다.")

    nfr = [tc for tc in tcs if tc.get("type") == "non-functional"]
    if nfr and not any(tc.get("case_kind") == "스트레스" for tc in nfr):
        errors.append("비기능 테스트에 스트레스 케이스(case_kind='스트레스')가 없습니다.")
    if not any(tc.get("case_kind") == "엣지" for tc in tcs):
        errors.append("엣지 케이스(case_kind='엣지')가 하나도 없습니다.")
    for m in pw_models.values():
        if not m.get("rows"):
            errors.append(f"{m['id']}: PICT 결과(rows)가 없습니다. pict_tool.py run 결과를 넣으세요.")
        used = {tc["pairwise"]["row"] for tc in tcs if tc.get("pairwise", {}).get("model") == m["id"]}
        missing = [i for i in range(1, len(m.get("rows", [])) + 1) if i not in used]
        if missing:
            warnings.append(f"{m['id']}: 테스트 케이스로 옮기지 않은 PICT 조합 행 {missing}")
    return errors, warnings


# ---------------------------------------------------------------- 시트 작성
def write_tc_sheet(wb, title, cols, tcs, spec, heading, note):
    ws = wb.create_sheet(title)
    n = len(cols)
    title_block(ws, heading, note, n)
    hr = 4
    for i, (h, _, w, _) in enumerate(cols, 1):
        ws.cell(row=hr, column=i, value=h)
        ws.column_dimensions[get_column_letter(i)].width = w
    style_header(ws, hr, n)
    ws.row_dimensions[hr].height = 34

    ordered = sorted(tcs, key=lambda t: (bool(t.get("proposal")),))  # 제안 케이스는 시트 맨 끝
    didx = design_index(spec)
    r = hr
    for no, tc in enumerate(ordered, 1):
        r += 1
        max_lines = 1
        for ci, (h, key, w, align) in enumerate(cols, 1):
            if key == "_no":
                val = no
            elif key == "_derivation":
                val = derivation_text(tc, didx)
            elif key in ("_actual", "_date", "_result"):
                val = None
            elif key == "_proposal":
                val = "제안" if tc.get("proposal") else ""
            elif key == "basis_ids":
                val = "\n".join(tc.get("basis_ids", []))
            elif key == "procedure":
                val = numbered(tc.get(key))
            elif key == "case_kind":
                val = tc.get("case_kind", "일반")
            else:
                val = as_text(tc.get(key))
            cell = ws.cell(row=r, column=ci, value=val)
            cell.font = Font(name=FONT, size=9, bold=(key == "id"))
            cell.border = BORDER
            cell.alignment = CENTER if align == "c" else WRAP_TOP
            if isinstance(val, str) and val:
                max_lines = max(max_lines, lines_needed(val, w))
            if key in ("_actual", "_date", "_result"):
                cell.fill = EXEC_FILL
            elif key == "polarity":
                cell.fill = POS_FILL if val == "긍정" else NEG_FILL
            elif key == "_proposal" and val:
                cell.fill = PROPOSAL_FILL
                cell.font = Font(name=FONT, size=9, bold=True, color="5E35B1")
            elif tc.get("proposal"):
                cell.fill = PROPOSAL_FILL
            elif no % 2 == 0:
                cell.fill = BAND_FILL
            if key == "_date":
                cell.number_format = "yyyy-mm-dd"
        ws.row_dimensions[r].height = min(409, max(18, 13.5 * max_lines + 4))

    last = max(r, hr + 1)
    keys = [c[1] for c in cols]
    res_col = get_column_letter(keys.index("_result") + 1)
    date_col = get_column_letter(keys.index("_date") + 1)
    dv = DataValidation(type="list", formula1='"' + ",".join(PASS_VALUES) + '"', allow_blank=True,
                        showErrorMessage=True, errorTitle="통과 여부", error="Pass/Fail/Blocked/N/A 중 선택")
    ws.add_data_validation(dv)
    dv.add(f"{res_col}{hr + 1}:{res_col}{last}")
    dd = DataValidation(type="date", allow_blank=True, showErrorMessage=True, errorTitle="테스트 날짜",
                        error="날짜(yyyy-mm-dd) 형식으로 입력")
    ws.add_data_validation(dd)
    dd.add(f"{date_col}{hr + 1}:{date_col}{last}")
    rng = f"{res_col}{hr + 1}:{res_col}{last}"
    ws.conditional_formatting.add(rng, CellIsRule(operator="equal", formula=['"Pass"'], fill=OK_FILL))
    ws.conditional_formatting.add(rng, CellIsRule(operator="equal", formula=['"Fail"'], fill=NG_FILL))
    ws.conditional_formatting.add(rng, CellIsRule(operator="equal", formula=['"Blocked"'], fill=WARN_FILL))
    ws.conditional_formatting.add(rng, CellIsRule(operator="equal", formula=['"N/A"'], fill=GREY_FILL))

    ws.freeze_panes = ws.cell(row=hr + 1, column=4)
    ws.auto_filter.ref = f"A{hr}:{get_column_letter(n)}{last}"
    page_setup(ws, hr)
    return ws, hr, last, res_col


def write_overview(wb, spec, func_info, nfr_info, tcs):
    ws = wb.active
    ws.title = "개요"
    p = spec.get("project", {})
    ws.column_dimensions["A"].width = 26
    ws.column_dimensions["B"].width = 70
    ws.column_dimensions["C"].width = 14
    ws.column_dimensions["D"].width = 14
    title_block(ws, p.get("title", "SW Verification 테스트 케이스 명세서"),
                "Automotive SPICE SWE.6 Software Verification — 테스트 베이시스: SW 요구사항 명세서", 4)
    rows = [
        ("프로젝트", p.get("name", "")),
        ("테스트 단계", p.get("test_level", "SWE.6 Software Verification")),
        ("테스트 베이시스", f"{p.get('basis_doc', '')}  (Rev {p.get('basis_version', '-')})"),
        ("시험 환경", p.get("environment", "")),
        ("범위 밖 (미시험 항목)", p.get("out_of_scope", "")),
        ("공통 사전조건", as_text(p.get("common_preconditions", "")) or "없음 (케이스별 사전 조건 참조)"),
        ("커버리지 목표", "요구사항 커버리지 100% (제안 케이스를 제외한 기본 세트 기준)"),
        ("작성자 / 작성일", f"{p.get('author', '')} / {p.get('created', '')}"),
        ("PICT", f"Microsoft PICT {spec.get('pict_version', '3.7.4')} (스킬 내장 실행)"),
    ]
    r = 4
    for k, v in rows:
        ws.cell(row=r, column=1, value=k).font = Font(name=FONT, bold=True, size=10)
        ws.cell(row=r, column=1).fill = SUB_FILL
        c = ws.cell(row=r, column=2, value=v)
        ws.merge_cells(start_row=r, start_column=2, end_row=r, end_column=4)
        c.font = Font(name=FONT, size=10)
        c.alignment = WRAP_TOP
        for col in range(1, 5):
            ws.cell(row=r, column=col).border = BORDER
        ws.row_dimensions[r].height = max(18, 14 * lines_needed(as_text(v), 95))
        r += 1

    reqs = spec["requirements"]
    base = [t for t in tcs if not t.get("proposal")]
    covered = {b for t in base for b in t.get("basis_ids", [])}
    n_cov = sum(1 for q in reqs if q["id"] in covered)
    r += 1
    ws.cell(row=r, column=1, value="커버리지 요약")
    ws.cell(row=r, column=2, value="값")
    ws.merge_cells(start_row=r, start_column=2, end_row=r, end_column=4)
    style_header(ws, r, 4)
    stats = [
        ("요구사항 수 (기능 / 비기능)",
         f"{len(reqs)}  ({sum(q.get('type') == 'functional' for q in reqs)} / {sum(q.get('type') == 'non-functional' for q in reqs)})"),
        ("커버된 요구사항", f"{n_cov} / {len(reqs)}  →  요구사항 커버리지 {n_cov / len(reqs) * 100:.1f}%"),
        ("테스트 케이스 수 (기능 / 비기능)",
         f"{len(tcs)}  ({sum(t['type'] == 'functional' for t in tcs)} / {sum(t['type'] == 'non-functional' for t in tcs)})"),
        ("긍정 / 부정", f"{sum(t['polarity'] == '긍정' for t in tcs)} / {sum(t['polarity'] == '부정' for t in tcs)}"),
        ("케이스 유형 (일반 / 엣지 / 스트레스)",
         " / ".join(str(sum(t.get('case_kind', '일반') == k for t in tcs)) for k in ("일반", "엣지", "스트레스"))),
        ("제안 케이스 (커버리지 산정 제외)", str(sum(bool(t.get('proposal')) for t in tcs))),
    ]
    tech = Counter(x.strip() for t in tcs for x in as_text(t["technique"]).replace("\n", ",").split(",") if x.strip())
    stats.append(("기법별 적용 케이스 수", ", ".join(f"{k} {v}" for k, v in tech.most_common())))
    for k, v in stats:
        r += 1
        ws.cell(row=r, column=1, value=k).font = Font(name=FONT, bold=True, size=10)
        ws.cell(row=r, column=1).fill = SUB_FILL
        ws.cell(row=r, column=2, value=v).font = Font(name=FONT, size=10)
        ws.cell(row=r, column=2).alignment = WRAP_TOP
        ws.merge_cells(start_row=r, start_column=2, end_row=r, end_column=4)
        for col in range(1, 5):
            ws.cell(row=r, column=col).border = BORDER
        ws.row_dimensions[r].height = max(18, 14 * lines_needed(v, 95))

    # 실행 현황: 테스터가 통과 여부를 입력하면 자동 집계
    r += 2
    for col, h in enumerate(["실행 현황 (자동 집계)", "구분", "기능", "비기능"], 1):
        ws.cell(row=r, column=col, value=h)
    style_header(ws, r, 4)
    for label in PASS_VALUES + ["미실행"]:
        r += 1
        ws.cell(row=r, column=2, value=label).font = Font(name=FONT, size=10)
        for col, info in ((3, func_info), (4, nfr_info)):
            if info is None:
                ws.cell(row=r, column=col, value=0)
            else:
                sheet, hr, last, rc = info
                rng = f"'{sheet}'!{rc}{hr + 1}:{rc}{last}"
                f = f'=COUNTBLANK({rng})' if label == "미실행" else f'=COUNTIF({rng},"{label}")'
                ws.cell(row=r, column=col, value=f)
            ws.cell(row=r, column=col).alignment = CENTER
        for col in range(1, 5):
            ws.cell(row=r, column=col).border = BORDER
    ws.cell(row=r - len(PASS_VALUES), column=1, value="통과 여부를 입력하면 갱신됩니다.").font = Font(
        name=FONT, size=9, color="7F7F7F")

    r += 2
    ws.cell(row=r, column=1, value="범례").font = Font(name=FONT, bold=True, size=10)
    legend = [(EXEC_FILL, "실행 시 기입 (실제 출력값, 테스트 날짜, 통과 여부)"),
              (POS_FILL, "긍정 케이스"), (NEG_FILL, "부정 케이스"),
              (PROPOSAL_FILL, "제안 케이스 — 작성자가 추가 제안한 기법/케이스. 각 시트 맨 끝과 '제안' 시트에 표시")]
    for fill, text in legend:
        r += 1
        ws.cell(row=r, column=1).fill = fill
        ws.cell(row=r, column=1).border = BORDER
        ws.cell(row=r, column=2, value=text).font = Font(name=FONT, size=9)
    ws.sheet_view.showGridLines = False


def write_coverage(wb, spec, tcs):
    ws = wb.create_sheet("요구사항 커버리지")
    cols = [("요구사항 ID", 12), ("구분", 8), ("ASIL/QM", 9), ("요구사항 요약", 46), ("ISO 25010 특성", 14),
            ("검증방법(명세)", 12), ("TC 수", 7), ("긍정", 6), ("부정", 6), ("엣지", 6), ("적용 기법", 30),
            ("테스트 설계 ID", 16), ("테스트 케이스 ID", 34), ("커버", 6)]
    title_block(ws, "요구사항 커버리지 매트릭스 (양방향 추적성)",
                "요구사항 → 테스트 케이스. 제안 케이스는 커버리지 산정에서 제외. 기능 요구는 긍정/부정 각 1건 이상.", len(cols))
    hr = 4
    for i, (h, w) in enumerate(cols, 1):
        ws.cell(row=hr, column=i, value=h)
        ws.column_dimensions[get_column_letter(i)].width = w
    style_header(ws, hr, len(cols))
    by_req = defaultdict(list)
    for t in tcs:
        if not t.get("proposal"):
            for b in t.get("basis_ids", []):
                by_req[b].append(t)
    design_by_req = defaultdict(list)
    for d in spec.get("test_design", []):
        for rid in d.get("requirement_ids", []):
            design_by_req[rid].append(d["id"])
    r = hr
    for q in spec["requirements"]:
        r += 1
        cov = by_req.get(q["id"], [])
        techs = sorted({x.strip() for t in cov for x in as_text(t["technique"]).replace("\n", ",").split(",") if x.strip()})
        pos = sum(t["polarity"] == "긍정" for t in cov)
        neg = sum(t["polarity"] == "부정" for t in cov)
        ok = bool(cov) and (q.get("type") != "functional" or (pos and neg))
        vals = [q["id"], "기능" if q.get("type") == "functional" else "비기능", q.get("asil", ""),
                q.get("title") or q.get("text", ""), q.get("iso25010", ""), q.get("verification_method", ""),
                len(cov), pos, neg, sum(t.get("case_kind") == "엣지" for t in cov), ", ".join(techs),
                ", ".join(design_by_req.get(q["id"], [])), ", ".join(t["id"] for t in cov), "O" if ok else "X"]
        ml = 1
        for i, v in enumerate(vals, 1):
            c = ws.cell(row=r, column=i, value=v)
            c.font = Font(name=FONT, size=9, bold=(i == 1))
            c.border = BORDER
            c.alignment = WRAP_TOP if i in (4, 11, 12, 13) else CENTER
            if isinstance(v, str):
                ml = max(ml, lines_needed(v, cols[i - 1][1]))
        ws.cell(row=r, column=14).fill = OK_FILL if ok else NG_FILL
        ws.row_dimensions[r].height = min(409, max(18, 13.5 * ml + 4))
    r += 1
    ws.cell(row=r, column=13, value="요구사항 커버리지").font = Font(name=FONT, bold=True, size=10)
    ws.cell(row=r, column=13).alignment = Alignment(horizontal="right")
    c = ws.cell(row=r, column=14, value=f'=COUNTIF(N{hr + 1}:N{r - 1},"O")/COUNTA(A{hr + 1}:A{r - 1})')
    c.number_format = "0.0%"
    c.font = Font(name=FONT, bold=True, size=10)
    c.border = BORDER
    ws.freeze_panes = ws.cell(row=hr + 1, column=2)
    ws.auto_filter.ref = f"A{hr}:{get_column_letter(len(cols))}{r - 1}"
    page_setup(ws, hr)


def write_design(wb, spec, tcs):
    designs = spec.get("test_design", [])
    if not designs:
        return
    ws = wb.create_sheet("테스트 설계")
    cols = [("항목 ID", 13), ("항목 설명\n(클래스/경계/규칙/전이)", 34), ("조건 / 값", 28), ("구분", 10),
            ("기대 동작", 34), ("테스트 케이스 ID", 24), ("비고 / 제외 사유", 28)]
    n = len(cols)
    title_block(ws, "테스트 설계 — 기법별 테스트 케이스 도출 과정",
                "요구사항마다 적용한 기법으로 무엇을 식별했고(클래스·경계·규칙·전이), 어떤 값을 골라 어느 케이스로 옮겼는지 기록. "
                "케이스로 옮기지 않은 항목은 제외 사유를 남긴다.", n)
    for i, (_, w) in enumerate(cols, 1):
        ws.column_dimensions[get_column_letter(i)].width = w
    refs = defaultdict(list)
    for t in tcs:
        for did in t.get("derivation_ids", []):
            refs[did].append(t["id"])
    reqs = {q["id"]: q for q in spec.get("requirements", [])}
    r = 3
    for d in designs:
        r += 1
        rids = d.get("requirement_ids", [])
        names = " / ".join(f"{x} {reqs.get(x, {}).get('title', '')}".strip() for x in rids)
        ws.merge_cells(start_row=r, start_column=1, end_row=r, end_column=n)
        ws.cell(row=r, column=1, value=f"{d['id']}   [{d.get('technique', '')}]   {names}")
        style_header(ws, r, n)
        ws.cell(row=r, column=1).alignment = Alignment(horizontal="left", vertical="center")
        ws.row_dimensions[r].height = 22
        r += 1
        ws.cell(row=r, column=1, value="도출 과정").font = Font(name=FONT, bold=True, size=9)
        ws.cell(row=r, column=1).fill = SUB_FILL
        ws.cell(row=r, column=1).alignment = CENTER
        ws.merge_cells(start_row=r, start_column=2, end_row=r, end_column=n)
        text = numbered(d.get("analysis"))
        c = ws.cell(row=r, column=2, value=text)
        c.font = Font(name=FONT, size=9)
        c.alignment = WRAP_TOP
        for col in range(1, n + 1):
            ws.cell(row=r, column=col).border = BORDER
        ws.row_dimensions[r].height = min(409, max(18, 13.5 * lines_needed(text, sum(w for _, w in cols[1:])) + 4))
        r += 1
        for i, (h, _) in enumerate(cols, 1):
            ws.cell(row=r, column=i, value=h)
        style_header(ws, r, n, fill=SUB_FILL, color="000000")
        ws.row_dimensions[r].height = 28
        for it in d.get("items", []):
            r += 1
            ids = refs.get(it["id"], [])
            vals = [it["id"], it.get("description", ""), as_text(it.get("value", "")), it.get("category", ""),
                    as_text(it.get("expected", "")), ", ".join(ids), it.get("excluded_reason", "") or as_text(it.get("note", ""))]
            ml = 1
            for i, v in enumerate(vals, 1):
                cell = ws.cell(row=r, column=i, value=v)
                cell.font = Font(name=FONT, size=9, bold=(i == 1))
                cell.border = BORDER
                cell.alignment = CENTER if i in (1, 4) else WRAP_TOP
                if isinstance(v, str) and v:
                    ml = max(ml, lines_needed(v, cols[i - 1][1]))
            if not ids:
                for i in range(1, n + 1):
                    ws.cell(row=r, column=i).fill = GREY_FILL
            cat = it.get("category", "")
            if "무효" in cat:
                ws.cell(row=r, column=4).fill = NEG_FILL
            elif "유효" in cat:
                ws.cell(row=r, column=4).fill = POS_FILL
            ws.row_dimensions[r].height = min(409, max(18, 13.5 * ml + 4))
        r += 1
    ws.freeze_panes = "A4"
    page_setup(ws, 3)


def write_pict(wb, spec, tcs):
    models = spec.get("pict_models", [])
    if not models:
        return
    ws = wb.create_sheet("페어와이즈(PICT)")
    title_block(ws, "페어와이즈 조합 설계 (Microsoft PICT)",
                "각 모델의 파라미터/값/제약과 PICT 생성 결과, 그리고 결과 행이 옮겨진 테스트 케이스 ID", 10)
    row_to_tc = defaultdict(list)
    for t in tcs:
        pw = t.get("pairwise")
        if pw:
            row_to_tc[(pw["model"], int(pw["row"]))].append(t["id"])
    r = 4
    for m in models:
        params = m.get("parameters") or (list(m["rows"][0].keys()) if m.get("rows") else [])
        width = max(len(params) + 2, 4)
        ws.merge_cells(start_row=r, start_column=1, end_row=r, end_column=width)
        ws.cell(row=r, column=1, value=f"{m['id']}  {m.get('title', '')}")
        style_header(ws, r, width)
        ws.cell(row=r, column=1).alignment = Alignment(horizontal="left", vertical="center")
        info = [
            ("관련 요구사항", ", ".join(m.get("requirement_ids", []))),
            ("적용 근거", m.get("rationale", "")),
            ("PICT 명령", f"pict {m.get('command', '')}"),
            ("조합 수", f"{len(m.get('rows', []))}개 (제약 미반영 전수 곱 {m.get('exhaustive_count', '-')}개)"),
            ("모델 원문", m.get("model", "")),
        ]
        for k, v in info:
            r += 1
            ws.cell(row=r, column=1, value=k).font = Font(name=FONT, bold=True, size=9)
            ws.cell(row=r, column=1).fill = SUB_FILL
            ws.merge_cells(start_row=r, start_column=2, end_row=r, end_column=width)
            c = ws.cell(row=r, column=2, value=v)
            c.font = Font(name="Consolas" if k == "모델 원문" else FONT, size=9)
            c.alignment = WRAP_TOP
            ws.row_dimensions[r].height = max(16, 13 * (as_text(v).count("\n") + 1) + 3)
        r += 1
        heads = ["행"] + params + ["테스트 케이스 ID"]
        for i, h in enumerate(heads, 1):
            ws.cell(row=r, column=i, value=h)
        style_header(ws, r, len(heads), fill=SUB_FILL, color="000000")
        for idx, row in enumerate(m.get("rows", []), 1):
            r += 1
            vals = [idx] + [row.get(p, "") for p in params] + [", ".join(row_to_tc.get((m["id"], idx), [])) or "미할당"]
            for i, v in enumerate(vals, 1):
                c = ws.cell(row=r, column=i, value=v)
                c.font = Font(name=FONT, size=9, color="C00000" if v == "미할당" else "000000")
                c.alignment = CENTER
                c.border = BORDER
        r += 2
    ws.column_dimensions["A"].width = 14
    for i in range(2, 16):
        ws.column_dimensions[get_column_letter(i)].width = 16
    page_setup(ws, 4)


def write_proposals(wb, spec, tcs):
    ws = wb.create_sheet("제안")
    cols = [("No", 5), ("제안 기법/관점", 22), ("제안 근거", 60), ("관련 요구사항", 18), ("적용 테스트 케이스 ID", 30)]
    title_block(ws, "제안 — 추가 제안 테스트 기법 및 케이스",
                "요청된 기법 외에 작성자가 추가로 제안하여 적용한 항목. 해당 케이스는 각 시트 맨 끝에 '제안'으로 표시되며 커버리지 산정에서 제외된다.",
                len(cols))
    hr = 4
    for i, (h, w) in enumerate(cols, 1):
        ws.cell(row=hr, column=i, value=h)
        ws.column_dimensions[get_column_letter(i)].width = w
    style_header(ws, hr, len(cols))
    r = hr
    items = spec.get("proposals", [])
    if not items:
        r += 1
        ws.cell(row=r, column=2, value="추가 제안 없음").font = Font(name=FONT, size=9, color="7F7F7F")
    for no, p in enumerate(items, 1):
        r += 1
        ids = p.get("test_case_ids") or [t["id"] for t in tcs if t.get("proposal") and t.get("proposal_ref") == p.get("id")]
        vals = [no, p.get("technique", ""), p.get("rationale", ""), ", ".join(p.get("requirement_ids", [])), ", ".join(ids)]
        ml = 1
        for i, v in enumerate(vals, 1):
            c = ws.cell(row=r, column=i, value=v)
            c.font = Font(name=FONT, size=9)
            c.border = BORDER
            c.fill = PROPOSAL_FILL
            c.alignment = WRAP_TOP if i in (3, 5) else CENTER
            if isinstance(v, str):
                ml = max(ml, lines_needed(v, cols[i - 1][1]))
        ws.row_dimensions[r].height = min(409, max(18, 13.5 * ml + 4))
    page_setup(ws, hr)


# ---------------------------------------------------------------- main
def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("spec", type=Path)
    ap.add_argument("out", type=Path)
    ap.add_argument("--allow-gaps", action="store_true", help="검증 오류가 있어도 초안 Excel 생성")
    a = ap.parse_args()
    spec = json.loads(a.spec.read_text(encoding="utf-8"))

    # pict_models[].result_file 이 있으면 pict_tool.py 결과를 그대로 읽어 들인다
    for m in spec.get("pict_models", []):
        rf = m.get("result_file")
        if rf and not m.get("rows"):
            p = Path(rf) if Path(rf).is_absolute() else a.spec.parent / rf
            res = json.loads(p.read_text(encoding="utf-8"))
            for k in ("rows", "parameters", "model", "command", "exhaustive_count"):
                m.setdefault(k, res.get(k))

    errors, warnings = validate(spec)
    for w in warnings:
        print("경고:", w)
    for e in errors:
        print("오류:", e)
    if errors and not a.allow_gaps:
        sys.exit(f"\n검증 오류 {len(errors)}건 — Excel 을 만들지 않았습니다. 오류를 고친 뒤 다시 실행하세요.")

    tcs = spec["test_cases"]
    func = [t for t in tcs if t["type"] == "functional"]
    nfr = [t for t in tcs if t["type"] == "non-functional"]
    wb = Workbook()
    func_info = nfr_info = None
    # 개요는 맨 앞이지만 집계 수식 때문에 TC 시트 위치를 먼저 확정한다
    wb.active.title = "개요"
    write_coverage(wb, spec, tcs)
    write_design(wb, spec, tcs)
    if func:
        _, hr, last, rc = write_tc_sheet(
            wb, "기능 테스트", FUNC_COLS, func, spec, "기능 테스트 케이스",
            "테스트 베이시스: SW 요구사항 명세서. 노란 칸은 실행 시 기입. 제안 케이스는 시트 맨 끝(보라색).")
        func_info = ("기능 테스트", hr, last, rc)
    if nfr:
        _, hr, last, rc = write_tc_sheet(
            wb, "비기능 테스트", NFR_COLS, nfr, spec, "비기능 테스트 케이스 (ISO/IEC 25010 품질 특성)",
            "품질 특성/부특성별 측정 방법과 합격 기준을 명시. 스트레스 케이스 포함. 노란 칸은 실행 시 기입.")
        nfr_info = ("비기능 테스트", hr, last, rc)
    write_pict(wb, spec, tcs)
    write_proposals(wb, spec, tcs)
    write_overview(wb, spec, func_info, nfr_info, tcs)
    a.out.parent.mkdir(parents=True, exist_ok=True)
    wb.save(a.out)
    base = [t for t in tcs if not t.get("proposal")]
    covered = {b for t in base for b in t.get("basis_ids", [])}
    n = len(spec["requirements"])
    k = sum(1 for q in spec["requirements"] if q["id"] in covered)
    print(f"\n저장: {a.out}")
    print(f"요구사항 커버리지 {k}/{n} ({k / n * 100:.1f}%), 기능 TC {len(func)}건, 비기능 TC {len(nfr)}건, "
          f"제안 {sum(bool(t.get('proposal')) for t in tcs)}건, 경고 {len(warnings)}건, 오류 {len(errors)}건")


if __name__ == "__main__":
    main()
