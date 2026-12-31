# Build Scripts

This directory contains small wrappers around the CMake build.

## Windows XP and Vista

Use these scripts from `cmd.exe`; PowerShell is not required.

Build for Windows XP:

```bat
scripts\build-windows-xp.bat --clean
```

Build for Windows Vista:

```bat
scripts\build-windows-vista.bat --clean
```

If CMake picks the wrong compiler, pass it explicitly:

```bat
scripts\build-windows-xp.bat --generator "MinGW Makefiles" --cc "C:\SysGCC\mingw64\bin\gcc.exe" --clean
```

The XP/Vista wrappers call `build-windows-legacy.bat`, which sets:

| Target | `WINVER` | `_WIN32_WINNT` | `CMAKE_SYSTEM_VERSION` |
|--------|----------|----------------|------------------------|
| XP     | `0x0501` | `0x0501`       | `5.1`                  |
| Vista  | `0x0600` | `0x0600`       | `6.0`                  |

Useful options:

```bat
scripts\build-windows-vista.bat --no-docs --no-tests
scripts\build-windows-vista.bat --tests --run-tests
scripts\build-windows-legacy.bat --help
```

Final XP/Vista compatibility also depends on the compiler runtime and linked
system libraries. For XP, prefer a 32-bit toolchain when the artifact must run
on ordinary XP systems.

## Checking the headers: `audit_headers.py`

Doxygen cannot see everything in `include/lh/`, so it cannot be the only check.
A header without a file documentation block (`@file` plus `@brief`) is not
extracted at all: no file page, no members, no warning. And where a header has
`#if` branches that each carry their own copy of a doc block, Doxygen sees one
branch only — the undocumented one is the one that reaches the reference.

`audit_headers.py` reads the headers themselves and reports every declaration
that is not preceded by a Doxygen comment:

```sh
python scripts/audit_headers.py
python scripts/audit_headers.py components/core/include/lh/core/memory/typed.h
```

It prints one line per header with the count and the names, then the totals.
The count must be zero. It understands the house style: a `@name` group
documents its members, a doc block above an `#if` chain documents every branch
of it, a trailing `@return` on a `void` function is not a declaration, and a
compile-time check (`lh_assert_static`) is not an API.

## Linux

Use the POSIX shell wrapper:

```sh
./scripts/build-linux.sh --config Release --run-tests
```

More options:

```sh
./scripts/build-linux.sh --help
```
