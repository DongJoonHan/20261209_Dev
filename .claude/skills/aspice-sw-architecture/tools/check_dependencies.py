#!/usr/bin/env python3
"""Check that SW components talk to each other only through their interface headers.

Layout convention (see the aspice-sw-architecture skill):
  src/<component>/...           one directory per component
  src/<component>/*_if.h        the component's public interface header(s)
  src/common/                   shared basic types (Std_Types.h etc.), usable by everyone

Rules:
  ARCH-01 a file may include another component's header only if it is a *_if.h
  ARCH-02 the component dependency graph has no cycles
  ARCH-03 every component has at least one *_if.h
It also prints fan-out / fan-in per component (coupling metrics for the design document).

Usage:  python check_dependencies.py src [--common common] [--json deps.json]
Exit code: 0 = no violations, 1 = violations, 2 = usage error.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from collections import defaultdict
from pathlib import Path

INCLUDE_RE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.MULTILINE)


def component_of(path: Path, root: Path) -> str | None:
    """Return the component directory name a file belongs to, or None for files in root."""
    rel = path.relative_to(root)
    return rel.parts[0] if len(rel.parts) > 1 else None


def find_cycles(graph: dict[str, set[str]]) -> list[list[str]]:
    """Return the dependency cycles found by depth-first search (each listed once)."""
    cycles: list[list[str]] = []
    seen_keys: set[tuple] = set()
    state: dict[str, int] = {}
    stack: list[str] = []

    def visit(node: str) -> None:
        state[node] = 1
        stack.append(node)
        for nxt in sorted(graph.get(node, ())):
            if state.get(nxt) == 1:
                cyc = stack[stack.index(nxt):]
                key = tuple(sorted(cyc))
                if key not in seen_keys:
                    seen_keys.add(key)
                    cycles.append(cyc + [nxt])
            elif state.get(nxt) is None:
                visit(nxt)
        stack.pop()
        state[node] = 2

    for n in sorted(graph):
        if state.get(n) is None:
            visit(n)
    return cycles


def main() -> int:
    """Scan the source tree, report violations and coupling, and return the exit code."""
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("root", help="source root, e.g. src")
    ap.add_argument("--common", default="common", help="shared-types directory name (default common)")
    ap.add_argument("--json", help="write the dependency graph and violations as JSON")
    args = ap.parse_args()

    root = Path(args.root)
    if not root.is_dir():
        print(f"not a directory: {root}", file=sys.stderr)
        return 2
    files = sorted(p for p in root.rglob("*") if p.suffix in (".c", ".h"))
    by_name: dict[str, list[Path]] = defaultdict(list)
    for f in files:
        by_name[f.name].append(f)

    components = sorted({c for f in files if (c := component_of(f, root)) and c != args.common})
    graph: dict[str, set[str]] = {c: set() for c in components}
    violations: list[str] = []

    for f in files:
        src_comp = component_of(f, root)
        text = f.read_text(encoding="utf-8", errors="replace")
        for inc in INCLUDE_RE.findall(text):
            targets = by_name.get(Path(inc).name, [])
            for t in targets:
                dst_comp = component_of(t, root)
                if dst_comp in (None, src_comp, args.common):
                    continue
                if src_comp and src_comp != args.common:
                    graph[src_comp].add(dst_comp)
                if not t.name.endswith("_if.h"):
                    violations.append(
                        f"ARCH-01 {f}: includes {inc} from component '{dst_comp}' "
                        f"(only *_if.h may be used across components)")

    for cyc in find_cycles(graph):
        violations.append("ARCH-02 dependency cycle: " + " -> ".join(cyc))
    for c in components:
        if not any(p.name.endswith("_if.h") for p in (root / c).rglob("*.h")):
            violations.append(f"ARCH-03 component '{c}' has no *_if.h interface header")

    fan_in = {c: sum(c in deps for deps in graph.values()) for c in components}
    print(f"{'component':24s} {'fan-out':>7s} {'fan-in':>6s}  depends on")
    for c in components:
        print(f"{c:24s} {len(graph[c]):7d} {fan_in[c]:6d}  {', '.join(sorted(graph[c])) or '-'}")
    print(f"\nViolations: {len(violations)}")
    for v in violations:
        print("  " + v)

    if args.json:
        Path(args.json).write_text(json.dumps({
            "graph": {c: sorted(d) for c, d in graph.items()},
            "fan_in": fan_in,
            "violations": violations,
        }, indent=2), encoding="utf-8")
    return 1 if violations else 0


if __name__ == "__main__":
    sys.exit(main())
