# Open-source roadmap

Started 2026-12-01 from bobris5 (`244854d`). Updated 2026-12-15.

**Goal:** everything bobris5 does, with every line in `woid.hex` built from
source we can publish.

## Where we are

- The default build links **no closed library code** and compiles **no
  restricted source** (`./build.py` reports both; `OPEN=strict` fails the
  build otherwise).
- Not ours, kept on purpose: the prebuilt boot loaders `boot100.hex` and
  `basicboot.hex`, and Neuros's test block `mfg.hex` (step 9).
- Still closed in the toolchain: TI's compiler `cl500` (free, under Wine).
  TI's assembler and linker are only used by the comparison builds
  `OS=ti` and `WMA=ti`.
- Every old part is still selectable for comparison (`MP3=ti`, `WMA=ti`,
  `OS=ti`, ...; see README.md).

## Released: bobris7 (2026-12-15)

- No more sound glitches with the own kernel when scrolling fast through
  the song list (music and FM). An interrupt taken in the few cycles before
  "interrupts off" takes effect turned them back on; `HWI_disable` now
  checks for that. Also: tasks come back from a wait with interrupts on,
  deleting a semaphore or mailbox takes waiting tasks off first, and the
  idle task no longer sleeps the CPU (that delayed the sound interrupt).

## Released: bobris6 (2026-12-14)

- The default build ran on the player as one image (own kernel, our C
  headers, the larger Ogg heap, image54): music (MP3, FLAC and others),
  FM, mic recording, menus. Two kernel fixes came out of it: a task
  that lowers its own priority keeps the CPU (the song cache had been left
  above the UI), and the sound buffers can't get out of step.
- FLAC recording works (plays back, `flac -t` passes).

## What's left

- **C compiler:** no open C54x compiler exists; writing a back end (e.g.
  for cproc+QBE or chibicc) would take months. The realistic end point is
  open firmware built with TI's free compiler.
- Optional:
  - lnk54 for `OS=ti`/`WMA=ti` (comparison builds only).
  - The MDCT assembly's step 7 compares table addresses signed. That is
    right only while the tables sit below 8000h (they do: C0h and 10F7h).
  - Player checks not yet reported: Ogg gapless and seek; MP3 at
    320 kbps, 48 kHz, mono, MPEG-2.5, gapless.
  - MP3 encoder: no short blocks (attacks can smear); mono is coded as
    stereo.
  - FLAC recording: no MD5; up to 23 ms dropped at the end.

## What was replaced

| Was | Size (words) | Now | Default since | On the player |
|---|---:|---|---|---|
| `eccutil.c` (SanDisk) | | `NAND/NAND_ecc.c` | 2026-12-01 | ok |
| TI USB enumeration (`USB_enum.c`, `USB_fxn.c`, `usb_*.h`) | | own chapter 9 + PDIUSBD12 driver | 2026-12-01 | ok |
| `rts500EXT.lib` integer part | | `RTS/RTS_helpers.asm`, `RTS_lib.c` | 2026-12-01 | ok |
| `utils_far.lib` + `TISTD/` (xDAIS) | 4,383 | own EQ, rate converter, glue, `IFACE/` headers | 2026-12-01 | ok |
| `ogg.lib` | 46,374 | Tremor lowmem port (`DECODER/vorbis`) | 2026-12-01 | ok |
| `mp3_far.lib` | 22,608 | `DECODER/mp3dec` | 2026-12-02 | ok |
| `autoscan.lib`, `myfi.lib` | 5,251 | `AUTOSCAN/`, `FMXMIT/` | 2026-12-02 | ok |
| — (new) | | FLAC recording (`ENCODER/flacenc`) | 2026-12-02 | not approved |
| `mpr_far.lib` | 68,125 | `ENCODER/mp3enc` | 2026-12-07 | ok |
| `rts500EXT.lib` float part | | `RTS/RTS_float.c` (`FLT=own`) | 2026-12-07 | ok |
| `bios.a54f` + tconf config | 7,065 | own kernel (`source/OS`) | 2026-12-07 | ok |
| `wma_tni...l54` | 58,986 | `DECODER/wmadec` | 2026-12-07 | ok |
| hex500, lnk500, asm500 | | `tools/hex54.py`, `lnk54.py`, GNU as | 2026-12-07 | same image |
| TI C headers | | `source/INCLUDE` | 2026-12-07 | not yet |
| image, hexmerger, bootversion, emuflash | | `tools/image54.py` | 2026-12-09 | same image |

"ok" = that part ran on the player in its own test build.

## Decisions

- 2026-12-01: a fully open toolchain is the final goal. Own WMA decoder
  (FFmpeg as PC reference only, no GPL). MP3 recording stays. FM radio
  matters.
- 2026-12-02: step 5 was written after reading the disassembly of
  `myfi.lib` and `autoscan.lib`, against the rule below. Owner's decision:
  keep it.
- 2026-12-07: keep Neuros's boot loaders (step 9).
- 2026-12-09: pre-1.0 (beta encoder) Ogg files are not supported.

## Notes per step

**1. Small rewrites.** NAND ECC: SmartMedia Hamming, checked against every
single-bit error. USB: own enumeration, same descriptors and serial. RTS:
TI's helpers leave SXM in fixed states that optimised code relies on;
ours copy that contract (`TEST=rtscmp` compared 36,000 calls on the
player).

**2. Audio utilities.** EQ measured on the player from TI's (peaking bands
at 61/250/1k/4k/12k Hz); ours are Q29 biquads, within 0.8 dB. Rate
converter: 24-tap windowed sinc, 32 phases, bit-exact with the PC model,
6 % of the DSP for stereo. 16-bit FLAC uses one assembly LPC routine (fixes
clicks with ffmpeg's 15-bit coefficients).

**3. Ogg Vorbis.** Tremor lowmem port, 88-90 dB against Tremor on the PC.
Hot loops in assembly (MDCT, residue, bit reader, dequantising). Floor 0
added for old files. Heap 0x7030 words (2026-12-09), with 16/16 decode
trees built in place; the 16 playable Xiph vectors peak at 12.1K of 14.4K
longs. The five pre-1.0 vectors need over 16.5K and are not supported.

**4. MP3 decoder.** Own Layer III (MPEG-1/2/2.5) after minimp3's structure
(CC0 tables), Huffman, transforms and synthesis in assembly; ISO
compliance PCM within the full-accuracy limit (rms 0.279 of 0.289). No
free format, no Layer I/II.

**5. FM.** Own channel search (hiss and level per channel) and MyFi (rate
conversion, pre-emphasis, stereo multiplex). MyFi only has odd channels:
the CPLD's PLL takes no lowest frequency bit.

**6. Recording.** 6A FLAC (8/44.1/48 kHz, beside MP3 and WAV). 6B MP3
encoder: MPEG-1 Layer III, joint stereo, no psychoacoustic model; same
memory windows as TI's library.

**7. Kernel.** Same API names as DSP/BIOS (TSK, SEM, MBX, SWI, CLK, PRD,
HWI, MEM, LCK); hand-written memory map, no tconf. Crackle bug found on the
player: `HWI_disable` read ST1 before `SSBX INTM` took effect, so
interrupts stayed off (fixed with two NOPs, as in TI's hwi.h54).

**8. WMA.** Own v1/v2 decoder, 71.6 dB or better against FFmpeg on 144
encodings; also plays stock-ffmpeg WMA, which TI's library could not.
Tables are read from paged flash.

**9. Boot loaders.** Not replaced: boot100 is the Play+Down updater and is
rewritten on every update; a bad loader bricks the player without JTAG.
basicboot is only rewritten when its version changes (it never has).

**10. Toolchain.** hex54 and image54 give the same output byte for byte;
lnk54 gives the same sections (lnk500's placement rules are in its
docstring); GNU as with `tools/binutils-tic54x.patch` gives the same
objects for all 395 files. Own C headers change the image only where TI's
`string.h` inlined string functions. A C54x simulator (sim54, in the
development tree) runs the linked firmware code on the PC: all four
decoders match their PC builds sample for sample. Check switches:
`HEX=check`, `LINK=check` (BUILD.md); image54 was checked against the old
tools in the development tree.

## Rules

- Each replacement gets its own test build and a player run before a
  release; the old part stays selectable for comparison.
- New code comes from specifications or permissive references, never from
  disassembly of the closed libraries (sizes and call interfaces from the
  map are fine).
- No real music and no personal data in the repo.
- This repository is a copy of the development tree without restricted
  files, closed libraries, Neuros's build outputs or CCS. Test programs,
  the simulator and test logs stay in the development tree.
