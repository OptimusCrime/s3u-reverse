# Third-party notices

This project is licensed under the GNU GPL v3 (see `LICENSE`). It uses or
reimplements the following third-party software. The original game
(The Settlers III, Blue Byte, 1998) is not included; it is loaded from the
user's own installation at runtime.

## stb_vorbis and stb_image

Not included in this repository: `cmake/Stb.cmake` downloads them at
configure time and they are linked into the program. stb_vorbis plays the GOG
release's CD music (`MUSIC/TrackNN.ogg`), stb_image reads the lobby's banner
(`Banner/Banner.png`).

- <https://github.com/nothings/stb>
- Sean Barrett and contributors.
- Public domain (Unlicense) or MIT License, at the user's choice.

## SDL 3

Not included in this repository: `cmake/Sdl.cmake` downloads release 3.4.22 at
configure time and it is linked into the portable program (window, input,
picture and sound).

- <https://github.com/libsdl-org/SDL>
- Copyright (C) Sam Lantinga and contributors.
- zlib License.

## FreeType

Not included in this repository: `cmake/FreeType.cmake` downloads release
2.15.0 at configure time and it is linked into the portable program (the
letters of its texts), with two roundings changed (`cmake/freetype_rounding.cmake`). Portions of this software are copyright (C) The FreeType
Project (<https://freetype.org>). All rights reserved.

- <https://freetype.org>
- FreeType License (FTL), one of the two licenses it is offered under.

## Mbed TLS

Not included in this repository: `cmake/MbedTls.cmake` downloads release
4.1.2 at configure time and it is linked into the program (the encrypted
connections to our lobby server and relay).

- <https://github.com/Mbed-TLS/mbedtls>
- Copyright The Mbed TLS Contributors.
- Apache License 2.0 or GNU GPL 2.0 or later, at the user's choice; here
  under the GPL, version 3, as the rest of the program.

## libpng 1.0.2, zlib 1.1.3 and PaintLib

`S3.EXE` statically links these libraries. `src/s3re/thirdparty/`
reimplements the functions the game contains, written by hand to behave
exactly like the versions in the binary (including their bugs). The
reimplementations follow the structure and names of the original
libraries, so they are credited here.

- **libpng** 1.0.2: Copyright (c) 1995, 1996 Guy Eric Schalnat, Group 42,
  Inc.; Copyright (c) 1996, 1997 Andreas Dilger; Copyright (c) 1998
  Glenn Randers-Pehrson. Distributed under the libpng license.
  <http://www.libpng.org/pub/png/libpng.html>
- **zlib** 1.1.3: Copyright (C) 1995-1998 Jean-loup Gailly and Mark Adler.
  Distributed under the zlib license. <https://zlib.net/>
- **PaintLib**: Copyright (c) Ulrich von Zadow. Distributed under the
  PaintLib license. <http://www.paintlib.de/>

The libpng and zlib licenses permit use and modification provided that
the origin is not misrepresented and altered versions are plainly marked
as such: the code in `src/s3re/thirdparty/` is an altered,
independent reimplementation and is not the original software.

## GoogleTest

Copyright 2008, Google Inc. BSD 3-clause licence (<https://github.com/google/googletest/blob/main/LICENSE>).
Downloaded when the unit tests (`src/tests`) are built; nothing of it is in the game.
