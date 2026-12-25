# The films

22 films: `S3\ADD\001\*.DAT` (16, the campaigns) and `S3QOTA\ADD\1\DATAP0_*.DAT` (6, the
Amazons), 35,275 pictures. They are AVI files under another name: 320x240, 25 pictures a second,
Indeo 5 (`IV50`), sound 16-bit stereo PCM at 22,050 Hz. The spoken briefings (`S3\MIS_V`) are WAV
files, 16-bit mono PCM at the same rate.

The game plays them through Windows' MCI (`CDrawer::PlayVideo` 0x4988d0, `StopVideo` 0x498d60,
`Menus::PlayBriefingAudio` 0x4977c0) with the codec `ir50_32.dll` from its own folder, on a screen it
has set to 640x480. The codec has to be registered with Windows and is 32-bit only.

## Ours

`src/s3re/host/films/`: `avi_file` (AVI, WAV), `indeo5` (the decoder), `film_picture` (colours),
`film_player` (the MCI commands). Always used in a 64-bit program and the portable one, in a 32-bit
direct build with `S3RE_OWN_FILMS=1`.

Evidence: `python tools/check_films.py` (23 s): every sample of all three planes of all 35,275
pictures and all the sound are the same as from `ir50_32.dll` and Windows' AVI functions.

How Windows' player behaves for the game's commands: `tools/indeo/player_probe.cpp` (the codec is
given to that one process, nothing is installed). A film at its end sends MM_MCINOTIFY 1
("successful") and leaves the last picture; `close` before the end sends 4 ("aborted").

Known differences:
- Windows shows the film a little smaller than the screen (624x441 on Windows 10): the game gives
  the size 640x480 to the player's own window, frame included, and the picture gets the inside.
  Ours fills the 640x480 screen.
- The codec hides the coarse colour planes with a 2x2 pattern (colours up to 2 off); ours blends
  them. On average less than 1 of 32 steps apart.

## Indeo 5, as far as the films use it

Bits are read from the lowest of each byte. All tables: `indeo5_tables.h`; they were found in
`ir50_32.dll` too (code books 0x70bbbb54 and 0x70bbbbf4, run/value maps 0x70bbde68 + 0x590 each,
weights and scales 0x70bc11f8..0x70bc1978, orders 0x70bcd5a8).

- **Frame:** 5 bits 0x1f, 3 bits type (0 stands for itself, 1 change, 3 change that no later picture
  uses, 4 the last one again; 2, scalable, doesn't occur), 8 bits number. Type 0 has the film's
  format next: flags (always 0x81), size, one luma and one chroma band, size code 1 (320x240), per
  band: half-sample vectors, macroblock size, block size. Then the frame's flags, optional size (24),
  checksum (16) and extension, the macroblock code book, 3 bits; the planes Y, V, U.
- **Plane:** a header (flags; optional size, corrections of the run/value map, map, block code book,
  checksum; 5 bits quantiser step), one tile: all macroblocks, then all blocks.
- **Code book:** row n is n one-bits and a zero (none after the last row), then a given number of
  bits, highest first. Eight ready ones for each of the two uses, or written out in the stream.
- **Macroblock:** skipped or not; own or from the last picture; one bit per block; the change of the
  step; the vector (y, x) as a change from the one before. Chroma takes type, step and vector (a
  quarter) from luma when its header says so.
- **Block:** (run, value) symbols in zigzag order, an escape with run and 6 + n bits, an end mark;
  each value times weight * scale / 256. The first coefficient of own blocks counts from the last
  one. Slant transform, 8x8 for luma and 4x4 for chroma, columns first; the rows halve.
