#!/usr/bin/env python3
"""Parse every C# file of the project with tree-sitter and report syntax errors.

Usage:
    python3 Tools/check_syntax.py [project_root]

Requires: pip install tree_sitter==0.21.3 tree_sitter_languages
"""
import sys
import pathlib

try:
    from tree_sitter_languages import get_parser
except ImportError:  # pragma: no cover
    print("tree_sitter_languages is not installed:")
    print("    python3 -m venv .venv && .venv/bin/pip install tree_sitter==0.21.3 tree_sitter_languages")
    sys.exit(2)

ERROR_NODES = {"ERROR", "MISSING"}


def walk(node):
    yield node
    for child in node.children:
        yield from walk(child)


def main() -> int:
    root = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else ".").resolve()
    files = sorted(root.rglob("*.cs"))
    if not files:
        print("no C# files found under", root)
        return 1

    parser = get_parser("c_sharp")
    total_errors = 0

    for path in files:
        source = path.read_bytes()
        tree = parser.parse(source)
        problems = []
        for node in walk(tree.root_node):
            if node.type in ERROR_NODES or node.is_missing:
                row = node.start_point[0] + 1
                col = node.start_point[1] + 1
                snippet = source[node.start_byte:node.end_byte][:60].decode("utf-8", "replace")
                problems.append((row, col, node.type, snippet.replace("\n", " ")))
        rel = path.relative_to(root)
        if problems:
            total_errors += len(problems)
            print(f"FAIL {rel}")
            for row, col, kind, snippet in problems:
                print(f"     {row}:{col}  {kind}  {snippet!r}")
        else:
            print(f"ok   {rel}  ({len(source.splitlines())} lines)")

    print()
    print(f"{len(files)} files checked, {total_errors} syntax problems")
    return 0 if total_errors == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
