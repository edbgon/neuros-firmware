# bobris firmware for the Neuros Digital Audio Computer (1st gen)

A modified version of Neuros firmware 2.23, the release Neuros published as
open source in 2004. It runs on the original Neuros with a hard disk
backpack (including SSD-converted ones) or a 128 MB NAND backpack.

This repository holds only the changes (`bobris.patch`) and the build
scripts. The Neuros source and the TI tools come from their original
downloads, so nothing from TI, SanDisk or Microsoft is redistributed here.

## What's new compared to 2.23

Playback
- FLAC playback (new decoder written for this firmware): mono or stereo,
  8 to 48 kHz, 8 to 24 bit (played as 16 bit), standard block sizes (up
  to 4608, what every common encoder writes). Fast forward and rewind
  work. Files outside these limits (96 kHz, multichannel) are skipped.
- Ogg Vorbis files with large pages or embedded cover art now play (they
  were skipped by every official firmware, 2.28 included).
- Gapless playback between Ogg tracks and between MP3 tracks.
- Ogg: accurate time display, working fast forward and rewind.
- WAV files with extra chunks (tags) before the audio now play.
- Faster track start.
- Now Playing menu (right key): Browse Artist and Browse Album list all
  songs by the playing song's artist or on its album, while it keeps
  playing; Back returns to Now Playing.

Fixes
- WMA: no more crackling in the right channel of stereo files. This was
  a problem with building 2.23 using newer TI tools; Neuros's own builds
  were not affected.
- Battery voltage reads correctly (same kind of build problem; the reading
  jumped around).
- No more freeze after ejecting the player from Linux.

WMA files must come from a Microsoft encoder (Windows Media Player etc.).
WMA made by ffmpeg doesn't play on any Neuros firmware, official ones
included.

Speed
- USB transfers about two to three times faster: a new USB driver and
  16 KB transfers with multi-sector disk access. Reading from the player
  about 750 kB/s (was about 360), writing up to about 1 MB/s (was about
  300), close to the USB 1.1 limit; the backpack sets the write speed.
- Hot drawing code runs from on-chip RAM; faster screen refresh.
- Multi-sector disk reads and writes, a sector cache (NAND and disk) and
  faster seeking in large files.
- Faster NAND reads and writes, so the database browses faster on every
  backpack and the play cache and database copy fill faster.
- Optional faster memory timing (Bus Speed, see below).

Screen and keys
- All long names on Now Playing scroll continuously.
- Average bitrate shown on Now Playing (e.g. `128 KBPS`).
- Up/Down fast scroll starts sooner and speeds up while held.

From 2.28
- FM tuning in 0.1 MHz steps, MyFi renamed NeuroCast, NAND revive fix.
- HiSi is removed (its web service is gone); the HiSi button can record.

Settings > Xtra Gear
| Item | What it does |
|---|---|
| Scroll Wrap | lists wrap from the last item to the first |
| Granularity | FM step 100 or 200 kHz |
| Autoscan Mute | mute while the FM autoscan runs |
| Highlight | Now Playing top line: song or artist |
| Lock Switch | ignore the lock switch (for a broken switch) |
| Play Cache | Off reads tracks straight from the disk instead of the NAND play cache (for SSDs) |
| HiSi Key | Record: one press of HiSi starts recording |
| Bus Speed | faster external RAM timing: Standard (2.23), Fast, Faster, Fastest |
| Battery | status bar shows the icon, the voltage or a percentage |
| Charger | Ignore: for a charge port that reports a charger when none is plugged in |
| Battery Cal | calibrate the battery reading against a multimeter (two points) |

Updating from 2.29-bobris1: reset Battery Cal (step the value below
2.00 V until it shows Reset, then Select). Points saved with bobris1 were
measured against the faulty reading.

If the player misbehaves after raising Bus Speed, hold **Down** while
switching it on; that resets Bus Speed to Standard.

## Music database

The Neuros only plays files listed in its database, which is built on a
computer. [neuros-db](https://github.com/edbgon/neuros-db) builds it from
MP3, Ogg, WMA, WAV and FLAC files (Linux, Windows, macOS), and warns about
files the player can't play.

## Downloads

Put these four files in a folder called `downloads/` next to the scripts.
`prepare.py` checks each one by its SHA-256.

| File | Where |
|---|---|
| `firmware.zip` | Neuros 2.23 open source release: [open.neurosaudio.com (archived)](https://web.archive.org/web/20051001121524/http://open.neurosaudio.com/extra/firmware.zip) |
| `CCS_3.3.83.20_Platinum.zip` | TI Code Composer Studio 3.3: [ti.com](https://www.ti.com/tool/download/CCSTUDIO/3.3.83.20) (free TI account) |
| `dsp_bios_setuplinux_5_31_09_16.sh` | TI DSP/BIOS 5.31.09, Linux installer: [TI legacy downloads](https://software-dl.ti.com/targetcontent/legacy_files/targetcontent/bios/bios_5_31/sabios-h16/dsp_bios_setuplinux_5_31_09_16.sh) |
| `buildtools_src-1.0.tar.gz` | Neuros build tools (released by Neuros in 2005, Linux port by nerochiaro): [nerochiaro.net (archived)](https://web.archive.org/web/2006/http://nerochiaro.net/code/neuros/buildtools_src-1.0.tar.gz) |

SHA-256:

    0570e81acdebdc29adac0a00090a4b3e071b48783623e7512e1f70afb546c375  firmware.zip
    77e20d9daf28ffe188d4430d06667e49b79f9698dc77b088b51096f2b401715f  CCS_3.3.83.20_Platinum.zip
    75db57957453580061e3f0f22b2ba516a146c0af759b4bd864d3bf3576741d9b  dsp_bios_setuplinux_5_31_09_16.sh
    a17a58438ca0e65c2e38058f717c0d787cd91faf0c269e78fa2b043f80c6d1c1  buildtools_src-1.0.tar.gz (unpacked .tar)

The build tools file may arrive gzipped or already unpacked, depending on
the browser; both work.

Only the C54x compiler and chip support library are taken from the CCS
zip; DSP/BIOS 5.31.09 is the last version that supports the C54x. Nothing
is installed system-wide.

## Building (Linux)

Needs Python 3.8 or newer, `wine` (with 32-bit support, i.e. a normal
wow64 or multilib install), `cabextract`, `gcc`, `g++`, `patch`, and the
32-bit C library (TI's BIOS configuration tool is a 32-bit Linux program).

    ./prepare.py        # once: checks downloads, unpacks, applies the patch
    ./build.py          # about 30 s -> out/woid.hex

Everything stays inside this folder: the TI tools go to `ti/`, the
compiler runs in a private Wine prefix in `wineprefix/` (your `~/.wine` is
not touched), each build works on a copy in `work/`.

`./build.py check` re-runs the image checks on `out/woid.hex`. A build
whose checks fail is renamed `woid.hex.BAD` so it can't be flashed by
mistake.

Windows: the TI tools are Windows programs, so a native build is possible
in principle, but the scripts are only tested on Linux.

## Flashing

Copy `woid.hex` to the `firmware` folder on the player's flash drive
(`firmware/woid.hex`) and update the way you would with an official Neuros
firmware.

If the player doesn't start after an update, hold **Play + Down** while
switching it on: the boot loader starts its own updater, which flashes
`firmware/woid.hex` again. Keep an official image (2.28) around for that.

Settings are kept across updates; the new ones start at the 2.23
behaviour.

## Licence

The Neuros code and the changes in this repository are under the Neuros
licence (BSD-style), see [LICENSE.md](LICENSE.md). [NOTICE.md](NOTICE.md)
lists the third-party parts that end up in a built image.
