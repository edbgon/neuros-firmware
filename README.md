# bobris firmware for the Neuros Digital Audio Computer (1st gen)

A reworked version of Neuros firmware 2.23, the release Neuros published as
open source in 2004. It runs on the original Neuros with a hard disk
backpack (SSD conversions included) or the 128 MB NAND backpack.

It started as a speed-up and bug-fix project. Since 2.29-bobris6 it is also
a fully open firmware: the default build links **no closed library at
all**. The MP3, WMA, Ogg and FLAC decoders, the MP3 and FLAC encoders, the
FM and MyFi code, the USB driver and the kernel are all source code. The
only prebuilt parts of `woid.hex` are Neuros's two boot loaders and its
small manufacturing test block, passed on exactly as Neuros released
them.

This repository holds the complete firmware source and the build
scripts. The firmware source is used as it is, with nothing to patch;
the only file you have to download yourself is TI's C compiler. The
files of Neuros's 2.23 release that may not be redistributed (TI's WMA and
USB code, SanDisk's ECC code) and Neuros's closed libraries are not
included; the firmware doesn't use any of them. Nothing from TI, SanDisk
or Microsoft is in this repository.

## What's different from stock 2.23

### Playback

- FLAC playback with a new decoder: mono or stereo, 8 to 48 kHz, 8 to 24
  bit (played as 16 bit), all the block sizes common encoders write. Fast
  forward and rewind work.
- WMA uses a new decoder. It plays WMA v1 and v2, including files made by
  ffmpeg, which no official firmware could play.
- MP3 and Ogg Vorbis use new decoders.
- Ogg Vorbis files with large pages or embedded cover art play now. Every
  official firmware skipped them, 2.28 included. The time display is
  accurate, and fast forward and rewind work properly.
- Gapless playback between MP3 tracks and between Ogg tracks.
- WAV files with extra chunks (tags) in front of the audio play now.
- Faster track start.
- Now Playing menu (right key): Browse Artist and Browse Album list the
  songs by the playing artist or on the playing album without stopping
  playback.

### Recording

- FLAC recording at 8, 44.1 and 48 kHz, next to MP3 and WAV.
- MP3 recording uses a new encoder (64 to 160 kbps).

### Speed

- USB transfers are two to three times faster, thanks to a new USB driver
  and 16 KB transfers. Reading runs at about 750 kB/s (was 360). Writing
  reaches up to about 1 MB/s (was 300), which is close to what USB 1.1
  allows.
- Disk reads and writes cover several sectors per command. Sector caches
  serve both the disk and the NAND, and seeking in large files is faster.
- Faster NAND reads and writes, so the database browses faster on every
  backpack.
- The busiest drawing code runs from on-chip RAM, and the compiler
  optimiser is switched on for the UI, database and file system code.
- Up/Down scrolling speeds up while you hold the key.
- Optional faster memory timing (Bus Speed, below).

### Screen

- Every long line on Now Playing scrolls continuously instead of jumping
  back.
- The average bitrate shows on Now Playing (for example `128 KBPS`).
- The battery can show as an icon, a voltage or a percentage, and the
  reading can be calibrated.

### Fixes

- The player no longer freezes after being ejected from Linux.
- Building 2.23 with today's TI tools brought in a few bugs that Neuros's
  own builds never had: crackling in the right channel of stereo WMA, a
  jumpy battery reading, and overlay, stack and clock-register problems.
  These are all fixed.

### Taken over from 2.28

- FM tuning in 0.1 MHz steps.
- MyFi is called NeuroCast.
- NAND revive fix (write protection removed before erasing).
- HiSi is gone, because its web service no longer exists. The HiSi button
  can start a recording instead.

### Settings > Xtra Gear

| Item | What it does |
|---|---|
| Scroll Wrap | lists wrap round from the last item to the first (the 2.23 behaviour) or stop at the ends |
| Granularity | FM step of 100 or 200 kHz |
| Autoscan Mute | mutes the headphones while the NeuroCast autoscan runs |
| Highlight | top line of Now Playing shows the song or the artist |
| Play Cache | Off reads tracks straight from the disk instead of through the NAND cache (good for SSDs) |
| HiSi Key | Record: one press of HiSi starts recording |
| Bus Speed | faster external RAM timing: Standard (2.23), Fast, Faster, Fastest |
| Battery | status bar shows an icon, the voltage or a percentage |
| Charger | Ignore: for a charge port that reports a charger when none is plugged in |
| Battery Cal | calibrate the battery reading against a multimeter (two points) |
| Lock Switch | Off ignores the hold switch (for a worn switch that blocks the keys) |

If the player misbehaves after you raise Bus Speed, hold **Down** while you
switch it on. That puts Bus Speed back to Standard.

Settings carry over across updates. The new ones start out with the 2.23
behaviour.

Updating from 2.29-bobris1: reset Battery Cal (step the value below
2.00 V until it shows Reset, then Select). Points saved with bobris1 were
measured against the faulty reading.

## Installing on the player

**2.29-bobris6 (this source) has not been released yet:** it has not been
tried on the player as one image. Until it is, the latest release zip is
2.29-bobris5; building this source yourself gives an untested image.

Take `woid.hex` from the release zip (or build it, below). Copy it to the
`firmware` folder on the player's flash drive (`firmware/woid.hex`), then
unmount, unplug and update the way you would with an official Neuros
firmware.

If the player doesn't start after an update, hold **Play + Down** while you
switch it on. The boot loader then starts its own updater and flashes
`firmware/woid.hex` again. Keep an official image (2.28) around for that.

## Music database

The Neuros only plays files listed in its database, which is built on a
computer. [neuros-db](https://github.com/edbgon/neuros-db) builds it from
MP3, Ogg, WMA, WAV and FLAC files (Linux, Windows, macOS) and warns about
files the player can't play.

## Building (Linux)

### What you need

Python 3.8 or newer, `wine` with 32-bit support (a normal wow64 or
multilib install), `cabextract`, `gcc`, `g++`, `make`, `patch` and `curl`.

On Debian or Ubuntu, for example:

    sudo dpkg --add-architecture i386 && sudo apt update
    sudo apt install python3 wine wine32 cabextract gcc g++ make patch curl

### Downloads

Put these files in a folder called `downloads/` next to the scripts.
`prepare.py` checks each one by its SHA-256.

| File | Where | Needed |
|---|---|---|
| `CCS_3.3.83.20_Platinum.zip` | TI Code Composer Studio 3.3, for the C compiler (see below) | yes |
| `dsp_bios_setuplinux_5_31_09_16.sh` | TI DSP/BIOS 5.31.09: [TI legacy downloads](https://software-dl.ti.com/targetcontent/legacy_files/targetcontent/bios/bios_5_31/sabios-h16/dsp_bios_setuplinux_5_31_09_16.sh) | only for `OS=ti` |
| `firmware.zip` | Neuros 2.23 open source release: [open.neurosaudio.com (archived)](https://web.archive.org/web/20051001121524/http://open.neurosaudio.com/extra/firmware.zip) | only for the switches that link Neuros's closed libraries (`MP3=ti` and so on) |

SHA-256:

    77e20d9daf28ffe188d4430d06667e49b79f9698dc77b088b51096f2b401715f  CCS_3.3.83.20_Platinum.zip
    75db57957453580061e3f0f22b2ba516a146c0af759b4bd864d3bf3576741d9b  dsp_bios_setuplinux_5_31_09_16.sh
    0570e81acdebdc29adac0a00090a4b3e071b48783623e7512e1f70afb546c375  firmware.zip

### TI's C compiler

No open-source C compiler exists for the TMS320C54x, the DSP in the
Neuros, so the C files still go through TI's `cl500` (C54x code generation
tools 4.2.0). Everything after the compiler is open: GNU as (with a patch in
`tools/`) assembles, and `tools/lnk54.py` and `tools/hex54.py` link and
make the hex files.

TI gives the compiler away free of charge, but you have to download it
yourself, and only as part of Code Composer Studio 3.3:

1. Open [TI's CCS 3.3.83.20 download page](https://www.ti.com/tool/download/CCSTUDIO/3.3.83.20)
   and download `CCS_3.3.83.20_Platinum.zip` (about 650 MB).
2. TI asks you to sign in with a free myTI account and may ask a few
   export-control questions before the download starts.
3. Put the zip in `downloads/` as it is. Don't unpack or install it, and
   you don't need Windows.

`prepare.py` takes only two files out of the zip,
`setup/CodeGeneration_C5400.CAB` (the compiler) and `setup/CSL_C5400.CAB`
(the chip support library), and unpacks them into `ti/` with `cabextract`.
The compiler is a Windows program. It runs under Wine, in a private prefix
in `wineprefix/`, so your `~/.wine` is left alone. Nothing is installed
system-wide.

If you already have CCS 3.3 with the C5400 code generation tools, the zip
is still needed: `prepare.py` checks its SHA-256 so that every build uses
the same compiler.

### Build

    ./prepare.py        # once: checks the downloads, unpacks the TI compiler
    ./build.py          # about 20 s -> out/woid.hex

`prepare.py` unpacks the TI compiler, sets up the Wine prefix and builds
GNU binutils 2.34 for the C54x from ftp.gnu.org (about a minute). The
firmware source is `open_src_fw/` and the Neuros post-processing tools
(`buildtools_src/`) are built by `build.py`. Each build works on a copy of
the source in `work/`, so `open_src_fw/` is never changed.

Other ways to run it:

    ./build.py compile          # stop after compiling
    ./build.py check            # run the image checks again on out/woid.hex
    OPEN=strict ./build.py      # fail while anything closed is still in the image

Every build checks the overlay table, the menu strings and the template
alignment in the finished image. A build whose checks fail is renamed
`woid.hex.BAD`, so it can't be flashed by mistake. The build also lists any
closed code that is still linked; for the default build that is:

    [ closed code ] 0 words from 0 libraries
      restricted source files: 0
      kernel config: own; prebuilt boot images: 2

### Optional switches

Switches are environment variables, for example `MP3=ti ./build.py`. The
defaults build the all-open firmware. The alternatives link Neuros's or
TI's original parts again, which is handy for comparing or tracking down
a fault. `MP3=ti`, `WMA=ti`, `MPR=ti`, `AUTOSCAN=closed` and `MYFI=closed`
need Neuros's libraries: put `firmware.zip` in `downloads/` and run
`./prepare.py` again. The other `ti` switches use the TI downloads.

Firmware parts:

| Switch | Default | Alternative |
|---|---|---|
| `MP3` | `own`: our MP3 decoder | `ti`: TI's `mp3_far.lib` |
| `WMA` | `own`: our WMA decoder | `ti`: the WMA library (links with lnk500) |
| `MPR` | `own`: our MP3 encoder | `ti`: TI's `mpr_far.lib` |
| `REC` | `flac`: FLAC recording available | `wav`: leave FLAC recording out |
| `AUTOSCAN` | `own`: our FM channel search | `closed`: `autoscan.lib` |
| `MYFI` | `own`: our MyFi transmitter code | `closed`: `myfi.lib` |
| `RTS` | `own`: our C run-time helpers | `ti`: TI's `rts500EXT.lib` (needs `OS=ti`) |
| `FLT` | `own`: our float helpers | `ti`: TI's (only together with `OS=ti`) |
| `OS` | `own`: our kernel and memory map | `ti`: TI's DSP/BIOS kernel (needs the DSP/BIOS download, and the 32-bit C library for its configuration tool; links with lnk500) |

Build tools:

| Switch | Default | Alternatives |
|---|---|---|
| `LINK` | `own`: `tools/lnk54.py` | `ti`: TI's lnk500; `check`: both, stop if they differ |
| `HEX` | `own`: `tools/hex54.py` | `ti`: TI's hex500; `check`: both, stop if they differ |
| `ASM` | `gnu`: GNU as 2.34 with our patch (TI's if binutils is missing) | `ti`: TI's asm500 |
| `HDR` | `own`: our C headers (`source/INCLUDE`) | `ti`: TI's `cgtools/include` |
| `OPT` | `-o2` | compiler optimisation level for the folders below; `OPT=""` turns it off |
| `OPT_DIRS` | `UI MENU FONT ICON DB NDB FAT TAG DCACHE FLAC RTS` | source folders compiled with `OPT`; `all` for everything (risky: drivers depend on the old timing) |
| `OPT_FILES` | the codec, kernel and other hot files | single files compiled with `OPT` |

The replacement tools were checked against TI's: hex54 gives the same hex
files byte for byte, lnk54 the same linked sections, and GNU as the same
objects for all 395 files. `LINK=check` and `HEX=check` repeat that
comparison on every build.

Test builds (`TEST=NAME`) add diagnostics and are never meant for release.
The top of `build.py` says what each one shows.

Windows: the TI tools are Windows programs, so a native build is possible
in principle, but the scripts are only tested on Linux.

## Further reading

- [BUILD.md](BUILD.md): how the build works and what had to change for the
  newer TI tools.
- [OPEN_SOURCE_ROADMAP.md](OPEN_SOURCE_ROADMAP.md): what was replaced, how
  it was checked, and what's left. It also describes the development tree
  (test programs, the sim54 simulator), which is not part of this
  repository.

## Licence

The Neuros code and the changes in this repository are under the Neuros
licence (BSD-style), see [LICENSE.md](LICENSE.md). [NOTICE.md](NOTICE.md)
lists the third-party parts.
