# Third-party parts

## In this repository

- **Neuros Audio** (and its parent company Digital Innovations): the
  firmware source in `open_src_fw/`, released by Neuros in 2004 under the
  Neuros licence (see LICENSE.md and `Firmware License.html`). Many files
  still carry their old "Confidential Proprietary" banners from before
  that release. Three prebuilt images from the release are included
  unchanged because no source exists: the boot loaders
  `ccs_projects/Boot_Loader/boot100/build/output/boot100.hex` (the updater,
  which Neuros built with TI's DSP/BIOS) and
  `source/BASICBOOT/Debug/basicboot.hex`, and the manufacturing test block
  `ccs_projects/Main_APP/Neuros200/build/mfg.hex`.
- **Neuros build tools** (`buildtools_src/`): the post-processing tools
  (bootversion, emuflash, hexmerger, image), whose source Neuros released
  in 2005, with the Linux port by nerochiaro. The `image` tool's section
  limit is raised here. No licence was stated with that release.
- **Xiph.Org Foundation**: the Ogg Vorbis decoder (`DECODER/vorbis/`) is a
  port of Tremor's lowmem branch. Those files keep Xiph's headers, which
  refer to Tremor's `COPYING`; its licence is:

      Copyright (c) 2002, Xiph.org Foundation

      Redistribution and use in source and binary forms, with or without
      modification, are permitted provided that the following conditions
      are met:

      - Redistributions of source code must retain the above copyright
        notice, this list of conditions and the following disclaimer.
      - Redistributions in binary form must reproduce the above copyright
        notice, this list of conditions and the following disclaimer in the
        documentation and/or other materials provided with the distribution.
      - Neither the name of the Xiph.org Foundation nor the names of its
        contributors may be used to endorse or promote products derived
        from this software without specific prior written permission.

      THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
      ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
      LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
      A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE FOUNDATION
      OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
      SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
      LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
      DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
      THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
      (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
      OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

Everything else in the default image is new code written for this
firmware, under the same licence as the rest of the changes: the MP3,
WMA and FLAC decoders, the MP3 and FLAC encoders, the FM channel search
and MyFi code, the USB driver (from the Philips PDIUSBD12 data sheet), the
NAND error correction, the C run-time and float helpers, the C headers
and the kernel. The WMA and FLAC decoders and the encoders were written
from the published format descriptions; FFmpeg and libFLAC served only as
references on the PC, and none of their code is used. The MP3 decoder
follows the structure of minimp3 (public domain, CC0) with its own
fixed-point arithmetic.

The default build links no TI, SanDisk or Microsoft library (`build.py`
reports `0 words from 0 libraries`). The only exception is inside
Neuros's prebuilt `boot100.hex`.

## Used only to build

- **Texas Instruments**: the C54x C compiler `cl500` (CCS 3.3), run under
  Wine, downloaded by you. TI's licence terms apply to it; it is not part
  of the image.
- **GNU binutils 2.34** (GPL v3 or later), downloaded from ftp.gnu.org by
  `prepare.py` and built with `tools/binutils-tic54x.patch` for the
  assembler.

## Not in this repository

The files of the 2.23 release that may not be redistributed (SanDisk's
`NAND/eccutil.c`, TI's `TISTD/` WMA headers and `USB/` code) are not
included; the firmware has its own code in their place. Neuros's prebuilt
libraries (`LIBs/`: MP3, MP3 encoder, Ogg, WMA with Microsoft code,
autoscan, MyFi, utilities) and the prebuilt outputs of Neuros's own build
are not included either. `prepare.py` unpacks the libraries from
`firmware.zip` if you download it; `MP3=ti`, `WMA=ti`, `MPR=ti`,
`AUTOSCAN=closed` and `MYFI=closed` link them, and `RTS=ti`, `FLT=ti` and
`OS=ti` link TI's run-time library and DSP/BIOS kernel. Images built that
way contain those parts under their owners' terms.
