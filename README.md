![bobris firmware for the Neuros Digital Audio Computer](docs/banner.png)

# bobris firmware for the Neuros Digital Audio Computer (1st gen)

A reworked version of Neuros firmware 2.23 for the original Neuros, with a
hard disk, SSD or 128 MB NAND backpack.

Every part of it is built from source in this repository: the music
decoders and encoders, FM, MyFi, the USB driver and the kernel. The only
prebuilt pieces are Neuros's boot loaders. Nothing from TI, SanDisk or
Microsoft is included; the only thing you download yourself is TI's free
C compiler.

## Features

**Playback**
- FLAC, plus new MP3, WMA and Ogg decoders that play files the official
  firmware skipped.
- Gapless MP3 and Ogg.

**Now Playing menu** (press Right while a song plays)
- **Browse Artist** and **Browse Album**: the playing song's artist or album.
- **Song Map**: the whole song as a loudness graph; move the cursor and
  jump to any spot.
- **Lyrics**: synced lyrics that follow the song. Select, then Up/Down,
  adjusts the timing.
- **Cover**: the album cover.

Song maps, lyrics and covers are made by
[neuros-db](https://github.com/edbgon/neuros-db) when it syncs.

**Recording**
- FLAC, MP3 and WAV.
- Cleaner mic recordings: the player's own whine and hum are removed.

**Tools** (main menu)
- **Guitar Tuner**: a chromatic tuner using the built-in mic.
- **Metronome**: 40-240 BPM. Tap Select to set the tempo; FF/REW sets the
  beats in a bar.
- **Spectrum**: a spectrum analyzer using the built-in mic.

**Everyday use**
- USB transfers 2-3 times faster, and quicker menus and browsing.
- Long titles scroll on Now Playing.
- Battery shown as an icon, voltage or percentage, with calibration.
- Accented letters (å ø æ ä ö é ñ ü …) in titles, lists and lyrics.
- Headphone crossfeed.

**From the official 2.28**
- FM in 0.1 MHz steps; MyFi renamed NeuroCast.
- The HiSi button can start a recording.

## Settings > Xtra Gear

| Setting | What it does |
|---|---|
| Scroll Wrap | lists wrap around at the ends, or stop |
| Granularity | FM tuning step: 100 or 200 kHz |
| Autoscan Mute | mutes the headphones while NeuroCast scans |
| Now Playing | top line shows the song or the artist |
| Play Cache | Off plays straight from the disk instead of the NAND cache (good for SSDs) |
| HiSi Key | Record: the HiSi button starts a recording |
| Battery Display | icon, voltage or percentage |
| Charger Switch | Ignore: for players that think a charger is plugged in when it isn't |
| Battery Calibration | match the battery reading to a multimeter |
| Lock Switch | Off ignores a worn hold switch; Backlight turns the switch into a backlight-on switch instead of a lock |
| Crossfeed | headphones: Off, Low or High; blends a little of each channel into the other ear, like listening to speakers |

If the player acts up after an update, hold **Down** while switching it on
to start it with the original, slower memory settings.

## Installing

The latest release is **2.29-bobris12**; download the zip from the GitHub
releases page. Building this source gives exactly the same `woid.hex`.

1. Copy `woid.hex` to `firmware/woid.hex` on the player.
2. Unmount and unplug it, then update as you would with official firmware.

If it won't start, hold **Play + Down** while switching on to flash
`firmware/woid.hex` again. Keep an official 2.28 image around for this.

The player only plays songs listed in its database, which is built on a
computer with [neuros-db](https://github.com/edbgon/neuros-db) (Linux,
Windows, macOS). Use neuros-db 0.1.0-beta.7 or later for album covers.

## Building (Linux)

You need Python 3.8+, `wine` with 32-bit support, `cabextract`, `gcc`,
`make`, `patch` and `curl`. On Debian/Ubuntu:

    sudo dpkg --add-architecture i386 && sudo apt update
    sudo apt install python3 wine wine32 cabextract gcc make patch curl

Download TI's free
[`CCS_3.3.83.20_Platinum.zip`](https://www.ti.com/tool/download/CCSTUDIO/3.3.83.20)
(needs a free myTI account, about 650 MB; don't unpack it) into
`downloads/`, then run:

    ./prepare.py    # once: unpacks the compiler and builds the other tools
    ./build.py      # about 20 s; writes out/woid.hex

Nothing is installed system-wide; everything stays in this folder. Each
build checks the finished image and reports any closed code it contains
(none, for the default build).

`build.py` also takes switches that bring back Neuros's original parts for
comparison (`MP3=ti` and others) and make test builds with diagnostics.
They're described at the top of `build.py`. Some need extra downloads:

| File | Where | Needed for |
|---|---|---|
| `dsp_bios_setuplinux_5_31_09_16.sh` | [TI legacy downloads](https://software-dl.ti.com/targetcontent/legacy_files/targetcontent/bios/bios_5_31/sabios-h16/dsp_bios_setuplinux_5_31_09_16.sh) | `OS=ti` |
| `firmware.zip` | [Neuros 2.23 release (archived)](https://web.archive.org/web/20051001121524/http://open.neurosaudio.com/extra/firmware.zip) | `MP3=ti` and the other closed-library switches |

`prepare.py` checks every download against these SHA-256 sums:

    77e20d9daf28ffe188d4430d06667e49b79f9698dc77b088b51096f2b401715f  CCS_3.3.83.20_Platinum.zip
    75db57957453580061e3f0f22b2ba516a146c0af759b4bd864d3bf3576741d9b  dsp_bios_setuplinux_5_31_09_16.sh
    0570e81acdebdc29adac0a00090a4b3e071b48783623e7512e1f70afb546c375  firmware.zip

## Not done

- The boot loaders are still Neuros's, because replacing them risks
  bricking the player.
- The C compiler is still TI's; there is no open one for this chip. It runs
  under Wine. Everything after it (assembler, linker, image tools) is open.

## More

[BUILD.md](BUILD.md) explains how the build works, and
[OPEN_SOURCE_ROADMAP.md](OPEN_SOURCE_ROADMAP.md) what was replaced and
what's left.

## Licence

Neuros licence (BSD-style); see [LICENSE.md](LICENSE.md).
[NOTICE.md](NOTICE.md) lists the third-party parts.
