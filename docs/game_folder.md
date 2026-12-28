# The original game's folder, file by file

What the 1,643 files (1,437 MB) of `Settlers3Ultimate/` are, who reads them, and what our program needs of them. Checked
2026-12-28 by reading files, strings, `build/s3.asm` and our source; none of the programs was run. The folder is not in the
repository. Never write to it, and never copy the number out of `regs.cmd` ("GOG's number").

**In short:** our portable program needs 389 files (1,242 MB). The other 1,254 (195 MB) are the user's three saves, help pages,
other programs, the second colour format, GOG's installer and leftovers. Every file GOG installed is there and unaltered.

"Ours" below is the portable program (macOS, Linux, `build/portable`). It finds files whatever the case of their names.
Verdicts: **needed**, **replaced** (our code does its job), **later** (worth adapting), **reference** (to look things up),
**noise**.

## Single files in the main folder

| File | What it is, who reads it | Ours | Verdict |
|---|---|---|---|
| `S3.EXE` | the game, GOG's single-player variant; the reference binary | reads it as data, checksum checked | needed |
| `S3_multi.EXE` | the same build with 7 other bytes (`CLAUDE.md`), GOG's multiplayer entry | no | reference |
| `DATA.DAT` | the credits, an HTML text (27,897 bytes); S3.EXE (`re/picture_code.md`) | yes, for the credits | needed |
| `regs.cmd` | GOG's installer runs it: all settings and GOG's number into the registry | yes, once, at the first start | needed |
| `S3CD1.DAT`, `S3CD2.DAT` (1 byte), `S3MCD1.DAT`, `S3QOTA1.DAT`, `S3GOLD1.DAT`, `S3GOLD2.DAT` (empty) | "this CD is in the drive"; S3.EXE only looks whether they exist (`GameConfig::FindCD` 0x4131d0) | yes, the same way | needed |
| `S3.DAT` (empty), `S3GOLD.ICO`, `GSDD_LNK.GIF` | no program or page here names them | no | noise |
| `_inmm.dll` | GOG's CD audio: plays `MUSIC/` for S3.EXE (wav-winmm, 2016); copied from GOG's `winmm.dll` | `host/cd_audio.cpp` | replaced |
| `libogg-0.dll`, `libvorbis-0.dll`, `libvorbisfile-3.dll` | the Ogg decoder of `_inmm.dll` | stb_vorbis | replaced |
| `ir50_32.dll` | Indeo 5, the films' codec, through Windows' MCI (`re/film_format.md`) | `host/films/` | replaced; reference |
| `ir50_qc.dll`, `ir50_qcx.dll` | Indeo's compressors, two copies of one file; nothing here compresses films | no | noise |
| `SETUPS3.EXE` | "Basic setup" (Delphi): writes the settings below into the registry | nothing takes its place | later |
| `FileConvert.exe` | makes the RGB555 graphics from the RGB565 ones after an update; S3.EXE starts it through `update.exe` | not needed | noise |
| `PATCHW32.DLL` | .RTPatch 4.11, for Blue Byte's update files; no program here imports or names it | no | noise |
| `BGLWINR.DLL`, `NEWTOOLR.DLL` | Blue Byte's window and tool classes (1998); only the first uses the second, nobody the first | no | noise |
| `MSVCRT.DLL`, `MSVCIRT.DLL` | Microsoft's C and C++ library; used by those two and `_inmm.dll`, not by S3.EXE (its own is built in) | no | noise |
| `Readme.txt` | Gold Edition notes and the history of versions 1.23 to 1.57; the same as `MANUAL/Readme.txt` | no | reference |
| `The Settlers III - Manual.pdf` | the printed manual of 1998, without the add-ons; no list of keys in it | no | reference |
| `directplay.cmd` | GOG: turns on Windows' DirectPlay | own network layer | replaced |
| `goggame_noxp.sdb` | GOG: Windows compatibility settings for the two game programs and Indeo | no | noise |
| `goggame-1207659185.info`, `.script`, `.hashdb`, `goggame-galaxyFileList.ini`, `goglog.ini` | GOG: start entries, install steps, checksums, file list | no | noise (`.hashdb`: the check below) |
| `goggame-1207659185.ico` | GOG's icon | `tools/mac_app.py` makes the Mac icon of it | needed for that only |
| `gog.ico`, `support.ico`, `unins000.dat/.exe/.ini/.msg`, `Launch The Settlers 3 ... .lnk` | GOG's installer | no | noise |

**Made at run time:** `Chatlog.txt` (the lobby's `/chatlog`) and `errorlog.txt` (880 KB, 48 crash reports, also of runs with our
DLL; it holds paths and the user's name, don't pass it on). Both can be deleted. `s3re-game.lock/`, `s3re-game.queue/` are ours
(`docs/tools/game_lock.md`); on 2026-12-28 the lock was a stale one of 2026-12-26 (its process is gone).

## Folders with game data

| Files | Count, MB | What, who | Ours | Verdict |
|---|---|---|---|---|
| `GFX/siedler3_NN.f8007e01f.dat` without 18 and 99 | 45, 122 | graphics and texts for RGB565 (`re/graphics_formats.md`) | yes: our screen is always RGB565 | needed |
| `GFX/siedler3_NN.7c003e01f.dat` | 45, 122 | the same for RGB555 screens | never opened | noise |
| `GFX/Siedler3_18.f8007e01f.dat` | 1, 0.3 | not graphics: `ProtectCD.dll` of 1998. S3.EXE has its name, but never uses it (0x7a7578) | no | noise |
| `GFX/Siedler3_99.f8007e01f.dat` | 1, 0.01 | the texts of `SETUPS3.EXE` in all languages | no | reference |
| `SND/Siedler3_00.dat`, `siedler3_01.dat` | 2, 12 | sound effects (`re/sound_formats.md`) | yes | needed |
| `MUSIC/Track02.ogg` to `Track14.ogg` | 13, 38 | the CD music, 44,100 Hz stereo. In games 2 to 11, menus and credits 10 or 12 | yes | needed; 13 and 14 are never asked for |
| `S3/MIS_M/{R,E,A}/*.MAP` | 24, 29 | campaign maps: Romans, Egyptians, Asians, 8 each | yes | needed |
| `S3/MIS_V/{R,E,A}/*.WAV` | 24, 40 | their spoken briefings | yes | needed |
| `S3/ADD/001/*.DAT` | 16, 320 | films (`re/film_format.md`): the intro and 12 of the campaigns | yes | needed, but `03_01_01` to `03` |
| `S3MCD/MAP/MIS_M/{R,E,A}/*.MAP` | 24, 50 | the Mission CD's campaigns; no speech, no films | yes | needed |
| `S3QOTA/MIS_M/{Z,G}/*.MAP`, `MIS_V/{Z,G}/*.WAV` | 48, 101 | the Amazons' two campaigns, 12 missions each | yes | needed |
| `S3QOTA/ADD/1/DATAP0_0..5.DAT` | 6, 170 | the Amazons' films: 0 before the campaign, 1 to 5 after missions | yes | needed |
| `Map/MULTI`, `SINGLE`, `TUTORIAL`, `User` | 59, 30, 1, 88; 356 | maps (`re/file_formats.md`) | yes | needed |
| `Save/slot 1.sav` to `slot 3.sav` | 3, 40 | the user's own games (November 2023), used by our checks | yes | keep |
| `Save/Multi/` | empty | multiplayer saves (`*.mps`) | yes | needed (the folder) |

- `03_01_01/02/03.DAT` are byte for byte `02_01_01/02/04.DAT` (52 MB), and S3.EXE has no text with their names.
- **S3.EXE asks for files that aren't here** and copes: `Banner\Banner.png` (the lobby's advertisement), `S3\ADD\002\` (other
  films when `VideoFormat` is set, but not in the Gold Edition), `Map\Single\demo.map`, `update.exe`, `Patches\`, `S3PLUS1.DAT`.

## Help pages and the map editor

| Folder | Count, MB | What | Verdict |
|---|---|---|---|
| `MANUAL/` | 406, 3.7 | the online manual with the add-ons: 42 pages, 359 pictures. Main menu, "Online Help": opens `Manual\main.htm` | needed for that button; reference |
| `MANUAL/IVIEWP32.EXE`, `.INI`, `TC_GIF32.DLL`, `TC_JPG32.DLL` | 4, 1 | an HTML viewer S3.EXE starts when Windows has no browser. The `.INI` holds its licence key: don't quote it | noise |
| `TIPS/` | 38, 0.5 | tips, questions and answers, the Mission CD's maps. Main menu, "Tips & Tricks" | needed for that button; reference |
| `SOLUTION/` | 571, 3.5 | the goals of and hints for the campaign missions: 105 pages. No program opens it | reference |
| of it `_vti_*` | 293, 0.6 | leftovers of Microsoft FrontPage, with server programs of 1997 | noise |
| `S3Editor/` | 151, 12 | the map editor 2.05: program, its graphics, last state (`.uif`), a demo map in its own format (`SOURCE/448_DEMO.EDM`), 12 help pages (`HELP/images/deutsch`, 34 pictures, is used by none) | later; reference |
| `__support/` | empty | GOG | noise |

The two buttons work in ours through the system's browser (`OpenDocument`). All links lead to existing files, but 32 in
`MANUAL`, all 215 in `TIPS` and 24 in `SOLUTION` have other capitals than the files: fine on Windows and a usual Mac disk,
**broken on Linux**.

## What a Mac or Linux player misses

- **The settings of `SETUPS3.EXE`.** The game itself only stores a few settings; for the rest the player has to edit
  `s3re_settings.txt` (on the Mac in `~/Library/Application Support/Settlers 3`), section `...\Siedler3\1.0\General`:

  | Value | Allowed (read at 0x40d700) | GOG's | Meaning (texts of SETUPS3) |
  |---|---|---|---|
  | `ScrollMode` | 0, 1 | 0 | scroll with the right button, or at the screen's edges |
  | `ScrollSpeed` | 1 to 10 (not enforced) | 5 | |
  | `Resolution` | 0, 1, 2 | 0 | 640x480, 800x600, 1024x768 at the start (F1 to F3 in the game) |
  | `CDAudio` | 0, 1, 2 | 2 | off, music of the own nation, of all |
  | `SoundFormat` | 1, 2, 4 | 1 | quality; which number is which: not checked |
  | `FogSpeed` | 1, 3, 7, 15 | 1 | how softly the fog of war fades, four steps; order not checked |
  | `BuildHelp` | 0, 1 | 1 | building marks: dots only, or buildings and dots; order not checked |
  | `MessageLevel` | 0 to 9 | 9 | how many messages; not checked |
  | `Intro`, `NoAlpha` | 0, 1 | 1, 0 | intro film; dithered instead of transparent shadows |
- **The map editor.** Windows only; probably runs in Wine (not tried). Maps made elsewhere only need to be put in `Map/User`.
  "View Map in Game" starts the game with `-map "<file>"`.
- Nothing else: no other program here does something for the player.

**The least a Mac needs** (from the source, not from a traced run): `S3.EXE`, `regs.cmd`, `DATA.DAT`, the six CD markers, the 45
RGB565 files of `GFX/`, `SND/`, `MUSIC/`, `S3/`, `S3MCD/`, `S3QOTA/`, `Map/`, a writable `Save/` with `Multi/`; `MANUAL/` and
`TIPS/` for the two buttons. To confirm it, run with `S3RE_PORTABLE_TRACE=1` and collect the "open file" lines.

## What the texts tell us about the game

- **Command line:** no text mentions any. The options in the code: `-map X`, `-mouse`, `-blit`, `-noalpha`, `-messe`, `-version
  X`, `-debug`, `-netmon`, `-record`, `-play`, `-demo`, `-detach`, `-nodetach`, `-nopatch`, `-help` (0x405e50, 0x410da0).
- **Keys:** every key of the manual's list (`MANUAL/in_keyb/keyb.htm`) has a place in the code (`logic/events/`), as read there,
  not tried. Two behave otherwise than the manual says: Esc leaves the game only when it is over (`events_mouse.cpp`), and F5
  only acts after a use of the players menu (`re/process_events.md`), both as in the original. Not in that list: T (clock, in
  the Readme), Ctrl+B (building costs, Readme 1.52), Space, Home, G.
- **Our names for Ctrl and Alt were swapped** (put right 2026-12-28; only names, the numbers are the original's). The window
  sets bit 2 for Alt and 4 for Ctrl (0x45b370), and the manual agrees: Alt+1..9 stores a group,
  Alt+right button patrols, Ctrl+right button goes there without heeding the enemy, Ctrl+B shows the costs. The input script `player_actions.txt` still
  presses `alt+b`, which does nothing, so the building costs are in none of its pictures.
- **Version history:** 1.57 is the Gold release, the newest in the list. No known bugs are listed.

## GOG's list against the disk

- `.hashdb` has 1,626 checksums (MD5), `goggame-galaxyFileList.ini` 1,641 lines (some are folders and bare checksums). **1,625
  files are identical, none is altered.** The 1,626th, `winmmXP.dll` (for Windows XP), was not copied.
- **Two maps have a damaged name:** `512-4-Ödland.map` has a `™` for the `Ö`, `576-4-Matok´s Klingon Map.map` an `ï` for the
  `´`; the contents are right. So all 88 maps in `Map/User` came with GOG, none was added.
- **On disk, but not in the checksums (18):** `Chatlog.txt`, `errorlog.txt`, our lock file, the three saves, and 12 of GOG's
  installer (`gog.ico`, `support.ico`, `goglog.ini`, `goggame-galaxyFileList.ini`, the `.hashdb`, `.info`, `.script`, the
  `.lnk`, 4 `unins000.*`).
- **What GOG changed:** the 7 bytes, `_inmm.dll` and the music as Ogg files, the CDs' contents and markers side by side,
  `regs.cmd`.
- **Duplicates:** 56 groups, 53 MB, nearly all of it the three films; the rest are pictures of the help pages.

## Worth doing

1. **Press `ctrl+b` in `player_actions.txt`** instead of `alt+b` (a new picture of the original is needed, `docs/todo/ui.md`).
2. **Settings for players without `SETUPS3.EXE`:** at least the table above in the user's guide; better a small window or start
   options. Edge scrolling and scroll speed matter most on a trackpad.
3. **Use `SOLUTION/` and `MANUAL/` as test plans:** the goals of the missions next to what our missions do (pictures were only compared for mission 1, `docs/todo/ui.md`),
   and the manual's key list for the first long game on the Mac.
4. **Linux: open the help with the right capitals,** e.g. from a copy with corrected links. Only when a Linux version is given
   to others.
5. **The map editor as a source:** it writes the map chunks we call "decoys or editor data" (`re/file_formats.md`) and names
   terrain and objects. An editor of our own is a project for after the clean-up, if anyone wants it.
6. Later, for a smaller copy on the Mac: leave out the RGB555 files, the three double films and `SOLUTION/_vti_*` (175 MB).

## How to check again

From the repository's root; prints what is missing, altered or not GOG's (the two maps and `winmm*.dll` always appear):

```
python - <<'END'
import hashlib, os, struct, zipfile
game = "Settlers3Ultimate/"
archive = zipfile.ZipFile(game + "goggame-1207659185.hashdb")
data = archive.read(archive.namelist()[0])     # 12 bytes, then records: name (1024 bytes), MD5 as text (32)
gog = {}
for at in range(12, len(data), 1056):
    name = data[at:at + 1024].split(b"\0")[0].decode("utf-8", "replace")
    gog[name.replace("\\", "/").lower()] = data[at + 1024:at + 1056].decode().lower()
disk = {}
for folder, _, files in os.walk(game):
    for file in files:
        path = os.path.join(folder, file)
        disk[os.path.relpath(path, game).replace("\\", "/").lower()] = hashlib.md5(open(path, "rb").read()).hexdigest()
print("missing:", *sorted(gog.keys() - disk.keys()), sep="\n  ")
print("not GOG's:", *map(ascii, sorted(disk.keys() - gog.keys())), sep="\n  ")
print("altered:", *sorted(n for n in gog.keys() & disk.keys() if gog[n] != disk[n]), sep="\n  ")
END
```

Who names a file: `grep -aoE '[ -~]{5,}' Settlers3Ultimate/S3.EXE | grep -i NAME` (the other programs alike), its use by the
text's address in `build/s3.asm`, and `src/s3re/game/texts.h`, `tables.h`, `src/portable/` for ours.
