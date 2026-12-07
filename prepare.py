#!/usr/bin/env python3
"""Set up the TI tools for building the bobris firmware.

    ./prepare.py [downloads-folder]      (default: ./downloads)

Checks the downloads, unpacks TI's C54x compiler and chip support library
(and DSP/BIOS 5.31.09 if downloaded; only OS=ti needs it) into ti/,
creates a private Wine prefix in wineprefix/ and builds GNU binutils 2.34
for the C54x assembler. Run it once, then ./build.py.

The firmware source (open_src_fw/) and the Neuros build tools
(buildtools_src/) are in this repository. If Neuros's firmware.zip is in
the downloads folder too, its prebuilt codec libraries are unpacked as
well; they are only used by the comparison switches (MP3=ti and so on),
never by the default build.
"""
import gzip
import hashlib
import io
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile
import zlib

ROOT = os.path.dirname(os.path.abspath(__file__))

DOWNLOADS = {
    "CCS_3.3.83.20_Platinum.zip":
        "77e20d9daf28ffe188d4430d06667e49b79f9698dc77b088b51096f2b401715f",
    "dsp_bios_setuplinux_5_31_09_16.sh":
        "75db57957453580061e3f0f22b2ba516a146c0af759b4bd864d3bf3576741d9b",
}

DOWNLOADS["firmware.zip"] = "0570e81acdebdc29adac0a00090a4b3e071b48783623e7512e1f70afb546c375"

OPTIONAL = {"dsp_bios_setuplinux_5_31_09_16.sh": "only needed for OS=ti",
            "firmware.zip": "only needed for the closed-library switches"}

# Neuros's prebuilt libraries in its 2.23 release (no source, no licence
# terms), for MP3=ti, WMA=ti, MPR=ti, AUTOSCAN=closed and MYFI=closed.
CLOSED_LIBS = ["open_src_fw/ccs_projects/Main_APP/Neuros200/LIBs/" + n for n in (
    "autoscan.lib", "mp3_far.lib", "mpr_far.lib", "myfi.lib", "ogg.lib",
    "utils_far.lib", "wma_tni_abr_ndrm_far_rel.l54")]

GUID = re.compile(r"_[0-9A-F]{8}_[0-9A-F]{4}_[0-9A-F]{4}_[0-9A-F]{4}_[0-9A-F]{12}$")


def step(msg):
    print(f"[ {msg} ]", flush=True)


def die(msg):
    print(f"error: {msg}")
    sys.exit(1)


def sha256(path):
    """SHA-256 of a download. A gzipped file is hashed unpacked: browsers
    unpack some .tar.gz downloads from the Wayback Machine on the way."""
    h = hashlib.sha256()
    with open(path, "rb") as f:
        if f.read(2) == b"\x1f\x8b":
            f.close()
            f = gzip.open(path, "rb")
        else:
            f.seek(0)
        with f:
            for b in iter(lambda: f.read(1 << 20), b""):
                h.update(b)
    return h.hexdigest()


def check_requirements():
    missing = [t for t in ("wine", "cabextract", "gcc", "g++", "make", "patch", "curl") if not shutil.which(t)]
    if missing:
        die("missing programs: " + ", ".join(missing))


def check_downloads(dl):
    step("checking downloads")
    for name, want in DOWNLOADS.items():
        path = os.path.join(dl, name)
        if not os.path.exists(path):
            if name in OPTIONAL:
                print(f"  {name} not there: skipped ({OPTIONAL[name]})")
                continue
            die(f"{path} not found (see README.md)")
        if sha256(path) != want:
            die(f"{name} is not the expected file (sha256 differs)")
        print(f"  {name} ok")


def place_cab(cab, dst, rule):
    """Unpack a CCS .CAB (flat, file names with a GUID suffix) into folders."""
    with tempfile.TemporaryDirectory() as tmp:
        subprocess.run(["cabextract", "-q", "-d", tmp, cab], check=True)
        n = 0
        for f in sorted(os.listdir(tmp)):
            name = GUID.sub("", f).lower()
            sub = rule(name)
            if sub is None:
                continue
            os.makedirs(os.path.join(dst, sub), exist_ok=True)
            target = os.path.join(dst, sub, name)
            if not os.path.exists(target):
                shutil.copy2(os.path.join(tmp, f), target)
                n += 1
        return n


def cgt_rule(name):
    ext = name.rsplit(".", 1)[-1] if "." in name else ""
    if ext in ("txt", "1st", "hx"):
        return "."
    if ext in ("exe", "dll"):
        return "bin"
    if ext in ("lib", "a", "cmd", "zip"):
        return "lib"
    return "include"


def csl_rule(name):
    if name.endswith(".lib"):
        return "lib"
    if name.endswith(".h"):
        return "include"
    return None


def unpack_ccs(dl):
    step("TI C54x compiler and CSL (from CCS 3.3)")
    c5400 = os.path.join(ROOT, "ti", "c5400")
    if os.path.exists(c5400):
        shutil.rmtree(c5400)
    with tempfile.TemporaryDirectory() as tmp:
        with zipfile.ZipFile(os.path.join(dl, "CCS_3.3.83.20_Platinum.zip")) as z:
            for n in ("setup/CodeGeneration_C5400.CAB", "setup/CSL_C5400.CAB"):
                z.extract(n, tmp)
        cgt = os.path.join(c5400, "cgtools")
        print("  compiler:", place_cab(os.path.join(tmp, "setup", "CodeGeneration_C5400.CAB"), cgt, cgt_rule), "files")
        print("  CSL:", place_cab(os.path.join(tmp, "setup", "CSL_C5400.CAB"), os.path.join(c5400, "csl"), csl_rule), "files")
    lib = os.path.join(c5400, "cgtools", "lib")
    shutil.copy2(os.path.join(lib, "rts500ext.lib"), os.path.join(lib, "rts_ext.lib"))


def unpack_bios(dl):
    """DSP/BIOS 5.31.09 from TI's Linux installer, without running it.

    The .sh is a zip (InstallShield Java). Its assembly.dat is another zip
    whose index lists every file as <16-byte md5><u16 length><path>; the
    file data sits in the outer zip under md5/<hex>, mostly
    zlib-compressed."""
    step("TI DSP/BIOS 5.31.09")
    out = os.path.join(ROOT, "ti")
    dst = os.path.join(out, "bios_5_31_09")
    if os.path.exists(dst):
        shutil.rmtree(dst)
    outer = zipfile.ZipFile(os.path.join(dl, "dsp_bios_setuplinux_5_31_09_16.sh"))
    base = "install/data/9916bf61cd0a9b71cdba29662861794c/5.20/"
    inner = zipfile.ZipFile(io.BytesIO(outer.read(base + "assembly.dat")))
    prod = "90c02c0c2b3688908bdd1a60e9140284"
    raw = inner.read(prod + "/index")
    index = bytearray()
    for m in re.finditer(rb"\x78\x9c", raw):
        try:
            data = zlib.decompressobj().decompress(raw[m.start():])
        except zlib.error:
            continue
        if len(data) > 100:
            index += data
    index = bytes(index)
    recs = {}
    for m in re.finditer(rb"bios_5_31_09/[\x20-\x7e]+", index):
        p, st = m.group(0), m.start()
        if struct.unpack(">H", index[st - 2:st])[0] != len(p):
            continue
        path = p.decode()
        if path not in recs:
            recs[path] = index[st - 18:st - 2].hex()
    folders = set()
    for p in recs:
        parts = p.split("/")
        for i in range(1, len(parts)):
            folders.add("/".join(parts[:i]))
    names = set(outer.namelist())
    ok = 0
    for path, h in recs.items():
        key = base + prod + "/md5/" + h
        if path in folders or key not in names:
            continue
        data = outer.read(key)
        if data[:1] == b"x":
            data = zlib.decompressobj().decompress(data)
        target = os.path.join(out, path)
        os.makedirs(os.path.dirname(target), exist_ok=True)
        with open(target, "wb") as f:
            f.write(data)
        if data[:4] == b"\x7fELF" or data[:2] == b"#!":
            os.chmod(target, 0o755)
        ok += 1
    print(f"  {ok} files")
    if not os.path.exists(os.path.join(dst, "packages", "ti", "bios", "lib", "bios.a54f")):
        die("DSP/BIOS did not unpack correctly")


def closed_libs(dl):
    """The prebuilt libraries from Neuros's firmware.zip (ignored by git)."""
    step("Neuros prebuilt libraries (optional)")
    with zipfile.ZipFile(os.path.join(dl, "firmware.zip")) as z:
        for n in CLOSED_LIBS:
            target = os.path.join(ROOT, n)
            os.makedirs(os.path.dirname(target), exist_ok=True)
            with open(target, "wb") as f:
                f.write(z.read(n))
    print(f"  {len(CLOSED_LIBS)} libraries")


def wine_prefix():
    step("Wine prefix")
    env = dict(os.environ, WINEPREFIX=os.path.join(ROOT, "wineprefix"), WINEDEBUG="-all",
               WINEDLLOVERRIDES="mscoree,mshtml=")
    subprocess.run(["wineboot", "-i"], env=env, capture_output=True)
    p = subprocess.run(["wine", os.path.join(ROOT, "ti", "c5400", "cgtools", "bin", "cl500.exe"), "-version"],
                       env=env, capture_output=True, text=True, errors="replace")
    v = re.search(r"C54x C/C\+\+ Compiler\s+v(\S+)", p.stdout + p.stderr)
    if not v:
        die("cl500.exe does not run under Wine:\n" + (p.stdout + p.stderr)[-1500:])
    print("  cl500", v.group(1))


def binutils():
    """GNU binutils 2.34 with our C54x patch, the default assembler (ASM=gnu).
    Downloaded from ftp.gnu.org and built once; without it build.py uses
    TI's asm500."""
    if os.path.exists(os.path.join(ROOT, "binutils", "bin", "tic54x-coff-as")):
        print("[ binutils ] already built")
        return
    print("[ binutils ] building GNU as 2.34 for the C54x (a few minutes)", flush=True)
    p = subprocess.run(["sh", os.path.join(ROOT, "tools", "build-binutils.sh")], cwd=ROOT)
    if p.returncode != 0:
        print("  failed: build.py will use TI's asm500 (run tools/build-binutils.sh to retry)")


def main():
    dl = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "downloads"))
    check_requirements()
    check_downloads(dl)
    unpack_ccs(dl)
    if os.path.exists(os.path.join(dl, "dsp_bios_setuplinux_5_31_09_16.sh")):
        unpack_bios(dl)
    if os.path.exists(os.path.join(dl, "firmware.zip")):
        closed_libs(dl)
    wine_prefix()
    binutils()
    print("done; now run ./build.py")


if __name__ == "__main__":
    main()
