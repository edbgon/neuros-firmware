# Third-party parts

This repository contains none of the files below; they come from the
downloads listed in README.md. A built `woid.hex` contains them in compiled
form.

- **Neuros Audio**: the firmware source (Neuros licence, see LICENSE.md) and
  prebuilt libraries that ship with it without source: MP3, Ogg, WMA,
  MyFi/NeuroCast, autoscan and utility libraries. (The prebuilt USB
  library is no longer linked; see below.)
- **Texas Instruments**: DSP/BIOS 5.31 kernel, the C54x run-time library
  and the chip support library, linked into the image; the C54x compiler
  and DSP/BIOS tools used to build it. TI's own licence terms apply.
- **SanDisk**: NAND error correction code (`NAND/eccutil.c` in the Neuros
  source). Its notice forbids redistributing it as source or linkable
  object, so this repository does not include or patch it.
- **Microsoft**: the WMA decoder library in the Neuros source.
- **Xiph.Org Foundation**: the Ogg Vorbis decoder in Neuros's `ogg.lib` is
  based on Tremor:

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

  The new Ogg page parser in this repository (`DECODER/vorbis/OGGV_stream.c`)
  is new code that uses Tremor's type definitions.

The FLAC decoder (`DECODER/flac/`) is new code written for this firmware
from the published FLAC format specification; no code from libFLAC or
other FLAC decoders is used. It is under the same licence as the rest of
the changes.

The USB driver (`USB/USB_d12drv.c`) is new code written for this firmware
from the Philips PDIUSBD12 data sheet; it replaces the prebuilt USB library
and is under the same licence as the rest of the changes.
