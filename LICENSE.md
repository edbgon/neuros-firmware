# Licence

The firmware in this repository (`open_src_fw/`, with the bobris changes)
is the Neuros Digital Audio Computer Firmware, modified. It and the bobris
build scripts and tools (`build.py`, `prepare.py`, `port/`, `tools/` except
`tools/binutils-tic54x.patch`) are distributed under the Neuros licence
(the original text is in `Firmware License.html`):

    Copyright (c) 2004 Neuros Audio, LLC. All rights reserved.
    Copyright (c) 2026 bobris

    Redistribution and use in source and binary forms, with or without
    modification, are permitted provided that the following conditions are
    met:

    - Redistributions of source code must retain the above copyright
      notice, this list of conditions and the following disclaimer.
    - Redistributions in binary form must reproduce the above copyright
      notice, this list of conditions and the following disclaimer in the
      documentation and/or other materials provided with the distribution.
    - Redistributions in any form must be accompanied by information on how
      to obtain complete source code for the NDACF and any accompanying
      software that uses the NDACF. The source code must either be included
      in the distribution or be available for no more than the cost of
      distribution plus a nominal fee, and must be freely redistributable
      under reasonable conditions. For an executable file, complete source
      code means the source code for all modules it contains. It does not
      include source code for modules or files that typically accompany the
      major components of the operating system on which the executable file
      runs.

    THIS SOFTWARE IS PROVIDED BY NEUROS AUDIO ``AS IS'' AND ANY EXPRESS OR
    IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
    WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE, OR
    NON-INFRINGEMENT, ARE DISCLAIMED. IN NO EVENT SHALL NEUROS AUDIO BE
    LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
    CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
    SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
    INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
    CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
    ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
    THE POSSIBILITY OF SUCH DAMAGE.

Source: this repository. The unmodified Neuros 2.23 release is
`firmware.zip` (see README.md, Downloads).

Third-party parts (the Tremor-based Ogg decoder, the Neuros build tools in
`buildtools_src/`) are listed in NOTICE.md.

`tools/binutils-tic54x.patch` is a change to GNU binutils and, like
binutils, is under the GNU General Public License version 3 or later.
