# Third-party notices

This project is licensed under the GNU GPL v3 (see `LICENSE`). It uses or
reimplements the following third-party software. The original game
(The Settlers III, Blue Byte, 1998) is not included; it is loaded from the
user's own installation at runtime.

## Microsoft Detours

Not included in this repository: `cmake/Detours.cmake` downloads it at
configure time and it is linked into the launcher and `s3re.dll`.

- <https://github.com/microsoft/Detours>
- Copyright (c) Microsoft Corporation.
- MIT License.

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

## GoogleTest

Copyright 2008, Google Inc. BSD 3-clause licence (<https://github.com/google/googletest/blob/main/LICENSE>).
Downloaded when the unit tests (`src/tests`) are built; nothing of it is in the game.
