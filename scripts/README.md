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

## Fonts: `font.py`

`font.py` turns a font file into a C array the program keeps in memory: an
`lh_font_t` (`lh/core/font.h`) over cropped `lh_pixel_mask_t` glyphs (shared
`bits`, plus `glyphs` / `tops` / `advances` and the `lh_font_range_t` table).
The flags follow LVGL's font converter: size, bits per pixel, the characters to
keep. Rows are packed high bit first. Nothing is read from a file when the
program runs. It needs Pillow (`pip install pillow`) to rasterize the TTF;
`--header` also writes a header declaring the tables, `--notice` adds a licence
line.

```sh
python scripts/font.py --font Roboto.ttf --size 16 --bpp 4 --range 32-126 -o roboto_16.c
```

The built-in Roboto (`src/lh/core/font/roboto.c`, `include/lh/core/font/roboto.h`,
`LH_LIBRARY_OPTION_FONT_ROBOTO`) is made with:

```sh
python scripts/font.py --font fonts/Roboto-Regular.ttf --size 16 --bpp 4 --lang ru \
    --name lh_font_roboto \
    --notice "Roboto is Copyright 2015 Google Inc. and licensed under the Apache License 2.0." \
    --header include/lh/core/font/roboto.h --include lh/core/font/roboto.h -o src/lh/core/font/roboto.c
```

`--lang` takes a **name** rather than a range, because a range you have to remember is a
range you will get wrong quietly: the font comes out looking fine, the build is clean,
and the text that needed it simply is not drawn. The names are `ascii`, `latin`,
`cyrillic`, `punct` and `ru`, they may be listed together (`--lang latin,cyrillic`), and
a code typed with `--range` is added to them rather than losing to them. Neither flag
means `ascii`.

That is 224 glyphs in **7 ranges**, not one: a code the font has no outline for is
dropped, and a run is broken at every such hole rather than carrying an empty slot.
One dense range (`32-0x4FF`) would cost about 35 KB for the same 224 glyphs.

`scripts/font-selftest.py` checks the names against that font and against the
checked-in `roboto.h`, because a preset that means something else produces a wrong
font rather than an error.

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
python scripts/audit_headers.py include/lh/core/memory/typed.h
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
