#!/usr/bin/env python3
"""Report or remove redundant direct includes in LH.

A direct include is redundant when another direct include of the same file
already brings it in, directly or transitively. Resolution: `<lh/...>` is
looked up under the include/ then the src/ of every component, `"..."` next to the including file.
Unresolved includes (system or third-party headers) are ignored.

Usage:
    python tools/check_includes.py [PATH ...] [--fix] [--all] [--root DIR]

Without PATH, every .c/.h under include/ and src/ of the root and of components/* is
checked; the root is the parent of this script's directory (--root overrides).
PATH may be files or directories. --all also lists files without findings.
Exit status: 0 clean, 1 findings remain (after --fix too), 2 usage/IO error.

--fix deletes redundant lines one by one, preserving every other byte:
CRLF/LF/mixed endings, comments, spacing and the include guard are untouched.
It never removes a line inside #if/#ifdef/#ifndef: the tool does not evaluate
preprocessor conditions, so such a line may be necessary in some build
configuration. It is reported with a marker and keeps the exit status 1.
A line outside #if whose only providers are inside #if is left in place and
marked too: removing it would break configurations where those includes are
absent. The own header of a .c file (same stem in the parallel include/ tree)
is protected and marked, per the rule that a source keeps its own header
first.

Known simplifications (intentional, inherited from the lite checker):
  * preprocessor conditions are tracked only closely enough to refuse to
    remove conditional lines; the active branch is not evaluated, so an include
    inside #if may be flagged even though it is needed in one configuration;
  * an include guard (#ifndef NAME_H) is not treated as a conditional, so
    includes inside a guard can be analyzed and removed like any other line;
  * exact repeated includes are reported too (the lite stand compares paths
    only and misses them);
  * only #include lines starting a line (whitespace allowed) are seen; line
    continuations and includes inside comments or macro bodies are not parsed.
"""

import argparse
import os
import re
import sys
from pathlib import Path

INCLUDE_RE = re.compile(r'^\s*#\s*include\s*([<"])([^>"]+)[>"]')
DIRECTIVE_RE = re.compile(r'^\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b')
# Include guards in LH end in _H (or _INCLUDED); they wrap the whole file and
# must not make every include inside the header look conditional.
GUARD_RE = re.compile(r'_H$|_H_|_INCLUDED$')


class Entry(object):
    """One #include line and what it resolves to."""

    __slots__ = ("lineno", "name", "content", "eol", "conditional", "target",
                 "providers", "conditional_only", "protected")

    def __init__(self, lineno, name, content, eol, conditional):
        self.lineno = lineno
        self.name = name
        self.content = content
        self.eol = eol
        self.conditional = conditional
        self.target = None
        self.providers = []
        self.conditional_only = False
        self.protected = False


def split_lines(data):
    """Split bytes into (content, eol) pairs, keeping CR, LF and CRLF exact."""
    lines = []
    start = 0
    index = 0
    size = len(data)
    while index < size:
        byte = data[index]
        if byte == 0x0D:  # \r
            if index + 1 < size and data[index + 1] == 0x0A:
                lines.append((data[start:index], b"\r\n"))
                index += 2
            else:
                lines.append((data[start:index], b"\r"))
                index += 1
            start = index
        elif byte == 0x0A:  # \n
            lines.append((data[start:index], b"\n"))
            index += 1
            start = index
        else:
            index += 1
    if start < size:
        lines.append((data[start:], b""))
    return lines


def resolve(name, current_dir, roots):
    """Resolve an include name the way the lite checker does."""
    if name.startswith("lh/"):
        for root in roots:
            candidate = os.path.join(root, *name.split("/"))
            if os.path.isfile(candidate):
                return os.path.normcase(candidate)
    candidate = os.path.join(current_dir, *name.split("/"))
    if os.path.isfile(candidate):
        return os.path.normcase(candidate)
    return None


def find_own_header(path, roots):
    """Return a .c file's own header (same stem, parallel include/ tree)."""
    if not path.endswith(".c"):
        return None
    stem = os.path.splitext(os.path.basename(path))[0] + ".h"
    same_directory = os.path.join(os.path.dirname(path), stem)
    if os.path.isfile(same_directory):
        return os.path.normcase(same_directory)
    for root in roots:
        if os.path.basename(root) == "src":
            include_root = os.path.join(os.path.dirname(root), "include")
            relative = os.path.relpath(path, root)
            candidate = os.path.join(include_root, os.path.splitext(relative)[0] + ".h")
            if os.path.isfile(candidate):
                return os.path.normcase(candidate)
    return None


def parse_file(path, roots):
    """Return the include entries of one file, with targets and conditionals."""
    data = path.read_bytes()
    entries = []
    depth = 0
    for lineno, (content, eol) in enumerate(split_lines(data), 1):
        text = content.decode("utf-8", "surrogateescape")
        match = INCLUDE_RE.match(text)
        if match:
            entries.append(Entry(lineno, match.group(2), content, eol, depth > 0))
            continue
        match = DIRECTIVE_RE.match(text)
        if not match:
            continue
        keyword = match.group(1)
        if keyword == "ifndef":
            parts = text.split(None, 1)
            name = parts[1].strip() if len(parts) > 1 else ""
            if not GUARD_RE.search(name):
                depth += 1
        elif keyword == "if":
            depth += 1
        elif keyword == "endif":
            if depth > 0:
                depth -= 1
    for entry in entries:
        entry.target = resolve(entry.name, os.path.dirname(str(path)), roots)
    if str(path).endswith(".c"):
        own = find_own_header(str(path), roots)
        if own:
            for entry in entries:
                if entry.target == own:
                    # AGENTS: a source file keeps its own header first.
                    entry.protected = True
                    break
    return entries


def load_entries(path, roots, cache):
    key = os.path.normcase(os.path.abspath(path))
    if key not in cache:
        cache[key] = parse_file(Path(key), roots)
    return cache[key]


def analyse(entries, roots, cache, safe_lines=None):
    """Redundant entries, each with the direct includes that provide it."""
    if safe_lines is None:
        safe_lines = compute_safe_lines(entries, roots, cache)
    memo = {}

    def closure(target):
        if target in memo:
            return memo[target]
        seen = set()
        stack = [entry.target for entry in load_entries(target, roots, cache) if entry.target]
        while stack:
            current = stack.pop()
            if current in seen:
                continue
            seen.add(current)
            for entry in load_entries(current, roots, cache):
                if entry.target and entry.target not in seen:
                    stack.append(entry.target)
        memo[target] = seen
        return seen

    redundant = []
    for index, entry in enumerate(entries):
        if not entry.target:
            continue
        providers = set()
        for other_index, other in enumerate(entries):
            if other_index == index or not other.target:
                continue
            if other.target == entry.target:
                if other_index < index:
                    providers.add(other.name)
                continue
            if entry.target in closure(other.target):
                providers.add(other.name)
        if providers:
            entry.providers = sorted(providers)
            if entry.protected:
                entry.conditional_only = False
            else:
                entry.conditional_only = entry.conditional or entry.lineno not in safe_lines
            redundant.append(entry)
    return redundant


def compute_safe_lines(entries, roots, cache):
    """Line numbers redundant using only unconditional includes (safe for --fix).

    The graph here ignores conditional entries entirely, and a line is only
    removed when some *non-redundant* unconditional include still provides it.
    That keeps at least one provider per target, so a cycle of mutually
    including headers is not stripped both ways.
    """
    memo = {}

    def closure(target):
        if target in memo:
            return memo[target]
        seen = set()
        stack = []
        for entry in load_entries(target, roots, cache):
            if entry.target and not entry.conditional and entry.target not in seen:
                stack.append(entry.target)
        while stack:
            current = stack.pop()
            if current in seen:
                continue
            seen.add(current)
            for entry in load_entries(current, roots, cache):
                if entry.target and not entry.conditional and entry.target not in seen:
                    stack.append(entry.target)
        memo[target] = seen
        return seen

    unconditional = [entry for entry in entries if not entry.conditional]
    redundant_uncond = set()
    for index, entry in enumerate(unconditional):
        if not entry.target or entry.protected:
            continue
        providers = False
        for other_index, other in enumerate(unconditional):
            if other_index == index or not other.target:
                continue
            if other.target == entry.target:
                if other_index < index:
                    providers = True
                continue
            if entry.target in closure(other.target):
                providers = True
            if providers:
                break
        if providers:
            redundant_uncond.add(entry.lineno)

    safe = set()
    for index, entry in enumerate(unconditional):
        if not entry.target or entry.protected or entry.lineno not in redundant_uncond:
            continue
        for other_index, other in enumerate(unconditional):
            if other_index == index or not other.target:
                continue
            if other.lineno in redundant_uncond:
                continue
            if other.target == entry.target or entry.target in closure(other.target):
                safe.add(entry.lineno)
                break
    return safe


def write_fixed(path, removals):
    """Delete the given line numbers, keeping every other byte as it was."""
    data = path.read_bytes()
    kept = []
    removed = 0
    for lineno, (content, eol) in enumerate(split_lines(data), 1):
        if lineno in removals:
            removed += 1
            continue
        kept.append(content + eol)
    path.write_bytes(b"".join(kept))
    return removed


def collect_files(paths):
    """Expand file/directory arguments into a unique, sorted list of .c/.h files."""
    files = []
    for path in paths:
        if os.path.isdir(path):
            for dirpath, dirnames, filenames in os.walk(path):
                dirnames[:] = sorted(name for name in dirnames if name != ".git")
                for filename in sorted(filenames):
                    if filename.endswith((".c", ".h")):
                        files.append(os.path.join(dirpath, filename))
        elif os.path.isfile(path):
            files.append(path)
        else:
            raise IOError("no such file or directory: %s" % path)
    result = []
    seen = set()
    for file in sorted(files):
        key = os.path.normcase(os.path.abspath(file))
        if key not in seen:
            seen.add(key)
            result.append(os.path.abspath(file))
    return result


def display_path(path, root):
    try:
        return os.path.relpath(path, root)
    except ValueError:
        return path


def format_entry(entry):
    line = "  %4d  %s" % (entry.lineno, entry.name)
    if entry.providers:
        line += "  <- " + ", ".join(entry.providers)
    if entry.protected:
        line += "   [own header of a .c file; kept by convention]"
    elif entry.conditional:
        line += "   [inside #if; --fix leaves it]"
    elif entry.conditional_only:
        line += "   [redundant only via an #include inside #if; --fix leaves it]"
    return line


def print_report(path, redundant, root, show_all):
    if not redundant and not show_all:
        return
    print(display_path(path, root))
    for entry in redundant:
        print(format_entry(entry))


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="Report (or remove) direct includes that another direct include provides."
    )
    parser.add_argument("paths", nargs="*", metavar="PATH",
                        help="files or directories to check (default: every include/ and src/)")
    parser.add_argument("--fix", action="store_true",
                        help="delete removable redundant lines (never inside #if, "
                             "never a .c own header)")
    parser.add_argument("--all", action="store_true",
                        help="also list files without findings")
    parser.add_argument("--root", default=None,
                        help="repository root (default: parent of the tools/ directory)")
    args = parser.parse_args(argv)

    try:
        root = Path(args.root).resolve() if args.root else Path(__file__).resolve().parent.parent
        bases = [root] + sorted(root.glob("components/*"))
        roots = [str(base / kind) for kind in ("include", "src") for base in bases]
        if args.paths:
            paths = args.paths
        else:
            paths = [path for path in roots if os.path.exists(path)]
            if not paths:
                print("check_includes: no include/ or src/ under %s" % root, file=sys.stderr)
                return 2
        files = collect_files(paths)
    except (IOError, OSError) as exc:
        print("check_includes: %s" % exc, file=sys.stderr)
        return 2

    if not files:
        print("check_includes: no .c/.h files found under %s" % root, file=sys.stderr)
        return 2

    cache = {}
    findings = 0
    conditional = 0
    conditional_only = 0
    protected = 0
    files_with_findings = 0
    fixed_lines = 0
    fixed_files = 0

    for path in files:
        entries = parse_file(Path(path), roots)
        cache[os.path.normcase(os.path.abspath(path))] = entries
        safe_lines = compute_safe_lines(entries, roots, cache)
        redundant = analyse(entries, roots, cache, safe_lines)

        if args.fix and safe_lines:
            fixed_lines += write_fixed(Path(path), safe_lines)
            fixed_files += 1
            entries = parse_file(Path(path), roots)
            cache[os.path.normcase(os.path.abspath(path))] = entries
            safe_lines = compute_safe_lines(entries, roots, cache)
            redundant = analyse(entries, roots, cache, safe_lines)

        if redundant:
            findings += len(redundant)
            files_with_findings += 1
            conditional += sum(1 for entry in redundant if entry.conditional)
            conditional_only += sum(1 for entry in redundant
                                    if not entry.conditional and entry.conditional_only)
            protected += sum(1 for entry in redundant if entry.protected)
        print_report(path, redundant, root, args.all)

    print("")
    print("Scanned %d file(s); %d redundant include(s) in %d file(s); "
          "%d inside #if, %d only via #if, %d own header of a .c (all left in place)."
          % (len(files), findings, files_with_findings,
             conditional, conditional_only, protected))
    if args.fix:
        print("Removed %d line(s) in %d file(s)." % (fixed_lines, fixed_files))
    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main())