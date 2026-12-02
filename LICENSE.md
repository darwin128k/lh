# MIT License

Copyright (c) 2026 Egor Tsyganchuk

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

## Third-party notices

This project includes or is built from the following third-party material,
which remains under its own license.

### Roboto Regular

- Version: 2.001047 (2015)
- Copyright 2015 Google Inc. All Rights Reserved.
- License: Apache License, Version 2.0 (see `licenses/Apache-2.0.txt`,
  or https://www.apache.org/licenses/LICENSE-2.0)
- File: `fonts/Roboto-Regular.ttf`
- Used by: `src/lh/core/font/roboto.c` (glyph bitmaps generated from the font by
  `scripts/font.py` and compiled into the library)

### Unicode Character Database

- Version: 16.0.0 (`UnicodeData-16.0.0.txt`, `CaseFolding-16.0.0.txt`)
- Copyright © 1991-2024 Unicode, Inc.
- License: Unicode License v3 (see `licenses/Unicode-3.0.txt`,
  or https://www.unicode.org/license.txt)
- Files: `tools/data/unicode/` (used to generate the library's Unicode tables)

### Monocypher

- Version: 4.0.2
- Copyright (c) 2017-2023 Loup Vaillant, Michael Savage, Fabio Scotoni
- License: BSD 2-Clause or CC0 1.0, at the user's choice (see
  `licenses/Monocypher.txt`, or https://monocypher.org/)
- Files: ported into LH's own bricks, no longer vendored —
  `src/lh/core/crypto/curve25519/field.c`, `src/lh/core/crypto/ed25519/scalar.c`,
  `point.c`, `slide.c` and `base.c` (its precomputed tables), and the order of
  steps in `src/lh/core/crypto/ed25519.c`
