#!/usr/bin/env python3
"""hex54.py - bobris: TI COFF (C54x) to Intel hex, in place of TI's hex500.

    hex54.py build/neuros_load.cmd        (run in the project folder)

Reads the same command files as hex500 and writes the same output, byte for
byte (build.py checks this with HEX=check). Only what the Neuros build uses:

  -i            Intel hex output
  -order LS|MS  (one 16-bit word per address: no effect)
  -boot         a C54x boot table (16-bit) of all loaded sections
  -bootorg N    where the boot table goes
  -e N          entry point
  -map FILE     a short list of what went where
  ROMS { NAME: org = .., len = .., romwidth = 16  files = { FILE } }
  SECTIONS { names }  (without -boot: only these sections)

Written from TI's documentation of the COFF format and the boot table
(TMS320C54x Assembly Language Tools User's Guide) and from comparing outputs;
hex500 itself was not looked into.

Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
"""
import os
import re
import struct
import sys

# COFF section flags
STYP_DSECT, STYP_NOLOAD, STYP_COPY = 0x1, 0x2, 0x10
SWWSR, BSCR = 0x7FFF, 0xF800        # hex500's defaults (no -swwsr/-bscr given)
RECORD_WORDS = 16


def find_ci(path):
    """A Windows-style path (any case, backslashes) on this file system."""
    path = path.replace("\\", "/")
    parts = path.split("/")
    cur = "/" if path.startswith("/") else "."
    for p in parts:
        if p in ("", "."):
            continue
        if p == "..":
            cur = os.path.join(cur, p)
            continue
        names = os.listdir(cur) if os.path.isdir(cur) else []
        hit = [n for n in names if n.lower() == p.lower()]
        cur = os.path.join(cur, hit[0] if hit else p)
    return os.path.normpath(cur)


def read_coff(path):
    d = open(path, "rb").read()
    _ver, nsec, _ts, symp, nsym, opt, _flags, _tid = struct.unpack_from("<HHiiiHHH", d, 0)
    strtab = symp + nsym * 18
    secs = []
    for i in range(nsec):
        h = d[22 + opt + 48 * i: 22 + opt + 48 * (i + 1)]
        raw_name = h[:8]
        paddr, vaddr, size, rawp, _relp, _res, _nrel, _nl, flags, _res2, page = struct.unpack_from("<iiiiiIIIIHH", h, 8)
        if raw_name[:4] == b"\0\0\0\0":
            so = strtab + struct.unpack_from("<I", raw_name, 4)[0]
            name = d[so:d.index(b"\0", so)].decode()
        else:
            name = raw_name.rstrip(b"\0").decode()
        s = dict(name=name, run=paddr, load=vaddr, size=size, raw=rawp, flags=flags, page=page)
        # words are little-endian in the file; sizes in words (only loaded
        # sections are read: debug sections count in bytes)
        s["words"] = struct.unpack_from("<%dH" % size, d, rawp) if loaded(s) else ()
        secs.append(s)
    return secs


def parse_cmd(text):
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    o = dict(boot=False, bootorg=None, entry=None, map=None, out=None, sections=None, input=None)
    m = re.search(r"\bROMS\b\s*\{(.*?)\}\s*\}", text, re.S)
    if m:
        f = re.search(r"files\s*=\s*\{\s*([^}\s]+)", m.group(1))
        o["out"] = f.group(1)
        text = text[:m.start()] + text[m.end():]
    m = re.search(r"\bSECTIONS\b\s*\{(.*?)\}", text, re.S)
    if m:
        o["sections"] = [s.rstrip(":") for s in m.group(1).split()]
        text = text[:m.start()] + text[m.end():]
    tok = text.split()
    i = 0
    num = lambda s: int(s[:-1], 16) if s.lower().endswith("h") else int(s, 0)
    while i < len(tok):
        t = tok[i].lower()
        if t == "-i":
            pass
        elif t == "-boot":
            o["boot"] = True
        elif t == "-bootorg":
            i += 1; o["bootorg"] = num(tok[i])
        elif t == "-e":
            i += 1; o["entry"] = num(tok[i])
        elif t == "-map":
            i += 1; o["map"] = tok[i]
        elif t == "-order":
            i += 1
        elif not t.startswith("-"):
            o["input"] = tok[i]
        else:
            raise SystemExit(f"hex54: option {tok[i]} not supported")
        i += 1
    return o


def loaded(s):
    return s["raw"] and s["size"] and not (s["flags"] & (STYP_DSECT | STYP_NOLOAD | STYP_COPY))


def boot_table(org, secs, entry):
    """The boot table as runs of words. hex500 starts a new hex record at each
    section (the 5-word header goes with the first, the closing 0 with the
    last); the words are the same either way."""
    runs, addr = [], org
    w = [0x10AA, SWWSR, BSCR, entry >> 16, entry & 0xFFFF]
    for s in secs:
        w += [s["size"], s["load"] >> 16, s["load"] & 0xFFFF]
        w += s["words"]
        runs.append((addr, w))
        addr += len(w)
        w = []
    runs[-1][1].append(0)
    return runs


def intel(chunks):
    """chunks: (word address, words) in output order -> Intel hex lines."""
    lines, upper = [], 0          # no address record while it is 0
    for addr, words in chunks:
        i = 0
        while i < len(words):
            a = addr + i
            n = min(RECORD_WORDS, len(words) - i, 0x10000 - (a & 0xFFFF))
            if a >> 16 != upper:
                upper = a >> 16
                lines.append(record(4, 0, struct.pack(">H", upper)))
            lines.append(record(0, a & 0xFFFF, struct.pack(">%dH" % n, *words[i:i + n])))
            i += n
    lines.append(":00000001FF")
    return lines


def record(typ, addr, data):
    b = bytes([len(data), addr >> 8, addr & 0xFF, typ]) + data
    return ":" + b.hex().upper() + "%02X" % (-sum(b) & 0xFF)


def main(cmdfile):
    o = parse_cmd(open(cmdfile, errors="replace").read())
    secs = read_coff(find_ci(o["input"]))
    if o["boot"]:
        use = [s for s in secs if loaded(s)]
        chunks = boot_table(o["bootorg"], use, o["entry"])
    else:
        want = set(o["sections"] or [s["name"] for s in secs])
        use = sorted((s for s in secs if s["name"] in want and loaded(s)), key=lambda s: s["load"])
        chunks = [(s["load"], s["words"]) for s in use]
    out = find_ci(o["out"])
    open(out, "w", newline="\r\n").write("\n".join(intel(chunks)) + "\n")
    if o["map"]:
        with open(find_ci(o["map"]), "w") as f:
            f.write("hex54.py: %s -> %s\n" % (o["input"], o["out"]))
            for s in use:
                f.write("  %-26s load=%08x size=%08x\n" % (s["name"], s["load"], s["size"]))


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    main(sys.argv[1])
