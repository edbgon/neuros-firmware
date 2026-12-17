![bobris firmware for the Neuros Digital Audio Computer](docs/banner.png)

# bobris firmware for the Neuros Digital Audio Computer (1st gen)

A reworked Neuros firmware 2.23 (open-sourced by Neuros in 2004) for the
original Neuros with a hard disk (or SSD) or 128 MB NAND backpack.

Since 2.29-bobris6 the default build links **no closed library**: the MP3,
WMA, Ogg and FLAC decoders, the MP3 and FLAC encoders, FM, MyFi, the USB
driver and the kernel are all source. The only prebuilt parts of
`woid.hex` are Neuros's two boot loaders and a small factory test block,
passed on unchanged.

This repository has the complete source and build scripts. Nothing from
TI, SanDisk or Microsoft is in it, and none of Neuros's closed libraries;
the only thing to download yourself is TI's free C compiler.

## What's new compared with 2.23

- **Playback:** new FLAC decoder (8-48 kHz, up to 24 bit, FF/RW); new WMA
  decoder (v1/v2, also ffmpeg-made files); new MP3 and Ogg decoders; Ogg
  files with large pages or cover art play (every official firmware
  skipped them); gapless MP3 and Ogg; WAV files with tags in front; faster
  track start; Now Playing menu (right key) with Browse Artist / Browse
  Album and Song Map: the whole song as a loudness picture, FF/REW or
  Up/Down move a cursor, Right jumps there (the maps come from a
  [neuros-db](https://github.com/edbgon/neuros-db) sync; without one the
  screen still jumps, over a flat line) and Lyrics: synced lyrics as the
  song plays, the current line marked, Up/Down shift the timing by 0.2 s
  (lyrics from .lrc files, tags or LRCLIB, gathered by a neuros-db sync).
- **Recording:** FLAC at 8, 44.1 and 48 kHz beside MP3 and WAV; new MP3
  encoder (64-160 kbps); cleaner mic recordings (the player's own 689 Hz
  whine and the mic circuit's hum removed, no click at the end).
- **Speed:** USB 2-3x faster (reads ~750 kB/s, writes up to ~1 MB/s);
  multi-sector disk access and sector caches; faster NAND, so faster
  database browsing; optimised UI and file system code; key repeat speeds
  up; faster memory timing.
- **New:** a Tools menu (main menu) with a guitar tuner on the built-in mic
  (note, Hz, cents and a needle; reads within a few cents of a standalone
  tuner), a metronome (40-240 BPM, tap tempo, accent) and a spectrum
  analyzer on the mic; headphone crossfeed (bs2b-style, Low or High) under
  Settings > Xtra Gear.
- **Screen:** long Now Playing lines scroll; average bitrate shown;
  battery as icon, voltage or percentage, with calibration; accented
  letters (ÆØÅ, ÄÖÜ, é, ñ, ç, ß: all of Latin-1) in titles, lists and
  lyrics, sorted with Æ Ø Å after Z (written by neuros-db 0.1.0-beta.6 or
  later; sync again after updating).
- **Fixes:** no freeze after a Linux eject; bugs from building with newer
  TI tools fixed (WMA right-channel crackle, battery reading, overlays,
  stack, clock register); the sound buffers can no longer get out of step
  after a late interrupt (a "laser" warble on FM, line-in and mic, or with
  heavy FLAC files on a key press); SRAM and flash reads no longer hold off
  interrupts.
- **From 2.28:** FM in 0.1 MHz steps, MyFi renamed NeuroCast, NAND revive
  fix, HiSi removed (its button can start a recording).

### Settings > Xtra Gear

| Item | What it does |
|---|---|
| Scroll Wrap | lists wrap from last to first (2.23) or stop at the ends |
| Granularity | FM step of 100 or 200 kHz |
| Autoscan Mute | mutes the headphones during the NeuroCast autoscan |
| Now Playing | top line of Now Playing shows the song or the artist |
| Play Cache | Off reads straight from the disk, not via the NAND cache (good for SSDs) |
| HiSi Key | Record: HiSi starts a recording |
| Battery Display | status bar shows an icon, the voltage or a percentage |
| Charger Switch | Ignore: for a charge port that reports a charger when none is in |
| Battery Calibration | two-point calibration against a multimeter |
| Lock Switch | Off ignores a worn hold switch |
| Crossfeed | headphones: Off (default), Low or High; some of each channel goes to the other ear, as from speakers |

The external RAM always runs at the fastest timing (8 wait states). If the
player misbehaves, hold **Down** while switching on: that boot runs at the
2.23 timing. Settings survive updates; new ones start with the 2.23
behaviour. Coming from 2.29-bobris1: reset Battery Calibration (step below
2.00 V to Reset, then Select).

### Tools (main menu)

| Item | What it does |
|---|---|
| Guitar Tuner | chromatic tuner on the built-in mic (stops the music when opened) |
| Metronome | clicks in the headphones, 40-240 BPM, exact to the codec clock. Play starts/stops, Up/Down tempo, Select taps the tempo (it clicks along from the second tap), FF/REW beats a bar (1-8, the first beat higher; 1 = no accent), FF/REW held: volume |
| Spectrum | spectrum analyzer on the built-in mic: 20 bars, 86 Hz-16 kHz in thirds of an octave, 1 dB a pixel, peak marks. Up/Down gain 0 to +36 dB, Play holds the picture |

## Installing

The latest release is **2.29-bobris11** (zip on the GitHub releases page):
fully open, tested on the player as one image. Building this source gives
exactly the release's `woid.hex`.

Copy `woid.hex` (from a release zip, or built below) to `firmware/woid.hex`
on the player, unmount, unplug and update as with an official firmware. If
it won't start, hold **Play + Down** while switching on: the boot loader
flashes `firmware/woid.hex` again (keep an official 2.28 image for that).

The player only plays files in its database, built on a computer:
[neuros-db](https://github.com/edbgon/neuros-db) (Linux, Windows, macOS)
builds it and warns about files the player can't play.

## Building (Linux)

Needs Python 3.8+, `wine` with 32-bit support, `cabextract`, `gcc`,
`make`, `patch` and `curl`. On Debian/Ubuntu:

    sudo dpkg --add-architecture i386 && sudo apt update
    sudo apt install python3 wine wine32 cabextract gcc make patch curl

### Downloads

Put these in `downloads/`; `prepare.py` checks their SHA-256.

| File | Where | Needed |
|---|---|---|
| `CCS_3.3.83.20_Platinum.zip` | [TI CCS 3.3.83.20](https://www.ti.com/tool/download/CCSTUDIO/3.3.83.20) (free myTI account, ~650 MB; don't unpack) | yes |
| `dsp_bios_setuplinux_5_31_09_16.sh` | [TI legacy downloads](https://software-dl.ti.com/targetcontent/legacy_files/targetcontent/bios/bios_5_31/sabios-h16/dsp_bios_setuplinux_5_31_09_16.sh) | only for `OS=ti` |
| `firmware.zip` | [Neuros 2.23 release (archived)](https://web.archive.org/web/20051001121524/http://open.neurosaudio.com/extra/firmware.zip) | only for `MP3=ti` and the other closed-library switches |

    77e20d9daf28ffe188d4430d06667e49b79f9698dc77b088b51096f2b401715f  CCS_3.3.83.20_Platinum.zip
    75db57957453580061e3f0f22b2ba516a146c0af759b4bd864d3bf3576741d9b  dsp_bios_setuplinux_5_31_09_16.sh
    0570e81acdebdc29adac0a00090a4b3e071b48783623e7512e1f70afb546c375  firmware.zip

No open C compiler exists for the TMS320C54x, so the C files go through
TI's `cl500` (4.2.0). `prepare.py` takes only the compiler and chip support
library out of the CCS zip; it runs under Wine in a private
`wineprefix/`. Everything after the compiler is open: GNU as (patched, in
`tools/`), `tools/lnk54.py`, `tools/hex54.py` and `tools/image54.py`.

### Build

    ./prepare.py        # once: checks downloads, unpacks the compiler, builds GNU binutils
    ./build.py          # about 20 s -> out/woid.hex
    ./build.py check    # re-run the image checks on out/woid.hex
    OPEN=strict ./build.py   # fail while anything closed is linked

Nothing is installed system-wide, and builds work on a copy of the source
in `work/`. Each build checks the finished image (a failed one is renamed
`woid.hex.BAD`) and reports closed code; for the default build:

    [ closed code ] 0 words from 0 libraries
      restricted source files: 0
      kernel config: own; prebuilt boot images: 2

### Switches

Environment variables, e.g. `MP3=ti ./build.py`. The defaults build the
all-open firmware; the alternatives bring back the original parts for
comparison.

- Firmware: `MP3=ti`, `WMA=ti`, `MPR=ti` (MP3 encoder), `AUTOSCAN=closed`,
  `MYFI=closed` (these need `firmware.zip`, then `./prepare.py` again);
  `OS=ti` (DSP/BIOS), `FLT=ti`, `RTS=ti` (both need `OS=ti`); `REC=wav`
  (no FLAC recording); `MIC=old` (Neuros's mic path, no clean-up).
- Tools: `LINK` and `HEX` = `own`, `ti` or `check` (both, stop if they
  differ); `ASM=ti` (asm500 instead of GNU as); `HDR=ti` (TI's headers).
- Optimisation: `OPT` (default `-o2`), `OPT_DIRS`, `OPT_FILES`.
- `TEST=NAME`: diagnostic builds, described at the top of `build.py`.

The scripts are only tested on Linux.

## More

[BUILD.md](BUILD.md) (how the build works) and
[OPEN_SOURCE_ROADMAP.md](OPEN_SOURCE_ROADMAP.md) (what was replaced and
what's left).

## Licence

Neuros licence (BSD-style), see [LICENSE.md](LICENSE.md);
[NOTICE.md](NOTICE.md) lists the third-party parts.
