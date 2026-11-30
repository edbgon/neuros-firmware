#!/usr/bin/env python3
"""Build the Neuros (1st gen) firmware on Linux.

TI's C54x tools (cl500, hex500; from CCS 3.3) run under Wine with a private
prefix; DSP/BIOS 5.31.09 (the last with C54x support) provides the BIOS
headers and libraries. The community post-processing tools (emuflash,
hexmerger, image, bootversion) are built natively from buildtools_src.

The source tree is never modified: each build copies open_src_fw to work/.

    ./build.py            # full build -> out/woid.hex
    ./build.py compile    # stop after compiling
    ./build.py check      # re-run the image checks on out/woid.hex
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
OPT_DIRS = os.environ.get("OPT_DIRS", "UI MENU FONT ICON DB NDB FAT TAG DCACHE FLAC").split()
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
    "USB_d12drv"])).split()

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
    jobs = [os.path.join(PORT, f) for f in sorted(os.listdir(PORT)) if f.endswith(".c")]
    for rel in project_sources(proj):
        ext = rel.rsplit(".", 1)[-1].lower()
        if ext in ("c", "asm", "s54"):
            jobs.append(resolve_ci(proj, rel))

    def flags_for(path):
        folder = os.path.basename(os.path.dirname(path)).upper()
        if OPT and ("ALL" in [d.upper() for d in OPT_DIRS] or folder in [d.upper() for d in OPT_DIRS]):
            return CFLAGS + OPT
        base = os.path.splitext(os.path.basename(path))[0].upper()
        if OPT and base in [f.upper() for f in OPT_FILES]:
            return CFLAGS + OPT
        return CFLAGS

    def one(path):
        rc, out = ti("cl500.exe", *flags_for(path), "-fr" + objdir, os.path.basename(path), cwd=os.path.dirname(path))
        if failed_output(rc, out) and "error" not in out.lower():
            # Wine now and then crashes a compiler run; try that file again.
            rc, out = ti("cl500.exe", *flags_for(path), "-fr" + objdir, os.path.basename(path), cwd=os.path.dirname(path))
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
    port_objs = [f'"obj/{f[:-2]}.obj"' for f in sorted(os.listdir(PORT)) if f.endswith(".c")]
    # Project sources that Debug.lkf (from 2004) does not list yet.
    listed = "\n".join(lines).lower()
    for rel in project_sources(proj):
        base, ext = os.path.splitext(re.split(r"[\\/]", rel)[-1])
        if ext.lower() in (".c", ".asm") and f"\\obj\\{base.lower()}.obj" not in listed:
            port_objs.append(f'"obj/{base}.obj"')
    body = port_objs
    for l in lines[1:]:
        l = l.strip()
        if l:
            body.append(l.replace("F:\\Projects\\CVSNEUROS\\", "../../../").replace("\\", "/"))
    open(os.path.join(proj, "build.lkf"), "w").write("\n".join(head + body) + "\n")
    os.makedirs(os.path.join(proj, "Debug"), exist_ok=True)
    rc, out = ti("cl500.exe", "-@build.lkf", cwd=proj)
    check("link", rc, out)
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
        print(f"[ link + hex500 ({variant}) ]")
        warn = link(proj)
        n = warn.lower().count("warning")
        if n:
            print(f"  linker: {n} warnings")
        rc, out = ti("hex500.exe", f"build/neuros_{variant}.cmd", cwd=proj)
        check(f"hex500 {variant}", rc, out)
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
    if not os.path.exists(os.path.join(proj, o + "neuros_flash.hex")):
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


def main():
    stop = sys.argv[1] if len(sys.argv) > 1 else "all"
    if stop == "check":
        # Re-check an existing image: ./build.py check [woid.hex [map]]
        final = sys.argv[2] if len(sys.argv) > 2 else os.path.join(OUT, "woid.hex")
        mp = sys.argv[3] if len(sys.argv) > 3 else os.path.join(os.path.dirname(final), "Neuros200.map")
        check_templates(SRC)
        verify_overlays(final, mp, SRC)
        return 0
    if os.path.exists(WORK):
        shutil.rmtree(WORK)
    shutil.copytree(SRC, WORK)
    proj = os.path.join(WORK, PROJ_REL)
    check_templates(WORK)
    print(f"[ port fixes ] {port_fixes(WORK)} files changed")
    print("[ DSP/BIOS config ]", ", ".join(regenerate_config(proj)))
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
    print(f"[ done ] {final} ({os.path.getsize(final)} bytes)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
