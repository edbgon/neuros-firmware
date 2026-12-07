#!/usr/bin/env python3
"""Build the Neuros (1st gen) firmware on Linux.

TI's C54x compiler and assembler (from CCS 3.3) run under Wine with a
private prefix; linking and hex conversion use our own tools/lnk54.py and
tools/hex54.py (LINK=ti / HEX=ti for TI's). DSP/BIOS 5.31.09 (the last with
C54x support) is needed only for OS=ti (its tconf, headers and kernel). The community
post-processing tools (emuflash, hexmerger, image, bootversion) are built
natively from buildtools_src. Set-up: ./prepare.py (see README.md).

The source tree is never modified: each build copies open_src_fw to work/.

    ./build.py            # full build -> out/woid.hex
    ./build.py compile    # stop after compiling
    ./build.py check      # re-run the image checks on out/woid.hex
    OPEN=strict ./build.py  # fail while closed code is still linked
"""
import concurrent.futures as cf
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(ROOT, "open_src_fw")
WORK = os.path.join(ROOT, "work")
OUT = os.path.join(ROOT, "out")
TI = os.path.join(ROOT, "ti")
CGT = os.path.join(TI, "c5400", "cgtools")
BIOS = os.path.join(TI, "bios_5_31_09", "packages", "ti")
CSL = os.path.join(TI, "c5400", "csl")
TOOLS = os.path.join(ROOT, "tools")
PORT = os.path.join(ROOT, "port")
XDC = os.path.join(TI, "bios_5_31_09", "xdctools")
PROJ_REL = os.path.join("ccs_projects", "Main_APP", "Neuros200")

# Compiler flags of the 2005 community build (Neuros200.mak).
CFLAGS = ["-q", "-u_DEBUG", "-mf", "-aw", "-v548"]
# bobris: the optimiser is enabled per source folder. Drivers, interrupt,
# audio and LCD code keep the 2004 settings (they rely on its timing or
# touch hardware/interrupt state); override with OPT_DIRS="all" or a list,
# and OPT="" to turn it off.
OPT = os.environ.get("OPT", "-o2").split()
OPT_DIRS = os.environ.get("OPT_DIRS", "UI MENU FONT ICON DB NDB FAT TAG DCACHE FLAC RTS").split()
# Single files outside OPT_DIRS that also get the optimiser: the LCD
# frame-buffer code. LCD_refresh, LCD_power and LCD_contrast drive the display
# controller (port100d) and LCD_main touches interrupts; they keep the 2004
# settings.
OPT_FILES = os.environ.get("OPT_FILES", " ".join([
    "LCD__charWidth", "LCD_controls", "LCD__copyBmp", "LCD__copyChar", "LCD_drawRect",
    "LCD_globals", "LCD_invRect", "LCD__loadData", "LCD_loadGraph", "LCD__paintRect",
    "LCD_printFld", "LCD_rdRect", "LCD_scroll", "LCD__wrRect", "LCD_wrRect",
    # bobris: FLAC decoder plug-in (pure computation, no hardware access)
    "DECODER__flac",
    # bobris: USB driver (packet loops; port accesses are ioport = volatile)
    "USB_d12drv",
    # bobris: sample-rate converter (per-sample control loop)
    "AUDIO_src",
    # bobris: our Vorbis decoder (step 3; not the Neuros glue OGGV_neuros)
    "OGGV_bitwise", "OGGV_codebook", "OGGV_dsp", "OGGV_floor0", "OGGV_floor1",
    "OGGV_info", "OGGV_mapping0", "OGGV_mdct", "OGGV_misc", "OGGV_res012",
    # bobris: our MP3 decoder (step 4)
    "MP3_dec", "MP3_tables", "MP3_glue"])).split()

# bobris: own C run-time (source/RTS, OPEN_SOURCE_ROADMAP.md step 1.3).
# The default since 2026-12-01 (matches TI's helpers on the player, TEST=rtscmp;
# FLAC, WMA, USB tested). RTS=ti links TI's rts500EXT.lib members instead.
RTS_OWN = os.environ.get("RTS", "own") != "ti"


# bobris: our MP3 decoder (source/DECODER/mp3dec, OPEN_SOURCE_ROADMAP.md
# step 4) in place of TI's mp3_far.lib. The default since 2026-12-02 (tried on
# the player); MP3=ti links TI's instead.
MP3_OWN = os.environ.get("MP3", "own") != "ti"
if MP3_OWN:
    CFLAGS = CFLAGS + ["-dMP3_OWN"]
    # MP3_C=1: its loops in C instead of assembly (slow; to find a fault)
    if os.environ.get("MP3_C"):
        CFLAGS = CFLAGS + ["-dMP3_C_HUFF", "-dMP3_C_XFORM", "-dMP3_C_SYNTH"]


# bobris: our WMA decoder (source/DECODER/wmadec, OPEN_SOURCE_ROADMAP.md
# step 8) in place of TI's wma_tni library. The default since 2026-12-07
# (worked on the player 2026-12-07); WMA=ti links the library instead.
WMA_OWN = os.environ.get("WMA", "own") != "ti"
if WMA_OWN:
    CFLAGS = CFLAGS + ["-dWMA_OWN"]
    OPT_FILES = OPT_FILES + ["WMA_dec", "WMA_tables", "WMA_own", "WMA_omdct", "WMA_otab"]


# bobris: our FM channel search (source/AUTOSCAN, OPEN_SOURCE_ROADMAP.md
# step 5) in place of autoscan.lib. The default since 2026-12-02; AUTOSCAN=closed links
# the library instead.
AUTOSCAN_OWN = os.environ.get("AUTOSCAN", "own") != "closed"
if AUTOSCAN_OWN:
    CFLAGS = CFLAGS + ["-dAUTOSCAN_OWN"]

# bobris: our MyFi transmitter code (source/FMXMIT, step 5) in place of
# myfi.lib. The default since 2026-12-02; MYFI=closed links the library instead.
MYFI_OWN = os.environ.get("MYFI", "own") != "closed"

# bobris: FLAC recording (source/ENCODER/flacenc, step 6A), three more record
# qualities beside MP3 and WAV. The default since 2026-12-02, not yet run on the
# player; REC=wav leaves it out.
REC_FLAC = os.environ.get("REC", "flac") != "wav"
if REC_FLAC:
    CFLAGS = CFLAGS + ["-dREC_FLAC", "-adREC_FLAC"]
    OPT_FILES = OPT_FILES + ["FLAC_enc", "ENCODER__flac"]

# bobris: our MP3 encoder (source/ENCODER/mp3enc, OPEN_SOURCE_ROADMAP.md step
# 6B) in place of TI's mpr_far.lib for MP3 recording. The default since
# 2026-12-07 (recording and load checked on the player); MPR=ti links the
# library instead.
MPR_OWN = os.environ.get("MPR", "own") != "ti"
if MPR_OWN:
    CFLAGS = CFLAGS + ["-dMPR_OWN"]
    OPT_FILES = OPT_FILES + ["MP3E_enc", "MP3E_tables", "MP3E_glue"]


# bobris: our float helpers, pow and sqrt (source/RTS/RTS_float.c, RTS_fltcall.asm)
# in place of the float members of TI's rts500EXT.lib. The default since
# 2026-12-07; FLT=ti (with OS=ti) links TI's members instead.
FLT_OWN = os.environ.get("FLT", "own") != "ti"

# bobris: our kernel (source/OS) in place of DSP/BIOS. The default since
# 2026-12-07; OS=ti links DSP/BIOS instead. Needs FLT=own (no rts500EXT.lib
# is linked).
OS_OWN = os.environ.get("OS", "own") != "ti"
# bobris: HEX=own (default): tools/hex54.py makes the hex files; HEX=ti: TI's
# hex500; HEX=check: both, and stop if they differ
# bobris: the prebuilt Neuros libraries are not part of the source tree;
# prepare.py unpacks them from firmware.zip if it is downloaded. Only the
# switches below link them; the default build doesn't.
CLOSED_SWITCHES = [n for n, own in (("MP3=ti", MP3_OWN), ("WMA=ti", WMA_OWN), ("MPR=ti", MPR_OWN),
                                     ("AUTOSCAN=closed", AUTOSCAN_OWN), ("MYFI=closed", MYFI_OWN)) if not own]
if CLOSED_SWITCHES and not os.path.exists(os.path.join(SRC, "ccs_projects", "Main_APP", "Neuros200", "LIBs", "mp3_far.lib")):
    sys.exit(f"{' '.join(CLOSED_SWITCHES)} needs Neuros's prebuilt libraries: put firmware.zip "
             "in downloads/ and run ./prepare.py again (see README.md)")
HEX = os.environ.get("HEX", "own")
assert HEX in ("own", "ti", "check"), "HEX=own|ti|check"
# bobris: ASM=gnu (default since 2026-12-07): GNU as (tools/gas54.py;
# binutils built by tools/build-binutils.sh with tools/binutils-tic54x.patch)
# for the .asm files and for the compiler's output (cl500 -n); ASM=ti: asm500.
# Without ./binutils the build falls back to asm500 with a note.
ASM = os.environ.get("ASM", "gnu")
assert ASM in ("ti", "gnu"), "ASM=ti|gnu"
if ASM == "gnu" and not os.path.exists(os.path.join(ROOT, "binutils", "bin", "tic54x-coff-as")):
    print("note: binutils/ not built (tools/build-binutils.sh), so asm500 assembles (ASM=ti)")
    ASM = "ti"
# bobris: LINK=own (default since 2026-12-07): tools/lnk54.py links in place
# of TI's lnk500; LINK=ti:
# lnk500; LINK=check: both, and stop if the linked files differ (sections
# compared with tools/lnkcmp54.py)
LINK = os.environ.get("LINK", "own")
assert LINK in ("own", "ti", "check"), "LINK=own|ti|check"
if (not OS_OWN or not WMA_OWN) and LINK != "ti":
    # OS=ti: DSP/BIOS and TI's run-time library use expression relocations
    # (0x4010...), which lnk54.py does not do. WMA=ti: in TI's WMA library
    # lnk500 orders two equal-size sections in a way lnk54.py doesn't (yet)
    print("note: OS=ti or WMA=ti links with lnk500 (LINK=ti)")
    LINK = "ti"
if OS_OWN:
    FLT_OWN = True
    CFLAGS = CFLAGS + ["-dOS_OWN", "-adOS_OWN"]
    OPT_FILES = OPT_FILES + ["OS_kernel"]


def fm_sources(proj):
    r = []
    if OS_OWN:
        d = resolve_ci(proj, "../../../source/OS")
        r += [os.path.join(d, f) for f in ("OS_kernel.c", "OS_asm.asm")]
    if FLT_OWN:
        d = resolve_ci(proj, "../../../source/RTS")
        r += [os.path.join(d, f) for f in ("RTS_float.c", "RTS_fltcall.asm")]
    if REC_FLAC:
        d = resolve_ci(proj, "../../../source/ENCODER/flacenc")
        r += [os.path.join(d, f) for f in ("FLAC_enc.c", "FLAC_loops.asm", "ENCODER__flac.c")]
    if MPR_OWN:
        d = resolve_ci(proj, "../../../source/ENCODER/mp3enc")
        r += [os.path.join(d, f) for f in ("MP3E_enc.c", "MP3E_tables.c", "MP3E_glue.c", "MP3E_dsp.asm")]
    if MYFI_OWN:
        d = resolve_ci(proj, "../../../source/FMXMIT")
        r += [os.path.join(d, f) for f in ("MYFI_own.c", "MYFI_dsp.asm")]
    if AUTOSCAN_OWN:
        d = resolve_ci(proj, "../../../source/AUTOSCAN")
        r += [os.path.join(d, f) for f in ("AUTOSCAN_own.c", "AUTOSCAN_loop.asm")]
    return r


def mp3_sources(proj):
    if not MP3_OWN:
        return []
    d = resolve_ci(proj, "../../../source/DECODER/mp3dec")
    return [os.path.join(d, f) for f in sorted(os.listdir(d)) if f.lower().endswith((".c", ".asm"))]


def wma_sources(proj):
    if not WMA_OWN:
        return []
    d = resolve_ci(proj, "../../../source/DECODER/wmadec")
    return [os.path.join(d, f) for f in sorted(os.listdir(d)) if f.lower().endswith((".c", ".asm"))]


def use_source(rel):
    if WMA_OWN and re.search(r"[\\/]WMA_glue\.c$", rel, re.I):
        return False		# the closed library's glue
    return RTS_OWN or not re.search(r"[\\/]RTS[\\/]", rel, re.I)


def wma_transform(work):
    """WMA=own: the Vorbis decoder's transform (OGGV_mdct*) a second time,
    renamed, for the WMA decoder (the two decoders' code and tables are
    loaded in turn, never together)."""
    v = resolve_ci(work, "source/DECODER/vorbis")
    w = resolve_ci(work, "source/DECODER/wmadec")

    def ren(t):
        t = re.sub(r"\b(_?)(mdct_\w+|ogg_lap[AB]|sincos_lookup[01])\b", r"\1w\2", t)
        t = t.replace('".ogg_code"', '".wma_code"').replace('".ogg_tables"', '".wma_tables"')
        t = t.replace('"OGGV_mdct.h"', '"WMA_omdct.h"').replace('"OGGV_tables.h"', '"WMA_otab.h"')
        return t.replace('#include "OGGV_', '#include "../vorbis/OGGV_')

    for src, dst in [("OGGV_mdct.c", "WMA_omdct.c"), ("OGGV_mdct.h", "WMA_omdct.h"),
                     ("OGGV_mdcta.asm", "WMA_omdcta.asm"), ("OGGV_mdctb.asm", "WMA_omdctb.asm"),
                     ("OGGV_tables.h", "WMA_otab.h")]:
        text = open(os.path.join(v, src), encoding="latin-1").read()
        open(os.path.join(w, dst), "w", encoding="latin-1").write(ren(text))
    text = open(os.path.join(v, "OGGV_tables.c"), encoding="latin-1").read()
    tabs = [re.search(r"const ogg_uint16_t %s\[\d+\] = \{.*?\};" % n, text, re.S).group(0)
            for n in ("sincos_lookup0", "sincos_lookup1")]
    open(os.path.join(w, "WMA_otab.c"), "w", encoding="latin-1").write(
        "/* WMA_otab.c - made by build.py from OGGV_tables.c (WMA=own) */\n"
        '#include "../vorbis/OGGV_os_types.h"\n'
        '#pragma DATA_SECTION(wsincos_lookup0, ".wma_tables")\n'
        '#pragma DATA_SECTION(wsincos_lookup1, ".wma_tables")\n' + ren("\n".join(tabs)) + "\n")


# bobris: test builds, never to be released. They add source/TEST/<PREFIX>_*:
#   TEST=rts  run-time library self-test at start-up (our run-time); result
#             in USB string 4.
#   TEST=eq   equaliser impulse responses over USB strings 200+ (read
#             with source/TEST/eq_read.py).
#   TEST=src  sample-rate converter output and timing over USB strings
#             210-220 (source/TEST/src_read.py).
#   TEST=flacdiag  FLAC lights: HiSi LED on while the decoder waits for
#             input, keypad light toggles per decoded frame.
#   TEST=oggcpu  Ogg decoder load in the time display while playing:
#             minutes = percent of real time, seconds = window/overlap part.
#   TEST=mp3cpu  MP3 decoder load in the time display while playing:
#             seconds = percent of real time (TI's decoder with MP3=ti, or
#             ours).
#   TEST=mprcpu  MP3 encoder load in the time display while recording MP3:
#             seconds = percent of real time (TI's encoder, or ours with
#             MPR=own).
#   TEST=oggshadow  the Ogg residue loop in assembly checked against the C
#             on every call while playing: HiSi LED on = a difference.
#   (MP3=ti links TI's MP3 decoder in place of ours, see MP3_OWN.)
#   TEST=rtscmp  our run-time helpers side by side with TI's (TI's linked,
#             ours assembled again with the names prefixed Q) over USB
#             strings 230-241 (source/TEST/rtscmp_read.py).
TEST = os.environ.get("TEST", "")
if TEST == "rts":
    if not RTS_OWN:
        raise SystemExit("TEST=rts tests our run-time: build without RTS=ti")
    CFLAGS = CFLAGS + ["-dRTS_SELFTEST"]
elif TEST == "eq":
    CFLAGS = CFLAGS + ["-dEQ_SELFTEST"]
elif TEST == "src":
    CFLAGS = CFLAGS + ["-dSRC_SELFTEST"]
elif TEST == "flacdiag":
    CFLAGS = CFLAGS + ["-dFLAC_DIAG=1"]
elif TEST == "oggcpu":
    CFLAGS = CFLAGS + ["-dOGG_CPUMETER"]
elif TEST == "mp3cpu":
    CFLAGS = CFLAGS + ["-dMP3_CPUMETER"]
elif TEST == "mprcpu":
    CFLAGS = CFLAGS + ["-dMPR_CPUMETER"]
elif TEST == "oggshadow":
    CFLAGS = CFLAGS + ["-dOGG_SHADOW"]
elif TEST == "rtscmp":
    if RTS_OWN:
        raise SystemExit("TEST=rtscmp compares with TI's helpers: build with RTS=ti")
    CFLAGS = CFLAGS + ["-dRTSCMP_SELFTEST"]
elif TEST:
    raise SystemExit(f"unknown TEST={TEST}")


def test_sources(proj):
    if not TEST:
        return []
    d = resolve_ci(proj, "../../../source/TEST")
    return [os.path.join(d, f) for f in sorted(os.listdir(d))
            if f.lower().endswith((".c", ".asm")) and f.upper().startswith(TEST.upper() + "_")]


ENV = dict(os.environ, WINEPREFIX=os.path.join(ROOT, "wineprefix"), WINEDEBUG="-all")
# TI tools find headers/libraries through these, like CCS set them up.
INC_C = [
    os.path.join(BIOS, "bios", "include"),
    os.path.join(BIOS, "rtdx", "include", "c5400"),
    os.path.join(BIOS, "xdais", "include"),
    os.path.join(CSL, "include"),
    os.path.join(CGT, "include"),
]
LIB_DIRS = [
    os.path.join(BIOS, "bios", "lib"),
    os.path.join(BIOS, "rtdx", "lib", "c5400"),
    os.path.join(CSL, "lib"),
    os.path.join(CGT, "lib"),
]
ENV["C54X_C_DIR"] = ";".join(INC_C + LIB_DIRS)
ENV["C54X_A_DIR"] = ";".join(INC_C + LIB_DIRS)
# bobris: HDR=own (default): our C library headers (source/INCLUDE) in place
# of TI's cgtools/include; HDR=ti: TI's. Only with OS=own (DSP/BIOS's own
# headers include TI's).
HDR = os.environ.get("HDR", "own")
assert HDR in ("own", "ti"), "HDR=own|ti"
if OS_OWN:
    hdr = os.path.join(WORK, "source", "INCLUDE") if HDR == "own" else os.path.join(CGT, "include")
    ENV["C54X_C_DIR"] = ENV["C54X_A_DIR"] = ";".join([os.path.join(WORK, "source", "OS"), hdr])
ENV.pop("DISPLAY", None)
ENV.pop("WAYLAND_DISPLAY", None)


def ti(tool, *args, cwd):
    """Run a TI tool under Wine; returns (rc, output)."""
    exe = os.path.join(CGT, "bin", tool)
    p = subprocess.run(["wine", exe, *args], cwd=cwd, env=ENV, capture_output=True, text=True, errors="replace")
    out = re.sub(r"\(lsfg-vk\).*\n?", "", p.stdout + p.stderr)
    return p.returncode, out


def resolve_ci(base, rel):
    """Resolve a Windows-style relative path case-insensitively."""
    cur = base
    for part in re.split(r"[\\/]+", rel):
        if part in ("", "."):
            continue
        if part == "..":
            cur = os.path.dirname(cur)
            continue
        names = os.listdir(cur)
        match = next((n for n in names if n.lower() == part.lower()), None)
        if match is None:
            raise FileNotFoundError(os.path.join(cur, part))
        cur = os.path.join(cur, match)
    return cur


def project_sources(proj):
    text = open(os.path.join(proj, "Neuros200.pjt"), errors="replace").read()
    return [m.group(1) for m in re.finditer(r'^Source="([^"]+)"', text, re.M)]


def port_fixes(work):
    """Changes needed for DSP/BIOS 5.31 (applied to the work copy only).

    BIOS 5.x uses SWI_data internally (kernel state), clashing with the
    firmware's own SWI object of that name: rename it to SWI_codecData.
    """
    n = 0
    if TEST == "rtscmp":
        # our helpers a second time, renamed, next to TI's
        text = open(resolve_ci(work, "source/RTS/RTS_helpers.asm"), encoding="latin-1").read()
        text = re.sub(r"\b([IL]\$\$)", r"Q\1", text)
        text = re.sub(r"\b(_?_setjmp|_longjmp)\b", r"Q\1", text)
        text = text.replace('\t.text', '\t.sect\t".sram3_resident"')  # no room on chip
        open(os.path.join(resolve_ci(work, "source/TEST"), "RTSCMP_own.asm"), "w",
             encoding="latin-1").write(text)
    for rel in ["source/CODEC/codec.h", "source/CODEC/CODEC_pcm.c", "source/CODEC/CODEC_main.c",
                "source/CODEC/CODEC_isr.asm"]:
        p = resolve_ci(work, rel)
        text = open(p, encoding="latin-1").read()
        new = re.sub(r"\b(_?)SWI_data\b", r"\1SWI_codecData", text)
        n += text != new
        open(p, "w", encoding="latin-1").write(new)
    # The 2008 linker no longer takes "> MEM PAGE 0 (NOLOAD)"; it wants
    # "> MEM PAGE 0, type = NOLOAD".
    p = resolve_ci(work, PROJ_REL + "/Private_Source/Neuros200.cmd")
    text = open(p, encoding="latin-1").read()
    new = re.sub(r"[ \t]*\(NOLOAD\)", ", type = NOLOAD", text)
    if TEST == "src":
        # the converter test runs in USB mode: its buffers go with the USB data
        new = new.replace("USB_d12drv.obj (.bss)", "USB_d12drv.obj (.bss)\n\t\t\tSRC_test.obj (.bss)", 1)
    if AUTOSCAN_OWN:
        a = ".\\LIBS\\autoscan.lib (.autoscan_global)"
        assert new.count(a) == 1
        new = new.replace(a, "AUTOSCAN_own.obj (.autoscan_global)")
    if MYFI_OWN:
        for sec, mine in [(".bss", "MYFI_own.obj (.bss)"),
                          (".myfi_iprog_code", "MYFI_dsp.obj (.myfi_iprog_code)"),
                          (".decoder_code", "MYFI_own.obj (.decoder_code)\n\t\t\t\t\tMYFI_dsp.obj (.decoder_code)")]:
            a = ".\\LIBS\\myfi.lib (%s)" % sec
            assert new.count(a) == 1, (a, new.count(a))
            new = new.replace(a, mine)
    if MP3_OWN:
        # our MP3 decoder's data, code, tables and initialised data go where
        # mp3_far.lib's went
        for anchor, add in [
                ("DECODER__mp3media.obj (.bss)", ["* (.mp3_state)", "MP3_dec.obj (.bss)", "MP3_glue.obj (.bss)"]),
                ("* (.mp3_code)", ["MP3_dec.obj (.text)", "MP3_glue.obj (.text)"]),
                ("DECODER__mp3first.obj (.const)", ["* (.mp3_tables)", "MP3_dec.obj (.const)",
                                                    "MP3_tables.obj (.const)", "MP3_glue.obj (.const)"]),
                ("DECODER__mp3.obj (.cinit)", ["MP3_glue.obj (.cinit)", "MP3_dec.obj (.cinit)"])]:
            assert new.count(anchor) == 1, anchor
            new = new.replace(anchor, anchor + "".join("\n\t\t\t" + a for a in add))
    if MPR_OWN:
        # our MP3 encoder's state, code and tables go where mpr_far.lib's went;
        # the tables load from PFLASH6 (PFLASH3, with the fonts, is too full;
        # PFLASH6 had the library's initialised data, we have none)
        for anchor, add in [
                ("* (.mpr_global)", ["* (.mp3e_state)", "MP3E_enc.obj (.bss)", "MP3E_glue.obj (.bss)", "MP3E_dsp.obj (.bss)"]),
                ("* (.mpr_code)", ["* (.mp3e_code)", "MP3E_enc.obj (.text)", "MP3E_glue.obj (.text)"]),
                (".\\LIBs\\mpr_far.lib (.const)", ["* (.mp3e_tables)", "MP3E_enc.obj (.const)", "MP3E_enc.obj (.switch)",
                                                 "MP3E_tables.obj (.const)", "MP3E_glue.obj (.const)"]),
                (".\\LIBs\\mpr_far.lib\t(.cinit)", ["MP3E_enc.obj (.cinit)", "MP3E_glue.obj (.cinit)"])]:
            assert new.count(anchor) == 1, anchor
            new = new.replace(anchor, anchor + "".join("\n\t\t\t" + a for a in add))
        pat = r"load = PFLASH3 PAGE 0((?: \(NOLOAD\)|, type = NOLOAD)?, LOAD_START\(_MPR_CONST_LOAD\))"
        k = len(re.findall(pat, new))
        assert k == 2, k
        new = re.sub(pat, r"load = PFLASH6 PAGE 0\1", new)
    if WMA_OWN:
        wma_transform(work)
        new = new.replace("WMA_glue.obj", "WMA_own.obj")	# the glue's places
        # the far tables go into the image as they are (as the fonts)
        q = resolve_ci(work, PROJ_REL + "/build/neuros_noload.cmd")
        t = open(q, encoding="latin-1", newline="").read()
        k = t.count("\t.font_sect\r\n")
        assert k == 1, k
        open(q, "w", encoding="latin-1", newline="").write(t.replace("\t.font_sect\r\n", "\t.font_sect\r\n\t.wma_far\r\n"))
        # the library's table aliases would pull a library member in
        new, k = re.subn(r"^_optiTable(Mono|Diff)\s*=.*\n", "", new, flags=re.M)
        assert k == 2, k
        # our WMA decoder's state, input, code, tables and initialised data go
        # where the library's went; its far tables to FLASH32K_0 (unused)
        for anchor, add in [
                ("* (.wma_data)", ["* (.wma_state)", "WMA_dec.obj (.bss)", "WMA_omdct.obj (.bss)"]),
                ("* (.wma_code)", ["WMA_dec.obj (.text)", "WMA_omdct.obj (.text)",
                                   "WMA_tables.obj (.text)", "WMA_otab.obj (.text)"]),
                ("DECODER__wma.obj (.const)", ["* (.wma_tables)", "WMA_dec.obj (.const)", "WMA_dec.obj (.switch)",
                                               "WMA_tables.obj (.const)", "WMA_own.obj (.switch)",
                                               "WMA_omdct.obj (.const)", "WMA_otab.obj (.const)"]),
                ("DECODER__wma.obj (.cinit)", ["WMA_dec.obj (.cinit)"])]:
            assert new.count(anchor) == 1, anchor
            new = new.replace(anchor, anchor + "".join("\n\t\t\t" + a for a in add))
        a = "HuffDecSampleSection"
        assert new.count(a) == 1, a
        new = new.replace(a, a + "\n\t\t.wma_idata")
        fonts = re.findall(r"^[ \t]*\.font_sect:.*PAGE 0(.*)$", new, re.M)
        assert len(fonts) == 2, fonts
        new = re.sub(r"^([ \t]*\.font_sect:.*PAGE 0(.*))$", lambda m: m.group(1) + "\n\t.wma_far:\t\t\t{} > FLASH32K_0 PAGE 0" + m.group(2), new, flags=re.M)
    n += text != new
    open(p, "w", encoding="latin-1").write(new)
    return n


def regenerate_config(proj):
    """Generate the DSP/BIOS config with BIOS 5.31's tconf from port/neuros200.tcf
    (converted from the original 4.80 neuros200.cdb with TI's cdb2tcf)."""
    auto = os.path.join(proj, "CCS_Auto_Source")
    for f in os.listdir(auto):
        if f.lower().startswith("neuros200"):
            os.remove(os.path.join(auto, f))
    if OS_OWN:
        os_dir = resolve_ci(proj, "../../../source/OS")
        shutil.copy(os.path.join(os_dir, "neuros200cfg.cmd"), auto)
        for f, text in [("neuros200cfg.h", "#include <os.h>\n"), ("neuros200cfg_c.c", "#include <os.h>\n"),
                        ("neuros200cfg.s54", "\t.mmregs\n\t.end\n")]:
            open(os.path.join(auto, f), "w").write(text)
        return sorted(f for f in os.listdir(auto) if f.startswith("neuros200"))
    shutil.copy(os.path.join(PORT, "neuros200.tcf"), auto)
    p = subprocess.run([os.path.join(XDC, "tconf"), "-Dconfig.importPath=" + os.path.join(TI, "bios_5_31_09", "packages"),
                        "neuros200.tcf"], cwd=auto, capture_output=True, text=True)
    if p.returncode != 0:
        print(p.stdout + p.stderr)
        raise SystemExit("tconf failed")
    return sorted(f for f in os.listdir(auto) if f.startswith("neuros200"))


def failed_output(rc, out):
    low = out.lower()
    return rc != 0 or ">> compilation failure" in low or re.search(r"\berror:|\berror!|\bfatal error", low)


def compile_all(proj):
    objdir = os.path.join(proj, "obj")
    os.makedirs(objdir, exist_ok=True)
    # Port additions (port/*.c) are compiled into the project's obj/ too.
    jobs = [os.path.join(PORT, f) for f in sorted(os.listdir(PORT)) if f.endswith(".c") and not OS_OWN]
    for rel in project_sources(proj):
        if not use_source(rel):
            continue
        ext = rel.rsplit(".", 1)[-1].lower()
        if ext in ("c", "asm", "s54"):
            jobs.append(resolve_ci(proj, rel))
    jobs += test_sources(proj)
    jobs += mp3_sources(proj)
    jobs += wma_sources(proj)
    jobs += fm_sources(proj)

    def flags_for(path):
        folder = os.path.basename(os.path.dirname(path)).upper()
        if OPT and ("ALL" in [d.upper() for d in OPT_DIRS] or folder in [d.upper() for d in OPT_DIRS]):
            return CFLAGS + OPT
        base = os.path.splitext(os.path.basename(path))[0].upper()
        if OPT and base in [f.upper() for f in OPT_FILES]:
            return CFLAGS + OPT
        return CFLAGS

    def gas(path, src, cwd):
        obj = os.path.join(objdir, os.path.splitext(os.path.basename(path))[0] + ".obj")
        args = ["-d" + f[3:] for f in flags_for(path) if f.startswith("-ad")]
        args += ["-I" + d for d in ENV["C54X_A_DIR"].split(";")]
        p = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "gas54.py"), *args, "-o", obj, src],
                           cwd=cwd, capture_output=True, text=True)
        return p.returncode, p.stdout + p.stderr

    def cl(*args, cwd):
        rc, out = ti("cl500.exe", *args, cwd=cwd)
        if failed_output(rc, out) and "error" not in out.lower():
            # Wine now and then crashes a compiler run; try that file again.
            rc, out = ti("cl500.exe", *args, cwd=cwd)
        return rc, out

    def one(path):
        if ASM == "gnu" and path.lower().endswith((".asm", ".s54")):
            rc, out = gas(path, os.path.basename(path), os.path.dirname(path))
            return path, rc, out
        if ASM == "gnu":
            # TI's compiler only (-n: stop at the .asm), then GNU as
            asmdir = os.path.join(objdir, "asm")
            os.makedirs(asmdir, exist_ok=True)
            rc, out = cl(*flags_for(path), "-n", "-fs" + asmdir, os.path.basename(path),
                         cwd=os.path.dirname(path))
            if failed_output(rc, out):
                return path, rc, out
            src = os.path.join(asmdir, os.path.splitext(os.path.basename(path))[0] + ".asm")
            rc2, out2 = gas(path, src, os.path.dirname(path))
            return path, rc2, out + out2
        rc, out = cl(*flags_for(path), "-fr" + objdir, os.path.basename(path), cwd=os.path.dirname(path))
        return path, rc, out

    failed = []
    warnings = 0
    with cf.ThreadPoolExecutor(os.cpu_count() or 4) as ex:
        for n, (path, rc, out) in enumerate(ex.map(one, jobs), 1):
            rel = os.path.relpath(path, ROOT)
            warnings += out.lower().count("warning")
            if failed_output(rc, out):
                failed.append((rel, out.strip()))
            if n % 50 == 0 or n == len(jobs):
                print(f"  compiled {n}/{len(jobs)}", flush=True)
    return jobs, failed, warnings


def make_tools():
    """Build the community post-processing tools natively (once)."""
    src = os.path.join(ROOT, "buildtools_src")
    compat = os.path.join(TOOLS, "compat")
    os.makedirs(compat, exist_ok=True)
    for t in ("bootversion", "emuflash", "hexmerger"):
        if not os.path.exists(os.path.join(TOOLS, t)):
            subprocess.run(["gcc", "-std=gnu89", "-O2", "-w", "-o", os.path.join(TOOLS, t),
                            os.path.join(src, t, "main.c")], check=True)
    if not os.path.exists(os.path.join(TOOLS, "image")):
        img = os.path.join(src, "image")
        # Windows-only headers: empty stand-ins, lower/mixed-case aliases,
        # and MSVC's _strdate/_strtime.
        for h in ("dos.h", "io.h", "conio.h"):
            open(os.path.join(compat, h), "w").close()
        for h in os.listdir(img):
            if h.lower().endswith(".h"):
                for alias in {h.lower(), "calcChecksum.h"} if h.lower() == "calcchecksum.h" else {h.lower()}:
                    dst = os.path.join(compat, alias)
                    if not os.path.lexists(dst):
                        os.symlink(os.path.join(img, h), dst)
        with open(os.path.join(compat, "winshim.h"), "w") as f:
            f.write("#include <time.h>\n"
                    "static inline char *_strdate(char *b) { time_t t = time(0); strftime(b, 9, \"%m/%d/%y\", localtime(&t)); return b; }\n"
                    "static inline char *_strtime(char *b) { time_t t = time(0); strftime(b, 9, \"%H:%M:%S\", localtime(&t)); return b; }\n")
        cpps = [os.path.join(img, f) for f in os.listdir(img) if f.endswith(".cpp")]
        subprocess.run(["g++", "-O2", "-w", "-I" + compat, "-include", os.path.join(compat, "winshim.h"),
                        "-o", os.path.join(TOOLS, "image"), *cpps], check=True)


def native(tool, *args, cwd):
    p = subprocess.run([os.path.join(TOOLS, tool), *args], cwd=cwd, capture_output=True, text=True, errors="replace")
    return p.returncode, p.stdout + p.stderr


def check(step, rc, out):
    if rc != 0 or failed_output(0, out):
        print(f"--- {step} failed (rc {rc})\n{out.strip()[-4000:]}")
        raise SystemExit(1)


def link(proj):
    """Link with the project's own Debug.lkf (paths made relative)."""
    lines = open(os.path.join(proj, "Debug.lkf"), errors="replace").read().splitlines()
    head = ['-z -q -c -m"./Debug/Neuros200.map" -o"./Debug/Neuros200.out" -x'] + [f'-i"{d}"' for d in LIB_DIRS]
    port_objs = [f'"obj/{f[:-2]}.obj"' for f in sorted(os.listdir(PORT)) if f.endswith(".c") and not OS_OWN]
    # Project sources that Debug.lkf (from 2004) does not list yet.
    listed = "\n".join(lines).lower()
    for rel in project_sources(proj):
        if not use_source(rel):
            continue
        base, ext = os.path.splitext(re.split(r"[\\/]", rel)[-1])
        if ext.lower() in (".c", ".asm") and f"\\obj\\{base.lower()}.obj" not in listed:
            port_objs.append(f'"obj/{base}.obj"')
    port_objs += [f'"obj/{os.path.splitext(os.path.basename(t))[0]}.obj"' for t in test_sources(proj) + mp3_sources(proj) + wma_sources(proj) + fm_sources(proj)]
    body = port_objs
    for l in lines[1:]:
        l = l.strip()
        if WMA_OWN and "wma_glue.obj" in l.lower():
            continue
        if l:
            l = l.replace("F:\\Projects\\CVSNEUROS\\", "../../../").replace("\\", "/")
            # a prebuilt library that isn't there (see CLOSED_SWITCHES)
            if CLOSED_LIB.search(l.strip('"')) and not os.path.exists(os.path.join(proj, l.strip('"'))):
                continue
            body.append(l)
    open(os.path.join(proj, "build.lkf"), "w").write("\n".join(head + body) + "\n")
    os.makedirs(os.path.join(proj, "Debug"), exist_ok=True)
    out = ""
    if LINK in ("ti", "check"):
        rc, out = ti("cl500.exe", "-@build.lkf", cwd=proj)
        check("link", rc, out)
    if LINK == "check":
        for ext in (".out", ".map"):
            os.replace(os.path.join(proj, "Debug", "Neuros200" + ext), os.path.join(proj, "Debug", "Neuros200" + ext + ".ti"))
    if LINK in ("own", "check"):
        r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "lnk54.py"), "-@build.lkf"],
                           cwd=proj, capture_output=True, text=True)
        check("lnk54", r.returncode, r.stdout + r.stderr)
    if LINK == "check":
        r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "lnkcmp54.py"),
                            "Debug/Neuros200.out.ti", "Debug/Neuros200.out"], cwd=proj, capture_output=True, text=True)
        print("  lnk54: " + ("same as lnk500" if r.returncode == 0 else "DIFFERS from lnk500\n" + r.stdout))
        if r.returncode:
            sys.exit(1)
    return out


def to_unix_cmd(src, dst, repl=()):
    """Copy a tool command file with Windows paths made Unix-style."""
    text = open(src, errors="replace").read().replace("\\", "/")
    for a, b in repl:
        text = text.replace(a, b)
    open(dst, "w").write(text)


def post_process(proj):
    out_dir = os.path.join(proj, "build", "output")
    os.makedirs(out_dir, exist_ok=True)
    cmd = os.path.join("Private_Source", "Neuros200.cmd")
    # Same sequence as the 2005 buildneuros script: toggle, link, hex (noload);
    # toggle back, link, hex (load).
    for variant in ("noload", "load"):
        rc, out = native("emuflash", cmd, cwd=proj)
        check("emuflash", rc, out)
        print(f"[ link + hex ({variant}) ]")
        warn = link(proj)
        n = warn.lower().count("warning")
        if n:
            print(f"  linker: {n} warnings")
        hexcmd = f"build/neuros_{variant}.cmd"
        hexout = os.path.join(out_dir, f"neuros_{variant}.hex")
        if HEX in ("ti", "check"):
            rc, out = ti("hex500.exe", hexcmd, cwd=proj)
            check(f"hex500 {variant}", rc, out)
        if HEX == "check":
            os.replace(hexout, hexout + ".ti")
        if HEX in ("own", "check"):
            r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "hex54.py"), hexcmd],
                               cwd=proj, capture_output=True, text=True)
            check(f"hex54 {variant}", r.returncode, r.stdout + r.stderr)
        if HEX == "check":
            same = open(hexout, "rb").read() == open(hexout + ".ti", "rb").read()
            print(f"  hex54 {variant}: {'same as hex500' if same else 'DIFFERS from hex500'}")
            if not same:
                sys.exit(1)
    print("[ merge, image, bootloader, version ]")
    o = "build/output/"
    check("hexmerger", *native("hexmerger", o + "neuros_load.hex", o + "neuros_noload.hex", o + "neuros200.hex", cwd=proj))
    # The image tool lower-cases file names (harmless on Windows).
    loader_dir = os.path.join(proj, "..", "..", "boot_loader")
    if not os.path.exists(loader_dir):
        os.symlink("Boot_Loader", loader_dir)
    boot = "../../boot_loader/boot100/build/output/boot100.hex"
    to_unix_cmd(os.path.join(proj, "build", "image.cmd"), os.path.join(proj, "build", "image_unix.cmd"),
                [("../../boot_loader/boot100/build/output/boot100.hex", boot)])
    rc, out = native("image", "build/image_unix.cmd", cwd=proj)
    # bobris: a crash (it overflowed MAX_SECTIONS) left a short file behind
    if rc != 0 or not os.path.exists(os.path.join(proj, o + "neuros_flash.hex")):
        check("image", rc or 1, out)
    basic = os.path.relpath(resolve_ci(proj, "../../../source/BASICBOOT/Debug/basicboot.hex"), proj)
    check("hexmerger boot", *native("hexmerger", basic, o + "neuros_flash.hex", o + "neuros_flashall.hex", cwd=proj))
    check("bootversion", *native("bootversion", o + "neuros_flashall.hex", cwd=proj))
    os.makedirs(OUT, exist_ok=True)
    final = os.path.join(OUT, "woid.hex")
    shutil.copy(os.path.join(proj, o + "neuros_flashall.hex"), final)
    shutil.copy(os.path.join(proj, "Debug", "Neuros200.map"), os.path.join(OUT, "Neuros200.map"))
    return final


def hex_words(path):
    """Word-addressed Intel hex (16-bit big-endian data) -> list of words (0xFFFF = blank)."""
    base, chunks = 0, []
    for line in open(path, encoding="latin-1"):
        if not line.startswith(":"):
            continue
        n, a, t = int(line[1:3], 16), int(line[3:7], 16), int(line[7:9], 16)
        d = bytes.fromhex(line[9:9 + 2 * n])
        if t == 0:
            chunks.append((base + a, d))
        elif t == 4:
            base = int(line[9:13], 16) << 16
        elif t == 2:
            base = int(line[9:13], 16) << 4
        elif t == 1:
            break
    words = [0xFFFF] * max(a + len(d) // 2 for a, d in chunks)
    for a, d in chunks:
        words[a:a + len(d) // 2] = [(d[i] << 8) | d[i + 1] for i in range(0, len(d) - 1, 2)]
    return words


APP_BOOT_TABLE = 0xE4CB  # word offset of the application boot table in woid.hex


def boot_sections(words, at=APP_BOOT_TABLE):
    """[(dest, length, image offset)] of the C54x boot table (0x10AA header)."""
    if words[at] != 0x10AA:
        raise ValueError(f"no boot table at {at:#x}")
    i, secs = at + 5, []
    while words[i]:
        n = words[i]
        secs.append(((words[i + 1] << 16) | words[i + 2], n, i + 3))
        i += 3 + n
    return secs


def flash_physical(logical):
    """Logical flash address (>= 0x3c8000) -> word offset in woid.hex."""
    return (logical & 0x7FFF) + ((logical & 0x7FFF0000) >> 4)


def overlay_problems(words, table, count, names):
    """Check GEN_load's overlay table as it is stored in the image.

    Each entry is (run, load, length) as three longs. GEN_load copies `length`
    words from `load` to `run`, so a non-empty overlay must load from
    somewhere else than it runs, and that place must hold the code. With
    CGT 4.2, .label in NOLOAD output sections resolved to the run address and
    every overlay was "loaded" onto itself (fixed with LOAD_START in
    Neuros200.cmd); this catches that and any similar placement mistake."""
    secs = boot_sections(words)
    at = next((o + table - d for d, n, o in secs if d <= table < d + n), None)
    if at is None:
        return [f"overlay table at {table:#x} is not in the boot table"]
    problems = []
    for k in range(count):
        e = words[at + 6 * k: at + 6 * k + 6]
        run, load, length = (e[0] << 16) | e[1], (e[2] << 16) | e[3], (e[4] << 16) | e[5]
        name = names[k] if k < len(names) else f"entry {k}"
        if length == 0:
            continue
        if load == run:
            problems.append(f"{name}: load address == run address ({run:#x})")
            continue
        if load >= 0x3C8000:
            p = flash_physical(load)
            blank = sum(1 for w in words[p:p + length] if w == 0xFFFF) + max(0, p + length - len(words))
            if blank * 2 > length:
                problems.append(f"{name}: {blank} of {length} words blank at flash {load:#x}")
        elif not any(d <= load and load + length <= d + n for d, n, o in secs):
            problems.append(f"{name}: load range {load:#x}+{length:#x} is not in the boot table")
    return problems


def template_problems(work):
    """Menu text strings (.pstring in source/MENU/*.inc) must end with a zero
    word: the menu text reader stops at a zero word, and a string without
    `.word ENDL` runs on into whatever follows (error 0x0849 in Xtra Gear).
    A .pstring continued by another .pstring is one string; M3U file text may
    end with LN_FEED."""
    menu = resolve_ci(os.path.join(work, "source"), "MENU")
    problems = []
    for name in sorted(os.listdir(menu)):
        if not name.lower().endswith(".inc"):
            continue
        lines = open(os.path.join(menu, name), encoding="latin-1").read().split("\n")
        code = [l.split(";")[0].strip() for l in lines]
        for i, c in enumerate(code):
            if ".pstring" not in c:
                continue
            j = i + 1
            while j < len(code) and not code[j]:
                j += 1
            nxt = code[j] if j < len(code) else ""
            if nxt.startswith(".pstring"):
                continue
            if not re.match(r"\.word\s+(ENDL|0|LN_FEED)\b", nxt):
                problems.append(f"MENU/{name}:{i + 1}: {c[:50]} - no '.word ENDL' after it")
    return problems


def check_templates(work=WORK):
    problems = template_problems(work)
    if problems:
        print(f"--- template check failed ({len(problems)}):")
        for p in problems:
            print("  " + p)
        raise SystemExit(1)
    print("[ check ] menu strings: all terminated")


def alignment_problems(map_text):
    """Menu templates start with `.word count, 0` followed by `.long`
    pointers. At an odd address the assembler pads before the first .long and
    the template no longer has the layout the menu code reads."""
    return [f"{s} at odd address {a}" for a, s in sorted(set(re.findall(r"\n([0-9a-f]{8})\s+(_VMENU_\w+)", map_text)))
            if int(a, 16) & 1]


def wma_far_problems(map_text, work):
    """WMA=own: WMA_far (WMA_dsp.asm) reads word i of the far tables at
    _WMA_farTab + ((i & 0xE000) << 4) + (i & 0x1FFF), the flash being paged
    at 2000h words; that holds only if the table starts a 32K block."""
    sym = re.search(r"\n([0-9a-f]{8})\s+_WMA_farTab\b", map_text)
    if not sym:
        return []
    at = int(sym.group(1), 16)
    if at & 0xFFFF != 0x8000:
        return [f"_WMA_farTab at {at:#x} does not start a 32K flash block"]
    return []


def overlay_names(work):
    """Entry names of __LOAD_TABLE in GEN_mark.asm, honouring its .if blocks
    (feature flags from source/feature.inc)."""
    src = os.path.join(work, "source")
    flags = {}
    for line in open(resolve_ci(src, "feature.inc"), errors="replace"):
        mm = re.match(r"\s*(\w+)\s+\.set\s+(\d+)", line)
        if mm:
            flags[mm.group(1)] = int(mm.group(2))
    text = open(resolve_ci(src, os.path.join("GENERIC", "GEN_mark.asm")), errors="replace").read()
    text = text[text.index("__LOAD_TABLE:"):]
    names, active = [], [True]
    for line in text.splitlines():
        line = line.split(";")[0].strip()
        mm = re.match(r"\.if\s+(\w+)", line)
        if mm:
            active.append(active[-1] and bool(flags.get(mm.group(1), 0)))
        elif line.startswith(".else"):
            active[-1] = active[-2] and not active[-1]
        elif line.startswith(".endif"):
            active.pop()
        elif active[-1]:
            mm = re.match(r"\.long\s+_(\w+)_RUN\b", line)
            if mm:
                names.append(mm.group(1))
    return names


def verify_overlays(final, map_path, work=WORK):
    """Build-time check of the overlay table in the final image."""
    m = open(map_path, encoding="latin-1").read()
    sym = re.search(r"\n([0-9a-f]{8})\s+__LOAD_TABLE\b", m)
    sec = re.search(r"([0-9a-f]{8})\s+([0-9a-f]{8})\s+GEN_mark\.obj \(\.sram0_resident\)", m)
    if not sym or not sec:
        print("--- overlay check: __LOAD_TABLE or GEN_mark.obj not found in the map")
        raise SystemExit(1)
    table = int(sym.group(1), 16)
    count = (int(sec.group(1), 16) + int(sec.group(2), 16) - table) // 6
    names = overlay_names(work)
    if len(names) != count:
        print(f"--- overlay check: {count} table entries in the map but {len(names)} in GEN_mark.asm")
        raise SystemExit(1)
    problems = overlay_problems(hex_words(final), table, count, names)
    problems += wma_far_problems(m, work)
    align = alignment_problems(m)
    if align:
        print(f"--- template alignment check failed ({len(align)}):")
        for p in align:
            print("  " + p)
        raise SystemExit(1)
    if problems:
        print(f"--- overlay check failed ({len(problems)} of {count} entries):")
        for p in problems:
            print("  " + p)
        raise SystemExit(1)
    print(f"[ check ] overlay table: {count} entries OK; menu templates aligned")


# bobris (OPEN_SOURCE_ROADMAP.md, step 0): what in the image is not ours.
# Objects from these libraries are closed; files carrying these notices may
# not be published; with OS=ti the BIOS config is made by TI's closed tconf; the boot
# images have no source. OPEN=strict fails the build while any is left.
CLOSED_LIB = re.compile(r"\.(lib|l54|a54\w*)$", re.I)
RESTRICTED = re.compile(r"(Copyright|\(c\)).{0,40}(Texas Instruments|SanDisk|Microsoft)|TI INTERNAL|not to be published|may not be redistributed", re.I)
BOOT_IMAGES = ["ccs_projects/Boot_Loader/boot100/build/output/boot100.hex",
               "source/BASICBOOT/Debug/basicboot.hex"]


def closed_libs(map_path):
    """{library: {object: words}} for every closed object linked into the image."""
    libs, lib = {}, None
    for line in open(map_path, errors="replace"):
        m = re.match(r"^\s+[0-9a-f]{8}\s+([0-9a-f]{8})\s+(?:(\S+)\s+)?: (\S+) \(", line)
        if not m:
            if not line.startswith(" " * 18):
                lib = None
            continue
        if m.group(2):
            lib = m.group(2)
        if lib and CLOSED_LIB.search(lib):
            objs = libs.setdefault(lib, {})
            objs[m.group(3)] = objs.get(m.group(3), 0) + int(m.group(1), 16)
    return libs


def restricted_sources(tree):
    hits = []
    for d, _, files in os.walk(os.path.join(tree, "source")):
        for f in files:
            if os.path.splitext(f)[1].lower() in (".c", ".h", ".asm", ".inc", ".h54", ".s54"):
                p = os.path.join(d, f)
                if RESTRICTED.search(open(p, encoding="latin-1").read()):
                    hits.append(os.path.relpath(p, tree))
    return sorted(hits)


def closed_report(map_path, tree=SRC):
    libs = closed_libs(map_path)
    total = sum(sum(o.values()) for o in libs.values())
    print(f"[ closed code ] {total} words from {len(libs)} libraries")
    for lib, objs in sorted(libs.items(), key=lambda kv: -sum(kv[1].values())):
        print(f"  {sum(objs.values()):6d}  {lib} ({len(objs)} objects)")
    src = restricted_sources(tree)
    print(f"  restricted source files: {len(src)}")
    for p in src:
        print(f"    {p}")
    boot = [b for b in BOOT_IMAGES if os.path.exists(resolve_ci(tree, b))]
    # OS=own: our kernel with its own memory map (source/OS/neuros200cfg.cmd);
    # OS=ti: the configuration comes from TI's closed tconf
    print(f"  kernel config: {'own' if OS_OWN else 'TI tconf'}; prebuilt boot images: {len(boot)}")
    left = total + len(src) + len(boot) + (0 if OS_OWN else 1)
    if os.environ.get("OPEN") == "strict" and left:
        raise SystemExit("--- OPEN=strict: closed parts are still linked")


def main():
    stop = sys.argv[1] if len(sys.argv) > 1 else "all"
    if stop == "check":
        # Re-check an existing image: ./build.py check [woid.hex [map]]
        final = sys.argv[2] if len(sys.argv) > 2 else os.path.join(OUT, "woid.hex")
        mp = sys.argv[3] if len(sys.argv) > 3 else os.path.join(os.path.dirname(final), "Neuros200.map")
        check_templates(SRC)
        verify_overlays(final, mp, SRC)
        closed_report(mp, SRC)
        return 0
    if os.path.exists(WORK):
        shutil.rmtree(WORK)
    shutil.copytree(SRC, WORK)
    proj = os.path.join(WORK, PROJ_REL)
    check_templates(WORK)
    print(f"[ port fixes ] {port_fixes(WORK)} files changed")
    print("[ kernel config ]" if OS_OWN else "[ DSP/BIOS config ]", ", ".join(regenerate_config(proj)))
    print("[ compile ]")
    jobs, failed, warnings = compile_all(proj)
    print(f"  {len(jobs)} files, {len(failed)} failed, {warnings} warning lines")
    for rel, out in failed[:15]:
        print(f"--- {rel}\n{out[:1500]}")
    if failed or stop == "compile":
        return 1 if failed else 0
    make_tools()
    final = post_process(proj)
    try:
        verify_overlays(final, os.path.join(OUT, "Neuros200.map"))
    except SystemExit:
        # never leave an image that failed the checks where it could be flashed
        os.replace(final, final + ".BAD")
        print(f"  image moved to {final}.BAD")
        raise
    closed_report(os.path.join(OUT, "Neuros200.map"), WORK)
    if TEST:
        print(f"  *** TEST={TEST} build: for testing only, never release it ***")
    print(f"[ done ] {final} ({os.path.getsize(final)} bytes)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
