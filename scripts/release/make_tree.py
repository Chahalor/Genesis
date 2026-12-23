#!/usr/bin/env python3
"""Build the release tree of Genesis: sources, public headers, a Makefile.

Usage: python3 scripts/release/make_tree.py <version> <out_dir>
Run from the repository root. <out_dir> must not exist.

The tree holds:
  src/             every compiled .c (same rule as the root Makefile) and
                   every .h, with the src/lib/core and src/lib/standards links;
  include/genesis/ the public headers: a .h outside any _internal_ directory
                   whose name does not start with "_", plus whatever they
                   include. A directory with no such header is not created;
  Makefile         scripts/release/Makefile.in with its version set;
  LICENSE, .gitignore.

A public header that includes a private one is reported on stderr (the
private header is still copied, or the public one would not compile), as
is an include that resolves to no file.
"""

import os
import re
import shutil
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PUBLIC_ROOT = os.path.join(ROOT, "include", "genesis")
INCLUDE_RE = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.MULTILINE)
VERSION_RE = re.compile(r"^\d+\.\d+\.\d+([-+][0-9A-Za-z.-]+)?$")


def is_public(path):
    """path: relative to include/genesis."""
    parts = path.split("/")
    return "_internal_" not in parts and not parts[-1].startswith("_")


def module_sources():
    """The .c files the root Makefile compiles: *.c, _internal_/*.c and
    _internal_/*/*.c of every directory holding a makefile."""
    sources = []
    for top in ("src/core", "src/standards", "src/lib"):
        for directory, dirs, files in os.walk(os.path.join(ROOT, top)):
            if "makefile" not in files:
                continue
            for pattern_dir in ("", "_internal_"):
                base = os.path.join(directory, pattern_dir)
                if not os.path.isdir(base):
                    continue
                for name in sorted(os.listdir(base)):
                    full = os.path.join(base, name)
                    if name.endswith(".c") and os.path.isfile(full):
                        sources.append(full)
                    elif pattern_dir and os.path.isdir(full) and not os.path.islink(full):
                        sources.extend(os.path.join(full, n) for n in sorted(os.listdir(full))
                                       if n.endswith(".c"))
    return sources


def copy_sources(out):
    """Compiled .c files, every .h, and the symbolic links of src/."""
    wanted = set(module_sources())
    for directory, dirs, files in os.walk(os.path.join(ROOT, "src")):
        for name in dirs + files:
            full = os.path.join(directory, name)
            rel = os.path.relpath(full, ROOT)
            dest = os.path.join(out, rel)
            if os.path.islink(full):
                os.makedirs(os.path.dirname(dest), exist_ok=True)
                os.symlink(os.readlink(full), dest)
            elif name.endswith(".h") or full in wanted:
                os.makedirs(os.path.dirname(dest), exist_ok=True)
                shutil.copy2(full, dest)
    return len(wanted)


def public_headers():
    """Every public header, as paths relative to include/genesis."""
    found = []
    for directory, dirs, files in os.walk(PUBLIC_ROOT, followlinks=True):
        for name in files:
            rel = os.path.relpath(os.path.join(directory, name), PUBLIC_ROOT)
            if name.endswith(".h") and is_public(rel):
                found.append(rel)
    return sorted(found)


def resolve(header, include):
    """genesis-relative path of `include` written in `header`, or None."""
    candidates = [os.path.normpath(os.path.join(os.path.dirname(header), include))]
    if include.startswith("genesis/"):
        candidates.append(os.path.normpath(include[len("genesis/"):]))
    for candidate in candidates:
        if not candidate.startswith("..") and os.path.isfile(os.path.join(PUBLIC_ROOT, candidate)):
            return candidate
    return None


def header_closure(warnings):
    """Public headers plus what they include, transitively."""
    todo = public_headers()
    kept = set(todo)
    while todo:
        header = todo.pop()
        with open(os.path.join(PUBLIC_ROOT, header), encoding="utf-8") as file:
            text = file.read()
        for include in INCLUDE_RE.findall(text):
            target = resolve(header, include)
            if target is None:
                warnings.append(f"{header}: include \"{include}\" matches no file")
                continue
            if target in kept:
                continue
            if not is_public(target):
                warnings.append(f"{header}: pulls private header {target}")
            kept.add(target)
            todo.append(target)
    return sorted(kept)


def copy_headers(out, warnings):
    headers = header_closure(warnings)
    for header in headers:
        dest = os.path.join(out, "include", "genesis", header)
        os.makedirs(os.path.dirname(dest), exist_ok=True)
        shutil.copy2(os.path.join(PUBLIC_ROOT, header), dest)
    return len(headers)


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__.split("\n\n")[1])
    version, out = sys.argv[1], os.path.abspath(sys.argv[2])
    if not VERSION_RE.match(version):
        sys.exit(f"invalid version '{version}': expected X.Y.Z")
    if os.path.exists(out):
        sys.exit(f"{out} already exists")
    warnings = []
    sources = copy_sources(out)
    headers = copy_headers(out, warnings)
    with open(os.path.join(ROOT, "scripts", "release", "Makefile.in"), encoding="utf-8") as file:
        makefile = file.read()
    with open(os.path.join(out, "Makefile"), "w", encoding="utf-8") as file:
        file.write(makefile.replace("@VERSION@", version))
    shutil.copy2(os.path.join(ROOT, "LICENSE"), os.path.join(out, "LICENSE"))
    with open(os.path.join(out, ".gitignore"), "w", encoding="utf-8") as file:
        file.write("build/\n")
    for warning in warnings:
        print(f"warning: {warning}", file=sys.stderr)
    print(f"release {version}: {sources} sources, {headers} headers in {out}")


if __name__ == "__main__":
    main()
