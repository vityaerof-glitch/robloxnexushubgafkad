#!/usr/bin/env python3
"""Static sanity check for cross references between the project classes.

The script parses every C# file with tree-sitter and verifies that
`SomeProjectClass.Member` and `someLocal.SomeMember` actually exist.
It is not a compiler, but it catches the typos that would break the build
without a Unity installation available.

Usage:
    python3 Tools/check_api.py [project_root]
"""
from __future__ import annotations

import pathlib
import sys

try:
    from tree_sitter_languages import get_parser
except ImportError:  # pragma: no cover
    print("tree_sitter_languages is not installed")
    sys.exit(2)

# Members every UnityEngine.Object based class exposes.
UNITY_MEMBERS = {
    "transform", "gameObject", "name", "tag", "layer", "isActiveAndEnabled",
    "Start", "Update", "Awake", "OnEnable", "OnDisable", "Destroy", "GetComponent",
    "GetComponents", "GetComponentInChildren", "GetComponentInParent", "SendMessage",
    "CompareTag", "DontDestroyOnLoad", "hideFlags", "useGUILayout", "enabled",
}


def walk(node):
    yield node
    for child in node.children:
        yield from walk(child)


def text_of(node, source: bytes) -> str:
    return source[node.start_byte:node.end_byte].decode("utf-8", "replace")


def collect_classes(files):
    """class name -> set(member names)"""
    parser = get_parser("c_sharp")
    classes: dict[str, set[str]] = {}
    bases: dict[str, set[str]] = {}

    for path in files:
        source = path.read_bytes()
        tree = parser.parse(source)
        for node in walk(tree.root_node):
            if node.type != "class_declaration":
                continue
            name_node = node.child_by_field_name("name")
            if name_node is None:
                continue
            name = text_of(name_node, source)
            members = classes.setdefault(name, set())
            base_names = bases.setdefault(name, set())

            base = node.child_by_field_name("bases")
            if base is not None:
                for child in base.children:
                    if child.type == "base_list":
                        for b in walk(child):
                            if b.type in ("identifier", "qualified_name"):
                                base_names.add(text_of(b, source).split(".")[-1])

            body = node.child_by_field_name("body")
            if body is None:
                continue
            for member in walk(body):
                if member.type == "field_declaration":
                    for child in member.children:
                        if child.type == "variable_declaration":
                            for d in walk(child):
                                if d.type == "variable_declarator":
                                    members.add(text_of(d, source).split("=")[0].strip())
                elif member.type in ("method_declaration", "property_declaration", "event_declaration", "constructor_declaration"):
                    nm = member.child_by_field_name("name")
                    if nm is not None:
                        members.add(text_of(nm, source))
                elif member.type == "enum_declaration":
                    nm = member.child_by_field_name("name")
                    if nm is not None:
                        members.add(text_of(nm, source))
                        for c in walk(member):
                            if c.type == "enum_member_declaration":
                                members.add(text_of(c, source).split("=")[0].strip())
    return classes, bases


def collect_locals(files):
    """file -> list of (offset, name, type) for locals and parameters"""
    parser = get_parser("c_sharp")
    per_file: dict[pathlib.Path, list[tuple[int, str, str]]] = {}

    for path in files:
        source = path.read_bytes()
        tree = parser.parse(source)
        entries: list[tuple[int, str, str]] = []

        for node in walk(tree.root_node):
            if node.type == "variable_declaration":
                type_node = node.child_by_field_name("type")
                if type_node is None:
                    continue
                type_name = text_of(type_node, source).split(".")[-1]
                for d in walk(node):
                    if d.type == "variable_declarator":
                        name_node = d.child_by_field_name("name")
                        if name_node is not None:
                            entries.append((node.start_byte, text_of(name_node, source), type_name))
            elif node.type == "parameter":
                type_node = node.child_by_field_name("type")
                name_node = node.child_by_field_name("name")
                if type_node is None or name_node is None:
                    continue
                entries.append((node.start_byte, text_of(name_node, source),
                                text_of(type_node, source).split(".")[-1]))

        per_file[path] = entries
    return per_file


def lookup_local(entries, name, offset):
    """Latest declaration of `name` before `offset` inside the same file."""
    found = None
    for start, var_name, type_name in entries:
        if var_name == name and start <= offset:
            found = type_name
    return found


def main() -> int:
    root = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else ".").resolve()
    files = sorted(root.rglob("*.cs"))
    if not files:
        print("no C# files found")
        return 1

    parser = get_parser("c_sharp")
    classes, bases = collect_classes(files)
    locals_by_file = collect_locals(files)

    def known_members(class_name: str) -> set[str]:
        members = set(classes.get(class_name, set()))
        for base in bases.get(class_name, set()):
            members |= known_members(base)
        members |= UNITY_MEMBERS
        return members

    problems = []
    for path in files:
        source = path.read_bytes()
        tree = parser.parse(source)
        entries = locals_by_file.get(path, [])
        for node in walk(tree.root_node):
            if node.type != "member_access_expression":
                continue
            # The C# grammar does not expose field names for member accesses,
            # so the object and the member are taken positionally.
            parts = [c for c in node.children if c.type != "."]
            if len(parts) < 2:
                continue
            obj = parts[0]
            obj_name_node = parts[-1]
            if obj.type != "identifier" or obj_name_node.type != "identifier":
                continue
            obj_name = text_of(obj, source)
            member = text_of(obj_name_node, source)

            target = None
            if obj_name in classes:
                target = obj_name
            else:
                local_type = lookup_local(entries, obj_name, node.start_byte)
                if local_type in classes:
                    target = local_type

            if target is None:
                continue
            if member not in known_members(target):
                line = node.start_point[0] + 1
                problems.append(f"{path.relative_to(root)}:{line}: {obj_name}.{member} (unknown member of {target})")

    for problem in problems:
        print("FAIL", problem)
    print(f"\n{len(files)} files, {len(classes)} project types, {len(problems)} unresolved member accesses")
    return 0 if not problems else 1


if __name__ == "__main__":
    sys.exit(main())
