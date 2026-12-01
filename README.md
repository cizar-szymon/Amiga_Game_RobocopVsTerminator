# RoboCop versus The Terminator for the Amiga with a Warp card

**RoboCop versus The Terminator** (Virgin Games, 1993) from the Mega Drive on the Amiga. This port
runs the **original Mega Drive code natively on the 68060** of a Warp card: the 68000 code of the
cartridge is not emulated, only the Mega Drive hardware (the VDP picture chip, the sound, the pads)
is replaced by Amiga code.

**This is a special port for the Amiga 500 / 1200 / 3000 / 4000 with a Warp accelerator card:
Warp 560, Warp 1240, Warp 1260, Warp 1260 Extreme or Warp 7060.** It was ported and tested on an
A1200 with a Warp 1260 Extreme (68060). The Warp's graphics card makes full speed possible: the
game runs like the European console (PAL, 50 frames per second) on an RTG screen.

This is a test (beta) version.

- the original game, full speed, on an RTG screen
- a settings window: Paula or AHI sound, keyboard with changeable keys, 2-button joystick (two layouts,
  the third action on Space), CD32 pad
- keys: cursor keys, Z fire, X jump, A change weapon, Return Start, P pause; Esc asks before quitting
- **bug reports from the game**: F10 saves a picture and the state of the game and opens the WarpReport window (e-mail, description) to send them to the game server

## Play it

The release is in [`releases/amiga`](releases/amiga): `RoboCopVsTerminator-<version>.zip`, also
unpacked next to it. On the Amiga: `UnZip RoboCopVsTerminator-<version>.zip -d Work:Games`, then put
your ROM into `RoboCopVsTerminator/rom` and double-click **RoboCop**. Read
[`RoboCop_en.txt`](releases/amiga/RoboCopVsTerminator/doc/RoboCop_en.txt) (Polish:
[`RoboCop.txt`](releases/amiga/RoboCopVsTerminator/doc/RoboCop.txt)),
[`Install.txt`](releases/amiga/RoboCopVsTerminator/doc/Install.txt) and the release history
[`RoboCop_release_en.txt`](releases/amiga/RoboCopVsTerminator/doc/RoboCop_release_en.txt).

**Requirements:** an Amiga with a 68060 (Warp card), Fast RAM, AmigaOS 3.2, RTG (Picasso96),
`mmu.library` (MMULib by Thomas Richter). Bug reports need a TCP/IP stack.

**The ROM is not included.** You need your own dump of the cartridge **RoboCop versus The Terminator
(Europe)**, 2 097 152 bytes, SHA-1 `21348f50ccb0031108ce3fb999026688e9bef4ed`, as
`RoboCopVsTerminator/rom/robocop.md`. The program reads it at start; the game code is never stored
in this repository or in the release.

**The sound recordings are not included.** The game plays its sounds from recordings in `sounds/`
(`index.txt` and `*.snd`); without them the game is silent.

## How it works

The 68000 code runs on the 68060 under `mmu.library`: the Mega Drive address space (ROM at
`$000000`, RAM at `$FF0000`) is mapped into the game's own MMU context, accesses to the Mega Drive
hardware fault and are handled by a fast bus error handler, the VBlank interrupt is delivered as a
task exception, and the game's busy wait for the next frame is patched into a real wait. The VDP
picture (two planes, the window plane, sprites) is drawn by a renderer with tile caches into an
8-bit RTG screen. Sound: the game writes GEMS sound commands into the Z80 memory; the port reads
them there and plays recordings through Paula or AHI.

The port is built on the code of the Urban Strike port. The full story, the measurements and the
decisions: [`docs/PORTING.md`](docs/PORTING.md).

## Building

- Amiga: bebbo's gcc in Docker (`amigadev/crosstools:m68k-amigaos-gcc10`):
  `port\amiga\native\build.ps1` (game), `port\amiga\launcher\build.ps1` (settings window).
- PC reference version (Musashi + SDL2, MSYS2 UCRT64): `port\pc\build.ps1`.
- Release: `sh tools/make_release.sh`.

## Licence

The port code is under the GNU GPL 2 (`COPYING`). RoboCop (C) Orion Pictures, The Terminator (C)
Cinema '84, game (C) 1993 Virgin Games – not included.
