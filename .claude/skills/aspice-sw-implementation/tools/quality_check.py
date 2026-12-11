#!/usr/bin/env python3
"""Check C sources against the automated source-code quality criteria in CLAUDE.md.

Checked rules (IDs match CLAUDE.md):
  QC-03 cyclomatic complexity <= --max-complexity (default 10)
  QC-04 function body code lines <= --max-lines (default 50; blank and comment-only lines excluded)
  QC-05 block nesting depth <= --max-depth (default 4)
  QC-06 parameters <= --max-params (default 5); an empty list must be written (void)
  QC-07 no `void` return type
  QC-08 exactly one `return`, and it is the last statement of the function
  QC-09 per-file comment ratio >= --min-comment-ratio (default 30%)
        ratio = lines containing a comment / non-blank lines
  QC-10 no malloc/calloc/realloc/free, no goto, no direct recursion
QC-02 (warning-free build) is checked by the compiler, not here.

The parser is a lightweight scanner, not a full C front end: it handles comments,
string/char literals, preprocessor lines and function definitions at file scope.
Function-like macros containing braces are not analysed.

Usage:
  python quality_check.py src/                 # every .c/.h under src/
  python quality_check.py src/a.c src/b.c --json report.json
Exit code: 0 = no violations, 1 = violations found, 2 = usage error.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from dataclasses import dataclass, asdict, field
from pathlib import Path

DECISION_RE = re.compile(r"\b(if|for|while|case)\b|&&|\|\||\?")
FORBIDDEN_CALLS = ("malloc", "calloc", "realloc", "free")
NON_FUNC_KEYWORDS = {"if", "for", "while", "switch", "return", "sizeof", "do", "else"}


@dataclass
class Violation:
    """One rule violation at a file location."""
    rule: str
    file: str
    line: int
    message: str


@dataclass
class FunctionInfo:
    """Metrics of one function definition."""
    name: str
    file: str
    line: int
    complexity: int
    code_lines: int
    depth: int
    params: int
    returns: int
    violations: list = field(default_factory=list)


def split_code_and_comments(text: str) -> tuple[str, set[int]]:
    """Return (code with comments/literals blanked, set of 1-based lines holding a comment).

    Newlines are preserved so offsets map back to the original line numbers.
    String and char literal contents are replaced by spaces.
    """
    out: list[str] = []
    comment_lines: set[int] = set()
    i, n, line = 0, len(text), 1
    while i < n:
        c = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if c == "/" and nxt == "/":
            comment_lines.add(line)
            while i < n and text[i] != "\n":
                out.append(" ")
                i += 1
            continue
        if c == "/" and nxt == "*":
            comment_lines.add(line)
            out.append("  ")
            i += 2
            while i < n and not (text[i] == "*" and i + 1 < n and text[i + 1] == "/"):
                if text[i] == "\n":
                    line += 1
                    comment_lines.add(line)
                    out.append("\n")
                else:
                    out.append(" ")
                i += 1
            out.append("  ")
            i += 2
            continue
        if c in "\"'":
            quote = c
            out.append(c)
            i += 1
            while i < n and text[i] != quote and text[i] != "\n":
                if text[i] == "\\" and i + 1 < n:
                    out.append("  ")
                    i += 2
                    continue
                out.append(" ")
                i += 1
            if i < n and text[i] == quote:
                out.append(quote)
                i += 1
            continue
        if c == "\n":
            line += 1
        out.append(c)
        i += 1
    return "".join(out), comment_lines


def blank_preprocessor(code: str) -> str:
    """Blank out preprocessor directives (including continued lines), keeping newlines."""
    lines = code.split("\n")
    cont = False
    for idx, ln in enumerate(lines):
        if cont or ln.lstrip().startswith("#"):
            cont = ln.rstrip().endswith("\\")
            lines[idx] = ""
    return "\n".join(lines)


def line_of(code: str, offset: int) -> int:
    """1-based line number of a character offset."""
    return code.count("\n", 0, offset) + 1


def find_matching(code: str, start: int, open_ch: str, close_ch: str) -> int:
    """Index of the bracket closing the one at `start`, or -1."""
    depth = 0
    for i in range(start, len(code)):
        if code[i] == open_ch:
            depth += 1
        elif code[i] == close_ch:
            depth -= 1
            if depth == 0:
                return i
    return -1


def count_params(param_text: str) -> tuple[int, bool]:
    """Return (parameter count, written-as-empty-parens) for a parameter list body."""
    inner = param_text.strip()
    if inner == "":
        return 0, True
    if inner == "void":
        return 0, False
    depth, count = 0, 1
    for ch in inner:
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth -= 1
        elif ch == "," and depth == 0:
            count += 1
    return count, False


def analyse_function(path: str, code: str, sig_start: int, brace: int, end: int,
                     max_: argparse.Namespace) -> FunctionInfo | None:
    """Analyse one function definition whose body spans code[brace:end+1]."""
    sig = code[sig_start:brace]
    close = sig.rfind(")")
    if close < 0:
        return None
    # find the '(' matching the last ')' of the signature
    depth, open_ = 0, -1
    for i in range(close, -1, -1):
        if sig[i] == ")":
            depth += 1
        elif sig[i] == "(":
            depth -= 1
            if depth == 0:
                open_ = i
                break
    if open_ < 0:
        return None
    head = sig[:open_]
    m = re.search(r"([A-Za-z_]\w*)\s*$", head)
    if not m or m.group(1) in NON_FUNC_KEYWORDS:
        return None
    name = m.group(1)
    ret_type = head[:m.start()].strip()
    if not ret_type or re.search(r"[=;]", ret_type) or re.search(r"\b(struct|union|enum)\s+\w+\s*$", head):
        return None
    params, empty = count_params(sig[open_ + 1:close])
    body = code[brace + 1:end]
    body_start_line = line_of(code, brace)
    line_no = line_of(code, sig_start + m.start())

    complexity = 1 + len(DECISION_RE.findall(body))
    code_lines = sum(1 for ln in body.split("\n") if ln.strip())
    depth = maxdepth = 0
    for ch in body:
        if ch == "{":
            depth += 1
            maxdepth = max(maxdepth, depth)
        elif ch == "}":
            depth -= 1
    returns = list(re.finditer(r"\breturn\b", body))

    info = FunctionInfo(name, path, line_no, complexity, code_lines, maxdepth, params, len(returns))
    v = info.violations

    def add(rule: str, msg: str, at: int = line_no) -> None:
        v.append(Violation(rule, path, at, f"{name}: {msg}"))

    if complexity > max_.max_complexity:
        add("QC-03", f"cyclomatic complexity {complexity} > {max_.max_complexity}")
    if code_lines > max_.max_lines:
        add("QC-04", f"{code_lines} code lines > {max_.max_lines}")
    if maxdepth > max_.max_depth:
        add("QC-05", f"nesting depth {maxdepth} > {max_.max_depth}")
    if params > max_.max_params:
        add("QC-06", f"{params} parameters > {max_.max_params}")
    if empty:
        add("QC-06", "empty parameter list; write (void)")
    if re.fullmatch(r"(?:(?:static|inline|extern|const)\s+)*void", ret_type):
        add("QC-07", "returns void; return a value or Std_ReturnType")
    if len(returns) != 1:
        add("QC-08", f"{len(returns)} return statements; exactly one is required")
    else:
        semi = body.find(";", returns[0].start())
        if semi < 0 or body[semi + 1:].strip():
            add("QC-08", "return is not the last statement of the function",
                body_start_line + body.count("\n", 0, returns[0].start()))
    for call in FORBIDDEN_CALLS:
        for fm in re.finditer(rf"\b{call}\s*\(", body):
            add("QC-10", f"dynamic memory call {call}()",
                body_start_line + body.count("\n", 0, fm.start()))
    for gm in re.finditer(r"\bgoto\b", body):
        add("QC-10", "goto", body_start_line + body.count("\n", 0, gm.start()))
    if re.search(rf"\b{re.escape(name)}\s*\(", body):
        add("QC-10", "direct recursion")
    return info


def analyse_file(path: Path, args: argparse.Namespace) -> tuple[list[FunctionInfo], list[Violation], float]:
    """Analyse one file: return its functions, its violations and its comment ratio."""
    text = path.read_text(encoding="utf-8", errors="replace").replace("\r\n", "\n")
    code, comment_lines = split_code_and_comments(text)
    code = blank_preprocessor(code)
    violations: list[Violation] = []

    raw_lines = text.split("\n")
    nonblank = [i + 1 for i, ln in enumerate(raw_lines) if ln.strip()]
    commented = [ln for ln in nonblank if ln in comment_lines]
    ratio = 100.0 * len(commented) / len(nonblank) if nonblank else 100.0
    if nonblank and ratio < args.min_comment_ratio:
        violations.append(Violation("QC-09", str(path), 1,
                          f"comment ratio {ratio:.1f}% < {args.min_comment_ratio:.0f}%"))

    functions: list[FunctionInfo] = []
    i, depth, stmt_start = 0, 0, 0
    while i < len(code):
        ch = code[i]
        if depth == 0 and ch in ";}":
            stmt_start = i + 1
        if ch == "{":
            if depth == 0:
                end = find_matching(code, i, "{", "}")
                if end < 0:
                    break
                prefix = code[stmt_start:i].rstrip()
                if prefix.endswith(")"):
                    info = analyse_function(str(path), code, stmt_start, i, end, args)
                    if info:
                        functions.append(info)
                        violations.extend(info.violations)
                        i, stmt_start = end + 1, end + 1
                        continue
            depth += 1
        elif ch == "}":
            depth -= 1
        i += 1
    return functions, violations, ratio


def collect(paths: list[str]) -> list[Path]:
    """Expand directories into their .c/.h files."""
    files: list[Path] = []
    for p in map(Path, paths):
        if p.is_dir():
            files += sorted(q for q in p.rglob("*") if q.suffix in (".c", ".h"))
        elif p.exists():
            files.append(p)
        else:
            print(f"not found: {p}", file=sys.stderr)
    return files


def main() -> int:
    """Run the checks and print a report; return the exit code."""
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("paths", nargs="+")
    ap.add_argument("--max-complexity", type=int, default=10)
    ap.add_argument("--max-lines", type=int, default=50)
    ap.add_argument("--max-depth", type=int, default=4)
    ap.add_argument("--max-params", type=int, default=5)
    ap.add_argument("--min-comment-ratio", type=float, default=30.0)
    ap.add_argument("--json", help="write a JSON report to this file")
    args = ap.parse_args()

    files = collect(args.paths)
    if not files:
        return 2
    all_funcs: list[FunctionInfo] = []
    all_viol: list[Violation] = []
    ratios: dict[str, float] = {}
    for f in files:
        funcs, viol, ratio = analyse_file(f, args)
        all_funcs += funcs
        all_viol += viol
        ratios[str(f)] = ratio

    print(f"{'file':40s} comment%")
    for f, r in ratios.items():
        print(f"{f:40s} {r:6.1f}")
    print(f"\n{'function':32s} {'CC':>3s} {'lines':>5s} {'depth':>5s} {'params':>6s} {'returns':>7s}")
    for fn in all_funcs:
        print(f"{fn.name:32s} {fn.complexity:3d} {fn.code_lines:5d} {fn.depth:5d} {fn.params:6d} {fn.returns:7d}")
    print(f"\nViolations: {len(all_viol)}")
    for v in all_viol:
        print(f"  {v.rule} {v.file}:{v.line}: {v.message}")

    if args.json:
        Path(args.json).write_text(json.dumps({
            "comment_ratio": ratios,
            "functions": [{k: val for k, val in asdict(fn).items() if k != "violations"} for fn in all_funcs],
            "violations": [asdict(v) for v in all_viol],
        }, indent=2, ensure_ascii=False), encoding="utf-8")
    return 1 if all_viol else 0


if __name__ == "__main__":
    sys.exit(main())
