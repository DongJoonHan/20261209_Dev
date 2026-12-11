"""Render the dashboard as static HTML5 pages with inline SVG charts (no external resources).

Chart rules follow the data-viz method: thin marks (<= 24 px, 4 px rounded data end),
hairline grid, dashed reference lines with name and number, categorical colors fixed per
test level (TDD 1, unit 2, integration 3, system 4), status colors only with icon and word,
a hover/focus tooltip on every mark, and a table for every chart.
"""
from __future__ import annotations

import zlib
from html import escape

from collect import (COV_METRICS, COVERAGE_TARGETS, LEVELS, LIZARD_MAX_CCN, LIZARD_MAX_LENGTH,
                     MIN_COMMENT_RATIO, Dashboard, Goal, Level, Ratio, goals, overall_comment_ratio,
                     pct_text)

SLOT = {kind: i + 1 for i, (kind, _) in enumerate(LEVELS)}
METRICS = (("success", "성공률"),) + COV_METRICS
STATE_WORD = {"ok": "달성", "fail": "미달", "na": "데이터 없음"}
ICONS = {
    "ok": '<path d="M5 10.5l3.2 3.2L15 7" />',
    "fail": '<path d="M6.5 6.5l7 7M13.5 6.5l-7 7" />',
    "na": '<path d="M6 10h8" />',
}
NAV = (("index", "개요"),) + tuple((k, label.replace(" 테스트", "")) for k, label in LEVELS) + \
      (("cppcheck", "Cppcheck"), ("lizard", "Lizard"), ("cloc", "CLOC"))


def e(text: object) -> str:
    """HTML-escape any value."""
    return escape(str(text), quote=True)


def icon(state: str) -> str:
    """Status icon (decorative; the word next to it carries the meaning)."""
    return (f'<svg class="icon {state}" viewBox="0 0 20 20" aria-hidden="true" focusable="false">'
            f'<circle cx="10" cy="10" r="9" />{ICONS[state]}</svg>')


def badge(state: str, word: str | None = None) -> str:
    """Icon plus status word."""
    return f'<span class="badge {state}">{icon(state)}{e(word or STATE_WORD[state])}</span>'


def frac(r: Ratio | None) -> str:
    """'86/86' or ''."""
    return f"{r.covered:,}/{r.total:,}" if r and r.total else ""


# ---------------------------------------------------------------- page frame
def page(d: Dashboard, active: str, title: str, body: str) -> str:
    """Complete HTML5 document."""
    current = ' aria-current="page"'
    links = "".join(f'<a href="{k}.html"{current if k == active else ""}>{e(label)}</a>' for k, label in NAV)
    meta = f"{e(d.sprint)} · {e(d.branch or '브랜치 없음')} @ {e(d.commit or '–')} · 생성 {e(d.generated)}"
    return f"""<!DOCTYPE html>
<html lang="ko">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="light dark">
<title>{e(title)} · 품질 대시보드 · {e(d.sprint)}</title>
<link rel="stylesheet" href="assets/style.css">
<script src="assets/app.js" defer></script>
</head>
<body>
<a class="skip" href="#main">본문으로 건너뛰기</a>
<header class="top">
  <div class="wrap">
    <p class="eyebrow">전자식 차일드락 제어 SW · {meta}</p>
    <nav aria-label="대시보드 페이지">{links}</nav>
  </div>
</header>
<main id="main" class="wrap">
{body}
</main>
<footer class="wrap foot">입력: build/&lt;tdd|unit|integration|system&gt;, build/quality · 기준: CLAUDE.md 1.2, 2.1~2.4</footer>
</body>
</html>
"""


def heading(title: str, lead: str) -> str:
    """Page title block."""
    return f'<section class="intro"><h1>{e(title)}</h1><p class="lead">{lead}</p></section>'


def card(title: str, body: str, extra: str = "", cls: str = "") -> str:
    """Titled card section."""
    hid = f"h-{zlib.crc32(title.encode()):08x}"
    return (f'<section class="card {cls}" aria-labelledby="{hid}"><div class="card-head"><h2 id="{hid}">{e(title)}</h2>'
            f'{extra}</div>{body}</section>')


# ---------------------------------------------------------------- tables
def table(caption: str, head: list[tuple[str, bool]], rows: list[list[tuple[str, object]]],
          foot: list[str] | None = None) -> str:
    """Sortable table; cells are (html, sort key); head is (label, numeric)."""
    ths = "".join(f'<th scope="col" class="{"num" if num else ""}"><button type="button">{e(h)}</button></th>'
                  for h, num in head)
    body = "".join("<tr>" + "".join(
        f'<td class="{"num" if head[i][1] else ""}" data-sort="{e(key)}">{html}</td>'
        for i, (html, key) in enumerate(r)) + "</tr>" for r in rows)
    tfoot = ("<tfoot><tr>" + "".join(f'<td class="{"num" if head[i][1] else ""}">{c}</td>'
                                      for i, c in enumerate(foot)) + "</tr></tfoot>") if foot else ""
    return (f'<div class="table-wrap"><table class="sortable"><caption>{e(caption)}</caption>'
            f'<thead><tr>{ths}</tr></thead><tbody>{body}</tbody>{tfoot}</table></div>')


def pct_cell(r: Ratio | None, flag: float | None = None) -> tuple[str, object]:
    """Coverage cell: percentage, fraction and, below a target, a status word."""
    if r is None or r.pct is None:
        return '<span class="muted">–</span>', -1
    mark = f" {badge('fail')}" if flag is not None and r.pct < flag else ""
    return f'{pct_text(r.pct)} <span class="frac">{frac(r)}</span>{mark}', round(r.pct, 3)


# ---------------------------------------------------------------- SVG charts
def _top_round(x: float, y: float, w: float, h: float) -> str:
    """Column path: 4 px rounded data end on top, square at the baseline."""
    r = min(4.0, h, w / 2)
    return (f"M{x:.1f},{y + h:.1f}V{y + r:.1f}Q{x:.1f},{y:.1f} {x + r:.1f},{y:.1f}H{x + w - r:.1f}"
            f"Q{x + w:.1f},{y:.1f} {x + w:.1f},{y + r:.1f}V{y + h:.1f}Z")


def _right_round(x: float, y: float, w: float, h: float) -> str:
    """Bar path: 4 px rounded data end on the right, square at the baseline."""
    r = min(4.0, w, h / 2)
    return (f"M{x:.1f},{y:.1f}H{x + w - r:.1f}Q{x + w:.1f},{y:.1f} {x + w:.1f},{y + r:.1f}"
            f"V{y + h - r:.1f}Q{x + w:.1f},{y + h:.1f} {x + w - r:.1f},{y + h:.1f}H{x:.1f}Z")


def _mark(tip: str, hit: str, shape: str) -> str:
    """Focusable mark group with a tooltip and a hit area larger than the mark."""
    return f'<g class="mark" tabindex="0" role="img" aria-label="{e(tip)}" data-tip="{e(tip)}">{hit}{shape}</g>'


def _svg(w: int, h: int, label: str, parts: list[str]) -> str:
    """Responsive SVG wrapper."""
    return (f'<svg class="chart" viewBox="0 0 {w} {h}" role="group" aria-label="{e(label)}">'
            + "".join(parts) + "</svg>")


def overview_chart(levels: list[Level]) -> str:
    """Grouped columns: success and coverage (x: metric, color: test level) on one 0-100 % axis."""
    w, h, ml, mr, mt, mb = 960, 300, 48, 12, 14, 40
    pw, ph = w - ml - mr, h - mt - mb
    present = [lv for lv in levels if lv.available]
    bw, gap = 22, 2
    cluster = len(present) * bw + max(0, len(present) - 1) * gap
    band = pw / len(METRICS)
    parts = []
    for t in (0, 25, 50, 75, 100):
        y = mt + ph * (1 - t / 100)
        parts.append(f'<line class="{"axis" if t == 0 else "grid"}" x1="{ml}" x2="{w - mr}" y1="{y:.1f}" y2="{y:.1f}"/>'
                     f'<text class="tick" x="{ml - 8}" y="{y + 4:.1f}" text-anchor="end">{t}%</text>')
    for i, (key, name) in enumerate(METRICS):
        x0 = ml + band * i + (band - cluster) / 2
        for j, lv in enumerate(present):
            r = lv.metric(key)
            x = x0 + j * (bw + gap)
            if r is None or r.pct is None:
                continue
            bh = ph * r.pct / 100
            tip = f"{lv.label} · {name}\n{pct_text(r.pct)} ({frac(r)})"
            hit = f'<rect class="hit" x="{x - gap / 2:.1f}" y="{mt}" width="{bw + gap}" height="{ph}"/>'
            shape = f'<path class="s{SLOT[lv.kind]}" d="{_top_round(x, mt + ph - bh, bw, bh)}"/>' if bh > 0 else ""
            parts.append(_mark(tip, hit, shape))
        parts.append(f'<text class="cat" x="{ml + band * i + band / 2:.1f}" y="{h - 14}" text-anchor="middle">{e(name)}</text>')
    return _svg(w, h, "테스트 수준별 성공률과 커버리지", parts)


def hbar_chart(rows: list[tuple[str, float | None, str]], slot: str, label: str,
               ref: tuple[float, str] | None = None, label_w: int = 150) -> str:
    """Horizontal bars on a 0-100 % axis; rows are (name, percent, tooltip)."""
    w, row_h, bar_h, mt, mb, mr = 960, 34, 18, 28 if ref else 8, 30, 64
    h = mt + mb + row_h * len(rows)
    pw = w - label_w - mr
    x_of = lambda v: label_w + pw * v / 100  # noqa: E731
    parts = []
    for t in (0, 25, 50, 75, 100):
        x = x_of(t)
        parts.append(f'<line class="{"axis" if t == 0 else "grid"}" x1="{x:.1f}" x2="{x:.1f}" y1="{mt - 4}" '
                     f'y2="{h - mb + 4}"/><text class="tick" x="{x:.1f}" y="{h - 10}" text-anchor="middle">{t}%</text>')
    for i, (name, value, tip) in enumerate(rows):
        y = mt + i * row_h + (row_h - bar_h) / 2
        parts.append(f'<text class="cat" x="{label_w - 12}" y="{y + bar_h / 2 + 4:.1f}" text-anchor="end">{e(name)}</text>')
        if value is None:
            parts.append(f'<text class="val muted" x="{label_w + 8}" y="{y + bar_h / 2 + 4:.1f}">측정 없음</text>')
            continue
        bw = pw * value / 100
        hit = f'<rect class="hit" x="{label_w}" y="{mt + i * row_h}" width="{pw + mr - 4}" height="{row_h}"/>'
        shape = (f'<path class="{slot}" d="{_right_round(label_w, y, bw, bar_h)}"/>' if bw > 0 else "") + \
                f'<text class="val" x="{label_w + bw + 8:.1f}" y="{y + bar_h / 2 + 4:.1f}">{pct_text(value)}</text>'
        parts.append(_mark(tip, hit, shape))
    if ref:
        x = x_of(ref[0])
        parts.append(f'<line class="ref" x1="{x:.1f}" x2="{x:.1f}" y1="{mt - 6}" y2="{h - mb + 4}"/>'
                     f'<text class="ref-label" x="{x + 6:.1f}" y="{mt - 12}">{e(ref[1])}</text>')
    return _svg(w, h, label, parts)


def scatter_chart(functions: list) -> str:
    """Function length (x) against cyclomatic complexity (y) with both limits as reference lines."""
    w, h, ml, mr, mt, mb = 960, 340, 64, 24, 24, 44
    pw, ph = w - ml - mr, h - mt - mb
    xmax = max([LIZARD_MAX_LENGTH * 1.2] + [f.length * 1.1 for f in functions])
    ymax = max([LIZARD_MAX_CCN * 1.3] + [f.ccn * 1.15 for f in functions])
    sx = lambda v: ml + pw * v / xmax  # noqa: E731
    sy = lambda v: mt + ph * (1 - v / ymax)  # noqa: E731
    parts = []
    step_x = 10 if xmax <= 80 else 20
    for t in range(0, int(xmax) + 1, step_x):
        parts.append(f'<line class="grid" x1="{sx(t):.1f}" x2="{sx(t):.1f}" y1="{mt}" y2="{mt + ph}"/>'
                     f'<text class="tick" x="{sx(t):.1f}" y="{mt + ph + 18}" text-anchor="middle">{t}</text>')
    for t in range(0, int(ymax) + 1, 2):
        parts.append(f'<line class="{"axis" if t == 0 else "grid"}" x1="{ml}" x2="{w - mr}" y1="{sy(t):.1f}" '
                     f'y2="{sy(t):.1f}"/><text class="tick" x="{ml - 8}" y="{sy(t) + 4:.1f}" text-anchor="end">{t}</text>')
    parts.append(f'<text class="axis-title" x="{ml + pw / 2:.1f}" y="{h - 4}" text-anchor="middle">함수 길이 (라인)</text>'
                 f'<text class="axis-title" transform="translate(14 {mt + ph / 2:.1f}) rotate(-90)" '
                 f'text-anchor="middle">순환 복잡도 (CCN)</text>')
    parts.append(f'<line class="ref" x1="{sx(LIZARD_MAX_LENGTH):.1f}" x2="{sx(LIZARD_MAX_LENGTH):.1f}" y1="{mt}" '
                 f'y2="{mt + ph}"/><text class="ref-label" x="{sx(LIZARD_MAX_LENGTH) - 6:.1f}" y="{mt - 8}" '
                 f'text-anchor="end">길이 한도 {LIZARD_MAX_LENGTH}</text>'
                 f'<line class="ref" x1="{ml}" x2="{w - mr}" y1="{sy(LIZARD_MAX_CCN):.1f}" y2="{sy(LIZARD_MAX_CCN):.1f}"/>'
                 f'<text class="ref-label" x="{w - mr}" y="{sy(LIZARD_MAX_CCN) - 6:.1f}" text-anchor="end">'
                 f'CCN 한도 {LIZARD_MAX_CCN}</text>')
    points: dict[tuple[int, int], list] = {}
    for f in functions:
        points.setdefault((f.length, f.ccn), []).append(f)
    for (length, ccn), fs in sorted(points.items()):
        bad = any(not (f.ccn_ok and f.length_ok) for f in fs)
        names = "\n".join(f"{f.name} ({f.file.split('/')[-1]})" for f in fs[:8])
        more = f"\n외 {len(fs) - 8}개" if len(fs) > 8 else ""
        tip = f"길이 {length}라인 · CCN {ccn} · 함수 {len(fs)}개{' · 위반' if bad else ''}\n{names}{more}"
        cx, cy = sx(length), sy(ccn)
        parts.append(_mark(tip, f'<circle class="hit" cx="{cx:.1f}" cy="{cy:.1f}" r="12"/>',
                           f'<circle class="dot {"bad" if bad else "s1"}" cx="{cx:.1f}" cy="{cy:.1f}" r="5"/>'))
    return _svg(w, h, "함수별 길이와 순환 복잡도", parts)


def legend(levels: list[Level]) -> str:
    """Legend of the test levels (identity is never color alone)."""
    items = "".join(f'<li><span class="key s{SLOT[lv.kind]}" aria-hidden="true"></span>{e(lv.label)}</li>'
                    for lv in levels if lv.available)
    return f'<ul class="legend" aria-label="범례">{items}</ul>'


# ---------------------------------------------------------------- pages
def goal_strip(gs: list[Goal]) -> str:
    """Status strip: every target, met or not, at a glance."""
    met = sum(g.state == "ok" for g in gs)
    failed = sum(g.state == "fail" for g in gs)
    missing = len(gs) - met - failed
    state = "fail" if failed else ("na" if missing else "ok")
    verdict = {"ok": "모든 목표 달성", "fail": f"{failed}개 지표 미달", "na": f"{missing}개 지표 데이터 없음"}[state]
    def tiles(group: str) -> str:
        return "".join(
            f'<li class="goal {g.state}"><a href="{e(g.href)}"><span class="goal-label">{e(g.label)}</span>'
            f'<span class="goal-value">{e(g.value)}</span><span class="goal-detail">{e(g.detail)}</span>'
            f'{badge(g.state)}</a></li>' for g in gs if g.group == group)
    return (f'<section class="verdict {state}" aria-labelledby="verdict-h"><div class="hero">'
            f'<p class="hero-num">{met}<span>/{len(gs)}</span></p><div><h2 id="verdict-h">{badge(state, verdict)}</h2>'
            f'<p class="muted">목표를 만족한 지표 수</p></div></div>'
            f'<h3 class="group-title">테스트 결과와 커버리지</h3><ul class="goals test">{tiles("test")}</ul>'
            f'<h3 class="group-title">정적 분석 · 메트릭 · 주석</h3><ul class="goals quality">{tiles("quality")}</ul></section>')


def index_page(d: Dashboard) -> str:
    """Overview page."""
    gs = goals(d)
    rows = [[(e(lv.label), lv.label)] + [pct_cell(lv.metric(k)) for k, _ in METRICS]
            for lv in d.levels if lv.available]
    chart = (legend(d.levels) + overview_chart(d.levels) +
             f'<details class="table-view"><summary>표로 보기</summary>'
             f'{table("테스트 수준별 성공률과 커버리지", [("수준", False)] + [(n, True) for _, n in METRICS], rows)}</details>')
    cards = "".join(level_card(lv) for lv in d.levels) + quality_cards(d)
    body = (heading(f"{d.sprint} 품질 대시보드", "테스트와 정적 분석 결과를 CLAUDE.md의 목표와 비교합니다. "
                    "타일이나 카드를 누르면 상세 결과로 이동합니다.")
            + goal_strip(gs)
            + card("테스트 성공률과 커버리지", chart, '<p class="card-note">수준별 막대, 0–100%</p>')
            + f'<div class="tiles">{cards}</div>')
    return page(d, "index", "개요", body)


def level_card(lv: Level) -> str:
    """Summary card of one test level."""
    if not lv.available:
        return (f'<a class="tile" href="{lv.kind}.html"><h3><span class="key s{SLOT[lv.kind]}" aria-hidden="true"></span>'
                f'{e(lv.label)}</h3><p class="muted">결과 없음</p><span class="more">상세 보기</span></a>')
    s = lv.success
    stats = "".join(f'<div><dt>{e(n)}</dt><dd>{pct_text(lv.metric(k).pct) if lv.metric(k) else "–"}</dd></div>'
                    for k, n in METRICS)
    return (f'<a class="tile" href="{lv.kind}.html"><h3><span class="key s{SLOT[lv.kind]}" aria-hidden="true"></span>'
            f'{e(lv.label)}</h3><p class="tile-big">{s.covered:,}<span>/{s.total:,} 통과</span></p>'
            f'<dl class="stats">{stats}</dl><span class="more">상세 보기</span></a>')


def quality_cards(d: Dashboard) -> str:
    """Summary cards of Cppcheck, Lizard and CLOC."""
    q = d.quality
    cpp = "–" if q.cppcheck is None else f"{len(q.cppcheck):,}건"
    fn = q.functions or []
    ccn_bad = sum(not f.ccn_ok for f in fn)
    len_bad = sum(not f.length_ok for f in fn)
    cm = q.comments or []
    ratio = pct_text(overall_comment_ratio(cm)) if cm else "–"
    return (f'<a class="tile" href="cppcheck.html"><h3>Cppcheck</h3><p class="tile-big">{cpp}<span> 위반</span></p>'
            f'<p class="muted">검사 파일 {len(q.source_files)}개 · 기본 룰</p><span class="more">상세 보기</span></a>'
            f'<a class="tile" href="lizard.html"><h3>Lizard</h3><p class="tile-big">{ccn_bad + len_bad:,}건<span> 위반</span></p>'
            f'<p class="muted">함수 {len(fn)}개 · CCN 위반 {ccn_bad} · 길이 위반 {len_bad}</p><span class="more">상세 보기</span></a>'
            f'<a class="tile" href="cloc.html"><h3>CLOC</h3><p class="tile-big">{ratio}<span> 주석률</span></p>'
            f'<p class="muted">파일 {len(cm)}개 · 기준 파일마다 {pct_text(MIN_COMMENT_RATIO)} 이상</p>'
            f'<span class="more">상세 보기</span></a>')


def level_page(d: Dashboard, lv: Level) -> str:
    """Detail page of one test level."""
    if not lv.available:
        body = heading(lv.label, "결과가 없습니다. <code>run_tests.py " + e(lv.kind) + "</code>를 실행하거나 "
                       "<code>dashboard.py --refresh</code>로 다시 만드세요.")
        return page(d, lv.kind, lv.label, body)
    targets = COVERAGE_TARGETS.get(lv.kind, {})
    rows = []
    for k, n in METRICS:
        r = lv.metric(k)
        goal = 100.0 if k == "success" else targets.get(k)
        name = n + (" · 목표" if goal is not None else "")
        rows.append((name, r.pct if r else None, f"{n}\n{pct_text(r.pct) if r else '–'} ({frac(r)})"
                     + (f"\n목표 {pct_text(goal)}" if goal is not None else "")))
    if lv.kind == "system" and lv.requirements:
        r = lv.requirements
        rows.append(("요구사항 · 목표", r.pct, f"요구사항 커버리지 (스프린트 범위)\n{pct_text(r.pct)} ({frac(r)})\n목표 100%"))
    s = lv.success
    kpis = (f'<dl class="kpis"><div><dt>테스트</dt><dd>{s.total:,}</dd></div><div><dt>통과</dt><dd>{s.covered:,}</dd></div>'
            f'<div><dt>실패</dt><dd>{s.total - s.covered:,}</dd></div>'
            f'<div><dt>건너뜀</dt><dd>{sum(c.status == "skipped" for c in lv.cases):,}</dd></div>'
            f'<div><dt>실행 시각</dt><dd class="small">{e(lv.run_at or "–")}</dd></div></dl>')
    chart = hbar_chart(rows, f"s{SLOT[lv.kind]}", f"{lv.label} 결과와 커버리지")
    note = ""
    if lv.kind == "system" and lv.requirements_all and lv.requirements_all != lv.requirements:
        note = (f'<p class="card-note">요구사항 커버리지는 스프린트 범위 기준입니다(DEC-025). SRS 전체 기준은 '
                f'{pct_text(lv.requirements_all.pct)} ({frac(lv.requirements_all)})이며 참고용입니다.</p>')
    body = (heading(lv.label, f"{e(lv.label)}의 실행 결과와 소스 파일별 커버리지입니다. "
                    + (f'<a href="coverage/{lv.kind}/index.html">llvm-cov 상세 리포트</a>' if lv.html_report else ""))
            + kpis + card("결과와 커버리지", chart + note)
            + card("테스트 파일별 결과", test_file_table(lv))
            + card("소스 파일별 커버리지", coverage_table(lv, targets))
            + card("테스트 케이스", case_table(lv)))
    return page(d, lv.kind, lv.label, body)


def test_file_table(lv: Level) -> str:
    """Results per test source file."""
    rows = []
    for f in lv.files():
        run = f.tests - f.skipped
        r = Ratio(f.passed, run)
        state = "ok" if f.failed == 0 else "fail"
        rows.append([(f'<code>{e(f.name)}</code>', f.name), (f"{f.tests:,}", f.tests), (f"{f.passed:,}", f.passed),
                     (f"{f.failed:,}", f.failed), (f"{f.skipped:,}", f.skipped), (f"{f.time * 1000:.1f} ms", f.time),
                     (f"{pct_text(r.pct)} {badge(state, '통과' if state == 'ok' else '실패')}", r.pct or 0)])
    s = lv.success
    foot = ["합계", f"{len(lv.cases):,}", f"{s.covered:,}", f"{s.total - s.covered:,}",
            f"{sum(c.status == 'skipped' for c in lv.cases):,}", f"{sum(c.time for c in lv.cases) * 1000:.1f} ms",
            pct_text(s.pct)]
    head = [("테스트 파일", False), ("테스트", True), ("통과", True), ("실패", True), ("건너뜀", True),
            ("시간", True), ("성공률", True)]
    return table(f"{lv.label}: 테스트 파일별 결과", head, rows, foot)


def coverage_table(lv: Level, targets: dict[str, float]) -> str:
    """Coverage per source file and per coverage metric."""
    if not lv.coverage:
        return '<p class="muted">커버리지 데이터(coverage.json)가 없습니다. <code>dashboard.py --refresh</code>로 다시 측정하세요.</p>'
    rows = [[(f'<code>{e(name)}</code>', name)] + [pct_cell(m.get(k), targets.get(k)) for k, _ in COV_METRICS]
            for name, m in lv.coverage.items()]
    foot = ["전체"] + [pct_cell(lv.totals.get(k), targets.get(k))[0] for k, _ in COV_METRICS]
    head = [("소스 파일", False)] + [(n + (" (목표)" if k in targets else ""), True) for k, n in COV_METRICS]
    return table(f"{lv.label}: 소스 파일별 커버리지", head, rows, foot)


def case_table(lv: Level) -> str:
    """Every test case, collapsed by default."""
    word = {"passed": ("ok", "통과"), "failed": ("fail", "실패"), "skipped": ("na", "건너뜀")}
    rows = []
    for c in lv.cases:
        st, w = word[c.status]
        msg = f'<div class="fail-msg">{e(c.message)}</div>' if c.message else ""
        rows.append([(e(c.suite), c.suite), (f"{e(c.name)}{msg}", c.name),
                     (f'<code>{e(c.file.split("/")[-1])}:{c.line}</code>', f"{c.file}:{c.line:06d}"),
                     (badge(st, w), c.status), (f"{c.time * 1000:.1f} ms", c.time)])
    head = [("스위트", False), ("테스트", False), ("위치", False), ("결과", False), ("시간", True)]
    failed = sum(c.status == "failed" for c in lv.cases)
    return (f'<details{" open" if failed else ""}><summary>테스트 케이스 {len(lv.cases):,}개 '
            f'(실패 {failed}개)</summary>{table(f"{lv.label}: 테스트 케이스", head, rows)}</details>')


def cppcheck_page(d: Dashboard) -> str:
    """Cppcheck: result of every source file and every finding."""
    q = d.quality
    if q.cppcheck is None:
        return page(d, "cppcheck", "Cppcheck", heading("Cppcheck", "결과가 없습니다. 품질 게이트를 실행하세요."))
    per = {f: [x for x in q.cppcheck if x.file == f] for f in q.source_files}
    for x in q.cppcheck:
        per.setdefault(x.file, []).append(x)
    rows = []
    for f, xs in sorted(per.items()):
        sev = ", ".join(sorted({x.severity for x in xs})) or "–"
        rows.append([(f'<code>{e(f)}</code>', f), (f"{len(xs):,}", len(xs)), (e(sev), sev),
                     (badge("ok" if not xs else "fail", "위반 없음" if not xs else "위반"), len(xs))])
    files = table("Cppcheck: 파일별 결과", [("파일", False), ("위반", True), ("심각도", False), ("판정", False)], rows,
                  ["전체", f"{len(q.cppcheck):,}", "", badge("ok" if not q.cppcheck else "fail")])
    if q.cppcheck:
        frows = [[(f'<code>{e(x.file)}:{x.line}</code>', f"{x.file}:{x.line:06d}"), (e(x.severity), x.severity),
                  (f'<code>{e(x.rule)}</code>', x.rule), (e(x.message), x.message)] for x in q.cppcheck]
        findings = table("Cppcheck: 위반 목록", [("위치", False), ("심각도", False), ("룰", False), ("내용", False)], frows)
    else:
        findings = f'<p class="empty">{badge("ok", "위반 0건")} 모든 파일이 Cppcheck 기본 룰을 만족합니다.</p>'
    kpis = (f'<dl class="kpis"><div><dt>위반</dt><dd>{len(q.cppcheck):,}</dd></div>'
            f'<div><dt>검사 파일</dt><dd>{len(per):,}</dd></div>'
            f'<div><dt>위반 파일</dt><dd>{sum(bool(v) for v in per.values()):,}</dd></div></dl>')
    body = (heading("Cppcheck", "기본 룰(warning, style, performance, portability, --inconclusive) 결과입니다. "
                    "목표는 위반 0건이며 억제는 허용하지 않습니다(CLAUDE.md 2.2).")
            + kpis + card("위반 목록", findings) + card("파일별 결과", files))
    return page(d, "cppcheck", "Cppcheck", body)


def lizard_page(d: Dashboard) -> str:
    """Lizard: every function with its length and cyclomatic complexity."""
    fn = d.quality.functions
    if fn is None:
        return page(d, "lizard", "Lizard", heading("Lizard", "결과(lizard_functions.csv)가 없습니다. "
                                                     "<code>dashboard.py --refresh</code>로 다시 만드세요."))
    ccn_bad = sum(not f.ccn_ok for f in fn)
    len_bad = sum(not f.length_ok for f in fn)
    rows = []
    for f in fn:
        ok = f.ccn_ok and f.length_ok
        why = ", ".join(w for w, bad in (("CCN", not f.ccn_ok), ("길이", not f.length_ok)) if bad)
        rows.append([(f'<code>{e(f.file)}</code>', f.file), (f'<code>{e(f.name)}</code>', f.name),
                     (f"{f.start}–{f.end}", f.start), (f"{f.length}", f.length), (f"{f.nloc}", f.nloc),
                     (f"{f.ccn}", f.ccn), (f"{f.params}", f.params),
                     (badge("ok" if ok else "fail", "만족" if ok else f"위반: {why}"), 0 if ok else 1)])
    head = [("파일", False), ("함수", False), ("라인", True), (f"길이 (≤ {LIZARD_MAX_LENGTH})", True), ("NLOC", True),
            (f"CCN (≤ {LIZARD_MAX_CCN})", True), ("매개변수", True), ("판정", False)]
    kpis = (f'<dl class="kpis"><div><dt>함수</dt><dd>{len(fn):,}</dd></div><div><dt>CCN 위반</dt><dd>{ccn_bad:,}</dd></div>'
            f'<div><dt>길이 위반</dt><dd>{len_bad:,}</dd></div>'
            f'<div><dt>최대 CCN</dt><dd>{max((f.ccn for f in fn), default=0)}</dd></div>'
            f'<div><dt>최대 길이</dt><dd>{max((f.length for f in fn), default=0)}</dd></div></dl>')
    body = (heading("Lizard", f"함수마다 길이 {LIZARD_MAX_LENGTH}라인 이하, 순환 복잡도 {LIZARD_MAX_CCN} 이하를 "
                    "만족해야 합니다(CLAUDE.md 2.3). 같은 위치의 점은 하나로 합쳐 표시합니다.")
            + kpis + card("함수 길이와 순환 복잡도", scatter_chart(fn) +
                          '<ul class="legend"><li><span class="key dot-key s1" aria-hidden="true"></span>기준 만족</li>'
                          '<li><span class="key dot-key bad" aria-hidden="true"></span>위반</li></ul>')
            + card("전체 함수", table("Lizard: 전체 함수", head, rows)))
    return page(d, "lizard", "Lizard", body)


def cloc_page(d: Dashboard) -> str:
    """CLOC: comment ratio of every source file."""
    cm = d.quality.comments
    if cm is None:
        return page(d, "cloc", "CLOC", heading("CLOC", "결과가 없습니다. 품질 게이트를 실행하세요."))
    ordered = sorted(cm, key=lambda c: c.ratio)
    bars = [(c.file.removeprefix("src/"), c.ratio, f"{c.file}\n주석률 {pct_text(c.ratio)}\n주석 {c.comment:,} · 코드 {c.code:,}")
            for c in ordered]
    chart = hbar_chart(bars, "s1", "파일별 주석률", (MIN_COMMENT_RATIO, f"기준 {pct_text(MIN_COMMENT_RATIO)}"), 270)
    rows = [[(f'<code>{e(c.file)}</code>', c.file), (f"{c.code:,}", c.code), (f"{c.comment:,}", c.comment),
             (f"{c.blank:,}", c.blank), (pct_text(c.ratio), c.ratio),
             (badge("ok" if c.ratio >= MIN_COMMENT_RATIO else "fail", "만족" if c.ratio >= MIN_COMMENT_RATIO else "미달"),
              c.ratio)] for c in cm]
    total = overall_comment_ratio(cm)
    foot = ["전체", f"{sum(c.code for c in cm):,}", f"{sum(c.comment for c in cm):,}", f"{sum(c.blank for c in cm):,}",
            pct_text(total), ""]
    head = [("파일", False), ("코드", True), ("주석", True), ("공백", True), ("주석률", True), ("판정", False)]
    low = sum(c.ratio < MIN_COMMENT_RATIO for c in cm)
    kpis = (f'<dl class="kpis"><div><dt>전체 주석률</dt><dd>{pct_text(total)}</dd></div>'
            f'<div><dt>최저</dt><dd>{pct_text(ordered[0].ratio) if ordered else "–"}</dd></div>'
            f'<div><dt>파일</dt><dd>{len(cm):,}</dd></div><div><dt>기준 미달</dt><dd>{low:,}</dd></div></dl>')
    body = (heading("CLOC 주석률", f"주석률 = 주석 줄 ÷ (코드 줄 + 주석 줄). 파일마다 {pct_text(MIN_COMMENT_RATIO)} "
                    "이상이어야 합니다(CLAUDE.md 2.4). 막대는 주석률이 낮은 파일부터 정렬합니다.")
            + kpis + card("파일별 주석률", chart) + card("전체 파일", table("CLOC: 파일별 주석률", head, rows, foot)))
    return page(d, "cloc", "CLOC", body)


def render_all(d: Dashboard) -> dict[str, str]:
    """File name -> HTML of every page."""
    pages = {"index.html": index_page(d), "cppcheck.html": cppcheck_page(d),
             "lizard.html": lizard_page(d), "cloc.html": cloc_page(d)}
    pages.update({f"{lv.kind}.html": level_page(d, lv) for lv in d.levels})
    return pages
