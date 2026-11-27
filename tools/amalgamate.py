#!/usr/bin/env python3
"""
Amalgamate gitport modular headers and sources into a single stb-style header
file at dist/gitport.h.

Usage:
    python3 tools/amalgamate.py [output_path]
"""

import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# Explicit topological ordering so dependencies always come first.
PUBLIC_HEADERS = [
    "include/gitport/common.h",
    "include/gitport/object.h",
    "include/gitport/config.h",
    "include/gitport/repo.h",
    "include/gitport/ref.h",
    "include/gitport/index.h",
    "include/gitport/status.h",
    "include/gitport/diff.h",
    "include/gitport/ops.h",
]

INTERNAL_HEADERS = [
    "src/internal/common_internal.h",
    "src/internal/buf.h",
    "src/internal/platform.h",
    "src/internal/sha1.h",
    "src/internal/zlib.h",
    "src/internal/pack.h",
    "src/internal/repo_internal.h",
    "src/internal/ignore.h",
]

SOURCES = [
    "src/error.c",
    "src/buf.c",
    "src/platform.c",
    "src/sha1.c",
    "src/zlib.c",
    "src/pack.c",
    "src/odb.c",
    "src/object.c",
    "src/config.c",
    "src/repo.c",
    "src/ref.c",
    "src/ignore.c",
    "src/index.c",
    "src/status.c",
    "src/diff.c",
    "src/ops.c",
    "src/merge.c",
]

# Strip local includes that are already inlined into the amalgamated header.
LOCAL_INCLUDE_RE = re.compile(
    r'^\s*#\s*include\s+"(?:gitport/|internal/)?[^"]+\.h"\s*$'
)


def strip_local_includes(text: str) -> str:
    lines = []
    for line in text.splitlines():
        if LOCAL_INCLUDE_RE.match(line):
            continue
        lines.append(line)
    return "\n".join(lines).strip() + "\n"


def read_section(rel_path: str) -> str:
    full_path = ROOT / rel_path
    content = full_path.read_text(encoding="utf-8")
    body = strip_local_includes(content)
    return f"/* --- BEGIN {rel_path} --- */\n{body}/* --- END {rel_path} --- */\n"


def generate(output_path: Path) -> None:
    out = []
    out.append("/*")
    out.append(" * gitport.h - Portable zero-dependency C99 Git library (single-header edition)")
    out.append(" *")
    out.append(" * AUTO-GENERATED FILE - DO NOT EDIT DIRECTLY.")
    out.append(" * Regenerate with: python3 tools/amalgamate.py")
    out.append(" *")
    out.append(" * Usage:")
    out.append(" *   In ONE C/C++ translation unit:")
    out.append(" *     #define GITPORT_IMPLEMENTATION")
    out.append(" *     #include \"gitport.h\"")
    out.append(" *")
    out.append(" *   In all other translation units:")
    out.append(" *     #include \"gitport.h\"")
    out.append(" *")
    out.append(" *   Optional: #define GITPORT_STATIC before including to make all API symbols static.")
    out.append(" *")
    out.append(" * License: MIT (see LICENSE.txt)")
    out.append(" */")
    out.append("")
    out.append("#ifndef GITPORT_SINGLE_HEADER_H")
    out.append("#define GITPORT_SINGLE_HEADER_H")
    out.append("")

    for h in PUBLIC_HEADERS:
        out.append(read_section(h))

    out.append("#endif /* GITPORT_SINGLE_HEADER_H */")
    out.append("")
    out.append("#ifdef GITPORT_IMPLEMENTATION")
    out.append("#ifndef GITPORT_IMPLEMENTATION_INCLUDED")
    out.append("#define GITPORT_IMPLEMENTATION_INCLUDED")
    out.append("")
    out.append("#ifndef GITPORT_AMALGAMATED")
    out.append("#define GITPORT_AMALGAMATED 1")
    out.append("#endif")
    out.append("")

    for ih in INTERNAL_HEADERS:
        out.append(read_section(ih))

    for src in SOURCES:
        out.append(read_section(src))

    out.append("#endif /* GITPORT_IMPLEMENTATION_INCLUDED */")
    out.append("#endif /* GITPORT_IMPLEMENTATION */")
    out.append("")

    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_text("\n".join(out), encoding="utf-8")


def main() -> int:
    out_path = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "dist" / "gitport.h"
    generate(out_path)
    print(f"Generated {os.path.relpath(out_path, ROOT)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
