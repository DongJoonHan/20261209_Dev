#!/usr/bin/env python3
"""Check C sources against the project coding rules that Cppcheck/Lizard/CLOC do not cover.

Rules (IDs match CLAUDE.md 2.4 and 2.5):
  CR-02  no `void` return type; exactly one `return`, as the last statement
  CR-03  block nesting depth <= 4; parameters <= 5; an empty list must be written (void)
  CR-04  no malloc/calloc/realloc/free, no goto, no direct recursion
  DOC-01 the Doxygen block of every function has @brief, @return, @param (if any
         parameters), @par Complexity, @author <model>, @date YYYY-MM-DD and
         @par Review followed by 미완료 or 완료

Complexity and length (Lizard), comment ratio (CLOC) and static analysis (Cppcheck)
are run by quality_gate.py, not here.

The parser is a lightweight scanner, not a full C front end: it handles comments,
string/char literals, preprocessor lines and function definitions at file scope.

Usage:
  python3 quality_check.py src
  python3 quality_check.py src/a.c --json report.json
Exit code: 0 = no violations, 1 = violations found, 2 = usage error.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from dataclasses import asdict, dataclass
from pathlib import Path

FORBIDDEN_CALLS = ("malloc", "calloc", "realloc", "free")
NON_FUNC_KEYWORDS = {"if", "for", "while", "switch", "return", "sizeof", "do", "else"}
MAX_DEPTH = 4
MAX_PARAMS = 5
DOC_REQUIRED = [
    ("@brief", r"@brief\s+\S"),
    ("@return", r"@return\s+\S"),
    # `\s*(?:\*\s*)?` skips the leading " * " when the text continues on the next comment line
    ("@par Complexity", r"@par\s+Complexity\s*(?:\*\s*)?[^\s*]"),
    ("@author <model>", r"@author\s+\S"),
    ("@date YYYY-MM-DD", r"@date\s+\d{4}-\d{2}-\d{2}"),
    ("@par Review (미완료|완료 — <검토자>, <날짜>)", r"@par\s+Review\s*(?:\*\s*)?(미완료|완료)"),
]


@dataclass
class Violation:
    """One rule violation at a file location."""
    rule: str
    file: str
    line: int
    message: str


def split_code_and_comments(text: str) -> str:
    """Return the text with comments and literal contents blanked (newlines kept)."""
    out: list[str] = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if c == "/" and nxt == "/":
            while i < n and text[i] != "\n":
                out.append(" ")
                i += 1
            continue
        if c == "/" and nxt == "*":
            out.append("  ")
            i += 2
            while i < n and not (text[i] == "*" and i + 1 < n and text[i + 1] == "/"):
                out.append("\n" if text[i] == "\n" else " ")
                i += 1
            out.append("  ")
            i += 2
            continue
        if c in "\"'":
            quote = c
            out.append(c)
            i += 1
            while i < n and text[i] != quote and text[i] != "\n":
                step = 2 if text[i] == "\\" and i + 1 < n else 1
                out.append(" " * step)
                i += step
            if i < n and text[i] == quote:
                out.append(quote)
                i += 1
            continue
        out.append(c)
        i += 1
    return "".join(out)


def blank_preprocessor(code: str) -> str:
    """Blank out preprocessor directives (including continued lines).

    Lines are replaced by spaces of the same length so offsets still match the original text.
    """
    lines = code.split("\n")
    cont = False
    for idx, ln in enumerate(lines):
        if cont or ln.lstrip().startswith("#"):
            cont = ln.rstrip().endswith("\\")
            lines[idx] = " " * len(ln)
    return "\n".join(lines)


def line_of(code: str, offset: int) -> int:
    """1-based line number of a character offset."""
    return code.count("\n", 0, offset) + 1


def find_matching_brace(code: str, start: int) -> int:
    """Index of the '}' closing the '{' at `start`, or -1."""
    depth = 0
    for i in range(start, len(code)):
        if code[i] == "{":
            depth += 1
        elif code[i] == "}":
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


def signature(code: str, sig_start: int, brace: int):
    """Return (name, return type, param text, name offset) of a definition, or None."""
    sig = code[sig_start:brace]
    close = sig.rfind(")")
    if close < 0:
        return None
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
    ret_type = head[:m.start()].strip()
    if not ret_type or re.search(r"[=;]", ret_type) or re.search(r"\b(struct|union|enum)\s+\w+\s*$", head):
        return None
    return m.group(1), ret_type, sig[open_ + 1:close], sig_start + m.start()


def check_function(path: str, text: str, code: str, sig_start: int, brace: int, end: int) -> list[Violation] | None:
    """Check one function definition; None when the braces are not a function body."""
    sig = signature(code, sig_start, brace)
    if sig is None:
        return None
    name, ret_type, param_text, name_off = sig
    line_no = line_of(code, name_off)
    body = code[brace + 1:end]
    body_line = line_of(code, brace)
    out: list[Violation] = []

    def add(rule: str, msg: str, at: int = line_no) -> None:
        out.append(Violation(rule, path, at, f"{name}: {msg}"))

    # CR-02 return value and single exit
    if re.fullmatch(r"(?:(?:static|inline|extern|const)\s+)*void", ret_type):
        add("CR-02", "returns void; return a value or Std_ReturnType")
    returns = list(re.finditer(r"\breturn\b", body))
    if len(returns) != 1:
        add("CR-02", f"{len(returns)} return statements; exactly one is required")
    else:
        semi = body.find(";", returns[0].start())
        if semi < 0 or body[semi + 1:].strip():
            add("CR-02", "return is not the last statement",
                body_line + body.count("\n", 0, returns[0].start()))

    # CR-03 nesting and parameters
    depth = maxdepth = 0
    for ch in body:
        if ch == "{":
            depth += 1
            maxdepth = max(maxdepth, depth)
        elif ch == "}":
            depth -= 1
    if maxdepth > MAX_DEPTH:
        add("CR-03", f"nesting depth {maxdepth} > {MAX_DEPTH}")
    params, empty = count_params(param_text)
    if params > MAX_PARAMS:
        add("CR-03", f"{params} parameters > {MAX_PARAMS}")
    if empty:
        add("CR-03", "empty parameter list; write (void)")

    # CR-04 forbidden constructs
    for call in FORBIDDEN_CALLS:
        for fm in re.finditer(rf"\b{call}\s*\(", body):
            add("CR-04", f"dynamic memory call {call}()", body_line + body.count("\n", 0, fm.start()))
    for gm in re.finditer(r"\bgoto\b", body):
        add("CR-04", "goto", body_line + body.count("\n", 0, gm.start()))
    if re.search(rf"\b{re.escape(name)}\s*\(", body):
        add("CR-04", "direct recursion")

    # DOC-01 function header comment (comments are blank in `code`, present in `text`)
    blocks = re.findall(r"/\*\*.*?\*/", text[sig_start:name_off], re.S)
    doc = blocks[-1] if blocks else ""
    if not doc:
        add("DOC-01", "no Doxygen comment block before the function")
    else:
        missing = [label for label, pat in DOC_REQUIRED if not re.search(pat, doc)]
        if params > 0 and not re.search(r"@param", doc):
            missing.insert(1, "@param")
        if missing:
            add("DOC-01", "Doxygen block lacks " + ", ".join(missing))
    return out


def analyse_file(path: Path) -> list[Violation]:
    """Return every violation in one file."""
    text = path.read_text(encoding="utf-8", errors="replace").replace("\r\n", "\n")
    code = blank_preprocessor(split_code_and_comments(text))
    violations: list[Violation] = []
    i, depth, stmt_start = 0, 0, 0
    while i < len(code):
        ch = code[i]
        if depth == 0 and ch in ";}":
            stmt_start = i + 1
        if ch == "{":
            if depth == 0:
                end = find_matching_brace(code, i)
                if end < 0:
                    break
                if code[stmt_start:i].rstrip().endswith(")"):
                    res = check_function(str(path), text, code, stmt_start, i, end)
                    if res is not None:
                        violations += res
                        i = stmt_start = end + 1
                        continue
            depth += 1
        elif ch == "}":
            depth -= 1
        i += 1
    return violations


def main() -> int:
    """Run the checks and print a report; return the exit code."""
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")   # Korean/em dash on Windows consoles
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("paths", nargs="+")
    ap.add_argument("--json", help="write violations as JSON to this file")
    args = ap.parse_args()
    files: list[Path] = []
    for p in map(Path, args.paths):
        if p.is_dir():
            files += sorted(q for q in p.rglob("*") if q.suffix in (".c", ".h"))
        elif p.exists():
            files.append(p)
    if not files:
        print("no C files found", file=sys.stderr)
        return 2
    violations = [v for f in files for v in analyse_file(f)]
    print(f"Checked {len(files)} files. Violations: {len(violations)}")
    for v in violations:
        print(f"  {v.rule} {v.file}:{v.line}: {v.message}")
    if args.json:
        Path(args.json).write_text(json.dumps([asdict(v) for v in violations], indent=2,
                                              ensure_ascii=False), encoding="utf-8")
    return 1 if violations else 0


if __name__ == "__main__":
    sys.exit(main())
