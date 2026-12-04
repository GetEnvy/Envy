#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# This file is part of Envy (getenvy.com) (C) 2016-2026
"""Fail when an EnvyTests module would silently not run.

EnvyTests modules register themselves with ENVY_REGISTER_TEST_MODULE (see
tests/test_framework.h), and test_main.cpp only runs registered modules. A
module whose entry point is never registered compiles and links but runs no
test, so this check runs before EnvyTests compiles.

It reads the sources EnvyTests.vcxproj compiles (explicit items plus the
tests/modules/*.cpp wildcard) and reports, in MSBuild error format:
  * a non-static ``void register_*(TestSuite&)`` entry point that is not
    registered in the same file;
  * a registration without a matching entry point in the same file;
  * a module registered from more than one file;
  * an explicit ``register_*(suite)`` call left in test_main.cpp;
  * two ClCompile items that share a case-insensitive object-file stem
    (including out-of-tree and non-.cpp sources such as Unpacker/*.c).
"""

from __future__ import annotations

import pathlib
import re
import sys

TESTS_DIR = pathlib.Path(__file__).resolve().parent
PROJECT = TESTS_DIR / "EnvyTests.vcxproj"
MAIN = "test_main.cpp"

ITEM = re.compile(r'<ClCompile\s+Include="([^"]+)"')
# Entry points may break the parameter list across lines. Do not anchor the
# closing parenthesis to a single physical line, or an unregistered multiline
# signature is missed and its tests never run.
ENTRY = re.compile(
    r"(?P<static>static\s+)?void\s+(?P<name>register_\w+)\s*"
    r"\(\s*TestSuite\s*&[^)]*\)",
    re.M,
)
REGISTRATION = re.compile(r"^\s*ENVY_REGISTER_TEST_MODULE\(\s*(?P<name>\w+)\s*\)\s*;", re.M)
EXPLICIT_CALL = re.compile(r"^\s*(?P<name>register_\w+)\s*\(\s*suite\s*\)\s*;", re.M)
BLOCK_COMMENT = re.compile(r"/\*.*?\*/", re.S)
LINE_COMMENT = re.compile(r"//[^\n]*")


def strip_comments(text: str) -> str:
    """Blank out comments while keeping line numbers."""
    text = BLOCK_COMMENT.sub(lambda m: re.sub(r"[^\n]", " ", m.group(0)), text)
    return LINE_COMMENT.sub("", text)


def line_of(text: str, offset: int) -> int:
    return text.count("\n", 0, offset) + 1


def resolve_project_item(include: str) -> list[pathlib.Path]:
    """Expand one ClCompile Include path relative to tests/."""
    include = include.replace("\\", "/")
    if "*" in include:
        return sorted(TESTS_DIR.glob(include))
    return [TESTS_DIR / include]


def project_compile_items() -> list[pathlib.Path]:
    """Every ClCompile path EnvyTests builds (for object-stem collisions)."""
    sources: list[pathlib.Path] = []
    for include in ITEM.findall(PROJECT.read_text(encoding="utf-8-sig")):
        sources.extend(resolve_project_item(include))
    return sources


def module_sources(compile_items: list[pathlib.Path]) -> list[pathlib.Path]:
    """In-tree .cpp sources that may define/register EnvyTests modules."""
    return [
        path
        for path in compile_items
        if path.suffix.lower() == ".cpp" and ".." not in path.relative_to(TESTS_DIR).parts
    ]


def main() -> int:
    errors: list[str] = []
    registered_in: dict[str, pathlib.Path] = {}
    object_names: dict[str, pathlib.Path] = {}
    compile_items = project_compile_items()

    def error(path: pathlib.Path, line: int, message: str) -> None:
        errors.append(f"{path}({line}): error ENVYTESTREG: {message}")

    # EnvyTests writes every object file into one IntDir, so stems collide
    # across directory and extension (e.g. Unpacker/Extract.c vs modules/extract.cpp).
    for path in compile_items:
        stem = path.stem.lower()
        if stem in object_names and object_names[stem] != path:
            error(path, 1, f"file name collides with {object_names[stem]} in the EnvyTests object directory")
        object_names.setdefault(stem, path)

    for path in module_sources(compile_items):
        if not path.is_file():
            error(PROJECT, 1, f"compiled test source {path.name} does not exist")
            continue
        text = strip_comments(path.read_text(encoding="utf-8", errors="replace"))

        if path.name == MAIN:
            for call in EXPLICIT_CALL.finditer(text):
                error(path, line_of(text, call.start()),
                      f"{call.group('name')} is called explicitly; register it in its module "
                      "with ENVY_REGISTER_TEST_MODULE instead")
            continue

        entries = {m.group("name"): m for m in ENTRY.finditer(text) if not m.group("static")}
        registrations = {m.group("name"): m for m in REGISTRATION.finditer(text)}

        for name, match in entries.items():
            if name not in registrations:
                error(path, line_of(text, match.start()),
                      f"{name} is never registered; add ENVY_REGISTER_TEST_MODULE({name}); after it")
        for name, match in registrations.items():
            if name not in entries:
                error(path, line_of(text, match.start()),
                      f"ENVY_REGISTER_TEST_MODULE({name}) has no matching entry point in this file")
            elif name in registered_in:
                error(path, line_of(text, match.start()),
                      f"{name} is also registered in {registered_in[name].name}")
            else:
                registered_in[name] = path

    for message in errors:
        print(message)
    if errors:
        return 1
    print(f"check_test_registration: {len(registered_in)} EnvyTests modules registered")
    return 0


if __name__ == "__main__":
    sys.exit(main())
