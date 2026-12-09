# Building the Neuros 2.23 firmware on Linux

    ./build.py            # -> out/woid.hex (+ out/Neuros200.map)
    ./build.py compile    # compile only

Builds in about 20 seconds. `open_src_fw/` is never modified; every build
copies it to `work/`.

## Toolchain (not open source, all free downloads)

| Part | From | Where |
|---|---|---|
| C54x compiler, assembler, linker (and hex500, only for `HEX=ti`/`check`) v4.2.0 | `CCS_3.3.83.20_Platinum.zip` → `CodeGeneration_C5400.CAB` | `ti/c5400/cgtools` (run under Wine) |
| Chip support library (`csl5416x.lib`) | same zip → `CSL_C5400.CAB` | `ti/c5400/csl` |
| DSP/BIOS 5.31.09 (last with C54x), **only for `OS=ti`** | `dsp_bios_setuplinux_5_31_09_16.sh` (TI legacy page) | `ti/bios_5_31_09` |

### Open replacements (step 10 of OPEN_SOURCE_ROADMAP.md)

| TI tool | Replacement | Switch | Checked |
|---|---|---|---|
| Neuros's `image`, `hexmerger`, `bootversion`, `emuflash` | `tools/image54.py` | always | byte for byte (`woid.hex`), default and test builds |
| `hex500` | `tools/hex54.py` | `HEX=own` (default), `HEX=ti`, `HEX=check` (both, compared) | byte for byte |
| `lnk500` | `tools/lnk54.py` (reads the same `.lkf`/`.cmd` files) | `LINK=own` (default), `LINK=ti`, `LINK=check` (both, compared with `tools/lnkcmp54.py`) | every section the same (addresses, flags, words), both variants; `OS=ti` and `WMA=ti` still use lnk500 |
| `asm500` (and the assembler step of `cl500`) | GNU as 2.34 with `tools/binutils-tic54x.patch`, run by `tools/gas54.py` | `ASM=gnu` (default), `ASM=ti` | all 395 objects equal to TI's (`tools/objcmp54.py`); the firmware image has the same sections and contents |
| TI's C headers (`cgtools/include`) | `source/INCLUDE` (ours, written from the C standard) | `HDR=own` (default), `HDR=ti` | builds; the image differs only where TI's `string.h` inlined string functions in `-o2` files (the image gets a little smaller), **not yet tried on the player** |

GNU binutils for `ASM=gnu`: `prepare.py` runs `tools/build-binutils.sh`, which downloads 2.34 from
ftp.gnu.org, checks its SHA-256, applies the patch and installs into
`binutils/` (ignored by git). With `ASM=gnu` the C files go through
`cl500 -n` (TI's compiler, which stops at the `.asm`) and then GNU as.

Wine uses its own prefix in `wineprefix/` (not `~/.wine`).

With `OS=own` (the default) no BIOS configuration is generated: the memory
map is `source/OS/neuros200cfg.cmd`, written by hand, and the other
`neuros200cfg*` files are one-line stubs. Neither DSP/BIOS nor the chip
support library is on the include or library path. Only `OS=ti` runs TI's
`tconf` (32-bit Linux, bundled Java) on `port/neuros200.tcf`, and only then
is the DSP/BIOS download needed.

## Changes needed for the newer TI tools (`port/`, applied to `work/`)

- **BIOS config regenerated with 5.31** (`OS=ti` only). `port/neuros200.tcf` is the
  original `neuros200.cdb` (BIOS 4.80) converted with TI's `cdb2tcf`.
- **`SWI_data` renamed to `SWI_codecData`.** BIOS 5.x uses `SWI_data`
  internally for kernel state.
- **Small SYS handlers and printf stand-ins** (`port/neuros_sys.c`). BIOS
  5.31's kernel is bigger than 4.80's; without its printf and message
  strings (which only reach a debug trace buffer) the firmware fits its
  memory map again. Margins are tight: IPROG 6 words, MEMD_CONST 9 words.
- **Linker syntax:** `(NOLOAD)` → `, type = NOLOAD`.
- **Build tools:** Neuros's post-processing tools are replaced by
  `tools/image54.py` (same output).

## Status

The image has the same layout as Neuros's own 2.23 image
(`source/DEBUGFLASHER/Debug/woid_flash.hex`): same address ranges, same
bootloader stamp. The contents differ (different compiler, own kernel and
codecs).

Compare with: `tools/hexcompare.py out/woid.hex woid_flash.hex`, where
`woid_flash.hex` is `open_src_fw/source/DEBUGFLASHER/Debug/woid_flash.hex`
from Neuros's `firmware.zip` (not included here).
